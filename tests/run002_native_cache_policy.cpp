// SPDX-License-Identifier: MIT
// Runs the production NativeCachePolicy.cpp open/live/close control flow
// through deterministic VM, map/unmap, owner and MMIO callbacks.
#include <KernelExport.h>
#include <vm/vm_page.h>
#include "../experiments/run002/kernel/NativeCachePolicy.h"
#include <assert.h>
#include <initializer_list>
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
	bool owner=true,forcewake=true;
	bool revoked=false,recoverable=true,recovery=false;
	unsigned depth=0,pins=0,unpins=0,waitingWriters=0;
	unsigned revokeBefore=0,revokeInside=0,revokePosted=0,revokeRollback=0;
	unsigned forward[3]{},backward[3]{},postedReads=0;
	unsigned order[104]{},programmed=0,restored=0;
	bool pendingRead=false;
	unsigned loseWakeAtWrite=0,unstableOriginal=0;
	unsigned ownerCalls=0,loseOwnerAt=0;
	bool quiesceAllowed=true,resumeAllowed=true,partialPark=false,quiesced=false;
	unsigned quiesceCalls=0,resumeCalls=0,writes=0,failWriteAt=0,failWriteFrom=0,corruptWriteAt=0,loseOwnerAtWrite=0;
	unsigned liveReads[2][1024]{};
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

void revoke(Mock& m)
{
	m.revoked=true;
	// An emergency request never waits for the current pin. A conflicting
	// writer remains excluded while this protected operation finishes.
	assert(m.depth);
	++m.waitingWriters;
}
bool enter(void* cookie,uint64_t epoch,bool recovery)
{
	auto& m=*static_cast<Mock*>(cookie);
	assert(epoch==42 && m.depth<2);
	if (m.depth && !recovery && m.programmed+1==m.revokeBefore) revoke(m);
	if (m.depth && recovery && m.restored+1==m.revokeRollback) m.recoverable=false;
	if (!(recovery ? m.recoverable : !m.revoked)) return false;
	if (m.depth) assert(m.recovery==recovery);
	m.recovery=recovery;
	++m.depth; ++m.pins;
	if (m.depth==2 && !recovery && m.programmed+1==m.revokeInside) revoke(m);
	return true;
}
bool leave(void* cookie,uint64_t epoch,bool recovery)
{
	auto& m=*static_cast<Mock*>(cookie);
	assert(epoch==42 && m.depth && m.recovery==recovery);
	if (m.depth==2 && m.owner && m.forcewake) assert(!m.pendingRead);
	--m.depth; ++m.unpins;
	return recovery ? m.recoverable : !m.revoked;
}
bool ownerHeld(void* cookie,uint64_t)
{
	auto& m=*static_cast<Mock*>(cookie);
	++m.ownerCalls;
	return m.owner && m.forcewake && (!m.loseOwnerAt || m.ownerCalls!=m.loseOwnerAt);
}
void diagnostic(void* cookie,uint64_t epoch,const CachePolicyDiagnostic& d)
{
	auto& m=*static_cast<Mock*>(cookie);
	assert(validCachePolicyDiagnostic(d));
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
	++m.reads[which][index];
	if (m.pendingRead) {
		assert(m.depth==2);
		m.pendingRead=false;
		++m.postedReads;
	}
	uint32_t value=view[index];
	if (m.quiesced && !m.writes && m.reads[which][index]==2
		&& ((m.unstableOriginal==1 && !which && index==3)
			|| (m.unstableOriginal==2 && !which && index==0x800/4)
			|| (m.unstableOriginal==3 && which && index==0x24/4))) value^=1;
	// Instability injections are restricted to the live samples after the
	// full register-table programming/readback phase has completed.
	if (!m.quiesced) {
		const unsigned n=++m.liveReads[which][index];
		if (m.unstableView==which+1 && m.unstableIndex==index && n==2)
			value=m.unstableValue;
		if (m.unstableView==which+1 && m.unstableIndex2==index && n==2)
			value=m.unstableValue2;
	}
	return value;
}
bool writeRegister(void* cookie,volatile uint32_t* view,unsigned index,uint32_t value)
{
	auto& m=*static_cast<Mock*>(cookie);
	assert(m.depth==2);
	const unsigned group=view==m.l3 ? 1 : index>=0x800/4 ? 2 : 0;
	const unsigned slot=group==1 ? index-0x20/4+64 : group==2 ? index-0x800/4+96 : index;
	assert(slot<104);
	if (m.recovery) {
		assert(m.recoverable);
		++m.backward[group];
		if (m.restored) assert(slot<m.order[m.restored-1]);
		m.order[m.restored++]=slot;
	} else {
		assert(slot==m.programmed && (!m.revoked || m.revokeInside==slot+1));
		++m.forward[group];
		++m.programmed;
	}
	const unsigned call=++m.writes;
	if (!m.quiesced || call==m.failWriteAt || (m.failWriteFrom && call>=m.failWriteFrom))
		return false;
	view[index]=value;
	m.pendingRead=true;
	if (!m.recovery && call==m.revokePosted) revoke(m);
	if (call==m.corruptWriteAt) view[index]^=1;
	if (call==m.loseOwnerAtWrite) m.owner=false;
	if (call==m.loseWakeAtWrite) m.forcewake=false;
	return true;
}
bool quiesce(void* cookie,uint64_t)
{
	auto& m=*static_cast<Mock*>(cookie);
	++m.quiesceCalls;
	if (m.partialPark) m.quiesced=true;
	if (!m.quiesceAllowed) return false;
	m.quiesced=true;
	return true;
}
bool isQuiesced(void* cookie,uint64_t)
{
	return static_cast<Mock*>(cookie)->quiesced;
}
bool resume(void* cookie,uint64_t)
{
	auto& m=*static_cast<Mock*>(cookie);
	++m.resumeCalls;
	if (!m.resumeAllowed) return false;
	m.quiesced=false;
	return true;
}
}
area_id map_physical_memory(const char*,uint64_t,size_t,unsigned,unsigned,void**) { return B_NOT_ALLOWED; }
status_t delete_area(area_id) { return B_OK; }
const vm_page* vm_lookup_page(uint64_t) { return nullptr; }

