// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_MEDIA_SESSION_H
#define RENKU_RUN002_RENDER_MEDIA_SESSION_H
#include "RenderVideoEngine.h"
#ifdef N150_DESKTOP_MEDIA_FILE
#include "RenderMediaFile.h"
#endif
#include <new>
#ifdef __HAIKU__
#include <util/kernel_cpp.h>
#endif
#include <stdlib.h>

namespace n150_media {
struct MediaFileProvider;
class MediaSession {
public:
#ifdef N150_DESKTOP_MEDIA_FILE
	// The driver has already checked the calling team and video role.
	// Before LIMITS, no offer means the original empty discovery reply.
	static status_t discover(MediaSession* s,n150_render_service_info* service,
		uint32_t serial,uint64_t epoch,renku_n150_media_caps& reply,
		const MediaFileProvider* p=nullptr)
	{
		MediaOffer now{};
#ifndef N150_DESKTOP_LIVE_PORTS
		p=service->media;
#endif
		const bool valid=p && p->query(serial,epoch,now);
		if (s && (s->lost || !valid || s->provider!=p || s->publisher!=service
			|| !s->offer.same(now) || (s->engine && !s->currentEngine(service)))) {
			s->lost=true;
			return B_NOT_ALLOWED;
		}
		if (valid) reply=now.caps;
		return B_OK;
	}
#endif
	// Serialized by the render session lock. A missing video owner never
	// changes render ownership. The private provider claims only at BIND.
	static status_t control(MediaSession*& session,n150_render_service_info* service,
		uint32_t serial,void* user,size_t size,uint64_t videoEpoch=0,
		[[maybe_unused]] const MediaFileProvider* file=nullptr)
	{
		renku_vld_control q{};
		if (size!=sizeof(q) || !validSpan(uintptr_t(user),size)) return B_BAD_VALUE;
		auto rc=user_memcpy(&q,user,size);
		if (rc!=B_OK) return rc;
		const auto& x=q.in;
		const renku_vld_reply empty{};
		if (x.abi!=RENKU_VLD_ABI || x.size!=size || x.reserved
			|| memcmp(&q.out,&empty,sizeof(empty))) return B_BAD_VALUE;
		if (x.op==RENKU_VLD_LIMITS) {
			renku_vld_request expected{};
			expected.abi=RENKU_VLD_ABI;
			expected.size=size;
			expected.op=RENKU_VLD_LIMITS;
			if (memcmp(&x,&expected,sizeof(x))) return B_BAD_VALUE;
			if (!session) {
				rc=acquire(session,service,serial,videoEpoch,file);
				if (rc!=B_OK) return rc;
				session->delegated=videoEpoch!=0;
			}
		}
		if (!session) return B_NOT_SUPPORTED;
		auto& s=*session;
		if (s.lost) return B_FILE_ERROR;
		if (s.delegated!=(videoEpoch!=0) || s.binding.owner!=(uint64_t(serial)<<32))
			return B_NOT_ALLOWED;
		uint32_t state=0;
		int32_t status=B_NOT_ALLOWED;
		bool authorized=false;
#ifdef N150_DESKTOP_SESSION
		if (videoEpoch) {
			// A worker is not the display team. Match its actual delegation
			// with this exact VCS generation again after acquiring the module.
			authorized=videoEpoch==s.generation && service->clientAccess
				&& service->clientAccess(serial,true)==videoEpoch;
		} else
#else
		if (videoEpoch) return B_NOT_ALLOWED;
#endif
		{
			rc=service->query(&state,&status);
			authorized=rc==B_OK && state==N150_RENDER_BACKEND_READY && status==B_OK;
		}
#ifdef N150_DESKTOP_MEDIA_FILE
		if (authorized && s.provider) {
#ifdef N150_DESKTOP_LIVE_PORTS
			authorized=file==s.provider;
#endif
			authorized=authorized && s.publisher==service && s.currentOffer();
		}
#endif
		if (!authorized || (s.engine && !s.currentEngine(service))) {
			s.lost=true;
			return rc!=B_OK ? rc : B_NOT_ALLOWED;
		}
		rc=s.dispatch(q,uintptr_t(user));
		if (rc!=B_OK) return rc;
		rc=user_memcpy(user,&q,sizeof(q));
		// In particular, never repeat a submitted picture after an
		// ambiguous reply. fd teardown still knows the private context.
		if (rc!=B_OK) s.lost=true;
		return rc;
	}

