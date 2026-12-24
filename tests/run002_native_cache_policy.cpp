// SPDX-License-Identifier: MIT
// Runs the production NativeCachePolicy.cpp open/live/close control flow
// through deterministic VM, map/unmap, owner and MMIO callbacks.
#include <KernelExport.h>
#include <vm/vm_page.h>
#include "../experiments/run002/kernel/NativeCachePolicy.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace n150_copy;

namespace {
constexpr uint64_t kBar=UINT64_C(0x10000000);
constexpr uint64_t kBytes=UINT64_C(16)<<20;
struct Mock {
	uint32_t mocs[1024]{};
	uint32_t l3[1024]{};
	uint8_t reads[2][1024]{};
	bool owner=true;
	unsigned ownerCalls=0,loseOwnerAt=0;
	unsigned pageConflict=0;
	bool pageFound[2]{};
	uint32_t pageStateValue[2]{};
	int mapCalls=0,failMapAt=0,nullMapAt=0;
	int unmapCalls=0,failUnmapAt=0;
	int unstableView=0;
	unsigned unstableIndex=UINT32_MAX,unstableIndex2=UINT32_MAX;
	uint32_t unstableValue=0,unstableValue2=0;
	CachePolicyDiagnostic last{};
	uint64_t lastEpoch=0;
	unsigned diagnosticCalls=0;
};

bool ownerHeld(void* cookie,uint64_t)
{
	auto& m=*static_cast<Mock*>(cookie);
	++m.ownerCalls;
	return m.owner && (!m.loseOwnerAt || m.ownerCalls!=m.loseOwnerAt);
}
void diagnostic(void* cookie,uint64_t epoch,const CachePolicyDiagnostic& d)
{
	auto& m=*static_cast<Mock*>(cookie);
	m.lastEpoch=epoch;
	m.last=d;
	++m.diagnosticCalls;
}
void pageState(void* cookie,uint64_t at,bool& found,uint32_t& state)
{
	auto& m=*static_cast<Mock*>(cookie);
	const unsigned slot=at==kBar+0x4000 ? 0 : 1;
	found=m.pageFound[slot] || m.pageConflict==slot+1;
	state=m.pageConflict==slot+1 ? 1 : m.pageStateValue[slot];
}
int32_t mapPage(void* cookie,const char*,uint64_t at,size_t,unsigned,unsigned,void** view)
{
	auto& m=*static_cast<Mock*>(cookie);
	const int call=++m.mapCalls;
	if (m.failMapAt==call) { *view=nullptr; return -70-call; }
	const unsigned slot=at==kBar+0x4000 ? 0 : 1;
	*view=m.nullMapAt==call ? nullptr : slot==0
		? static_cast<void*>(m.mocs) : static_cast<void*>(m.l3);
	return 100+call;
}
int32_t unmapPage(void* cookie,int32_t)
{
	auto& m=*static_cast<Mock*>(cookie);
	const int call=++m.unmapCalls;
	return m.failUnmapAt==call ? B_BUSY : B_OK;
}
uint32_t readRegister(void* cookie,const volatile uint32_t* view,unsigned index)
{
	auto& m=*static_cast<Mock*>(cookie);
	const int which=view==m.mocs ? 0 : 1;
	const unsigned n=++m.reads[which][index];
	uint32_t value=view[index];
	if (m.unstableView==which+1 && m.unstableIndex==index && n==2)
		value=m.unstableValue;
	if (m.unstableView==which+1 && m.unstableIndex2==index && n==2)
		value=m.unstableValue2;
	return value;
}
}
area_id map_physical_memory(const char*,uint64_t,size_t,unsigned,unsigned,void**) { return B_NOT_ALLOWED; }
status_t delete_area(area_id) { return B_OK; }
const vm_page* vm_lookup_page(uint64_t) { return nullptr; }

