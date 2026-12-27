// SPDX-License-Identifier: MIT
#include <cerrno>
// Host simulation. The production probe, panel checks, display publisher and two
// CLIs run against arrays. There is NO engine, device access or DMA backend.
#include <KernelExport.h>
#include <PCI.h>
#include <boot_item.h>
#include <frame_buffer_console.h>
#include <vm/vm_page.h>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <time.h>
#include "CopyJob.h"
#include "Run002DmarSnapshot.h"
#include "Run002Probe.h"
#include "NativeDisplayOwner.h"
#include "NativePinProof.h"
#include "CandidateBootExercise.h"
#include "CandidateBootProfile.h"
#include "CandidateReportState.h"
#include "DisplayOwnerState.h"
#include "FirstFailure.h"

using namespace n150_copy;
extern "C" { extern module_info* modules[]; }
n150_candidate_boot_exercise gN150BootExercise{};
#ifdef RENKU_N150_BOOT_TRACE
n150_candidate_boot_trace gN150BootTrace{};
n150_candidate_boot_submission gN150BootSubmission{};
#endif
n150_candidate_boot_profile gN150VendorProfile{};
extern int n150_report_main();
extern int n150_candidate_report_main();
namespace {
const char* scenario;
bool is(const char* x) { return !std::strcmp(scenario,x); }
pci_module_info pci{};
enum { PCI_display=3 };
pci_info card{};
n150_dmar_snapshot_module_info dmar{};
n150_display_owner_info owner{};
DisplayOwnerState state;
n150_probe_snapshot fixtureSnapshot{};
n150_candidate_result boot{};
unsigned calls,refs,reserves,releases,attempts,reads,delays,probes,opens,closes,unmaps;
bool inPanel,hasPanel,reserved;
uint32_t planes[4096]{},units[2][1024]{};
uint64_t pages[2560]{};
frame_buffer_boot_info fb{};
int data;
status_t next(unsigned i,pci_info* out)
{
	if (i) return B_ENTRY_NOT_FOUND;
	*out=card; return B_OK;
}
uint32_t config(int b,int d,int f,unsigned off,unsigned)
{
	assert(b==0 && d==2 && !f);
	switch (off) {
		case 0: return 0x46d48086;
		case 0x2c: return 0x80391e50;
		case PCI_command: return PCI_command_memory;
		case 0x50: return 3<<6;
		default: std::abort();
	}
}
// Synthetic table follows tests/run002_probe_dmar.cpp, not an owner dump.
status_t snapshot(void* ptr,size_t capacity,size_t* actual)
{
	uint8_t b[136]{};
	std::memcpy(b,"DMAR",4); b[4]=sizeof b; b[8]=2; b[36]=38; b[37]=5;
	std::memcpy(b+10,"INTEL EDK2    ",14);
	b[50]=24; b[58]=0x10; b[64]=1; b[65]=8; b[70]=2;
	b[74]=32; b[76]=1; b[82]=0x20;
	b[88]=3; b[89]=8; b[96]=4; b[97]=8;
	b[104]=1; b[106]=32; b[114]=0x30;
	b[120]=0xff; b[121]=0x0f; b[122]=0x30;
	b[128]=1; b[129]=8; b[134]=2;
	for (size_t i=0;i<sizeof b;++i) if (i!=9) b[9]-=b[i];
	assert(capacity>=sizeof b);
	*actual=sizeof b; std::memcpy(ptr,b,sizeof b); return B_OK;
}
struct LeaseStub {
	status_t reserve_device(unsigned b,unsigned d,unsigned f,const char* tag,void* cookie)
	{
		assert(inPanel && !b && d==2 && !f && !reserved && cookie==&owner);
		assert(!std::strcmp(tag,"intel_extreme_n150_candidate"));
		++reserves;
		if (is("pci")) return B_BUSY;
		reserved=true;
		return B_OK;
	}
	status_t unreserve_device(unsigned,unsigned,unsigned,const char*,void* cookie)
	{
		assert(reserved && cookie==&owner);
		++releases;
		if (is("retain")) return B_BUSY;
		reserved=false;
		return B_OK;
	}
} adapter;
LeaseStub* gPCI=&adapter;
struct intel_info { pci_info* pci; area_id panel_area; uint32_t panel_stride; int open_count=0; };
intel_info info{&card,-1,0};
}
status_t get_module(const char* name,module_info** out)
{
	if (!std::strcmp(name,B_PCI_MODULE_NAME)) *out=&pci.info;
	else if (!std::strcmp(name,RENKU_N150_DMAR_MODULE)) *out=&dmar.info;
	else if (!std::strcmp(name,RENKU_N150_DISPLAY_OWNER)) {
		if (inPanel && is("owner")) return B_ENTRY_NOT_FOUND;
		*out=&owner.info;
	} else if (!std::strcmp(name,RENKU_N150_BOOT_EXERCISE)) {
		assert(inPanel && state.display());
		if (is("exercise")) return B_ENTRY_NOT_FOUND;
		*out=&gN150BootExercise.info;
	} else std::abort();
	++refs; return B_OK;
}
status_t put_module(const char*) { assert(refs>0); --refs; return B_OK; }
const void* get_boot_item(const char* name,size_t* size)
{
	if (!std::strcmp(name,RENKU_N150_SESSION_ITEM)) {
		static const uint8_t bytes[]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
		*size=sizeof(bytes);
		return bytes;
	}
	assert(!std::strcmp(name,FRAME_BUFFER_BOOT_INFO));
	*size=sizeof(fb); return &fb;
}
const vm_page* vm_lookup_page(uint64_t) { return nullptr; }
area_id map_physical_memory(const char*,uint64_t address,size_t n,unsigned,unsigned mode,void** out)
{
	++calls;
	if (address==0x20000000) {
		assert(inPanel && reserved && n==4800*1920 && !hasPanel);
		if (is("panel")) return B_NO_MEMORY;
		hasPanel=true; *out=&data; return 10;
	}
	assert(mode==B_KERNEL_READ_AREA);
	if (address==0x100000 || address==0x200000) {
		assert(n==4096);
		*out=units[address==0x200000]; return 1;
	}
	if (address==0x10070000) { assert(n==sizeof planes); *out=planes; return 2; }
	if (address==0x10800000) { assert(n==sizeof pages); *out=pages; return 3; }
	std::abort();
}
status_t get_area_info(area_id id,area_info* out)
{
	assert(id==fb.area);
	*out={&data,4800*1920}; return B_OK;
}
status_t delete_area(area_id id)
{
	if (id==10) { assert(hasPanel); hasPanel=false; ++unmaps; }
	else assert(id>=1 && id<=3);
	return B_OK;
}
void dprintf(const char* fmt,...)
{
	if (!std::strstr(fmt,"n150_route ")) return;
	va_list list; va_start(list,fmt); std::vfprintf(stderr,fmt,list); va_end(list);
}
namespace n150_copy { PinProof nativePinProof() { return PinProof::NativePass; } }