	static status_t release(MediaSession*& s)
	{
		if (!s) return B_OK;
		if (s->binding.context) {
			const auto rc=s->unbind();
			if (rc!=B_OK) return rc;
		}
#ifdef N150_DESKTOP_MEDIA_FILE
		if (s->provider) {
			delete s;
			s=nullptr;
			return B_OK;
		}
#endif
		// Once unbound there is no hardware reference. put_module
		// consumes ours even on an uninit error. Never put it twice.
		delete s;
		s=nullptr;
		return put_module(RENKU_N150_VCS_IDR);
	}

private:
#ifdef N150_DESKTOP_MEDIA_FILE
	const n150_render_service_info* publisher=nullptr;
	const MediaFileProvider* provider=nullptr;
	MediaOffer offer{};
	MediaChannel channel{};
	bool submitted=false;
	// HCP and tile READ are synchronous and serialized by this file's
	// lock. Reuse a single exact-sized snapshot until unbind, never a
	// mapping of the active DPB. Every return path scrubs it after use.
	uint8_t* readback=nullptr;
	size_t readbackSize=0;
	uint8_t* snapshot(size_t size)
	{
		if (readback) return size==readbackSize ? readback:nullptr;
		if (size && (readback=static_cast<uint8_t*>(malloc(size)))) readbackSize=size;
		return readback;
	}
	void scrub()
	{
		memset(readback,0,readbackSize);
	}
	void dropSnapshot()
	{
		if (readback) free(readback);
		readback=nullptr;
		readbackSize=0;
	}
	bool currentOffer() const
	{
		MediaOffer now{};
		return
#ifndef N150_DESKTOP_LIVE_PORTS
			publisher->media==provider &&
#endif
			provider->query(offer.serial,offer.epoch,now)
			&& now.same(offer);
	}
	// Copyin and detiling may take time. Revalidate the actual delegation
	// before entering the owner or returning a snapshot. The final LOAD
	// still requires its own authorization under the platform pin.
	bool retained() const
	{
		return publisher->clientAccess && publisher->clientAccess(offer.serial,true)==offer.epoch
			&& currentOffer();
	}
#endif
	VideoEngine* engine;
	uint64_t generation;
	AvcIdrQueue::Binding binding{};
	struct Target { uint64_t sequence; bool visible; } targets[RENKU_VLD_MAX_TARGETS]{};
	uint32_t nextContext=0;
	bool lost=false,delegated=false;
	MediaSession(VideoEngine* e,uint64_t g,uint32_t serial) : engine(e),generation(g)
	{
		binding.owner=uint64_t(serial)<<32;
	}
	static status_t acquire(MediaSession*& out,n150_render_service_info* service,
		uint32_t serial,[[maybe_unused]] uint64_t epoch,
		[[maybe_unused]] const MediaFileProvider* p)
	{
#ifdef N150_DESKTOP_MEDIA_FILE
		if (epoch) {
#ifndef N150_DESKTOP_LIVE_PORTS
			p=service->media;
#endif
			MediaOffer now{};
			if (!p || !p->query(serial,epoch,now)) return B_NOT_SUPPORTED;
			out=new(std::nothrow) MediaSession(nullptr,epoch,serial);
			if (!out) return B_NO_MEMORY;
			out->publisher=service;
			out->provider=p;
			out->offer=now;
			return B_OK;
		}
		// A display client may not borrow a delegated file's AVC module.
#ifdef N150_DESKTOP_LIVE_PORTS
		if (__atomic_load_n(&service->allowVideoClient,__ATOMIC_ACQUIRE)) return B_NOT_ALLOWED;
#else
		if (service->media) return B_NOT_ALLOWED;
#endif
#endif
		module_info* info=nullptr;
		auto rc=get_module(RENKU_N150_VCS_IDR,&info);
		if (rc!=B_OK) return B_NOT_SUPPORTED;
		auto* e=reinterpret_cast<VideoEngine*>(info);
		if (!e || !info->name || strcmp(info->name,RENKU_N150_VCS_IDR)
			|| !e->generation || !e->bind || !e->submit || !e->wait || !e->view || !e->unbind) {
			put_module(RENKU_N150_VCS_IDR);
			return B_NOT_SUPPORTED;
		}
		const auto g=e->generation(service);
		if (g) out=new(std::nothrow) MediaSession(e,g,serial);
		if (out) return B_OK;
		put_module(RENKU_N150_VCS_IDR);
		return g ? B_NO_MEMORY : B_NOT_ALLOWED;
	}

