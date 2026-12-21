# CP37 — pre-submit failure matrix

**Audited branch HEAD:** 00e09760fa053127b22c5089fbd12a74d5f7223c  
**Scope:** reachable refusal families before definite GPU command publication; cleanup continuations included  
**Count:** 38 grouped refusal families (M01–M38), plus positive/negative controls (M39–M40)  
**Evidence rule:** rows describe current source behavior; they do not attribute the physical R17 refusal to any particular guard.

## Interpretation rules

- A typed code/stage is shown only when the inspected producer actually latches it. "No typed latch" means the terminal v2 snapshot may still contain firstFailure=NONE, failureStage=NONE, nativeStatus=0.
- A native status and cleanup status are separate. If the branch returns only bool/Preflight/JobStatus, the raw native status is not available at that producer.
- On a failed path before definite publication, submitted and verified masks remain zero. Verification is NOT_RUN if the exercise never started; otherwise it is NONE until actual verification completes.
- Terminal outcome depends on launch classification and cleanup: BLOCKED when classified blocked and nothing was submitted; FAILED for other non-quarantined failures; QUARANTINED when custody/cleanup is retained or uncertain.
- Cleanup success may set cleanupStatus=OK but must not clear firstFailure/nativeStatus. Cleanup failure must not overwrite the first tuple.
- A DMA quarantine before BCS submission is compatible with GPU_NONE and NOT_RUN/BLOCKED. A dispatch quarantine after possible publication is not compatible with GPU_NONE.

## Reachable refusal families

