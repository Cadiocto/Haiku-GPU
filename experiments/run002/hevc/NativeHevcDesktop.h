// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_HEVC_DESKTOP_H
#define RENKU_RUN002_NATIVE_HEVC_DESKTOP_H
#include "NativeHevcEngine.h"
#include "../kernel/NativeVcsPark.h"
#include "NativeHcpPolicy.h"

namespace n150_media {

// Kernel-only HCP provider for the retained desktop domain. The display
// owner holds its service lock and all peer STOP leases throughout. Keep
// this object, the parser and the platform resident until close succeeds.
// No fd, command-buffer import or implicit permission from the AVC owner.
class NativeHevcDesktop {
	using A=HevcAddresses;
	using L=AvcLayout;
	using E=NativeHevcEngine;
	using B=NativeVcsBacking;
	// Only the latest result may be copied, synchronously, before the next
	// SUBMIT. HEVC low-delay retains two prior pictures. Twenty VA targets
	// are logical identities, never twenty pinned UHD allocations.
	static constexpr unsigned slots=B::hcpSlots;
	static_assert(A::Count==B::hcpSpans && A::page==4096 && slots==3);
public:
	struct Policy {
		void* cookie;
		// Qualified 46D4 HCP power, stepping WA, MOCS/PAT and profile.
		// Side-effect-free, including under the final platform pin.
		bool (*approved)(void*,uint64_t epoch,uint32_t profile,bool disablePrefetch);
		bool disablePrefetch;
	};
	NativeHevcDesktop(HevcHcp& queue,const Policy& policy)
		: parser(queue),guard(policy),
		link{{this,queue.binding().generation,held,nullptr,publish,poll,release,
			false,nullptr,false,true},{}},
		engine(queue,{link.owner,pinned,sync,ready,status,policy.disablePrefetch}) {}
	NativeHevcDesktop(const NativeHevcDesktop&)=delete;
	NativeHevcDesktop& operator=(const NativeHevcDesktop&)=delete;

	// Kernel-selected worst case for this geometry: Main10 and CTB64,
	// two DPB apertures, a separate read-only dummy and a 1 MiB NAL.
	// Call before the parent's one VT-d seal. Does not grant HCP access.
	static bool budget(unsigned width,unsigned height,unsigned count,B::Pool& out)
	{
		B::HcpBudget h{};
		if (count<slots || count>RENKU_VLD_MAX_TARGETS || !B::planHcp(width,height,h))
			return false;
		out={(width+15)&~15u,(height+15)&~15u,slots,true,h};
		return true;
	}

	status_t start(B& b,const VcsParkLease& lease)
	{
		const auto& x=parser.binding();
		if (backing || closed || !parser.valid() || x.previous || parser.front()
			|| uint32_t(x.owner) || !uint32_t(x.context)
			|| x.context>>32!=x.owner>>32 || x.generation!=lease.epoch
			|| !lease.prediction || !b.hasHcpPool() || !approved()) return B_NOT_ALLOWED;
		backing=&b;
		const auto rc=park.startApproved(b,lease,&link);
		if (rc!=B_OK) return rc;
		attached=true;
		const auto borrowed=b.borrowHcp(lease.epoch,x.width,x.height,slots,this,verify,pool);
		if (borrowed!=B_OK) return borrowed;
		reserved=true;
		return held(this,lease.epoch,&pool) ? B_OK:B_NOT_ALLOWED;
	}