static void initialize(Mock& m)
{
	for (unsigned i=0;i<1024;++i) {
		m.mocs[i]=0x90000000u+i;
		m.l3[i]=0xa0000000u+i;
	}
	m.mocs[3]=0x31; // exact Run #84 owner-observed firmware value
	// Only PAT0..3, MOCS3, L3 pair 1 were observed. Everything else is synthetic.
	for (unsigned i=0;i<4;++i) m.mocs[0x800/4+i]=3;
	m.l3[0x24/4]=0x00170013; // exact Run #84 LNCFCMOCS1 value
}
static NativeCachePolicy makePolicy(Mock& m)
{
	CachePowerGuard guard{};
	guard.cookie=&m;
	guard.held=ownerHeld;
	guard.diagnostic=diagnostic;
	guard.quiesce=quiesce;
	guard.quiesced=isQuiesced;
	guard.unquiesce=resume;
	guard.io.cookie=&m;
	guard.io.pageState=pageState;
	guard.io.map=mapPage;
	guard.io.unmap=unmapPage;
	guard.io.read32=readRegister;
	guard.io.write32=writeRegister;
	guard.enter=enter; guard.leave=leave;
	guard.primary=[](void* c)->int32_t { return static_cast<Mock*>(c)->revoked ? B_NOT_ALLOWED:B_OK; };
	return NativeCachePolicy(guard);
}
int main()
{
	// A refused first store has no changed words. Never write the 103 other
	// registers just because a table snapshot exists.
	{
		Mock m{}; initialize(m); m.failWriteAt=1; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(p.close()==B_OK && !m.quiesced && m.unmapCalls==2);
		printf("TL-POLICY first store refused, attempts=%u rollback=%u\n",m.writes,m.writes-1);
		fflush(stdout);
		assert(m.writes==1);
	}
	for (unsigned slot=1;slot<=3;++slot) {
		Mock m{}; initialize(m); m.unstableOriginal=slot;
		auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA && !m.writes);
		assert(p.close()==B_OK && !m.quiesced && m.unmapCalls==2);
	}
	for (unsigned write=1;write<=104;++write) {
		Mock m{}; initialize(m); const auto prior=m;
		m.failWriteAt=write; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(p.close()==B_OK && !m.quiesced);
		// The refused callback did not post. PAT0 already contained 3.
		const unsigned changed=write-1-unsigned(write>97);
		assert(m.writes==write+changed && m.programmed==write && m.restored==changed);
		assert(!memcmp(m.mocs,prior.mocs,sizeof m.mocs) && !memcmp(m.l3,prior.l3,sizeof m.l3));
	}
	{
		Mock m{}; initialize(m); m.loseWakeAtWrite=65;
		auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA && !m.forcewake);
		assert(p.close()==B_BUSY && m.writes==65 && !m.unmapCalls && m.quiesced);
	}
	puts("PASS #84 fields plus synthetic registers: unstable original x3, rollback 104/104, forcewake loss retains");
	// Stop immediately at the next admission. If a token was already
	// obtained, only its own store and posted read can still complete.
	for (unsigned phase=0;phase<3;++phase) {
		for (unsigned write=1;write<=104;++write) {
			Mock m{}; initialize(m); const auto prior=m;
			if (phase==0) m.revokeBefore=write;
			if (phase==1) m.revokeInside=write;
			if (phase==2) m.revokePosted=write;
			auto p=makePolicy(m);
			assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED && m.revoked);
			assert(m.last.reason==CACHE_POLICY_QUIESCE_FAILED && m.last.nativeStatus==B_NOT_ALLOWED);
			const unsigned issued=write-unsigned(phase==0);
			const unsigned mocs=issued<64 ? issued:64;
			const unsigned l3=issued<=64 ? 0 : issued<96 ? issued-64 : 32;
			const unsigned pat=issued<=96 ? 0 : issued-96;
			assert(m.programmed==issued && m.postedReads==issued && m.waitingWriters==1);
			assert(m.forward[0]==mocs && m.forward[1]==l3 && m.forward[2]==pat);
			assert(!m.depth && p.close()==B_OK && p.close()==B_OK);
			assert(m.unmapCalls==2 && m.quiesceCalls==1 && m.resumeCalls==1);
			assert(!m.depth && m.pins==m.unpins && !m.quiesced);
			assert(m.backward[0]==mocs && m.backward[1]==l3 && m.backward[2]==pat-unsigned(pat>0));
			assert(m.restored==issued-unsigned(pat>0) && m.postedReads==issued+m.restored);
			assert(!memcmp(m.mocs,prior.mocs,sizeof m.mocs) && !memcmp(m.l3,prior.l3,sizeof m.l3));
			assert(m.last.reason==CACHE_POLICY_QUIESCE_FAILED && m.last.nativeStatus==B_NOT_ALLOWED);
			assert(m.last.cleanupStatus==B_OK && validCachePolicyDiagnostic(m.last));
		}
	}
	{
		Mock m{}; initialize(m); m.revokePosted=65; m.recoverable=false;
		auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(p.close()==B_BUSY && !m.unmapCalls && !m.restored && m.quiesced);
		m.recoverable=true;
		assert(p.close()==B_BUSY && !m.restored && !m.unmapCalls && m.writes==65);
		assert(m.last.nativeStatus==B_NOT_ALLOWED && m.last.cleanupFirstError==B_BUSY);
	}
	{
		Mock m{}; initialize(m); m.revokePosted=102; m.revokeRollback=3;
		auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED && p.close()==B_BUSY);
		assert(m.programmed==102 && m.restored==2 && m.backward[2]==2);
		assert(m.last.nativeStatus==B_NOT_ALLOWED && m.last.cleanupFirstError==B_BUSY);
		assert(m.pins==m.unpins && !m.unmapCalls && p.close()==B_BUSY && m.writes==104);
	}
	{
		Mock m{}; initialize(m); auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		m.mocs[0x800/4+7]=0x1234; // unrelated register drift cannot be overwritten
		assert(p.close()==B_BUSY && m.mocs[0x800/4+7]==0x1234 && !m.restored);
		assert(!m.unmapCalls && m.quiesced);
	}
	puts("PASS TL-POLICY revoke before pin / after pin / before posting read: 3 x 104, counted MOCS/L3CC/PAT forward and reverse, forced loss retains");