	static bool validSpan(uint64_t a,size_t n)
	{
		// 48-bit canonical lower half only, plus the OS user_memcpy
		// checks. Do not let an embedded address refer to kernel data.
		constexpr uint64_t end=uint64_t(1)<<47;
		return a && n && a<end && n<=end-a;
	}
	static bool copyIn(void* dst,uint64_t src,size_t len)
	{
		return validSpan(src,len) && user_memcpy(dst,reinterpret_cast<void*>(src),len)==B_OK;
	}
	// A private AVC queue belongs to the same retained display peer as
	// HCP. Serialize every engine entry, including final fd recovery,
	// without nesting the service mutex inside the VCS lock.
	template<class Result,class Action>
	Result avc([[maybe_unused]] bool recovery,[[maybe_unused]] Result denied,Action run) const
	{
#ifdef N150_DESKTOP_MEDIA_FILE
		if (provider) {
			if (!channel.ticket || !channel.enter || !channel.leave
				|| !channel.enter(channel.ticket,recovery)) return denied;
			const auto rc=run();
			channel.leave(channel.ticket);
			return rc;
		}
#endif
		return run();
	}
	bool currentEngine(const n150_render_service_info* service) const
	{
		return avc(false,false,[&]{ return engine->generation(service)==generation; });
	}
	bool lowDelay() const
	{
		return engine->lowDelay && avc(false,false,[&]{ return engine->lowDelay(generation); });
	}
	status_t bind(renku_vld_control& q)
	{
		const auto& x=q.in;
		if (x.context || x.target || x.sequence || x.timeout_ns || !x.count
			|| x.count>RENKU_VLD_MAX_TARGETS || x.bytes!=4*x.count) return B_BAD_VALUE;
#ifdef N150_DESKTOP_MEDIA_FILE
		if (provider) {
			const uint32_t align=
#ifdef N150_DESKTOP_TILE_FILE
				offer.tiles() ? 8:
#endif
				offer.hcp() ? 8:16;
			if (!x.profile || (x.profile&(x.profile-1)) || !(offer.profiles&x.profile)
				|| !x.width || x.width>offer.width || !x.height || x.height>offer.height
				|| x.width%align || x.height%align || x.count>offer.targets
#ifdef N150_DESKTOP_TILE_FILE
				|| (offer.tiles() && x.count<2)
#endif
				|| (offer.hcp() && x.count<3) || (x.profile==RENKU_AVC_HIGH_IP && x.count<2))
				return B_BAD_VALUE;
		} else
#endif
		if ((x.profile!=RENKU_AVC_HIGH_IDR && (x.profile!=RENKU_AVC_HIGH_IP
				|| x.count<2 || !lowDelay())) || !x.width || !x.height
			|| x.width>AvcMfx::maxWidth || x.height>AvcMfx::maxHeight
			|| x.width%16 || x.height%16) return B_BAD_VALUE;
		if (binding.context || nextContext==UINT32_MAX) return B_BUSY;
		if (!copyIn(binding.targets,x.address,x.bytes)) return B_BAD_DATA;
		for (unsigned i=0;i<x.count;++i) {
			const auto id=binding.targets[i];
			if (!id || id==UINT32_MAX) return B_BAD_VALUE;
			for (unsigned j=0;j<i;++j) if (binding.targets[j]==id) return B_BAD_VALUE;
		}
		binding.lowDelay=x.profile==RENKU_AVC_HIGH_IP;
		binding.width=x.width;
		binding.height=x.height;
		binding.count=x.count;
		binding.context=binding.owner|++nextContext;
#ifdef N150_DESKTOP_MEDIA_FILE
		if (provider) {
			const auto rc=provider->begin(provider->cookie,offer,binding,x.profile,channel);
			bool wantAvc=!offer.hcp();
#ifdef N150_DESKTOP_TILE_FILE
			wantAvc=wantAvc && !offer.tiles();
			if (rc==B_OK && bool(channel.tile)!=offer.tiles()) {
				lost=true;
				return B_BAD_DATA;
			}
#endif
			if (rc!=B_OK || !channel.token || bool(channel.parser)!=offer.hcp()
				|| bool(channel.avc)!=wantAvc) {
				lost=true;
				return rc==B_OK ? B_BAD_DATA:rc;
			}
#ifdef N150_DESKTOP_TILE_FILE
			tileProfile=offer.tiles() ? x.profile:0;
#endif
			engine=channel.avc;
			if (engine && (!engine->generation || !engine->bind || !engine->submit
				|| !engine->wait || !engine->view || !engine->unbind || !engine->lowDelay
				|| !lowDelay())) {
				engine=nullptr;
				lost=true;
				return B_NOT_ALLOWED;
			}
		}
#endif
		if (engine) {
			const auto rc=avc(false,status_t(B_NOT_ALLOWED),[&]{ return engine->bind(generation,binding); });
			if (rc!=B_OK) { lost=true; return rc; }
		}
		q.out.context=binding.context;
		return B_OK;
	}
	status_t unbind()
	{
		if (engine) {
			const auto rc=avc(true,status_t(B_NOT_ALLOWED),[&]{ return engine->unbind(generation,binding.owner,binding.context); });
			if (rc!=B_OK) { lost=true; return rc; }
		}
#ifdef N150_DESKTOP_MEDIA_FILE
		if (provider) {
			dropSnapshot();
			// A detached VCS owner cannot be reattached in the same epoch.
			// Retry only the unpaid release steps, even on a different team.
			lost=true;
			engine=nullptr;
			if (channel.token) {
				const auto rc=provider->end(channel.token,submitted);
				if (rc!=B_OK) return rc;
				channel={};
			}
		}
#endif
		binding.context=0;
		binding.lowDelay=false;
		binding.count=0;
		binding.previous=0;
		memset(binding.targets,0,sizeof(binding.targets));
		memset(targets,0,sizeof(targets));
		return B_OK;
	}