| ID | Source guard / function | First failure and stage | Native status / cleanup status | DMA state and quarantine | Submission / verification / outcome | Host coverage |
|---|---|---|---|---|---|---|
| M01 | DisplayPublisher.inc::openOwnedPanel — panel owner claim, n150_open or attach fails before start_once | Exercise has not started; no candidate firstFailure expected | Raw panel/open status; candidate cleanup not started | No candidate DMA; no candidate quarantine | No candidate command; verification NOT_RUN; candidate result remains NOT_RUN | No host integration fixture for display-trigger refusal |
| M02 | CandidateBootExercise::launch — profile get_module fails | No typed firstFailure; stage NONE | get_module result stored in startup; provider was not acquired or unavailable | No DMA; no quarantine | Masks 0/0; BLOCKED in launch's initial blocked classification; v2 availability may fail with provider | Candidate status validates result shape only; no get_module failure fixture |
| M03 | CandidateVendorProfile::qualified — already-held/shutdown; missing provider/callback; describe refusal; invalid profile; translation refusal/incomplete handoff | No latch for the early profile branches; expected current tuple may remain NONE/NONE/0 | B_BUSY/B_NOT_SUPPORTED or underlying provider result collapsed to B_NOT_SUPPORTED; module put is the only normal cleanup | No DMA acquire; quarantine only if a separate owner release becomes uncertain | Masks 0/0; BLOCKED; verification NONE | No qualified-provider refusal-to-firstFailure integration fixture |
| M04 | CandidateBootExercise::launch — CandidateEngineOwner allocation fails | No typed firstFailure; stage NONE | B_NO_MEMORY in startup; teardown B_OK if no owner exists | No DMA | Masks 0/0; FAILED under current blocked classifier | No injected allocation failure in exercise fixture |
| M05 | CandidateEngineOwner::start — platform inspect callback absent | No typed firstFailure; stage NONE | B_NOT_ALLOWED | No DMA acquire | Masks 0/0; BLOCKED | No explicit missing-inspect fixture |
| M06 | NativeCopySession::start — already active or heldAndPowered/exclusiveBcs0 callback absent | No typed firstFailure; stage NONE | B_BUSY or B_NOT_ALLOWED; if already active, existing owner stays resident | No new transition; no cleanup of an already active owner by this guard | New attempt masks 0/0; FAILED/BLOCKED by caller classification | No direct NativeCopySession early-guard test in the runner |
| M07 | NativeTranslatedDma::acquire — already retained, incomplete translated handoff, identity/scope retain refusal | LEASE_BUSY / ACQUIRE_LEASE; HANDOFF_INCOMPLETE / ACQUIRE_LEASE; IDENTITY_LEASE_REJECTED / ACQUIRE_LEASE | B_BUSY, B_NOT_SUPPORTED, B_NOT_ALLOWED; cleanup B_OK if nothing retained, otherwise independent owner release result | NOT_STARTED before retention; partially retained scope stays held until release is proven | Masks 0/0; BLOCKED or QUARANTINED if cleanup cannot discharge custody | Some lower-level lease tests; no exact firstFailure+cleanup producer/CLI tuple fixture |
| M08 | NativeTranslatedDma::acquire — incomplete profile/details, route lost, platform grant refused | PROFILE_INCOMPLETE / ACQUIRE_PROFILE; ROUTE_LEASE_LOST / ACQUIRE_PROFILE; provider's exact N150_FAIL_* / ACQUIRE_GRANT | B_BAD_DATA/B_NOT_ALLOWED or raw grant status; cleanup independent | NOT_STARTED or retained-but-not-transitioned; quarantine if release uncertain | Masks 0/0; BLOCKED or QUARANTINED | Provider fixtures exist for selected cases; no complete typed report round-trip |
| M09 | NativeTranslatedDma::acquire/buildPolicy — invalid host window/domain/aperture or protected-memory policy refusal | INVALID_HOST_WINDOW, INVALID_DOMAIN, INVALID_APERTURE, MEMORY_POLICY_REJECTED / ACQUIRE_GRANT or ACQUIRE_POLICY as called | B_BAD_VALUE or B_NOT_ALLOWED; cleanup independent | NOT_STARTED; any retained scope must be discharged or retained/quarantined | Masks 0/0; BLOCKED or QUARANTINED | Admission/policy tests cover selected conditions; no typed provider-to-CLI assertions |
| M10 | NativeTranslatedDma::acquire — DRHD window invalid, route lost or VM-owned | DRHD_WINDOW_INVALID, ROUTE_LEASE_LOST, DRHD_VM_OWNED / DRHD_WINDOW | B_BAD_VALUE or B_NOT_ALLOWED; cleanup independent | NOT_STARTED; no successful DRHD mapping retained | Masks 0/0; BLOCKED | Some DMA/lease fixtures; no per-guard typed report fixture |
| M11 | NativeTranslatedDma::acquire — DRHD mapping failed or returned null | DRHD_MAP_FAILED or DRHD_MAP_NULL / DRHD_MAPPING | Raw mapping status or B_BAD_DATA; cleanup releases earlier mapping or records failure independently | NOT_STARTED; quarantine only if cleanup/ownership cannot be proven | Masks 0/0; BLOCKED or QUARANTINED | Mapping primitive tests exist; no end-to-end typed mapping failure fixture |
| M12 | NativeTranslatedDma::acquire — register lease arm refused | REGISTER_ARM_REJECTED / DRHD_ARM | B_NOT_ALLOWED; cleanup independent | NOT_STARTED; no translated transition active | Masks 0/0; BLOCKED | VTD register tests cover primitive state; no Platform46d4 report assertion |
| M13 | NativeTranslatedDma::acquire — BootCoverage is not CoveredOnly | EFI_MISSING, EFI_INVALID, WRONG_SCOPE, DEVICE_OVERLAP, RMRR_MISSING, SCANOUT_MISSING, BAD_SCANOUT, PRIOR_ROOT_NOT_IN_EFI or PREDECESSOR_INVALID / PRIOR_COVERAGE | Current acquisition caller uses B_NOT_ALLOWED for coverage refusal; cleanup independent | NOT_STARTED; held scope released only on proof | Masks 0/0; BLOCKED or QUARANTINED | Historical ledger/replay covers modeled categories; no v2 producer-to-CLI assertion |
| M14 | NativeTranslatedDma::acquire — predecessor root range invalid or overlaps aperture | PRIOR_ROOT_INVALID_RANGE / PRIOR_RESERVATION; PRIOR_ROOT_IN_APERTURE / PRIOR_RESERVATION | B_BAD_VALUE or B_NOT_ALLOWED; cleanup independent | NOT_STARTED; no predecessor transition | Masks 0/0; BLOCKED | No direct NativeTranslatedDma acquire fixture for these wrapper paths |
| M15 | NativeTranslatedDma::acquire and Platform46d4::reserved — root/table absent from inventory/reservation, VM-owned, range refused or route lost | Existing TABLE_NOT_IN_INVENTORY, TABLE_NOT_RESERVED, TABLE_VM_OWNED, ROUTE_LEASE_LOST or PRIOR_ROOT_NOT_RESERVED at the caller stage / callback stage | Usually B_NOT_ALLOWED from reservation interface; provider callback may latch its more specific code first; cleanup independent | NOT_STARTED; no DMA transition; partially held owner retained until release is proven | Masks 0/0; BLOCKED or QUARANTINED | Reservation unit suites cover parts of policy; missing firstFailure/cleanup report pairing |
| M16 | NativeTranslatedDma::acquire — host exclusion capacity exhausted or root already preserved | PRIOR_ROOT_EXCLUSION_CAPACITY / PRIOR_EXCLUSION; PRIOR_ROOT_ALREADY_PRESERVED / PRIOR_PRESERVED | B_BAD_VALUE or B_NOT_ALLOWED; cleanup independent | NOT_STARTED | Masks 0/0; BLOCKED | No explicit translated-acquire fixture |
| M17 | NativeTranslatedDma::acquire — predecessor image/page allocation fails | PREDECESSOR_ALLOCATION / PRIOR_ALLOCATION | B_NO_MEMORY; cleanup removes prior resources where proven | NOT_STARTED; quarantine only if cleanup/ownership becomes uncertain | Masks 0/0; BLOCKED or QUARANTINED | No injected allocation failure through provider/native acquisition |
| M18 | NativeTranslatedDma::readPrior — invalid root/area/range/alignment/aperture or denied protected range | TABLE_ADDRESS_INVALID or existing exact range/refusal code / PRIOR_TABLE_READ | B_BAD_VALUE or B_NOT_ALLOWED; cleanup independent | NOT_STARTED; any mapping must be removed before release | Masks 0/0; BLOCKED | Parser InvalidInput/InvalidPage is covered; acquisition wrapper is not |
| M19 | NativeTranslatedDma::readPrior and Platform46d4::reserved — EFI inventory invalid/missing or root/table reservation denied/VM owned | EFI_MISSING, EFI_INVALID, TABLE_NOT_IN_INVENTORY, TABLE_NOT_RESERVED, TABLE_VM_OWNED / PRIOR_TABLE_READ or callback-selected stage | B_ENTRY_NOT_FOUND, B_BAD_DATA or B_NOT_ALLOWED; cleanup independent | NOT_STARTED; no DMA switch | Masks 0/0; BLOCKED | Predecessor parser tests do not exercise EFI inventory producer |
| M20 | NativeTranslatedDma::readPrior — predecessor page map failure or null mapping | TABLE_MAP_FAILED or TABLE_MAP_NULL / PRIOR_TABLE_READ | Raw map status or B_BAD_DATA; delete any created area; failed unmap separately recorded | NOT_STARTED; if revoke/unmap cannot be proved, retain/quarantine ownership | Masks 0/0; BLOCKED or QUARANTINED | Mapping primitives covered partially; no combined wrapper error/cleanup test |
| M21 | NativeTranslatedDma::readPrior — route lost after map, unmap failed or route lost after unmap | ROUTE_LEASE_LOST or TABLE_UNMAP_FAILED / PRIOR_TABLE_READ | B_NOT_ALLOWED or raw unmap status; cleanupStatus independent | NOT_STARTED; uncertain mapping/owner stays held or quarantined | Masks 0/0; BLOCKED or QUARANTINED | No paired route-loss/unmap-failure diagnostic fixture |
| M22 | VtdPredecessor snapshot/decode — invalid input/root/page, unsupported host width or reader failure | TABLE_ADDRESS_INVALID or PREDECESSOR_READ_FAILED / PRIOR_TABLE_READ or PRIOR_TREE_DECODE | B_BAD_DATA or the underlying read status; cleanup independent | NOT_STARTED; no switch and no GPU publication | Masks 0/0; BLOCKED | run002_vtd_predecessor covers synthetic invalid input/page/read |
| M23 | VtdPredecessor decode — foreign root/context entry or invalid root/context pointer | ROOT_FOREIGN_ENTRY, ROOT_POINTER_INVALID, CONTEXT_FOREIGN_ENTRY, CONTEXT_POINTER_INVALID / PRIOR_TREE_DECODE | B_BAD_DATA; cleanup independent | NOT_STARTED | Masks 0/0; BLOCKED | run002_vtd_predecessor covers each category |
| M24 | VtdPredecessor decode — unsupported old AW, reserved context bits, large page or invalid walk entry | OLD_AW_UNSUPPORTED, CONTEXT_RESERVED_BITS, LARGE_PAGE_UNSUPPORTED, WALK_ENTRY_INVALID / PRIOR_TREE_DECODE | B_BAD_DATA; cleanup independent | NOT_STARTED | Masks 0/0; BLOCKED | run002_vtd_predecessor covers each category |
| M25 | VtdPredecessor decode — cycle/alias, table-count limit or invalid depth | TREE_CYCLE_OR_ALIAS, TOO_MANY_TABLES, TREE_DEPTH_INVALID / PRIOR_TREE_DECODE | B_BAD_DATA; cleanup independent | NOT_STARTED | Masks 0/0; BLOCKED | run002_vtd_predecessor covers cycle/count/depth |
| M26 | VtdPredecessor match/re-read — second read fails or immutable image changes | PREDECESSOR_READ_FAILED or TREE_CHANGED / PRIOR_TREE_RECHECK | B_BAD_DATA or read status; cleanup independent | NOT_STARTED before arm; if drift is detected after attachment/transition, restore or quarantine according to actual register/owner state | Masks 0/0 before publication; BLOCKED or QUARANTINED | run002_vtd_predecessor covers changed reread and second-read failure |
| M27 | NativeTranslatedDma::seal — no attach, verification/policy not ready, wrong state or no protected pending pages | MEMORY_POLICY_REJECTED or ROUTE_LEASE_LOST / DMA_TRANSITION; some guard paths currently return false without a distinct latch | B_NOT_ALLOWED or B_BAD_VALUE; cleanup independent | Prior state remains NOT_STARTED/ARMED; never report ACTIVE without activation | Masks 0/0; BLOCKED | No complete seal refusal-to-v2 fixture |
| M28 | NativeTranslatedDma::seal — scanout or predecessor revalidation fails | SCANOUT_REVALIDATION or an earlier already-latched predecessor error / DMA_TRANSITION | B_NOT_ALLOWED or preserved original status; cleanup independent | NOT_STARTED/ARMED before activation; post-activation path restores or quarantines | Masks 0/0; BLOCKED or QUARANTINED | Unit tests cover some scanout/predecessor logic; no provider/report round trip |
| M29 | NativeTranslatedDma::seal — image preparation fails | TABLE_IMAGE_PREPARE / DMA_TRANSITION | Exact image-preparation status; cleanup independent | NOT_STARTED/ARMED; no register activation | Masks 0/0; BLOCKED | No specific provider report fixture |
| M30 | NativeTranslatedDma::seal — table sync fails or prepared image mismatches AW/scanout contract | TABLE_SYNC_FAILED or SCANOUT_REVALIDATION / DMA_TRANSITION | B_BAD_DATA or exact sync status; cleanup independent | NOT_STARTED/ARMED; no command publication | Masks 0/0; BLOCKED | No typed image-sync/mismatch round-trip fixture |
| M31 | NativeTranslatedDma::seal and Platform46d4::park — route, picture or engine parking refusal | ENGINE_PARK_REJECTED / DMA_TRANSITION is the current generic mapping; provider bool callback carries no specific status | B_NOT_ALLOWED from seal caller; cleanup later independent | DMA NOT_STARTED; display/engine ownership retained when unpark/release uncertain | Masks 0/0; BLOCKED or QUARANTINED | No park-refusal plus cleanup test |
| M32 | NativeTranslatedDma::seal — register activation definitely refused or returns uncertain/quarantined state | REGISTER_TRANSITION_REFUSED or REGISTER_TRANSITION_UNCERTAIN / DMA_TRANSITION | B_NOT_ALLOWED or B_BUSY; cleanup status independent | ATTEMPTED; uncertain case becomes DMA_QUARANTINED, ownership retained | Masks 0/0; BLOCKED or QUARANTINED; GPU NONE | VTD register primitive tests cover transition; no full provider/report fixture |
| M33 | NativeTranslatedDma after activation — scanout/prior tree revalidation fails | SCANOUT_REVALIDATION or preserved earlier first failure / DMA_TRANSITION | B_NOT_ALLOWED or original status; restore/cleanup independently reported | ACTIVE, then RESTORED only on proven restore; otherwise QUARANTINED | Masks 0/0; BLOCKED or QUARANTINED; GPU NONE | No post-activation typed-v2 CLI fixture |
| M34 | NativeCopySession::start after DMA acquire — invalid epoch/power, wake acquisition, exclusive BCS0, cache open or MMIO open fails | No typed firstFailure currently for local session failures; stage may remain NONE unless DMA had already latched a cause | Local B_NOT_ALLOWED or raw wake/cache/MMIO status; stop failure returns B_BUSY; cleanupStatus separate | DMA state as reached; if release uncertain owner remains retained/quarantined | Masks 0/0; BLOCKED/FAILED or QUARANTINED | No direct NativeCopySession injected startup/cleanup test |
| M35 | NativeCopyController::inspect / CopyJob::preflight — missing owner/inspect, wrong SKU, DMA/scanout/GGTT/power/cache/BCS/retirement prerequisites | Preflight enum or false return only; no unique platform firstFailure is latched at this layer | No stable raw nativeStatus exported; cleanup only if resources already acquired | No new DMA transition; fail-closed | Masks 0/0; BLOCKED | Existing job/preflight fixtures cover individual admission controls, not typed report |
| M36 | CopyJob::prepare — lock/lifetime/client/resource state, pattern qualification, GGTT plan/owner or lifetime reservation fails | No dedicated firstFailure code/stage from this layer | JobStatus Busy/Blocked/Exhausted; nativeStatus not exported by this layer | No command publication; cleanup independent | Masks 0/0; BLOCKED/FAILED or QUARANTINED if cleanup cannot finish | run002_job and run002_job-extra cover portions; no provider-to-CLI report fixture |
| M37 | CopyJob::prepare / PinnedCopyMemory — pinned allocation/map/PPGTT/staging/CSB/ring/sync/reserveAndStage fails; pre-submit cancellation or definite dispatch refusal | No dedicated platform firstFailure code/stage is produced by these queue-local branches | Raw area/map statuses are reduced to JobStatus; cleanup result separate | No command definitely published; if publication cannot be ruled out, retain/quarantine rather than release | Masks 0/0; GPU NONE only when non-publication proven; BLOCKED/FAILED/QUARANTINED | Pinned/job/dispatch suites cover pieces; no complete exercise/report round trip |
| M38 | CopyJob::submit dispatch returns Quarantined after publication may have occurred | No distinct firstFailure is currently latched; GPU state is derived incorrectly from definite submitted mask | JobStatus::Quarantine; queue sets fEverPublished=true; cleanup must retain resources | DMA/owner quarantine as dictated by cleanup; GPU publication is UNCERTAIN, not proven absent | Current code can emit submitted=0 and GPU_NONE; required v2 GPU_UNCERTAIN with verified=0 and QUARANTINED outcome | Missing dispatch-uncertain → exercise → report regression |

