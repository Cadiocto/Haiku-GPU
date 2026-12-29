// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_RESTRICTED_H
#define RENKU_RUN002_NATIVE_RCS_RESTRICTED_H
#ifdef N150_DESKTOP_RCS
#include "NativeRcsPicture.h"
#include "NativeRcsIrisBacking.h"
#include "rcs/RcsDrawGenerated.h"

namespace n150_copy {
// One kernel registration per fixed scene, on exactly one open. The
// serialized owner pauses the active desktop in begin(), executes the
// existing NativeRcsPicture through draw(), and resumes it in end(). The
// provider never obtains the UC mapping. A failed begin may not leave
// partially released state unless the parent itself retains the display.
struct RcsRestrictedOwner {
	void* cookie;
	uint64_t epoch;
	uint32_t generation;
	rcs_file::Device device;
	rcs_file::Hardware hardware;
	bool (*held)(void*,uint64_t epoch,uint32_t generation);
	bool (*begin)(void*,const RcsSceneKey&);
	status_t (*draw)(void*,const RcsSceneKey&);
	bool (*end)(void*,const RcsSceneKey&,const RcsParkReturn*);
};

namespace rcs_detail {
inline bool shape(const rcs_file::Job& j)
{
	using namespace NativeGpu::RcsDrawData;
	static_assert(sizeof(Batch)==323*4);
	if (!j.generation || j.sequence!=1 || !j.context || !j.vm || j.slot || j.start
		|| j.bytes!=sizeof(Batch)+4 || j.count!=kRcsPages || !j.objects) return false;
	for (unsigned i=0;i<kRcsPages;++i) {
		const auto& b=j.objects[i];
		if (!b.handle || !b.storage || b.bytes!=kGpuPage || b.writable!=(i>=6)
			|| b.gpuVa!=kRcsBase+i*kGpuPage) return false;
		for (unsigned n=0;n<i;++n) if (b.handle==j.objects[n].handle) return false;
	}
	return true;
}

// The unmodified generated Gen12.0 image is the only command language.
// In particular: NO user LRI value, relocations, chaining, inline EU
// program, alternative surface layout, address or post-sync field. All
// tails (including the QWord alignment after MI_BATCH_BUFFER_END) are
// zero. Only the private copy is compared. Hardware always consumes the
// separately rebuilt owner image with its own ordered receipt and VM.
inline bool admitted(const NativeRcsIrisVm& vm)
{
	using namespace NativeGpu::RcsDrawData;
	const auto* j=vm.image();
	if (!j || !shape(*j) || !vm.intact() || vm.inputs()!=6*kGpuPage
		|| vm.outputs()!=2*kGpuPage || vm.tables()!=8) return false;
	const auto same=[&](unsigned index,const auto& words) {
		static_assert(sizeof(words)<=kGpuPage);
		const auto* data=static_cast<const uint32_t*>(vm.input(kRcsBase+index*kGpuPage,kGpuPage));
		if (!data || __builtin_memcmp(data,words,sizeof(words))) return false;
		for (unsigned i=sizeof(words)/4;i<1024;++i) if (data[i]) return false;
		return true;
	};
	constexpr uint32_t corners[]{
		0xbf400000,0xbf400000,0x3f000000,0x3f800000,
		0x3f400000,0xbf400000,0x3f000000,0x3f800000,
		0x3f400000,0x3f400000,0x3f000000,0x3f800000};
	if (!same(0,Batch) || !same(1,Dynamic) || !same(2,Surface)
		|| !same(3,corners) || !same(4,Vs) || !same(5,Fs)) return false;
	for (unsigned i=6;i<8;++i) {
		const auto& b=j->objects[i];
		if (!vm.writable(b.gpuVa,b.bytes)) return false;
		const auto* data=static_cast<const uint32_t*>(b.storage);
		for (unsigned k=0;k<1024;++k) if (data[k]!=(i==6 ? kRcsPoison:0u)) return false;
	}
	return true;
}
template<class PictureType>
class Restricted {
	using Event=rcs_file::Event;
	using Ticket=rcs_file::Ticket;
public:
	Restricted()=default;
	Restricted(const Restricted&)=delete;
	Restricted& operator=(const Restricted&)=delete;
	bool setup(RcsRestrictedOwner owner,NativeRcsIrisBacking& backing,PictureType& picture) {
		Transaction lock(fBusy);
		if (!lock.acquired || fOwner.epoch || !owner.cookie || !owner.epoch || !owner.generation
			|| owner.hardware.contextIsolation || !owner.held || !owner.begin
			|| !owner.draw || !owner.end || !backing.releasable() || picture.retained()
			|| !owner.held(owner.cookie,owner.epoch,owner.generation)) return false;
		fOwner=owner;
		fBacking=&backing;
		fPicture=&picture;
		fProvider={this,
			[](void* p,uint64_t g){ return self(p).ready(g); },
			[](void* p,rcs_file::Device& d) {
				auto& q=self(p);
				if (!q.ready(q.fOwner.generation)) return false;
				d=q.fOwner.device;
				return true;
			},
			[](void* p,rcs_file::Hardware& h) {
				auto& q=self(p);
				if (!q.ready(q.fOwner.generation)) return false;
				h=q.fOwner.hardware;
				return true;
			},
			[](void* p,const rcs_file::Job& j,Ticket& t){ return self(p).submit(j,t); },
			[](void* p,const Ticket& t,int64_t,Ticket& out){ return self(p).observe(t,out); }};
		fProvider.fixedSceneOnly=true;
		return true;
	}
	const RcsFileProvider* provider() const { return fOwner.epoch ? &fProvider:nullptr; }
	bool retained() const { return fBusy || fLost || fPaused || fPending; }
	// The separate backing owner rechecks this before and after the
	// post-retirement cache sync. It must still hold the display lease.
	bool retired(uint64_t e,const Ticket& t) const {
		return !fLost && fPaused && fVerified && fProof.valid(e)
			&& e==fOwner.epoch && current(t) && fKey.epoch==e;
	}
private:
	static Restricted& self(void* p) { return *static_cast<Restricted*>(p); }
	bool ready(uint64_t g) const {
		return !fLost && g && g==fOwner.generation
			&& fOwner.held(fOwner.cookie,fOwner.epoch,fOwner.generation);
	}
	bool current(const Ticket& t) const {
		return fKey.valid() && fKey.generation==t.generation && fKey.sequence==t.sequence
			&& fKey.cookie==t.cookie;
	}
	Event lost() { fLost=true; return Event::Lost; }
	Event reject(const RcsParkReturn* proof=nullptr) {
		if (fPicture->retained() || (!fBacking->releasable() && !fBacking->cancel(fOwner.epoch))
			|| !fOwner.end(fOwner.cookie,fKey,proof)) return lost();
		fPaused=false;
		return Event::Refused;
	}
	Event submit(const rcs_file::Job& job,Ticket& out) {
		Transaction lock(fBusy);
		out={};
		if (!lock.acquired || fTried || fPaused || fPending || fSerial==UINT64_MAX
			|| !shape(job) || !ready(job.generation)) return Event::Refused;
		fKey={fOwner.epoch,job.generation,job.sequence,++fSerial,job.context,job.vm};
		if (!fOwner.begin(fOwner.cookie,fKey)) return Event::Refused;
		fPaused=true;
		const auto* snapshot=fBacking->snapshot(fKey.epoch,job);
		if (!snapshot || !admitted(*snapshot) || !ready(fKey.generation)
			|| !admitted(*snapshot)) return reject();
		fTried=true;
		if (!fPicture->bind(fKey)) return reject();
		const auto rc=fOwner.draw(fOwner.cookie,fKey);
		fProof=fPicture->returned();
		if (fPicture->retained()) return lost();
		if (rc!=B_OK) return reject(fProof.epoch ? &fProof:nullptr);
		if (!fProof.valid(fKey.epoch) || !ready(fKey.generation)
			|| !fPicture->readback(fKey,fPixels) || !matchesPicture(fPixels)) return lost();
		// The user image is never itself published. Bind its readback
		// only after the independent hardware image has been evicted.
		const Ticket t{fKey.generation,fKey.sequence,fKey.cookie};
		if (!admitted(*snapshot)) return lost();
		auto* target=const_cast<void*>(snapshot->image()->objects[6].storage);
		__builtin_memcpy(target,fPixels,sizeof(fPixels));
		fVerified=true;
		if (!fBacking->bind(fKey.epoch,t) || !fBacking->restore(fKey.epoch,t)
			|| !fBacking->releasable() || !ready(fKey.generation)
			|| !fOwner.end(fOwner.cookie,fKey,&fProof)) return lost();
		fPaused=false;
		if (!ready(fKey.generation)) return lost();
		fPending=true;
		out=t;
		return Event::Queued;
	}
	Event observe(const Ticket& in,Ticket& out) {
		Transaction lock(fBusy);
		out={};
		if (!lock.acquired || !fPending || !current(in)) return Event::Refused;
		if (fPaused || !fVerified || !fProof.valid(fOwner.epoch) || !ready(in.generation)
			|| !fBacking->releasable() || fPicture->retained()) return lost();
		fPending=false;
		out=in;
		return Event::Completed;
	}
	RcsRestrictedOwner fOwner{};
	RcsFileProvider fProvider{};
	NativeRcsIrisBacking* fBacking=nullptr;
	PictureType* fPicture=nullptr;
	RcsSceneKey fKey{};
	RcsParkReturn fProof{};
	uint64_t fSerial=0;
	uint32_t fPixels[1024]{};
	bool fBusy=false,fTried=false,fPaused=false,fVerified=false,fPending=false,fLost=false;
};
}
class NativeRcsRestricted final : public rcs_detail::Restricted<NativeRcsPicture> {};
}
#endif
#endif
