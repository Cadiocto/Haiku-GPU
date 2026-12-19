// SPDX-License-Identifier: MIT
#include "PpgttAddressSpace.h"

namespace n150_copy {
bool buildAddressSpace(const DmaPage* tables,unsigned nt,const VmBinding* b,
	unsigned nb,unsigned pat,const DmaRange* excluded,size_t denied,
	uint64_t& root,unsigned& used)
{
	if (!tables || nt<8 || nt>kPpgttMaxTables || !b || !nb || nb>kPpgttMaxBindings
		|| pat>3 || !denied || !excluded || denied>64) return false;
	for (size_t i=0;i<denied;++i) {
		const auto& x=excluded[i];
		if (!x.bytes || x.start>=kVaLimit || x.bytes>kVaLimit-x.start) return false;
	}
	const auto permitted=[&](DmaPage p) {
		const auto at=reinterpret_cast<uintptr_t>(p.cpu);
		if (!at || (at&4095) || at>UINTPTR_MAX-4095 || !validDmaPage(p.dma)) return false;
		for (size_t i=0;i<denied;++i) if (intersectsDmaPage(p.dma,excluded[i])) return false;
		return true;
	};
	const auto alias=[](DmaPage a,DmaPage b) { return a.cpu==b.cpu || a.dma==b.dma; };
	for (unsigned i=0;i<nt;++i) {
		if (!permitted(tables[i])) return false;
		for (unsigned j=0;j<i;++j) if (alias(tables[i],tables[j])) return false;
	}
	// Caller data must not reside in a target table backing CPU page. Capture
	// only validated bindings before any store so mutable metadata cannot
	// become a page-table source during construction.
	VmBinding chosen[kPpgttMaxBindings];
	for (unsigned i=0;i<nb;++i) {
		chosen[i]=b[i];
		const auto& x=chosen[i];
		if (!x.va || (x.va & 4095) || x.va>kVaLimit-kGpuPage || !permitted(x.page)) return false;
		for (unsigned j=0;j<nt;++j) if (alias(x.page,tables[j])) return false;
		for (unsigned j=0;j<i;++j)
			if (x.va==chosen[j].va || alias(x.page,chosen[j].page)) return false;
	}
	// 0/1 root and active PDP; 4-7 scratch cascade. Preserve compact
	// 2/3 first PD/PT allocation to match the initial fixed BCS/RCS layout.
	struct Slot { uint32_t key; unsigned table; };
	Slot pd[kPpgttMaxTables]{}, pt[kPpgttMaxTables]{};
	unsigned nPd=0,nPt=0,next=8, assignment[kPpgttMaxBindings]{};
	unsigned parent[kPpgttMaxTables]{};
	for (unsigned i=0;i<nb;++i) {
		const uint32_t gig=uint32_t(chosen[i].va>>30);
		const uint32_t large=uint32_t(chosen[i].va>>21);
		unsigned pi=0,ti=0;
		while (pi<nPd && pd[pi].key!=gig) ++pi;
		if (pi==nPd) {
			const auto index=nPd==0 ? 2 : next++;
			if (index>=nt) return false;
			pd[nPd++]={gig,index};
		}
		while (ti<nPt && pt[ti].key!=large) ++ti;
		if (ti==nPt) {
			const auto index=nPt==0 ? 3 : next++;
			if (index>=nt) return false;
			parent[nPt]=pd[pi].table;
			pt[nPt++]={large,index};
		}
		assignment[i]=pt[ti].table;
	}
	// Retain a local copy of the validated table descriptors themselves.
	DmaPage owned[kPpgttMaxTables];
	for (unsigned i=0;i<nt;++i) owned[i]=tables[i];
	const auto link=[&](unsigned i) { return owned[i].dma|3; };
	const auto scratch=leafEntry(owned[7].dma,pat,false);
	fillPage(owned[7].cpu,0);
	fillPage(owned[6].cpu,scratch);
	fillPage(owned[5].cpu,link(6));
	fillPage(owned[4].cpu,link(5));
	fillPage(owned[0].cpu,link(4));
	fillPage(owned[1].cpu,link(5));
	owned[0].cpu[0]=link(1);
	for (unsigned i=0;i<nPd;++i) {
		fillPage(owned[pd[i].table].cpu,link(6));
		owned[1].cpu[pd[i].key]=link(pd[i].table);
	}
	for (unsigned i=0;i<nPt;++i) {
		fillPage(owned[pt[i].table].cpu,scratch);
		owned[parent[i]].cpu[pt[i].key & 511]=link(pt[i].table);
	}
	for (unsigned i=0;i<nb;++i)
		owned[assignment[i]].cpu[(chosen[i].va/4096)&511]=leafEntry(chosen[i].page.dma,pat,chosen[i].writable);
	root=owned[0].dma;
	used=next;
	return true;
}
}
