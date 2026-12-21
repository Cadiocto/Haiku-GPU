# CP37 — offline first-failure source audit

**Branch:** fix/intel-extreme-n150  
**Audited source HEAD:** 00e09760fa053127b22c5089fbd12a74d5f7223c  
**Parent:** cfa9d6262ca5071b6479d209fc1af61c6925da2e  
**Tree:** bccf10f1fb003d4993c455369881940b86867897  
**Audit mode:** GitHub source/API inspection; no local repository checkout  
**Disposition:** real diagnostic defects identified; CP37 implementation and host qualification remain incomplete

## 1. Scope and evidence boundary

This audit follows the current branch source from the candidate boot trigger through the translated DMA owner, platform v2 status storage, report-driver ioctl and final candidate CLI. It includes the pinned RenkuOS source revision recorded for the R17 build.

The actual branch head was re-read before source inspection. It remained 00e09760fa053127b22c5089fbd12a74d5f7223c; no newer commits were found.

The supplied CP37 ZIP contains the handoff, CP36 verification material and the immutable Run #24 artifact. It is not a source checkout. A direct Git clone was attempted in the execution environment and failed because github.com could not be resolved. GitHub repository APIs were therefore used for a read-only source audit. This environment has no materialized worktree in which to run the full host script or make/test native edits. This is an execution blocker, not evidence that tests passed.

### CP36 reconciliation verified as already complete

All six paths required by the handoff exist on the audited HEAD:

- PROJECT-STATE.md
- RUN-LOG.md
- RUN-STATE.md
- experiments/run002/CP36-IMPLEMENTATION.md
- experiments/run002/QUALIFICATION.md
- experiments/run002/evidence/CP36-NATIVE-RUN24.md

The Run #24 current-state references identify run ID 50750119798, built source SHA cfa9d6262ca5071b6479d209fc1af61c6925da2e, artifact renku-n150-24 / ID 17415249807 and ZIP SHA-256 5eebbb8b80e9e412b4afe69cc3fba49cc92d4d9110c3f96ef483dee87f2be526. CP36 remains accepted. None of those six paths was recreated or modified.

One path discrepancy in the task's inventory: the current CLI source is experiments/run002/kernel/n150-candidate-report.cpp, not experiments/run002/n150-candidate-report.cpp.

## 2. Source inventory actually inspected

Current branch files:

- experiments/run002/kernel/NativeTranslatedDma.cpp and .h
- experiments/run002/kernel/NativeCopySession.cpp and .h
- experiments/run002/kernel/Platform46d4.cpp
- experiments/run002/kernel/PlatformEvidence.h
- experiments/run002/kernel/FirstFailure.h
- experiments/run002/kernel/CandidateBootExercise.cpp
- experiments/run002/owner/CandidateBootExercise.h
- experiments/run002/owner/CandidateBootResult.h
- experiments/run002/kernel/CandidateVendorProfile.cpp
- experiments/run002/kernel/CandidateBootProfile.h
- experiments/run002/kernel/CandidatePlatformContract.h
- experiments/run002/kernel/CandidateEngineOwner.cpp and .h
- experiments/run002/kernel/NativeVtdOwner.cpp and .h
- experiments/run002/kernel/NativeIdentityBackend.cpp and .h
- experiments/run002/kernel/VtdPredecessor.cpp and .h
- experiments/run002/VtdRegisterLease.cpp and .h
- experiments/run002/kernel/NativeCopyController.cpp and .h
- experiments/run002/CopyJob.cpp
- experiments/run002/PinnedCopyMemory.cpp
- experiments/run002/kernel/Run002ReportDriver.cpp
- experiments/run002/kernel/n150-candidate-report.cpp
- experiments/run002/kernel/Run002Module.cpp
- experiments/run002/owner/DisplayPublisher.inc
- experiments/run002/kernel/live-capture.sh
- experiments/run002/run-host-tests.sh
- experiments/run002/evidence/R17-CHUWI-OWNER-REPORT.md
- experiments/run002/evidence/R17-BUILD.txt
- experiments/run002/evidence/R17-USB-QEMU.txt
- experiments/run002/boot/R17-LIVE-RU.md
- PROJECT-STATE.md, RUN-STATE.md, RUN-LOG.md, CP36-IMPLEMENTATION.md and QUALIFICATION.md