## Controls

| ID | Control | Required behavior | Existing coverage |
|---|---|---|---|
| M39 | Successful acquire/seal/submit/retirement/verification control | HARDWARE_PASSED only when both operations are definitely submitted and verified, DMA is restored, display/picture gates pass and cleanup succeeds; definite masks remain independent and truthful | CandidateBootResult and v2 validator have unit gates; no CP37 provider-to-CLI round trip; no physical success evidence |
| M40 | NOT_RUN and malformed/contradictory status negative control | NOT_RUN remains distinct from BLOCKED/FAILED; a failed pre-submit path has no submission/verification; malformed or contradictory v2 is rejected, never normalized into success | Existing candidate/platform tests cover parts; missing terminal failure with absent firstFailure and uncertain-publication mismatch |

## Matrix accounting

M01–M37 are grouped refusal families that should not definitely publish a GPU command. Some can end QUARANTINED because DMA/platform ownership cleanup is uncertain. M38 is deliberately separate: dispatch may already have published, so it is not a conventional pre-submit refusal and must not be serialized as GPU_NONE. The count is grouped families, not a claim that the source has only 38 individual boolean predicates.

The matrix uses existing failure enums only. Where the source currently lacks a latch, the matrix records that diagnostic defect instead of inventing a code. It intentionally excludes physical addresses, IOVAs, page-table contents and firmware-private memory data.

