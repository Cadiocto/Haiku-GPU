// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RENDER_MEDIA_SESSION_H
#define RENKU_RUN002_RENDER_MEDIA_SESSION_H
#include "NativeRenderService.h"
#include "RenderAvcMfx.h"
#include <new>
#ifdef __HAIKU__
#include <util/kernel_cpp.h>
#endif
#include <stdlib.h>

// Private IDR qualification only. Do not set MEDIA_QUERY H264 on the
// strength of a single-picture subset. Full playback requires a DPB.
#define RENKU_N150_VCS_IDR "generic/n150_offscreen_review/vcs_avc_idr/v1"
namespace n150_media {

struct VideoTag {
	uint64_t owner,context,sequence;
	uint32_t target;
	bool equals(const VideoTag& t) const
	{
		return owner==t.owner && context==t.context && sequence==t.sequence && target==t.target;
	}
};
struct VideoCompletion {
	VideoTag tag;
	uint32_t result;
};
struct VideoView {
	VideoTag tag;
	const uint8_t* base;
	size_t bytes,uv;
	uint32_t pitch;
	bool tileY=false;
};

// Owned by the same module as render_service. The provider must revalidate
// the binding and VT-d lease on every call. No user pointer crosses this
// interface. The provider copies all input synchronously into its own VM,
// and pins the completed NV12 view through its next operation on
// that context. unbind is idempotent and can only succeed after retirement.
struct VideoEngine {
	module_info info;
	// Discovery cannot arm the GPU. Only a qualified 46D4 owner may
	// return a nonzero, stable lifetime token for this exact service.
	uint64_t (*generation)(const n150_render_service_info*);
	status_t (*bind)(uint64_t generation,const AvcIdrQueue::Binding&);
	status_t (*submit)(uint64_t generation,const AvcIdrQueue::Frame&,
		const AvcMfx&,const uint8_t* nal);
	status_t (*wait)(uint64_t generation,const VideoTag&,uint64_t ns,VideoCompletion&);
	status_t (*view)(uint64_t generation,const VideoTag&,VideoView&);
	status_t (*unbind)(uint64_t generation,uint64_t owner,uint64_t context);
};

class MediaSession {
public:
	// Serialized by the render session lock. Only LIMITS acquires a
	// reference. A missing video module never changes render ownership.
	static status_t control(MediaSession*& session,n150_render_service_info* service,
		uint32_t serial,void* user,size_t size)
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
				rc=acquire(session,service,serial);
				if (rc!=B_OK) return rc;
			}
		}
		if (!session) return B_NOT_SUPPORTED;
		auto& s=*session;
		if (s.lost) return B_FILE_ERROR;
		uint32_t state=0;
		int32_t status=B_NOT_ALLOWED;
		rc=service->query(&state,&status);
		if (rc!=B_OK || state!=N150_RENDER_BACKEND_READY || status!=B_OK
			|| s.engine->generation(service)!=s.generation) {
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
		// Once unbound there is no hardware reference. put_module
		// consumes ours even on an uninit error. Never put it twice.
		delete s;
		s=nullptr;
		return put_module(RENKU_N150_VCS_IDR);
	}

