// SPDX-License-Identifier: MIT
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstdio>

using int32=int32_t;
using uint32=uint32_t;
using status_t=int32;
using team_id=int32;
using addr_t=uintptr_t;
using phys_addr_t=uint64_t;
struct physical_entry { phys_addr_t address; size_t size; };
enum { B_OK, B_BAD_VALUE=-1, B_ERROR=-2, B_BAD_ADDRESS=-3, B_BUFFER_OVERFLOW=-4,
	B_CURRENT_TEAM=-1, B_PAGE_SIZE=4096, PAGE_PRESENT=1 };
#define TRACE(x) ((void)0)
#define IS_USER_ADDRESS(x) false
#define min_c std::min
static void panic(const char*) { std::abort(); }
static bool are_interrupts_enabled() { return true; }

constexpr unsigned pages=128;
constexpr addr_t base=0x100000;
constexpr phys_addr_t host=UINT64_C(0x110000000);
static unsigned at,failed,queries,locks;
static bool locked;
struct VMTranslationMap {
	void Lock() { assert(!locked); locked=true; ++locks; }
	void Unlock() { assert(locked); locked=false; }
	status_t Query(addr_t va,phys_addr_t* pa,uint32* flags) {
		assert(locked && va==base+queries*B_PAGE_SIZE && queries<pages);
		const auto page=queries++;
		if (page==failed) return B_BAD_ADDRESS;
		*pa=host+(va-base)+(page==at ? B_PAGE_SIZE:0);
		*flags=PAGE_PRESENT;
		return B_OK;
	}
	status_t QueryInterrupt(addr_t,phys_addr_t*,uint32*) { std::abort(); }
};
struct VMAddressSpace {
	static VMAddressSpace* GetKernel() { static VMAddressSpace kernel; return &kernel; }
	static VMAddressSpace* GetCurrent() { std::abort(); }
	static VMAddressSpace* Get(team_id) { std::abort(); }
	VMTranslationMap* TranslationMap() { static VMTranslationMap map; return &map; }
};
struct VMAddressSpacePutter {
	explicit VMAddressSpacePutter(VMAddressSpace* space) { assert(space==VMAddressSpace::GetKernel()); }
};
#include "vm.inc"
int main()
{
	const auto map=[](unsigned changed,unsigned failure,unsigned n) {
		queries=locks=0;
		at=changed;
		failed=failure;
		physical_entry result{};
		const auto rc=__get_memory_map_haiku(reinterpret_cast<void*>(base),n*4096,&result,1);
		assert(!locked && locks==1);
		if (failure<n) assert(rc==B_BAD_ADDRESS && queries==failure+1);
		else if (changed<n && n>1) assert(rc==B_BUFFER_OVERFLOW && queries==std::max(2u,changed+1));
		else assert(rc==B_OK && result.address==host+(!changed ? 4096:0)
			&& result.size==n*4096 && queries==n);
	};
	for (unsigned n=1;n<=pages;++n) map(pages,pages,n);
	for (unsigned i=0;i<pages;++i) {
		map(i,pages,pages);
		map(pages,i,pages);
	}
	map(0,pages,1); // A changed single leaf must fail the separate PA comparison.
	puts("PASS RenkuOS get_memory_map n=1..128 single VM lock, 128 discontiguous, 128 failed queries, VCS=NOT_RUN");
}