// Compile the real panel selection, mapping checks and publisher. No clone is used.
using addr_t=uintptr_t;
enum { INTEL_DISPLAY_OFFSET=4096, B_UNSUPPORTED=-12, B_WRITE_COMBINING_MEMORY=32,
	B_READ_AREA=64, B_WRITE_AREA=128, B_CURRENT_TEAM=1, B_ANY_ADDRESS=1 };
area_id vm_clone_area(...) { std::abort(); }
status_t user_memcpy(...) { std::abort(); }
#define ERROR(...) do {} while(0)
#include "N150Panel.inc"
n150_panel_record panelRecord{};
static n150_panel_record* sPanel=nullptr;
int gLock;
void mutex_lock(int*) {}
void mutex_unlock(int*) {}
status_t vm_change_clones_to_null_areas(int id) { assert(id==10 && hasPanel); return B_OK; }
#include "DisplayPublisher.inc"

static void displayOpen()
{
	assert(!inPanel && is_n150_panel(&info));
	(void)&n150_clone; (void)&cloneOwnedPanel;
	inPanel=true;
	const auto result=openOwnedPanel(&info);
	inPanel=false;
	if (is("owner") || is("pci") || is("panel") || is("attach") || is("retain")) {
		assert(result!=B_OK && !attempts && !hasPanel && !state.display());
		assert(reserves==unsigned(!is("owner")));
		assert(releases==unsigned(!is("owner") && !is("pci")));
		assert(unmaps==unsigned(is("attach") || is("retain")));
		assert(reserved==is("retain") && sRetained==is("retain"));
	} else {
		assert(result==B_OK && reserved && hasPanel && state.display());
		assert(attempts==unsigned(!is("exercise")));
	}
}