private:
	VideoEngine* engine;
	uint64_t generation;
	AvcIdrQueue::Binding binding{};
	struct Target { uint64_t sequence; bool visible; } targets[RENKU_VLD_MAX_TARGETS]{};
	uint32_t nextContext=0;
	bool lost=false;
	MediaSession(VideoEngine* e,uint64_t g,uint32_t serial) : engine(e),generation(g)
	{
		binding.owner=uint64_t(serial)<<32;
	}
	static status_t acquire(MediaSession*& out,n150_render_service_info* service,
		uint32_t serial)
	{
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
	status_t bind(renku_vld_control& q)
	{
		const auto& x=q.in;
		if (x.context || x.target || x.sequence || x.timeout_ns || !x.count
			|| x.count>RENKU_VLD_MAX_TARGETS || x.bytes!=4*x.count
			|| x.profile!=RENKU_AVC_HIGH_IDR || !x.width || !x.height
			|| x.width>AvcMfx::maxWidth || x.height>AvcMfx::maxHeight
			|| x.width%16 || x.height%16) return B_BAD_VALUE;
		if (binding.context || nextContext==UINT32_MAX) return B_BUSY;
		if (!copyIn(binding.targets,x.address,x.bytes)) return B_BAD_DATA;
		for (unsigned i=0;i<x.count;++i) {
			const auto id=binding.targets[i];
			if (!id || id==UINT32_MAX) return B_BAD_VALUE;
			for (unsigned j=0;j<i;++j) if (binding.targets[j]==id) return B_BAD_VALUE;
		}
		binding.width=x.width;
		binding.height=x.height;
		binding.count=x.count;
		binding.context=binding.owner|++nextContext;
		const auto rc=engine->bind(generation,binding);
		if (rc!=B_OK) { lost=true; return rc; }
		q.out.context=binding.context;
		return B_OK;
	}
	status_t unbind()
	{
		const auto rc=engine->unbind(generation,binding.owner,binding.context);
		if (rc!=B_OK) { lost=true; return rc; }
		binding.context=0;
		binding.count=0;
		binding.previous=0;
		memset(binding.targets,0,sizeof(binding.targets));
		memset(targets,0,sizeof(targets));
		return B_OK;
	}

	status_t submit(renku_vld_control& q,Target& target)
	{
		auto& x=q.in;
		// A diagnostic IDR is bounded independently of the VA wire maximum.
		if (x.profile!=RENKU_AVC_HIGH_IDR || !x.bytes || x.bytes>1024*1024)
			return B_BAD_VALUE;
		if (target.sequence && !target.visible) return B_BUSY;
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
			x.profile=RENKU_AVC_HIGH_IDR;
			if (result==AvcIdrQueue::Result::Staged && commands->encode(*queue)) {
				binding.previous=x.sequence;
				target={x.sequence,false};
				rc=engine->submit(generation,*queue->front(),*commands,nal);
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
		const auto rc=engine->wait(generation,tag,q.in.timeout_ns<limit ? q.in.timeout_ns : limit,c);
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
		if (x.timeout_ns || x.bytes!=w*h*3/2 || !validSpan(x.address,x.bytes)
			|| (x.address<control+sizeof(q) && x.address+x.bytes>control)) return B_BAD_VALUE;
		VideoView v{};
		const auto rc=engine->view(generation,tag,v);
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
		auto* row=v.tileY ? static_cast<uint8_t*>(malloc(w)):nullptr;
		if (v.tileY && !row) return B_NO_MEMORY;
		for (size_t y=0;y<h+h/2;++y) {
			const auto* plane=v.base+(y<h ? 0:v.uv);
			const size_t line=y<h ? y:y-h;
			if (v.tileY) {
				const auto* tileRow=plane+line/32*pitch*32+(line%32)*16;
				for (size_t x=0;x<w;x+=16)
					memcpy(row+x,tileRow+(x/16)*512,16);
			}
			const auto r=user_memcpy(reinterpret_cast<void*>(x.address+w*y),
				v.tileY ? row:plane+line*pitch,w);
			if (r!=B_OK) { free(row); lost=true; return r; }
		}
		free(row);
		q.out.bytes=x.bytes;
		return B_OK;
	}

	status_t dispatch(renku_vld_control& q,uintptr_t control)
	{
		const auto& x=q.in;
		if (x.op==RENKU_VLD_LIMITS) {
			if (binding.context) return B_BUSY;
			q.out={binding.owner,0,0,0,RENKU_VLD_OK,RENKU_AVC_HIGH_IDR,
				AvcMfx::maxWidth,AvcMfx::maxHeight,0};
			return B_OK;
		}
		if (x.owner!=binding.owner || x.context!=binding.context) return B_NOT_ALLOWED;
		if (x.op==RENKU_VLD_SUBMIT) {
			// stage() verifies the *empty* output before copying any part.
			for (unsigned i=0;i<binding.count;++i) if (binding.targets[i]==x.target) {
				const auto rc=submit(q,targets[i]);
				if (rc!=B_OK) return rc;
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