Existing host tests inspected:

- tests/run002_platform_evidence.cpp
- tests/run002_candidate_status.cpp
- tests/run002_vtd_predecessor.cpp

Pinned RenkuOS source inspected at 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d:

- headers/os/support/Errors.h
- headers/os/support/SupportDefs.h
- headers/os/drivers/KernelExport.h

The native workflow .github/workflows/n150.yml checks out exactly that RenkuOS source pin.

## 3. Producer → storage → provider → ABI → exercise → CLI

1. Candidate display open: DisplayPublisher.inc::openOwnedPanel() claims/attaches the owned panel. Only after successful attach does it obtain the candidate exercise module and invoke start_once().
2. Exercise: CandidateBootExercise.cpp::launch() obtains the profile module, calls qualified(), allocates CandidateEngineOwner and calls start(). If startup succeeds it runs prepare, submit, poll and verification. It stores the legacy n150_candidate_result.
3. Profile/provider: CandidateVendorProfile.cpp::qualified() obtains the platform contract, calls describe() and translation(), validates the profile and constructs the DMA/power/hardware callbacks.
4. DMA producer: CandidateEngineOwner owns NativeTranslatedDma and NativeCopySession. NativeTranslatedDma::acquire() performs identity lease, profile/grant/policy checks, DRHD access/arm, EFI predecessor inventory/reservation, mapping, predecessor read/decode/re-read and the transition to N150_ARMED. NativeTranslatedDma::seal() prepares and parks resources and attempts the translated DMA transition.
5. First-failure storage: NativeTranslatedDma::latchFailure() stores its local first error and forwards it to the Platform46d4 provider callback. Platform46d4::failure() calls n150_latch_first_failure() while holding the provider status lock. Cleanup uses a different callback and cleanupStatus field.
6. v2 report production: Run002ReportDriver::reportControl(RENKU_N150_READ_PLATFORM_V2) obtains the provider diagnosticsV2 snapshot; then reads the candidate exercise result and derives outcome, verification and GPU-submission state. It validates the merged structure before copying it to the caller.
7. Userspace: kernel/n150-candidate-report.cpp obtains the candidate result, the separate v1 platform prefix and the v2 status. It validates v2 and prints typed status fields. The legacy startup/teardown/masks are printed separately.
8. Capture: live-capture.sh polls the report utility. It does not start the candidate and does not issue GPU commands.

The report ioctl is read-only. Run002ReportDriver.cpp lines 52–60 explicitly state that the v2 query never starts the candidate exercise. The actual start trigger is DisplayPublisher.inc lines 47–67, not the CLI.

## 4. First-failure latch and cleanup semantics

FirstFailure.h lines 6–19 implements a first-writer latch. It rejects a zero error, an out-of-range stage/code and any call after firstFailure is nonzero. It writes failureStage, firstFailure and nativeStatus together; a zero native status is normalized to -1. A later cleanup latch cannot replace the original tuple.

Platform46d4.cpp exposes separate callbacks for first failure, DMA transition and cleanup. The cleanup callback updates cleanupStatus and DMA state without modifying the first tuple. NativeTranslatedDma.cpp::release() has cleanup-specific error branches and reports the cleanup result independently.

NativeCopySession.cpp::start() has a fail lambda that calls stop(), records cleanup and returns the original startup error only if stop succeeds. If cleanup fails, the external return becomes B_BUSY. This is not sufficient for local NativeCopySession failures: several of those failure producers never latch a typed firstFailure/nativeStatus before stop can fail. The cleanup result is separate, but the original local failure can be lost from the v2 diagnostic tuple.

