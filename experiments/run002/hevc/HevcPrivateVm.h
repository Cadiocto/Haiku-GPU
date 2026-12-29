// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_HEVC_PRIVATE_VM_H
#define RENKU_RUN002_HEVC_PRIVATE_VM_H
#include "HevcHcp.h"
#include "../PrivatePpgtt.h"

namespace n150_media {

// A detached image for a single parsed frame. The parent must prove pins
// and page-by-page VT-d rights in the same sealed domain. No ownership,
// coherency, attachment or execution is implied by a valid image.
struct HevcPrivateVm {
	using A=HevcAddresses;
	using F=HevcHcp::Frame;
	using S=HevcHcp::Surface;
	struct Lease {
		uint64_t iova;
		uint32_t bytes,slot;
		bool write;
		S surface;
	};
	struct Image {
		HevcHcp::Ticket ticket;
		uint64_t* cpu;
		uint64_t root;
		unsigned tables,pat;
		Lease memory[A::Count];
	};
	static bool same(const S& a,const S& b)
	{
		return a.target==b.target && a.sequence==b.sequence && a.poc==b.poc;
	}
	static bool valid(const F& f,const Image& img)
	{
		using namespace n150_copy;
		const auto& a=f.addresses;
		const auto& t=img.ticket;
		const uint64_t size=uint64_t(img.tables)*kGpuPage;
		if (!t.generation || t.generation!=f.ticket.generation || !t.context
			|| t.context!=f.ticket.context || !t.owner || t.owner!=f.ticket.owner
			|| !same(t.output,f.ticket.output) || !img.cpu || uintptr_t(img.cpu)%kGpuPage
			|| img.pat>3 || !validDmaPage(img.root) || img.tables!=a.tables
			|| img.tables<8 || img.tables>134 || img.root>kVaLimit-size
			|| uintptr_t(img.cpu)>UINTPTR_MAX-size || f.refCount>2
			|| a.count!=(f.refCount==2 ? A::Count:A::Ref1)) return false;
		unsigned next=0x201000;
		for (unsigned i=0;i<A::Count;++i) {
			const auto& m=img.memory[i];
			if (i>=a.count) {
				if (m.iova || m.bytes || m.slot || m.write || !same(m.surface,{})) return false;
				continue;
			}
			const auto& b=a.spans[i];
			const auto index=i<A::Ref0 ? 2:(i-A::Ref0)/2;
			const auto target=index<f.refCount ? f.references[index]
				:i==A::Output || i==A::Mv ? t.output:S{};
			if (!same(m.surface,target) || m.slot!=b.slot || b.va!=next || !b.bytes || b.bytes%kGpuPage
				|| uint64_t(next)+b.bytes+kGpuPage>(uint64_t(a.tables)-6)*0x200000
				|| !validDmaPage(m.iova) || m.bytes!=b.bytes || m.iova>kVaLimit-b.bytes
				|| b.write!=(i>=A::Stamp && i<A::Ref0) || m.write!=b.write
				|| (m.iova<img.root+size && img.root<m.iova+m.bytes)) return false;
			for (unsigned j=0;j<i;++j) {
				const auto& other=img.memory[j];
				if (m.iova<other.iova+other.bytes && other.iova<m.iova+m.bytes) return false;
			}
			next+=b.bytes+A::page;
		}
		return 7+((next-1)>>21)==img.tables;
	}

	// Caller passes only a current, immutable front() on the serialized
	// queue. Construct or independently read back every entry including
	// all guard holes, high-level aliases and the read-only scratch page.
	static bool image(const HevcHcp& queue,const Image& img,bool verify)
	{
		using namespace n150_copy;
		const auto* frame=queue.front();
		if (!frame || !valid(*frame,img)) return false;
		const auto& a=frame->addresses;
		const auto pointer=[&](unsigned i) { return (img.root+i*kGpuPage)|3; };
		const auto scratch=leafEntry(img.root+6*kGpuPage,img.pat,false);
		unsigned role=0;
		for (unsigned i=0;i<img.tables;++i) {
			auto* row=img.cpu+512*i;
			for (unsigned j=0;j<512;++j) {
				uint64_t value=scratch;
				if (i==0) value=pointer(j ? 3:1);
				else if (i==1) value=pointer(j ? 4:2);
				else if (i==2) value=pointer(j && 6+j<img.tables ? 6+j:5);
				else if (i==3 || i==4) value=pointer(i+1);
				else if (i==6) value=0;
				else if (i>=7) {
					const auto va=((i-6)<<21)+j*kGpuPage;
					while (role<a.count && va>=a.spans[role].va+a.spans[role].bytes) ++role;
					if (role<a.count && va>=a.spans[role].va)
						value=leafEntry(img.memory[role].iova+va-a.spans[role].va,
							img.pat,a.spans[role].write);
				}
				if (verify) {
					if (static_cast<const volatile uint64_t*>(row)[j]!=value) return false;
				} else row[j]=value;
			}
		}
		return true;
	}
};
}
#endif
