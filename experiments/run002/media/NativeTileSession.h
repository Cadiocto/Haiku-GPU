// SPDX-License-Identifier: MIT
// Exclusive VCS file adapter. The caller has validated LIMITS and copied
// the BIND targets while holding the fd mutex. This class owns no user
// mappings and cannot authorize a capability or choose an engine serial.
#pragma once
#include "NativeTileFile.h"
#include <new>
#ifdef __HAIKU__
#include <util/kernel_cpp.h>
#endif

namespace n150_tiles {
bool loadNativeTileDefaults(Gen12Defaults&);

class NativeTileSession {
	using D=NativeTileDesktop;
	using F=NativeTileFile;
	using Q=NativeTileQueue;
	using CopyIn=bool (*)(void*,uint64_t,size_t);
	using L=n150_media::AvcLayout;
public:
	// Heap only. The caller retains the file until close and the owner's
	// receipt handoff have both succeeded, including partial BIND failure.
	NativeTileSession()=default;
	NativeTileSession(const NativeTileSession&)=delete;
	NativeTileSession& operator=(const NativeTileSession&)=delete;
	~NativeTileSession()
	{
		clear();
		delete file;
		delete queue;
		delete desktop;
		delete av;
		delete vp;
	}

	// No driver lock or DMA claim is needed for allocation and expansion.
	status_t prepare(const D::Binding& b,D::Policy policy,F::Access access)
	{
		const bool av1=b.profile==RENKU_AV1_MAIN || b.profile==RENKU_AV1_MAIN10;
		const bool ten=b.profile==RENKU_AV1_MAIN10 || b.profile==RENKU_VP9_2;
		if (prepared || closed) return B_BUSY;
		if (!policy.cookie || !policy.approved || policy.pat>3 || !access.cookie
			|| !access.retained || !b.owner || uint32_t(b.owner) || !uint32_t(b.context)
			|| (b.context>>32)!=(b.owner>>32) || !b.epoch
			|| (!av1 && b.profile!=RENKU_VP9_0 && b.profile!=RENKU_VP9_2)
			|| b.width<16 || b.height<16 || b.width>1920 || b.height>1088
			|| ((b.width|b.height)&7) || b.count<2 || b.count>RENKU_VLD_MAX_TARGETS)
			return B_BAD_VALUE;
		for (unsigned i=0;i<b.count;++i) {
			if (!b.targets[i] || b.targets[i]==VA_INVALID_ID) return B_BAD_VALUE;
			for (unsigned j=0;j<i;++j) if (b.targets[i]==b.targets[j]) return B_BAD_VALUE;
		}
		// NativeVcsContext still lacks a qualified AVP status source for
		// this stepping. Refuse before the owner can pause a display peer.
		if (av1 && !n150_media::VcsContext::avpModel) return B_NOT_SUPPORTED;
		prepared=true;
		if (!loadNativeTileDefaults(defaults)) return B_BAD_DATA;
		if (av1) av=new(std::nothrow) Av1Cdf(b.owner,b.context,b.epoch,ten,defaults);
		else vp=new(std::nothrow) Vp9Probabilities(b.owner,b.context,b.epoch,ten,defaults);
		if (!av && !vp) return B_NO_MEMORY;
		desktop=new(std::nothrow) D(b,policy,av,vp);
		if (!desktop) return B_NO_MEMORY;
		queue=new(std::nothrow) Q(*desktop);
		if (!queue) return B_NO_MEMORY;
		queue->access=access;
		file=new(std::nothrow) F(*queue,access);
		return file ? B_OK:B_NO_MEMORY;
	}
	// The platform lock protects BIND and every operation except prepare,
	// snapshot, clear and destruction. Recheck access after taking the lease.
	status_t bind(n150_media::NativeVcsBacking& backing,const n150_media::VcsParkLease& lease)
	{
		if (!file || started || closed) return B_NOT_ALLOWED;
		const auto& b=desktop->binding;
		const auto& a=queue->access;
		if (lease.epoch!=b.epoch || !a.retained(a.cookie,b.owner,b.context,b.epoch))
			return B_NOT_ALLOWED;
		started=true;
		const auto rc=queue->start(backing,lease);
		if (rc!=B_OK) return rc;
		bound=queue->admitted();
		return bound ? B_OK:B_NOT_ALLOWED;
	}

