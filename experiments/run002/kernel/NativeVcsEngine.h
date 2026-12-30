// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_ENGINE_H
#define RENKU_RUN002_NATIVE_VCS_ENGINE_H
#include <Drivers.h>
#include "RenderVideoEngine.h"
#include "RenderAvcBatch.h"

namespace n150_media {

// Kernel-only handoff. A provider for this interface must hold the same
// 46D4 epoch as the display publisher, the VCS0 context and forcewake,
// MOCS3, private HWSP, IOMMU mappings and the exclusive engine queue.
// No mapping, EFI reservation or register read by itself grants ownership.
// The caller holds a module reference through detach. All callbacks run
// under the VCS mutex; none may re-enter VCS or release the outer owner.
struct VcsRetirement {
	VideoTag tag;
	uint64_t serial;
	uint32_t mfxErrors;
	bool complete,idle,statusRead;
	// HCP reads different registers. Never reinterpret MFX status as HCP.
	uint64_t hcpRoot=0;
	uint32_t hcpErrors=0,hcpConcealed=0;
	// AVP_STATUS and AVP_UNIT_DONE are independent, poisoned samples.
	// An absent second store must never look like a quiet pair.
	uint64_t avpRoot=0;
	uint32_t avpStatus=UINT32_MAX,avpUnitDone=UINT32_MAX;
	// The two zero fields have no intrinsic identity. Carry the actual
	// events and both stores from the stopped queue through to the tile
	// owner. A quiet engine alone is not a picture-completion receipt.
	struct Attribution {
		uint64_t epoch,serial,enter,exit;
		uint32_t before,after,series;
		bool present() const {
			return epoch || serial || enter || exit || before || after || series;
		}
		bool paired(uint64_t e,uint64_t n) const {
			if (!e || !n || e!=epoch || n!=serial || !before
				|| before==UINT32_MAX || before!=after) return false;
			const uint64_t id=((before-1)%2046)+1;
			// Standalone queues do not wrap and use a local ID.
			// After rollover, the stamp must be the full service serial.
			if ((before-1)/2046!=series || (series && uint64_t(before)!=serial)) return false;
			return enter==((UINT64_C(0x7ff)<<47)|(id<<15)|9)
				&& exit==((id<<47)|(UINT64_C(0x7ff)<<15)|8);
		}
	} avpEvidence{};
	bool hasAvp() const {
		return avpRoot || avpStatus!=UINT32_MAX || avpUnitDone!=UINT32_MAX || avpEvidence.present();
	}
	bool avpQuiet(uint64_t epoch) const {
		return avpRoot && !avpStatus && !avpUnitDone && avpEvidence.paired(epoch,serial);
	}
};
struct VcsOwner {
	void* cookie;
	uint64_t epoch;
	// With no image this only inspects the epoch. With an image, also
	// verify every pin, IOVA, permission, CPU range, PAT and VT-d binding.
	bool (*held)(void*,uint64_t,const AvcMemory*);
	// Return exclusive, WB, detached backing; even a partial allocation
	// is retained by the owner until retireAndDrop() succeeds.
	status_t (*reserve)(void*,uint64_t,const AvcLayout&,AvcMemory&);
	// Enter the same epoch atomically with the final ownership check and
	// issue exactly one private PPGTT batch on VCS0. Do not retry on error.
	status_t (*publish)(void*,uint64_t,const VideoTag&,uint64_t serial,
		uint64_t root,uint32_t batchVa,uint32_t batchBytes);
	status_t (*poll)(void*,uint64_t,const VideoTag&,uint64_t serial,
		uint64_t timeoutNs,VcsRetirement&);
	// Recover even when admission was revoked. Wait for retirement, evict
	// context, restore GGTT and VT-d, scrub private data, then release pins.
	status_t (*retireAndDrop)(void*,uint64_t);
	// A cold VD0 lease must preserve the first batch and its PPGTT
	// receipt until the queue has retired and released the context.
	bool single=false;
	// Optional for a reusable queue only. Reserve the entire binding
	// before publication. Tables and Output are arrays of count disjoint
	// spans of the given layout, plus Mv when lowDelay is set. held() and
	// retireAndDrop() cover the complete allocation, including unused slots.
	// Opt-in requires publish() to load the selected private PPGTT root
	// with fresh translations after the preceding job has retired. The
	// parent VT-d domain must remain immutable and exclusive throughout.
	status_t (*reservePool)(void*,uint64_t,const AvcLayout&,unsigned,AvcMemory&)=nullptr;
	// Separate approval for one short-term reference. Reserve full MV
	// storage per slot too. Between poll(complete) and the next publish,
	// all roots are detached and previous translations must be evicted.
	bool lowDelay=false;
	// Exclusive HCP ownership reserves the same module and mutex epoch.
	// The AVC entry points remain unavailable for this entire lease.
	bool hcp=false;
};
class VcsContinuation;
status_t attachVcsOwner(const VcsOwner&,VcsContinuation* = nullptr);
status_t detachVcsOwner(void*,uint64_t);
#ifdef N150_DESKTOP_SESSION
// Hide an idle, reusable AVC owner across display turns without
// destroying its monotonic epoch or starting another module instance.
bool suspendVcsOwner(void*,uint64_t epoch,uint64_t serial,bool suspend);
#endif
}
extern n150_media::VideoEngine gN150VideoEngine;
#endif
