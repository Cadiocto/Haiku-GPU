// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_LIVE_RENDER_H
#define RENKU_N150_LIVE_RENDER_H
#include "NativeRenderService.h"
#include "CandidateEngineOwner.h"
#include "RenderTransaction.h"

// Kernel-private entry points in the same ELF. No raw owner, GPU VA or
// command pointer crosses the render driver ABI.
namespace n150_copy {
status_t beginLiveRender(CandidateEngineOwner&,unsigned jobs);
JobStatus runLiveRender(CandidateEngineOwner&,unsigned,const BltRequest&,
	const void*,void*,RenderTimes&);
JobStatus runLiveRender(CandidateEngineOwner&,unsigned,const BltBatch&,
	const void*,void*,RenderTimes&);
bool confirmLiveRender(CandidateEngineOwner&,unsigned,uint64_t readback);
status_t endLiveRender(CandidateEngineOwner&,bool retained,int32_t result);
}
#endif