DMA transition, GPU submission, verification and overall outcome are distinct enums in PlatformEvidence.h. In particular:
- DMA_QUARANTINED is ownership uncertainty, not successful restoration.
- GPU_UNCERTAIN is possible publication, not definite non-publication and not retirement.
- VERIFY_NOT_RUN is not the same as VERIFY_NONE.
- REPORT_NOT_RUN is not BLOCKED, FAILED or QUARANTINED.

A DMA_RESTORED state alone does not prove that every display/engine/PCI owner and resource was released. The final state must also be assessed using cleanupStatus, outcome, and owner-retention semantics.

## 5. v1/v2 ABI and consumer validation

PlatformEvidence.h lines 27–37 freezes the v1 prefix at 64 bytes with offset assertions. Lines 178–207 define v2 as a separate structure containing the v1 prefix plus an extension. Total size is 112 bytes, with static assertions for all extension offsets. The v1 ioctl remains separate.

The v2 structure uses fixed-width fields, explicitly initializes reserved words, and has no physical addresses or predecessor table data. Platform46d4 initializes version=2, size=sizeof(status) and cleanupStatus=UNSET. The report driver requires exact version/size before merging the candidate result. It invokes n150_valid_platform_status_v2() before copying to userspace. The CLI invokes the same validator and prints v2 as unavailable if the v2 ioctl is missing or invalid; it does not replace typed v2 status with a generic v1 failure code.

There are, however, semantic validation holes:

- PlatformEvidence.h lines 219–250 permits a terminal BLOCKED or FAILED outcome with firstFailure=NONE, failureStage=NONE and nativeStatus=0. The v2 structure can therefore be syntactically valid but lack the diagnostic cause the report is intended to provide.
- The validator does not fully cross-check QUARANTINED against cleanupStatus/retained ownership and every possible submission combination.
- The report merger derives GPU_UNCERTAIN only when the legacy submitted mask is nonzero. That condition is not sufficient, because the legacy mask records definite submission only.
- The first legacy status line printed by n150-candidate-report.cpp is labelled platform_v2 even though the object read is the v1 n150_platform_status. Actual v2 fields are printed in a later line. This is a label/presentation defect, not a byte-layout defect.

## 6. Confirmed findings

### CP37-01 — terminal refusal can validate without a typed first failure

PlatformEvidence.h lines 219–250 allows BLOCKED or FAILED with no firstFailure, no failure stage and nativeStatus=0, provided the other state checks pass. Run002ReportDriver.cpp overlays candidate outcome onto the provider status and then validates the merged v2 snapshot. This permits an incomplete terminal diagnostic to pass validation.

This is reachable, not merely theoretical: Platform46d4 describe/retain and CandidateVendorProfile / NativeCopySession have early refusal branches without a typed first-failure latch.

### CP37-02 — Platform46d4 describe/retain early refusals do not latch their own cause

Platform46d4.cpp::describe() lines 67–112 and ::retain() lines 114–130 have reachable refusals for boot/profile/DMAR/display/scanout/aperture/owner-state conditions. Those branches return native status without calling the v2 failure callback. By contrast, grant() and reserved() use a reject helper that latches typed reasons. The provider is inconsistent across admission phases.

The correct existing error code/stage must be selected per exact guard when fixed. This audit does not invent new enum values.

### CP37-03 — profile qualification collapses provider errors and does not require diagnosticsV2

CandidateVendorProfile.cpp::qualified() lines 66–104 collapses failures from describe(), valid46d4(), translation() and incomplete translated handoff into B_NOT_SUPPORTED. It loses the exact return value from describe/translation. It checks contract->diagnostics but not contract->diagnosticsV2, although the final typed-report ioctl depends on diagnosticsV2.

