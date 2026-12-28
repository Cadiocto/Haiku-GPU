// SPDX-License-Identifier: MIT
// Linux-only integration lab. No system devices, real addresses, DMA or GPU.
#include "mock.h"
#include "NativeTranslatedDma.h"
#include "BootReservationCheck.h"
#include "CandidatePlatformContract.h"
#include "N150DmarProfile.h"
extern "C" module_info* modules[];
bool gKernelShutdown=false;
#include "NativeCache.h"
#include "NativeCopySession.h"
#include "CandidateBootExercise.h"
#include "CandidateBootProfile.h"
#include "CandidateReportState.h"
#include "NativePciLease.h"
#include "N150GateCore.h"
#include "GgttGate.h"
extern "C" int panelOpen(n150_display_owner_info**,status_t (*)(),void (*)(bool),const char*);
extern "C" void panelRevoke(unsigned);
extern "C" bool panelPolling();
extern "C" void panelGgttGone(int32_t id);
extern "C" const n150_ggtt_gate* panelGgtt(int32_t (*)(uint64_t,void**));
extern "C" void panelClose(bool);
extern "C" bool panelSame(const n150_copy::NativeScanoutInfo*,const n150_copy::NativeScanoutInfo*);
#include "NativeAmlVtd.h"
extern n150_candidate_boot_exercise gN150BootExercise;
extern n150_candidate_boot_profile gN150VendorProfile;
extern int runReport(int);
#include "CopyJob.h"
#include "BcsContext.h"
#include "GgttReservation.h"
#include "Run002DmarSnapshot.h"
#include <boot/n150_efi_reservations.h>
#include <cassert>
#include <initializer_list>
#include <cstdio>
#include <cstdarg>
static unsigned layout93;
static constexpr unsigned kLayout95=7;
static unsigned timing95,execution95,cleanup95;
static char preparation[256],origin14[256],submission14[256];
static char scan4Line[256],proofLine[256];
static unsigned summaries,diagnostics,merges,missingCache;
static bool omitTraceV4;
static bool legacyTraceFormat;
static unsigned sidFault,sessionRefusals;
static bool directSessionTest;
enum SessionChange { StableId, ProfileId, ReturnId, ReportId };
static SessionChange sessionChange;
void dprintf(const char* fmt,...)
{
	char line[256];
	va_list ap;
	va_start(ap,fmt);
	const auto n=vsnprintf(line,sizeof line,fmt,ap);
	va_end(ap);
	assert(n>0 && size_t(n)<sizeof line);
	if (strstr(line,"n150_session_refused stage=launch ")) ++sessionRefusals;
	// TL04/TL05 checkers consume their original envelope. Validate the real
	// kernel framing and ID before adapting only that historical output.
	if (legacyTraceFormat && !strncmp(line,"n150_sid=",9)) {
		assert(n>=47 && !strncmp(line,"n150_sid=0102030405060708090a0b0c0d0e0f10 ",42));
		assert(!strcmp(line+n-5," end\n"));
		line[n-5]='\n';
		line[n-4]=0;
		memmove(line,line+42,strlen(line+42)+1);
	}
	const char* event=!strncmp(line,"n150_sid=",9) ? line+42:line;
	if (!strncmp(event,"n150_origin ",12)) strcpy(origin14,event);
	if (!strncmp(event,"n150_submission ",16)) strcpy(submission14,event);
	if (!strncmp(event,"n150_scan4 ",11)) strcpy(scan4Line,event);
	if (!strncmp(event,"n150_proof ",11)) strcpy(proofLine,event);
	if (!strncmp(event,"n150_final ",11)) {
		if (sessionChange) assert(!strncmp(line,"n150_sid=0102030405060708090a0b0c0d0e0f10 ",42));
		++summaries;
	}
	if (!strncmp(event,"n150_prepare ",13)) {
		++diagnostics;
		strcpy(preparation,line);
	}
	if (strstr(line,"n150_execution_final merged=1 ")) ++merges;
	if (strstr(line,"n150_cache_final v4=unavailable")) ++missingCache;
	if (layout93==kLayout95) {
		if (!strncmp(line,"n150_timing ",12)) {
			++timing95;
			assert(strstr(line," submit_us=0 poll_us=0 return_us="));
			assert(strstr(line," budget_us=90000\n"));
		}
		if (!strcmp(line,"n150_execution_final merged=1 gpu=NONE verification=NONE\n"))
			++execution95;
		if (!strcmp(line,"n150_cleanup_final cleanupReported=1 status=0\n"))
			++cleanup95;
		assert(strncmp(line,"n150_capture ",13));
	}
	fputs(line,stdout);
}
#include <sys/wait.h>
#include <sys/mman.h>
#include <unistd.h>
using namespace n150_copy;

