// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_IRIS_MEASUREMENTS_H
#define RENKU_RUN002_NATIVE_RCS_IRIS_MEASUREMENTS_H
#if defined(N150_DESKTOP_IRIS) && defined(N150_DESKTOP_IRIS_PORT)
#include "NativeRcsIrisPeer.h"
#include "Qualified46d4.h"

namespace n150_copy {
// One kernel resident validator per previously authorized control file.
// No registration, grant, MMIO mapping, clock emulation or shader selection.
// The authority serializes all uses and retains the original policy and
// evidence sources until the last callback, including VFS reclamation.
class NativeRcsIrisMeasurements {
public:
	struct Recipient {
		uint64_t publisher,epoch;
		int32_t team;
		uint32_t serial;
	};
	// Independent evidence that this exact recipient still holds an
	// isolated context. A PCI ID or a new VM number cannot establish this.
	using Isolated=bool (*)(void*,const Recipient&);
	struct Inventory {
		const Qualified46d4& profile;
		const DmarLayout& dmar;
		const NativeScanoutInfo& scan;
		Topology46d4 topology;
		RenderPower first,second;
		uint32_t minor;
	};
	NativeRcsIrisMeasurements()=default;
	NativeRcsIrisMeasurements(const NativeRcsIrisMeasurements&)=delete;
	NativeRcsIrisMeasurements& operator=(const NativeRcsIrisMeasurements&)=delete;

	// Take three observations on an already held platform before opening
	// the file. The caller spaces them outside the display lock. There is
	// no sleep, new lease or register offset in this interface.
	bool sample(NativeRcsPlatform& platform,uint64_t epoch) {
		if (fBound || fLost || !epoch || fCount==3 || (fEpoch && epoch!=fEpoch)
			|| (fCount && &platform!=fSampler)) return false;
		RcsTimestampWindow window{nullptr,[](void*) -> int64_t { return system_time(); }};
		uint64_t ticks=0;
		if (!platform.timestamp(epoch,ticks,&window) || !window.bounded()) return lost();
		const Reading r{window.begin,window.end,ticks};
		if (r.ticks==UINT64_MAX || (fAfter && (r.begin<=fAfter || r.ticks<=fTicks))
			|| (fCount && (r.begin<=fClock[fCount-1].end || r.ticks<=fClock[fCount-1].ticks)))
			return lost();
		fSampler=&platform;
		fEpoch=epoch;
		fClock[fCount++]=r;
		return true;
	}

	// PCI is the pinned RenkuOS pci_info. The owner supplies the render
	// node minor independently of the PCI function. Match both identity
	// sources and the retained DMAR and scanout before exporting any data.
	template<class PCI>
	static bool device(const PCI& p,const Inventory& i,rcs_file::Device& out) {
		const auto& q=i.profile;
		const auto& a=i.first;
		const auto& b=i.second;
		// NativeScanout combines the two words of each 64-bit memory
		// BAR. Compare both halves of the address and size here too.
		const auto bar=[&](unsigned n,DmaRange range) {
			const auto& h=p.u.h0;
			const auto words=[n](const uint32_t* v) {
				return uint64_t(v[n])|(uint64_t(v[n+1])<<32);
			};
			return (h.base_register_flags[n]&7u)==4u
				&& words(h.base_registers)==range.start && words(h.base_register_sizes)==range.bytes;
		};
		if (i.minor<128 || i.minor>255 || !actual46d4(q,i.dmar,i.scan)
			|| !bar(0,q.bar0) || !bar(2,q.bar2)
			|| (p.header_type&0x7f) || p.bus || p.device!=2 || p.function
			|| p.class_base!=3 || p.class_sub || p.class_api || p.vendor_id!=0x8086
			|| p.device_id!=q.device || p.revision!=q.revision
			|| p.u.h0.subsystem_vendor_id!=q.subsystemVendor || p.u.h0.subsystem_id!=q.subsystemDevice
			|| !i.topology.canStageRcs() || !a.valid() || i.topology.geometryDss!=a.dss
			|| a.eu!=b.eu || a.dss!=b.dss || a.slices!=b.slices) return false;
		out={i.minor,2,q.segment,p.bus,p.device,p.function,p.revision,p.vendor_id,p.device_id,
			p.u.h0.subsystem_vendor_id,p.u.h0.subsystem_id,uint32_t(p.class_base)<<16,{},{}};
		return true;
	}