static void initialize(Mock& m)
{
	m.mocs[3]=5;
	m.mocs[0x800/4]=3;
	m.mocs[0x804/4]=0;
	m.mocs[0x808/4]=2;
	m.mocs[0x80c/4]=3;
	m.l3[0x24/4]=0x00100000;
}
static NativeCachePolicy makePolicy(Mock& m)
{
	CachePowerGuard guard{};
	guard.cookie=&m;
	guard.held=ownerHeld;
	guard.diagnostic=diagnostic;
	guard.io.cookie=&m;
	guard.io.pageState=pageState;
	guard.io.map=mapPage;
	guard.io.unmap=unmapPage;
	guard.io.read32=readRegister;
	return NativeCachePolicy(guard);
}
int main()
{
	// Successful real open/live/read/close path.
	{
		Mock m{}; initialize(m);
		auto policy=makePolicy(m);
		assert(policy.open(42,{kBar,kBytes})==B_OK);
		// open() performs the initial live() sample before publishing
		// OPEN_COMPLETE; the provider may not claim completion without both
		// bounded samples and a stable selected PAT.
		assert(m.last.validFlags&CACHE_VALID_OPEN_COMPLETE);
		assert(m.last.validFlags&CACHE_VALID_SAMPLE0);
		assert(m.last.validFlags&CACHE_VALID_SAMPLE1);
		assert(m.last.validFlags&CACHE_VALID_SAMPLE_STABILITY);
		assert(m.last.validFlags&CACHE_VALID_SELECTED_PAT);
		assert(m.last.sampleStability==CACHE_SAMPLE_STABLE);
		assert(validCachePolicyDiagnostic(m.last));
		unsigned pat=99;
		assert(policy.privatePat(42,pat) && pat==1);
		assert(validCachePolicyDiagnostic(m.last));
		assert(policy.close()==B_OK);
		assert(m.lastEpoch==42); // cleanup evidence is published before epoch reset
		assert(m.mapCalls==2 && m.unmapCalls==2);
		assert(m.last.reason==CACHE_POLICY_NONE);
		assert(m.last.validFlags&CACHE_VALID_OPEN_COMPLETE);
		assert(m.last.cleanupStatus==B_OK);
		assert(m.last.validFlags&CACHE_VALID_CLEANUP_COMPLETE);
	}
	// Every independent pre-map validation branch.
	{
		Mock m{}; initialize(m); auto p=makePolicy(m);
		assert(p.open(0,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_INVALID_EPOCH);
	}
	{
		Mock m{}; initialize(m);
		CachePowerGuard g{}; g.cookie=&m; g.diagnostic=diagnostic;
		g.io={&m,pageState,mapPage,unmapPage,readRegister};
		NativeCachePolicy noOwner(g);
		assert(noOwner.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_CALLBACK_MISSING);
	}
	{
		Mock m{}; initialize(m); m.owner=false; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_NOT_HELD);
	}
	{
		Mock m{}; initialize(m); auto p=makePolicy(m);
		assert(p.open(42,{0,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_BAR_BASE_ZERO);
	}
	{
		Mock m{}; initialize(m); auto p=makePolicy(m);
		assert(p.open(42,{kBar+4096,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_BAR_ALIGNMENT);
	}
	{
		Mock m{}; initialize(m); auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes-4096})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_BAR_SIZE);
	}
	{
		Mock m{}; initialize(m); auto p=makePolicy(m);
		assert(p.open(42,{UINT64_C(1)<<39,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_BAR_RANGE);
	}
	// VM descriptor conflicts are checked independently for each BAR page.
	{
		Mock m{}; initialize(m); m.pageConflict=1; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_MOCS_PAT);
		assert(m.mapCalls==0);
	}
	{
		Mock m{}; initialize(m); m.pageConflict=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_L3CC);
		assert(m.mapCalls==1 && m.unmapCalls==1);
	}
	// Owner loss before and after each mapping.
	{
		Mock m{}; initialize(m); m.loseOwnerAt=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_LOST_BEFORE_MAP_MOCS_PAT);
		assert(m.mapCalls==0);
	}
	{
		Mock m{}; initialize(m); m.loseOwnerAt=3; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_LOST_AFTER_MAP_MOCS_PAT);
		assert(m.mapCalls==1 && m.unmapCalls==1);
	}
	{
		Mock m{}; initialize(m); m.loseOwnerAt=4; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_LOST_BEFORE_MAP_L3CC);
		assert(m.mapCalls==1 && m.unmapCalls==1);
	}
	{
		Mock m{}; initialize(m); m.loseOwnerAt=5; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_LOST_AFTER_MAP_L3CC);
		assert(m.mapCalls==2 && m.unmapCalls==2);
	}
	// Each real map operation has its own native failure and null-view branch.
	{
		Mock m{}; initialize(m); m.failMapAt=1; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==-71);
		assert(m.last.reason==CACHE_POLICY_MAP_MOCS_PAT_FAILED);
		assert(m.last.mapMocsPatStatus==-71);
	}
	{
		Mock m{}; initialize(m); m.failMapAt=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==-72);
		assert(m.last.reason==CACHE_POLICY_MAP_L3CC_FAILED);
		assert(m.last.mapL3ccStatus==-72 && m.unmapCalls==1);
	}
	{
		Mock m{}; initialize(m); m.nullMapAt=1; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(m.last.reason==CACHE_POLICY_MAP_MOCS_PAT_NULL);
		assert(m.unmapCalls==1);
	}
	{
		Mock m{}; initialize(m); m.nullMapAt=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(m.last.reason==CACHE_POLICY_MAP_L3CC_NULL);
		assert(m.unmapCalls==2);
	}
	// Values used by the existing predicate are diagnosed without relaxing it.
	{
		Mock m{}; initialize(m); m.mocs[3]=4; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_MOCS3_MISMATCH);
		assert(m.last.samples[0].mocs3==4);
	}
	{
		Mock m{}; initialize(m); m.mocs[0x800/4]=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_PAT0_MISMATCH);
	}
	{
		Mock m{}; initialize(m); m.l3[0x24/4]=0x00110000; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_L3CC_MISMATCH);
	}
	// Stable but unavailable PAT table versus a table changing between samples.
	{
		Mock m{}; initialize(m);
		m.mocs[0x804/4]=1; m.mocs[0x808/4]=2; m.mocs[0x80c/4]=3;
		auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_NO_COMMON_PAT);
	}
	{
		Mock m{}; initialize(m);
		m.mocs[0x804/4]=0; m.mocs[0x808/4]=3; m.mocs[0x80c/4]=3;
		m.unstableView=1; m.unstableIndex=0x804/4; m.unstableValue=1;
		m.unstableIndex2=0x808/4; m.unstableValue2=0;
		auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_SAMPLE_UNSTABLE_PAT_INDEX);
	}
	// The UC bitmask may stay empty while the PAT register words still
	// change. This is unstable hardware state, not a stable no-common-PAT case.
	{
		Mock m{}; initialize(m);
		m.mocs[0x804/4]=1; m.mocs[0x808/4]=2; m.mocs[0x80c/4]=3;
		m.unstableView=1; m.unstableIndex=0x804/4; m.unstableValue=2;
		auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_SAMPLE_UNSTABLE_PAT_INDEX);
	}
	// Instability of MOCS3, PAT0 and the L3CC entry is kept distinct.
	{
		Mock m{}; initialize(m); m.unstableView=1; m.unstableIndex=3;
		m.unstableValue=4; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_SAMPLE_UNSTABLE_MOCS3);
	}
	{
		Mock m{}; initialize(m); m.unstableView=1; m.unstableIndex=0x800/4;
		m.unstableValue=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_SAMPLE_UNSTABLE_PAT0);
	}
	{
		Mock m{}; initialize(m); m.unstableView=2; m.unstableIndex=0x24/4;
		m.unstableValue=0x00110000; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_SAMPLE_UNSTABLE_L3CC3);
	}
	// Owner loss after a previously successful sampling pass retains mappings.
	{
		Mock m{}; initialize(m); auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		m.loseOwnerAt=m.ownerCalls+2; // live(): owner before sample, then after sample
		unsigned pat=0;
		assert(!p.privatePat(42,pat));
		assert(m.last.reason==CACHE_POLICY_OWNER_LOST_AFTER_SAMPLE);
		assert(p.close()==B_BUSY);
		assert(m.unmapCalls==0);
	}
	// The selected UC PAT may become unusable after open. This is a live
	// policy failure and must retain already-mapped pages for quarantine.
	{
		Mock m{}; initialize(m); auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		unsigned firstPat=99;
		assert(p.privatePat(42,firstPat) && firstPat==1);
		m.mocs[0x800/4+firstPat]=1;
		unsigned pat=0;
		assert(!p.privatePat(42,pat));
		assert(m.last.reason==CACHE_POLICY_SELECTED_PAT_UNUSABLE);
		assert(m.last.item==CACHE_ITEM_PAT1);
		const int unmaps=m.unmapCalls;
		assert(p.close()==B_BUSY);
		assert(m.unmapCalls==unmaps);
		assert(p.open(42,{kBar,kBytes})==B_BUSY);
		assert(m.mapCalls==2);
	}
	// Cleanup failure remains separate, is retryable, and cannot replace cause.
	{
		Mock m{}; initialize(m); m.failMapAt=2; m.failUnmapAt=1; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BUSY);
		assert(m.last.reason==CACHE_POLICY_MAP_L3CC_FAILED);
		assert(m.last.cleanupStatus==B_BUSY && m.last.cleanupFirstError==B_BUSY);
		m.failUnmapAt=0;
		assert(p.close()==B_OK);
		assert(m.last.reason==CACHE_POLICY_MAP_L3CC_FAILED);
		assert(m.last.cleanupStatus==B_OK && m.last.cleanupFirstError==B_BUSY);
		assert(m.last.validFlags&CACHE_VALID_CLEANUP_COMPLETE);
	}
	{
		Mock m{}; initialize(m); auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		m.failUnmapAt=1;
		assert(p.close()==B_BUSY);
		assert(m.last.reason==CACHE_POLICY_CLEANUP_FAILED);
		assert(m.last.cleanupStatus==B_BUSY);
		m.failUnmapAt=0;
		assert(p.close()==B_OK);
		assert(m.last.reason==CACHE_POLICY_CLEANUP_FAILED);
		assert(m.last.cleanupStatus==B_OK && m.last.cleanupFirstError==B_BUSY);
	}
	// A mapped-page failure with proven cleanup permits a clean retry.
	{
		Mock m{}; initialize(m); m.failMapAt=1; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==-71);
		m.failMapAt=0; m.ownerCalls=0;
		initialize(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		assert(p.close()==B_OK);
	}
	puts("PASS: NativeCachePolicy production open/live/close mock branches");
	return 0;
}