	// Snapshot each descriptor and payload once outside the platform lock.
	// Replace addresses with private offsets so stage() can only read this
	// bounded snapshot. Never call copyIn from an engine callback.
	status_t snapshot(const renku_vld_control& q,CopyIn copyIn)
	{
		if (!bound || closed || !copyIn) return B_NOT_ALLOWED;
		if (ready) return B_BUSY;
		const auto& x=q.in;
		const auto& b=desktop->binding;
		const renku_vld_reply empty{};
		if (x.abi!=RENKU_VLD_ABI || x.size!=sizeof(q) || x.op!=RENKU_VLD_SUBMIT
			|| x.reserved || x.timeout_ns || x.width || x.height || !x.sequence || !x.target
			|| x.owner!=b.owner || x.context!=b.context || x.profile!=b.profile
			|| x.count<3 || !(x.count&1) || x.count>RENKU_VLD_MAX_PARTS || (vp && x.count!=3)
			|| !x.bytes || x.bytes>sizeof(data) || memcmp(&q.out,&empty,sizeof(empty)))
			return B_BAD_VALUE;
		const auto bytes=x.count*sizeof(parts[0]);
		if (!span(x.address,bytes) || !copyIn(parts,x.address,bytes)) return reject();
		input=x;
		input.address=1;
		unsigned cursor=0;
		for (unsigned i=0;i<x.count;++i) {
			auto& p=parts[i];
			if (!span(p.address,p.bytes) || p.bytes>x.bytes-cursor
				|| !copyIn(data+cursor,p.address,p.bytes)) return reject();
			p.address=start+cursor;
			cursor+=p.bytes;
		}
		if (cursor!=x.bytes) return reject();
		ready=true;
		return B_OK;
	}
	void clear()
	{
		if (input.bytes) memset(data,0,input.bytes);
		input={};
		memset(parts,0,sizeof(parts));
		ready=false;
	}
	status_t submit(renku_vld_control& q,uint64_t serial,bool disablePrefetch)
	{
		if (!bound || closed || !ready) return B_NOT_ALLOWED;
		ready=false;
		auto local=q;
		local.in.address=1;
		if (memcmp(&input,&local.in,sizeof(input))) return B_BAD_VALUE;
		auto copy=[this](void* dst,uint64_t offset,unsigned bytes) {
			if (offset>=start) {
				const uint64_t at=offset-start;
				if (at>=input.bytes || bytes>input.bytes-at) return false;
				memcpy(dst,data+at,bytes);
			} else {
				if (!offset || (offset-1)%sizeof(parts[0]) || bytes!=sizeof(parts[0])
					|| (offset-1)/sizeof(parts[0])>=input.count) return false;
				memcpy(dst,&parts[(offset-1)/sizeof(parts[0])],bytes);
			}
			return true;
		};
		const auto rc=file->submit(local,serial,disablePrefetch,copy);
		if (rc==B_OK) q.out=local.out;
		return rc;
	}
	status_t wait(renku_vld_control& q)
	{
		return bound && !closed ? file->wait(q):B_NOT_ALLOWED;
	}
	status_t read(renku_vld_control& q,uintptr_t control,uint8_t* dst,size_t length)
	{
		return bound && !closed ? file->read(q,control,dst,length):B_NOT_ALLOWED;
	}
	status_t close()
	{
		bound=false;
		if (closed) return B_OK;
		const auto rc=started ? file->close():B_OK;
		closed=rc==B_OK;
		return rc;
	}
	bool receipt(n150_media::VcsParkReturn& out) const
	{
		out={};
		return closed && started && desktop->park.receipt(out);
	}
private:
#if defined(N150_TILE_OWNER_TEST) && !defined(__HAIKU__)
	friend struct TileOwnerFixture;
#endif
	static bool span(uint64_t a,unsigned bytes)
	{
		return a && bytes && a<=(UINT64_C(1)<<47)-bytes;
	}
	status_t reject() { clear(); return B_BAD_DATA; }
	bool prepared=false,started=false,bound=false,closed=false,ready=false;
	Av1Cdf* av=nullptr;
	Vp9Probabilities* vp=nullptr;
	D* desktop=nullptr;
	Q* queue=nullptr;
	F* file=nullptr;
	Gen12Defaults defaults;
	renku_vld_request input{};
	renku_vld_part parts[RENKU_VLD_MAX_PARTS];
	static constexpr unsigned start=1+sizeof(parts);
	uint8_t data[L::maxNal+sizeof(VADecPictureParameterBufferAV1)
		+maxTiles*sizeof(VASliceParameterBufferAV1)
		+sizeof(VADecPictureParameterBufferVP9)+sizeof(VASliceParameterBufferVP9)];
};
}
