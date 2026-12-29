// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_HEVC_ENGINE_H
#define RENKU_RUN002_NATIVE_HEVC_ENGINE_H
#include "../kernel/NativeVcsEngine.h"
#include "HevcBatch.h"
#include "HevcPrivateVm.h"
#include "HevcReadback.h"

namespace n150_media {

// A separate kernel-only HCP path on the NativeVcsEngine owner contract.
// The AVC-only desktop owner must never be treated as an HCP provider.
// One serialized binding per exclusive lease. Keep this object and queue
// resident, including on failure, until close() proves the lease released.
class NativeHevcEngine {
	using A=HevcAddresses;
	using VM=HevcPrivateVm;
public:
	struct Memory {
		VM::Image vm;
		uint8_t* cpu[A::Count];
	};
	struct Status {
		VideoTag tag;
		uint64_t root,serial;
		uint32_t hcpErrors,concealed;
		bool read,evicted;
	};
	struct Owner {
		VcsOwner vcs;
		// In addition to vcs.held, verify the full immutable pin set,
		// WB, disjoint physical pages, VT-d rights, PAT/MOCS and slot
		// lifetimes including display readers. No alias with queue state.
		bool (*held)(void*,uint64_t,const Memory&);
		bool (*sync)(void*,uint64_t,uint8_t*,size_t);
		// Authorize the exact new root only after old translations are gone.
		bool (*readyForRoot)(void*,uint64_t,uint64_t,uint64_t);
		// Return a saved HCP-specific receipt matching this VCS retirement.
		// MFX status on its own cannot establish clean HEVC completion.
		bool (*status)(void*,uint64_t,Status&);
		bool disablePrefetch;
	};
	NativeHevcEngine(HevcHcp& q,const Owner& owner) : queue(q),provider(owner) {}
	NativeHevcEngine(const NativeHevcEngine&)=delete;
	NativeHevcEngine& operator=(const NativeHevcEngine&)=delete;

	// Caller supplies a globally fresh VCS serial and already reserved
	// backing. The reservation belongs to this binding through close().
	status_t submit(const Memory& m,uint64_t serial)
	{
		if (state!=Ready && state!=Visible) return B_BUSY;
		const auto& v=provider.vcs;
		const auto* f=queue.front();
		if (!f || !serial || serial<=last || f->ticket.generation!=v.epoch
			|| !v.epoch || !v.cookie || v.single || !v.held || !v.publish || !v.poll
			|| !v.retireAndDrop || !provider.held || !provider.sync
			|| !provider.readyForRoot || !provider.status) return B_NOT_ALLOWED;
		if (!VM::valid(*f,m.vm) || !ranges(m,*f) || !references(m,*f)) return B_BAD_DATA;
		if (!owns(m)) return fail(B_NOT_ALLOWED);
		memory=m;
		last=serial;
		tag={f->ticket.owner,f->ticket.context,f->ticket.output.sequence,f->ticket.output.target};
		state=Preparing;
		if (!VM::image(queue,memory.vm,false)) return fail(B_BAD_DATA);
		for (unsigned i=0;i<f->addresses.count;++i) {
			// IDR dummy inputs are private and must start clear. Preserve
			// every byte in the two previous decoded surfaces and MV spans.
			if (i>=A::Ref0 && f->refCount) continue;
			memset(memory.cpu[i],0,memory.vm.memory[i].bytes);
		}
		memcpy(memory.cpu[A::Nal],queue.nal(),f->bytes);
		const auto batch=[&](bool verify) {
			return HevcBatch::image(queue,serial,provider.disablePrefetch,
				reinterpret_cast<uint32_t*>(memory.cpu[A::Batch]),memory.vm.memory[A::Batch].bytes/4,verify);
		};
		const auto words=batch(false);
		if (!words || !provider.sync(v.cookie,v.epoch,reinterpret_cast<uint8_t*>(memory.vm.cpu),
			memory.vm.tables*A::page)) return fail(B_BAD_DATA);
		for (unsigned i=0;i<f->addresses.count;++i)
			if (!sync(i)) return fail(B_BAD_DATA);
		// Check the selected image on both sides of root admission. A
		// changed packet, extra bitstream data in the prefetch allocation,
		// or an already written breadcrumb invalidates the entire lease.
		const auto pristine=[&]() {
			if (!owns(memory) || !VM::image(queue,memory.vm,true) || batch(true)!=words
				|| memcmp(memory.cpu[A::Nal],queue.nal(),f->bytes)
				|| *reinterpret_cast<const volatile uint64_t*>(memory.cpu[A::Stamp])) return false;
			const volatile uint8_t* nal=memory.cpu[A::Nal];
			for (unsigned i=f->bytes;i<memory.vm.memory[A::Nal].bytes;++i)
				if (nal[i]) return false;
			return true;
		};
		if (!pristine() || !provider.readyForRoot(v.cookie,v.epoch,memory.vm.root,serial)
			|| !pristine()) return fail(B_NOT_ALLOWED);
		state=Issued;
		const auto rc=v.publish(v.cookie,v.epoch,tag,serial,memory.vm.root,
			f->addresses.spans[A::Batch].va,words*4);
		if (rc!=B_OK) return fail(rc);
		return owns(memory) ? B_OK:fail(B_NOT_ALLOWED);
	}