**Coverage disposition:** existing unit tests cover meaningful subcomponents, especially predecessor parsing and latch invariants. They do not prove the full producer-to-CLI round trip. CP37 host execution remains NOT RUN because the checkout is unavailable in this execution environment.


## Exact source locations for matrix IDs

All paths and line ranges refer to the audited source tree. Conditions are the branch predicates summarized in the matching matrix row.

| ID | Exact source file and function | Guard / branch lines |
|---|---|---:|
| M01 | experiments/run002/owner/DisplayPublisher.inc — claimPanelOwner, openOwnedPanel | 12–26, 47–67 |
| M02 | experiments/run002/kernel/CandidateBootExercise.cpp — launch | 57–60 |
| M03 | experiments/run002/kernel/CandidateVendorProfile.cpp — qualified | 66–85 |
| M04 | experiments/run002/kernel/CandidateBootExercise.cpp — launch | 61–67 |
| M05 | experiments/run002/kernel/CandidateEngineOwner.cpp — start | 32–36 |
| M06 | experiments/run002/kernel/NativeCopySession.cpp — start | 33–43 |
| M07 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire | 252–269 |
| M08 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire | 277–288 |
| M09 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire, buildPolicy | 289–296; 212–240 |
| M10 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire | 297–306 |
| M11 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire | 307–312 |
| M12 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire | 313–315 |
| M13 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire, bootCoverageFailure | 17–32, 319–324 |
| M14 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire | 324–329 |
| M15 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire, readPrior; Platform46d4::reserved | 328–330; 131–134; Platform46d4.cpp 189–214 |
| M16 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire | 330–335 |
| M17 | experiments/run002/kernel/NativeTranslatedDma.cpp — acquire | 336–338 |
| M18 | experiments/run002/kernel/NativeTranslatedDma.cpp — readPrior | 93–116 |
| M19 | experiments/run002/kernel/NativeTranslatedDma.cpp — readPrior; Platform46d4::reserved | 119–134; Platform46d4.cpp 189–214 |
| M20 | experiments/run002/kernel/NativeTranslatedDma.cpp — readPrior | 135–147 |
| M21 | experiments/run002/kernel/NativeTranslatedDma.cpp — readPrior | 149–165 |
| M22 | experiments/run002/VtdPredecessor.cpp — snapshotVtdPredecessor, Walk::page; NativeTranslatedDma::predecessorFailure | VtdPredecessor.cpp 49–70, 103–117; NativeTranslatedDma.cpp 33–54, 343–349 |
| M23 | experiments/run002/VtdPredecessor.cpp — Walk::root | 11–25 |
| M24 | experiments/run002/VtdPredecessor.cpp — Walk::root, Walk::node | 27–37, 84–93 |
| M25 | experiments/run002/VtdPredecessor.cpp — Walk::page, Walk::node | 49–70, 72–95 |
| M26 | experiments/run002/VtdPredecessor.cpp — matchVtdPredecessor; NativeTranslatedDma::matchPrior | VtdPredecessor.cpp 119–139; NativeTranslatedDma.cpp 168–188 |
| M27 | experiments/run002/kernel/NativeTranslatedDma.cpp — hold, map, seal initial checks | 371–401 |
| M28 | experiments/run002/kernel/NativeTranslatedDma.cpp — seal, matchPrior | 399–413 |
| M29 | experiments/run002/kernel/NativeTranslatedDma.cpp — seal, fImage.prepare | 402–405 |
| M30 | experiments/run002/kernel/NativeTranslatedDma.cpp — seal, syncPinnedVtdTables and post-stage revalidation | 406–413 |
| M31 | experiments/run002/kernel/NativeTranslatedDma.cpp — seal; Platform46d4.cpp — park/unpark | NativeTranslatedDma.cpp 414–419; Platform46d4.cpp 216–247 |
| M32 | experiments/run002/kernel/NativeTranslatedDma.cpp — seal, VtdRegisterLease::activate result | 420–433 |
| M33 | experiments/run002/kernel/NativeTranslatedDma.cpp — seal, drop | 435–470 |
| M34 | experiments/run002/kernel/NativeCopySession.cpp — start, stop | 33–70, 89–107 |
| M35 | experiments/run002/kernel/NativeCopyController.cpp — inspect; experiments/run002/CopyJob.cpp — preflight | NativeCopyController.cpp 35–56; CopyJob.cpp 19–45 |
| M36 | experiments/run002/CopyJob.cpp — prepare | 47–94 |
| M37 | experiments/run002/PinnedCopyMemory.cpp — allocatePinnedCopy; experiments/run002/CopyJob.cpp — prepare/submit | PinnedCopyMemory.cpp 44–87; CopyJob.cpp 65–94, 97–145 |
| M38 | experiments/run002/CopyJob.cpp — submit; CandidateBootExercise.cpp — verifyOperation/launch; Run002ReportDriver.cpp — v2 mapping | CopyJob.cpp 129–144; CandidateBootExercise.cpp 20–39, 71–84; Run002ReportDriver.cpp 73–80 |
| M39 | experiments/run002/owner/CandidateBootResult.h — n150_finish_outcome/n150_valid_outcome; PlatformEvidence.h — pass validation | CandidateBootResult.h 26–57; PlatformEvidence.h 245–249 |
| M40 | experiments/run002/kernel/PlatformEvidence.h — n150_valid_platform_status_v2; tests/run002_platform_evidence.cpp | PlatformEvidence.h 209–250; tests/run002_platform_evidence.cpp 19–118 |