extern "C" int __wrap_open(const char* name,int flags,...)
{
	assert(!std::strcmp(name,RENKU_N150_REPORT_FILE) && flags==O_RDONLY && opens==closes);
	assert(++opens<=2);
	n150_probe_module_info* api=nullptr;
	for (int i=0;modules[i];++i)
		if (modules[i]->name && !std::strcmp(modules[i]->name,RENKU_N150_NO_SUBMIT_MODULE))
			api=reinterpret_cast<n150_probe_module_info*>(modules[i]);
	const unsigned a=attempts, refsBefore=refs;
	assert(api && api->probe(&fixtureSnapshot,sizeof fixtureSnapshot)==B_OK);
	assert(attempts==a && refsBefore==refs);
	++probes;
	const auto& r=fixtureSnapshot.report;
	assert(!r.submissionEnabled && !r.bcsOwner && !r.dmaOwner && !r.ggttOwner);
	if (is("foreign")) assert(r.blocker==2 && r.device==N150_REJECTED);
	else {
		assert(r.blocker==6 && r.activeScanout==N150_CONFIRMED && r.drhdCount==2);
		assert(r.nativeDisplayState==unsigned(state.display()!=0));
		if (is("translation")) assert(r.identityDma==N150_REJECTED);
		else assert(r.identityDma==N150_CONFIRMED && r.ggttScanoutPages==2250
			&& r.ggttTableKiB==8192 && r.ggttScanoutRuns==1);
	}
	return 100+opens;
}
extern "C" ssize_t __wrap_read(int fd,void* buffer,size_t bytes)
{
	assert(fd==101);
	if (bytes==1) return 0;
	assert(bytes==sizeof(fixtureSnapshot.report));
	std::memcpy(buffer,&fixtureSnapshot.report,bytes); return bytes;
}
extern "C" ssize_t __wrap___read_chk(int fd,void* p,size_t bytes,size_t capacity)
{
	assert(bytes<=capacity); return __wrap_read(fd,p,bytes);
}
extern "C" ssize_t __wrap___read(int fd,void* p,size_t n) { return __wrap_read(fd,p,n); }
extern "C" int __wrap_close(int fd) { assert(fd==int(101+closes)); ++closes; return 0; }
extern "C" int __real_clock_gettime(clockid_t, struct timespec*);
extern "C" int __wrap_clock_gettime(clockid_t id, struct timespec* ts)
{
	if (id!=CLOCK_MONOTONIC || opens!=2 || closes!=1) return __real_clock_gettime(id,ts);
	ts->tv_sec=delays;
	ts->tv_nsec=0;
	return 0;
}
extern "C" unsigned __wrap_sleep(unsigned seconds)
{
	assert(seconds==1 && ++delays<=30);
	// A separate simulated app_server event, never initiated by a report ioctl.
	if (is("late") && delays==2) displayOpen();
	if (is("elapsed93") && delays==5) boot.outcome=N150_RUNNING;
	if (is("elapsed93") && delays==14) displayOpen();
	if (is("interrupted")) return 1;
	if (is("transition") && delays==1) boot.outcome=N150_RUNNING;
	if (is("transition") && delays==2) boot.outcome=N150_NOT_RUN;
	if (is("progress") && delays==1) boot.outcome=N150_RUNNING;
	if (is("progress") && delays==2) displayOpen();
	return 0;
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	va_list a; va_start(a,op);
	void* out=va_arg(a,void*);
	size_t size=va_arg(a,size_t); va_end(a);
	auto send=[&](const auto& value) {
		assert(size==sizeof(value)); std::memcpy(out,&value,size); return 0;
	};
	if (op==RENKU_N150_READ_EFI_INVENTORY) {
		assert(fd==101); return send(n150_efi_inventory_status{1,1,11,3088});
	}
	assert(fd==102);
	if (op==RENKU_N150_READ_SESSION) {
		static unsigned queries=0;
		const auto* fault=std::getenv("TEST_SESSION_FAULT");
		n150_capture_session session{};
		assert(n150_read_session(session) && ++queries<=2);
		if (fault && !std::strcmp(fault,"missing")) return -1;
		if (fault && !std::strcmp(fault,"version")) session.version++;
		if (fault && !std::strcmp(fault,"size")) session.size--;
		if (fault && !std::strcmp(fault,"zero")) std::memset(session.id,0,sizeof(session.id));
		if (fault && !std::strcmp(fault,"changed") && queries==2) session.id[0]++;
		return send(session);
	}
	if (op==RENKU_N150_READ_SUBMISSION) {
		if (!std::getenv("N150_CAPTURE_SESSION")) { errno=ENOTTY; return -1; }
		n150_submission_record record{1,sizeof(record),{},{},0,boot};
		assert(n150_read_session(record.session));
		const char* mutation=std::getenv("TEST_SUBMISSION_FAULT");
		if (mutation) {
			if (!strcmp(mutation,"missing")) { errno=ENOTTY; return -1; }
			else if (!strcmp(mutation,"sid")) ++record.session.id[0];
			else if (!strcmp(mutation,"ledger")) ++record.ledger.elapsedUs;
			else if (!strcmp(mutation,"size")) --record.size;
			else if (!strcmp(mutation,"version")) ++record.version;
			else if (!strcmp(mutation,"reserved")) ++record.reserved;
			else if (!strcmp(mutation,"stage")) ++record.event.stage;
			else if (!strcmp(mutation,"reason")) record.event.reason=UINT32_MAX;
			else if (!strcmp(mutation,"words")) record.event.words=5;
			else if (!strcmp(mutation,"attempt")) record.event.attempted=1;
			else if (!strcmp(mutation,"posted")) record.event.confirmed=1;
			else if (!strcmp(mutation,"retired")) record.event.retired=1;
			else if (!strcmp(mutation,"restored")) record.event.restored=1;
			else if (!strcmp(mutation,"idle")) record.event.idle=1;
			else if (!strcmp(mutation,"binding")) record.event.binding=3;
			else assert(false);
		}
		return send(record);
	}
	if (op==RENKU_N150_READ_BOOT_RESULT) {
		assert(++reads<=31);
		if (is("ioerr") && reads==2) return -1;
		if (is("malformed") && reads==2) boot.submitted=1;
		return send(boot);
	}
	n150_platform_status_v2 v{};
	v.version=2; v.size=sizeof(v); v.v1.version=1; v.v1.liveBoot=1; v.v1.modules=0x7f;
	v.v1.cap=fixtureSnapshot.cap; v.v1.ecap=fixtureSnapshot.ecap;
	v.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	if (boot.outcome==N150_BLOCKED) {
		if (is("elapsed93")) {
			// Historical coarse failure and synthetic readbacks. No physical PTE or register input.
			v.v1.phase=N150_UNPARK;
			v.v1.engines=0x17;
			v.v1.parked=v.v1.picture=v.v1.formatKnown=1;
			v.v1.priorAw=v.v1.selectedAw=2;
			assert(n150_latch_first_failure(v,N150_FAIL_STAGE_ACQUIRE_POLICY,
				N150_FAIL_MEMORY_POLICY_REJECTED,INT32_MIN+15));
		} else {
			v.v1.phase=N150_PRIOR;
			assert(n150_latch_first_failure(v,N150_FAIL_STAGE_PRIOR_TREE_RECHECK,
				N150_FAIL_TREE_CHANGED,boot.startup));
		}
		v.cleanupStatus=0;
	}
	if (op==RENKU_N150_READ_PLATFORM) return send(v.v1);
	if (!n150_merge_candidate_report(v,boot)) return -1;
	if (is("contradiction")) v.v1.modules=3;
	if (op==RENKU_N150_READ_PLATFORM_V2) return send(v);

	// The production candidate CLI reads every versioned report from this
	// same read-only descriptor. Keep the route fixture on the V3/V4 ABI too.
	n150_platform_status_v3 v3{};
	v3.snapshot=v;
	v3.version=3;
	v3.size=sizeof(v3);
	v3.cleanupReported=v.cleanupStatus!=N150_NATIVE_STATUS_UNSET;
	if (op==RENKU_N150_READ_PLATFORM_V3) {
		assert(n150_valid_platform_status_v3(v3));
		return send(v3);
	}
	n150_platform_status_v4 v4{};
	v4.snapshot=v3;
	v4.version=4;
	v4.size=sizeof(v4);
	if (is("elapsed93")) {
		auto& d=v4.cache;
		d.validFlags=CACHE_VALID_FLAGS_MASK;
		d.mapMocsPatStatus=d.mapL3ccStatus=d.cleanupStatus=0;
		d.ownerState=CACHE_OWNER_HELD;
		d.sampleStability=CACHE_SAMPLE_STABLE;
		d.selectedPat=3;
		for (auto& sample : d.samples) sample={5,{3,1,2,0},0x00100030};
	}
	if (op==RENKU_N150_READ_PLATFORM_V4) {
		assert(n150_valid_platform_status_v4(v4));
		return send(v4);
	}
	if (op==RENKU_N150_READ_SCANOUT) return send(n150_scanout_detail{1,16,0,0});
	assert(false && "unexpected platform report ioctl");
	return -1;
}
int main(int argc,char** argv)
{
	assert(argc==2); scenario=argv[1];
	card.device=2; card.vendor_id=0x8086; card.device_id=is("foreign") ? 1:0x46d4;
	card.class_base=3;
	auto& bar=card.u.h0;
	bar.subsystem_vendor_id=0x1e50; bar.subsystem_id=0x8039;
	bar.base_registers[0]=0x10000000; bar.base_register_sizes[0]=1u<<24;
	bar.base_registers[2]=0x20000000; bar.base_register_sizes[2]=1u<<26;
	fb.area=42; fb.frame_buffer=uintptr_t(&data); fb.physical_frame_buffer=bar.base_registers[2];
	fb.width=1200; fb.height=1920; fb.depth=32; fb.bytes_per_row=4800;
	planes[0x180/4]=0x84000000; planes[0x180/4+2]=75;
	planes[0x180/4+4]=(1919u<<16)|1199u;
	for (unsigned i=0;i<2250;++i) pages[i]=0x4000001ull+i*4096u;
	for (unsigned i=0;i<2;++i) {
		auto& u=units[i];
		u[0]=i ? 0x50 : 0x40; u[2]=0x40660462; u[3]=0x01000000;
		u[4]=0x0f0505; u[5]=0x29; u[7]=is("translation") ? 0xc0000000 : 0x40000000;
	}
	boot.version=RENKU_N150_BOOT_RESULT_VERSION; boot.size=sizeof boot;
	pci.get_nth_pci_info=next; pci.read_pci_config=config; dmar.snapshot=snapshot;
	owner.panel=&panelRecord;
	owner.observe=[](uint32_t* s)->status_t { *s=state.display()!=0; return B_OK; };
	owner.screen=[](uint64_t,n150_screen_op,bool)->int32_t { return N150_GATE_UNAVAILABLE; };
	owner.clone_ready=[](uint64_t){return false;};
	owner.attach=[](const pci_info* p,int32_t id,uint64_t* serial)->status_t {
		assert(p==&card && id==10 && reserved);
		panelRecord.area=id;
		if (is("attach") || is("retain")) return B_BAD_DATA;
		return state.attach(1,*serial) ? B_OK : B_BUSY;
	};
	owner.detach=[](uint64_t serial)->status_t { return state.detach(serial) ? B_OK : B_BUSY; };
	gN150BootExercise.start_once=[]()->status_t {
		assert(inPanel && state.display() && ++attempts==1);
		boot.outcome=N150_BLOCKED; boot.startup=is("elapsed93") ? 0 : -7; boot.elapsedUs=is("elapsed93") ? 8009491 : 125;
		boot.copy=boot.fill=uint32_t(JobStatus::Blocked);
		boot.copyResult=boot.fillResult=uint32_t(Result::BadInput);
		return is("elapsed93") ? INT32_MIN+15 : boot.startup;
	};
	if (is("owner")||is("pci")||is("panel")||is("attach")||is("retain")
		||is("exercise")||is("blocked")||is("detach")) displayOpen();
	if (is("detach")) {
		assert(unbindPanelOwner(&info) && !state.display() && !hasPanel);
	}
	assert(n150_report_main()==0);
	if (is("between")) displayOpen();
	if (is("running")) boot.outcome=N150_RUNNING;
	if (is("first_bad")) boot.verified=1;
	const int rc=n150_candidate_report_main();
	assert(probes==2 && opens==2 && closes==2);
	assert(refs==unsigned(reserved));
	std::fprintf(stderr,"fixture=%s probes=%u boot_reads=%u waits=%u mock_starts=%u refs=%u maps=%u rc=%d\n",
		scenario,probes,reads,delays,attempts,refs,calls,rc);
	if (rc==0) std::puts("n150_report_exit=0\ncandidate_report_exit=0\ncapture=complete");
	return rc;
}