The currently shipped Platform46d4 provider exposes diagnosticsV2, so the missing callback check is an admission hole rather than proof of a failure with this exact provider.

### CP37-04 — possible GPU publication is serialized as GPU_NONE

CopyJob.cpp lines 129–144 distinguishes:
- Published: sets fEverPublished and returns JobStatus::Submitted.
- Quarantined: sets fEverPublished and returns JobStatus::Quarantine because publication may have happened, but does not return Submitted.

CandidateBootExercise.cpp::verifyOperation() only sets its submitted boolean when submit returns Submitted. The legacy submitted mask therefore remains zero for the quarantined/possibly-published case. Run002ReportDriver.cpp lines 73–80 maps QUARANTINED to GPU_UNCERTAIN only when submitted is nonzero. Consequently, a possible publication can be reported as GPU_NONE.

The definite submitted mask must not be falsified. The fix needs an independent uncertainty signal carried from dispatch to the merged v2 snapshot.

### CP37-05 — local copy-session startup failures are not typed

NativeCopySession.cpp::start() has early returns for active state and missing callbacks, and later failures for epoch/power checks, wake acquisition, exclusive BCS0 checks, cache open and MMIO open. The local branches do not latch their own firstFailure/stage/nativeStatus. If stop() then fails, the returned startup status can become B_BUSY while the original local cause is absent from the typed tuple.

### CP37-06 — park/unpark and some policy/map refusals have reduced specificity

Platform46d4.cpp::park()/unpark() return bool for several display/picture/engine/route failures. NativeTranslatedDma::seal() can map these to the generic ENGINE_PARK_REJECTED; NativeTranslatedDma::drop() has bool unpark/discard failures later reflected as generic cleanup failure. buildPolicy() similarly maps several internal cases to MEMORY_POLICY_REJECTED. These paths fail closed; this finding concerns diagnostic specificity only.

### CP37-07 — v2 terminal-state validation does not cross-check every relationship

Beyond CP37-01, the validator does not require QUARANTINED to have a consistent cleanup/retained-owner explanation in every state, and it relies on the flawed definite submitted mask to derive GPU uncertainty. Negative contradictory snapshots need explicit host coverage.

### CP37-08 — the CLI labels the v1 prefix as platform_v2

n150-candidate-report.cpp reads RENKU_N150_READ_PLATFORM into n150_platform_status, then prints that record with the label platform_v2. It separately reads RENKU_N150_READ_PLATFORM_V2 into n150_platform_status_v2 and prints the actual typed v2 fields. The displayed label is wrong even though the two ioctls and data structures are separate.

### CP37-09 — no complete provider-to-CLI round-trip regression was identified

run002_platform_evidence.cpp covers structure sizes/offsets, latch immutability, cleanup separation, early DMA quarantine and basic invalid fields. run002_candidate_status.cpp covers the legacy candidate outcome gate. run002_vtd_predecessor.cpp covers synthetic parser failures. The inspected host fixtures do not exercise the actual Platform46d4 producer callback through Run002ReportDriver and n150-candidate-report. There is also no fixture for the uncertain dispatch-to-GPU_UNCERTAIN mapping.

## 7. Paths already behaving correctly in the inspected implementation

- FirstFailure.h's first-writer latch itself is immutable.
- Cleanup status is stored separately and later cleanup does not erase the first typed tuple.
- NativeTranslatedDma has typed mappings for many grant, DRHD, EFI/reservation, predecessor parser, re-read and DMA transition failures.
- The synthetic predecessor tests cover invalid input/page, failed read, foreign root/context entries, unsupported old AW, reserved bits, large page, invalid walk, alias/cycle, count limit, changed reread and failed reread.
- The v1 64-byte layout and v2 112-byte layout are separately asserted.
- The report driver validates v2 before user copy; the CLI validates it before printing.
- CandidateBootResult does not produce HARDWARE_PASSED without both operations definitely submitted and verified and cleanup success.
- The no-submit probe module has no submit API and is separate from the candidate execution route.