The rows intentionally group several tightly related predicates. The line references let a reviewer expand each group into individual source guards. M38 is a possible-publication quarantine, not a clean pre-submit refusal.


## CP37-B implementation disposition — source changes prepared, qualification pending

| Finding | Disposition | Production path / regression |
|---|---|---|
| CP37-01 | FIXED | PlatformEvidence.h terminal typed-cause validation; tests/run002_platform_evidence.cpp |
| CP37-02 | FIXED | Platform46d4.cpp describe/retain typed refusals via FirstFailure.h; provider-style latch controls in tests/run002_platform_evidence.cpp |
| CP37-03 | FIXED for provider-present case; module-loader absence remains an explicit boundary | CandidateVendorProfile.cpp, CandidateContractGate.h; tests/run002_cp37_report_state.cpp, tests/run002_report_cli.py |
| CP37-04 | FIXED | CopyJob.cpp → CandidateBootExercise.cpp → CandidateReportState.h → Run002ReportDriver.cpp; tests/run002_candidate_status.cpp, tests/run002_cp37_report_state.cpp |
| CP37-05 | FIXED | DmaSession.h, NativeCopySession.cpp; tests/run002_session_failure.cpp |
| CP37-06 | IMPROVED; bool-only lower hooks remain less specific | NativeTranslatedDma.cpp, Platform46d4.cpp; raw status used where exposed, existing generic categories otherwise |
| CP37-07 | FIXED | PlatformEvidence.h, CandidateReportState.h; platform and report-state regression tests |
| CP37-08 | FIXED | n150-candidate-report.cpp; tests/run002_report_cli.py |
| CP37-09 | FIXED at shared production merge/format helper boundary; no Linux runtime device ioctl | CandidateReportState.h is used by production ioctl and host test; Python tests the CLI-facing labels and profile gate |

The new host fixtures remain offline/mock-only. tests/run002_session_failure.cpp tests the shared DmaSession failure-before-cleanup primitive with mock callbacks; tests/run002_cp37_report_state.cpp invokes the exact production report merge helper. The full suite and the remote native cross-build are pending. This disposition is not a hardware acceptance.