#ifdef N150_DESKTOP_VCS
	// Read-only VD0 observation must not alter tables or allocate another
	// UC map. Only actual MMIO zero qualifies as a sampled idle AUX.
	{
		Mock m{}; initialize(m);
		auto p=makePolicy(m);
		Vd0CacheObservation seen{};
		constexpr unsigned aux=(0x4218-0x4000)/4;
		assert(!p.observeVd0(42,seen) && !seen.matches());
		assert(p.open(42,{kBar,kBytes})==B_OK);
		assert(!p.observeVd0(43,seen) && !m.reads[0][aux]);
		const auto writes=m.writes;
		const auto previous=m.mocs[aux];
		assert(p.observeVd0(42,seen) && seen.aux[1]==previous && !seen.matches());
		m.mocs[aux]=0;
		assert(p.observeVd0(42,seen) && seen.matches() && seen.pat==3);
		for (unsigned i:{3u,0x800u/4,0x804u/4,0x808u/4,0x80cu/4,aux}) {
			m.liveReads[0][i]=0;
			m.unstableView=1;
			m.unstableIndex=i;
			m.unstableValue=m.mocs[i]^1;
			assert(p.observeVd0(42,seen) && !seen.matches());
		}
		m.unstableView=0;
		m.l3[0x24/4]^=1;
		assert(p.observeVd0(42,seen) && !seen.matches());
		m.l3[0x24/4]^=1;
		m.forcewake=false;
		const auto reads=m.reads[0][aux];
		assert(!p.observeVd0(42,seen) && !seen.matches() && m.reads[0][aux]==reads);
		m.forcewake=true;
		m.loseOwnerAt=m.ownerCalls+2;
		assert(!p.observeVd0(42,seen) && !seen.matches() && m.reads[0][aux]==reads+1);
		m.loseOwnerAt=0;
		assert(p.observeVd0(42,seen) && seen.matches() && m.writes==writes && m.mapCalls==2);
		m.mocs[aux]=previous;
		assert(p.close()==B_OK && !p.observeVd0(42,seen) && !seen.matches());
		puts("PASS VD0 cache read-only under lease, six pair drifts, L3, owner loss, AUX busy, no extra maps");
	}