These correct subpaths do not clear the confirmed findings above.

## 8. R17 startup=-2147483633 investigation

The R17 build evidence identifies RenkuOS source revision 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d and candidate source checkpoint 50b6871c9a4faea472e08ed9707f46cc88d57900.

In that exact pinned source:
- headers/os/support/SupportDefs.h defines status_t as int32.
- headers/os/support/Errors.h defines B_GENERAL_ERROR_BASE as INT_MIN.
- Errors.h defines B_NOT_ALLOWED as B_GENERAL_ERROR_BASE + 15.
- The exact macro expansion is therefore -2147483633.

At the historical candidate source checkpoint 50b6871..., NativeCopySession.cpp::start() maps a non-Ready DmaLeaseResult to fail(B_NOT_ALLOWED). Its fail lambda returns the original status if stop() succeeds, or B_BUSY if cleanup fails. CandidateBootExercise.cpp stores the start result into n150_candidate_result.startup; n150-candidate-report.cpp prints that signed 32-bit value. The source path can therefore emit the photographed number from B_NOT_ALLOWED without any integer conversion trick.

This proves the numeric status symbol and a specific source-level flattening path. It does not prove which internal DmaLeaseResult or predecessor/provider guard fired on the physical laptop. The owner report is explicitly a manual transcription from a photograph; the original TXT was not provided, and the photographed report does not bind the run to the ISO SHA. R17-BUILD.txt records an expected ISO hash, but it does not prove that this exact image was the one booted for the photo.

Conclusion: **AMBIGUOUS_HISTORICAL_STATUS** at the physical guard/stage level. The numeric value is exactly B_NOT_ALLOWED in the pinned error domain. The precise physical guard remains unknown. The next separately authorized report must capture firstFailure, failureStage, nativeStatus and cleanupStatus before cleanup and preserve their provenance. The phase prior_tree narrows the location but does not choose among the possible early guards. prior_AW=unknown does not prove an AW conflict or malformed predecessor.

## 9. Existing host coverage and CP37 execution status

The full host runner is experiments/run002/run-host-tests.sh. It compiles C++17 with -Wall -Wextra -Werror and UBSan, then executes the existing C++/Python unit and review suites.

Relevant tests inspected:
- tests/run002_platform_evidence.cpp: v1/v2 sizes and offsets, first-failure latch, independent cleanup status, early DMA quarantine, invalid enum/version/size/reserved/status checks and a hardware-pass success control.
- tests/run002_candidate_status.cpp: outcome gating, submission/verification mask validation and forged HARDWARE_PASSED rejection.
- tests/run002_vtd_predecessor.cpp: synthetic predecessor snapshot/decode/re-read refusal paths.

The exact full-suite command is:

    bash experiments/run002/run-host-tests.sh

**CP37 host test result: NOT RUN.** The current execution environment has no repository worktree and the GitHub clone failed at DNS resolution. No test count, pass count, fail count or skip count is claimed. CP36 Run #24's prior host PASS is qualification of the earlier CP36 source SHA, not CP37 test evidence.

No native source or test source was changed in this checkpoint. No native build was run. No CI, Live workflow, QEMU, installation or physical action was started.

## 10. Required next engineering checkpoint

When a working checkout of this exact branch is available, the next safe coding step is to add narrow host regressions first:

1. Construct BLOCKED, FAILED and QUARANTINED v2 snapshots with no firstFailure and assert rejection.
2. Exercise Platform46d4 describe/retain refusals through the provider callback and assert the exact immutable typed tuple.
3. Preserve the original NativeCopySession failure status even if stop() fails; assert cleanupStatus remains separate.
4. Carry a distinct maybe-published/uncertain result from CopyJob through CandidateBootExercise and Run002ReportDriver; assert GPU_UNCERTAIN without falsely setting the definite submitted mask.
5. Require diagnosticsV2 during candidate profile qualification and test a provider missing that callback.
6. Round-trip a synthetic v2 status through the actual report merge/validator and CLI formatting.
7. Correct the misleading v1 line label.