	// Only the driver's parser can supply a picture. The service allocates
	// monotonically fresh serials across the whole exclusive epoch.
	status_t submit(uint64_t serial)
	{
		const auto* f=parser.front();
		if (!reserved || !f || inFlight || pending || !serial || serial<=last
			|| !held(this,link.owner.epoch,&pool) || f->bytes>L::maxNal) return B_NOT_ALLOWED;
		if (!select(*f)) return B_BAD_DATA;
		return engine.submit(image,serial);
	}
	status_t wait(const VideoTag& t,uint64_t ns,VideoCompletion& out)
	{
		const auto rc=engine.wait(t,ns,out);
		if (rc==B_OK && out.result==RENKU_VLD_VISIBLE) {
			// Only after the matching WAIT validated CABAC/DEC, root, stamp,
			// eviction, cache synchronization and DPB retirement.
			if (auto* chain=link.queue.continuation) {
				const auto& x=parser.binding();
				const auto* sample=chain->visibleHcp(this,x.generation,last);
				if (!sample) return B_BAD_DATA;
#ifdef __HAIKU__
				if (t.sequence<=16 || !(t.sequence%120))
					dprintf("N150_HCP_SAMPLE gen=%llu profile=%lu file=%lu seq=%llu target=%lu "
						"serial=%llu id=%lu csb=%lu el=%08lx cabac=%08lx dec=%08lx\n",
						(unsigned long long)x.generation,(unsigned long)x.profile,(unsigned long)(t.owner>>32),
						(unsigned long long)t.sequence,(unsigned long)t.target,(unsigned long long)sample->serial,
						(unsigned long)sample->id,(unsigned long)sample->cursor,(unsigned long)sample->status,
						(unsigned long)sample->error,(unsigned long)sample->conceal);
#endif
			}
			resident[next]=image.vm.ticket.output;
			next=(next+1)%slots;
		}
		return rc;
	}
	bool read(const VideoTag& t,const LinearSurface& l,uint8_t* dst,size_t n) const
	{
		if (!reserved || inFlight || pending || parser.front()
			|| !backing->separateHcpCopy(link.owner.epoch,dst,n)) return false;
		return engine.read(t,l,dst,n);
	}
	status_t close()
	{
		if (closed) return B_OK;
		if (attached) {
			const auto rc=engine.close();
			if (rc!=B_OK) return rc;
		}
		const auto rc=park.stop();
		if (rc==B_OK) { closed=true; attached=false; }
		return rc;
	}
	bool receipt(VcsParkReturn& proof) const { return park.receipt(proof); }

private:
	static NativeHevcDesktop& self(void* p) { return *static_cast<NativeHevcDesktop*>(p); }
	bool approved() const
	{
		const auto& x=parser.binding();
		return guard.cookie && guard.approved && x.generation
			&& (x.profile==RENKU_HEVC_MAIN || x.profile==RENKU_HEVC_MAIN10)
			&& guard.approved(guard.cookie,x.generation,x.profile,guard.disablePrefetch);
	}
	static bool held(void* p,uint64_t e,const AvcMemory* mem)
	{
		auto& d=self(p);
		const auto& q=d.link.queue;
		return d.backing && !d.closed && q.hcp && e==q.epoch && q.exclusive(q.cookie,e)
			&& d.approved() && d.backing->held(e,mem);
	}