	status_t wait(const VideoTag& expected,uint64_t ns,VideoCompletion& result)
	{
		const auto& v=provider.vcs;
		if (state!=Issued || ns>250000000 || !tag.equals(expected)) return B_BAD_VALUE;
		if (!owns(memory)) return fail(B_NOT_ALLOWED);
		VcsRetirement r{};
		const auto rc=v.poll(v.cookie,v.epoch,tag,last,ns,r);
		if (rc!=B_OK) return fail(rc);
		if (!owns(memory) || !r.tag.equals(tag) || r.serial!=last) return fail(B_BAD_DATA);
		result={tag,RENKU_VLD_PENDING};
		if (!r.complete) return B_OK;
		Status h{};
		if (!r.idle || !r.statusRead || !provider.status(v.cookie,v.epoch,h)
			|| !h.read || !h.evicted || h.root!=memory.vm.root || h.serial!=last
			|| !h.tag.equals(tag) || !owns(memory)) return fail(B_BAD_DATA);
		const auto* f=queue.front();
		if (!f || !VM::valid(*f,memory.vm)) return fail(B_BAD_DATA);
		if (r.mfxErrors || h.hcpErrors || h.concealed) {
			if (!queue.retire(memory.vm.ticket,true,false)) return fail(B_BAD_DATA);
			result.result=RENKU_VLD_RETIRED_ERROR;
			state=Lost;
			return B_OK;
		}
		if (!sync(A::Stamp)
			|| *reinterpret_cast<const volatile uint64_t*>(memory.cpu[A::Stamp])!=last
			|| !sync(A::Output) || !sync(A::Mv) || !owns(memory)) return fail(B_BAD_DATA);
		shape=f->storage;
		prior[1]=f->refCount ? prior[0]:Backing{};
		prior[0]={memory.vm.ticket.output,{memory.cpu[A::Output],memory.cpu[A::Mv]},
			{memory.vm.memory[A::Output].iova,memory.vm.memory[A::Mv].iova}};
		if (!queue.retire(memory.vm.ticket,true,true)) return fail(B_BAD_DATA);
		state=Visible;
		result.result=RENKU_VLD_VISIBLE;
		return B_OK;
	}