	status_t submit(renku_vld_control& q,Target& target)
	{
		auto& x=q.in;
#ifdef N150_DESKTOP_MEDIA_FILE
		if (channel.parser) {
			auto& parser=*channel.parser;
			if (parser.front()) return B_BUSY;
			if (parser.stage(q,generation,copyIn)!=HevcHcp::Result::Staged) return B_BAD_DATA;
			// HCP exposes only the latest picture before the next SUBMIT.
			memset(targets,0,sizeof(targets));
			target={x.sequence,false};
			const auto rc=retained() ? provider->submitHcp(channel.token):B_NOT_ALLOWED;
			if (rc!=B_OK) lost=true;
			return rc;
		}
#endif
		// Both diagnostic profiles keep the private 1 MiB limit.
		const auto profile=binding.lowDelay ? RENKU_AVC_HIGH_IP:RENKU_AVC_HIGH_IDR;
		if (x.profile!=profile || !x.bytes || x.bytes>1024*1024)
			return B_BAD_VALUE;
		// The qualification queue has one in-flight job across all targets.
		// Reject backpressure before staging, advancing the sequence or
		// invalidating a different target's last completed picture.
		for (unsigned i=0;i<binding.count;++i)
			if (targets[i].sequence && !targets[i].visible) return B_BUSY;
		auto* nal=static_cast<uint8_t*>(malloc(x.bytes));
		if (!nal) return B_NO_MEMORY;
		auto* queue=new(std::nothrow) AvcIdrQueue(binding,nal,x.bytes);
		auto* commands=new(std::nothrow) AvcMfx;
		status_t rc=B_NO_MEMORY;
		if (queue && commands) {
			rc=B_BAD_DATA;
			// Narrow profile, same fixed 1.22 picture wire format.
			x.profile=RENKU_AVC_HIGH;
			const auto result=queue->stage(q,copyIn);
			x.profile=profile;
			if (result==AvcIdrQueue::Result::Staged && commands->encode(*queue)) {
				binding.previous=x.sequence;
				target={x.sequence,false};
#ifdef N150_DESKTOP_MEDIA_FILE
				if (provider && !retained()) rc=B_NOT_ALLOWED;
				else
#endif
				rc=avc(false,status_t(B_NOT_ALLOWED),[&]{
					return engine->submit(generation,*queue->front(),*commands,nal);
				});
				if (rc!=B_OK) lost=true;
			}
		}
		delete commands;
		delete queue;
		memset(nal,0,x.bytes);
		free(nal);
		return rc;
	}