	bool select(const HevcHcp::Frame& f)
	{
		const auto& x=parser.binding();
		const auto& table=pool.object[L::Tables];
		const auto stride=table.bytes/slots;
		if (next>=slots || f.addresses.tables>stride/A::page) return false;
		image={};
		auto& vm=image.vm;
		vm.ticket=f.ticket;
		vm.cpu=reinterpret_cast<uint64_t*>(table.cpu+next*stride);
		vm.root=table.iova+next*stride;
		vm.tables=f.addresses.tables;
		vm.pat=pool.pat;
		unsigned cursor=0,dummy=0;
		for (unsigned i=0;i<f.addresses.count;++i) {
			const auto& s=f.addresses.spans[i];
			unsigned id=0,off=0;
			HevcHcp::Surface surface{};
			if (i==A::Batch) id=L::Batch;
			else if (i==A::Nal) id=L::Nal;
			else if (i==A::Stamp) id=L::Stamp;
			else if (i<A::Output) {
				id=L::Intra;
				off=cursor;
				cursor+=s.bytes;
			} else if (i>=A::Ref0 && !f.refCount) {
				id=L::DummyMv;
				off=dummy;
				dummy+=s.bytes;
			} else {
				id=(i-A::Output)%2 ? L::Mv:L::Output;
				const unsigned step=pool.object[id].bytes/slots;
				surface=i<A::Ref0 ? f.ticket.output:f.references[(i-A::Ref0)/2];
				if (s.slot>=x.count || s.bytes>step || x.targets[s.slot]!=surface.target) return false;
				unsigned physical=next;
				if (i>=A::Ref0) {
					physical=0;
					while (physical<slots && !HevcPrivateVm::same(resident[physical],surface))
						++physical;
					if (physical==slots || physical==next) return false;
				}
				off=physical*step;
			}
			const auto& pin=pool.object[id];
			// A DPB reference is a prior RW destination in the sealed
			// domain. Only the current PPGTT grants destination writes.
			if (off>pin.bytes || s.bytes>pin.bytes-off || (s.write && !pin.writable)) return false;
			vm.memory[i]={pin.iova+off,s.bytes,s.slot,s.write,surface};
			image.cpu[i]=pin.cpu+off;
			source[i]={id,off};
		}
		return HevcPrivateVm::valid(f,vm);
	}
	static bool pinned(void* p,uint64_t e,const E::Memory& m)
	{
		auto& d=self(p);
		const auto& v=d.image.vm;
		if (!d.reserved || !held(p,e,&d.pool) || m.vm.cpu!=v.cpu || m.vm.root!=v.root
			|| m.vm.tables!=v.tables || m.vm.pat!=v.pat
			|| m.vm.ticket.owner!=v.ticket.owner || m.vm.ticket.context!=v.ticket.context
			|| m.vm.ticket.generation!=e || !HevcPrivateVm::same(m.vm.ticket.output,v.ticket.output)
			|| !d.backing->hcpPinned(e,L::Tables,unsigned(v.root-d.pool.object[L::Tables].iova),
				v.tables*A::page)) return false;
		for (unsigned i=0;i<A::Count;++i) {
			const auto& a=m.vm.memory[i];
			const auto& b=v.memory[i];
			const auto s=d.source[i];
			if (a.iova!=b.iova || a.bytes!=b.bytes || a.slot!=b.slot || a.write!=b.write
				|| !HevcPrivateVm::same(a.surface,b.surface) || m.cpu[i]!=d.image.cpu[i]
				|| (a.bytes && !d.backing->hcpPinned(e,s.id,s.offset,a.bytes))) return false;
		}
		return true;
	}
	static bool sync(void* p,uint64_t e,uint8_t* cpu,size_t bytes)
	{
		auto& d=self(p);
		if (!held(p,e,&d.pool) || !bytes || bytes%A::page) return false;
		while (bytes) {
			const size_t pages=bytes>128*A::page ? 128:bytes/A::page;
#ifdef N150_DESKTOP_SESSION
			if (!n150_copy::syncPinnedFrame(cpu,pages)) return false;
#else
			if (!n150_copy::syncPinnedVtdTables(cpu,pages)) return false;
#endif
			bytes-=pages*A::page;
			cpu+=pages*A::page;
		}
		return true;
	}
	static bool ready(void* p,uint64_t e,uint64_t root,uint64_t serial)
	{
		auto& d=self(p);
		const auto& q=d.link.queue;
		if (d.pending || d.inFlight || !serial || serial<=d.last || d.image.vm.root!=root
			|| !pinned(p,e,d.image) || !q.evicted(q.cookie,e)
			|| !q.readyForRoot(q.cookie,e,root,serial) || !q.evicted(q.cookie,e)) return false;
		d.pending=serial;
		return true;
	}
	static bool verify(void* p,uint64_t e,uint64_t root,uint64_t serial,unsigned bytes)
	{
		auto& d=self(p);
		const auto* f=d.parser.front();
		if (!d.inFlight || d.last!=serial || d.image.vm.root!=root || !f
			|| !pinned(p,e,d.image) || !HevcPrivateVm::image(d.parser,d.image.vm,true)) return false;
		const auto* nal=d.image.cpu[A::Nal];
		const volatile uint32_t* batch=reinterpret_cast<const volatile uint32_t*>(d.image.cpu[A::Batch]);
		const auto* stamp=reinterpret_cast<const volatile uint64_t*>(d.image.cpu[A::Stamp]);
		const auto words=HevcBatch::image(d.parser,serial,d.guard.disablePrefetch,
			reinterpret_cast<uint32_t*>(d.image.cpu[A::Batch]),A::page/4,true);
		if (!words || words*4!=bytes || *stamp || memcmp(nal,d.parser.nal(),f->bytes)) return false;
		for (unsigned i=words;i<A::page/4;++i) if (batch[i]) return false;
		for (unsigned i=f->bytes;i<d.image.vm.memory[A::Nal].bytes;++i) if (nal[i]) return false;
		return true;
	}
	static status_t publish(void* p,uint64_t e,const VideoTag& tag,uint64_t serial,
		uint64_t root,uint32_t va,uint32_t bytes)
	{
		auto& d=self(p);
		const auto& q=d.link.queue;
		const auto& t=d.image.vm.ticket;
		const VideoTag expected{t.owner,t.context,t.output.sequence,t.output.target};
		if (!tag.equals(expected) || d.inFlight || !serial || serial!=d.pending
			|| va!=0x201000 || !q.evicted(q.cookie,e)) return B_NOT_ALLOWED;
		d.pending=0;
		d.last=serial;
		d.inFlight=true;
		d.completed={};
		return q.enqueue(q.cookie,e,tag,serial,root,va,bytes);
	}
	static status_t poll(void* p,uint64_t e,const VideoTag& tag,uint64_t serial,
		uint64_t ns,VcsRetirement& r)
	{
		auto& d=self(p);
		const auto& q=d.link.queue;
		if (!d.inFlight || d.last!=serial || !held(p,e,&d.pool)) return B_NOT_ALLOWED;
		const auto rc=q.poll(q.cookie,e,tag,serial,ns,r);
		if (rc!=B_OK || !r.complete) return rc;
		if (!r.tag.equals(tag) || r.serial!=serial || !r.idle || !r.statusRead || r.mfxErrors
			|| r.avpRoot || r.avpErrors
			|| r.hcpRoot!=d.image.vm.root || !d.backing->stamped(e,serial)) return B_BAD_DATA;
		const auto parked=q.park(q.cookie,e);
		if (parked!=B_OK) return parked;
		if (!q.evicted(q.cookie,e) || !d.backing->stamped(e,serial)
			|| !pinned(p,e,d.image)) return B_NOT_ALLOWED;
		d.inFlight=false;
		d.completed={tag,r.hcpRoot,serial,r.hcpErrors,r.hcpConcealed,true,true};
		return B_OK;
	}
	static bool status(void* p,uint64_t e,E::Status& out)
	{
		auto& d=self(p);
		if (d.inFlight || !d.completed.evicted || !held(p,e,&d.pool)) return false;
		out=d.completed;
		d.completed={};
		return true;
	}
	static status_t release(void* p,uint64_t e)
	{
		auto& d=self(p);
		const auto& q=d.link.queue;
		if (!d.reserved) return B_OK;
		const auto rc=q.park(q.cookie,e);
		if (rc!=B_OK) return rc;
		const auto drop=d.backing->giveBack(e,q.evicted,q.cookie);
		if (drop==B_OK) d.reserved=false;
		return drop;
	}

	HevcHcp& parser;
	const Policy guard;
	VcsHcpLease link;
	E engine;
	B* backing=nullptr;
	NativeVcsPark park;
	AvcMemory pool{};
	E::Memory image{};
	struct Source { unsigned id,offset; } source[A::Count]{};
	E::Status completed{};
	HevcHcp::Surface resident[slots]{};
	unsigned next=0;
	uint64_t last=0,pending=0;
	bool attached=false,reserved=false,inFlight=false,closed=false;
};
}
#endif