	// Copy synchronously to a separate kernel allocation while holding
	// the queue lock. No borrowed view can outlive a slot reassignment.
	bool read(const VideoTag& expected,const LinearSurface& layout,uint8_t* dst,size_t bytes) const
	{
		const auto& b=queue.binding();
		if (state!=Visible || !tag.equals(expected) || b.width!=layout.width
			|| b.height!=layout.height || layout.p010!=(b.profile==RENKU_HEVC_MAIN10)
			|| !dst || uintptr_t(dst)>UINTPTR_MAX-bytes
			|| overlap(dst,bytes,memory.vm.cpu,memory.vm.tables*A::page)) return false;
		for (unsigned i=0;i<A::Count;++i)
			if (memory.cpu[i] && overlap(dst,bytes,memory.cpu[i],memory.vm.memory[i].bytes)) return false;
		return owns(memory) && hevcReadback(shape,memory.cpu[A::Output],
			memory.vm.memory[A::Output].bytes,layout,dst,bytes) && owns(memory);
	}

	status_t close()
	{
		if (state==Closed) return B_OK;
		const auto& v=provider.vcs;
		if (!v.cookie || !v.epoch || queue.binding().generation!=v.epoch || !v.retireAndDrop)
			return B_NOT_ALLOWED;
		const auto rc=v.retireAndDrop(v.cookie,v.epoch);
		if (rc!=B_OK) return fail(rc);
		if (queue.front()) queue.retire(queue.front()->ticket,true,false);
		state=Closed;
		return B_OK;
	}
private:
	struct Backing {
		HevcHcp::Surface surface;
		uint8_t* cpu[2];
		uint64_t iova[2];
	};
	enum State { Ready,Preparing,Issued,Visible,Lost,Closed };
	HevcHcp& queue;
	const Owner provider;
	State state=Ready;
	uint64_t last=0;
	VideoTag tag{};
	Memory memory{};
	HevcStorage shape{};
	Backing prior[2]{};

	static bool overlap(const void* p,size_t bytes,const void* q,size_t n)
	{
		return uintptr_t(p)<uintptr_t(q)+n && uintptr_t(q)<uintptr_t(p)+bytes;
	}
	bool ranges(const Memory& m,const HevcHcp::Frame& f) const
	{
		const auto n=m.vm.tables*A::page;
		if (overlap(m.vm.cpu,n,queue.nal(),f.bytes)) return false;
		for (unsigned i=0;i<A::Count;++i) {
			auto* p=m.cpu[i];
			if (i>=f.addresses.count) {
				if (p) return false;
				continue;
			}
			const auto bytes=m.vm.memory[i].bytes;
			if (!p || uintptr_t(p)%A::page || uintptr_t(p)>UINTPTR_MAX-bytes
				|| overlap(p,bytes,m.vm.cpu,n) || overlap(p,bytes,queue.nal(),f.bytes)) return false;
			for (unsigned j=0;j<i;++j)
				if (overlap(p,bytes,m.cpu[j],m.vm.memory[j].bytes)) return false;
		}
		return true;
	}
	bool references(const Memory& m,const HevcHcp::Frame& f) const
	{
		for (unsigned i=0;i<f.refCount;++i) {
			const auto& ref=f.references[i];
			const auto& prev=VM::same(prior[0].surface,ref) ? prior[0]:prior[1];
			if (state!=Visible || !VM::same(prev.surface,ref)) return false;
			for (unsigned k=0;k<2;++k) {
				const unsigned id=A::Ref0+2*i+k;
				if (m.cpu[id]!=prev.cpu[k] || m.vm.memory[id].iova!=prev.iova[k]) return false;
			}
		}
		return true;
	}
	bool owns(const Memory& m) const
	{
		const auto& v=provider.vcs;
		return v.held(v.cookie,v.epoch,nullptr) && provider.held(v.cookie,v.epoch,m);
	}
	bool sync(unsigned i) const
	{
		const auto& v=provider.vcs;
		return provider.sync(v.cookie,v.epoch,memory.cpu[i],memory.vm.memory[i].bytes);
	}
	status_t fail(status_t rc) { state=Lost; return rc; }
};
}
#endif