	status_t wait(const VideoTag& tag,Target& t,renku_vld_control& q)
	{
		if (q.in.address || q.in.bytes) return B_BAD_VALUE;
		if (t.visible) { q.out.result=RENKU_VLD_VISIBLE; return B_OK; }
		constexpr uint64_t limit=250000000;
		VideoCompletion c{};
		const auto ns=q.in.timeout_ns<limit ? q.in.timeout_ns:limit;
		const auto rc=
#ifdef N150_DESKTOP_MEDIA_FILE
			channel.parser ? provider->waitHcp(channel.token,tag,ns,c):
#endif
			avc(false,status_t(B_NOT_ALLOWED),[&]{ return engine->wait(generation,tag,ns,c); });
		if (rc!=B_OK || !c.tag.equals(tag) || (c.result!=RENKU_VLD_PENDING
			&& c.result!=RENKU_VLD_RETIRED_ERROR && c.result!=RENKU_VLD_VISIBLE)) {
			lost=true;
			return rc==B_OK ? B_BAD_DATA : rc;
		}
		t.visible=c.result==RENKU_VLD_VISIBLE;
		lost=c.result==RENKU_VLD_RETIRED_ERROR;
		q.out.result=c.result;
		return B_OK;
	}

	status_t read(const VideoTag& tag,const Target& t,renku_vld_control& q,uintptr_t control)
	{
		const auto& x=q.in;
		const size_t w=binding.width,h=binding.height;
		if (!t.visible) return B_BUSY;
		size_t pitchBytes=w;
#ifdef N150_DESKTOP_MEDIA_FILE
		if (channel.parser && channel.parser->binding().profile==RENKU_HEVC_MAIN10) pitchBytes*=2;
#endif
		if (x.timeout_ns || x.bytes!=pitchBytes*h*3/2 || !validSpan(x.address,x.bytes)
			|| (x.address<control+sizeof(q) && x.address+x.bytes>control)) return B_BAD_VALUE;
#ifdef N150_DESKTOP_MEDIA_FILE
		if (channel.parser) {
			const uint32_t row=pitchBytes;
			const LinearSurface l{x.bytes,0,row*h,uint32_t(w),uint32_t(h),row,row,row!=w};
			auto* data=snapshot(x.bytes);
			if (!data) return B_NO_MEMORY;
			const auto rc=provider->readHcp(channel.token,tag,l,data,x.bytes) && retained()
				? user_memcpy(reinterpret_cast<void*>(x.address),data,x.bytes):B_BAD_DATA;
			scrub();
			if (rc!=B_OK) { lost=true; return rc; }
			q.out.bytes=x.bytes;
			return B_OK;
		}
#endif
		VideoView v{};
		const auto rc=avc(false,status_t(B_NOT_ALLOWED),[&]{ return engine->view(generation,tag,v); });
		const size_t pitch=v.pitch;
		if (rc!=B_OK || !v.tag.equals(tag) || !v.base || pitch<w
			|| pitch*(h-1)+w>v.uv || v.uv>v.bytes || pitch*(h/2-1)+w>v.bytes-v.uv
			|| uintptr_t(v.base)>UINTPTR_MAX-v.bytes) {
			lost=true;
			return rc==B_OK ? B_BAD_DATA : rc;
		}
		// In the private IDR diagnostic path the VCS target is uncompressed
		// Intel Y-tiled NV12. Detile one line on the heap for READ only.
		// The lifetime of the view is held by this context under the fd lock.
		if (v.tileY && (pitch%128 || v.uv%(32*pitch)
			|| ((h+31)&~size_t(31))*pitch>v.uv
			|| ((h/2+31)&~size_t(31))*pitch>v.bytes-v.uv)) {
			lost=true;
			return B_BAD_DATA;
		}
#ifdef N150_DESKTOP_MEDIA_FILE
		if (provider && !retained()) { lost=true; return B_NOT_ALLOWED; }
#endif
		auto* row=v.tileY ? static_cast<uint8_t*>(malloc(w)):nullptr;
		if (v.tileY && !row) return B_NO_MEMORY;
		for (size_t y=0;y<h+h/2;++y) {
			const auto* plane=v.base+(y<h ? 0:v.uv);
			const size_t line=y<h ? y:y-h;
			if (v.tileY) v.unpackYTileLine(row,w,line,y>=h);
			const auto r=user_memcpy(reinterpret_cast<void*>(x.address+w*y),
				v.tileY ? row:plane+line*pitch,w);
			if (r!=B_OK) { free(row); lost=true; return r; }
		}
		free(row);
		q.out.bytes=x.bytes;
		return B_OK;
	}

#if defined(N150_DESKTOP_MEDIA_FILE) && defined(N150_DESKTOP_TILE_FILE)
	uint32_t tileProfile=0;
	status_t tileCommand(renku_vld_control& q,uintptr_t control)
	{
		const auto& x=q.in;
		if (!binding.context || !x.sequence || !tileProfile) return B_BAD_VALUE;
		unsigned index=0;
		while (index<binding.count && binding.targets[index]!=x.target) ++index;
		if (index==binding.count) return B_BAD_VALUE;
		const bool input=x.op==RENKU_VLD_SUBMIT;
		const bool output=x.op==RENKU_VLD_READ;
		if (input && (x.profile!=tileProfile || x.width || x.height || x.timeout_ns))
			return B_BAD_VALUE;
		size_t n=0;
		uint8_t* data=nullptr;
		if (output) {
			const bool ten=tileProfile==RENKU_VP9_2 || tileProfile==RENKU_AV1_MAIN10;
			n=size_t(binding.width)*binding.height*3/(ten ? 1:2);
			if (x.bytes!=n || !validSpan(x.address,n) || x.timeout_ns
				|| (x.address<control+sizeof(q) && x.address+n>control)) return B_BAD_VALUE;
			data=snapshot(n);
			if (!data) return B_NO_MEMORY;
		}
		// NativeTileFile checks the full ticket against the resident DPB.
		// A previous frame can be displayed again without resubmitting it.
		auto rc=channel.tile(channel.token,q,control,copyIn,data,n);
		if (rc==B_OK && input) submitted=true;
		if (rc==B_OK && !retained()) rc=B_NOT_ALLOWED;
		if (rc==B_OK && output) {
			rc=q.out.bytes==n ? user_memcpy(reinterpret_cast<void*>(x.address),data,n):B_BAD_DATA;
			if (rc!=B_OK) lost=true;
		}
		if (data) scrub();
		if (rc!=B_OK && rc!=B_BUSY && rc!=B_BAD_VALUE) lost=true;
		return rc;
	}
#endif
	status_t dispatch(renku_vld_control& q,uintptr_t control)
	{
		const auto& x=q.in;
		if (x.op==RENKU_VLD_LIMITS) {
			if (binding.context) return B_BUSY;
#ifdef N150_DESKTOP_MEDIA_FILE
			if (provider) {
				q.out={binding.owner,0,0,0,RENKU_VLD_OK,offer.profiles,offer.width,offer.height,0};
				return B_OK;
			}
#endif
			const unsigned profiles=RENKU_AVC_HIGH_IDR|(lowDelay() ? unsigned(RENKU_AVC_HIGH_IP):0u);
			q.out={binding.owner,0,0,0,RENKU_VLD_OK,profiles,
				AvcMfx::maxWidth,AvcMfx::maxHeight,0};
			return B_OK;
		}
		if (x.owner!=binding.owner || x.context!=binding.context) return B_NOT_ALLOWED;
#if defined(N150_DESKTOP_MEDIA_FILE) && defined(N150_DESKTOP_TILE_FILE)
		if (channel.tile && (x.op==RENKU_VLD_SUBMIT || x.op==RENKU_VLD_WAIT || x.op==RENKU_VLD_READ))
			return tileCommand(q,control);
#endif
		if (x.op==RENKU_VLD_SUBMIT) {
			// stage() verifies the *empty* output before copying any part.
			for (unsigned i=0;i<binding.count;++i) if (binding.targets[i]==x.target) {
				const auto rc=submit(q,targets[i]);
				if (rc!=B_OK) return rc;
#ifdef N150_DESKTOP_MEDIA_FILE
				submitted=true;
#endif
				q.out={x.owner,x.context,x.sequence,x.target,RENKU_VLD_OK,0,0,0,0};
				return B_OK;
			}
			return B_BAD_VALUE;
		}
		q.out={x.owner,x.context,x.sequence,x.target,RENKU_VLD_OK,0,0,0,0};
		if (x.op==RENKU_VLD_BIND) return bind(q);
		if (!binding.context || x.profile || x.width || x.height || x.count) return B_BAD_VALUE;
		if (x.op==RENKU_VLD_UNBIND) {
			if (x.sequence || x.target || x.address || x.bytes || x.timeout_ns) return B_BAD_VALUE;
			return unbind();
		}
		for (unsigned i=0;i<binding.count;++i) if (binding.targets[i]==x.target) {
			auto& t=targets[i];
			if (!x.sequence || x.sequence!=t.sequence) return B_BAD_VALUE;
			const VideoTag tag{x.owner,x.context,x.sequence,x.target};
			if (x.op==RENKU_VLD_WAIT) return wait(tag,t,q);
			if (x.op==RENKU_VLD_READ) return read(tag,t,q,control);
			break;
		}
		return B_BAD_VALUE;
	}
};
}
#endif
