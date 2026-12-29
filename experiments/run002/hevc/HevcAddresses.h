// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_HEVC_ADDRESSES_H
#define RENKU_RUN002_HEVC_ADDRESSES_H
#include "HevcStorage.h"
#include <string.h>

namespace n150_media {

// Kernel-selected private GPU addresses. All addresses name guarded PPGTT
// spans, never VA surface IDs, host addresses or translated DMA addresses.
// One queue slot per context is in flight. Backing must remain pinned until
// the last display reader and the last dependent decode have both released.
struct HevcAddresses {
	enum Role { Batch, Nal, Stamp, Deblock, DeblockLine, DeblockColumn,
		Metadata, MetadataLine, MetadataColumn, Sao, SaoLine, SaoColumn,
		Output, Mv, Ref0, Col0, Ref1, Col1, Count };
	static constexpr unsigned page=4096,none=UINT32_MAX;
	struct Span {
		uint32_t va,bytes,slot;
		bool write;
	};
	Span spans[Count];
	uint32_t pipe[121],indirect[29];
	unsigned count,tables;
	static constexpr unsigned aligned(unsigned bytes) { return (bytes+page-1)&~(page-1); }

	// The input to this routine has already passed the VA/NAL parser.
	// The IDR has private read-only dummy picture/MV storage, never an
	// alias of its writable output. Unused P positions reuse the active L0.
	bool configure(const HevcStorage& s,unsigned nal,unsigned output,
		const unsigned (&ref)[2],unsigned refs,unsigned l0)
	{
		memset(this,0,sizeof(*this));
		if (!nal || nal>16*1024*1024 || output>=64 || refs>2
			|| (refs ? l0>=refs : l0!=0)) return false;
		for (unsigned i=0;i<2;++i) {
			if (i>=refs) {
				if (ref[i]!=none) return false;
			} else if (ref[i]>=64 || ref[i]==output || (i && ref[i]==ref[0])) return false;
		}
		const unsigned required[]={page,aligned(nal)+page,page,
			s.deblock.line,s.deblock.tileLine,s.deblock.tileColumn,
			s.metadata.line,s.metadata.tileLine,s.metadata.tileColumn,
			s.sao.line,s.sao.tileLine,s.sao.tileColumn,
			s.surfaceBytes,s.mvBytes,s.surfaceBytes,s.mvBytes,s.surfaceBytes,s.mvBytes};
		static_assert(sizeof(required)/sizeof(*required)==Count);
		constexpr unsigned limit=1u<<28;
		unsigned va=0x201000;
		count=refs==2 ? Count:Ref1;
		for (unsigned i=0;i<count;++i) {
			if (!required[i] || required[i]>limit) return false;
			const unsigned bytes=aligned(required[i]);
			if (va>limit-page || bytes>limit-page-va) return false;
			const unsigned slot=i>=Ref0 ? ref[(i-Ref0)/2]:i>=Output ? output:none;
			spans[i]={va,bytes,slot,i>=Stamp && i<Ref0};
			va+=bytes+page;
		}
		// Root, PDP, directory, three scratch levels, scratch page.
		// PTs start at the first occupied 2 MiB interval (index 1).
		tables=7+((va-1)>>21);
		constexpr unsigned mocs=3u<<1; // Requires independent MOCS3 qualification.
		pipe[0]=0x73820077;
		pipe[1]=spans[Output].va;
		pipe[3]=mocs;
		for (unsigned i=0;i<9;++i) {
			pipe[4+i*3]=spans[Deblock+i].va;
			pipe[6+i*3]=mocs;
		}
		pipe[31]=spans[Mv].va;
		pipe[33]=pipe[53]=pipe[82]=mocs;
		for (unsigned i=0;i<8;++i) {
			const auto refIndex=i<refs ? i:l0;
			pipe[37+i*2]=spans[Ref0+refIndex*2].va;
			pipe[66+i*2]=spans[Col0+refIndex*2].va;
		}
		indirect[0]=0x7383001b;
		indirect[1]=spans[Nal].va;
		indirect[3]=mocs;
		indirect[4]=indirect[1]+aligned(nal);
		return true;
	}
};
}
#endif
