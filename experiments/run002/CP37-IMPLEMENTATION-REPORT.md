# CP37-B implementation report

**Repository:** Cadiocto/Haiku-GPU  
**Authorized branch:** fix/intel-extreme-n150  
**Starting remote HEAD:** 38c02061870a3ba521d13e42774c8c948fda08d4  
**Implementation commit:** pending final compare-and-swap branch update  
**Execution method:** GitHub Git Data API (one final branch update); local Git worktree unavailable  
**Qualification:** pending the one push-triggered serial workflow

## 1. Implemented source changes

- experiments/run002/kernel/PlatformEvidence.h — appended GPU verification failure stage/codes and strengthened terminal v2 semantic validation; structure layout unchanged.
- experiments/run002/kernel/FirstFailure.h — accepted the appended failure values and added the shared typed-refusal helper.
- experiments/run002/kernel/Platform46d4.cpp — typed describe()/retain() refusals, detailed park/unpark refusals, separate cleanup status publication and cleanup quarantine mapping.
- experiments/run002/kernel/CandidatePlatformContract.h — added the internal typed first-failure callback.
- experiments/run002/owner/CandidateContractGate.h — shared pure production gate for complete provider callbacks including diagnosticsV2 and typed latch.
- experiments/run002/kernel/CandidateVendorProfile.cpp — preserve exact describe/translation/get_module statuses; require the full callback set before accepting a profile.
- experiments/run002/DmaSession.h — internal failure callback and failStart() primitive which latches before cleanup.
- experiments/run002/kernel/NativeCopySession.cpp — typed local startup errors before stop/cleanup, independent cleanup result.
- experiments/run002/kernel/NativeTranslatedDma.h/.cpp — typed policy/hold/map refusal and restore/unpark route failures.
- experiments/run002/CopyJob.h/.cpp — append JobStatus::PublicationUncertain; a maybe-published dispatch no longer maps to a generic quarantine status indistinguishable from prior queue quarantine.
- experiments/run002/owner/CandidateBootResult.h — internal candidate status values for mismatch/quarantine/cleanup-pending/publication-uncertain; reject publication uncertainty if definite masks are set.
- experiments/run002/kernel/CandidateBootExercise.cpp — propagate uncertainty and typed outcome causes, keep definite submitted/verified masks independent, latch owner-start fallback only when no earlier cause exists.
- experiments/run002/kernel/CandidateReportState.h — production merge helper used by the report ioctl; maps GPU_NONE, GPU_PUBLISHED, GPU_UNCERTAIN and GPU_RETIRED separately.
- experiments/run002/kernel/Run002ReportDriver.cpp — use the shared production report merge helper and validate before user copy.
- experiments/run002/kernel/n150-candidate-report.cpp — label legacy 64-byte data platform_v1 and the typed extension platform_v2.

## 2. Regression tests

Added:
- tests/run002_cp37_report_state.cpp — provider first-failure storage + production report merge + validator; uncertain vs definite publication vs retirement; success and failure controls; provider callback gate.
- tests/run002_session_failure.cpp — DmaSession first-failure-before-cleanup with both cleanup success and cleanup failure.
- tests/run002_report_cli.py — v1/v2 labels, profile callback gate and exact provider return propagation source assertions.

Extended:
- tests/run002_platform_evidence.cpp — terminal no-cause rejection, initial NOT_RUN acceptance, immutable cause, provider refusal, quarantine/cleanup consistency, uncertain GPU state, mismatch and pass gates.
- tests/run002_candidate_status.cpp — publication uncertainty requires QUARANTINED and zero definite submitted/verified masks.
- experiments/run002/run-host-tests.sh — invokes all new regressions while retaining the existing test suites.

## 3. CP37 finding disposition

The detailed CP37-01..CP37-09 dispositions are appended to CP37-FIRST-FAILURE-AUDIT.md and CP37-FAILURE-MATRIX.md.

CP37-06 retains one bounded limitation: lower bool-only hooks that expose no raw status cannot report a more precise native status; they use an existing typed category. The admission checks and quarantine policy remain fail-closed.

CP37-03 retains one module-load boundary: if the platform contract module cannot be obtained, there is no provider instance to serve a typed v2 snapshot. The exact module-loader status remains in candidate startup and is not flattened.

## 4. ABI and safety

- n150_platform_status: 64 bytes.
- n150_platform_status_v2: 112 bytes; existing offsets preserved.
- n150_candidate_result: 56 bytes.
- Existing JobStatus numeric values remain stable; PublicationUncertain is appended.
- No firmware API, RenkuOS source pin, compiler image digest, IOMMU/VT-d admission, memory ownership, reserved-memory validation, or quarantine/cleanup safety rule was relaxed.

## 5. Qualification plan

The local checkout could not be materialized, so the exact full command will be executed on the existing remote runner after this commit is pushed:

    bash experiments/run002/run-host-tests.sh

The only allowed build is the existing serial .github/workflows/n150.yml push-triggered pipeline. It checks out RenkuOS source pin 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, performs the host suite, CP35 replay, native x86_64 cross-build and artifact verification. No manual dispatch or parallel run will be started.

CP37-HOST-QUALIFICATION.md will be updated from actual job logs after the workflow finishes. Until then, host and native results are PENDING, not PASS.

**Physical laptop / Live / QEMU / install: NOT RUN.**