	// Wrap existing permissions only. A successful call cannot turn on
	// isolation, set a missing rate, manufacture an observer or issue a file.
	template<class PCI>
	bool verify(const Recipient& who,const PCI& pci,const Inventory& inventory,
		Isolated isolated,RcsIrisPeerPolicy& issued) {
		rcs_file::Device d{};
		if (fLost || fBound || fCount!=3 || !who.publisher || who.team<=0 || !who.serial
			|| who.epoch!=fEpoch || inventory.topology.epoch!=fEpoch || !isolated
			|| issued.epoch!=who.epoch || issued.team!=who.team || issued.serial!=who.serial
			|| !issued.cookie || !issued.live || !issued.contextIsolation
			|| !issued.timestampHz || issued.timestampHz>INT32_MAX
			|| !device(pci,inventory,d) || !matches(issued.device,d)
			|| issued.census.eu!=inventory.first.eu || issued.census.slices!=inventory.first.slices
			|| issued.census.dss!=inventory.first.dss || !rate(0,issued.timestampHz)
			|| !rate(1,issued.timestampHz)) return false;
		const auto now=system_time();
		if (now<fClock[2].end || now-fClock[2].end>1000000) return false;
		fClient=who;
		fOriginal=issued;
		fIsolated=isolated;
		fTicks=fClock[2].ticks;
		if (!live()) return false;
		fSampler=nullptr;
		fBound=true;
		issued.cookie=this;
		issued.live=[](void* c,uint64_t e,uint32_t serial) {
			auto& v=self(c);
			return e==v.fEpoch && serial==v.fClient.serial && v.live();
		};
		if (issued.timestamp) issued.timestamp=[](void* c,uint64_t serial,uint64_t& ticks) {
			return self(c).timestamp(serial,ticks);
		};
		if (issued.resetStats) issued.resetStats=[](void* c,uint64_t serial,uint32_t context,
			rcs_file::ResetCounts& out) { return self(c).stats(serial,context,out); };
		return true;
	}
private:
	friend class NativeIrisIssuer;
	// Never recycle this validator or its callback cookie. Copy only
	// monotonic lower bounds, never samples or context-local counters.
	bool retire(NativeRcsIrisMeasurements* next) {
		const bool valid=fBound && live();
		const auto now=system_time();
		fLost=true;
		if (!valid || now<fClock[2].end) return false;
		if (next) {
			next->fAfter=now;
			next->fEpoch=fEpoch;
			next->fTicks=fTicks;
			next->fTotal=fTotal;
		}
		return true;
	}
	struct Reading { int64_t begin,end; uint64_t ticks; };
	struct History { uint32_t context,active,pending; };
	static NativeRcsIrisMeasurements& self(void* p) {
		return *static_cast<NativeRcsIrisMeasurements*>(p);
	}
	static bool matches(const rcs_file::Device& a,const rcs_file::Device& b) {
		return a.minor==b.minor && a.type==b.type && a.domain==b.domain && a.bus==b.bus
			&& a.device==b.device && a.function==b.function && a.revision==b.revision
			&& a.vendor==b.vendor && a.id==b.id && a.subvendor==b.subvendor
			&& a.subdevice==b.subdevice && a.category==b.category
			&& !a.file[0] && !a.file[1] && !a.reserved[0] && !a.reserved[1];
	}
	// system_time() brackets each read in whole microseconds. Include one
	// quantization unit at both limits. Bound the interval before multiplying
	// and compare raw tick differences, never host-derived render timestamps.
	bool rate(unsigned index,uint32_t hz) const {
		const auto& a=fClock[index];
		const auto& b=fClock[index+1];
		const auto lower=b.begin-a.end,upper=b.end-a.begin;
		if (lower<10000 || upper>1000000) return false;
		const auto ticks=b.ticks-a.ticks;
		return ticks>=1000 && ticks>=uint64_t(lower-1)*hz/1000000
			&& ticks<=(uint64_t(upper+1)*hz+999999)/1000000;
	}
	bool lost(){ fLost=true; return false; }
	bool live() {
		if (fLost) return false;
		if (!fOriginal.live(fOriginal.cookie,fEpoch,fClient.serial)
			|| !fIsolated(fOriginal.cookie,fClient)) return lost();
		return true;
	}
	bool timestamp(uint64_t serial,uint64_t& ticks) {
		if (serial!=fClient.serial || !live()) return false;
		uint64_t raw=0;
		if (!fOriginal.timestamp(fOriginal.cookie,serial,raw) || !live()
			|| raw<fTicks || raw==UINT64_MAX) return lost();
		fTicks=ticks=raw;
		return true;
	}
	// i915 reset_count is global since boot or module reload. Lost active
	// and pending batches belong only to the queried context. A BCS reset
	// phase, failed poll or queue timeout cannot supply any of these values.
	bool stats(uint64_t serial,uint32_t context,rcs_file::ResetCounts& out) {
		if (!context || serial!=fClient.serial || !live()) return false;
		History* slot=nullptr;
		for (auto& h:fHistory) {
			if (h.context==context) { slot=&h; break; }
			if (!h.context && !slot) slot=&h;
		}
		if (!slot) return false;
		rcs_file::ResetCounts next{};
		if (!fOriginal.resetStats(fOriginal.cookie,serial,context,next) || !live()
			|| next.total<fTotal || next.active<slot->active || next.pending<slot->pending)
			return lost();
		*slot={context,next.active,next.pending};
		fTotal=next.total;
		out=next;
		return true;
	}
	NativeRcsPlatform* fSampler=nullptr;
	Recipient fClient{};
	RcsIrisPeerPolicy fOriginal{};
	Isolated fIsolated=nullptr;
	Reading fClock[3]{};
	History fHistory[32]{}; // Bounded control file. Never evict another context's history.
	int64_t fAfter=0;
	uint64_t fEpoch=0,fTicks=0;
	unsigned fCount=0;
	uint32_t fTotal=0;
	bool fLost=false,fBound=false;
};
}
#endif
#endif