#endif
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
		assert(m.last.validFlags&CACHE_VALID_TABLES_READY);
		assert(validCachePolicyDiagnostic(m.last));
		// Check the complete Gen12 table, not just the entries consumed by
		// the BCS0 validator.
		uint32_t expectedMocs[64];
		uint16_t expectedL3[64];
		for (unsigned i=0;i<64;++i) { expectedMocs[i]=0x37; expectedL3[i]=0x30; }
		auto set=[&](unsigned i,uint32_t mocs,uint16_t l3) {
			expectedMocs[i]=mocs; expectedL3[i]=l3;
		};
		set(2,0x37,0x30); set(3,0x05,0x10); set(4,0x05,0x30); set(5,0x37,0x10);
		set(6,0x17,0x10); set(7,0x17,0x30); set(8,0x27,0x10); set(9,0x27,0x30);
		set(10,0x77,0x10); set(11,0x77,0x30); set(12,0x57,0x10); set(13,0x57,0x30);
		set(14,0x67,0x10); set(15,0x67,0x30); set(16,0x4005,0x10); set(17,0x4005,0x30);
		set(18,0x60037,0x30); set(19,0x737,0x30); set(20,0x337,0x30); set(21,0x137,0x30);
		set(22,0x3b7,0x30); set(23,0x7b7,0x30);
		set(48,0x37,0x30); set(49,0x05,0x30); set(50,0x37,0x10); set(51,0x05,0x10);
		set(60,0x37,0x10); set(61,0x05,0x30); set(62,0x37,0x10); set(63,0x37,0x10);
		for (unsigned i=0;i<64;++i) assert(m.mocs[i]==expectedMocs[i]);
		const uint32_t expectedPat[8]={3,1,2,0,3,3,3,3};
		for (unsigned i=0;i<8;++i) assert(m.mocs[0x800/4+i]==expectedPat[i]);
		for (unsigned i=0;i<32;++i) {
			const uint32_t pair=uint32_t(expectedL3[i*2])|(uint32_t(expectedL3[i*2+1])<<16);
			assert(m.l3[0x20/4+i]==pair);
		}
		unsigned pat=99;
		assert(policy.privatePat(42,pat) && pat==3);
		assert(validCachePolicyDiagnostic(m.last));
		assert(!m.quiesced && m.quiesceCalls==1 && m.resumeCalls==1);
		assert(policy.close()==B_OK);
		assert(m.lastEpoch==42); // cleanup evidence is published before epoch reset
		assert(m.mapCalls==2 && m.unmapCalls==2);
		assert(m.last.reason==CACHE_POLICY_NONE);
		assert(m.mocs[3]==0x31 && m.mocs[0]==0x90000000u);
		for (unsigned i=0;i<8;++i)
			assert(m.mocs[0x800/4+i]==(i<4 ? 3u:0x90000200u+i));
		assert(m.l3[0x24/4]==0x00170013);
		assert(!m.quiesced && m.quiesceCalls==2 && m.resumeCalls==2);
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
		assert(m.mapCalls==0 && p.close()==B_OK);
	}
	{
		Mock m{}; initialize(m); m.pageConflict=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_VM_DESCRIPTOR_CONFLICT_L3CC);
		assert(m.mapCalls==1 && p.close()==B_OK && m.unmapCalls==1);
	}
	// Owner loss before and after each mapping.
	{
		Mock m{}; initialize(m); m.loseOwnerAt=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_LOST_BEFORE_MAP_MOCS_PAT);
		assert(m.mapCalls==0 && p.close()==B_OK);
	}
	{
		Mock m{}; initialize(m); m.loseOwnerAt=3; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_LOST_AFTER_MAP_MOCS_PAT);
		assert(m.mapCalls==1 && p.close()==B_OK && m.unmapCalls==1);
	}
	{
		Mock m{}; initialize(m); m.loseOwnerAt=4; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_LOST_BEFORE_MAP_L3CC);
		assert(m.mapCalls==1 && p.close()==B_OK && m.unmapCalls==1);
	}
	{
		Mock m{}; initialize(m); m.loseOwnerAt=5; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_OWNER_LOST_AFTER_MAP_L3CC);
		assert(m.mapCalls==2 && p.close()==B_OK && m.unmapCalls==2);
	}
	// Each real map operation has its own native failure and null-view branch.
	{
		Mock m{}; initialize(m); m.failMapAt=1; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==-71);
		assert(m.last.reason==CACHE_POLICY_MAP_MOCS_PAT_FAILED);
		assert(p.close()==B_OK);
		assert(m.last.mapMocsPatStatus==-71);
	}
	{
		Mock m{}; initialize(m); m.failMapAt=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==-72);
		assert(m.last.reason==CACHE_POLICY_MAP_L3CC_FAILED);
		assert(m.last.mapL3ccStatus==-72);
		assert(p.close()==B_OK && m.unmapCalls==1);
	}
	{
		Mock m{}; initialize(m); m.nullMapAt=1; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(m.last.reason==CACHE_POLICY_MAP_MOCS_PAT_NULL);
		assert(p.close()==B_OK && m.unmapCalls==1);
	}
	{
		Mock m{}; initialize(m); m.nullMapAt=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(m.last.reason==CACHE_POLICY_MAP_L3CC_NULL);
		assert(p.close()==B_OK && m.unmapCalls==2);
	}
	// The Run #84 firmware values are snapshotted, replaced with the complete
	// Gen12 profile, and restored on close; they are not treated as an ABI.
	{
		Mock m{}; initialize(m); m.mocs[3]=4; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		assert(m.mocs[3]==0x05);
		assert(p.close()==B_OK && m.mocs[3]==4);
	}
	{
		Mock m{}; initialize(m); m.mocs[0x800/4]=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		assert(m.mocs[0x800/4]==3 && m.mocs[0x804/4]==1);
		assert(p.close()==B_OK);
	}
	{
		Mock m{}; initialize(m); m.l3[0x24/4]=0x00110000; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		assert(m.l3[0x24/4]==0x00100030);
		assert(p.close()==B_OK && m.l3[0x24/4]==0x00110000);
	}
	// A firmware PAT table with no Gen12 UC entry is repaired to PAT3=UC.
	{
		Mock m{}; initialize(m);
		m.mocs[0x804/4]=1; m.mocs[0x808/4]=2; m.mocs[0x80c/4]=3;
		auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		unsigned pat=0;
		assert(p.privatePat(42,pat) && pat==3);
		assert(p.close()==B_OK);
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
		m.unstableView=0;
		assert(!p.live(42) && m.last.reason==CACHE_POLICY_SAMPLE_UNSTABLE_MOCS3);
		assert(p.close()==B_OK);
	}
	{
		Mock m{}; initialize(m); m.unstableView=1; m.unstableIndex=0x800/4;
		m.unstableValue=2; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_SAMPLE_UNSTABLE_PAT_INDEX);
		assert(p.close()==B_OK);
	}
	{
		Mock m{}; initialize(m); m.unstableView=2; m.unstableIndex=0x24/4;
		m.unstableValue=0x00110000; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_NOT_ALLOWED);
		assert(m.last.reason==CACHE_POLICY_SAMPLE_UNSTABLE_L3CC3);
		assert(p.close()==B_OK);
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
		assert(p.privatePat(42,firstPat) && firstPat==3);
		m.mocs[0x800/4+firstPat]=1;
		unsigned pat=0;
		assert(!p.privatePat(42,pat));
		assert(m.last.reason==CACHE_POLICY_PAT_TABLE_MISMATCH);
		assert(m.last.item==CACHE_ITEM_PAT_TABLE);
		const int unmaps=m.unmapCalls;
		assert(p.close()==B_BUSY);
		assert(m.unmapCalls==unmaps);
		assert(p.open(42,{kBar,kBytes})==B_BUSY);
		assert(m.mapCalls==2);
	}
	// Cache tables cannot be touched unless the engine-park callback proves
	// every affected engine stopped; no write is attempted on refusal.
	{
		Mock m{}; initialize(m); m.quiesceAllowed=false; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BUSY);
		assert(m.writes==0 && m.quiesceCalls==1);
		assert(p.close()==B_OK && m.unmapCalls==2);
	}
	// Partial park refusal is unwound; no MMIO write is made before the
	// callback proves the engines have reached the parked state.
	{
		Mock m{}; initialize(m); m.partialPark=true; m.quiesceAllowed=false; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BUSY);
		assert(m.writes==0 && m.quiesced);
		assert(p.close()==B_OK && !m.quiesced && m.resumeCalls==1);
	}
	// A successful write which fails readback is treated exactly like a
	// partial initialization and restores the snapshot before resuming.
	{
		Mock m{}; initialize(m); const uint32_t oldMocs3=m.mocs[3];
		m.corruptWriteAt=10; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(p.close()==B_OK && m.mocs[3]==oldMocs3 && !m.quiesced);
	}
	// A partial programming failure verifies all 104 original registers before
	// the engines resume; the failed candidate must not leave mixed tables.
	{
		Mock m{}; initialize(m); const uint32_t oldMocs3=m.mocs[3];
		const uint32_t oldPat0=m.mocs[0x800/4],oldL3=m.l3[0x24/4];
		m.failWriteAt=10; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(p.close()==B_OK);
		assert(m.mocs[3]==oldMocs3 && m.mocs[0x800/4]==oldPat0 && m.l3[0x24/4]==oldL3);
		assert(!m.quiesced && m.quiesceCalls==1 && m.resumeCalls==1);
	}
	// Losing the retained owner mid-programming forbids rollback writes
	// without authority; keep the park and mappings quarantined.
	{
		Mock m{}; initialize(m); m.loseOwnerAtWrite=10; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(m.last.reason==CACHE_POLICY_TABLE_INIT_FAILED);
		assert(p.close()==B_BUSY);
		assert(!m.owner && m.quiesced && m.unmapCalls==0);
	}
	// If rollback itself fails, retain mappings and the park/owner rather than
	// unmap register windows or claim cleanup.
	{
		Mock m{}; initialize(m); m.failWriteAt=10; m.failWriteFrom=11; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==B_BAD_DATA);
		assert(p.close()==B_BUSY);
		assert(m.quiesced && m.unmapCalls==0);
	}
	// Cleanup failure remains separate, is retryable, and cannot replace cause.
	{
		Mock m{}; initialize(m); m.failMapAt=2; m.failUnmapAt=1; auto p=makePolicy(m);
		assert(p.open(42,{kBar,kBytes})==-72);
		assert(m.last.reason==CACHE_POLICY_MAP_L3CC_FAILED);
		assert(p.close()==B_BUSY);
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
		assert(p.close()==B_OK);
		m.failMapAt=0; m.ownerCalls=0;
		initialize(m);
		assert(p.open(42,{kBar,kBytes})==B_OK);
		assert(p.close()==B_OK);
	}
	puts("PASS: NativeCachePolicy production open/live/close mock branches");
	return 0;
}
