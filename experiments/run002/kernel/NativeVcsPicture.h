// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_PICTURE_H
#define RENKU_RUN002_NATIVE_VCS_PICTURE_H
#include "NativeVcsEngine.h"
#include "N150AvcIdrProbe.h"
#include <new>
#ifdef __HAIKU__
#include <util/kernel_cpp.h>
#endif

namespace n150_media {

// One kernel-owned qualification picture. The service holds its Work
// pin, an attached NativeVcsPark and the display lock across this call.
// There is no fd, user buffer, service query, second module or second VM.
class NativeVcsPicture {
	using P=AvcIdrProbe;
	using Q=AvcIdrQueue;
	P probe;
	uint8_t bits[sizeof(P::nal)]{};
	Q::Binding binding;
	Q queue;
	AvcMfx commands;
	AvcLayout layout;
	renku_vld_control request{};
	VideoTag tag;

	bool prepare()
	{
		// The parser receives local numeric selectors only. The copy
		// callback resolves a closed set of five exact-size objects.
		for (unsigned i=0;i<4;++i) {
			probe.parts[i].address=i+1;
			request.in.bytes+=probe.parts[i].bytes;
		}
		auto& x=request.in;
		x.abi=RENKU_VLD_ABI;
		x.size=sizeof(request);
		x.op=RENKU_VLD_SUBMIT;
		x.profile=RENKU_AVC_HIGH;
		x.owner=tag.owner;
		x.context=tag.context;
		x.sequence=tag.sequence;
		x.target=tag.target;
		x.count=4;
		x.address=5;
		const auto source=[&](void* dst,uint64_t id,size_t length) {
			const auto copy=[&](const auto& data) {
				if (!dst || length!=sizeof(data)) return false;
				memcpy(dst,data,sizeof(data));
				return true;
			};
			switch (id) {
				case 1: return copy(probe.picture);
				case 2: return copy(probe.iq);
				case 3: return copy(probe.slice);
				case 4: return copy(P::nal);
				case 5: return copy(probe.parts);
				default: return false;
			}
		};
		return layout.configure(P::width,P::height) && queue.stage(request,source)==Q::Result::Staged
			&& queue.front() && queue.front()->bytes==sizeof(bits) && queue.front()->count==1
			&& !memcmp(bits,P::nal,sizeof(bits)) && commands.encode(queue);
	}
	status_t execute(VideoEngine& engine,uint64_t epoch,uint32_t& y,uint32_t& uv)
	{
		auto rc=engine.submit(epoch,*queue.front(),commands,bits);
		if (rc!=B_OK) return rc;
		VideoCompletion done{};
		rc=engine.wait(epoch,tag,250000000,done);
		if (rc!=B_OK) return rc;
		if (!done.tag.equals(tag)) return B_BAD_DATA;
		if (done.result==RENKU_VLD_PENDING) return B_BUSY;
		if (done.result!=RENKU_VLD_VISIBLE) return B_BAD_DATA;
		VideoView frame{};
		rc=engine.view(epoch,tag,frame);
		if (rc!=B_OK) return rc;
		if (!frame.tag.equals(tag) || !frame.tileY || !frame.base || (uintptr_t(frame.base)&4095)
			|| frame.bytes!=layout.bo[AvcLayout::Output].bytes
			|| frame.pitch!=layout.pitch || frame.uv!=size_t(layout.pitch)*layout.uvRows
			|| uintptr_t(frame.base)>UINTPTR_MAX-frame.bytes) return B_BAD_DATA;
		for (unsigned i=0;i<P::height*3/2;++i) {
			const bool chroma=i>=P::height;
			frame.unpackYTileLine(probe.pixels+i*P::width,P::width,chroma ? i-P::height:i,chroma);
		}
		if (engine.generation(&gN150RenderService)!=epoch) return B_NOT_ALLOWED;
		const bool same=probe.compare();
		y=probe.errorsY;
		uv=probe.errorsUv;
		return same ? B_OK:B_BAD_DATA;
	}
public:
	explicit NativeVcsPicture(uint32_t serial)
		// The low word of an fd owner is always zero. A failed bind
		// here must never let cleanup unbind a file-owned context.
		: binding{(uint64_t(serial)<<32)|1,(uint64_t(serial)<<32)|2,0,
			P::width,P::height,1,{probe.target}},
		  queue(binding,bits,sizeof(bits)),tag{binding.owner,binding.context,1,probe.target} {}
	status_t run(uint64_t epoch,uint32_t& y,uint32_t& uv)
	{
		if (!prepare()) return B_BAD_DATA;
		auto& engine=gN150VideoEngine;
		if (engine.generation(&gN150RenderService)!=epoch) return B_NOT_ALLOWED;
		auto rc=engine.bind(epoch,binding);
		if (rc==B_OK) rc=execute(engine,epoch,y,uv);
		// Even a failed reserve can leave a retained context. An
		// ambiguous submit or wait is never repeated here.
		const auto release=engine.unbind(epoch,binding.owner,binding.context);
		return release==B_OK ? rc:release;
	}
};

inline status_t runVcsPicture(uint64_t epoch,uint32_t serial,uint32_t& yErrors,uint32_t& uvErrors)
{
	yErrors=uvErrors=UINT32_MAX;
	if (!epoch || !serial || &yErrors==&uvErrors) return B_BAD_VALUE;
	auto* picture=new(std::nothrow) NativeVcsPicture(serial);
	if (!picture) return B_NO_MEMORY;
	const auto rc=picture->run(epoch,yErrors,uvErrors);
	delete picture;
	return rc;
}
}
#endif
