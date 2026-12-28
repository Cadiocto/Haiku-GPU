// SPDX-License-Identifier: MIT
// Call the module's actual function pointer on a user-mode host.
#include <KernelExport.h>
#include <PCI.h>
#include <boot_item.h>
#include <vm/vm_page.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "CopyJob.h"
#include "Run002DmarSnapshot.h"
#include "Run002Probe.h"
#include "NativeDisplayOwner.h"
#include "NativePinProof.h"
#include "CandidateBootExercise.h"
#include "CandidateBootProfile.h"
#include "NativeRenderService.h"
using namespace n150_copy;

extern "C" { extern module_info* modules[]; }
n150_candidate_boot_exercise gN150BootExercise{};
#ifdef RENKU_N150_BOOT_TRACE
n150_candidate_boot_trace gN150BootTrace{};
n150_candidate_boot_submission gN150BootSubmission{};
#endif
n150_candidate_boot_profile gN150VendorProfile{};
n150_render_service_info gN150RenderService{};

namespace {
enum class Case { NoPci, Other, Duplicate, NoAcpi, DmarError, BadLength };
Case scenario;
bool display;
unsigned calls, holds, pins, observes;
pci_module_info pci{};
n150_dmar_snapshot_module_info dmar{};
n150_display_owner_info owner{};

status_t next(unsigned i, pci_info* out)
{
	if (i >= (scenario == Case::Duplicate ? 2u : 1u)) return B_ENTRY_NOT_FOUND;
	*out = {};
	out->device = 2;
	out->vendor_id = 0x8086;
	out->device_id = scenario == Case::Other ? 0x1234 : 0x46d4;
	out->class_base = 3;
	out->u.h0.subsystem_vendor_id = 0x1e50;
	out->u.h0.subsystem_id = 0x8039;
	return B_OK;
}
status_t readDmar(void*, size_t, size_t* actual)
{
	*actual=0;
	return scenario == Case::BadLength ? int(B_OK) : B_ENTRY_NOT_FOUND;
}
status_t observe(uint32_t* state) { ++observes; *state=2; return B_OK; }
}
status_t get_module(const char* name, module_info** out)
{
	++calls;
	if (!strcmp(name, B_PCI_MODULE_NAME)) {
		if (scenario == Case::NoPci) return B_ENTRY_NOT_FOUND;
		*out=&pci.info;
	} else if (!strcmp(name, RENKU_N150_DMAR_MODULE)) {
		if (scenario == Case::NoAcpi) return B_ENTRY_NOT_FOUND;
		*out=&dmar.info;
	} else if (!strcmp(name, RENKU_N150_DISPLAY_OWNER)) {
		if (!display) return B_ENTRY_NOT_FOUND;
		*out=&owner.info;
	} else std::abort();
	++holds;
	return B_OK;
}
status_t put_module(const char*) { assert(holds); --holds; return B_OK; }
const void* get_boot_item(const char*, size_t*) { return nullptr; }
area_id map_physical_memory(const char*,uint64_t,size_t,unsigned,unsigned,void**) { std::abort(); }
status_t get_area_info(area_id,area_info*) { std::abort(); }
status_t delete_area(area_id) { std::abort(); }
const vm_page* vm_lookup_page(uint64_t) { std::abort(); }
void dprintf(const char*,...) { std::abort(); }
namespace n150_copy { PinProof nativePinProof() { ++pins; return PinProof::Busy; } }

int main()
{
	pci.get_nth_pci_info=next;
	pci.read_pci_config=[](int,int,int,unsigned,unsigned) { return uint32_t(0); };
	dmar.snapshot=readDmar;
	owner.observe=observe;
	n150_probe_module_info* api=nullptr;
	for (unsigned i=0; modules[i]; ++i) {
		if (modules[i]->name && !strcmp(modules[i]->name,RENKU_N150_NO_SUBMIT_MODULE)) {
			assert(!api);
			api=reinterpret_cast<n150_probe_module_info*>(modules[i]);
		}
	}
	assert(api && api->probe);
	static_assert(sizeof(n150_probe_snapshot)==552 && sizeof(n150_probe_report)==532);
	// The private job now owns an additional park callback. Its size is
	// host build metadata, never a byte of the public probe response.
	std::fprintf(stderr,"private sizeof CopyJob=%zu\n",sizeof(CopyJob));
	// PinnedCopyMemory now stores the private descriptor array. Check
	// its size separately from all public bytes and fixed ABI sizes.
	static_assert(sizeof(PinnedCopyMemory)==EXPECTED_PRIVATE_COPY_BYTES);
	std::fprintf(stderr,"private sizeof PinnedCopyMemory=%zu\n",sizeof(PinnedCopyMemory));
	std::printf("buffer=%zu JobProof=%zu snapshot=%zu report=%zu\n",
		size_t(kBacking),sizeof(JobProof),
		sizeof(n150_probe_snapshot),sizeof(n150_probe_report));
	n150_probe_snapshot s{};
	s.cap=7;
	assert(api->probe(nullptr,sizeof s)==B_BAD_VALUE);
	assert(api->probe(&s,sizeof s-1)==B_BAD_VALUE);
	assert(api->probe(&s,sizeof s+1)==B_BAD_VALUE);
	assert(s.cap==7 && calls==0 && pins==0 && observes==0);
	for (int c=0; c<=int(Case::BadLength); ++c) {
		scenario=Case(c);
		for (int attached=0; attached<2; ++attached) {
			display=attached;
			calls=pins=observes=0;
			std::memset(&s,0xa5,sizeof s);
			assert(api->probe(&s,sizeof s)==B_OK);
			const auto& r=s.report;
			assert(r.magic==N150_REPORT_MAGIC && r.version==5 && r.bytes==sizeof r);
			assert(!r.submissionEnabled && !r.bcsOwner && !r.dmaOwner && !r.ggttOwner);
			assert(!s.cap && !s.ecap && holds==0 && pins==1 && observes==unsigned(display));
			assert(r.nativeDisplayModule==unsigned(display) && r.nativeDisplayState==(display ? 2u:0u));
			assert(r.nativePinProof==uint32_t(PinProof::Busy));
			const auto expected=c==0 ? Preflight::NoOwner : c<=2
				? Preflight::UnsupportedDevice : Preflight::DmarUnavailable;
			assert(r.blocker==uint32_t(expected));
			if (scenario==Case::BadLength) assert(r.dmarStage==N150_DMAR_LENGTH);
			if (scenario==Case::DmarError) assert(r.dmarStage==N150_DMAR_MISSING);
			// Compare defined wire fields; do not compare ABI padding.
			std::printf("%d %d %u %llu %llu ",c,attached,calls,
				(unsigned long long)s.cap,(unsigned long long)s.ecap);
			const auto* b=reinterpret_cast<const unsigned char*>(&r);
			for (size_t j=0; j<sizeof r; ++j) std::printf("%02x",b[j]);
			std::putchar('\n');
		}
	}
}
