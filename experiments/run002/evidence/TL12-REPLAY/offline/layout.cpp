// SPDX-License-Identifier: MIT
// Linux x86-64 layout cross-check using mock OS headers. No target execution.
#include <stddef.h>
#include <stdio.h>
#include "CandidateEngineOwner.h"
#include "CandidateBootProfile.h"
using namespace n150_copy;
#define CHECK(m) printf(#m " %#zx\n",size_t(m))
int main(){
 CHECK(sizeof(void*));
 CHECK(sizeof(CandidateBootProfile));
 CHECK(sizeof(CandidateEngineOwner));
 CHECK(offsetof(CandidateEngineOwner,fSession));
 CHECK(offsetof(NativeCopySession,fController));
 CHECK(offsetof(NativeCopySession,fController.fQueue));
 CHECK(offsetof(NativeCopySession,fMmio.fLast));
 CHECK(offsetof(NativeCopySession,fMmio.fTimeline));
 CHECK(offsetof(NativeCopySession,fMmio.fWriteDeadline));
 CHECK(offsetof(NativeCopySession,fMmio.fWriteClock));
 CHECK(offsetof(NativeCopySession,fEpoch));
 CHECK(offsetof(NativeCopySession,fReady));
 CHECK(offsetof(NativeCopySession,fDevicesReleased));
 CHECK(sizeof(JobTrace));
 CHECK(sizeof(Check));
 CHECK(offsetof(CopyJob,fClient));
 CHECK(offsetof(CopyJob,fDeadline));
 CHECK(offsetof(CopyJob,fLastClock));
 CHECK(offsetof(CopyJob,fLock));
 CHECK(offsetof(CopyJob,fPlatform.broker.cookie));
 CHECK(offsetof(CopyJob,fPlatform.broker.nowUs));
}