Do not modify admission rules, EFI/DMAR validation, VT-d ownership checks, mapping, register transition requirements or quarantine behavior. Run the entire host suite after source/test edits. Because these are native-source/report-path changes, any implementation change must then use the existing single serial native workflow once and independently inspect its artifact.

## 11. Remaining unknowns and disposition

- Exact physical R17 guard remains unknown because the owner evidence is a photo transcription and lacks the raw TXT/loaded image SHA.
- CP37 full host suite has not been run in this execution environment.
- Provider-to-CLI and uncertain-dispatch fixes are not implemented or qualified.
- Physical attach, live VT-d owner acquisition, BCS0 publication/retirement, GPU rendering, acceleration, Iris/Mesa and hardware video decode remain outside this audit and unproven.

**Disposition:** This audit identifies real diagnostic defects. CP37 is not complete until the missing offline host coverage/fixes are implemented and qualified. RUN002 remains OPEN; R17 remains FAILED.


## 12. Critical source line index

The following line references are to the audited branch source at HEAD 00e09760fa053127b22c5089fbd12a74d5f7223c. They are provided to make each producer/consumer claim directly reviewable.

| Source path | Function / declaration | Relevant lines | Diagnostic significance |
|---|---|---:|---|
| experiments/run002/kernel/FirstFailure.h | n150_latch_first_failure | 6–20 | Immutable first-failure tuple and input range checks |
| experiments/run002/kernel/PlatformEvidence.h | v1 structure and enum declarations | 27–175 | v1 prefix and symbolic stage/failure/DMA/GPU/verification/outcome values |
| experiments/run002/kernel/PlatformEvidence.h | n150_platform_status_v2 and static assertions | 178–207 | v2 extension, 112-byte layout and field offsets |
| experiments/run002/kernel/PlatformEvidence.h | n150_valid_platform_status_v2 | 209–250 | Cross-field validation; terminal-failure missing-cause gap |
| experiments/run002/kernel/Platform46d4.cpp | describe | 67–112 | Early platform discovery/profile refusals without typed latch |
| experiments/run002/kernel/Platform46d4.cpp | retain | 114–130 | Early owner/scanout retain refusals without typed latch |
| experiments/run002/kernel/Platform46d4.cpp | grant | 132–188 | Typed grant rejection helper and DMAR/EFI/aperture checks |
| experiments/run002/kernel/Platform46d4.cpp | reserved | 189–214 | Typed predecessor reservation/EFI/VM ownership refusals |
| experiments/run002/kernel/Platform46d4.cpp | park / parked / unpark | 216–247 | Bool-only park/unpark refusals and cleanup state |
| experiments/run002/kernel/Platform46d4.cpp | failure / dmaState / cleanup | 259–277 | Separate firstFailure, DMA transition and cleanup callbacks |
| experiments/run002/kernel/Platform46d4.cpp | diagnostics / diagnosticsV2 / ops | 292–329 | v1/v2 publication and initial field values |
| experiments/run002/kernel/NativeTranslatedDma.cpp | bootCoverageFailure / predecessorFailure | 17–54 | Enum translation for EFI coverage and predecessor parser |
| experiments/run002/kernel/NativeTranslatedDma.cpp | readPrior | 93–166 | Predecessor range, EFI inventory, reservation, mapping, read and unmap guards |
| experiments/run002/kernel/NativeTranslatedDma.cpp | matchPrior | 168–188 | Prior tree reread, drift and first-failure behavior |
| experiments/run002/kernel/NativeTranslatedDma.cpp | latchFailure / setDmaState / reportCleanup | 191–210 | Local latch and separate provider callback publication |
| experiments/run002/kernel/NativeTranslatedDma.cpp | acquire | 252–357 | Lease, profile, grant, policy, DRHD, arm, EFI, reservation, allocation, predecessor and N150_ARMED guards |
| experiments/run002/kernel/NativeTranslatedDma.cpp | seal | 389–442 | Pre-activation checks, parking, attempted/active/quarantine register transition |
| experiments/run002/kernel/NativeTranslatedDma.cpp | drop / release | 444–510 | Restore/unpark/discard and retained cleanup/quarantine paths |
| experiments/run002/kernel/NativeCopySession.cpp | start / stop | 33–107 | Local session startup refusals, failure lambda and independent cleanup |
| experiments/run002/kernel/CandidateVendorProfile.cpp | qualified | 66–104 | Provider/profile failure collapse and missing diagnosticsV2 requirement |
| experiments/run002/kernel/CandidateEngineOwner.cpp | start | 32–36 | Missing inspect callback admission refusal |
| experiments/run002/kernel/NativeCopyController.cpp | inspect | 35–56 | Owner, scanout, DMA policy, PAT/cache and GGTT preflight |
| experiments/run002/CopyJob.cpp | preflight | 19–45 | Required callback, identity, DMA, scanout, GGTT, power/cache/BCS gates |
| experiments/run002/CopyJob.cpp | prepare | 47–94 | Job state, pattern, GGTT plan, pinned allocation, stage, CSB and reserve checks |
| experiments/run002/CopyJob.cpp | submit | 97–145 | Definite publication, uncertain publication and definite pre-publication refusal |
| experiments/run002/PinnedCopyMemory.cpp | allocatePinnedCopy | 44–87 | Hold, create_area, map pages, PPGTT and cleanup refusals |
| experiments/run002/kernel/CandidateBootExercise.cpp | verifyOperation | 20–39 | Prepare, deadline/shutdown, submit and possible-publication result propagation |
| experiments/run002/kernel/CandidateBootExercise.cpp | launch / report | 41–123 | Boot result creation, definite submitted/verified masks, cleanup and outcome |
| experiments/run002/owner/DisplayPublisher.inc | openOwnedPanel | 47–67 | Actual boot-time start_once trigger after successful display attach |
| experiments/run002/kernel/Run002ReportDriver.cpp | reportControl, v2 ioctl | 37–90 | Provider snapshot + candidate merge + v2 validation + user copy |
| experiments/run002/kernel/Run002ReportDriver.cpp | legacy/v1 and candidate result ioctl | 91–139 | Separate v1 and legacy report reads |
| experiments/run002/kernel/n150-candidate-report.cpp | main | 9–66 | CLI v1/v2 reads, v2 validation, status output and misleading legacy label |
| experiments/run002/VtdPredecessor.cpp | Walk::root / page / node | 11–95 | Synthetic predecessor tree parse refusal guards |
| experiments/run002/VtdPredecessor.cpp | snapshotVtdPredecessor / matchVtdPredecessor | 103–139 | Input checks, parse and immutable reread |
| tests/run002_platform_evidence.cpp | main | 8–127 | ABI/latch/cleanup/quarantine/validator controls |
| tests/run002_candidate_status.cpp | main | 6–35 | Legacy candidate status and false-success controls |
| tests/run002_vtd_predecessor.cpp | main | 61–142 | Synthetic predecessor refusal and reread cases |