namespace ctl15 {
static bool enabled;
static bool externalReset();
static bool watchMap(unsigned,void**,area_id&);
static bool dropWatch();
static void tick();
static void leave();
static void pin(bool);
static void exclusive();
static void step();
static void mode();
static void stop();
static bool pending();
static void complete();
static void entry();
}
namespace gt14 {
enum Case { Off, Clean, Prior, UnknownBefore, OldBits, Reset, Mode,
	FirstWord, Descriptor, BeforeLoad, Pulse, AfterLoad, UnknownAfter,
	AtStop, Third, Seventh, Copy, Fill, Cancel, Resumed, Cache, Power, PreBind, PostResume, Count };
static Case test;
static void change(Case);
static void tick();
static void leave();
}
namespace capture12 {
static unsigned scenario,modified,expected;
static void gate();
}
namespace return12 {
static bool enabled;
static void observe(bool storeGuard);
static void reference(const char* name,int delta);
}
namespace guard11 {
static void tick();
static void enter();
static void leave();
static bool restored();
static constexpr unsigned kQueueBase=0x22510;
// Distinct, nonzero disabled dwords. Zero stores are visible, and every
// unused SQ entry starts invalid, including the last entry at E7.
static constexpr uint32_t seed(unsigned i) { return 0x00100000u+(i<<12); }
}
namespace {
// Only the CAP/ECAP pair in FourOnly was seen on other N150 hosts.
// The rest is synthetic, including the dormant tree and its ownership.
enum Profile { Original, FourOnly, BothOldFour, BadPrior, HighBranch,
	BadWidth, Unsupported, NoPriorContext, ProfileCount };
const char* profileNames[]={"3-only","4-only","both-old4","bad-old-aw","high-pml4",
	"mgaw38","5-only","no-old-ctx"};
constexpr uint64_t cap4=UINT64_C(0x1c0000c40660462),ecap4=UINT64_C(0x29a00f0505e);
enum Mode { Normal, NoGrant, NoEfi, InteriorVm, NoPark, PreSwitch, DuringEnable,
	BeforeReturn, DuringReturn, LostDisplay, AfterTlb,
	PairOk, PairNoFill, PairNoReceipt, PairLoseDma, PairBeforePublish, PairGgttFailure, PartialHandoff, Count };
const char* modes[]={"success","no grant","no inventory","interior VM","not parked",
	"prior at table sync","prior during enable","prior before return",
	"prior during return","display lost","RTADDR after IOTLB",
	"BCS pair retire","BCS no fill","BCS no receipt","BCS loses DMA","BCS cancel before LOAD","BCS GGTT restore failure","missing park callback"};
constexpr uint64_t fw=0x1000000, tables=0x2000000, payload=0x3000000;
constexpr unsigned priorPageCount=6; // Fixture backs exactly six predecessor table pages.
uint64_t va=0x5000000;
enum ProviderCase { Other, Cold, Installed, GuC, LostPark, WakeTimeout, ChangedPicture, NoWriter,
	MissingRoot, RootInRmrr, UnknownChild, ForeignSlot, OldWalk, LargeLeaf, Drift,
	MapFail, MapNull, RouteLost, VmRoot, UnmapFail, InteriorRmrr, GrantNoEfi, GrantInvalidEfi, Gap, FirstCompare, NextCapture, PictureDelete, PictureNull,
	PolicyRefuse, PolicyCleanup, Writer, LeaseLoss, PolicyCompare, BootRefuse, BootCleanup, BootCompare, BootWriter, BootPolicyStop, BootPrior, BootResume,
	Joined, BadCopy, BadFill, InPair, LostInPair, LatePixel, PriorAlias, NoCsb, FinalLoss,
	BeforeRoot, MidRoot, Uncertain, Mirror, DropDisplay, DropAml, DropScope, DropPci, DropProfile, DropProof, ProbeDisplay, ProbeDmar, ScopeDmar, ProviderEnd, ProviderLegacy, ProviderNoQueue };
ProviderCase boot=Other;
static area_id rejectCleanup=-1;
static unsigned cleanupErrors=0;
bool sLoseRcsStop=false;
n150_display_owner_info* actual=nullptr;
uint64_t nativeGtt[512]{},screenToken=0;
unsigned publications=0,copies=0,fills=0,ggttSet=0,ggttClear=0;
// Each window test runs in its own child.  A separate page per 512
// entries allows the OS to catch even a transient store in a rejected
// candidate, or any access beyond an early successful selection.
extern "C" void panelNamespace(unsigned,uint64_t (*)(),int32_t (*)(int32_t));
extern "C" bool panelReturned();
namespace vaTest {
enum Case { Off, Good, Absent, Alias, Protected, Duplicate, Full, Frag, Six, NonPresent,
	Unavailable, Timeout, BrokenMap, Conflict, Dense, Cleanup, Partial, Unposted, End };
static Case mode;
static unsigned target, views, stopAt=3;
enum Mode09 { Legacy, Inherited, Mixed, Alias09, NoTransfer, Foreign, Late, Neighbour };
static Mode09 path;
static bool nonzero() { return path!=Legacy; }
enum Layout { Default, Sparse, Edge, Repeated };
static Layout layout;
static bool ro;
enum Drift { Stable, LostZero, LostWithFreeGuard, NewZero, TwoNewZeros };
static Drift drift;
alignas(4096) static uint64_t table[128][512];
}
namespace ringTest {
// Cases 0/1/2 preserve the independent reviewer's exact comparison.
enum Case { Disabled=-1, OriginalModel, Valid, Cleared, InitialStop, LegacyCleared,
	AtEntry, AtTransition, LegacyValid, ForeignStart, WrongSize, BadHead, BadTail, WrongEndpoint,
	Pending, Active, QueueBusy,
	Unreadable, Fault, MissingCsb, OtherTag, NoNewQueue, LostOwner, ForeignRcs,
	ChangeOnStop, ChangeOnDetach, StopNoIdle, ClockBack, BadDrain,
	CsbDrift, NonceDrift, CopyDrift, FillDrift, InitialStopCleared };
static Case trial=Disabled;
static bool stopped, changedAtStop, changedAtDetach, clockInjected, invalidDrain;
static bool detachedTooEarly, clearedTooEarly, resumedTooEarly;
static unsigned contexts, drains;
static uint32_t entryCursor=0x303;
static uint8_t* lateByte;
static bool owner105,owner107;
static unsigned switchWrites;
enum SwitchTest { SwitchNormal, EqReset, NoAck, StatusDrift, RingDrift, BindingDrift, BeforeChange, RevokeStop, MaskLost, CursorLost, CursorAtStop, RevokeClock, ColdInvalid, ColdMismatch, EqTimeout,
	SeedDeadline, SeedRevoke, SeedGuc, SeedMode, SeedStop, SeedHws, SeedCursor, SeedMask, SeedEq, SeedSq,
	ResetPending, ResetForeign, ResetCat, ResetPrefetch, ResetReady, ResetFirst,
	ResetSecond, ResetCancel, ResetStop, ResetMoved, ResetWakeLost, ResetGucLost, ResetPeerLost,
	ResetCtlLost, ResetCatLate, ResetBadSq, ResetForeignLate, ResetRingLate,
	ResetWait, ResetWakeAfter, ResetBadCursor, ResetStartLate, ResetRevokeLate,
	ResetRequestAgain, ResetRequestFinal, ResetLateHws };
static unsigned resetRounds;
static bool seededFault;
static SwitchTest transition;
static bool legacy() { return owner105 || trial==LegacyCleared || trial==LegacyValid; }
static bool initialStop() { return trial==InitialStop || trial==InitialStopCleared; }
static uint32_t parkedCursor() { return legacy() ? 0u:entryCursor; }
static bool positive() { return trial==LegacyValid || trial==LegacyCleared || (trial>=OriginalModel && trial<=InitialStop) || trial==InitialStopCleared; }
}
namespace windows {
enum Case { Off, First, Second, Last, Holes, Guard, Short, WrongCopy, WrongFill, Cleanup, PteHeld,
	Full, GuardOnly,
	Fragmented, Six, Metadata, Unreadable, Denied, MapError, Late, Drift0, Drift1, Drift2,
	Drift3, Drift4, Drift5, Drift6, End };
Case test;
const char* const names[]={"off","first","second","last","holes","guard","short","bad_copy","bad_fill","cleanup","pte_held",
	"full","guard_only","fragmented","six","metadata","unreadable","denied","map_fail","late",
	"ring","hwsp","evidence","ctx0","ctx1","ctx2","ctx3"};
static_assert(sizeof names/sizeof *names==End);
constexpr unsigned ids[]={127,126,125,124,96,72,48,24};
constexpr unsigned count=sizeof ids/sizeof *ids;
uint64_t physical(unsigned i) { assert(i<count); return 0x90800000u+ids[i]*4096; }
unsigned indexOf(uint64_t pa)
{
	for (unsigned i=0;i<count;++i) if (pa==physical(i)) return i;
	assert(false);
	return count;
}
alignas(4096) uint64_t image[count][512];
uint64_t initial[count][512],last[512];
unsigned maps,live,installed,returned,permitted;
bool injected;
bool blocked() { return test>=Full; }
unsigned selected() { return test==First ? 0:test==Last ? count-1:test==Holes ? 4:1; }
unsigned allowed()
{
	if (test==Off || test==GuardOnly) return 1; // preserve the one-window regressions including #95
	if (test==Denied) return 0;
	return test==First || test==Second || test==Last || test==Full ? count:2;
}
unsigned mask() { return test==Holes ? (1u<<1)|(1u<<4):(1u<<allowed())-1; }
uint64_t base() { return uint64_t(vaTest::mode ? vaTest::target : ids[selected()])<<21; }
// In DMA allocation order: ring, HWSP, evidence, context x4.
// The fallback case deliberately has exactly seven, widely separated
// slots, up to the page before the high guard and a nonzero context.
unsigned slot(unsigned index)
{
	constexpr unsigned dense[]={4,5,6,0,1,2,3}, sparse[]={0,99,510,493,494,495,496};
	constexpr unsigned edge[]={0,127,256,507,508,509,510};
	assert(index<7);
	if (ringTest::owner105) {
		constexpr unsigned synthetic[]={4,7,10,0,1,2,3};
		return synthetic[index];
	}
	if (vaTest::layout==vaTest::Sparse) return sparse[index];
	if (vaTest::layout==vaTest::Edge) return edge[index];
	return test==First ? dense[index]:sparse[index];
}
uint64_t address(unsigned index) { return base()+slot(index)*kGpuPage; }
void setup()
{
	if (vaTest::mode) {
		const auto m=vaTest::mode;
		for (auto& row:vaTest::table) for (auto& x:row) x=1;
		if (!vaTest::layout) {
			for (auto id:ids) assert(id!=vaTest::target);
		} else assert(vaTest::target>=8 && vaTest::target<=126);
		auto& row=vaTest::table[vaTest::target];
		for (unsigned j=0;j<512;++j) {
			row[j]=j<7 ? 0u:2u;
			if (m==vaTest::Full) row[j]=1;
			if (m==vaTest::Frag) row[j]=(j%4)==3;
			if (m==vaTest::Six) row[j]=j>=6 && j!=511;
			if (m==vaTest::NonPresent) row[j]=2;
			if (m==vaTest::Unavailable && j==450) row[j]=UINT64_MAX;
			if (m==vaTest::Dense) row[j]=0;
			if (vaTest::nonzero()) {
				// Inert words and occupied entries. Include a nonzero guard.
				bool available=j==511;
				for (unsigned k=0;k<7;++k) available|=slot(k)==j;
				row[j]=available ? UINT64_C(0xb110000000001000)+j*4096 : (j%2 ? 1:2);
				if (vaTest::layout==vaTest::Repeated) row[j]=0x1000;
				if (vaTest::path==vaTest::Mixed && j==3) row[j]=0;
				if (vaTest::path==vaTest::Alias09 && j<7) row[j]=0x7c000000+j*4096;
			}
		}
		if (ringTest::owner105) {
			// Only the aggregate counters and window are public. This
			// permutation is synthetic, as are HWS, CSB, SQ and EL_STATUS.
			assert(vaTest::target==30);
			for (unsigned id=8;id<=30;++id) for (unsigned j=0;j<512;++j) {
				const unsigned n=(id-8)*512+j;
				const bool available=id==30 && (j<5 || (j>=7 && j<=(ringTest::owner107 ? 403u:397u) && (j-7)%3==0));
				// For #107 all 253 non-present words were in window 30.
				// Their actual payloads are unknown. Synthesize 115 LM vetoes
				// outside the free slots, including neither the guard nor a run.
				const bool veto=ringTest::owner107 ? id==30 && j>=5 && j<177 && !available : n<111;
				vaTest::table[id][j]=(UINT64_C(0xb110000000001000)+n*4096)
					| (available ? 0u : (veto ? 2u:1u));
			}
		}
		if (vaTest::drift==vaTest::LostZero || vaTest::drift==vaTest::LostWithFreeGuard)
			row[8]=0;
		if (vaTest::drift==vaTest::LostWithFreeGuard) row[511]=0;
		memcpy(image[selected()],row,sizeof row);
		memcpy(initial[selected()],row,sizeof row);
		memcpy(last,row,sizeof row);
		assert(!mprotect(vaTest::table,sizeof vaTest::table,PROT_READ));
		return;
	}
	for (unsigned i=0;i<count;++i) {
		for (unsigned j=0;j<512;++j) {
			auto& word=image[i][j];
			word=((j*73u)%512<231 ? 1u:2u); // simulated aggregate of #95
			if (test==Full) { word=1; continue; }
			if (!i && (test==Guard || test==GuardOnly || test==Short))
				word=(j>=6 && (test==Short || j!=511));
			if (i!=selected()) continue;
			if (test==First) word=0;
			else if (test==Fragmented) word=(j%4)==3;
			else if (test==Six) word=(j>=6);
			else if (test==Metadata) word=2;
			else if (test==Unreadable) word=j==450 ? UINT64_MAX:0;
			else {
				word=2;
				for (unsigned k=0;k<7;++k) if (j==slot(k)) word=0;
			}
		}
		memcpy(initial[i],image[i],sizeof image[i]);
		if (i==selected()) memcpy(last,image[i],sizeof last);
		if (!(mask()&(1u<<i)) || (!blocked() && i>selected()))
			assert(!mprotect(image[i],4096,PROT_NONE));
		else if (blocked() || i!=selected()) assert(!mprotect(image[i],4096,PROT_READ));
	}
}
void sample()
{
	if (blocked()) return;
	const auto* current=image[selected()];
	for (unsigned i=0;i<512;++i) {
		if (last[i]==current[i]) continue;
		unsigned k=0;
		while (k<7 && slot(k)!=i) ++k;
		assert(k<7 && (live&(1u<<selected())));
		const auto bit=1u<<k;
		if (current[i]!=initial[selected()][i]) {
			assert(last[i]==initial[selected()][i] && !(installed&bit) && !returned);
			assert(current[i]==((va+(kPageCount+k)*kGpuPage)|1));
			installed|=bit;
			++ggttSet;
		} else {
			assert(last[i] && (installed&bit) && !(returned&bit));
			returned|=bit;
			++ggttClear;
		}
		last[i]=current[i];
	}
}
}
struct Counters {
	uint32_t last[104]{};
	unsigned writes[2][3]{};
	bool revoked=false;
	void sample();
} trace;
uint32_t imageWord=0x456789ab;
uint32_t images[2][4800*1920/4]{};
bool buffers[2]{};
unsigned takes,compares,removals;
bool injectFailure=false;

n150_candidate_result ledger{};
n150_candidate_boot_exercise exercise{};
module_info fake[3]{};
bool isExercise() { return boot>=BootRefuse && boot<ProviderEnd; }
bool isPolicy() { return boot==PolicyRefuse || boot==PolicyCleanup || boot==PolicyCompare; }
uint32_t regs[0x1e0000/4]{};
uint32_t& reg(unsigned offset) { return regs[offset/4]; }
void Counters::sample()
{
	for (unsigned i=0;i<104;++i) {
		auto v=reg(i<64 ? 0x4000+i*4 : i<72 ? 0x4800+(i-64)*4 : 0xb020+(i-72)*4);
		if (v!=last[i]) {
			++writes[unsigned(revoked)][i<64 ? 0:i<72 ? 1:2];
			last[i]=v;
		}
	}
}
// Only the extra host run taps successful display pins. All hardware and
// DMA memory here belong to the child, never to the host GPU.
enum Loss { Intact, Bind, Prepared, Descriptor, Between, Load, PostLoad,
	LossAtRetirement, Restore, LossEnd };
static Loss loss;
static bool changed;
static uint64_t retainedGtt[512];
static unsigned words,loads;
static void changeContext()
{
	assert(!changed && ggttSet==7 && !ggttClear && nativeGtt[0]);
	nativeGtt[0]=0;
	memcpy(retainedGtt,nativeGtt,sizeof(nativeGtt));
	changed=true;
}
static int32_t tracedScreen(uint64_t e,n150_screen_op op,bool recovery)
{
	if (!recovery && op==N150_SCREEN_LEAVE) {
		guard11::leave();
		gt14::leave();
		if (ctl15::enabled) ctl15::leave();
	}
	const auto r=actual->screen(e,op,recovery);
	if (ctl15::enabled && r==N150_GATE_OK && op==N150_SCREEN_ENTER) ctl15::pin(recovery);
	if (return12::enabled && recovery && r==N150_GATE_OK && op==N150_SCREEN_ENTER)
		return12::observe(true);
	if (r!=N150_GATE_OK || recovery) return r;
	if (capture12::scenario && op==N150_SCREEN_ENTER) capture12::gate();
	if (op==N150_SCREEN_ENTER && vaTest::mode==vaTest::Partial && ggttSet==vaTest::stopAt
		&& !windows::injected) {
		windows::injected=true;
		panelRevoke(1);
	}
	if (op==N150_SCREEN_ENTER) {
		if (!changed && loss==Bind && ggttSet==7 && reg(0x101008)==1) changeContext();
		guard11::enter();
	}
	if (op==N150_SCREEN_LEAVE && loss==Bind)
		assert(reg(0x22080)==0x24000 && reg(0x223a0)==0x303);
	return r;
}
void modelPost()
{
	if (ringTest::trial==ringTest::ChangeOnDetach && ringTest::stopped
		&& reg(0x22080)==0x24000 && !ringTest::changedAtDetach) {
		assert(!ggttClear);
		reg(0x22038)^=4096;
		ringTest::changedAtDetach=true;
	}
	if (ringTest::legacy()) {
		using namespace ringTest;
		auto& resets=resetRounds;
		if (reg(0x2229c)==0x04000400) {
			assert(!resets && !ggttSet && !publications && (reg(0x2209c)&0x300)==0x300);
			reg(0x2229c)=transition==ResetPrefetch ? 0u:0x400u;
		}
		if (reg(0x220d0)==0x10001) {
			assert(!resets && reg(0x2229c)==0x400 && (reg(0x2209c)&0x300)==0x300);
			reg(0x220d0)=transition==ResetReady ? 1u:3u;
		}
		if (reg(0x941c) && transition!=ResetForeign && !ctl15::externalReset()) {
			static bool stuck;
			if (transition==ResetForeignLate && resets==1 && reg(0x941c)==8) return;
			assert(reg(0x941c)==4);
			if (ctl15::enabled && ctl15::pending()) return;
			assert(reg(0x220d0)==3 || (owner107 && resets==1 &&
				(((trial==LegacyCleared || transition==ResetRequestFinal) && !reg(0x220d0)) || (trial==InitialStop && reg(0x220d0)==2))));
			if (stuck) return;
			assert(++resets<=2);
			if ((transition==ResetFirst && resets==1) || (transition==ResetSecond && resets==2)) {
				stuck=true;
				return;
			}
			assert(!ggttSet && !publications && !reg(0x22550));
			for (auto b:{0x2000,0x1c0000,0x1c8000}) assert((reg(b+0x9c)&0x300)==0x300);
			reg(0x941c)=0;
			if (resets==1 && owner107) {
				if (trial==LegacyCleared || transition==ResetRequestAgain || transition==ResetRequestFinal)
					reg(0x220d0)=0;
				if (trial==InitialStop) reg(0x220d0)=2;
				if (transition==ResetCtlLost) reg(0x220d0)=1;
				if (transition==ResetCatLate) reg(0x220d0)=4;
				if (transition==ResetBadSq) reg(0x22510)=1;
				if (transition==ResetRingLate) reg(0x2203c)=1;
				if (transition==ResetStartLate) reg(0x22038)^=4096;
				if (transition==ResetWait) reg(0x22234)=1u<<19;
			}
			if (owner107 && trial==LegacyCleared) reg(0x223a0)=0;
			reg(0x2209c)=owner107 && trial==InitialStop ? 0x300:0x200;
			reg(0x2229c)=ringTest::transition==ringTest::EqReset || ringTest::transition==ringTest::EqTimeout ? 0x400:0;
		}
		if (reg(0x220d0)==0x10000) {
			if (transition==ResetReady) assert(!resets);
			else assert(resets==2);
			reg(0x220d0)=transition==ResetCancel ? 1u:0u;
			if (transition==ResetMoved) reg(0x223a0)^=256;
			if (transition==ResetLateHws) reg(0x22080)^=4096;
			if (transition==ResetWakeAfter) reg(0x800c)=0x02000200;
		}
		if (transition==ResetStop && resets==2 && (reg(0x2209c)&0x1000000))
			reg(0x2209c)=0x200;
		if (reg(0x2229c)&(8u<<16)) assert(resets==2 && !(reg(0x220d0)&5));
	}
	// Emulate GFX_MODE's upper write mask for the legacy-mode trials.
	if (reg(0x2229c)&(8u<<16)) {
		using namespace ringTest;
		assert(legacy() && reg(0x2229c)==((8u<<16)|8) && ++switchWrites==1);
		for (auto b:{0x2000,0x22000,0x1c0000,0x1c8000})
			assert((reg(b+0x9c)&0x300)==0x300);
		assert(!reg(0x2203c) && !reg(0x22550) && reg(0x22098)==UINT32_MAX);
		reg(0x2229c)=transition==NoAck ? 0u:8u;
		if (transition==EqReset || transition==EqTimeout) {
			assert(reg(0x22234)==0);
			reg(0x2229c)|=0x400;
		}
		gt14::change(gt14::Mode);
		if (ctl15::enabled) ctl15::mode();
		if (transition==StatusDrift) reg(0x22234)=1u<<30;
		if (transition==ResetBadCursor) reg(0x223a0)=0x102;
		if (owner107 && trial==LegacyCleared) reg(0x223a0)=0xf00f;
		if (transition==BindingDrift) reg(0x22080)^=4096;
		if (transition==RingDrift) reg(0x22038)^=4096;
		if (transition==MaskLost) reg(0x22098)=0;
	}
	if (loss==Restore && !changed && publications && reg(0x22080)==0x24000)
		changeContext();
	for (auto b:{0x2000,0x22000,0x1c0000,0x1d0000,0x1c8000}) {
		auto& mode=reg(b+0x9c);
		if (mode&0x1000000) {
			if (ringTest::transition==ringTest::RevokeStop && vaTest::views==2
				&& b==0x2000 && (mode&0x100) && !trace.revoked) {
				trace.revoked=true;
				panelRevoke(1);
			}
			if (boot==BootPolicyStop && b==0x2000 && (mode&0x100) && !trace.revoked) {
				trace.revoked=true;
				n150_gate::emergency();
				assert(!n150_gate::Writer().active());
			}
			// A failed RCS STOP acknowledgement must stay non-idle. Other
			// engines retain the normal synthetic hardware completion.
			if (b==0x2000 && sLoseRcsStop) mode&=~0x200u;
			else mode=(mode&0x100)|0x200;
			// Change only the modeled observation at STOP, never before
			// the driver has accepted the completed pair for recovery.
			if (b==0x22000 && (mode&0x100) && publications
				&& ringTest::trial!=ringTest::Disabled && !ringTest::stopped) {
				ringTest::stopped=true;
				gt14::change(gt14::AtStop);
				if (ctl15::enabled) ctl15::stop();
				if (ringTest::transition==ringTest::CursorAtStop) reg(0x223a0)^=1u<<8;
				if (ringTest::lateByte) {
					// Observe the second CSB, nonce and pixel checks
					// after retirement, before HWSP and PTE release.
					*ringTest::lateByte^=1;
					ringTest::changedAtStop=true;
				}
				if (ringTest::trial==ringTest::ChangeOnStop) {
					reg(0x22038)^=4096;
					ringTest::changedAtStop=true;
				}
				if (ringTest::trial==ringTest::StopNoIdle) mode&=~0x200u;
			}
		}
	}
	if (boot==BootPolicyStop) trace.sample();
	if (isExercise()) {
		reg(0xd84)=reg(0xa278)&1;
		reg(0x130044)=reg(0xa188)&1;
	}
	if (boot!=WakeTimeout) {
		reg(0xd50)=reg(0xa540)&1;
		reg(0xd58)=reg(0xa548)&1;
		reg(0xd70)=reg(0xa560)&1;
	}
}
constexpr uint64_t unit=0x100000, shared=0x200000, rmrr=0x7c000000, bytes=68ULL<<20;
constexpr unsigned jobs=kPageCount+kGlobalPages;
constexpr uint32_t rtps=1U<<30, tes=1U<<31;
constexpr uint64_t busy=UINT64_C(1)<<63;
struct Fixture {
	Mode mode;
	unsigned priorLeaf,tlbOffset,expectedAw;
	bool display, power, active, entered, released, dataLive, slLive, pictureLive;
	bool ptesHeld=false, gpuVisible=false;
	unsigned oldViews, registerViews, nTables, commands;
	unsigned priorRootReads;
	uint64_t tick;
	alignas(4096) unsigned char mmio[4096], wildcard[4096];
	alignas(4096) uint64_t prior[6][512], sl[kVtdSlMaxTables+2][512], data[jobs][512];
	vm_page vmPages[priorPageCount];
	vm_page interiorPage;
	n150_efi::Inventory inv;
	template<class T> T get(unsigned index) const {
		T v; memcpy(&v,mmio+index,sizeof(v)); return v;
	}
	template<class T> void put(unsigned index,T v) { memcpy(mmio+index,&v,sizeof(v)); }
	void init(Mode m,Profile profile) {
		memset(this,0,sizeof(*this)); mode=m;
		for (auto& page : vmPages) page.state=PAGE_STATE_FREE;
		interiorPage.state=PAGE_STATE_WIRED;
		inv={0x4e524d31,1,2,sizeof(inv),{{fw,sizeof(prior),n150_efi::kBootServicesData,0},
			{rmrr,bytes,n150_efi::kReserved,0}}};
		const bool original=profile==Original;
		const bool oldFour=!original && profile!=BadPrior;
		expectedAw=original || profile==BothOldFour ? 1:2;
		tlbOffset=original ? 0x108:0x508;
		priorLeaf=oldFour?5:4;
		prior[0][0]=(fw+4096)|1;
		if (profile!=NoPriorContext) {
			prior[1][32]=(fw+8192)|1;
			prior[1][33]=oldFour ? 0x202:0x201;
			for (unsigned i=2;i<priorLeaf;++i) prior[i][0]=(fw+(i+1)*4096)|3;
			prior[priorLeaf][0]=rmrr|3;
		}
		if (profile==HighBranch) prior[2][1]=(fw+12288)|3;
		uint64_t cap=original?((UINT64_C(3)<<54)|(UINT64_C(38)<<16)|(1u<<9)):cap4;
		if (profile==BothOldFour) cap|=1u<<9;
		if (profile==BadWidth) cap=(cap&~(UINT64_C(63)<<16))|(UINT64_C(37)<<16);
		if (profile==Unsupported) cap=(cap&~(UINT64_C(31)<<8))|(1u<<11);
		put(0,uint32_t(0x40)); put(8,cap);
		put(16,original?UINT64_C(0x1001):ecap4);
		put(24,UINT32_MAX); put(28,rtps); put(32,fw);
	}
	void changePrior() { prior[priorLeaf][0]=(rmrr+4096)|3; }
	// Advance the synthetic device after a store, when the native lease
	// samples its park callback. This is deterministic, not a timing test.
	bool step() {
		if (mode==NoPark) return false;
		const auto v=get<uint32_t>(24);
		if (v!=UINT32_MAX) {
			++commands;
			assert(v==tes || v==rtps || !v);
			put(24,UINT32_MAX); put(28,rtps|(v&tes));
			if (v==tes) {
				entered=active=true;
				if (mode==DuringEnable) changePrior();
			}
			if (!v) { assert(!ptesHeld && !gpuVisible); active=false; }
			if (v==rtps && entered && mode==DuringReturn) changePrior();
		}
		if (get<uint64_t>(40)&busy) {
			if (ringTest::trial!=ringTest::Disabled) {
				assert(get<uint64_t>(40)==(busy|(UINT64_C(1)<<61)));
				assert(ringTest::contexts==ringTest::drains);
				++ringTest::contexts;
			}
			++commands; put(40,UINT64_C(1)<<59);
		}
		if (get<uint64_t>(tlbOffset)&busy) {
			if (ringTest::trial!=ringTest::Disabled) {
				assert(get<uint64_t>(tlbOffset)==(busy|(UINT64_C(1)<<60)|(UINT64_C(3)<<48)));
				assert(ringTest::contexts==ringTest::drains+1);
				++ringTest::drains;
				assert(active==(ringTest::drains==2));
				assert((get<uint64_t>(32)==fw)==(ringTest::drains==3));
			}
			++commands; put(tlbOffset,UINT64_C(1)<<57);
			if (ringTest::trial==ringTest::BadDrain && active) {
				// Command completed but the reported granularity is wrong.
				put(tlbOffset,UINT64_C(2)<<57);
				ringTest::invalidDrain=true;
			}
			if (mode==AfterTlb && !entered) put(32,fw+4096);
		}
		return power && display;
	}
	const uint64_t* page(uint64_t word) const {
		const auto pa=word&~UINT64_C(4095);
		assert((word&1) && pa>=tables && pa<tables+nTables*4096);
		return sl[(pa-tables)/4096];
	}
	uint64_t leaf(uint64_t iova) const {
		const auto* root=page(get<uint64_t>(32)|1);
		const auto* ctx=page(root[0]);
		assert(ctx[33]==(0x200u|expectedAw));
		const auto* pdp=page(ctx[32]);
		if (expectedAw==2) {
			// A 4-level walk must never expand the 39-bit IOVA window.
			assert(iova<(UINT64_C(1)<<39) && (pdp[0]&4095)==3);
			pdp=page(pdp[0]);
		}
		const auto* pd=page(pdp[(iova>>30)&511]);
		if (!pd[(iova>>21)&511]) return 0;
		const auto* pt=page(pd[(iova>>21)&511]);
		return pt[(iova>>12)&511];
	}
	void verify(const PinnedCopyMemory& mem) const {
		assert(entered && active && dataLive && slLive && mem.mapped==jobs);
		assert(mem.root==va && get<uint32_t>(28)==(tes|rtps));
		if (expectedAw==2) {
			const auto* top=page(page(page(get<uint64_t>(32)|1)[0])[32]);
			for (unsigned i=1;i<512;++i) assert(!top[i]);
		}
		for (unsigned i=0;i<jobs;++i) {
			const auto iova=va+i*4096;
			assert((i<kPageCount?mem.privatePages[i]:mem.global[i-kPageCount]).dma==iova);
			const bool ro=i==kSourcePage || i==kSourcePage+1;
			assert(leaf(iova)==((payload+i*4096)|(ro?1u:3u)));
		}
		for (uint64_t at=rmrr;at<rmrr+bytes;at+=4096) assert(leaf(at)==(at|3));
		assert(!leaf(va+jobs*4096) && !leaf(va-4096));
		assert((data[3][2]&~UINT64_C(4095))==va+kSourcePage*4096 && !(data[3][2]&2));
		assert((data[3][6]&~UINT64_C(4095))==va+kDestinationPage*4096 && (data[3][6]&2));
	}
} f;

static void checkReturnOrder()
{
	using namespace ringTest;
	if (trial==Disabled || !publications) return;
	// A second LOAD, even after the first one was consumed, is forbidden.
	assert(!reg(0x22550));
	if (stopped && drains<3 && !(reg(0x2209c)&0x100)) resumedTooEarly=true;
	if (!f.active) return;
	const bool idleStop=(reg(0x2209c)&0x300)==0x300;
	const bool detached=reg(0x22080)==0x24000 && (reg(0x223a0)&0xffff)==parkedCursor();
	if (reg(0x22080)==0x24000 && !idleStop) detachedTooEarly=true;
	if (ggttClear && (!idleStop || !detached)) clearedTooEarly=true;
	// Observe the disable request before the hardware model acknowledges it.
	if (f.get<uint32_t>(24)==0) {
		assert(f.slLive && f.dataLive && ggttClear==7 && contexts==2 && drains==2);
		for (unsigned b:{0x2000,0x22000,0x1c0000,0x1d0000,0x1c8000}) {
			if (b==0x1d0000 && (reg(0x9140)&4)) continue;
			assert((reg(b+0x9c)&0x300)==0x300);
		}
	}
}

status_t snapshot(void* target,size_t cap,size_t* actual)
{
	uint8_t b[136]{};
	if (boot!=Other) assert(cap>=RENKU_N150_DMAR_CAPACITY);
	assert(cap>=sizeof b); memcpy(b,"DMAR",4); memcpy(b+10,"INTEL EDK2    ",14);
	b[4]=sizeof b; b[8]=2; b[36]=38; b[37]=5;
	b[50]=24; b[58]=0x10; b[64]=1; b[65]=8; b[70]=2;
	b[74]=32; b[76]=1; b[82]=0x20;
	b[88]=3; b[89]=8; b[96]=4; b[97]=8;
	b[104]=1; b[106]=32; b[128]=1; b[129]=8; b[134]=2;
	const uint64_t last=rmrr+bytes-1;
	memcpy(b+112,&rmrr,8); memcpy(b+120,&last,8);
	for (unsigned i=0;i<sizeof b;++i) if (i!=9) b[9]-=b[i];
	memcpy(target,b,sizeof b); *actual=sizeof b; return B_OK;
}
n150_dmar_snapshot_module_info dmar{{},snapshot};
n150_display_owner_info display{{},nullptr,nullptr,nullptr,
	[](uint64_t* epoch)->status_t{ assert(!f.display); f.display=true; *epoch=71; return B_OK; },
	[](uint64_t e){
		if (boot!=Other) { modelPost(); f.step(); }
		return f.display && e==71 && !(boot==RouteLost && f.oldViews);
	},
	[](uint64_t e,bool safe)->status_t{ assert(e==71 && safe && !f.power); f.display=false; return B_OK; },
	[](uint64_t e,NativeScanoutInfo* s)->status_t{
		assert(e==71 && f.display);
		if (f.mode==LostDisplay && f.active) return B_BAD_DATA;
		*s={}; s->pciIdentity=0x46d48086; s->pciSubsystem=0x80391e50; s->bar0={0x90000000,16u<<20}; s->bar2={0xa0000000,256u<<20};
		s->ecam={0xc0010000,4096}; s->stolen={rmrr,64u<<20};
		s->active={0,kScanoutPages*kGpuPage}; s->backing.pages=kScanoutPages;
		s->backing.runs=1; s->backing.physical[0]={rmrr,s->active.bytes};
		return B_OK;
	},[](uint64_t e,void* copy,bool compare)->status_t {
		assert(boot!=Other && e==71 && copy && f.display);
		auto& word=*static_cast<uint32_t*>(copy);
		if (!compare) {
			++takes;
			if (boot==BootPrior) f.changePrior();
			if (boot==PolicyRefuse || boot==PolicyCleanup || boot==BootRefuse || boot==BootCleanup
				|| (boot==NextCapture && injectFailure))
				return B_NOT_ALLOWED;
			word=imageWord;
			return B_OK;
		}
		++compares;
		if (boot==ChangedPicture || ((boot==FirstCompare || boot==PolicyCompare || boot==BootCompare) && compares==1))
			return B_BAD_DATA;
		return word==imageWord ? B_OK:B_BAD_DATA;
	}};
NativeVtdRetention retention{nullptr,
	[](void*,uint64_t e,const DmarLayout&,const NativeScanoutInfo&){
		assert(f.display && e==71 && !f.power); f.power=true; return true;
	},[](void*,uint64_t e){return f.power && e==71;},
	[](void*,uint64_t e){
		assert(e==71 && !f.dataLive && !f.slLive && !f.pictureLive && !f.registerViews && !f.oldViews);
		f.power=false; f.released=true; return true;
	}};
TransitionClock modelClock;
static BcsOriginal mockOriginal;
NativeTranslatedHandoff handoff{&modelClock,
	[](void*,uint64_t e,const DmarLayout&,const NativeScanoutInfo&,DmaRange& aperture,unsigned& bits,uint16_t& domain){
		assert(e==71 && f.power && f.display);
		aperture={va,32*4096}; bits=39; domain=2; return f.mode!=NoGrant;
	},[](void*,uint64_t e){return e==71 && f.step();},
	[](void*,uint64_t e,DmaRange r,uint32_t stage){
		if (e!=71 || !f.power) return false;
		const bool priorReservation=stage==N150_FAIL_STAGE_PRIOR_RESERVATION;
		const bool priorRead=stage==N150_FAIL_STAGE_PRIOR_TABLE_READ;
		const bool priorRecheck=stage==N150_FAIL_STAGE_PRIOR_TREE_RECHECK;
		if (priorReservation || priorRead || priorRecheck) {
			if (r.bytes!=kGpuPage || (r.start&(kGpuPage-1))
				|| !n150_efi::isPredecessorCandidate(f.inv,r.start,r.bytes))
				return false;
			auto* page=vm_lookup_page(r.start/kGpuPage);
			if (!page) return false;
			if (page->IsPermanentlyClaimed()) return true;
			if (priorRecheck) return false;
			return vm_page_claim_range_inuse(r.start/kGpuPage,1)==B_OK;
		}
		return n150_efi::isReservedOrNvs(f.inv,r.start,r.bytes);
	},[](void*,uint64_t e,ParkPurpose,const BcsReturn*){return e==71 && f.power && f.display;},
	[](void*,uint64_t e){return e==71 && f.power && f.display;},
	[](void*,uint64_t,n150_phase,uint64_t,uint64_t,uint32_t,uint32_t){},
	[](void*,uint64_t,uint32_t,uint32_t,int32_t){},
	[](void*,uint64_t,uint32_t){},
	[](void*,uint64_t,int32_t,uint32_t){},
	// V4 adds a required read-only evidence callback to the production handoff.
	// Keep the integration mock on the same contract and validate every report.
	[](void*,uint64_t epoch,const CachePolicyDiagnostic& evidence) {
		assert(epoch==71 && validCachePolicyDiagnostic(evidence));
	},[](void*,uint64_t)->int32_t { return B_OK; },
	[](void*,uint64_t e,bool){ return e==71 && f.power && f.display; },
	[](void*,uint64_t e,bool){ return e==71 && f.power && f.display; },
	[](void*,uint64_t e,const NativeScanoutInfo& scan){
		return e==71 && f.power && f.display && scan.backing.pages==2250;
	},&mockOriginal,[](void*,uint64_t,const LegacyEntry&){return false;}};
}
namespace n150_copy {
bool sameNativeScanout(const NativeScanoutInfo& a,const NativeScanoutInfo& b)
{
	if (actual) return panelSame(&a,&b);
	// Display inputs are simulated by the fixture, independent of the MMIO bus.
	return a.active.bytes==b.active.bytes && a.backing.pages==b.backing.pages
		&& a.backing.physical[0].start==b.backing.physical[0].start;
}
bool syncPinnedCpuPages(const DmaPage* pages,size_t count)
{
	assert(actual && f.dataLive && pages && count);
	for (size_t i=0;i<count;++i) {
		const auto at=uintptr_t(pages[i].cpu)-uintptr_t(f.data);
		assert(at<sizeof(f.data) && !(at&4095) && pages[i].dma==va+at);
	}
	return true;
}
bool syncPinnedVtdTables(void* p,size_t pages)
{
	assert(p==f.sl && f.slLive && pages==f.nTables);
	if (ringTest::trial==ringTest::AtTransition) reg(0x2203c)=1;
	if (windows::test>=windows::Drift0) {
		// All seven slots have been selected. Model a foreign P=0 word
		// appearing before the root switch. Re-seal the page immediately.
		using namespace windows;
		const auto k=slot(test-Drift0);
		assert(!injected && !initial[1][k] && !image[1][k] && maps==2);
		assert(!mprotect(image[1],4096,PROT_READ|PROT_WRITE));
		image[1][k]=initial[1][k]=2;
		assert(!mprotect(image[1],4096,PROT_READ));
		injected=true;
	}
	if (boot==BeforeRoot) panelRevoke(1);
	if (f.mode==PreSwitch) f.changePrior();
	return true;
}
}
status_t get_module(const char* name,module_info** out)
{
	assert(!directSessionTest); // no profile, display, DMA or GPU on SID refusal
	if (!strcmp(name,RENKU_N150_DMAR_MODULE)) *out=&dmar.info;
	else if (!strcmp(name,RENKU_N150_DISPLAY_OWNER)) {
		if (actual && (loss || windows::test)) {
			static n150_display_owner_info tapped=*actual;
			tapped.screen=tracedScreen;
			tapped.exclusive=[](uint64_t e) {
				const bool ok=actual->exclusive(e);
				using namespace ringTest;
				// Last callback before the second GDRST. The return
				// value alone must not authorize the next store.
				if (ok && resetRounds==1) gt14::change(gt14::Reset);
				if (ok && ctl15::enabled) ctl15::exclusive();
				if (ok && resetRounds==1 && transition>=ResetWakeLost) {
					if (transition==ResetWakeLost) reg(0x130044)=0;
					if (transition==ResetGucLost) reg(0xc000)=0;
					if (transition==ResetPeerLost) reg(0x209c)=0x200;
					if (transition==ResetForeignLate) reg(0x941c)=8;
					if (transition==ResetRequestAgain) reg(0x220d0)=3;
				}
				return ok;
			};
			*out=&tapped.info;
		} else *out=actual ? &actual->info : &display.info;
	}
	else if (actual && !strcmp(name,B_PCI_MODULE_NAME)) {
		static pci_module_info bus{{},[](int b,int d,int fun,unsigned off,unsigned)->uint32_t{
			assert(!b && d==2 && !fun);
			switch (off) {
				case 0: return 0x46d48086;
				case 0x2c: return 0x80391e50;
				case 8: case 0x14: return 0;
				case 4: return 6;
				case 0x50: return vaTest::mode ? 192:64;
				case 0x10: return 0x90000004;
				default: abort();
			}
		},[](unsigned i,pci_info* p)->status_t {
			if (i) return B_ENTRY_NOT_FOUND;
			p->device=2; p->u.h0.base_registers[0]=0x90000000;
			p->u.h0.base_register_sizes[0]=16<<20;
			return B_OK;
		}};
		*out=&bus.info;
	}
	else if (!strcmp(name,RENKU_N150_PLATFORM_CONTRACT)) *out=modules[0];
	else if (!strcmp(name,RENKU_N150_PLATFORM_REPORT_V3)) *out=modules[1];
	else if (!strcmp(name,RENKU_N150_BOOT_TRACE)) *out=&gN150BootTrace.info;
	else if (!strcmp(name,RENKU_N150_BOOT_SUBMISSION)) {
		// Policy-only sessions below expose a legacy ledger without a
		// boot module. Never attach an unrelated, unsealed trace to it.
		if (!isExercise()) return B_NOT_SUPPORTED;
		*out=&gN150BootSubmission.info;
	}
	else if (!strcmp(name,RENKU_N150_PLATFORM_REPORT_V4)) {
		if (omitTraceV4) return B_NOT_SUPPORTED;
		*out=modules[2];
	}
	else if (!strcmp(name,RENKU_N150_BOOT_EXERCISE))
		*out=isExercise()?&gN150BootExercise.info:&exercise.info;
	else if (isExercise() && !strcmp(name,RENKU_N150_BOOT_PROFILE)) {
		if (sessionChange==ProfileId) sidFault=7;
		*out=&gN150VendorProfile.info;
	}
	else if (isExercise() && !strcmp(name,RENKU_N150_AML_VTD)) {
		static uint64_t epoch=0;
		static n150_aml_vtd_info aml{{RENKU_N150_AML_VTD,0,nullptr},
			[](uint64_t e,const AmlRange* r,size_t n)->status_t {
				assert(e && !epoch && r && n==5 && f.display && !f.power);
				epoch=e; f.power=true; return B_OK;
			},[](uint64_t e){ return e && e==epoch && f.power; },
			[](uint64_t e)->status_t {
				assert(e && epoch==e && f.power && !f.pictureLive);
				epoch=0; f.power=false; f.released=true; return B_OK;
			}};
		*out=&aml.info;
	}
	else {
		const char* known[]={RENKU_N150_BOOT_PROFILE,RENKU_N150_PCI_LEASE,RENKU_N150_AML_VTD};
		for (unsigned i=0;i<3;++i) if (!strcmp(name,known[i])) {
			fake[i].name=known[i]; *out=&fake[i]; return B_OK;
		}
		return B_NOT_SUPPORTED;
	}
	if (return12::enabled) return12::reference(name,1);
	return B_OK;
}
static unsigned deniedRefs=0, releasedDmar=0;
status_t put_module(const char* name)
{
	if (sessionChange==ReturnId && publications && !strcmp(name,RENKU_N150_BOOT_PROFILE))
		sidFault=7;
	if (actual && !deniedRefs && !publications
		&& ((boot==ProbeDisplay && !strcmp(name,RENKU_N150_DISPLAY_OWNER))
			|| ((boot==ProbeDmar || boot==ScopeDmar) && !strcmp(name,RENKU_N150_DMAR_MODULE)
				&& ++releasedDmar==(boot==ProbeDmar?1u:2u)))) {
		++deniedRefs;
		return B_BUSY;
	}
	if (actual && publications && !deniedRefs && (
		(boot==DropProof && !f.power && !f.display && !strcmp(name,RENKU_N150_PLATFORM_CONTRACT)) ||
		(boot==DropDisplay && f.power && !strcmp(name,RENKU_N150_DISPLAY_OWNER))
		|| (boot==DropProfile && !strcmp(name,RENKU_N150_BOOT_PROFILE))
		|| (boot==DropAml && !strcmp(name,RENKU_N150_AML_VTD))
		|| (boot==DropScope && f.released && !strcmp(name,RENKU_N150_DISPLAY_OWNER)))) {
		assert(++deniedRefs==1);
		return B_BUSY;
	}
	if (return12::enabled) return12::reference(name,-1);
	return B_OK;
}
static int32_t mapGgtt(uint64_t pa,void** cpu)
{
	if (vaTest::mode) {
		using namespace vaTest;
		if (views++==0) {
			assert(!ro && pa==0x90808000);
			if (mode==BrokenMap) return B_BAD_DATA;
			ro=true;
			if (mode==Timeout) f.tick+=400000;
			*cpu=table[8];
			return 970;
		}
		assert(!ro && views==2 && pa==0x90800000u+target*4096);
		if (ringTest::transition==ringTest::BeforeChange) reg(0x2229c)=8;
		unsigned i=windows::selected();
		windows::live|=1u<<i;
		*cpu=windows::image[i];
		if (drift!=Stable) {
			// Slot 8 is not one of the seven issued ones. Change only
			// the view presented after the kernel inventory was closed.
			assert(mode==Good && target==8 && !windows::injected);
			windows::injected=true;
			const bool lost=drift==LostZero || drift==LostWithFreeGuard;
			assert((table[target][8]==0)==lost);
			auto& row=windows::image[i];
			row[8]=lost ? 2:0;
			if (drift==TwoNewZeros) row[9]=0;
			memcpy(windows::initial[i],row,sizeof row);
			memcpy(windows::last,row,sizeof row);
			// A rejected inventory must not permit even a transient store.
			assert(!mprotect(row,sizeof row,PROT_READ));
		}
		if (mode==Conflict) windows::image[i][6]=2;
        if (path==Late || path==Neighbour) {
            windows::image[i][path==Late ? stopAt:511]^=4096;
            memcpy(windows::last,windows::image[i],sizeof windows::last);
            assert(!mprotect(windows::image[i],4096,PROT_READ));
        }
		return 990-i;
	}
	return map_physical_memory("n150 leased GGTT UC",pa,4096,B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,
		B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA,cpu);
}
static bool permitGgtt(uint64_t e,uint64_t pa)
{
	using namespace windows;
	assert(e);
	const auto i=indexOf(pa);
	if (!(mask()&(1u<<i))) return false;
	if (actual && !panelGgtt(mapGgtt)->permit(e,pa)) return false;
	permitted|=1u<<i;
	return true;
}
static int32_t leasedGgtt(uint64_t e,uint64_t pa,void** cpu)
{
	using namespace windows;
	assert(e && cpu && (permitted&(1u<<indexOf(pa))));
	return actual ? panelGgtt(mapGgtt)->map(e,pa,cpu):mapGgtt(pa,cpu);
}
namespace grantClock {
// Each trial is a separate model boot. Change time only at the read-only
// inventory boundaries, independent of how many other clock calls occur.
enum Stage { Normal, EntryEqual, EntryBack, EntryNext, EntryFuture, EntryZero, EntryError,
	CloseEqual, CloseBack, CloseFarBack, CloseForward, CloseForwardLate, CloseLast,
	CloseAtLimit, CloseAfterLimit, CloseZero, CloseError };
struct Trial { Stage stage; unsigned views; bool issued; };
constexpr Trial cases[]={
	{Normal,2,true}, {EntryEqual,2,true}, {EntryBack,0,false},
	{EntryNext,2,true}, {EntryFuture,1,false}, {EntryZero,0,false}, {EntryError,0,false},
	{CloseEqual,2,true}, {CloseBack,1,true}, {CloseFarBack,1,true},
	{CloseForward,2,true}, {CloseForwardLate,1,false}, {CloseLast,1,true},
	{CloseAtLimit,1,false}, {CloseAfterLimit,1,false}, {CloseZero,1,false}, {CloseError,1,false}
};
static const Trial* trial;
static uint64_t deadline,finalSample;
static bool allocating,entrySeen,closeSeen;
static uint64_t sample(uint64_t now)
{
	if (!vaTest::views) {
		assert(!entrySeen);
		entrySeen=true;
		switch (trial->stage) {
			case EntryEqual: return deadline-400000;
			case EntryBack: return deadline-400001;
			case EntryNext: return now+1;
			case EntryFuture: return now+2;
			case EntryZero: return 0;
			case EntryError: return UINT64_MAX;
			default: return now;
		}
	}
	if (vaTest::ro) return now;
	assert(entrySeen && !closeSeen && vaTest::views==1);
	closeSeen=true;
	switch (trial->stage) {
		case CloseEqual: finalSample=now+1; break;
		case CloseBack: finalSample=now+2; break;
		case CloseFarBack: finalSample=now+390000; break;
		case CloseForward: finalSample=f.tick=now+390000; break;
		case CloseForwardLate: finalSample=f.tick=now+400001; break;
		case CloseLast: finalSample=f.tick=deadline-1; break;
		case CloseAtLimit: finalSample=f.tick=deadline; break;
		case CloseAfterLimit: finalSample=f.tick=deadline+1; break;
		case CloseZero: finalSample=0; break;
		case CloseError: finalSample=UINT64_MAX; break;
		default: finalSample=now; break;
	}
	return finalSample;
}
static bool allocate(uint64_t epoch,uint64_t until,n150_va_ticket* t)
{
	assert(!deadline && until>400000 && !allocating);
	deadline=until;
	allocating=true;
	const bool ok=panelGgtt(mapGgtt)->allocate(epoch,until,t);
	allocating=false;
	assert(entrySeen && closeSeen==bool(trial->views) && trial->issued==ok);
	assert(t->epoch==epoch && bool(t->serial)==ok);
	assert(t->status==(ok ? N150_VA_ISSUED:N150_VA_BUDGET));
	assert(t->remainingUs==(ok ? until-finalSample:0));
	return ok;
}
// Publication mismatch tests use the real getter and the v2 selection rule.
static const char* item;
static n150_ggtt_gate published;
static size_t itemSize;
static void checkAbi()
{
	static_assert(sizeof(n150_va_ticket)==160 && sizeof(n150_ggtt_gate)==72);
	static_assert(offsetof(n150_va_ticket,remainingUs)==44);
	static_assert(offsetof(n150_ggtt_gate,bind)==24 && offsetof(n150_ggtt_gate,allocate)==32
		&& offsetof(n150_ggtt_gate,control)==40 && offsetof(n150_ggtt_gate,attach)==48
		&& offsetof(n150_ggtt_gate,detach)==56);
	const char* v2="renku/n150/ggtt-gate/v2";
	const auto old=[v2] {
		size_t n=0;
		auto* g=static_cast<const n150_ggtt_gate*>(get_boot_item(v2,&n));
		return g && n==sizeof(*g) && g->version==2 && g->size==n && g->map;
	};
	item="renku/n150/ggtt-gate/v4";
	assert(!strcmp(RENKU_GGTT_GATE_ITEM,item));
	published=*panelGgtt(mapGgtt);
	itemSize=sizeof published;
	assert(ggttGate()==&published && !old());
	published.version=3;
    assert(!ggttGate());
    published.version=2;
	assert(!ggttGate() && !old());
	item=v2;
	assert(!ggttGate() && old());
	published.version=4;
	assert(!ggttGate() && !old());
	item=RENKU_GGTT_GATE_ITEM;
	--itemSize;
	assert(!ggttGate());
	++itemSize;
	--published.size;
	assert(!ggttGate());
	item=nullptr;
	puts("PASS TL08 v2/v3/v4 GGTT boot items, mismatched versions and sizes refused");
}
}
const void* get_boot_item(const char* name,size_t* size)
{
	if (grantClock::item) {
		const bool match=!strcmp(name,grantClock::item);
		*size=match ? grantClock::itemSize:0;
		return match ? &grantClock::published:nullptr;
	}
	if (!strcmp(name,RENKU_N150_SESSION_ITEM)) {
		static const uint8_t sample[16]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
		static const uint8_t changed[16]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,17};
		static const uint8_t zero[16]={};
		static const uint8_t repeated[16]={1,2,3,4,5,6,7,8,1,2,3,4,5,6,7,8};
		*size=sizeof sample;
		switch (sidFault) {
			case 1: *size=0; return nullptr;
			case 2: return nullptr;
			case 3: --*size; return sample;
			case 4: ++*size; return sample;
			case 5: return zero;
			case 6: return repeated;
			case 7: return changed;
			default: return sample;
		}
	}
	if (!strcmp(name,RENKU_GGTT_GATE_ITEM)) {
		if (vaTest::mode) {
			*size=sizeof(n150_ggtt_gate);
			// Only observe allocate results. All operations run in the actual
			// kernel gate, including attach, claim and return of denied grants.
			if (vaTest::path==vaTest::NoTransfer || vaTest::path==vaTest::Foreign) {
                static const auto gate=[] {
                    auto service=*panelGgtt(mapGgtt);
                    if (vaTest::path==vaTest::NoTransfer) service.takeover=nullptr;
                    else service.takeover=[](uint64_t e,uint64_t bar,uint32_t ggc,n150_gate_range aperture,
                        n150_gate_range stolen,n150_gate_range primary,uint32_t engines) {
                        return panelGgtt(mapGgtt)->takeover(e+1,bar,ggc,aperture,stolen,primary,engines);
                    };
                    return service;
                }();
                return &gate;
            }
            if (grantClock::trial) {
                static const auto gate=[] {
					auto service=*panelGgtt(mapGgtt);
					service.allocate=grantClock::allocate;
					return service;
				}();
				return &gate;
			}
			return panelGgtt(mapGgtt);
		}
		static const n150_ggtt_gate gate{4,sizeof gate,permitGgtt,leasedGgtt};
		*size=sizeof gate;
		return &gate;
	}
	if (!strcmp(name,N150_CANDIDATE_BOOT_ITEM)) {
		static unsigned char usb=1; *size=1;
		return boot==Installed ? nullptr:&usb;
	}
	assert(!strcmp(name,N150_EFI_INVENTORY_ITEM)); *size=sizeof(f.inv);
	return f.mode==NoEfi ? nullptr : &f.inv;
}
vm_page* vm_lookup_page(uint64_t page)
{
	const uint64_t rootPage=fw/4096;
	if (page>=rootPage && page<rootPage+priorPageCount)
		return &f.vmPages[page-rootPage];
	if (f.mode==InteriorVm && page==(rmrr+bytes/2)/4096)
		return &f.interiorPage;
	return nullptr;
}
status_t vm_page_claim_range_inuse(uint64_t startPage,uint64_t length)
{
	if (!length || length>priorPageCount) return B_BAD_VALUE;
	for (uint64_t i=0;i<length;++i) {
		auto* page=vm_lookup_page(startPage+i);
		if (!page || (page->State()!=PAGE_STATE_FREE
				&& page->State()!=PAGE_STATE_CLEAR)
			|| page->IsPermanentlyClaimed() || page->busy || page->busy_io)
			return B_BUSY;
	}
	for (uint64_t i=0;i<length;++i) {
		auto* page=vm_lookup_page(startPage+i);
		page->permanentlyClaimed=true;
		page->state=PAGE_STATE_UNUSED;
	}
	return B_OK;
}
static void advancePair();
int64_t system_time() {
	if (ringTest::owner107 && !ringTest::seededFault && !ggttSet
		&& ringTest::transition<ringTest::ResetPending && ringTest::transition>=ringTest::SeedDeadline && reg(0x223a0)==0xffff0000) {
		using namespace ringTest;
		assert((reg(0x2229c)&8) && (reg(0x2209c)&0x300)==0x300);
		seededFault=true;
		switch (transition) {
			case SeedDeadline: f.tick+=20001; break;
			case SeedRevoke: panelRevoke(1); break;
			case SeedGuc: reg(0xc000)=0; break;
			case SeedMode: reg(0x2229c)=0; break;
			case SeedStop: reg(0x2209c)=0x200; break;
			case SeedHws: reg(0x22080)^=4096; break;
			case SeedCursor: reg(0x223a0)^=256; break;
			case SeedMask: reg(0x22098)=0; break;
			case SeedEq: reg(0x22234)=4; break;
			case SeedSq: reg(0x22510)=1; break;
			default: assert(false);
		}
	}
	guard11::tick();
	gt14::tick();
	if (ctl15::enabled) ctl15::tick();
	// The mode write can post before EQ becomes invalid. No work
	// may be published on a reset queue without that acknowledgement.
	if ((ringTest::transition==ringTest::EqReset || ringTest::transition==ringTest::EqTimeout)
		&& ringTest::switchWrites && !reg(0x22234)) {
		static unsigned ticks=0;
		assert(reg(0x2229c)==0x408 && !reg(0x22550) && !words && !loads);
		if (++ticks==7 && ringTest::transition==ringTest::EqReset)
			reg(0x22234)=1;
	}
	if (ringTest::transition==ringTest::ResetRequestFinal && ringTest::resetRounds==2
		&& !reg(0x941c)) {
		static unsigned ticks=0;
		if (++ticks==2) reg(0x220d0)=3; // reappears during the settling delay
	}
	// After the self-clear: completion sample, then the two permit samples.
	// Revoke on the last clock callback before domain write number two.
	if (ringTest::transition==ringTest::ResetRevokeLate && !trace.revoked
		&& ringTest::resetRounds==1 && reg(0x941c)==0) {
		static unsigned postResetTicks=0;
		if (++postResetTicks==3) {
			trace.revoked=true;
			panelRevoke(1);
		}
	}
	if (ringTest::transition==ringTest::RevokeClock && !trace.revoked && actual
		&& actual->panel->nativeBcs && (reg(0x1c809c)&0x300)==0x300
		&& (reg(0x2209c)&0x300)==0x300 && !reg(0x2229c)) {
		// The last media STOP completes, ParkWait starts, then adopt
		// reads its deadline immediately before the final work check.
		static unsigned stoppedTime=0;
		if (++stoppedTime==3) {
			trace.revoked=true;
			panelRevoke(1);
		}
	}
	if (ringTest::trial==ringTest::ClockBack && ringTest::stopped && !ringTest::clockInjected) {
		ringTest::clockInjected=true;
		return 1;
	}
	if (grantClock::allocating) return grantClock::sample(++f.tick);
	if (loss && !changed && nativeGtt[0]) {
		if (loss==Prepared && reg(0x22080)==0xfe05000) changeContext();
		if (loss==Between && words==4 && !loads) changeContext();
		if (loss==PostLoad && reg(0x22550)==1 && !panelPolling()) changeContext();
	}
	if (actual && reg(0x22550)==1 && (boot==Uncertain || panelPolling())) advancePair();
	return ++f.tick;
}
area_id map_physical_memory(const char*,uint64_t pa,size_t n,unsigned,unsigned prot,void** out)
{
	assert(f.power && n==4096);
	if (actual && windows::test && pa>=0x90800000 && pa<0x91000000) {
		using namespace windows;
		const auto i=indexOf(pa);
		assert(maps<allowed() && i==(test==Holes ? (maps ? 4u:1u):maps));
		assert(permitted&(1u<<i));
		assert(prot==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
		++maps;
		if (test==MapError && i==1) { injected=true; return B_BAD_DATA; }
		if (test==Late && i==0) { injected=true; f.tick+=400000; }
		live|=1u<<i;
		*out=image[i];
		return 990-i;
	}
	if (actual && pa==0x9087f000) { *out=nativeGtt; return 990; }
	if (boot!=Other && pa>=0x90000000 && pa<0x901e0000) {
		if (ctl15::enabled && pa==0x90022000 && prot==B_KERNEL_READ_AREA) {
			area_id result;
			if (ctl15::watchMap(prot,out,result)) return result;
		}
		if (gt14::test && pa==0x9000c000) assert(prot==B_KERNEL_READ_AREA);
		*out=&reg(pa-0x90000000); return 100+int((pa-0x90000000)>>12);
	}
	if (pa==unit || pa==shared) {
		assert(pa==unit || !(prot&B_KERNEL_WRITE_AREA));
		*out=pa==unit?f.mmio:f.wildcard;
		++f.registerViews; return 10+f.registerViews;
	}
	assert(pa>=fw && pa<fw+sizeof(f.prior) && !(prot&B_KERNEL_WRITE_AREA) && !f.oldViews);
	if (boot==MapFail && pa==fw+8192) return -1;
	if (boot==Drift && pa==fw && ++f.priorRootReads==2)
		f.prior[0][0]^=UINT64_C(0x20);
	++f.oldViews;
	*out=boot==MapNull && pa==fw+8192 ? nullptr : f.prior[(pa-fw)/4096];
	return 20;
}
area_id create_area(const char*,void** out,unsigned,size_t n,unsigned lock,unsigned)
{
	assert(lock==B_FULL_LOCK && f.power);
	if (boot!=Other && n==4800*1920) {
		// The display snapshot is not the translated DMA payload. It must
		// also be available for the second all-engine park while the new
		// VT-d root is active and before the predecessor is restored.
		assert(f.display && !(buffers[0] && buffers[1]));
		const int i=buffers[0]?1:0;
		buffers[i]=true;
		*out=boot==PictureNull ? nullptr:images[i];
		f.pictureLive=true; return 32+i;
	}
	// DMA backing and new SLPT allocations must remain inactive until the
	// translated epoch is explicitly attached.
	assert(!f.active);
	if (!f.dataLive) {
		assert(n==sizeof(f.data)); *out=f.data; f.dataLive=true; return 30;
	}
	assert(!f.slLive && n<=sizeof(f.sl)); *out=f.sl; f.slLive=true; f.nTables=n/4096; return 31;
}
status_t delete_area(area_id id)
{
	if (ctl15::enabled && id==995 && ctl15::dropWatch()) return B_BUSY;
	if (actual && publications && !f.active && id==rejectCleanup) {
		++cleanupErrors;
		return B_BUSY;
	}
	if (actual && id<=990 && id>990-int(windows::count)) {
		panelGgttGone(id);
		if (!windows::test) return B_OK;
		const auto bit=1u<<(990-id);
		assert(windows::live&bit);
		windows::live&=~bit;
		return B_OK;
	}
	// Last page of the first engine park, after all STOP and media ACKs.
	if (gt14::test==gt14::PostResume && id==100 && f.active && !ggttSet) {
		assert(!(reg(0x2209c)&0x100) && !reg(0xd50));
		gt14::change(gt14::PostResume);
	}
	if (boot==BootResume && id>=100 && takes) return B_BUSY;
	if (boot!=Other && id>=100)
		return (boot==PolicyCleanup || boot==BootCleanup) && id==104 ? B_BUSY:B_OK;
	if (boot!=Other && (id==32 || id==33)) {
		assert(f.pictureLive && buffers[id-32]);
		++removals;
		if (boot==PictureDelete) return B_BUSY;
		buffers[id-32]=false;
		f.pictureLive=buffers[0] || buffers[1];
		return B_OK;
	}
	if (boot==UnmapFail && id==20) return B_BUSY;
	switch (id) {
		case 11: case 12: case 13: assert(f.registerViews); --f.registerViews; break;
		case 20: assert(f.oldViews); --f.oldViews; break;
		case 30: assert(!f.active && f.dataLive && !f.slLive); f.dataLive=false; break;
		case 31: assert(!f.active && f.slLive); f.slLive=false; break;
		default: assert(false);
	}
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t n,physical_entry* out,int32_t count)
{
	assert(n==4096 && count==1);
	const auto x=reinterpret_cast<uintptr_t>(ptr);
	const auto a=x-reinterpret_cast<uintptr_t>(f.data), b=x-reinterpret_cast<uintptr_t>(f.sl);
	assert(a<sizeof(f.data) || b<sizeof(f.sl)); *out={(a<sizeof(f.data)?payload+a:tables+b),n};
	return B_OK;
}
// Production VT-d owner, CopyJob, context builder and GGTT transaction are
// connected here. Only the OS and device registers/CSB/pixels are simulated.
struct Pair {
	static constexpr GgttSpan allowed{0x1000000,7*4096},screen{0,kScanoutPages*kGpuPage};
	DmaSession dma;
	uint64_t gtt[7]{};
	unsigned stores=0,tag=0,invalidations=0;
	uint32_t contextAddress=0;
	uint32_t* ring=nullptr;
	uint32_t* hwsp=nullptr;
	uint32_t* evidence=nullptr;
	bool retired=false;
	GgttReservation reservation;
	explicit Pair(DmaSession d):dma(d),reservation(makeIo(this),true) {}
	static Pair& self(void* p){ return *static_cast<Pair*>(p); }
	static GgttIo makeIo(Pair* s) {
		return {s,[](void*){return f.active && f.power && f.slLive;},
			[](void* p,uint64_t at,uint64_t& word) {
				assert(at>=allowed.offset && at<allowed.offset+allowed.bytes);
				word=self(p).gtt[(at-allowed.offset)/4096]; return true;
			},[](void* p,uint64_t at,uint64_t word) {
				assert(at>=allowed.offset && at<allowed.offset+allowed.bytes);
				if (!word && f.mode==PairGgttFailure) return false;
				self(p).gtt[(at-allowed.offset)/4096]=word; return true;
			},[](void* p){++self(p).invalidations; return true;}};
	}
	JobPlatform platform() {
		return {this,[](void* c,JobProof& p) {
				static const bool clear[]{true,true,true,true,true,true,true};
				p={{0x8086,0x46d4,0x1e50,0x8039,0,71},
					{0,UINT64_C(0x600000000000011d),0x22510,0x22514,0x22518,0x2251c,0x22550},
					allowed,screen,nullptr,0,clear,7,self(c).dma.policy(71),0,true};
				return Preflight::Ready;
			},dma.mapping,
			{this,[](void*){return ++f.tick;},
				[](void* c,const BcsLease& l,const BcsProfile&,const GgttPlan&){
					return l.cookie==71 && self(c).dma.verify(71);
				},[](void*){return f.active && f.ptesHeld;},
				[](void* p,uint32_t offset,uint32_t value){
					auto& s=self(p);
					assert(f.active && f.ptesHeld && s.reservation.intact());
					constexpr uint32_t order[]{0x22518,0x2251c,0x22510,0x22514,0x22550};
					assert(s.stores<5 && offset==order[s.stores++]);
					if (offset==0x22510) s.contextAddress=value&0xfffff000u;
					if (offset==0x22514) s.tag=(value>>5)&0x7ff;
					if (offset==0x22550) f.gpuVisible=true;
					return true;
				}},
			[](void* c,const JobProof& p,const GgttPlan& plan,
				const DmaPage (&global)[kGlobalPages],uint64_t root,RingTails tails) {
				auto& s=self(c);
				assert(f.active && f.slLive && !f.ptesHeld && root==va);
				const KernelBcsContextProfile profile{0x46d4,0,true,true,true,true,true};
				if (!buildBcs0Context(profile,p.lease,plan,root,tails,global)) return false;
				uint64_t ptes[7]{};
				for (size_t j=0;j<7;++j) {
					assert(f.leaf(global[j].dma)==((payload+(j+kPageCount)*4096)|3u));
					ptes[j]=global[j].dma|1;
				}
				s.ring=reinterpret_cast<uint32_t*>(global[0].cpu);
				s.hwsp=reinterpret_cast<uint32_t*>(global[1].cpu);
				s.evidence=reinterpret_cast<uint32_t*>(global[2].cpu);
				f.ptesHeld=true;
				return s.reservation.install(plan,screen,nullptr,0,ptes)==GgttInstall::Installed;
			},[](void* c){
				auto& s=self(c);
				if (!f.ptesHeld) return true;
				assert(!f.gpuVisible || s.retired);
				if (!s.reservation.restore()) return false;
				f.ptesHeld=f.gpuVisible=false;return true;
			},[](void* c,const JobProof&,const GgttPlan&,const BcsLifetime::Ticket&){
				return Retirement{f.active,true,true,true,f.display,true,self(c).retired};
			},nullptr,nullptr,[](void* c,uint64_t e){
				return e==71 && self(c).retired && self(c).reservation.intact();
			}};
	}
	// Test model only: use the actual ELSQ, GGTT, context, PPGTT,
	// VT-d and ring addresses. Never select host payload by the expected
	// source/destination indexes. Only this fixed, single-row pair is modeled.
	uint64_t* devicePage(uint64_t iova,bool write) const
	{
		if ((iova&4095) || iova<va || iova>=va+jobs*4096) return nullptr;
		const auto leaf=f.leaf(iova);
		const auto pa=leaf&~UINT64_C(4095);
		if (!(leaf&1) || (write && !(leaf&2)) || pa<payload || pa>=payload+jobs*4096)
			return nullptr;
		return f.data[(pa-payload)/4096];
	}
	uint32_t* globalPage(uint64_t at,bool write) const
	{
		const auto base=windows::test ? windows::base():actual ? 0xfe00000:allowed.offset;
		const auto size=windows::test ? (2u<<20):allowed.bytes;
		if ((at&4095) || at<base || at>=base+size) return nullptr;
		const auto* table=windows::test ? windows::image[windows::selected()]:gtt;
		const auto pte=table[(at-base)/4096];
		if ((pte&4095)!=1) return nullptr;
		return reinterpret_cast<uint32_t*>(devicePage(pte&~UINT64_C(4095),write));
	}
	uint8_t* privateRange(uint64_t root,uint64_t addr,size_t bytes,bool write) const
	{
		if (addr>=kVaLimit || !bytes || bytes>4096-(addr&4095)) return nullptr;
		auto* table=devicePage(root,false);
		for (int shift=39;shift>=12;shift-=9) {
			if (!table) return nullptr;
			const auto pte=table[(addr>>shift)&511];
			if (!(pte&1) || (write && !(pte&2))) return nullptr;
			table=devicePage(pte&~UINT64_C(4095),write && shift==12);
		}
		if (!table) return nullptr;
		return reinterpret_cast<uint8_t*>(table)+(addr&4095);
	}
	void complete()
	{
		assert(f.gpuVisible && stores==5 && tag);
		const auto* regs=globalPage(uint64_t(contextAddress)+4096,false);
		assert(regs && regs[7]==208 && regs[0x30]==0x22274 && regs[0x32]==0x22270);
		const uint64_t root=(uint64_t(regs[0x31])<<32)|regs[0x33];
		const auto* batch=globalPage(regs[9],false);
		assert(batch && batch==ring && batch[0]==0x10400002 && batch[4]==0x10400002);
		auto* receipt=globalPage(batch[1],true);
		assert(receipt && receipt==evidence && !batch[2] && !batch[6] && batch[5]==batch[1]+4);
		assert(!batch[8] && batch[9]==0x11000001 && batch[10]==0x22204 && batch[11]==0x606);
		assert(batch[22]==0x13000002 && batch[36]==0x13000002 && batch[40]==0x13004002);
		assert((batch[41]&4095)==0x104 && !batch[42]);
		auto* status=globalPage(batch[41]&0xfffff000u,true);
		assert(status && status==hwsp);
		const auto* copy=batch+12;
		const auto* fill=batch+26;
		assert(copy[0]==0x50800008 && fill[0]==0x54300005);
		assert(!copy[2] && !copy[6] && !fill[2] && (copy[3]>>16)==1 && fill[3]==copy[3]);
		const size_t bytes=(copy[3]&65535)*4;
		assert(bytes==kPairedBytes && copy[1]==(0x03000000u|bytes)
			&& copy[7]==bytes && fill[1]==(0x03f00000u|bytes));
		const auto address=[](const uint32_t* p) { return uint64_t(p[0])|(uint64_t(p[1])<<32); };
		const auto srcVa=address(copy+8);
		const auto* src=privateRange(root,srcVa,bytes,false);
		auto* dst=privateRange(root,address(copy+4),bytes,true);
		auto* color=privateRange(root,address(fill+4),bytes,true);
		assert(src && dst && color && !privateRange(root,srcVa,bytes,true));
		assert(!devicePage(va+kSourcePage*4096,true) && !devicePage(va+(kSourcePage+1)*4096,true));
		assert(!privateRange(root,kVaLimit,4,false) && !privateRange(root,srcVa,4096,true));
		const auto disjoint=[bytes](const void* a,const void* b) {
			const auto x=reinterpret_cast<uintptr_t>(a),y=reinterpret_cast<uintptr_t>(b);
			return x<y ? y-x>=bytes : x-y>=bytes;
		};
		assert(disjoint(src,dst) && disjoint(src,color) && disjoint(dst,color));
		if (ringTest::trial==ringTest::CopyDrift) ringTest::lateByte=dst+bytes-1;
		if (ringTest::trial==ringTest::FillDrift) ringTest::lateByte=color+bytes-1;
		memcpy(dst,src,bytes);
		if (actual) {
			++copies;
			if (boot==BadCopy) dst[bytes-1]^=1;
			if (boot==InPair || boot==LostInPair || boot==Uncertain) {
				panelRevoke(boot==InPair ? 1:2);
				assert(f.dataLive && f.slLive && f.active && publications==1);
			}
		}
		if (f.mode!=PairNoFill)
			for (size_t i=0;i<bytes;++i) color[i]=uint8_t(fill[6]>>(8*(i&3)));
		if (actual) {
			++fills;
			if (boot==BadFill) color[0]^=1;
			if (boot==LatePixel) panelRevoke(3);
		}
		status[0x100/4]=batch[43]; receipt[0]=batch[3]; receipt[1]=batch[7];
		if (f.mode!=PairNoReceipt && boot!=NoCsb) {
			auto* csb=reinterpret_cast<uint64_t*>(hwsp)+kCsbRingOffset/8;
			csb[1]=1ULL|(3ULL<<3)|(uint64_t(tag)<<15)|(0x7ffULL<<47);
			csb[2]=(3ULL<<3)|(0x7ffULL<<15)|(uint64_t(tag)<<47);
			hwsp[kCsbTailOffset/4]=2;
			if (actual) reg(0x223a0)=(reg(0x223a0)&~255u)
				|(ringTest::transition==ringTest::CursorLost ? 3u:(ringTest::owner107 && ringTest::trial==ringTest::LegacyCleared) ? 0x2002u:2u);
		}
		retired=true;
	}
};
static void exposeCompletion(const Pair& job)
{
	using namespace ringTest;
	if (trial==Disabled || trial==OriginalModel) return;
	// Follow this ELSQ descriptor to the exact LRC selected by the broker.
	// This emulates register visibility, never a driver MMIO write.
	const auto* lrc=job.globalPage(uint64_t(job.contextAddress)+4096,false);
	assert(lrc && lrc[4]==0x22034 && lrc[6]==0x22030 && lrc[8]==0x22038 && lrc[10]==0x2203c);
	assert(lrc[7]==208 && lrc[9]==windows::address(0) && lrc[11]==1);
	reg(0x22034)=reg(0x22030)=lrc[7];
	reg(0x22038)=lrc[9];
	reg(0x2203c)=lrc[11];
	if (owner107 && transition==SwitchNormal) {
		if (trial==LegacyCleared) reg(0x22234)=0x0801c001;
		if (trial==InitialStop) reg(0x22234)=0x18001;
		if (trial==InitialStopCleared) reg(0x22234)=0x8001;
	}
	switch (trial) {
		case LegacyCleared: case Cleared: case InitialStopCleared: reg(0x2203c)&=~1u; break;
		case ForeignStart: reg(0x22038)^=4096; break;
		case WrongSize: reg(0x2203c)|=4096; break;
		case BadHead: reg(0x22034)-=8; break;
		case BadTail: reg(0x22030)-=8; break;
		case WrongEndpoint: reg(0x22030)=reg(0x22034)=200; break;
		case Pending: reg(0x22234)=1u<<2; break;
		case Active: reg(0x22234)=1u<<3; break;
		case QueueBusy: reg(0x22234)=1u<<7; break;
		case Unreadable: reg(0x2203c)=UINT32_MAX; break;
		case ringTest::Fault: reg(0x220b0)=1; break;
		case MissingCsb: job.hwsp[kCsbTailOffset/4]=0; break;
		case OtherTag: job.hwsp[kCsbRingOffset/4+5]^=1u<<15; break;
		case NoNewQueue: job.hwsp[kCsbRingOffset/4+2]&=~1u; break;
		case CsbDrift: lateByte=reinterpret_cast<uint8_t*>(job.hwsp)+kCsbRingOffset+16; break;
		case NonceDrift: lateByte=reinterpret_cast<uint8_t*>(job.evidence); break;
		case LostOwner: panelRevoke(2); break;
		case ForeignRcs: reg(0x203c)=1; break;
		default: break;
	}
	printf("TL10_RETIRE head=%u tail=%u ctl=%u own_start=%u context_ctl=%u\n",
		reg(0x22034),reg(0x22030),reg(0x2203c),unsigned(reg(0x22038)==lrc[9]),lrc[11]);
}
static void advancePair()
{
	assert(f.active && f.slLive && f.dataLive && ++publications==1);
	assert(!reg(0x22518) && !reg(0x2251c));
	reg(0x22550)=0;
	panelRevoke(0);
	Pair job({});
	job.stores=5;
	job.tag=(reg(0x22514)>>5)&0x7ff;
	job.contextAddress=reg(0x22510)&0xfffff000u;
	if (windows::test) {
		assert(!windows::blocked() && windows::installed==127 && !windows::returned);
		assert(job.contextAddress==windows::address(3) && reg(0x22080)==windows::address(1));
		job.ring=job.globalPage(windows::address(0),false);
		job.hwsp=job.globalPage(windows::address(1),true);
		job.evidence=job.globalPage(windows::address(2),true);
	} else {
		for (unsigned i=0;i<7;++i) job.gtt[i]=nativeGtt[i];
		job.ring=job.globalPage(0xfe04000,false);
		job.hwsp=job.globalPage(0xfe05000,true);
		job.evidence=job.globalPage(0xfe06000,true);
	}
	f.gpuVisible=true;
	job.complete();
	exposeCompletion(job);
	gt14::change(gt14::AfterLoad);
	gt14::change(gt14::UnknownAfter);
	if (ctl15::enabled) ctl15::complete();
	if (loss==LossAtRetirement) changeContext();
	f.gpuVisible=false;
}
bool runPair(DmaSession dma,Mode m)
{
	Pair p(dma);
	CopyJob job(p.platform());
	Check check{};
	if (job.prepare(3,{false,0x71a4d639,true,true})!=JobStatus::Ready) return false;
	const auto deadline=f.tick+20000;
	if (m==PairBeforePublish) {
		if (job.close(3)!=JobStatus::Cancelled) return false;
		return !p.stores && !f.active && !f.ptesHeld && dma.release() && f.released;
	}
	if (job.submit(3,deadline)!=JobStatus::Submitted || job.poll(check)!=JobStatus::Pending)
		return false;
	if (boot==Gap) {
		assert(f.active && f.entered && !f.released);
		imageWord^=1; // after seal unpark, before retirement and drop park
	}
	p.complete();
	if (m==PairLoseDma) f.put(32,fw+4096);
	auto result=job.poll(check);
	if (m==PairNoReceipt && result==JobStatus::Pending) {
		f.tick=deadline;
		result=job.poll(check);
	}
	if (m==PairNoReceipt || m==PairLoseDma || m==PairGgttFailure)
		return result==(m==PairGgttFailure?JobStatus::CleanupPending:JobStatus::Quarantine)
			&& f.ptesHeld && f.active && f.slLive && f.dataLive && !dma.release() && !f.released;
	if (result!=(m==PairOk?JobStatus::Verified:JobStatus::Mismatch)
		|| check.result!=Result::Passed
		|| check.fillResult!=(m==PairOk?Result::Passed:Result::WrongDestination))
		return false;
	return f.commands==10 && p.stores==5 && p.invalidations==2 && !f.ptesHeld
		&& !f.active && !f.slLive && !f.dataLive && dma.release() && f.released;
}
bool run(Mode m,Profile profile)
{
	f.init(m,profile);
	NativeIdentityBackend scope(retention);
	modelClock={};
	NativeTranslatedHandoff callbacks=handoff;
	if (m==PartialHandoff) callbacks.parked=nullptr;
	NativeTranslatedDma native(scope,callbacks);
	const auto session=dmaSession(native);
	const auto got=session.acquire();
	if (m==PartialHandoff) return got==DmaLeaseResult::Unsupported && !f.display && !f.commands;
	if (profile==BadPrior || profile==HighBranch || profile==BadWidth || profile==Unsupported)
		return got==DmaLeaseResult::Stale && !f.commands && !f.entered && !f.dataLive
			&& !f.slLive && f.released && !f.display && !f.registerViews && !f.oldViews;
	if (m==NoGrant || m==NoEfi || m==InteriorVm)
		return got==DmaLeaseResult::Stale && !f.commands && f.released && !f.display;
	if (got!=DmaLeaseResult::Ready || !session.verify(71)) return false;
	if (m>=PairOk && m<=PairGgttFailure) return runPair(session,m);
	PinnedCopyMemory mem;
	const auto rc=allocatePinnedCopy(mem,session.mapping,0,session.policy(71),true);
	if (m==NoPark)
		return rc!=B_OK && !f.commands && !f.entered && session.release() && f.released;
	if (m==PreSwitch) return rc==B_BUSY && !f.commands && !f.entered && f.slLive
		&& f.dataLive && !session.release() && !f.released;
	if (m==DuringEnable || m==LostDisplay || m==AfterTlb)
		return rc==B_BUSY && f.slLive && f.dataLive && !session.release() && !f.released
			&& (m!=AfterTlb || !f.entered);
	if (rc!=B_OK || !session.mapping.stillUsable(session.mapping.cookie)) return false;
	f.verify(mem);
	if (!stagePinnedCopy(mem,0x71a4d639,{false,0x71a4d639,true,true})) return false;
	if (m==BeforeReturn) f.changePrior();
	const auto done=releaseUnpublishedCopy(mem);
	if (m==BeforeReturn || m==DuringReturn)
		return done==B_BUSY && f.slLive && f.dataLive && !session.release() && !f.released;
	return done==B_OK && f.commands==10 && !f.active && f.get<uint64_t>(32)==fw && f.get<uint32_t>(28)==rtps
		&& session.release() && f.released && !f.display && !f.dataLive && !f.slLive;
}
bool runProfile(Profile profile)
{
	const unsigned total=profile<=BothOldFour ? unsigned(Count):1;
	unsigned passes=0;
	for (unsigned n=0;n<total;++n) {
		// Isolate each fake boot. Never release a quarantined driver's pages
		// in order to start the next case.
		const pid_t child=fork();
		assert(child>=0);
		if (child==0) {
			const bool ok=run(Mode(n),profile);
			std::printf("%s profile=%-10s %-22s cmds=%u TES-ever=%u tables-held=%u released=%u\n",
				ok?"PASS":"FAIL",profileNames[profile],modes[n],f.commands,unsigned(f.entered),unsigned(f.slLive),unsigned(f.released));
			std::fflush(stdout);
			_exit(ok?0:1);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child);
		passes+=WIFEXITED(status) && WEXITSTATUS(status)==0;
	}
	std::printf("Translated integration, simulated kernel services (%s): %u/%u passed\n",
		profileNames[profile],passes,total);
	std::fflush(stdout);
	return passes==total;
}
// Run the actual v2 entry points, GT park and translated pair on the
// existing isolated mock services. No test hooks in the target binaries.
bool coverageMatrix()
{
	boot=Cold;
	f.init(PairOk,FourOnly);
	uint8_t dmarBytes[RENKU_N150_DMAR_CAPACITY]{};
	size_t length=0;
	assert(dmar.snapshot(dmarBytes,sizeof(dmarBytes),&length)==B_OK && length==136);
	DmarLayout d{};
	assert(decodeN150DmarV2(dmarBytes,length,0,d));
	NativeScanoutInfo scan{};
	scan.bar0={0x90000000,16u<<20};
	scan.bar2={0xa0000000,256u<<20};
	scan.ecam={0xc0010000,4096};
	scan.stolen={rmrr,64u<<20};
	const uint64_t frameBytes=uint64_t(kScanoutPages)*kGpuPage;
	scan.active={0,frameBytes};
	scan.backing.pages=kScanoutPages;
	scan.backing.runs=1;
	scan.backing.physical[0]={rmrr,frameBytes};
	auto check=[&](BootCoverage expected,uint64_t root,const char* label) {
		const BootCoverage got=bootCoverage(d,scan,root);
		const bool ok=got==expected;
		printf("%s BootCoverage %s\\n",ok?"PASS":"FAIL",label);
		return ok;
	};
	bool ok=true;
	ok &= check(BootCoverage::CoveredOnly,fw,"covered_only");
	f.init(PairOk,FourOnly);
	f.inv.span[0].kind=n150_efi::kReserved;
	ok &= check(BootCoverage::PriorRootMissing,fw,"reserved_not_predecessor");
	f.init(PairOk,FourOnly);
	f.inv.span[1].kind=n150_efi::kBootServicesData;
	ok &= check(BootCoverage::RmrrMissing,fw,"bootservices_not_rmrr");
	f.init(PairOk,FourOnly);
	// Parse EFI descriptors as typed provenance, without making boot-services
	// memory eligible for RMRR or scanout backing.
	uint8_t efiMap[3*40]{};
	const auto putDescriptor=[&](unsigned index,uint32_t type,uint64_t base,
		uint64_t pages,uint64_t attributes) {
		uint8_t* d=efiMap+index*40;
		memcpy(d,&type,4); memcpy(d+8,&base,8); memcpy(d+24,&pages,8);
		memcpy(d+32,&attributes,8);
	};
	putDescriptor(0,3,fw,1,0);
	putDescriptor(1,0,rmrr,bytes/4096,0);
	putDescriptor(2,10,rmrr+bytes,1,0);
	n150_efi::Inventory collected{};
	assert(n150_efi::collect(collected,efiMap,sizeof(efiMap),40,1));
	assert(n150_efi::classify(collected,fw,4096)==n150_efi::kBootServicesCode);
	assert(n150_efi::isPredecessorCandidate(collected,fw,4096));
	assert(n150_efi::isReservedOrNvs(collected,rmrr,bytes));
	assert(!n150_efi::isReservedOrNvs(collected,fw,4096));
	assert(n150_efi::isReservedOrNvs(collected,rmrr+bytes,4096));
	f.mode=NoEfi;
	ok &= check(BootCoverage::Missing,fw,"missing_inventory");
	f.init(PairOk,FourOnly);
	f.inv.magic=0;
	ok &= check(BootCoverage::Invalid,fw,"invalid_inventory");
	f.init(PairOk,FourOnly);
	d.units[1].includeAll=false;
	ok &= check(BootCoverage::WrongScope,fw,"wrong_scope");
	assert(decodeN150DmarV2(dmarBytes,length,0,d));
	f.init(PairOk,FourOnly);
	scan.bar0={rmrr,4096};
	ok &= check(BootCoverage::DeviceOverlap,fw,"device_overlap");
	scan.bar0={0x90000000,16u<<20};
	f.init(PairOk,FourOnly);
	f.inv.span[1].base+=4096;
	f.inv.span[1].bytes-=4096;
	ok &= check(BootCoverage::RmrrMissing,fw,"rmrr_missing");
	f.init(PairOk,FourOnly);
	d.reserved[0]={rmrr,4096};
	f.inv.span[1]={rmrr,4096,1,0};
	scan.backing.physical[0]={rmrr+4096,frameBytes};
	ok &= check(BootCoverage::ScanoutMissing,fw,"scanout_missing");
	f.init(PairOk,FourOnly);
	d.reserved[0]={rmrr,bytes};
	scan.backing.physical[0]={rmrr,frameBytes};
	scan.backing.runs=0;
	ok &= check(BootCoverage::BadScanout,fw,"bad_scanout");
	f.init(PairOk,FourOnly);
	scan.backing.runs=1;
	f.inv.span[0].base+=4096;
	f.inv.span[0].bytes-=4096;
	ok &= check(BootCoverage::PriorRootMissing,fw,"prior_root_missing");
	f.init(PairOk,FourOnly);
	ok &= check(BootCoverage::PriorRootOverlap,rmrr,"prior_root_overlap");
	f.init(PairOk,FourOnly);
	ok &= check(BootCoverage::Invalid,0,"invalid_prior_range");
	boot=Other;
	return ok;
}

// Exercise the real provider callbacks and both wire views in a pristine
// process. The Linux mocks use another B_NO_MEMORY, so supply RenkuOS INT_MIN.
static void checkPresence()
{
	auto* c=reinterpret_cast<n150_platform_contract_info*>(modules[0]);
	auto* view=reinterpret_cast<n150_platform_report_info*>(modules[1]);
	assert(c->info.ops(B_MODULE_INIT)==B_OK);
	assert(!strcmp(view->info.name,RENKU_N150_PLATFORM_REPORT_V3));
	assert(view->info.ops(B_MODULE_INIT)==B_OK);
	n150_platform_status_v2 legacy{};
	n150_platform_status_v3 x{};
	assert(c->diagnosticsV2(&legacy)==B_OK && legacy.cleanupStatus==INT32_MIN);
	assert(view->snapshot(&x)==B_OK && n150_valid_platform_status_v3(x));
	assert(!x.cleanupReported && x.snapshot.cleanupStatus==INT32_MIN);
	c->latchFailure(N150_FAIL_STAGE_PRIOR_TREE_RECHECK,N150_FAIL_TREE_CHANGED,INT32_MIN);
	assert(c->diagnosticsV2(&legacy)==B_OK && legacy.nativeStatus==INT32_MIN);
	assert(n150_valid_platform_status_v2(legacy));
	NativeTranslatedHandoff callbacks{};
	assert(c->translation(&callbacks)==B_OK && callbacks.complete());
	callbacks.cleanup(callbacks.cookie,0,INT32_MIN,N150_DMA_NOT_STARTED);
	callbacks.cleanup(callbacks.cookie,0,B_BUSY,N150_DMA_NOT_STARTED);
	callbacks.cleanup(callbacks.cookie,0,B_OK,N150_DMA_NOT_STARTED);
	assert(c->diagnosticsV2(&legacy)==B_BAD_DATA);
	assert(view->snapshot(&x)==B_OK && n150_valid_platform_status_v3(x));
	assert(x.cleanupReported && x.snapshot.cleanupStatus==INT32_MIN);
	assert(x.snapshot.firstFailure==N150_FAIL_TREE_CHANGED
		&& x.snapshot.failureStage==N150_FAIL_STAGE_PRIOR_TREE_RECHECK
		&& x.snapshot.nativeStatus==INT32_MIN);
	assert(view->info.ops(B_MODULE_UNINIT)==B_OK);
}


static void verifyWindows(const n150_platform_status_v2& proof)
{
	using namespace windows;
	assert(merges==1 && proof.v1.picture==1 && !reg(0x22550));
	assert(live==(test==PteHeld ? 2u:0u) && allowed()<=count);
	assert(permitted==mask());
	assert(maps==(test==Late || test==First ? 1u:test==Second ? 2u:allowed()));
	assert(injected==(test==MapError || test==Late || test>=Drift0));
	assert(!mprotect(image,sizeof image,PROT_READ));
	assert(!memcmp(initial,image,sizeof image));
	assert(installed==returned && returned==(blocked() ? 0u:127u));
	assert(words==(blocked() ? 0u:4u) && loads==unsigned(!blocked()));
	assert(loads==publications && loads==copies && loads==fills);
	assert(!f.active && f.get<uint64_t>(32)==fw);
	if (blocked()) {
		assert(guard11::restored());
		assert(!f.entered);
	}
	if (test!=Cleanup && test!=PteHeld) {
		assert(!proof.cleanupStatus && !f.oldViews && !f.registerViews);
		assert(f.released && !f.dataLive && !f.slLive && !f.pictureLive);
	}
	printf("TL05_JOIN case=%s maps=%u words=%u loads=%u installs=%u restores=%u released=%u\n",
		names[test],maps,words,loads,ggttSet,ggttClear,unsigned(f.released));
}
static uint64_t before93[512]{};
static void verifyReturn(int32_t rc,const n150_platform_status_v2& proof)
{
	using namespace ringTest;
	printf("TL10_RETURN route=%u case=%d layout=%u window=%u stop=%u final_stopped=%u "
		"pte=%u/%u active=%u released=%u flush=%u/%u early=%u/%u/%u\n",
		unsigned(vaTest::path),int(trial),unsigned(vaTest::layout),vaTest::target,
		unsigned(stopped),unsigned((reg(0x2209c)&0x300)==0x300),
		ggttSet,ggttClear,unsigned(f.active),unsigned(f.released),contexts,drains,
		unsigned(detachedTooEarly),unsigned(clearedTooEarly),unsigned(resumedTooEarly));
	assert(merges==1 && !reg(0x22550));
	if (trial==AtEntry || trial==AtTransition) {
		assert(rc!=B_OK && !ledger.submitted && !ledger.verified && !proof.v1.restored);
		assert(proof.firstFailure==N150_FAIL_ENGINE_PARK_REJECTED);
		assert(proof.failureStage==N150_FAIL_STAGE_DMA_TRANSITION && proof.dmaTransition==N150_DMA_NOT_STARTED);
		assert(!f.commands && !f.entered && !ggttSet && !ggttClear && !loads && !words);
		assert(!publications && !copies && !fills && reg(0x2203c)==1 && !stopped);
		assert(f.get<uint64_t>(32)==fw && !f.active);
		assert(!vaTest::views || trial==AtTransition);
		return;
	}
	assert(words==4 && loads==1 && publications==1 && copies==1 && fills==1);
	assert(ggttSet==7 && ledger.submitted==N150_EXEC_BOTH && !ledger.startup);
	const bool exact=!memcmp(windows::initial,windows::image,sizeof windows::image);
	if (positive()) {
		assert(rc==B_OK && ledger.outcome==N150_HARDWARE_PASSED && ledger.verified==N150_EXEC_BOTH);
		assert(ledger.copyResult==N150_EXEC_DATA_PASSED && ledger.fillResult==N150_EXEC_DATA_PASSED);
		assert(ggttClear==7 && exact && !windows::live && panelReturned() && !vaTest::ro);
		assert(!ledger.teardown && !proof.firstFailure && !proof.cleanupStatus && proof.v1.picture==1);
		assert(proof.v1.restored && proof.v1.phase==N150_COMPLETE && proof.dmaTransition==N150_DMA_RESTORED);
		assert(f.commands==10 && !f.active && f.get<uint64_t>(32)==fw && f.get<uint32_t>(28)==rtps);
		assert(contexts==3 && drains==3 && !f.dataLive && !f.slLive && !f.pictureLive);
		assert(f.released && !f.power && !f.display && !f.oldViews && !f.registerViews);
		assert(stopped && !detachedTooEarly && !clearedTooEarly && !resumedTooEarly);
		assert(reg(0x22080)==0x24000 && (reg(0x223a0)&0xffff)==parkedCursor());
		assert(reg(0x2229c)==(transition==EqReset ? 0x408u:8u) && guard11::restored());
		assert(reg(0x2209c)==(initialStop() ? 0x300u:0x200u));
		// With the queue drained, no synthetic write clears RING_VALID.
		const bool visible=trial!=OriginalModel;
		assert(reg(0x22030)==(visible?208u:0u) && reg(0x22034)==reg(0x22030));
		assert(reg(0x22038)==(visible?windows::address(0):0u));
		assert(reg(0x2203c)==unsigned(trial==LegacyValid || trial==Valid || trial==InitialStop));
		char expected[96];
		snprintf(expected,sizeof expected,"n150_proof load=1 restored=7 index=%u limit=127 ",vaTest::target);
		assert(strstr(proofLine,expected));
		if (vaTest::layout) {
			assert(strstr(preparation,"checked=512 zero=0 occupied=512 "));
			assert(strstr(scan4Line," saved=7 change=0 miss=0 "));
			assert(strstr(scan4Line,vaTest::layout==vaTest::Repeated
				? " free=511 span=511 ":" free=7 span=4 "));
		}
		return;
	}
	assert(rc==B_BUSY && ledger.outcome==N150_QUARANTINED && !ledger.verified && ledger.teardown);
	assert(proof.firstFailure && proof.failureStage && proof.v1.phase!=N150_COMPLETE);
	assert(proof.dmaTransition==N150_DMA_QUARANTINED && proof.cleanupStatus!=B_OK);
	assert(f.active && !f.released && f.dataLive && f.slLive && f.power && f.display);
	assert(f.get<uint64_t>(32)!=fw && f.get<uint32_t>(28)==(tes|rtps));
	assert(windows::live && !panelReturned());
	if (trial==BadDrain) {
		assert(proof.failureStage==N150_FAIL_STAGE_DMA_RESTORE);
		assert(proof.firstFailure==N150_FAIL_REGISTER_RESTORE_FAILED);
		assert(invalidDrain && stopped && drains==2 && ggttClear==7 && exact);
		assert(!detachedTooEarly && !clearedTooEarly && !resumedTooEarly);
	} else {
		assert(!ggttClear && !exact && drains==1);
		if (trial>=Pending && trial<=LostOwner) {
			assert(!stopped && proof.failureStage==N150_FAIL_STAGE_DMA_TRANSITION);
			assert(proof.firstFailure==N150_FAIL_GPU_RETIREMENT_UNCERTAIN
				|| (trial==LostOwner && proof.firstFailure==N150_FAIL_ROUTE_LEASE_LOST));
		} else if (trial>=CsbDrift) {
			assert(stopped && lateByte && changedAtStop);
			assert(proof.firstFailure==N150_FAIL_CLEANUP_FAILED && proof.failureStage==N150_FAIL_STAGE_CLEANUP);
		} else {
			assert(proof.failureStage==N150_FAIL_STAGE_DMA_RESTORE);
			assert(proof.firstFailure==N150_FAIL_ENGINE_PARK_REJECTED);
			if (trial==ChangeOnStop) assert(changedAtStop);
			if (trial==ChangeOnDetach) assert(changedAtDetach);
			if (trial==StopNoIdle) assert(stopped);
			if (trial==ClockBack) assert(clockInjected);
		}
	}
}
bool bootOwner(ProviderCase kind);
#include "tl11-submission.inc"
#include "tl12-return.inc"
#include "tl12-capture.inc"
#include "tl14-gt.inc"
#include "tl15-ctl.inc"

static bool joined(n150_platform_contract_info* c,ProviderCase kind)
{
	const char* scenarios[]={"end-touch","bad-copy","bad-fill","revoke-in-pair",
		"lose-in-pair","late-pixel","prior-alias","no-csb","final-loss","before-root","mid-root","uncertain","mirror",
		"put-display","put-aml","put-scope","put-pci","put-profile","put-proof","probe-display","probe-dmar","scope-dmar"};
	const char* scenario=scenarios[kind-Joined];
    // Deliberately vary only simulated GGTT content. No real PTE is read.
    for (unsigned j=0;j<512;++j) {
        uint64_t value=0;
        if (layout93==1 && j>=7) value=1;
        if (layout93==2) value=1;
        if (layout93==3 && (j%4)==3) value=1;
        if (layout93==4 && j==450) value=UINT64_MAX;
        if (layout93==5 && j>=6) value=1;
        if (layout93==6) value=2;
        // Only the aggregate counts are known from Live 95. This synthetic
        // permutation covers all 512 indices; no owner words were captured.
        if (layout93==kLayout95) value=((j*73u)%512<231) ? 1u:2u;
        nativeGtt[j]=before93[j]=value;
    }
	va=kVaLimit-(2u<<20);
	reg(0x22234)=1; reg(0x2229c)=8; reg(0x223a0)=ringTest::entryCursor; reg(0x22080)=0x24000;
	if (ringTest::legacy()) reg(0x2229c)=0;
	gt14::change(gt14::Prior);
	gt14::change(gt14::UnknownBefore);
	gt14::change(gt14::OldBits);
	if (ctl15::enabled) ctl15::entry();
	if (ringTest::transition==ringTest::EqReset || ringTest::transition==ringTest::EqTimeout) {
		reg(0x22234)=0;
		reg(0x2229c)=0x400;
		reg(0x22098)=UINT32_MAX;
	}
	if (ringTest::transition==ringTest::ResetPending) reg(0x800c)=0x02000200;
	if (ringTest::transition==ringTest::ResetForeign) reg(0x941c)=8;
	if (ringTest::transition==ringTest::ResetCat) reg(0x220d0)=4;
	if (ringTest::transition==ringTest::ColdInvalid) reg(0x223a0)=0xf00f;
	if (ringTest::transition==ringTest::ColdMismatch) reg(0x223a0)=0x102;
	if (ringTest::trial==ringTest::AtEntry) reg(0x2203c)=1;
	if (ringTest::initialStop()) reg(0x2209c)|=0x100;
	// Detect both zero stores, too. No sentinel is used on real MMIO.
	if (windows::test) windows::setup();
	if (loss || windows::test || layout93==kLayout95)
		for (unsigned i=0;i<16;++i) reg(guard11::kQueueBase+4*i)=guard11::seed(i);
	reg(0x400c)=0x31;
	if (capture12::scenario) capture12::setup();
	for (unsigned i=0;i<4;++i) reg(0x4800+i*4)=3;
	reg(0xb024)=0x00170013;
	auto step=[](bool live) {
		f.display=live;
		if (!live) return;
		modelPost();
		if (boot==MidRoot && f.get<uint64_t>(32)!=fw && !f.entered) panelRevoke(1);
		if (windows::test) windows::sample();
		if (ggttClear==3) gt14::change(gt14::Third);
		if (ggttClear==7 && gt14::test) gt14::returnStep();
		if (ctl15::enabled) ctl15::step();
		if (return12::enabled) return12::observe(false);
		checkReturnOrder();
		if (vaTest::mode==vaTest::Unposted && __builtin_popcount(windows::installed)==3
			&& !windows::injected) {
			windows::injected=true;
			panelRevoke(1);
		}
		static uint64_t old[7]{before93[0],before93[1],before93[2],before93[3],before93[4],before93[5],before93[6]};
		for (unsigned i=0;i<7;++i) {
			if (old[i]!=nativeGtt[i]) {
				++(nativeGtt[i] ? ggttSet : ggttClear);
				old[i]=nativeGtt[i];
			}
		}
		f.step();
	};
	gN150BootTrace.emit(); // premature requests cannot consume a terminal
	assert(!summaries && !diagnostics);
	omitTraceV4=layout93==1;
	if (vaTest::mode) panelNamespace(vaTest::mode,[]{ return uint64_t(system_time()); },[](int32_t id){
		if (id!=970) return delete_area(id);
		assert(vaTest::ro);
		panelGgttGone(id);
		vaTest::ro=false;
		return int32_t(0);
	});
	const auto rc=panelOpen(&actual,gN150BootExercise.start_once,step,scenario);
	if (sessionChange==ReportId) {
		sidFault=7;
		n150_candidate_result stale{};
		assert(gN150BootExercise.report(&stale)==B_BAD_DATA);
	}
	omitTraceV4=false;
	module_info* trace=nullptr;
	assert(get_module(RENKU_N150_BOOT_TRACE,&trace)==B_OK && trace==&gN150BootTrace.info);
	reinterpret_cast<n150_candidate_boot_trace*>(trace)->emit();
	reinterpret_cast<n150_candidate_boot_trace*>(trace)->emit();
	assert(put_module(RENKU_N150_BOOT_TRACE)==B_OK);
	assert(missingCache==unsigned(layout93==1));
	assert(summaries==1 && diagnostics==1);
	if (sessionChange) {
		assert(sidFault==7);
		sidFault=0;
		assert(gN150BootExercise.start_once()==B_NOT_ALLOWED);
		assert(gN150BootExercise.report(&ledger)==B_OK && n150_valid_outcome(ledger));
		if (sessionChange==ProfileId) {
			assert(rc==B_BAD_DATA && ledger.outcome==N150_BLOCKED && !ledger.submitted);
			assert(!f.commands && !f.entered && !ggttSet && !loads);
		} else {
			assert(ledger.submitted==N150_EXEC_BOTH && loads==1 && ggttClear==7 && panelReturned());
			if (sessionChange==ReturnId)
				assert(rc==B_ERROR && ledger.outcome==N150_FAILED && !ledger.verified);
			else assert(rc==B_OK && ledger.outcome==N150_HARDWARE_PASSED);
		}
		panelClose(false);
		return true;
	}
	if (kind==Joined && !loss && !windows::test) {
		static const char* const expected[]={
			"reason=ready preflight=ready ggtt=ready checked=512 zero=512 occupied=0 unstable=0 unavailable=0 longest=512 metadata=0",
			"reason=ready preflight=ready ggtt=ready checked=512 zero=7 occupied=505 unstable=0 unavailable=0 longest=7 metadata=0",
			"reason=plan_ggtt preflight=ready ggtt=no_context checked=512 zero=0 occupied=512 unstable=0 unavailable=0 longest=0 metadata=0",
			"reason=plan_ggtt preflight=ready ggtt=no_context checked=512 zero=384 occupied=128 unstable=0 unavailable=0 longest=3 metadata=0",
			"reason=discover preflight=ggtt ggtt=pte_unavailable checked=451 zero=450 occupied=0 unstable=0 unavailable=1 longest=450 metadata=0",
			"reason=plan_ggtt preflight=ready ggtt=no_extras checked=512 zero=6 occupied=506 unstable=0 unavailable=0 longest=6 metadata=0",
			"reason=plan_ggtt preflight=ready ggtt=no_context checked=512 zero=0 occupied=512 unstable=0 unavailable=0 longest=0 metadata=512",
			"reason=plan_ggtt preflight=ready ggtt=no_context checked=512 zero=0 occupied=512 unstable=0 unavailable=0 longest=0 metadata=281"
		};
		assert(strstr(preparation,expected[layout93]) && merges==1);
	}
	assert(gN150BootExercise.report(&ledger)==B_OK && gN150BootExercise.start_once()==B_NOT_ALLOWED);
	n150_platform_status_v2 proof{};
	n150_scanout_detail cause{};
	assert(c->diagnosticsV2(&proof)==B_OK && c->scanoutDetail(&cause)==B_OK);
	printf("JOIN %s rc=%d startup=%d teardown=%d outcome=%u job=%u/%u submitted=%u verified=%u cause=%u first=%s phase=%u root=%#lx active=%u gtt=%u/%u LOAD=%u Copy=%u Fill=%u\n",
		scenario,rc,ledger.startup,ledger.teardown,ledger.outcome,ledger.copy,ledger.fill,
		ledger.submitted,ledger.verified,cause.cause,n150_failure_name(proof.firstFailure),
		proof.v1.phase,f.get<uint64_t>(32),f.active,ggttSet,ggttClear,publications,copies,fills);
	if (capture12::scenario) {
		assert(runReport(0)==0);
		return capture12::verify(rc,proof);
	}
	assert(runReport(0)==0);
	if (gt14::test) return gt14::verify(rc,proof);
	if (ctl15::enabled) return ctl15::verify(rc,proof);
	if (ringTest::owner105) {
		using namespace ringTest;
		const bool revoked=transition==RevokeStop || transition==RevokeClock;
		// Inherited faults now stop the first cache park, before discovery.
		if (transition==ResetForeign || transition==ResetCat) {
			assert(!actual->panel->nativeBcs && !f.commands && !f.active && !f.entered);
			assert(!loads && !words && !publications && !ggttSet && !ggttClear && !reg(0x22550));
			assert(!resetRounds && !switchWrites && !ledger.submitted && !ledger.verified);
			assert(ledger.outcome==N150_BLOCKED && proof.firstFailure && f.released);
			assert(!f.dataLive && !f.slLive && !reg(0x130044) && !reg(0xd84));
			assert(transition==ResetForeign ? reg(0x941c)==8 : reg(0x220d0)==4);
			panelClose(false);
			return true;
		}
		const bool capturedBad=transition==ColdInvalid || transition==ColdMismatch;
		const bool switched=transition!=BeforeChange && !revoked && !capturedBad && transition<ResetPending;
		assert(switchWrites==unsigned(switched || transition==ResetBadCursor));
		assert(actual->panel->nativeBcs==(transition!=BeforeChange));
		assert(strstr(scan4Line,owner107
			? "z=0 np=253 p=11523 guard=23 deny=11615 same=0 run=1 free=138 span=5 saved=7 change=0 miss=0 last=0 tail=0 "
			: "z=0 np=247 p=11529 guard=23 deny=11617 same=0 run=1 free=136 span=5 saved=7 change=0 miss=0 last=0 tail=0 "));
		if (owner107) assert(strstr(preparation,"ggtt=leased checked=512 zero=0 occupied=512 "
			"unstable=0 unavailable=0 longest=0 metadata=253"));
		if (transition==CursorLost || transition==CursorAtStop) {
			assert(loads==1 && publications==1 && ggttSet==7 && !ggttClear && !f.released);
			assert(ledger.outcome==N150_QUARANTINED && proof.firstFailure);
			assert(f.dataLive && f.slLive && f.power && !panelReturned());
			panelClose(true);
			return true;
		}
		if (transition>=ResetPending) {
			const bool held=transition>ResetCat;
			const bool once=transition==ResetFirst || (transition>=ResetWakeLost && transition<=ResetWait)
				|| transition==ResetStartLate || transition==ResetRevokeLate || transition==ResetRequestAgain;
			assert(resetRounds==(transition<ResetFirst ? 0u:once ? 1u:2u));
			if (transition==ResetRevokeLate) assert(::trace.revoked && !reg(0x941c));
			if (transition==ResetRequestAgain || transition==ResetRequestFinal)
				assert(reg(0x220d0)==3 && !reg(0x941c));
			assert(!loads && !words && !publications && !ggttSet && !ggttClear && !reg(0x22550));
			assert(!f.commands && !f.active && !ledger.submitted && !ledger.verified && proof.firstFailure);
			assert(ledger.outcome==(held ? N150_QUARANTINED:N150_FAILED));
			assert(f.released!=held && f.dataLive==held && f.slLive==held);
			if (transition==ResetForeign) assert(reg(0x941c)==8);
			panelClose(held);
			return true;
		}
		if (transition>=SeedDeadline) {
			assert(seededFault && !loads && !words && !publications && !ggttSet && !ggttClear);
			assert(!f.commands && !f.active && !ledger.submitted && !ledger.verified && proof.firstFailure);
			assert(ledger.outcome==N150_QUARANTINED && !f.released && f.dataLive && f.slLive);
			panelClose(true);
			return true;
		}
		if (transition>=NoAck) {
			const bool held=switched;
			assert(!f.commands && !f.active && !ggttSet && !loads && !words && !publications);
			assert(!ledger.submitted && !ledger.verified && proof.firstFailure);
			assert(ledger.outcome==(held ? N150_QUARANTINED :
				(revoked || capturedBad) ? N150_FAILED : N150_BLOCKED));
			assert(f.released!=held && panelReturned()!=held && f.power==held);
			assert(f.dataLive==held && f.slLive==held);
			if (capturedBad) {
				assert(!reg(0x2229c) && !reg(0x22098));
				assert(reg(0x223a0)==(transition==ColdInvalid ? 0xf00fu:0x102u));
			} else if (revoked) assert(::trace.revoked && !reg(0x2229c) && !reg(0x22098));
			else assert(held ? (reg(0x2209c)&0x100)!=0 : reg(0x2229c)==8);
			panelClose(held);
			return true;
		}
	}
	if (ringTest::trial!=ringTest::Disabled) {
		if (return12::enabled) return12::verify(rc,proof);
		else if (guard11::sample) guard11::verify(rc,proof);
		else verifyReturn(rc,proof);
		if (guard11::sample || !ringTest::positive()) {
			const bool held=ledger.outcome==N150_QUARANTINED;
			panelClose(held);
			for (auto* info:{&gN150BootExercise.info,&c->info,&actual->info})
				assert(info->ops(B_MODULE_UNINIT)==(held || (info!=&gN150BootExercise.info && actual->panel->nativeBcs) ? B_BUSY:B_OK));
			return true;
		}
	}
	if (loss) {
		printf("TL04_JOIN phase=%u changed=%u merged=%u words=%u loads=%u pending=%u received=%u held=%u\n",
			unsigned(loss),unsigned(changed),merges,words,loads,reg(0x22550),publications,unsigned(!f.released));
		assert(changed && !memcmp(retainedGtt,nativeGtt,sizeof(nativeGtt)));
		assert(merges==1 && !ledger.verified && proof.firstFailure);
		assert(rc==B_BUSY && ledger.outcome==N150_QUARANTINED && ledger.teardown==B_BUSY);
		assert(!f.released && f.dataLive && f.slLive && f.active && f.power && f.display);
		assert(!ledger.startup && proof.cleanupStatus==B_BUSY);
		assert(proof.dmaTransition==N150_DMA_QUARANTINED);
		assert(ledger.submitted==(loss>=LossAtRetirement ? unsigned(N150_EXEC_BOTH):0u));
		assert(words==(loss>=Between ? 4u:0u) && loads==unsigned(loss>=PostLoad));
		assert(publications==unsigned(loss>=LossAtRetirement) && publications+reg(0x22550)==loads);
		assert(copies==publications && fills==publications);
		panelClose(true);
		for (auto* info:{&gN150BootExercise.info,&c->info,&actual->info})
			assert(info->ops(B_MODULE_UNINIT)==B_BUSY);
		return true;
	}
    if (kind==Joined) assert(!memcmp(before93,nativeGtt,sizeof(nativeGtt)));
    if (vaTest::nonzero()) assert(!reg(0x101008));
	if (vaTest::nonzero() && vaTest::path>=vaTest::Alias09) {
        const auto mapped=vaTest::path==vaTest::Late || vaTest::path==vaTest::Neighbour;
        assert(vaTest::views==(mapped ? 2u:vaTest::path==vaTest::Alias09 ? 1u:0u));
        assert(rc==B_NOT_ALLOWED && ledger.outcome==N150_BLOCKED && !ledger.submitted && !ledger.verified);
        assert(!f.commands && !f.active && f.released && !ggttSet && !ggttClear && !loads && !words);
        assert(proof.v1.picture==1 && !proof.cleanupStatus && panelReturned()==mapped);
        panelClose(false);
        return true;
    }
    if (vaTest::drift!=vaTest::Stable) {
		assert(windows::injected && vaTest::views==2 && !vaTest::ro && !windows::live);
		assert(!memcmp(windows::image,windows::initial,sizeof windows::image));
		assert(!words && !loads && !publications && !ggttSet && !ggttClear && !reg(0x22550));
		assert(rc==B_NOT_ALLOWED && ledger.outcome==N150_BLOCKED && !ledger.teardown);
		assert(!ledger.submitted && !ledger.verified && proof.firstFailure==N150_FAIL_APERTURE_UNAVAILABLE);
		assert(strstr(preparation,"reason=stale_grant preflight=ggtt ggtt=ready checked=512 "));
		assert(proof.dmaTransition==N150_DMA_NOT_STARTED && !f.commands && !f.active);
		assert(f.get<uint64_t>(32)==fw && f.released && !f.dataLive && !f.slLive && !f.pictureLive);
		assert(!proof.cleanupStatus && proof.v1.picture==1 && panelReturned());
		panelClose(false); // verify all pixels, RW clone and rotated tile after release
		printf("TL08_DRIFT case=%u returned=1 LOAD=0 PTE=0/0 picture=equal\n",unsigned(vaTest::drift));
		return true;
	}
	if (grantClock::trial) {
		using namespace grantClock;
		const bool sent=trial->views==2;
		assert(deadline && !allocating && !vaTest::ro && vaTest::views==trial->views);
		assert(!windows::live && panelReturned()==trial->issued);
		assert(loads==unsigned(sent) && words==4*loads && publications==loads);
		assert(copies==loads && fills==loads && ggttSet==7*loads && ggttClear==ggttSet);
		assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
		assert(rc==(sent ? B_OK:B_NOT_ALLOWED));
		assert(ledger.outcome==(sent ? N150_HARDWARE_PASSED:N150_BLOCKED));
		assert(ledger.submitted==3*loads && ledger.verified==ledger.submitted && !ledger.teardown);
		assert(proof.dmaTransition==(sent ? N150_DMA_RESTORED:N150_DMA_NOT_STARTED));
		assert(!f.active && f.get<uint64_t>(32)==fw && f.released && !f.dataLive && !f.slLive);
		assert(proof.v1.picture==1 && !proof.cleanupStatus && !reg(0x22550));
		printf("TL08_CLOCK stage=%u views=%u returned=%u LOAD=%u PTE=%u/%u picture=equal\n",
			unsigned(trial->stage),vaTest::views,unsigned(panelReturned()),loads,ggttSet,ggttClear);
		panelClose(false);
		return true;
	}
	if (vaTest::mode==vaTest::Unposted) {
		// Revocation between a store and its first posting read makes
		// authorship uncertain. A later equality cannot authorize erasure.
		assert(windows::injected && !loads && !publications && !ledger.submitted && !ledger.verified);
		assert(ggttSet==3 && !ggttClear && !f.released && f.active && !panelReturned());
		assert(ledger.outcome==N150_QUARANTINED && proof.dmaTransition==N150_DMA_QUARANTINED);
		puts("TL06_REVOKE unconfirmed third write retained, no submission");
		return true;
	}
	if (vaTest::mode==vaTest::Partial) {
		assert(windows::injected && !loads && !publications && !ledger.submitted && !ledger.verified);
		assert(ggttSet==vaTest::stopAt && ggttClear==ggttSet && f.released && !f.active && panelReturned());
		assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
		puts("TL06_REVOKE partial install reversed, no submission");
		return true;
	}
	if (vaTest::mode && kind!=Joined) {
		const bool retained=kind==LostInPair || kind==MidRoot;
		assert(panelReturned()!=retained && bool(windows::live)==retained);
		printf("TL06_RECOVERY kind=%u returned=%u\n",unsigned(kind),unsigned(panelReturned()));
	} else if (vaTest::mode) {
		using namespace vaTest;
		const bool submitted=mode==Good || mode==Dense || mode==Cleanup;
		assert(!ro && publications==unsigned(submitted) && publications==loads);
		assert(copies==loads && fills==loads && ggttSet==loads*7 && ggttClear==ggttSet);
		assert(!f.active && f.get<uint64_t>(32)==fw);
		if (mode==Cleanup) {
			assert(!panelReturned() && !f.released && proof.cleanupStatus!=0 && windows::live);
			puts("TL06_RETAINED cleanup failed, ticket and mapping retained");
			return true;
		}
		assert(!windows::live && panelReturned()==(submitted || mode==Conflict));
		assert(proof.v1.picture==1 && !proof.cleanupStatus && f.released && !f.dataLive);
		if (mode==Conflict) assert(windows::image[windows::selected()][6]==2);
		else assert(!memcmp(windows::initial,windows::image,sizeof windows::image));
		printf("TL06_RESULT views=%u returned=%u loads=%u restored=%u picture=equal\n",
			views,unsigned(panelReturned()),loads,ggttClear);
	} else if (windows::test) verifyWindows(proof);
    if (layout93>=2 || windows::blocked()) {
        const bool drift=windows::test>=windows::Drift0;
        assert(rc==(drift ? B_ERROR:B_NOT_ALLOWED) && ledger.outcome==(drift ? N150_FAILED:N150_BLOCKED));
        const auto status=unsigned(drift ? JobStatus::StageFailed:JobStatus::Blocked);
        assert(!ledger.startup && !ledger.teardown && ledger.copy==status && ledger.fill==status);
        assert(!ledger.submitted && !ledger.verified && !publications && !ggttSet && !ggttClear);
        assert(!f.active && f.released && !f.dataLive && !f.slLive && !f.pictureLive);
        assert(!f.commands && proof.dmaTransition==N150_DMA_NOT_STARTED && proof.cleanupStatus==0);
        assert(proof.firstFailure==N150_FAIL_APERTURE_UNAVAILABLE);
        if (layout93==kLayout95) {
            assert(proof.failureStage==N150_FAIL_STAGE_ACQUIRE_POLICY && proof.nativeStatus==B_NOT_ALLOWED);
            assert(proof.v1.phase==N150_UNPARK && proof.v1.picture==1 && !cause.cause);
            assert(ledger.copyResult==unsigned(Result::BadInput) && ledger.fillResult==unsigned(Result::BadInput));
            assert(timing95==1 && execution95==1 && cleanup95==1);
            assert(guard11::restored());
            assert(!reg(0x22550) && !copies && !fills && f.get<uint64_t>(32)==fw);
        }
        panelClose(false);
        assert(gN150BootExercise.info.ops(B_MODULE_UNINIT)==B_OK);
        assert(c->info.ops(B_MODULE_UNINIT)==B_OK);
        assert(actual->info.ops(B_MODULE_UNINIT)==B_OK);
        return true;
    }
    if (kind>=ProbeDisplay) {
		assert(proof.firstFailure==(kind==ScopeDmar ? N150_FAIL_PLATFORM_RELEASE_FAILED : N150_FAIL_CLEANUP_FAILED));
		assert(deniedRefs==1 && !publications && !ggttSet && !f.active && !ledger.submitted);
		assert(rc==B_BUSY && ledger.outcome==N150_QUARANTINED && ledger.teardown==B_BUSY);
		assert(proof.firstFailure && proof.v1.phase!=N150_COMPLETE && proof.cleanupStatus==B_BUSY);
		assert(gN150BootExercise.info.ops(B_MODULE_UNINIT)==B_BUSY);
		panelClose(false);
		return true;
	}
	if (kind>=DropDisplay) {
		assert(deniedRefs==unsigned(kind!=DropPci));
		assert(rc==B_BUSY && ledger.outcome==N150_QUARANTINED && ledger.teardown==B_BUSY);
		assert(proof.firstFailure && proof.v1.phase!=N150_COMPLETE && proof.cleanupStatus==B_BUSY);
		assert(publications==1 && copies==1 && fills==1 && ledger.submitted==3 && ledger.verified==3);
		assert(!f.active && f.get<uint64_t>(32)==fw && ggttSet==ggttClear);
		assert(f.released==(kind!=DropDisplay));
		assert(gN150BootExercise.info.ops(B_MODULE_UNINIT)==B_BUSY);
		// No ownership left on a failed final module put after release_display.
		// Keep the command owner in quarantine either way.
		panelClose(kind!=DropScope && kind!=DropProfile && kind!=DropProof);
		return true;
	}
	if (rejectCleanup>=0) {
		// Payload disposal (30) is part of poll(). Policy disposal (104)
		// follows a completed poll with independent Copy and Fill verdicts.
		const bool inPoll=rejectCleanup==30;
		const unsigned mask=kind==BadCopy ? 2 : kind==BadFill ? 1 : 3;
		printf("JOIN cleanup id=%d errors=%u mask=%u first=%s cleanup=%d\n",
			rejectCleanup,cleanupErrors,ledger.verified,n150_failure_name(proof.firstFailure),proof.cleanupStatus);
		assert(cleanupErrors && rc==B_BUSY && ledger.outcome==N150_QUARANTINED
			&& !ledger.startup && ledger.teardown && proof.cleanupStatus==B_BUSY);
		assert(publications==1 && copies==1 && fills==1 && !f.released
			&& proof.dmaTransition==N150_DMA_RESTORED && ledger.submitted==N150_EXEC_BOTH);
		assert(ledger.verified==(inPoll ? 0u : mask));
		assert((ledger.copyResult==N150_EXEC_DATA_PASSED)==(kind!=BadCopy));
		assert((ledger.fillResult==N150_EXEC_DATA_PASSED)==(kind!=BadFill));
		if (inPoll) assert(ledger.copy==N150_EXEC_JOB_CLEANUP_PENDING
			&& ledger.fill==N150_EXEC_JOB_CLEANUP_PENDING);
		if (kind==BadCopy || kind==BadFill)
			assert(proof.firstFailure==(inPoll ? N150_FAIL_CLEANUP_FAILED : N150_FAIL_GPU_DATA_MISMATCH));
		panelClose(true);
		assert(gN150BootExercise.info.ops(B_MODULE_UNINIT)==B_BUSY);
		assert(c->info.ops(B_MODULE_UNINIT)==B_BUSY);
		assert(actual->info.ops(B_MODULE_UNINIT)==B_BUSY);
		return true;
	}
	const bool retain=kind==LostInPair || kind==NoCsb || kind==MidRoot || kind==Uncertain;
	const bool alias=kind==PriorAlias || kind==Mirror;
	if (alias || kind==BeforeRoot || kind==MidRoot) {
		assert(!publications && !ggttSet && !f.entered && !ledger.submitted);
		assert(cause.cause==(alias ? 2u:3u));
		if (alias) assert(!proof.v1.picture && !f.commands && ledger.outcome==N150_BLOCKED);
	} else {
		assert(ledger.submitted==(kind==Uncertain?0u:3u) && publications==1 && copies==1 && fills==1 && ggttSet==7);
		const unsigned expected=kind==Joined ? 3:kind==BadCopy ? 2:kind==BadFill ? 1:0;
		assert(ledger.verified==expected && (rc==B_OK)==(kind==Joined));
		if (kind==Joined) assert(proof.v1.phase==N150_COMPLETE && !proof.firstFailure);
		if (kind==LatePixel) assert(cause.cause==5 && proof.v1.picture==2);
		if (kind==FinalLoss || kind==InPair) assert(cause.cause==3 && proof.v1.phase!=N150_COMPLETE);
	}
	if (retain) {
		assert(ledger.outcome==N150_QUARANTINED && !f.released && f.dataLive && f.slLive);
		if (kind!=MidRoot) assert(f.active && !ggttClear);
	} else {
		assert(f.released && !f.active && !f.dataLive && !f.slLive && !f.pictureLive);
		assert(f.get<uint64_t>(32)==fw && ggttSet==ggttClear && reg(0x400c)==0x31);
		assert(reg(0xb024)==0x00170013);
		for (unsigned i=0;i<4;++i) assert(reg(0x4800+i*4)==3);
	}
	panelClose(retain);
	assert(gN150BootExercise.info.ops(B_MODULE_UNINIT)==(retain ? B_BUSY:B_OK));
	assert(c->info.ops(B_MODULE_UNINIT)==(retain || ringTest::legacy() ? B_BUSY:B_OK));
	assert(actual->info.ops(B_MODULE_UNINIT)==(retain || actual->panel->nativeBcs ? B_BUSY:B_OK));
	return true;
}

bool bootOwner(ProviderCase kind)
{
	sLoseRcsStop=false;
	boot=kind;
	display.info.name=RENKU_N150_DISPLAY_OWNER;
	assert(n150_gate::init(0xa0000000,4800*1920));
	assert(n150_gate::mapped(true,9) && n150_gate::mapped(false,17));
	display.screen=[](uint64_t e,n150_screen_op op,bool recovery)->int32_t {
		if (!f.display || e!=71) return N150_GATE_LOST;
		const n150_gate_backing b{1,{{rmrr,kScanoutPages*kGpuPage}},{0xa0000000,256u<<20}};
		switch (op) {
			case N150_SCREEN_TAKE: {
				auto take=[&]{return n150_gate::acquire(1,e,0xa0000000,4800*1920,9,17,&b,&screenToken);};
				if (boot==Writer || boot==BootWriter) {
					n150_gate::Writer writer;
					assert(writer.active()); return take();
				}
				return take();
			}
			case N150_SCREEN_CONFIRM: return n150_gate::confirm(screenToken,&b);
			case N150_SCREEN_AUDIT:
				if (recovery || !display.check_display(e)
					|| n150_gate::check(screenToken,true)!=N150_GATE_OK) return N150_GATE_LOST;
				return n150_gate::check(screenToken,false)==N150_GATE_OK
					? N150_GATE_OK : N150_SCREEN_RECOVERY_ONLY;
			case N150_SCREEN_CHECK: return n150_gate::check(screenToken,recovery);
			case N150_SCREEN_ENTER: return n150_gate::enter(screenToken,recovery);
			case N150_SCREEN_LEAVE: return n150_gate::leave(screenToken,recovery);
			case N150_SCREEN_FINISH: return n150_gate::finish(screenToken);
			case N150_SCREEN_KEEP_PCI: return n150_gate::check(screenToken,false);
		}
		abort();
	};
	display.exclusive=[](uint64_t e){ return !display.screen(e,N150_SCREEN_CHECK,false); };
	exercise.info.name=RENKU_N150_BOOT_EXERCISE;
	exercise.report=[](n150_candidate_result* r)->status_t{ *r=ledger; return B_OK; };
	f.init(PairOk,FourOnly);
	switch (kind) {
		case GrantNoEfi: f.mode=NoEfi; break;
		case GrantInvalidEfi: f.inv.magic=0; break;
		case MissingRoot:
			f.inv.span[0].base+=4096; f.inv.span[0].bytes-=4096; break;
		case RootInRmrr: f.put(32,rmrr); break;
		case UnknownChild: f.prior[1][32]=(fw+sizeof(f.prior))|1; break;
		case ForeignSlot: f.prior[0][2]=(fw+4096)|1; break;
		case OldWalk: f.prior[1][33]=0x201; break;
		case LargeLeaf: f.prior[2][0]=(fw+3*4096)|0x83; break;
		default: break;
	}
	if (kind==VmRoot) f.vmPages[0].state=PAGE_STATE_WIRED;
	if (kind==InteriorRmrr) f.mode=InteriorVm;
	for (auto b:{0x2000,0x22000,0x1c0000,0x1d0000,0x1c8000}) reg(b+0x9c)=0x200;
	// These low-level provider tests bypass joined(), which supplies the
	// cold BCS image for real profile tests. Start from idle execlists and
	// an empty queue so each test reaches its intended VT-d boundary.
	if (kind==Cold || kind==LostPark || kind==ChangedPicture || kind==Gap
		|| kind==ProviderLegacy || kind==ProviderNoQueue) {
		reg(0x22234)=kind==ProviderNoQueue ? 0:1;
		reg(0x2229c)=kind==ProviderLegacy ? 0:8;
	}
	reg(0x913c)=1; reg(0x9140)=vaTest::mode && vaTest::target!=83 ? 4:0;
	reg(0x130044)=reg(0xd84)=1; reg(0xc000)=kind==GuC ? 0:1;
	auto* c=reinterpret_cast<n150_platform_contract_info*>(modules[0]);
	assert(!strcmp(c->info.name,RENKU_N150_PLATFORM_CONTRACT) && c->info.ops(B_MODULE_INIT)==B_OK);
	if (isExercise()) {
		reg(0xd84)=reg(0x130044)=0;
		legacyTraceFormat=!vaTest::mode;
		assert(gN150VendorProfile.info.ops(B_MODULE_INIT)==B_OK);
		assert(gN150BootExercise.info.ops(B_MODULE_INIT)==B_OK);
		if (kind>=Joined) return joined(c,kind);
		reg(0x400c)=trace.last[3]=0x31;
		const auto rc=gN150BootExercise.start_once();
		assert(rc!=B_OK && gN150BootExercise.report(&ledger)==B_OK);
		assert(gN150BootExercise.start_once()==B_NOT_ALLOWED);
		n150_platform_status_v2 proof{};
		assert(c->diagnosticsV2(&proof)==B_OK);
		printf("boot exercise case=%u start=%d teardown=%d rc=%d outcome=%u reason=%s takes=%u released=%u\n",
			unsigned(kind),ledger.startup,ledger.teardown,rc,ledger.outcome,
			n150_failure_name(proof.firstFailure),takes,unsigned(f.released));
		fflush(stdout);
		assert(!ledger.submitted && !ledger.verified && !f.commands && !f.entered && takes==(kind==BootCompare ? 2u:kind==BootWriter ? 0u:1u));
		if (kind==BootPrior || kind==BootResume) {
			assert(!f.released && ledger.outcome==N150_QUARANTINED);
			assert(proof.firstFailure==(kind==BootPrior?N150_FAIL_TREE_CHANGED:N150_FAIL_CLEANUP_FAILED));
			return runReport(0)==0;
		}
		if (kind==BootPolicyStop) {
			const auto* w=trace.writes[1];
			printf("TL-POLICY revoked_at_STOP=%u open=%d writes=%u seen_after_revoke=%u after_close=%#x released=%u\n",
				trace.revoked,ledger.startup,w[0]+w[1]+w[2],unsigned(reg(0x400c)!=0x31),reg(0x400c),f.released);
			assert(trace.revoked && !w[0] && !w[1] && !w[2] && reg(0x400c)==0x31);
			return proof.firstFailure==N150_FAIL_ROUTE_LEASE_LOST && f.released && runReport(0)==0;
		}
		assert(proof.v1.picture==(kind==BootWriter?0u:2u) && proof.v1.phase!=N150_COMPLETE);
		if (kind==BootRefuse) {
			for (int i=3;i<=8;++i) {
				const int invalid=runReport(i);
				printf("TL-REPORT mutation=%d cli_rc=%d\n",i,invalid);
				assert(invalid==2);
			}
		}
		assert(ledger.outcome==(kind==BootCleanup ? N150_QUARANTINED : N150_BLOCKED));
		assert(f.released==(kind!=BootCleanup) && f.display==!f.released);
		assert(ledger.startup==(kind==BootCleanup ? B_BUSY : kind==BootCompare ? B_BAD_DATA:B_NOT_ALLOWED));
		return proof.firstFailure==N150_FAIL_SCANOUT_REVALIDATION && runReport(0)==0
			&& runReport(1)==2 && runReport(2)==2;
	}
	Qualified46d4 p{};
	const auto got=c->describe(&p);
	if (kind==Installed) return got!=B_OK && !f.display && !f.commands;
	assert(got==B_OK && valid46d4(p) && !f.display);
	NativeTranslatedHandoff callbacks{};
	assert(c->translation(&callbacks)==B_OK && callbacks.complete());
	const NativeVtdRetention held{c,
		[](void* v,uint64_t e,const DmarLayout&,const NativeScanoutInfo& scan) {
			auto* api=static_cast<n150_platform_contract_info*>(v);
			Qualified46d4 profile{0x46d4,0x1e50,0x8039,0,0,engineLayout(scan),
				scan.bar0,scan.bar2,scan.ecam,{(256-2)*1024*1024,2u<<20},{unit,shared}};
			f.power=api->retain(e,&profile)==B_OK; return f.power;
		},[](void* v,uint64_t e){return static_cast<n150_platform_contract_info*>(v)->check(e);},
		[](void* v,uint64_t e){
			f.released=static_cast<n150_platform_contract_info*>(v)->release(e)==B_OK;
			f.power=!f.released; return f.released;
		}};
	NativeIdentityBackend scope(held);
	NativeTranslatedDma native(scope,callbacks);
	const auto session=dmaSession(native);
	if (isPolicy()) {
		reg(0xd84)=reg(0x130044)=0;
		auto live=[](void*,uint64_t e){ return e==71 && f.display && f.power; };
		NativePowerOwner power{callbacks.cookie,[](void*,uint64_t e,DmaRange) {
			reg(0xd84)=reg(0xa278)&1;
			reg(0x130044)=reg(0xa188)&1;
			return e==71 && f.display && f.power;
		}};
		NativeCopySession copy(session,power,{nullptr,live,live},{},{});
		ledger.version=RENKU_N150_BOOT_RESULT_VERSION; ledger.size=sizeof ledger;
		ledger.startup=copy.start(p.bar0,p.ggttAllowed,{0x46d4,0,true});
		assert(ledger.startup!=B_OK && !f.commands && !f.entered && takes);
		ledger.teardown=copy.stop();
		assert(copy.stop()==ledger.teardown);
		ledger.copy=ledger.fill=uint32_t(JobStatus::Blocked);
		ledger.copyResult=ledger.fillResult=uint32_t(Result::BadInput);
		ledger.elapsedUs=100;
		ledger.outcome=n150_finish_outcome(ledger,ledger.startup==B_NOT_ALLOWED
			|| ledger.startup==B_BAD_DATA,ledger.teardown!=B_OK);
		assert((kind==PolicyCleanup)==(ledger.teardown!=B_OK));
		assert((kind==PolicyCleanup)==copy.resident());
		assert(f.released==(kind!=PolicyCleanup));
		n150_platform_status_v2 details{};
		assert(c->diagnosticsV2(&details)==B_OK);
		printf("session refusal case=%u start=%d teardown=%d reason=%s released=%d\n",
			unsigned(kind),ledger.startup,ledger.teardown,n150_failure_name(details.firstFailure),int(f.released));
		const int rc=runReport(false);
		assert(ledger.startup==(kind==PolicyCleanup ? B_BUSY : kind==PolicyCompare ? B_BAD_DATA:B_NOT_ALLOWED));
		return details.firstFailure==N150_FAIL_SCANOUT_REVALIDATION && rc==0
			&& runReport(true)==2;
	}
	if (kind==GrantNoEfi || kind==GrantInvalidEfi) {
		const DmaLeaseResult result=session.acquire();
		n150_platform_status_v2 detail{};
		assert(c->diagnosticsV2(&detail)==B_OK && n150_valid_platform_status_v2(detail));
		const uint32_t expected=kind==GrantNoEfi
			? N150_FAIL_EFI_MISSING : N150_FAIL_EFI_INVALID;
		const int32_t expectedStatus=kind==GrantNoEfi
			? static_cast<int32_t>(B_ENTRY_NOT_FOUND) : static_cast<int32_t>(B_BAD_DATA);
		const bool ok=result==DmaLeaseResult::Stale
			&& detail.v1.phase==N150_EFI && detail.failureStage==N150_FAIL_STAGE_ACQUIRE_GRANT
			&& detail.firstFailure==expected && detail.nativeStatus==expectedStatus
			&& detail.cleanupStatus==B_OK && detail.dmaTransition==N150_DMA_NOT_STARTED
			&& detail.gpuSubmission==N150_GPU_NONE && detail.verification==N150_VERIFY_NOT_RUN
			&& f.released && !f.display && !f.power && !f.commands && !f.entered;
		printf("%s grant fixture %s first_failure=%s cleanup=%s\\n",
			ok?"PASS":"FAIL",kind==GrantNoEfi?"missing EFI":"invalid EFI",
			n150_failure_name(detail.firstFailure),detail.cleanupStatus==0?"OK":"RETAINED");
		return ok;
	}
	if (kind>=MissingRoot && kind<=InteriorRmrr) {
		const DmaLeaseResult result=session.acquire();
		n150_platform_status_v2 detail{};
		const status_t diagStatus=c->diagnosticsV2(&detail);
		const bool validDetails=diagStatus==B_OK && n150_valid_platform_status_v2(detail);
		if (!validDetails) {
			printf("INVALID v2 provider=%u status=%d version=%u size=%u stage=%u failure=%u "
				"native=%d cleanup=%d dma=%u gpu=%u verification=%u outcome=%u "
				"reserved=%u reserved2=%u\\n",
				unsigned(kind),int(diagStatus),detail.version,detail.size,detail.failureStage,
				detail.firstFailure,int(detail.nativeStatus),int(detail.cleanupStatus),
				detail.dmaTransition,detail.gpuSubmission,detail.verification,detail.outcome,
				detail.reserved,detail.reserved2);
			std::fflush(stdout);
			return false;
		}
		const uint32_t expectedFailure[]={
			N150_FAIL_PRIOR_ROOT_NOT_IN_EFI,N150_FAIL_PRIOR_ROOT_OVERLAP,
			N150_FAIL_TABLE_NOT_IN_INVENTORY,N150_FAIL_ROOT_FOREIGN_ENTRY,
			N150_FAIL_OLD_AW_UNSUPPORTED,N150_FAIL_WALK_ENTRY_INVALID,
			N150_FAIL_TREE_CHANGED,N150_FAIL_TABLE_MAP_FAILED,N150_FAIL_TABLE_MAP_NULL,
			N150_FAIL_TABLE_ROUTE_LOST,N150_FAIL_TABLE_VM_OWNED,N150_FAIL_TABLE_UNMAP_FAILED,
			N150_FAIL_TABLE_VM_OWNED
		};
		const uint32_t expectedStage[]={
			N150_FAIL_STAGE_PRIOR_COVERAGE,N150_FAIL_STAGE_PRIOR_COVERAGE,
			N150_FAIL_STAGE_PRIOR_TABLE_READ,N150_FAIL_STAGE_PRIOR_TREE_DECODE,
			N150_FAIL_STAGE_PRIOR_TREE_DECODE,N150_FAIL_STAGE_PRIOR_TREE_DECODE,
			N150_FAIL_STAGE_PRIOR_TREE_RECHECK,N150_FAIL_STAGE_PRIOR_TABLE_READ,
			N150_FAIL_STAGE_PRIOR_TABLE_READ,N150_FAIL_STAGE_PRIOR_TABLE_READ,
			N150_FAIL_STAGE_PRIOR_RESERVATION,N150_FAIL_STAGE_PRIOR_TABLE_READ,
			N150_FAIL_STAGE_ACQUIRE_POLICY
		};
		const unsigned index=unsigned(kind)-unsigned(MissingRoot);
		const bool unmapFailure=kind==UnmapFail;
		const bool routeLost=kind==RouteLost;
		const bool cleanupPending=unmapFailure || routeLost;
		const bool resultState=cleanupPending ? result==DmaLeaseResult::CleanupPending
			: result==DmaLeaseResult::Stale;
		const bool cleanupOk=unmapFailure ? detail.cleanupStatus==B_BUSY
			&& !f.released && f.display && f.power && f.oldViews && f.registerViews
			: routeLost ? detail.cleanupStatus==B_BUSY && !f.released && f.display && f.power
				&& !f.oldViews && f.registerViews==3
			: detail.cleanupStatus==B_OK && f.released && !f.display && !f.power
				&& !f.oldViews && !f.registerViews;
		const bool phaseOk=index==12
			? detail.v1.phase==N150_DRHD && !detail.v1.formatKnown && detail.v1.selectedAw==0
			: detail.v1.phase==N150_PRIOR && !detail.v1.formatKnown
				&& detail.v1.selectedAw==2;
		const bool failureOk=detail.firstFailure==expectedFailure[index]
			&& detail.failureStage==expectedStage[index] && detail.nativeStatus!=0;
		const bool publicationOk=detail.gpuSubmission==N150_GPU_NONE
			&& detail.dmaTransition==(routeLost ? N150_DMA_QUARANTINED : N150_DMA_NOT_STARTED);
		const bool resourcesOk=!f.commands && !f.entered && !f.dataLive && !f.slLive;
		const bool ok=resultState && cleanupOk && phaseOk && failureOk && publicationOk && resourcesOk;
		printf("%s prior fixture %u first_failure=%s expected=%s failure_stage=%s expected_stage=%s "
			"result=%s cleanup=%d retained=%u display=%u power=%u old_views=%u register_views=%u "
			"phase=%u format_known=%u selected_aw=%u phase_ok=%u failure_ok=%u publication_ok=%u resources_ok=%u\\n",
			ok?"PASS":"FAIL",index,n150_failure_name(detail.firstFailure),
			n150_failure_name(expectedFailure[index]),n150_failure_stage_name(detail.failureStage),
			n150_failure_stage_name(expectedStage[index]),
			result==DmaLeaseResult::CleanupPending?"CLEANUP_PENDING":
				result==DmaLeaseResult::Stale?"STALE":"OTHER",
			int(detail.cleanupStatus),!f.released,unsigned(f.display),unsigned(f.power),
			f.oldViews,f.registerViews,detail.v1.phase,detail.v1.formatKnown,detail.v1.selectedAw,
			unsigned(phaseOk),unsigned(failureOk),unsigned(publicationOk),unsigned(resourcesOk));
		std::fflush(stdout);
		return ok;
	}
	if (kind==Writer)
		return session.acquire()==DmaLeaseResult::Stale && !takes && !f.display && f.released;
	assert(session.acquire()==DmaLeaseResult::Ready);
	if (kind==LeaseLoss) {
		assert(session.cacheQuiesce() && session.cacheQuiesced());
		n150_gate::emergency();
		const bool quiesced=session.cacheQuiesced();
		const int status=callbacks.workStatus(nullptr,71);
		printf("TL-LEASE cache_quiesced=%u work_status=%d\n",quiesced,status);
		assert(!quiesced && status==B_NOT_ALLOWED && !session.enter(71,false));
		return session.cacheResume() && session.release() && f.released;
	}
	va=kVaLimit-(2u<<20);
	if (kind==FirstCompare || kind==NextCapture || kind==PictureDelete
		|| kind==PictureNull) {
		const bool parked=session.cacheQuiesce();
		const bool resumed=session.cacheResume();
		n150_platform_status_v2 before{};
		assert(c->diagnosticsV2(&before)==B_OK);
		printf("cycle case=%u park=%d resume=%d takes=%u compares=%u retained=%d picture=%u\n",
			unsigned(kind),parked,resumed,takes,compares,f.pictureLive,before.v1.picture);
		fflush(stdout);
		if (kind==PictureNull)
			return !parked && resumed && !compares && session.release() && !f.pictureLive;
		if (kind==PictureDelete) return parked && resumed && !session.release() && f.pictureLive
			&& f.display && f.power && removals==1;
		assert(parked && resumed);
		injectFailure=true;
		const unsigned previous=compares;
		if (kind==FirstCompare) {
			assert(!session.cacheQuiesce());
			assert(session.enter(71,true));
		}
		const bool again=session.cacheQuiesce();
		const bool closed=session.cacheResume();
		if (kind==FirstCompare) assert(session.leave(71,true));
		n150_platform_status_v2 after{};
		assert(c->diagnosticsV2(&after)==B_OK);
		printf("repeat case=%u park=%d resume=%d takes=%u compares=%u picture=%u first=%s\n",
			unsigned(kind),again,closed,takes,compares,after.v1.picture,n150_failure_name(after.firstFailure));
		fflush(stdout);

		return closed && (kind==FirstCompare ? again : !again)
			&& (kind!=NextCapture || compares==previous)
			&& after.v1.picture==2 && after.firstFailure==N150_FAIL_SCANOUT_REVALIDATION
			&& !session.mapping.hold(session.mapping.cookie) && session.release();
	}
	if (kind==ProviderLegacy || kind==ProviderNoQueue) {
		PinnedCopyMemory mem;
		const auto rc=allocatePinnedCopy(mem,session.mapping,0,session.policy(71),true);
		n150_platform_status_v2 proof{};
		assert(c->diagnosticsV2(&proof)==B_OK && n150_valid_platform_status_v2(proof));
		return rc!=B_OK && !f.active && !f.entered && !f.commands && !f.dataLive && !f.slLive
			&& !publications && !ggttSet && !callbacks.original->epoch
			&& callbacks.original->fault==10*BcsOriginal::Capture+BcsOriginal::Engine
			&& proof.firstFailure==N150_FAIL_ENGINE_PARK_REJECTED
			&& proof.dmaTransition==N150_DMA_NOT_STARTED && proof.gpuSubmission==N150_GPU_NONE
			&& reg(0x2209c)==0x200 && reg(0x22234)==(kind==ProviderNoQueue ? 0u:1u)
			&& reg(0x2229c)==(kind==ProviderLegacy ? 0u:8u)
			&& session.release() && f.released && !f.power && !f.display;
	}
	if (kind==GuC || kind==WakeTimeout || kind==LostPark || kind==NoWriter) {
		PinnedCopyMemory mem;
		if (kind==NoWriter) gKernelShutdown=true;
		const auto rc=allocatePinnedCopy(mem,session.mapping,0,session.policy(71),true);
		if (kind==GuC) return rc!=B_OK && !f.commands && session.release();
		if (kind==NoWriter) return rc!=B_OK && !f.commands && !session.release();
		if (kind==WakeTimeout) return rc==B_BUSY && !f.commands && !session.release() && f.dataLive;
		assert(rc==B_OK && f.active);
		// Simulate RCS accepting the idle precondition but never acknowledging
		// the STOP request during the second park before VT-d predecessor restore.
		sLoseRcsStop=true;
		const auto released=releaseUnpublishedCopy(mem);
		return released==B_BUSY && f.active && f.slLive && f.dataLive
			&& f.pictureLive && f.display && f.power && !f.released;
	}
	if (kind==ChangedPicture) {
		PinnedCopyMemory mem;
		const auto rc=allocatePinnedCopy(mem,session.mapping,0,session.policy(71),true);
		n150_platform_status_v2 proof{};
		assert(c->diagnosticsV2(&proof)==B_OK);
		return rc!=B_OK && !f.active && f.entered && !f.dataLive && !f.slLive
			&& proof.v1.picture==2 && proof.v1.restored && proof.v1.parked
			&& proof.firstFailure==N150_FAIL_SCANOUT_REVALIDATION && session.release();
	}
	if (!runPair(session,PairOk)) return false;
	if (callbacks.original->epoch!=71 || callbacks.original->fault
		|| callbacks.original->graphics!=8 || callbacks.original->status!=1
		|| reg(0x2229c)!=8 || reg(0x22234)!=1 || reg(0x2209c)!=0x200) return false;
	n150_platform_status detail{};
	assert(c->diagnostics(&detail)==B_OK);
	if (kind==Gap) {
		printf("gap mutation: takes=%u compares=%u picture=%u restored=%u released=%u\n",
			takes,compares,detail.picture,detail.restored,unsigned(f.released)); fflush(stdout);
		return detail.picture==2 && detail.phase!=N150_COMPLETE && detail.restored && f.released;
	}
	return detail.cap==cap4 && detail.ecap==ecap4 && detail.formatKnown && detail.priorAw==2
		&& detail.selectedAw==2 && detail.parked && detail.restored && detail.engines==31
		&& detail.picture==(kind==ChangedPicture ? 2u:1u)
		&& (detail.phase==N150_COMPLETE)==(kind!=ChangedPicture)
		&& reg(0x209c)==0x200 && !reg(0xd50) && !reg(0xd58) && !reg(0xd70);
}
namespace root_checks {
static unsigned depth=0,modeIndex=0,observed=0,lastDma=0;
static bool revoked=false;
static uint64_t before[8]{};
static unsigned forwardRoots=0,reverseRoots=0;
static bool enterGuard(void*,uint64_t epoch,bool recovery) {
    if(epoch!=71 || !f.power || !f.display || (revoked && !recovery)) return false;
    assert(depth<8);
    before[depth]=f.get<uint64_t>(32);
    ++depth;
    return true;
}
static bool leaveGuard(void*,uint64_t epoch,bool recovery) {
    assert(epoch==71 && depth);
    --depth;
    // Compare at the inner store pin, not at the enclosing transition or
    // release. GCMD's command count does not include RTADDR.
    if (depth==(recovery ? 2u:1u) && before[depth]!=f.get<uint64_t>(32)) {
        if (recovery) ++reverseRoots;
        else ++forwardRoots;
    }
    if (modeIndex==2 && !recovery && f.get<uint64_t>(32)!=fw) revoked=true;
    if (modeIndex==3 && !recovery && f.active) revoked=true;
    if (modeIndex==4 && recovery && f.active && !depth) revoked=true;
    return f.power && f.display && (!revoked || recovery);
}
static void onTransition(void*,uint64_t,uint32_t state) {
    if (state==N150_DMA_ATTEMPTED) {
        ++observed;
        if (modeIndex==1) revoked=true;
    }
    lastDma=state;
}
static int32_t work(void*,uint64_t epoch) {
    return revoked || epoch!=71 ? B_NOT_ALLOWED:B_OK;
}
static unsigned confirmations=0;
static bool confirm(void*,uint64_t epoch,const NativeScanoutInfo& scan) {
    assert(epoch==71 && f.power && f.display && !(f.get<uint32_t>(28)&tes) && !f.priorRootReads);
    assert(scan.backing.pages==2250 && scan.backing.runs==1
        && scan.backing.physical[0].start==rmrr && scan.backing.physical[0].bytes==9216000);
    ++confirmations;
    if (modeIndex==6) f.put(28,rtps|tes);
    return modeIndex!=5;
}
static auto priorReserve=handoff.reserved;
static unsigned rechecks=0,unexpectedPolicy=0;
static bool reserve(void* cookie,uint64_t epoch,DmaRange range,uint32_t stage) {
    if (stage==N150_FAIL_STAGE_ACQUIRE_POLICY && (f.get<uint32_t>(28)&tes)) ++unexpectedPolicy;
    if (stage==N150_FAIL_STAGE_PRIOR_TREE_RECHECK) {
        ++rechecks;
        if (modeIndex==7) return false;
    }
    return priorReserve(cookie,epoch,range,stage);
}
static void revokeTest(unsigned phase) {
    boot=Other;
    handoff.enter=enterGuard;
    handoff.leave=leaveGuard;
    handoff.confirm=confirm;
    modeIndex=phase;
    f.init(Normal,FourOnly);
    NativeIdentityBackend scope(retention);
    if (phase==8) f.put(28,rtps|tes);
    handoff.dmaState=onTransition;
    handoff.reserved=reserve;
    handoff.workStatus=work;
    NativeTranslatedDma native(scope,handoff);
    const auto session=dmaSession(native);
    const auto acquired=session.acquire();
    if (phase==8) {
        assert(acquired==DmaLeaseResult::Stale && !confirmations && !unexpectedPolicy);
        assert(!f.commands && !f.priorRootReads && f.released && !f.power && !f.display);
        printf("TES-on phase %u before-policy=%u confirm=%u commands=%u\n",phase,unexpectedPolicy,confirmations,f.commands);
        return;
    }
    assert(confirmations==1 && !unexpectedPolicy);
    if (phase==7) {
        assert(acquired==DmaLeaseResult::Stale && rechecks==1 && !f.commands && !f.entered);
        assert(f.released && !f.display && !f.power && session.nativeStatus()==B_NOT_ALLOWED);
        printf("recheck phase %u rechecks=%u commands=%u\n",phase,rechecks,f.commands);
        return;
    }
    if (phase==5 || phase==6) {
        assert(!f.commands && !f.entered && !f.priorRootReads && !f.slLive && !f.dataLive);
        assert(session.nativeStatus()==B_NOT_ALLOWED && !observed && !depth);
        if (phase==5) {
            assert(acquired==DmaLeaseResult::Stale && f.released && !f.power && !f.display);
            assert(session.release());
        } else {
            assert(acquired==DmaLeaseResult::CleanupPending && !f.released && f.power && f.display);
            assert(!session.release());
        }
        printf("confirm phase %u acquired %u commands %u priorReads %u retained %u\n",
            phase,unsigned(acquired),f.commands,f.priorRootReads,unsigned(f.power));
        return;
    }
    assert(acquired==DmaLeaseResult::Ready);
    PinnedCopyMemory mem;
    const auto rc=allocatePinnedCopy(mem,session.mapping,0,session.policy(71),true);
    printf("revoke phase %u observed %u state %u commands %u active %u retained %u rc %d\n", phase, observed,lastDma,f.commands,unsigned(f.active),unsigned(f.slLive),rc);
    printf("RTADDR forward=%u reverse=%u\n",forwardRoots,reverseRoots);
    assert(forwardRoots==unsigned(phase>1) && reverseRoots==unsigned(phase>2));
    assert(revoked && !depth && observed==1 && session.nativeStatus()==B_NOT_ALLOWED);
    assert(!session.mapping.hold(session.mapping.cookie));
    if (phase==1) {
        assert(rc!=B_OK && !f.commands && f.get<uint64_t>(32)==fw && lastDma==N150_DMA_NOT_STARTED && session.release());
    } else if(phase==2) {
        assert(rc==B_BUSY && !f.commands && f.get<uint64_t>(32)!=fw && lastDma==N150_DMA_QUARANTINED);
        assert(f.dataLive && f.slLive && !session.release() && f.display && f.power);
    } else {
        assert(rc!=B_OK && f.commands==10 && !f.active && f.get<uint64_t>(32)==fw && lastDma==N150_DMA_RESTORED);
        assert(session.enter(71,true) && session.cacheQuiesce() && session.cacheQuiesced());
        assert(session.cacheResume() && session.leave(71,true));
        assert(session.release() && f.released && !f.display && !f.power);
    }
}
}
static void runReturnTrials()
{
	using namespace ringTest;
	const auto run=[](vaTest::Mode09 route,Case test,vaTest::Layout layout,
		unsigned target,unsigned partial) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			printf("TL10_BEGIN route=%u case=%d layout=%u window=%u partial=%u\n",
				unsigned(route),int(test),unsigned(layout),target,partial);
			vaTest::target=target;
			vaTest::path=route;
			vaTest::layout=layout;
			vaTest::stopAt=partial;
			vaTest::mode=partial ? vaTest::Partial:vaTest::Good;
			windows::test=windows::First;
			trial=test;
			_exit(bootOwner(Joined)?0:1);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
	};
	// Put the failing historical CTL=1 case first for the negative control.
	for (auto route:{vaTest::Inherited,vaTest::Mixed}) {
		for (auto test:{Valid,Cleared,OriginalModel,InitialStop,LegacyCleared})
			run(route,test,vaTest::Default,16,0);
	}
	puts("PASS TL10 10 returns at CTL=1/0, original model, initial STOP and both LegacyCleared layouts");
	for (int i=AtEntry;i<=FillDrift;++i)
		run(vaTest::Inherited,Case(i),vaTest::Default,16,0);
	printf("PASS TL10 %d refusals and LegacyValid retirement, ownership, CSB, MMIO, clock, STOP and IOTLB\n",FillDrift-AtEntry);
	for (auto layout:{vaTest::Sparse,vaTest::Edge,vaTest::Repeated})
		for (unsigned id:{8u,16u,83u,126u})
			for (unsigned stop=0;stop<8;++stop)
				run(vaTest::Inherited,stop ? Disabled:Valid,layout,id,stop);
	puts("PASS TL10 96 placements, 12 returns with CTL=1 and 84 partial rollbacks without publication");
}
int main()
{
	setvbuf(stdout,nullptr,_IONBF,0);
	if (getenv("TL15_CTL")) return ctl15::run();
	if (getenv("TL13_OWNER105")) {
		using namespace ringTest;
		unsigned count=0;
		const auto one=[&](Case mode,SwitchTest state,const guard11::Sample* inject,unsigned step) {
			const auto child=fork();
			assert(child>=0);
			if (!child) {
				vaTest::target=30;
				vaTest::mode=vaTest::Good;
				vaTest::path=vaTest::Inherited;
				owner105=true;
				trial=mode;
				transition=state;
				guard11::sample=inject;
				guard11::target=step;
				windows::test=windows::First;
				printf("TL13_CASE case=%u state=%u injection=%s word=%u\n",
					unsigned(mode),unsigned(state),inject ? inject->name:"none",step);
				const auto kind=gt14::test==gt14::Copy ? BadCopy:gt14::test==gt14::Fill ? BadFill:Joined;
				_exit(bootOwner(kind)?0:1);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
			++count;
		};
		if (getenv("TL14_GT")) {
			owner107=true;
			entryCursor=0x7007;
			for (unsigned i=1;i<gt14::Count;++i) {
				gt14::test=gt14::Case(i);
				one(LegacyValid,SwitchNormal,gt14::test==gt14::Cancel ? &return12::cancel:nullptr,4);
			}
			assert(count==23);
			printf("PASS TL14 GT %u Linux model sessions, no target execution\n",count);
			return 0;
		}
		if (getenv("TL14_OWNER107")) {
			// #107 defines the low 16 bits and the observed aggregate
			// inventory. Addresses, SQ contents and acknowledgements
			// are model inputs. No example is a physical result.
			owner107=true;
			for (auto cursor:{0x7007u,0x0007u,0x0707u}) {
				entryCursor=cursor;
				for (auto mode:{LegacyValid,LegacyCleared,InitialStop,InitialStopCleared})
					one(mode,SwitchNormal,nullptr,0);
			}
			entryCursor=0x7007;
			for (auto state:{NoAck,StatusDrift,RingDrift,BindingDrift,RevokeStop,
					MaskLost,CursorLost,CursorAtStop,RevokeClock,ColdInvalid,ColdMismatch})
				one(LegacyValid,state,nullptr,0);
			for (auto mode:{MissingCsb,OtherTag,NoNewQueue,CsbDrift,CopyDrift,FillDrift})
				one(mode,SwitchNormal,nullptr,0);
			for (unsigned i=0;i<5;++i) {
				one(LegacyValid,SwitchNormal,&return12::cancel,i);
				one(LegacyValid,SwitchNormal,&return12::lost,i);
			}
			for (auto state:{SeedDeadline,SeedRevoke,SeedGuc,SeedMode,SeedStop,SeedHws,
					SeedCursor,SeedMask,SeedEq,SeedSq})
				one(LegacyValid,state,nullptr,0);
			for (auto state:{ResetPending,ResetForeign,ResetCat,ResetPrefetch,ResetReady,ResetFirst,
					ResetSecond,ResetCancel,ResetStop,ResetMoved,ResetWakeLost,ResetGucLost,ResetPeerLost,
					ResetCtlLost,ResetCatLate,ResetBadSq,ResetForeignLate,ResetRingLate,
					ResetWait,ResetWakeAfter,ResetBadCursor,ResetStartLate,ResetRevokeLate,
					ResetRequestAgain,ResetRequestFinal,ResetLateHws})
				one(LegacyValid,state,nullptr,0);
			assert(count==75);
			printf("PASS TL14 %u owner107 and control sessions\n",count);
			return 0;
		}
		if (getenv("TL13_WAIT")) {
			const guard11::Sample checks[]={{"late_wait",guard11::LateWait},
				{"late_owner",guard11::LateOwner},{"late_sq",guard11::LateSq},
				{"late_pte",guard11::LatePte},{"late_stop",guard11::LateStop},
				{"late_neighbour",guard11::LatePte,511},
				{"late_wake",guard11::LateWake},{"late_tes",guard11::LateTes},
				{"preempt",guard11::Semaphore}};
			for (const auto& test:checks) for (unsigned step=0;step<5;++step)
				one(LegacyValid,SwitchNormal,&test,step);
			return 0;
		}
		if (getenv("TL13_COLD")) {
			for (auto state:{ColdInvalid,ColdMismatch,NoAck,SwitchNormal,EqReset})
				one(LegacyValid,state,nullptr,0);
			return 0;
		}
		if (getenv("TL13_CLOCK")) {
			one(LegacyValid,RevokeClock,nullptr,0);
			puts("PASS TL13 clock revocation before HWSTAM and GFX_MODE, no work");
			one(LegacyValid,EqTimeout,nullptr,0);
			puts("PASS TL13 EQ stayed pending, no LOAD or release");
			return 0;
		}
		for (auto mode:{LegacyValid,LegacyCleared,InitialStop,InitialStopCleared}) {
			one(mode,SwitchNormal,nullptr,0);
			one(mode,EqReset,nullptr,0);
		}
		for (auto state:{RevokeStop,BeforeChange,NoAck,StatusDrift,RingDrift,BindingDrift,
			MaskLost,CursorLost,CursorAtStop})
			one(LegacyValid,state,nullptr,0);
		for (auto mode:{LegacyValid,InitialStop}) for (unsigned i=0;i<5;++i) {
			one(mode,SwitchNormal,&return12::cancel,i);
			one(mode,SwitchNormal,&return12::lost,i);
		}
		for (auto mode:{ForeignStart,WrongSize,Pending,MissingCsb,CsbDrift,CopyDrift,FillDrift})
			one(mode,SwitchNormal,nullptr,0);
		printf("PASS TL13 %u owner105 synthetic inventory + cold Execlists sessions\n",count);
		return 0;
	}
	if (getenv("TL12_CAPTURE")) {
		capture12::run();
		return 0;
	}
	if (getenv("TL12_RETURN")) {
		return12::run();
		return 0;
	}
	if (getenv("TL11_SUBMIT")) {
		guard11::run();
		return 0;
	}
	if (getenv("TL10_RETURN")) {
		runReturnTrials();
		return 0;
	}
	if (getenv("TL09_COLD")) {
        using namespace vaTest;
        for (auto route:{Inherited,Mixed,Alias09,NoTransfer,Foreign,Late,Neighbour}) {
            for (unsigned stop=0;stop<=(route==Inherited ? 7u:route==Late ? 6u:0u);++stop) {
                const auto child=fork();
                assert(child>=0);
                if (!child) {
                    printf("TL09_CASE %u %u\n",unsigned(route),stop);
                    target=16; path=route; stopAt=stop;
                    mode=route==Inherited && stop ? Partial:Good;
                    windows::test=windows::First;
                    _exit(bootOwner(Joined)?0:1);
                }
                int status=0;
                assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
            }
        }
        puts("PASS TL09 cold transfer, nonzero/mixed originals, aliases, missing and stale owners, 7 conflicts, guard drift, 7 rollback phases");
        return 0;
    }
    if (getenv("TL08_GRANT_DRIFT")) {
		for (auto event:{vaTest::LostZero,vaTest::LostWithFreeGuard,vaTest::NewZero,vaTest::TwoNewZeros}) {
			const auto child=fork();
			assert(child>=0);
			if (!child) {
				vaTest::target=8;
				vaTest::mode=vaTest::Good;
				vaTest::drift=event;
				windows::test=windows::First;
				_exit(bootOwner(Joined)?0:1);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		}
		puts("PASS TL08 4 inventory changes between grant and discovery, guard, return, picture and rotation");
		return 0;
	}
	if (getenv("TL08_GRANT_CLOCK")) {
		grantClock::checkAbi();
		for (const auto& test:grantClock::cases) {
			const auto child=fork();
			assert(child>=0);
			if (!child) {
				grantClock::trial=&test;
				vaTest::target=16;
				vaTest::mode=vaTest::Good;
				windows::test=windows::First;
				_exit(bootOwner(Joined)?0:1);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		}
		printf("PASS TL08 %zu GGTT clock trials, inventory close, no late writable view or LOAD\n",
			sizeof grantClock::cases/sizeof *grantClock::cases);
		return 0;
	}
	if (getenv("TL07_SESSION_ONLY")) {
		for (unsigned i=1;i<=14;++i) {
			const auto child=fork();
			assert(child>=0);
			if (!child) {
				directSessionTest=true;
				sidFault=i<=7 ? i:0;
				const auto initialized=gN150BootExercise.info.ops(B_MODULE_INIT);
				assert(initialized==B_OK);
				sidFault=i<=7 ? 0:i-7;
				assert(gN150BootExercise.start_once()==B_BAD_DATA);
				sidFault=0;
				assert(gN150BootExercise.start_once()==B_NOT_ALLOWED);
				n150_candidate_result refused{};
				assert(gN150BootExercise.report(&refused)==B_OK && n150_valid_outcome(refused));
				assert(refused.outcome==N150_BLOCKED && refused.startup==B_BAD_DATA);
				assert(!refused.submitted && !refused.verified && !refused.teardown);
				gN150BootTrace.emit();
				assert(!summaries && !diagnostics && sessionRefusals==1);
				assert(gN150BootExercise.info.ops(B_MODULE_UNINIT)==B_OK);
				_exit(0);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		}
		for (auto when:{ProfileId,ReturnId,ReportId}) {
			const auto child=fork();
			assert(child>=0);
			if (!child) {
				sessionChange=when;
				vaTest::target=16;
				vaTest::mode=vaTest::Good;
				windows::test=windows::First;
				_exit(bootOwner(Joined)?0:1);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		}
		puts("PASS TL07 14/14 invalid or changed IDs before profile, 3/3 SID changes at profile, return and report");
		return 0;
	}
	if (getenv("TL06_VA_ONLY")) {
		for (unsigned id:{16u,80u,120u,83u}) {
			for (unsigned i=1;i<vaTest::Partial;++i) {
				if (id==83 && i!=vaTest::Good) continue;
				printf("TL06_CASE %u %u\n",id,i);
				const pid_t child=fork();
				assert(child>=0);
				if (!child) {
					vaTest::target=id;
					vaTest::mode=vaTest::Case(i);
					windows::test=i==vaTest::Good || i==vaTest::Dense || i==vaTest::Cleanup
						? windows::First:windows::Full;
					if (i==vaTest::Cleanup) rejectCleanup=990;
					_exit(bootOwner(Joined)?0:1);
				}
				int status=0;
				assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
			}
		}
		return 0;
	}
	if (getenv("TL06_RECOVERY")) {
		unsigned partial=0;
		for (auto kind:{BeforeRoot,InPair,LostInPair,MidRoot,BadCopy,BadFill,Joined,Joined}) {
			if (kind==Joined) ++partial;
			const pid_t child=fork();
			assert(child>=0);
			if (!child) {
				vaTest::target=37;
				vaTest::mode=kind==Joined ? (partial==1 ? vaTest::Partial:vaTest::Unposted):vaTest::Good;
				windows::test=windows::First;
				_exit(bootOwner(kind)?0:1);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		}
		puts("PASS TL06 recovery 8/8");
		return 0;
	}
	if (getenv("TL05_WINDOW_ONLY")) {
		for (unsigned i=1;i<windows::End;++i) {
			printf("TL05_WINDOW %s\n",windows::names[i]);
			const pid_t child=fork();
			assert(child>=0);
			if (!child) {
				windows::test=windows::Case(i);
				if (i==windows::Cleanup) rejectCleanup=104;
				if (i==windows::PteHeld) rejectCleanup=989;
				const auto kind=i==windows::WrongCopy ? BadCopy:i==windows::WrongFill ? BadFill:Joined;
				_exit(bootOwner(kind)?0:1);
			}
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		}
		return 0;
	}
	if (getenv("TL04_JOIN_ONLY")) {
		// Isolate the additional blocked trace from the original 39
		// standard terminals and the eight TL04 loss-injection groups.
		puts("TL05_LAYOUT95 mixed 231 present, 281 nonzero not present");
		const pid_t mixed=fork();
		assert(mixed>=0);
		if (!mixed) { layout93=kLayout95; _exit(bootOwner(Joined)?0:1); }
		int mixedStatus=0;
		assert(waitpid(mixed,&mixedStatus,0)==mixed && WIFEXITED(mixedStatus)
			&& WEXITSTATUS(mixedStatus)==0);
		puts("PASS TL05 simulated Live 95 aggregate, BLOCKED before submit, LOAD=0");

		for (unsigned i=1;i<LossEnd;++i) {
			printf("TL04_START %u\n",i);
			const pid_t child=fork();
			assert(child>=0);
			if (!child) { loss=Loss(i); _exit(bootOwner(Joined)?0:1); }
			int status=0;
			assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
		}
		return 0;
	}

	{
        for (unsigned i=0;i<7;++i) {
            printf("LAYOUT93 %u\n",i);
            const pid_t child=fork(); assert(child>=0);
            if (!child) { layout93=i; _exit(bootOwner(Joined)?0:1); }
            int status=0;
            assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
        }
        puts("PASS TL03 joined layouts 7/7");
    }
    const pid_t test=fork();
	assert(test>=0);
	if (!test) { checkPresence(); _exit(0); }
	int presence=0;
	assert(waitpid(test,&presence,0)==test && WIFEXITED(presence) && WEXITSTATUS(presence)==0);
	puts("PASS provider raw INT32_MIN, legacy v2 refusal and v3 cleanup presence");
	fflush(stdout);
	bool ok=true;
	for (unsigned phase=1;phase<=6;++phase) {
		const pid_t child=fork();
		assert(child>=0);
		if (!child) { root_checks::revokeTest(phase); _exit(0); }
		int status=0;
		assert(waitpid(child,&status,0)==child);
		if (!WIFEXITED(status) || WEXITSTATUS(status)) ok=false;
	}
	if (!coverageMatrix()) ok=false;
	for (unsigned p=0;p<ProfileCount;++p)
		if (!runProfile(Profile(p))) ok=false;
	for (unsigned i=Cold;i<=ProviderNoQueue;++i) {
		if (i==ProviderEnd) continue;

		const pid_t child=fork();
		assert(child>=0);
		if (!child) _exit(bootOwner(ProviderCase(i))?0:1);
		int status=0;
		assert(waitpid(child,&status,0)==child);
		const bool pass=WIFEXITED(status) && WEXITSTATUS(status)==0;
		printf("%s native provider case %u (simulated platform)\n",pass?"PASS":"FAIL",i);
		ok&=pass;
	}
	for (int id : {104,30}) for (auto kind : {Joined,BadCopy,BadFill,InPair,LatePixel}) {
		const pid_t child=fork();
		assert(child>=0);
		if (!child) {
			rejectCleanup=id;
			_exit(bootOwner(kind)?0:1);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child);
		const bool pass=WIFEXITED(status) && WEXITSTATUS(status)==0;
		printf("%s late cleanup case=%u area=%d\n",pass?"PASS":"FAIL",unsigned(kind),id);
		ok&=pass;
	}
	return ok?0:1;
}
