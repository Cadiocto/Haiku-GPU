// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_COPY_STAGE_H
#define RENKU_RUN002_NATIVE_COPY_STAGE_H
#include "BcsContext.h"
#include "CopyJob.h"
#include "NativeGpuMmio.h"
namespace n150_copy {
// This makes reserveAndStage real without exposing either GGTT or MMIO to
// userspace. The CPU/power/translation owner still decides admission and
// engine initialization. No fallback path invents a qualified profile.
class NativeCopyStage {
public:
	NativeCopyStage(NativeGpuMmio& mmio,KernelBcsContextProfile profile)
		: fMmio(mmio),fProfile(profile) {}
	bool stage(const JobProof&,const GgttPlan&,
		const DmaPage (&global)[kGlobalPages],uint64_t root,RingTails);
	bool rebuild(const JobProof&,const GgttPlan&,const DmaPage (&global)[kGlobalPages],
		uint64_t root,RingTails);
	bool restore();
	bool colorBltVerified() const { return fProfile.colorBltVerified; }
private:
	NativeGpuMmio& fMmio;
	const KernelBcsContextProfile fProfile;
};
}
#endif