This index is intentionally tied to the audited tree SHA. Recompute line numbers if the branch source changes before a follow-on implementation.


## CP37-B implementation disposition — source changes prepared, qualification pending

This section supersedes the earlier "required next engineering checkpoint" as a statement of implementation status. It does not supersede the audit evidence or original CP37-A findings.

- **CP37-01 — FIXED:** n150_valid_platform_status_v2() now requires a typed first-failure tuple for terminal BLOCKED/FAILED/QUARANTINED states, while preserving valid initial NOT_RUN and early typed predecessor quarantine. Regression: tests/run002_platform_evidence.cpp.
- **CP37-02 — FIXED:** Platform46d4::describe() and retain() now latch existing typed codes/stages with the exact native status. Display release failure is stored as cleanup, and cannot overwrite an earlier cause. Production helper is n150_refuse_first_failure() in FirstFailure.h; regression exercises immutable provider-style refusals in tests/run002_platform_evidence.cpp.
- **CP37-03 — FIXED for the provider-present path:** CandidateVendorProfile::qualified() preserves describe/translation status, validates the full callback set through CandidateContractGate.h, and requires legacy diagnostics, diagnosticsV2 and latchFailure. Regression: tests/run002_cp37_report_state.cpp exercises the production gate; tests/run002_report_cli.py asserts exact raw status propagation and v2 admission. Residual boundary: if get_module(RENKU_N150_PLATFORM_CONTRACT) itself fails, no provider instance exists to retain/serve a typed v2 tuple; the exact returned module-loader status is preserved as startup.
- **CP37-04 — FIXED:** CopyJob::submit() now returns appended internal JobStatus::PublicationUncertain for a dispatch that may have published but did not prove publication. CandidateBootExercise propagates that status independently of submitted/verified masks. CandidateReportState.h, shared by the report ioctl and host test, maps this to GPU_UNCERTAIN; a definite submit followed by poll quarantine remains GPU_PUBLISHED; proven retirement is GPU_RETIRED. Regression: tests/run002_cp37_report_state.cpp and tests/run002_candidate_status.cpp.
- **CP37-05 — FIXED for NativeCopySession startup paths:** DmaSession::failStart() invokes the first-failure callback before cleanup. NativeCopySession records typed causes for local lease/profile/power/wake/cache/MMIO refusals and keeps cleanupStatus separate. CandidateBootExercise adds a fallback typed owner-start cause only if a more precise provider/session cause has not already latched. Regression: tests/run002_session_failure.cpp.
- **CP37-06 — IMPROVED; bounded residual remains:** NativeTranslatedDma policy/hold/map and restore/unpark route loss now latch existing typed codes; Platform46d4 park/unpark stores specific codes where it has a raw status. Lower bool-only subordinate callbacks still cannot expose an exact native status and therefore use an existing generic typed category; no new codes or permissive fallback were introduced.
- **CP37-07 — FIXED:** v2 validation now rejects terminal failures without causes, inconsistent cleanup/quarantine, GPU_UNCERTAIN without its typed state, false GPU_NONE/verification combinations, active DMA terminal states and success without complete gates. Tests: tests/run002_platform_evidence.cpp; production merge cases in tests/run002_cp37_report_state.cpp.
- **CP37-08 — FIXED:** CLI now prints the legacy 64-byte prefix as platform_v1 and the typed 112-byte extension separately as platform_v2. Regression: tests/run002_report_cli.py.
- **CP37-09 — FIXED at the production-helper boundary; runtime ioctl execution remains CI/platform-specific:** the real report merge is extracted to CandidateReportState.h, called by Run002ReportDriver and directly by its host regression. The host round-trip preserves provider first-failure, native/cleanup, uncertain/published/retired, verification and outcome fields. CLI label and CandidateVendorProfile raw-status/callback requirements are asserted by Python source tests. A full Haiku device ioctl + process execution is not runnable on the Linux host runner; its production helper and formatter contract are covered separately.

**ABI confirmation:** n150_platform_status remains 64 bytes; n150_platform_status_v2 remains 112 bytes with existing offsets; n150_candidate_result remains 56 bytes. Internal JobStatus is append-only. No firmware API, RenkuOS pin, memory admission or ownership rule was relaxed.

**Host/native qualification:** pending the single push-triggered n150.yml run for the final CP37-B source commit. No PASS is claimed until the job logs and artifact have been inspected.
