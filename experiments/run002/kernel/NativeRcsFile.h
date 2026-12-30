// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_FILE_H
#define RENKU_RUN002_NATIVE_RCS_FILE_H
#include <Drivers.h>
#include <KernelExport.h>
#include <team.h>
#include <vm/vm.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <new>
#include "rcs/IrisReceipts.h"
#include "CopyPacket.h"

#include "NativeRcsProvider.h"

namespace n150_copy {
// Caller holds the session mutex, also for close and teardown. At most
// one outstanding submission per open. This object never lives on stack.
class NativeRcsFile {
public:
	static bool handles(uint32_t op) { return ((op>>8)&255)==0x64; }
	static status_t control(NativeRcsFile*& file,const RcsFileProvider* engine,
		team_id team,uint32_t serial,uint32_t op,void* user,size_t size) {
		if (!team || !serial || team!=team_get_current_team_id()) return B_NOT_ALLOWED;
		if (!handles(op) || !engine || !engine->cookie || !engine->ready || !engine->submit
			|| !engine->observe || !engine->identify || !engine->hardware) return B_NOT_SUPPORTED;
		// Haiku's three-argument ioctl from libdrm and intel_ioctl supplies
		// size=0. Only exact, known opcode constants select a wire layout.
		const size_t wireBytes=(op>>16)&0x3fff;
		if (!userRange(uintptr_t(user),wireBytes) || (size && size!=wireBytes)) return B_BAD_VALUE;
		if (!file) {
			if (!engine->ready(engine->cookie,serial)) return B_NOT_SUPPORTED;
			rcs_file::Hardware hw{};
			rcs_file::Device dev{};
			if (!identify(*engine,dev) || !engine->hardware(engine->cookie,hw)
				|| hw.contextIsolation==engine->fixedSceneOnly
				|| (!hw.timestampHz && !engine->fixedSceneOnly) || hw.timestampHz>INT32_MAX
				|| !hw.dss || hw.dss>6 || !engine->ready(engine->cookie,serial))
				return B_NOT_SUPPORTED;
			uint16_t enabled=0;
			for (unsigned i=0;i<6;++i) {
				if (i>=hw.dss && hw.euMasks[i]) return B_BAD_DATA;
				enabled|=hw.euMasks[i];
			}
			if (!enabled) return B_BAD_DATA;
			auto* storage=malloc(sizeof(NativeRcsFile));
			if (!storage) return B_NO_MEMORY;
			file=new(storage) NativeRcsFile(engine,team,serial,hw);
		}
		if (file->fTeam!=team || file->fEngine!=engine || file->fGeneration!=serial)
			return B_NOT_ALLOWED;
		if (file->fClosing || !file->ready()) return B_NOT_ALLOWED;
		return file->run(op,user);
	}
	static status_t release(NativeRcsFile*& file) {
		if (!file) return B_OK;
		// free() may be the last VFS callback. Give the owner its own
		// bounded dispatch deadline even if no user wait was issued.
		if (file->fLost || !file->progress(INT64_MAX)) return B_BUSY;
		file->fClosing=true;
		if (file->fRetired.cookie && file->fEngine->releaseCompleted) {
			if (!file->fEngine->releaseCompleted(file->fEngine->cookie,file->fRetired))
				return B_BUSY;
			file->fRetired={};
		}
		for (auto& b:file->fBo) if (b.id && file->drop(b)!=B_OK) return B_BUSY;
		file->~NativeRcsFile();
		free(file);
		file=nullptr;
		return B_OK;
	}
private:
	static constexpr unsigned kObjects=256,kFences=128,kContexts=32;
	static constexpr uint64_t kMaxBytes=128u<<20;
	static constexpr unsigned kHandleBits=19;
	static constexpr uint64_t kVmBytes=kVaLimit;
	// Iris queries context 0, duplicates its FD, and assigns this VM to
	// each non-engine context before the first EXECBUFFER2. Keep VM 1
	// local to that open and alive until release, even with no contexts.
	static constexpr uint32_t kDefaultVm=1;
	struct Bo {
		uint32_t id=0,bytes=0;
		void* cpu=nullptr;
		area_id area=-1,view=-1;
		void* address=nullptr;
		bool closing=false;
	};
	struct Context { uint32_t id=0,vm=0,slots=0; };
	struct Sync { uint32_t id=0; bool signaled=false; };
	NativeRcsFile(const RcsFileProvider* engine,team_id team,uint32_t serial,
		const rcs_file::Hardware& hardware)
		: fEngine(engine),fHardware(hardware),fTeam(team),fGeneration(serial) {
		fVms[0].id=kDefaultVm;
	}
	template<class T,size_t N>
	static T* find(T (&items)[N],uint32_t id) {
		for (auto& item:items) if (item.id==id) return &item;
		return nullptr;
	}
	static bool userRange(uint64_t at,uint64_t bytes) {
		constexpr uint64_t limit=UINT64_C(1)<<47;
		return bytes && at>=4096 && at<limit && bytes<=limit-at;
	}
	template<class T> static bool load(T& to,const void* user) {
		return userRange(uintptr_t(user),sizeof(T)) && user_memcpy(&to,user,sizeof(T))==B_OK;
	}
	template<class T> static status_t reply(void* user,const T& from) {
		return user_memcpy(user,&from,sizeof(T));
	}
	template<class T,size_t N>
	static bool array(T (&items)[N],uint64_t ptr,uint32_t n) {
		return ptr && !(ptr%alignof(T)) && n && n<=N && userRange(ptr,n*sizeof(T))
			&& user_memcpy(items,reinterpret_cast<const void*>(ptr),n*sizeof(T))==B_OK;
	}
	bool ready() const { return !fLost && fEngine->ready(fEngine->cookie,fGeneration); }
	bool progress(int64_t until) {
		using namespace rcs_file;
		if (!fPending.cookie) return !fLost;
		if (fLost) return false;
		Ticket done{};
		auto result=fEngine->observe(fEngine->cookie,fPending,until,done);
		if (result==Event::Pending) return false;
		if (result!=Event::Completed || done.generation!=fPending.generation
			|| done.sequence!=fPending.sequence || done.cookie!=fPending.cookie
			|| !ready()) { fLost=true; return false; }
		// Iris may close a handle immediately after submission. File-local
		// names never repeat. The kernel retains referenced storage until
		// the provider has evicted the job and copied back writable data.
		for (auto& b:fBo) if (b.closing && drop(b)!=B_OK) { fLost=true; return false; }
		for (unsigned i=0;i<fFenceCount;++i) {
			auto* fence=find(fSync,fFences[i].id);
			if (fence && fFences[i].flags==2) fence->signaled=true;
		}
		fBindingCount=fFenceCount=0;
		fCompleted=done.sequence;
		fRetired=done;
		fPending={};
		return true;
	}
	status_t unmap(Bo& b) {
		if (b.view<0) return B_OK;
		auto rc=vm_change_clones_to_null_areas(b.area);
		if (rc!=B_OK) return rc;
		area_info info{};
		if (get_area_info(b.view,&info)==B_OK && info.team==fTeam && info.address==b.address) {
			rc=vm_delete_area(fTeam,b.view,true);
			if (rc!=B_OK && get_area_info(b.view,&info)==B_OK
				&& info.team==fTeam && info.address==b.address) return rc;
		}
		b.view=-1;
		b.address=nullptr;
		return B_OK;
	}
	status_t drop(Bo& b) {
		if (unmap(b)!=B_OK || delete_area(b.area)!=B_OK) return B_BUSY;
		fBytes-=b.bytes;
		b={};
		return B_OK;
	}
	status_t create(void* user) {
		rcs_file::Gem req{};
		if (!load(req,user) || req.handle || req.pad || !req.size
			|| req.size>kMaxBytes-fBytes || fNextBo>=(1u<<kHandleBits)-1) return B_BAD_VALUE;
		auto* b=find(fBo,0);
		if (!b) return B_BUSY;
		req.size=(req.size+4095)&~UINT64_C(4095);
		void* cpu=nullptr;
		const auto id=create_area("N150 GEM staging",&cpu,B_ANY_KERNEL_ADDRESS,req.size,
			B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
		if (id<0) return id;
		req.handle=++fNextBo;
		*b={req.handle,uint32_t(req.size),cpu,id,-1,nullptr};
		fBytes+=req.size;
		if (!cpu) return drop(*b)==B_OK ? B_BAD_DATA:B_BUSY;
		memset(cpu,0,req.size);
		auto rc=reply(user,req);
		if (rc!=B_OK && drop(*b)!=B_OK) { fLost=true; return B_BUSY; }
		return rc;
	}
	uint64_t offset(const Bo& b) const { return ((uint64_t(fGeneration)<<kHandleBits)|b.id); }
	status_t map(void* user) {
		rcs_file::CpuMap req{};
		if (!load(req,user) || req.area || req.address || (req.flags&~1u)) return B_BAD_VALUE;
		for (auto& b:fBo) if (b.id && offset(b)==(req.offset>>12) && !(req.offset&4095)) {
			if (b.closing || b.view>=0 || req.size!=b.bytes) return B_BAD_VALUE;
			if (busy(b.id)) return B_BUSY;
			b.view=vm_clone_area(fTeam,"N150 GEM CPU view",&b.address,B_RANDOMIZED_ANY_ADDRESS,
				B_READ_AREA|B_KERNEL_AREA|((req.flags&1)?unsigned(B_WRITE_AREA):0u),
				REGION_NO_PRIVATE_MAP,b.area,true);
			if (b.view<0) return b.view;
			req.area=b.view;
			req.address=uintptr_t(b.address);
			auto rc=req.address ? reply(user,req):status_t(B_BAD_DATA);
			if (rc!=B_OK && unmap(b)!=B_OK) { fLost=true; return B_BUSY; }
			return rc;
		}
		return B_BAD_VALUE;
	}
	status_t wait(void* user) {
		rcs_file::SyncWait req{};
		if (!load(req,user) || req.pad || req.hint || (req.flags&~3u)
			|| !array(fIds,req.ids,req.count)) return B_BAD_VALUE;
		for (unsigned i=0;i<req.count;++i)
			if (!fIds[i] || !find(fSync,fIds[i])) return B_BAD_VALUE;
		const bool all=req.flags&1;
		for (unsigned pass=0;pass<2;++pass) {
			unsigned i=0;
			while (i<req.count && find(fSync,fIds[i])->signaled==all) ++i;
			if ((i==req.count)==all) {
				req.first=all ? 0:i;
				return reply(user,req);
			}
			if (pass || !fPending.cookie || !progress(req.until)) break;
		}
		return fLost ? B_BAD_DATA:expired();
	}
	static status_t expired() {
#ifdef B_FROM_POSIX_ERROR
		return B_FROM_POSIX_ERROR(ETIME);
#else
		return -ETIME;
#endif
	}
	uint32_t busy(uint32_t handle) const {
		if (fPending.cookie) for (unsigned i=0;i<fBindingCount;++i)
			if (fBindings[i].handle==handle)
				return (1u<<16)|unsigned(fBindings[i].writable);
		return 0;
	}
	status_t waitObject(void* user) {
		rcs_file::Timeout t{};
		if (!load(t,user) || !t.handle || t.flags) return B_BAD_VALUE;
		const auto* b=find(fBo,t.handle);
		if (!b || b->closing) return B_BAD_VALUE;
		if (!busy(t.handle)) return reply(user,t);
		int64_t before=0,limit=0;
		if (t.relativeNs<0) limit=INT64_MAX;
		if (t.relativeNs>0) {
			if (!fEngine->clockNs) return B_NOT_SUPPORTED;
			before=fEngine->clockNs(fEngine->cookie);
			if (before<0) return B_BAD_DATA;
			limit=t.relativeNs>INT64_MAX-before ? INT64_MAX:before+t.relativeNs;
		}
		const bool done=progress(limit);
		if (fLost || !ready()) return B_BAD_DATA;
		if (t.relativeNs>0) {
			const auto after=fEngine->clockNs(fEngine->cookie);
			if (after<before) return B_BAD_DATA;
			t.relativeNs=after>=limit ? 0:limit-after;
		}
		const auto rc=reply(user,t);
		return rc!=B_OK || done ? rc:expired();
	}
	// Per-open signals in reader render/compute, writer render/compute
	// order. The compute signals survive across frames. A reset, user
	// signal, VM reassignment or object destruction breaks this proof.
	void invalidateDependency(uint32_t id) {
		for (auto& signal:fSharedSignals) if (signal==id) signal=0;
	}
	void forgetSharedContext(uint32_t context) {
		if (fSharedContexts[0]==context || fSharedContexts[1]==context)
			fSharedThrough=0;
	}
	bool sharedFences(const rcs_file::Job& j) const {
		if (j.slot || j.sequence<5 || j.sequence>35 || fSharedThrough!=fSubmitted
			|| fCompleted!=fSubmitted || fRetired.sequence!=fCompleted
			|| fRetired.generation!=fGeneration || !fRetired.cookie
			|| j.vm!=fSharedVm || fFences[0].flags!=2 || !fLastSignal) return false;
		const unsigned side=(j.sequence&1) ? 0:1;
		if (j.context!=fSharedContexts[side]) return false;
		for (auto id:fSharedSignals) if (!id || id>=fFences[0].id) return false;
		const unsigned own=2*side,peer=2-own;
		// In all eight Iris #35 series each render waits on the peer's
		// render and compute signals, then its own preceding render.
		// Only the first reader follows compute rather than render.
		if (fLastSignal!=fSharedSignals[peer+unsigned(j.sequence==5)]) return false;
		for (unsigned i=0;i<3;++i) {
			const auto& wait=fFences[i+1];
			if (wait.flags!=1 || wait.id!=fSharedSignals[i==2 ? own:peer+i]) return false;
		}
		return true;
	}
	void rememberShared(const rcs_file::Job& j,unsigned fences) {
		if (fSharedThrough+1!=j.sequence || !fLastSignal || j.sequence>35) return;
		if (j.sequence<=4) {
			if (fences!=1 || j.slot!=(j.sequence-1)%2) return;
			const unsigned side=unsigned(j.sequence>2);
			if (j.sequence==1) fSharedVm=j.vm;
			if (fSharedVm!=j.vm) return;
			if (!j.slot) {
				if (side && fSharedContexts[0]==j.context) return;
				fSharedContexts[side]=j.context;
			} else if (fSharedContexts[side]!=j.context) return;
			fSharedSignals[j.sequence-1]=fLastSignal;
		} else {
			if (fences!=4 || !j.previousCookie || j.slot) return;
			fSharedSignals[(j.sequence&1) ? 0:2]=fLastSignal;
		}
		++fSharedThrough;
	}
	status_t exec(void* user) {
		using namespace rcs_file;
		ExecBuffer req{};
		// Iris puts the batch first and soft-pins every BO. No relocations,
		// unprivileged register access, arbitrary engines or extensions.
		constexpr uint64_t flags=(1u<<11)|(1u<<12)|(1u<<18),fenceArray=1u<<19;
		constexpr uint64_t ringMask=0x3f; // I915_EXEC_RING_MASK
		if (!load(req,user) || (req.flags&~(ringMask|fenceArray))!=flags
			|| req.start || !req.bytes || req.bytes%8 || req.dr1 || req.dr4 || req.reserved
			|| !req.context || req.context>UINT32_MAX || fSubmitted==UINT64_MAX
			|| !array(fObjects,req.buffers,req.count)) return B_BAD_VALUE;
		auto* ctx=find(fContexts,uint32_t(req.context));
		// With an explicit engine map the low bits are slot indices.
		// Only the legacy path aliases DEFAULT and RENDER unconditionally.
		const auto index=uint32_t(req.flags&ringMask);
		if (!ctx || !ctx->vm || index>1 || (ctx->slots && index>=ctx->slots))
			return B_BAD_VALUE;
		const auto slot=ctx->slots ? index:0u;
		for (unsigned i=0;i<req.count;++i) {
			const auto& o=fObjects[i];
			const auto* b=find(fBo,o.handle);
			if (!o.handle || !b || o.relocs || o.ptr || o.alignment || o.reserved[0]
				|| o.reserved[1] || !o.va || o.va%4096 || o.va>kVmBytes-b->bytes
				|| (o.flags&~UINT64_C(0xc4))!=0x18 || (!i && ((o.flags&4) || req.bytes>b->bytes)))
				return B_BAD_VALUE;
			for (unsigned j=0;j<i;++j) {
				const auto& prev=fBindings[j];
				if (prev.handle==o.handle || (o.va<prev.gpuVa+prev.bytes
					&& prev.gpuVa<o.va+b->bytes)) return B_BAD_VALUE;
			}
			fBindings[i]={o.handle,b->bytes,o.va,bool(o.flags&4),b->cpu};
		}
		if (req.flags&fenceArray) {
			if (!array(fFences,req.fencePtr,req.fences)) return B_BAD_VALUE;
		} else if (req.fencePtr || req.fences) return B_BAD_VALUE;
		for (unsigned i=0;i<req.fences;++i) {
			const auto& f=fFences[i];
			const auto* s=find(fSync,f.id);
			if (!f.id || !s || (f.flags!=1 && f.flags!=2)) return B_BAD_VALUE;
			if (f.flags==1 && !s->signaled) return B_BUSY;
			for (unsigned j=0;j<i;++j) if (fFences[j].id==f.id) return B_BAD_VALUE;
		}
		if (!ready()) return B_NOT_ALLOWED;
		Job job{fGeneration,fSubmitted+1,ctx->id,ctx->vm,req.start,req.bytes,
			req.count,fBindings,slot};
		// Record only an independently retired predecessor. A user signal,
		// reset or a different syncobj cannot attest that dependency. The
		// provider classifies the command form on a private snapshot.
		if (!job.slot && job.sequence>=5) {
			if (req.fences==4 && sharedFences(job)) job.previousCookie=fRetired.cookie;
		} else if (fLastSignal && req.fences==2 && fFences[0].flags==2
			&& fFences[0].id>fLastSignal && fFences[1].flags==1
			&& fFences[1].id==fLastSignal && fSubmitted==fCompleted)
			job.previousCookie=fRetired.cookie;
		Ticket ticket{};
		const auto result=fEngine->submit(fEngine->cookie,job,ticket);
		if (result==Event::Refused && !ticket.cookie) return B_NOT_SUPPORTED;
		if (result!=Event::Queued || ticket.generation!=fGeneration || ticket.sequence!=job.sequence
			|| !ticket.cookie || !ready()) { fLost=true; return B_BAD_DATA; }
		fPending=ticket;
		fSubmitted=job.sequence;
		fLastSignal=req.fences && fFences[0].flags==2 ? fFences[0].id:0;
		// Remember signals only after a successful submit. A wait
		// cannot use it until progress() has verified the ticket.
		for (unsigned i=0;i<req.fences;++i)
			if (fFences[i].flags==2) invalidateDependency(fFences[i].id);
		rememberShared(job,req.fences);
		fFenceCount=req.fences;
		fBindingCount=req.count;
		for (unsigned i=0;i<fFenceCount;++i)
			if (fFences[i].flags==2) find(fSync,fFences[i].id)->signaled=false;
		return B_OK;
	}
	bool contextParams(const rcs_file::Context& c,uint32_t& vm,uint32_t& slots) {
		using namespace rcs_file;
		uint64_t ptr=c.extensions;
		if (!ptr) return !c.flags;
		if (c.flags!=1) return false;
		unsigned seen=0;
		for (unsigned depth=0;ptr && depth<3;++depth) {
			Extension ext{};
			if (ptr%8 || ptr>UINTPTR_MAX-sizeof(ext)
				|| !load(ext,reinterpret_cast<const void*>(ptr))
				|| ext.name || ext.flags || ext.param.id) return false;
			for (auto r:ext.reserved) if (r) return false;
			const auto& p=ext.param;
			if (p.param<8 || p.param>10 || (seen&(1u<<p.param))) return false;
			seen|=1u<<p.param;
			if (p.param==8) {
				if (p.size || p.value) return false;
			} else if (p.param==9) {
				if (p.size || !p.value || p.value>UINT32_MAX || !find(fVms,uint32_t(p.value)))
					return false;
				vm=uint32_t(p.value);
			} else {
				// One RCS0 entry, or two RCS0 aliases for render and compute.
				// No engine extensions, COPY, media or separate compute engine.
				uint32_t map[4]{};
				if ((p.size!=12 && (p.size!=16 || fEngine->fixedSceneOnly))
					|| !array(map,p.value,p.size/4)
					|| map[0] || map[1] || map[2] || map[3]) return false;
				slots=p.size/4-2;
			}
			ptr=ext.next;
		}
		return !ptr;
	}
	static bool identify(const RcsFileProvider& engine,rcs_file::Device& d) {
		return engine.identify(engine.cookie,d) && d.minor>=128 && d.minor<=255 && d.type==2
			&& !d.domain && !d.bus && d.device==2 && !d.function && !d.revision && d.vendor==0x8086
			&& d.id==0x46d4 && d.subvendor==0x1e50 && d.subdevice==0x8039 && d.category==0x30000
			&& !d.reserved[0] && !d.reserved[1];
	}
	static bool text(uint64_t address,uint64_t& capacity,const char* value) {
		const auto length=strlen(value);
		const auto bytes=capacity<length ? capacity:length;
		capacity=length;
		return !bytes || (userRange(address,bytes)
			&& user_memcpy(reinterpret_cast<void*>(address),value,bytes)==B_OK);
	}
	status_t version(void* user) {
		rcs_file::Version v{};
		if (!load(v,user)) return B_BAD_VALUE;
		v.major=1;
		v.minor=v.patch=v.pad=0;
		if (!text(v.name,v.nameLen,"i915") || !text(v.date,v.dateLen,"")
			|| !text(v.desc,v.descLen,"RenkuOS N150 RCS0")) return B_BAD_VALUE;
		return reply(user,v);
	}
	status_t query(void* user) {
		using namespace rcs_file;
		Items req{};
		Item records[1]{};
		if (!load(req,user) || req.flags || !array(records,req.items,req.count)) return B_BAD_VALUE;
		auto& item=records[0];
		if (item.flags || item.size<0) return B_BAD_VALUE;
		Topology topology{};
		Engines engines{};
		const void* output=nullptr;
		unsigned bytes=0;
		switch (item.id) {
			case 1:
				topology.slices=topology.sliceMask=1;
				topology.subslices=uint16_t(fHardware.dss);
				topology.eus=16;
				topology.subOffset=topology.subStride=1;
				topology.euOffset=topology.euStride=2;
				for (unsigned i=0;i<fHardware.dss;++i) {
					topology.euMasks[i]=fHardware.euMasks[i];
					if (topology.euMasks[i]) topology.subMask|=1u<<i;
				}
				output=&topology;
				bytes=offsetof(Topology,euMasks)+fHardware.dss*sizeof(uint16_t);
				break;
			case 2:
				// Expose RCS0 only. No unqualified blitter or media engine.
				engines.count=1;
				output=&engines;
				bytes=sizeof(engines);
				break;
			default:
				return B_NOT_SUPPORTED;
		}
		if (item.size && (unsigned(item.size)<bytes || !userRange(item.data,bytes)
			|| user_memcpy(reinterpret_cast<void*>(item.data),output,bytes)!=B_OK)) return B_BAD_VALUE;
		item.size=int32_t(bytes);
		return reply(reinterpret_cast<void*>(req.items),item);
	}
	status_t info(uint32_t op,void* user) {
		using namespace rcs_file;
		Device d{};
		if (!identify(*fEngine,d) || !ready()) return B_NOT_ALLOWED;
		if (op==Info) {
			d.file[0]=fGeneration;
			d.file[1]=0;
			return reply(user,d);
		}
		if (op==VersionOp) return version(user);
		if (op==GetCap) {
			Cap c{};
			if (!load(c,user)) return B_BAD_VALUE;
			if (c.key!=0x13 && c.key!=0x14) return B_NOT_SUPPORTED;
			c.value=c.key==0x13;
			return reply(user,c);
		}
		if (op==ApertureOp) return reply(user,Aperture{kMaxBytes,kMaxBytes-fBytes});
		if (op==QueryI915) return query(user);
		Get p{};
		if (!load(p,user) || !userRange(p.value,sizeof(int32_t))) return B_BAD_VALUE;
		int32_t value=0;
		switch (p.key) {
			case 4: value=d.id; break;
			case 25: case 26: case 37: case 48: case 49: value=1; break;
			case 50: value=fHardware.contextIsolation ? 1:0; break;
			case 32: value=d.revision; break;
			case 40: value=4; break;
			case 51:
				if (!fHardware.timestampHz) return B_NOT_SUPPORTED;
				value=int32_t(fHardware.timestampHz);
				break;
			case 56: break; // no userptr
			default: return B_NOT_SUPPORTED;
		}
		return reply(reinterpret_cast<void*>(p.value),value);
	}
	status_t run(uint32_t op,void* user) {
		using namespace rcs_file;
		if (op==Info || op==VersionOp || op==GetCap || op==ApertureOp
			|| op==QueryI915 || op==GetI915) return info(op,user);
		if (op==Wait) return wait(user);
		if (op==GemWait) return waitObject(user);
		const bool idle=progress(0);
		if (fLost) return B_BAD_DATA;
		if (op==Query) {
			const n150_gl::RcsReceipt receipt{1,sizeof(receipt),fGeneration,fSubmitted,fCompleted,0,0};
			return reply(user,receipt);
		}
		if (op==RenderTime) {
			Timestamp t{};
			if (!load(t,user) || t.selector!=0x2359) return B_BAD_VALUE;
			if (!fEngine->timestamp) return B_NOT_SUPPORTED;
			t.ticks=0;
			if (!fEngine->timestamp(fEngine->cookie,fGeneration,t.ticks) || !ready())
				return B_BAD_DATA;
			return reply(user,t);
		}
		if (op==Stats) {
			ResetStats s{};
			if (!load(s,user) || s.flags || s.pad || !s.context || !find(fContexts,s.context))
				return B_BAD_VALUE;
			if (!fEngine->resetStats) return B_NOT_SUPPORTED;
			s.counters={};
			if (!fEngine->resetStats(fEngine->cookie,fGeneration,s.context,s.counters)
				|| !ready()) return B_BAD_DATA;
			if (s.counters.active || s.counters.pending) fLost=true;
			return reply(user,s);
		}
		if (op==GemBusy) {
			Pair q{};
			if (!load(q,user) || !q.id) return B_BAD_VALUE;
			const auto* b=find(fBo,q.id);
			if (!b || b->closing) return B_BAD_VALUE;
			q.flags=busy(q.id);
			return reply(user,q);
		}
		// iris_batch.c:_iris_batch_flush resets the batch immediately.
		// GEM_CREATE, mmap, transfer and cache setup for new BOs must
		// work before retirement of the old one. Never overwrite the
		// active binding/fence arrays or return CPU data still pending.
		if (op==Exec || op==ExecWr) {
			// A second submission serializes on the provider's hard
			// dispatch deadline, as in a GEM_WAIT without a user timeout.
			if (!idle && !progress(INT64_MAX)) return fLost ? B_BAD_DATA:B_BUSY;
			return exec(user);
		}
		if (op==Create) return create(user);
		if (op==Map) return map(user);
		if (op==Advise) {
			Advice a{};
			if (!load(a,user) || !a.handle || a.advice>1) return B_BAD_VALUE;
			const auto* b=find(fBo,a.handle);
			if (!b || b->closing) return B_BAD_VALUE;
			// GEM staging remains locked until close. Nothing was purged.
			a.retained=1;
			return reply(user,a);
		}
		if (op==SetCaching) {
			Pair c{};
			if (!load(c,user) || !c.id) return B_BAD_VALUE;
			const auto* b=find(fBo,c.id);
			if (!b || b->closing) return B_BAD_VALUE;
			if (busy(c.id)) return B_BUSY;
			return c.flags==1 ? B_OK:B_NOT_SUPPORTED;
		}
		if (op==SetDomain) {
			Domain d{};
			if (!load(d,user) || !d.handle) return B_BAD_VALUE;
			const auto* b=find(fBo,d.handle);
			if (!b || b->closing) return B_BAD_VALUE;
			if (busy(d.handle)) return B_BUSY;
			// Completed work has already copied back into this CPU-only BO.
			return d.reads==1 && d.write<=1 ? B_OK:B_NOT_SUPPORTED;
		}
		if (op==Unmap) {
			uint64_t address=0;
			if (!load(address,user) || !address) return B_BAD_VALUE;
			for (auto& b:fBo) if (b.id && b.view>=0 && uintptr_t(b.address)==address)
				return unmap(b);
			return B_BAD_VALUE;
		}
		if (op==MmapOffset) {
			Offset q{};
			if (!load(q,user) || !q.handle || q.pad || q.offset || q.extensions
				|| (q.flags!=1 && q.flags!=2)) return B_BAD_VALUE;
			auto* b=find(fBo,q.handle);
			if (!b || b->closing || offset(*b)>uint64_t(INT64_MAX)>>12) return B_BAD_VALUE;
			q.offset=offset(*b)<<12;
			return reply(user,q);
		}
		if (op==Read || op==Write) {
			Transfer x{};
			if (!load(x,user) || !x.handle || x.pad || !userRange(x.data,x.size)) return B_BAD_VALUE;
			auto* b=find(fBo,x.handle);
			if (!b || b->closing || x.size>b->bytes || x.offset>b->bytes-x.size)
				return B_BAD_VALUE;
			if (busy(x.handle)) return B_BUSY;
			auto* data=static_cast<uint8_t*>(b->cpu)+x.offset;
			auto* peer=reinterpret_cast<void*>(x.data);
			return op==Read ? user_memcpy(peer,data,x.size) : user_memcpy(data,peer,x.size);
		}
		if (!idle && op!=SyncCreate && op!=SyncDestroy && op!=Close) return B_BUSY;
		if (op==VmCreate || op==VmDestroy) {
			Vm v{};
			if (!load(v,user) || v.extensions || v.flags) return B_BAD_VALUE;
			if (op==VmDestroy) {
				if (v.id==kDefaultVm) return B_NOT_ALLOWED;
				auto* id=find(fVms,v.id);
				if (!v.id || !id) return B_BAD_VALUE;
				for (const auto& c:fContexts) if (c.vm==v.id) return B_BUSY;
				*id={};
				return B_OK;
			}
			auto* id=find(fVms,0);
			if (v.id || !id || fNextVm==UINT32_MAX) return B_BAD_VALUE;
			v.id=++fNextVm;
			auto rc=reply(user,v);
			if (rc==B_OK) id->id=v.id;
			return rc;
		}
		if (op==ContextExt || op==ContextCreate) {
			rcs_file::Context c{};
			uint32_t vm=0,slots=0;
			if (user_memcpy(&c,user,op==ContextExt ? sizeof(c):sizeof(Pair))!=B_OK
				|| c.id || !contextParams(c,vm,slots)) return B_BAD_VALUE;
			auto* slot=find(fContexts,0);
			if (!slot || fNext==UINT32_MAX) return B_BUSY;
			c.id=++fNext;
			auto rc=user_memcpy(user,&c,op==ContextExt ? sizeof(c):sizeof(Pair));
			if (rc==B_OK) *slot={c.id,vm,slots};
			return rc;
		}
		if (op==SetParam || op==GetParam) {
			Param p{};
			if (!load(p,user) || p.size) return B_BAD_VALUE;
			if (op==GetParam && !p.id && (p.param==3 || p.param==9)) {
				p.value=p.param==3 ? kVmBytes:kDefaultVm;
				return reply(user,p);
			}
			if (!p.id) return B_BAD_VALUE;
			auto* c=find(fContexts,p.id);
			if (!c) return B_BAD_VALUE;
			// No restart or priority override on a lost RCS context.
			if (op==SetParam && !p.value && (p.param==6 || p.param==8)) return B_OK;
			if (p.param!=9) return B_NOT_SUPPORTED;
			if (op==GetParam) { p.value=c->vm; return reply(user,p); }
			if (!p.value || p.value>UINT32_MAX || !find(fVms,uint32_t(p.value))) return B_BAD_VALUE;
			if (c->vm!=p.value) forgetSharedContext(p.id);
			c->vm=uint32_t(p.value);
			return B_OK;
		}
		if (op==Reset || op==Signal) {
			SyncArray a{};
			if (!load(a,user) || a.pad || !array(fIds,a.ids,a.count)) return B_BAD_VALUE;
			for (unsigned i=0;i<a.count;++i)
				if (!fIds[i] || !find(fSync,fIds[i])) return B_BAD_VALUE;
			for (unsigned i=0;i<a.count;++i) {
				invalidateDependency(fIds[i]);
				if (fIds[i]==fLastSignal) fLastSignal=0;
				find(fSync,fIds[i])->signaled=op==Signal;
			}
			return B_OK;
		}
		if (op!=Close && op!=ContextDestroy && op!=SyncCreate && op!=SyncDestroy)
			return B_NOT_SUPPORTED;
		Pair q{};
		if (!load(q,user)) return B_BAD_VALUE;
		if (op==SyncCreate) {
			auto* slot=find(fSync,0);
			if (q.flags>1 || q.id || !slot || fNext==UINT32_MAX) return B_BAD_VALUE;
			q.id=++fNext;
			auto rc=reply(user,q);
			if (rc==B_OK) *slot={q.id,bool(q.flags)};
			return rc;
		}
		if (!q.id || q.flags) return B_BAD_VALUE;
		if (op==Close) {
			auto* b=find(fBo,q.id);
			if (!b || b->closing) return B_BAD_VALUE;
			if (!busy(q.id)) return drop(*b);
			b->closing=true;
			return B_OK;
		}
		if (op==ContextDestroy) {
			auto* c=find(fContexts,q.id);
			if (!c) return B_BAD_VALUE;
			forgetSharedContext(q.id);
			*c={};
			return B_OK;
		}
		auto* s=find(fSync,q.id);
		if (!s) return B_BAD_VALUE;
		invalidateDependency(q.id);
		if (q.id==fLastSignal) fLastSignal=0;
		*s={};
		return B_OK;
	}
	const RcsFileProvider* fEngine;
	const rcs_file::Hardware fHardware;
	team_id fTeam;
	uint32_t fLastSignal=0,fSharedSignals[4]{},fSharedContexts[2]{},fSharedVm=0,fSharedThrough=0;
	uint32_t fGeneration,fNext=0,fNextBo=0,fNextVm=kDefaultVm,fFenceCount=0,fBindingCount=0;
	uint64_t fSubmitted=0,fCompleted=0,fBytes=0;
	bool fLost=false,fClosing=false;
	rcs_file::Ticket fPending{},fRetired{};
	Bo fBo[kObjects]{};
	Context fContexts[kContexts]{},fVms[kContexts]{};
	Sync fSync[kFences]{};
	uint32_t fIds[kFences]{};
	rcs_file::Object fObjects[kObjects]{};
	rcs_file::Binding fBindings[kObjects]{};
	rcs_file::Pair fFences[kFences]{};
};
}
#endif
