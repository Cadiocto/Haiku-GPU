// SPDX-License-Identifier: MIT
// AV1 Gen12 cache-line layout, checked independently against Intel's
// InitDefaultFrameContextBuffer and Mesa ANV init_all_av1_entry.
#pragma once
#include "Gen12Entropy.h"

namespace n150_tiles {
struct Gen12AvpTable {
	// Each row begins on a 64-byte boundary. Only its leading words
	// are CDFs. Never propagate opaque padding as reference state.
	static constexpr uint8_t used[]={
		12,27,27,27,27,28,3,3,3,12,21,24,24,24,24,24,
		24,24,24,24,24,24,24,12,24,24,24,24,24,24,12,26,
		26,26,26,26,26,13,21,2,30,12,30,12,30,30,30,30,
		30,30,30,30,30,30,12,32,32,32,32,32,32,16,3,18,
		7,30,30,30,30,18,5,10,15,20,25,30,28,7,5,10,
		15,20,25,30,28,7,32,32,1,16,20,24,28,32,27,9,
		30,10,32,32,26,32,32,16,30,30,30,30,30,30,30,30,
		30,30,30,30,30,30,30,30,30,30,30,30,30,30,30,30,
		30,30,30,30,30,30,30,30,30,30,30,30,30,30,30,30,
		30,30,6,30,30,30,30,30,30,30,30,30,30,30,30,30,
		30,30,30,30,30,30,30,30,2,1,1,1,22,4,3,2,
		20,20,2,6,12,2,2,3,3,24,24,30,30,22,22,4,
		4,21,5,5,9,9,6,18,28,28,6,2,6,3,2,20,
		20,2,6,12,2,2,4,12,22,30,30,30,30,30,30,30,
		30,30,30,30,3,22,32,12,6,6,22,32,
	};
	// AOM_CDFn stores n-1 inverse cumulative probabilities. The
	// terminal point is implicit and each group fits one cache line.
	static constexpr uint8_t group[]={
		3,9,9,9,9,7,1,3,3,3,7,12,12,12,12,12,
		12,12,12,12,12,12,12,12,12,12,12,12,12,12,12,13,
		13,13,13,13,13,13,1,1,6,6,6,6,6,6,6,6,
		6,6,6,6,6,6,6,4,4,4,4,4,4,4,1,2,
		7,15,15,15,6,6,1,2,3,4,5,6,7,7,1,2,
		3,4,5,6,7,7,1,1,1,4,5,6,7,8,9,9,
		10,10,1,1,1,2,2,2,3,3,3,3,3,3,3,3,
		3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
		3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,
		3,3,1,3,3,3,3,3,3,3,3,3,3,3,3,3,
		3,3,3,3,3,3,3,3,2,1,1,1,1,4,3,1,
		1,10,1,3,3,1,1,1,1,12,12,15,15,11,11,1,
		1,1,1,1,1,1,1,1,7,7,1,1,1,3,1,1,
		10,1,3,3,1,1,1,3,1,15,15,15,15,15,15,15,
		15,15,15,15,1,1,2,2,1,1,1,2,
	};
	static_assert(sizeof(group)==sizeof(used));
	static_assert(sizeof(used)==236 && sizeof(Av1Table)==sizeof(used)*64);
	static bool valid(const Av1Table& table)
	{
		for (unsigned row=0;row<sizeof(used);++row) {
			const auto* line=table.entries+row*32;
			for (unsigned i=0;i<used[row];i+=group[row]) {
				uint16_t previous=32767;
				for (unsigned j=0;j<group[row];++j) {
					const auto value=line[i+j];
					if (!value || value>previous) return false;
					previous=value;
				}
			}
		}
		return true;
	}
	static bool normalize(Av1Table& table)
	{
		if (!valid(table)) return false;
		for (unsigned row=0;row<sizeof(used);++row)
			for (unsigned i=used[row];i<32;++i) table.entries[row*32+i]=0;
		return true;
	}
};
}
