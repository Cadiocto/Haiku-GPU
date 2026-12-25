## 2026-12-26 · уточнение CP37-D

За последней CI #92 последовала SMAP PANIC на устройстве. После локального исправления есть [результаты хоста](CP37D-SMAP-HOST-2026-12-26.md). Допуск к BCS0 остаётся закрытым из-за возможной записи консоли GOP. Новых нативных или физических данных нет. Указания по прежним загрузкам ниже относятся к истории.

---

# CP37-D Run #68 — NativeCachePolicy V4 and full-driver continuation

Repository: Cadiocto/Haiku-GPU
Branch: fix/intel-extreme-n150
Base HEAD: 87f37e381d7c35be48797d8ce6791208ac68648d
Run #67: Actions 51447471465, SUCCESS, source HEAD 87f37e381d7c35be48797d8ce6791208ac68648d
Pinned RenkuOS: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
Target: CHUWI MiniBook X N150 / PCI 8086:46D4 / subsystem 1E50:8039
Owner physical status: Run66 remains the latest physical report; no Run68 hardware operation is authorized/performed.

## Event 0001 — Start-state reconciliation

- Current branch head was confirmed as 87f37e381d7c35be48797d8ce6791208ac68648d.
- Run67 Actions 51447471465 completed SUCCESS and ran the existing offline BCS0 stages 0–6. It was a research/state-only source update and did not implement the NativeCachePolicy fix.
- Run66 owner report remains MEMORY_POLICY_REJECTED at acquire_policy, native B_NOT_ALLOWED, cleanup 0; prior/selected AW=2, formatKnown=1; DMA NOT_STARTED; GPU submission NONE; verification NONE.
- The exact inner NativeCachePolicy predicate remains UNKNOWN because V1/V2/V3 do not record subreason or live raw cache words.

## Event 0002 — NativeCachePolicy control-flow review

Source path: CandidateBootExercise::launch → CandidateEngineOwner::start → NativeCopySession::start → NativeTranslatedDma::acquire → NativeForcewake acquire → NativeCachePolicy::open → NativeGpuMmio::open.

Run66 failed before NativeGpuMmio::open. No command was published and no DMA transition started.

The open/live branches are:
1. existing/invalid epoch or owner callback/lease;
2. BAR validation;
3. VM descriptor check at BAR+0x4000 (one shared MOCS/PAT page);
4. UC read-only mapping of that page;
5. VM descriptor check at BAR+0xb000 (L3CC page);
6. UC read-only mapping of that page;
7. owner/epoch/view check;
8. two samples of MOCS3, PAT0..PAT3 and L3CC pair;
9. same policy and selected PAT check;
10. owner recheck;
11. close/unmap; quarantine if owner or unmap cannot be proven safe.

Important correction: MOCS and PAT live on the same BAR+0x4000 page. It would be inaccurate to produce separate MOCS-map and PAT-map reasons. V4 reports MOCS/PAT mapping once and L3CC mapping once.

## Event 0003 — V4 diagnostic design

Created experiments/run002/kernel/CachePolicyEvidence.h and changed the production NativeCachePolicy source to emit a stable reason/stage/item, exact signed map/native status, VM states, two bounded sample records, owner state, selected PAT and cleanup status/first error.

Wire ABI:
- V1: 64 bytes, unchanged.
- V2: 112 bytes, unchanged.
- V3: 128 bytes, unchanged.
- V4: 248 bytes; V3 prefix/snapshot plus version/size, 104-byte diagnostic, and two reserved words. Static offsets and reserved fields are validated.

Per branch reasons distinguish BAR validation, the two VM-managed BAR pages, owner checks before/after each map, mapping failures/null views, epoch/view failures, separate MOCS3/PAT0/L3CC3 mismatches, inter-sample instability by register, no common PAT, selected PAT becoming unusable, and cleanup error.

V4 records signed mapping/native/cleanup results, VM page states, owner state, two bounded register samples, selected PAT, flags and cleanup-first-error. It does not expose BAR physical addresses, PFNs, or arbitrary memory dumps.

The V4 callback follows the retained translation owner path:
NativeCachePolicy → NativeCopySession/DmaSession → NativeTranslatedDma handoff → Platform46d4 owner lock and epoch. V4 uses a read-only report module and a new ioctl; no caller-provided string is emitted.

The first failure is immutable. Cleanup status and first cleanup error are separate. The UC mapping and fixed MOCS/PAT/L3 acceptance predicate were not loosened. No register programming was added.

## Event 0004 — Actual production open/live host mock authored

Added tests/run002_native_cache_policy.cpp, which compiles and executes the production NativeCachePolicy.cpp and injects only its external page/map/unmap/read callbacks. It does not duplicate the open/live policy as a separate model.

Test cases authored:
- success through open/live/PAT select/close;
- invalid epoch, missing owner callback and owner-not-held;
- BAR zero, alignment, size and range;
- VM descriptor conflicts for both pages;
- owner lost before and after each mapping;
- mapping failure and null returned view for both pages;
- MOCS3, PAT0 and L3CC mismatch;
- stable no-common PAT;
- PAT1..3 instability even when both UC masks are empty;
- MOCS3, PAT0 and L3CC sample instability;
- owner lost after previously successful sample, preserving quarantine;
- mapping failure plus unmap failure, followed by safe retry;
- cleanup-only failure and retry;
- transient early mapping failure followed by a clean reopen.

The test is registered in run-bcs0-host-tests.sh and run-host-tests.sh with C++17, strict warnings and UBSan. No test run is claimed yet.

## Event 0005 — Reporting and staging

Added V4 report provider/ioctl, candidate CLI output, V4 validator, report fixtures/process mocks, guest parser/classifier coverage, and CachePolicyEvidence.h staging for BCS0 and full build profiles.

Old V1/V2/V3 paths remain available. A legacy provider without V4 is represented as cache_policy_v4=unavailable; new V4 reports are validated for exact version/size, reserved words, typed reason/stage/item, consistency and snapshot linkage.

## Event 0006 — Primary-source research additions

- WhateverGreen: acidanthera/WhateverGreen@17a78749cde13c9fbb4151a6b217266f8c14a478 (2026-12-06). README says it is a Lilu plugin for GPU selection and macOS graphics compatibility patches; not an independent hardware driver.
- Lilu: acidanthera/Lilu@05001c3997eb2d7f342ebf006068702732710e37 (2026-12-05). README describes a generic macOS kext/process/framework patching platform with plugin API.
- Mesa: dated mirror snapshot repo.or.cz/mesa.git@874418e5f76675444b6d3c9ef3fce68019c8a9fb (committer timestamp 2026-12-23). This is documented as a mirror snapshot, not an asserted direct official GitLab API fetch.
- Intel media-driver remains pinned at 23f86d14d063add894e1dba98519823424071533. It registers 46D4 as ADL-N GT1, but its sysinfo path expects KMD to supply EU and enabled VDBox/VEBox information. RenkuOS currently has no media engine query contract. No codec is hardware-qualified.
- Full capability feasibility and missing interfaces are in experiments/run002/research/FULL-DRIVER-ARCHITECTURE-ASSESSMENT.md.

## Event 0007 — Local environment/test limitation

- The attached R3 ZIP passed unzip -t and all entries in SHA256SUMS-R3.txt passed.
- A full local Git clone/checkout could not be obtained because this execution environment could not resolve/reach GitHub. The ZIP is a selected-source evidence package, not the complete working tree. Therefore no local C++ suite is claimed.
- GitHub Actions #68, native target build, ISO generation and physical CHUWI testing have not yet run.
- Run68 implementation/test/staging source objects are prepared for publication; the branch remains at base HEAD until the single Run68 commit is pushed.

## Files in this Run68 implementation checkpoint

### Production/report changes
- experiments/run002/kernel/CachePolicyEvidence.h
- experiments/run002/kernel/NativeCachePolicy.h
- experiments/run002/kernel/NativeCachePolicy.cpp
- experiments/run002/DmaSession.h
- experiments/run002/kernel/NativeTranslatedDma.h
- experiments/run002/kernel/NativeTranslatedDma.cpp
- experiments/run002/kernel/NativeCopySession.cpp
- experiments/run002/kernel/PlatformEvidence.h
- experiments/run002/kernel/Platform46d4.cpp
- experiments/run002/kernel/CandidatePlatformContract.h
- experiments/run002/kernel/Run002ReportDriver.cpp
- experiments/run002/kernel/CandidateReportState.h
- experiments/run002/kernel/n150-candidate-report.cpp

### Tests/staging
- experiments/run002/run-bcs0-host-tests.sh
- experiments/run002/run-host-tests.sh
- experiments/run002/boot/stage-source-bcs0.sh
- experiments/run002/kernel/stage-source.sh
- tests/run002_native_cache_policy.cpp
- tests/run002_platform_evidence.cpp
- tests/run002_report_contract.cpp
- tests/run002_report_cli.py
- tests/run002_report_process.cpp
- tests/run002_report_process.py
- experiments/run002/boot/verify-guest-report-bcs0.py
- tests/run002_guest_report_bcs0.py
- experiments/run002/kernel/classify-report.py

### Research/evidence
- experiments/run002/research/RUN68-CACHE-POLICY-V4-DIAGNOSTIC-DESIGN.md
- experiments/run002/research/FULL-DRIVER-ARCHITECTURE-ASSESSMENT.md
- existing Run67 source comparison, media, Iris and gap documents extended in place.

## Next action

Publish the single Run68 commit on the authorized branch and run one serialized GitHub Actions offline qualification. Inspect the exact first failing job and logs. A green build is not a cache hardware root cause. The Project Owner must run the new V4 diagnostic on CHUWI after offline qualification; no policy correction is permitted before its evidence is received.


## Event 0008 — Run68 Actions first attempt failed on header include · 2026-12-24

- Run68 commit: 2dea7078cb1f79f7b8a418363d43f1de9f38404f. Actions run #68 ID 51571306092, source SHA matched.
- Job offline-bcs0 ID 159390429806 failed at Stage 1 / CP37-D BCS0 host qualification. Stage 0 repo integrity and pinned RenkuOS checkout/verification passed.
- Exactly 19 BCS0 host fixtures passed before compilation stopped: layout, run002_copy, run002_packet, run002_ring, run002_dmar, run002_dmar_provider, run002_vtd_slt, run002_engine_topology, run002_linear_surface, run002_present_window, run002_probe, run002_probe_dmar, run002_dma_admit, run002_csb, run002_display_fence, run002_ggtt, run002_scanout_ggtt, run002_rotation, run002_timer.
- First failure: experiments/run002/DmaSession.h:5 includes CachePolicyEvidence.h, but the header lives under experiments/run002/kernel/. Existing IdentityDmaOwner test translation units include DmaSession.h from experiments/run002 and therefore cannot resolve the new relative path. The same include failed in both the tests and driver build translation units.
- Small correction authored: DmaSession.h now includes kernel/CachePolicyEvidence.h. No cache gate, register policy, or runtime acceptance condition changed.
- The new NativeCachePolicy open/live host test had not been reached yet. No Stage 2–6, native build, ISO or physical test ran.
- Artifact CP37D-BCS0-offline-evidence-68: ID 17762191114, 2446 bytes, SHA-256 3ced9de74ba0d88b7e5f816ec35f3edfce24581debd9ca3ad74e204eb726eff7.
- Next: publish the include-path fix and rerun only failed job 159390429806 in Run68. Do not start a parallel workflow or claim Stage 1 pass yet.


## Event 0009 — Run69 strict-compiler fixture correction · 2026-12-24

- Follow-up commit c1adb019f4ba6ea8825414f6212165d576a5a3a8 fixed Event0008 include path. New workflow Run #69 / ID 51571897777 executed this SHA.
- Stage0 integrity and pinned RenkuOS checkout passed. Stage1 ran the same 19 baseline BCS0 fixtures successfully, then strict g++ compilation stopped at tests/run002_native_cache_policy.cpp:130 with -Werror=unused-but-set-variable in the OWNER_CALLBACK_MISSING fixture. The unused local NativeCachePolicy object was created but the fixture intentionally uses a separate noOwner object.
- Test-only correction authored: remove the unused local variable. Owner-missing assertion remains unchanged; no production driver logic or warning flags changed.
- Run69 job offline-bcs0 ID 159392370940 failed at Stage1, before the new NativeCachePolicy executable could run. No Stage2–6, native build or ISO ran.
- Evidence artifact ID 17762457821, 2894 bytes, SHA-256 ba9c0b4cad88d2552b918ec201eaef33a95ab4b9ebbb493a6513f67a8f3e05b5.
- Correction will be committed and receive a new serial pipeline run; we will not rerun an old job against a stale source SHA.


## Event 0010 — Run70 failure reconciliation and V4 source checkpoint · 2026-12-24

## Run #71 source checkpoint — 2026-12-24

- Authorized branch: `fix/intel-extreme-n150`.
- Source commit: `cfe26aa5dce9af8c4e41cbbba75ca306a45db5f3`.
- Parent: `0db55d8ea9047e80fc50b586f987ceb55bed3b49`.
- Workflow: Run #71 / ID `51612128670`, triggered by this exact source commit. At this journal timestamp its status was `queued`; no conclusion was available.
- Run #70 / ID `51572380256` remains failed at Stage 1. Its exact first compiler error was `Platform46d4.cpp:472: n150_platform_status_v3 has no member named reserved2`. Stages 2–6 did not run; Run #70 produced no native build or ISO.
- The source checkpoint changes 28 files. It removes the invalid V3 `reserved2` write while preserving the 64/112/128-byte V1/V2/V3 ABI; adds and registers the read-only V4 provider; connects the cache-policy callback with explicit owner-epoch forwarding; pairs V4 provider acquisition and release; requires V3 and V4 from the new candidate CLI; tightens the guest report verifier; and stages the new headers/tests.
- Added/expanded fixtures execute the production `NativeCachePolicy.cpp`, the `DmaSession` callback factory, V4 owner-state accumulation, provider acquire/callback/release, V4 snapshot validation, CLI exit behavior and source-staging contracts. Strict flags and UBSan settings were retained.
- Local tests have **not** been run in this execution environment. No local repository checkout was present; a direct clone attempt failed because the container could not resolve `github.com`. This is not recorded as a test pass. Run #71 is the active runner qualification.
- No native Jam build, minimum-anyboot, HPKG, EFI/ESP, ISO, physical test or hardware acceleration result is claimed at this checkpoint.
- RC2 was not modified. The Project Owner retains all physical CHUWI testing authority.
- Current blocker: Run #71 results are pending. The Run #66 inner cache-policy refusal remains unproven until an Owner-controlled V4 report is obtained from a qualified image.



## Event 0011 — Run71 test-order failure and Run72 correction · 2026-12-24

## Run #71 failure and Run #72 correction — 2026-12-24

- Run #71 / Actions ID `51612128670`, source SHA `cfe26aa5dce9af8c4e41cbbba75ca306a45db5f3`: Stage 0 repository integrity passed; pinned RenkuOS checkout and verification passed. Stage 1 failed in `tests/run002_native_cache_policy.cpp:124`; Stages 2–6 were skipped.
- Exact assertion: `!(m.last.validFlags&CACHE_VALID_SAMPLE0)`. The fixture had already called production `NativeCachePolicy::privatePat()`, which executes `live()` and correctly publishes SAMPLE0/SAMPLE1. The test incorrectly expected those flags to remain unset after the live sample. This was a fixture-order defect, not evidence that the production implementation cleared or fabricated samples.
- The runner log shows the preceding BCS0 host fixtures passed, and the native cache-policy production test compiled and executed before aborting with exit code 134. The later new V4 handoff/provider fixtures were not reached in Run #71.
- Run71 evidence artifact: ID `17779295636`; uploaded ZIP SHA-256 `5e695f67666d87b040d3627e8a60a5488e1fb7c6fdc8211803acd6b5f4d74126`.
- Correction: move the OPEN_COMPLETE/no-sample assertions to immediately after `open()`; then call `privatePat()` and explicitly require SAMPLE0, SAMPLE1, SAMPLE_STABILITY and SELECTED_PAT. Production predicates and warning flags were not weakened.
- Corrective source commit: `e882a8f368b268d517081e0d70c9afd3754fd8e9`, parent `e4524222f74aa64e3af58b0ecc8ed7da4e49e411`.
- Run #72 / Actions ID `51612717014` was created from that exact source SHA and is `in_progress` at this checkpoint.
- No Stage 2–6, native Jam build, minimum-anyboot, HPKG, EFI/ESP, ISO or physical test is claimed from Run #71.
- V4 integration host fixtures remain unconfirmed until Run #72 reaches them. Run #66 hardware root cause remains unresolved; physical testing remains Owner-controlled.



## Event 0012 — Run72 repeat assertion and Run73 OPEN_COMPLETE correction · 2026-12-24

## Run #72 failure and Run #73 evidence-order correction — 2026-12-24

- Run #72 / Actions ID `51612717014`, source SHA `e882a8f368b268d517081e0d70c9afd3754fd8e9`: Stage 0 and pinned RenkuOS verification passed; Stage 1 failed in `tests/run002_native_cache_policy.cpp:120`; Stages 2–6 were skipped.
- Exact failing condition was the test expecting SAMPLE0 to remain unset immediately after successful `NativeCachePolicy::open()`. Source inspection established that `open()` itself calls `live(epoch)` before setting `CACHE_VALID_OPEN_COMPLETE`. Therefore the two bounded samples, sample-stability flag and selected PAT must already be present when OPEN_COMPLETE is published.
- Run72 artifact ID `17777904883`; uploaded ZIP SHA-256 `0a7a00bb207187f091fae750edd3fdd6542530b9a271484f32ceff067dc1c277`.
- Correction: `validCachePolicyDiagnostic()` now requires EPOCH, OWNER_CHECK, BAR, both VM slots, both mappings and views, SAMPLE0, SAMPLE1, SAMPLE_STABILITY and SELECTED_PAT before accepting OPEN_COMPLETE. The production-path test now expects those evidence flags immediately after open and before the subsequent explicit `privatePat()` read.
- Source commit: `22fbe49a12a0a54eef2c5bd846f17345c75be6c3`, parent `ab796808d0bff1a57ea649b5267980ce7f8825a9`.
- Run #73 / Actions ID `51613399063` was created from this exact source SHA and is `in_progress` at this journal timestamp.
- The V4 handoff/provider fixtures still have not been reached by a successful Stage 1. No native build, ISO or physical test is claimed.



## Canonical continuation — Runs #74–80 · 2026-12-24

The previous Run #73 entry was a historical checkpoint. Runs #74–79 completed; Run #80 is in progress at the end of this entry.



## Run #74 — 2026-12-24
- Source SHA 7cb11d73dea923a1d92a81e83ae8d7ae2059aa7a; parent 6d75964acc4303fd36a997b00554b72b847a9d0f; Actions 51614037725. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: V2/V3 platform status helper declarations compiled before n150_platform_status_v2 was declared. Artifact 17780165587; SHA-256 3cca61b2a6660cf4e92da13177336e14ee3bb922ebc8f37c7a82103f3b1b7eb7. Run #75 reordered helpers after ABI types.

## Run #75 — 2026-12-24
- Source SHA 2d0b1c3394ab4b8479c988cee517cebdf8948fc1; parent 7cb11d73dea923a1d92a81e83ae8d7ae2059aa7a; Actions 51614692077. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: V4 provider fixture callback signature (void*, v4*) mismatched production signature (v4*). Artifact 17779434917; SHA-256 1120dc8f0df38f2176c94fd3ab3a9c2506e6da625053dd01fd865e27751ef5fa. Run #76 corrected the fixture callback signature.

## Run #76 — 2026-12-24
- Source SHA 909d21750536a0d00e951925b175c5febeb38889; parent 2d0b1c3394ab4b8479c988cee517cebdf8948fc1; Actions 51615015807. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: tests/run002_platform_provider_v4.py:51 expected obsolete literal assignments out->version=4 and out->size=sizeof(*out). This was a stale source-shape assertion. Artifact 17779823669; SHA-256 298f74c4699b3400ddfdcfec60e75b81fdf06f3e618554c6f797c11e891e6eee. Run #77 revised the fixture without removing lifecycle assertions.

## Run #77 — 2026-12-24
- Source SHA d53b507dff620c664faf958e6c90887cb6cc4e68; parent 909d21750536a0d00e951925b175c5febeb38889; Actions 51615349433. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: tests/run002_report_process.py cleanup_oom. V3 cleanup_reported=1 plus cleanup_native_status=INT32_MIN printed NOT_REPORTED, although explicit presence requires FAILED. Artifact 17779789347; SHA-256 f3830fa753ebcb7fb316b1be8791b9ee3d307801c6ed50185d13389303c7819a. Run #78 addressed explicit V3 presence but left a V2 compile issue.

## Run #78 — 2026-12-24
- Source SHA ee98bdd5e1cde5a90ac0d82e40a9c85e173bf23f; parent d53b507dff620c664faf958e6c90887cb6cc4e68; Actions 51615737743. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: experiments/run002/kernel/n150-candidate-report.cpp:57:32, printV2 referenced x.cleanupReported outside scope; V2 has no cleanupReported member. Artifact 17780094013; SHA-256 a99cfd03fd5e4d4895b9cb7b12ddf025fbc99d948c2ffe5b79741801f753b07b. Run #79 split V2 sentinel and V3 presence semantics; no V1/V2/V3 ABI was changed.

## Run #79 — 2026-12-24
- Source SHA aa84a44585f8052c3c2e58e7e916c44a3a498dc4; parent ee98bdd5e1cde5a90ac0d82e40a9c85e173bf23f; Actions 51627994106. Stage 0 and pinned-source checkout/verification PASS. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh; failing nested command: bash tests/run002-vtd-native/check.sh.
- V2/V3 report process checks, V1/V2/V3/V4 ABI, V4 provider, and NativeCachePolicy production open/live/close fixtures were reached and passed before the integrated translated-DMA flow matrix.
- First failure: normal flow profiles showed cmds=0, TES-ever=0, tables-held=0, released=0. NativeTranslatedHandoff::complete() requires V4 cachePolicy; tests/run002-vtd-native/flow.cpp omitted that callback. This was a test-fixture contract omission, not grounds to weaken production completeness.
- Artifact 17785301925, 5945 bytes; ZIP SHA-256 ba3f3e0e611bfd98520f5005cf98b51eeec68883b65232d577817a0e5a16f9bd; downloaded ZIP hash independently matched. Run #80 added the missing callback validating epoch 71 and validCachePolicyDiagnostic(evidence). No native Jam/HPKG/EFI/ESP/ISO or physical test.

## Run #80 — started 2026-12-24
- Source SHA 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c; parent aa84a44585f8052c3c2e58e7e916c44a3a498dc4; Actions 51628571049; job 159581914470.
- At 16:52 UTC: Stage 0 repository integrity PASS; pinned RenkuOS checkout and pinned SHA verification PASS; Stage 1 BCS0 host qualification IN_PROGRESS; Stages 2–6 pending. No conclusion or artifact is claimed.
- Command: bash experiments/run002/run-bcs0-host-tests.sh. Local suite is unrun because the container could not resolve github.com.
- Next: capture the completed Stage 1 result and first failure, or continue through stages 2–6 if Stage 1 passes.



## Run #80 — completed FAIL · 2026-12-24

- Source SHA 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c; parent aa84a44585f8052c3c2e58e7e916c44a3a498dc4; Actions 51628571049; job 159581914470.
- Stage 0 repository integrity PASS; pinned RenkuOS checkout and pinned SHA verification PASS; Stage 1 CP37-D BCS0 host qualification FAIL; Stages 2–6 skipped. Exact Stage 1 command: bash experiments/run002/run-bcs0-host-tests.sh; failing nested command: bash tests/run002-probe-stack/check-diagnostic-opens.sh. Host status: CP37D_BCS0_HOST_EXIT_CODE=134.
- Run #80 successfully passed the corrected translated-DMA handoff integration fixture, synthetic VT-d predecessor matrix, native reservation policy test, candidate report/process/ABI checks, V4 NativeCachePolicy production mock, and preceding host suite fixtures.
- The probe stack test printed old probe frame size 18,368 bytes and guarded compile diagnostics above the 4,096-byte limit as an expected regression baseline; new probe frame size was 2,752 bytes (dynamic,bounded), and RUN19_PROBE_STACK_REGRESSION=PASS. The two Run002Module guarded CLI scenario checks also reported PASS. Those stack diagnostics were not the terminal failure.
- First terminal failure: tests/run002-probe-stack/test-diagnostic-open.cpp:89 asserted "unexpected diagnostic ioctl". The production n150-candidate-report main reads boot result, V1, V2, V3 and V4 from the same read-only descriptor. Its wrapper handled only boot result, V1 and V2, so the valid V3 request was incorrectly rejected by the stale test fixture. This is a protocol coverage defect in the host wrapper; no production ioctl was removed or relaxed.
- Artifact 17786151097, size 7,658 bytes; ZIP SHA-256 ac163eac456513cf876598df22ca50ab2979be17edc14853b4a546d3a307e18e (downloaded artifact independently re-hashed and matched).
- No Stage 2–6, native Jam target, HPKG, EFI/ESP, ISO or physical test was completed in Run #80.

## Run #81 — started 2026-12-24

- Source SHA e4a048c36af68079c6dfacb5a9f17836389e0f9c; parent b23a04ceaba95d059c6af0f3686e888f628f7716; Actions 51629652282; job 159585535770.
- Source correction changes only tests/run002-probe-stack/test-diagnostic-open.cpp: model V3 and V4 ioctl payloads and validate exact sizes; assert boot result and V1/V2/V3/V4 each queried exactly once (5 candidate ioctls total); validate V3 and V4 structures.
- Run #81 was created at 2026-12-24 16:57:57 UTC. At 16:58 UTC Stage 0 passed and pinned RenkuOS checkout was in progress; Stage 1–6 pending. No result or artifact is claimed.
- Exact qualification command remains bash experiments/run002/run-bcs0-host-tests.sh. Next action: capture the full Run #81 Stage 1 outcome and first failure (or continue through stages 2–6 if it passes).



## Run #81 — completed FAIL · 2026-12-24

- Source SHA e4a048c36af68079c6dfacb5a9f17836389e0f9c; parent b23a04ceaba95d059c6af0f3686e888f628f7716; Actions 51629652282; job 159585535770.
- Stage0 repository integrity PASS; pinned RenkuOS checkout and pinned SHA verification PASS; Stage1 FAIL; Stages2–6 skipped. Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh.
- Run81's prior failure was fixed: tests/run002-probe-stack/check-diagnostic-opens.sh passed both production CLIs through V1/V2/V3/V4 queries on a read-only descriptor, including exact sizes and version validation. The stack regression also passed: old probe stack frame 18,368 bytes and new bounded frame 2,752 bytes.
- First remaining failure: integrated route host process. Python captured route-host.cpp:266, where __wrap_ioctl asserted op==RENKU_N150_READ_PLATFORM_V2 for scenario initial (process exit -6). The route mock returned V1, then asserted that every subsequent platform report ioctl must be V2. The current production candidate report additionally requests V3 and V4; thus the test wrapper was stale, not a production ioctl failure.
- Artifact 17786271968, size 8,779 bytes; ZIP SHA-256 3d7d2002b5a7673e09b6786b9050b39054790effa01cc2b5fb91b8e29f74e16a (downloaded ZIP independently re-hashed and matched).
- No Stage2–6, native Jam build, HPKG, EFI/ESP, ISO or physical test was completed.

## Run #82 — started 2026-12-24

- Source SHA bcdc2788dd2dedc166b119529b090feced6af028; parent 56eba70dd1bc331cf7fb61a2c4dc23d959d78f25; Actions 51630000517; job 159586697725.
- Only source change: tests/run002-probe-stack/route-host.cpp now models V3 and V4 ioctls from the same V2 snapshot, derives cleanupReported according to the V2 sentinel, emits version/size fields, and validates V3/V4 before returning them.
- Run82 created at 2026-12-24 17:00:13 UTC. At 17:00 UTC Stage0 passed and pinned RenkuOS checkout was in progress; Stage1–6 pending. No result or artifact is claimed.
- Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh. Next action is to capture Stage1 outcome and continue stages 2–6 only if it passes.



## Run #82 — completed FAIL · 2026-12-24

- Source SHA bcdc2788dd2dedc166b119529b090feced6af028; parent 56eba70dd1bc331cf7fb61a2c4dc23d959d78f25; Actions 51630000517; job 159586697725.
- Stage0 repository integrity PASS; pinned RenkuOS checkout and verification PASS; Stage1 FAIL; Stages2–6 skipped. Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh; nested failing test: tests/run002-probe-stack/check-route.py.
- Run82 advanced past the earlier fixture failures: diagnostic-open tested V1/V2/V3/V4 successfully; route-host now supplied validated V3/V4 status objects derived from the exact V2 snapshot. The route-host initial scenario reached the real classify-report parser.
- First failure: tests/run002-probe-stack/check-route.py:120, parse(initial) -> experiments/run002/kernel/classify-report.py:90, ValueError('invalid or inconsistent idle v1/v2'). The parser still used fixed positions lines[-7], lines[-6], lines[-5] and prefix lines[:-7], from the pre-V3 report grammar. Inserting the V3 record shifted the positions; V1/V2/V4 were no longer read from their actual records. This is a parser versioning defect, not evidence that the underlying report snapshots disagree.
- Artifact 17785128303, size 8,781 bytes; ZIP SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd (downloaded ZIP independently re-hashed and matched).
- No Stage2–6, native Jam build, HPKG, EFI/ESP, ISO or physical test was completed.

## Run #83 — started 2026-12-24

- Source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2; Actions 51630512626; job 159588363476.
- Only source change: experiments/run002/kernel/classify-report.py. The idle parser locates one unique V1, V2, V3, V4 and candidate record by prefix; checks protocol order; validates V1 against V2 and V2 against V3; and starts the probe-prefix slice immediately before V1 rather than relying on obsolete fixed tail offsets.
- Run83 created at 2026-12-24 17:03:17 UTC. At 17:03 UTC Stage0 passed and pinned RenkuOS checkout was in progress; Stage1–6 pending. No result or artifact is claimed.
- Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh. Next action is to capture Stage1 outcome and continue stages 2–6 only if it passes.



## Run #83 — Stage1 PASS; Stage2 IN_PROGRESS · 2026-12-24

- Source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2; Actions 51630512626; job 159588363476.
- Stage0 repository integrity PASS; pinned RenkuOS checkout PASS; pinned source verification PASS; Stage1 CP37-D BCS0 host qualification PASS. Stage2 CP35 immutable baseline replay is IN_PROGRESS at the 17:04 UTC checkpoint; Stages3–6 pending. No final result or artifact is claimed.
- The Stage1 run completed the report process, V4 provider/NativeCachePolicy and handoff fixtures, translated-DMA host flow, synthetic VT-d predecessor matrix, reservation policy checks, probe stack regression, read-only diagnostic-open V1–V4, route-host V1–V4 and strict classify-report idle validation.
- Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh. No physical reads, DMA transition or GPU submission was performed; all relevant checks are host/synthetic.
- Run82 first failure was a stale fixed-offset parser assumption after V3 insertion; Run83 replaced positional selection with unique prefix records and explicit V1/V2/V3 consistency.
- Current branch has a documentation-only commit 24a728ababd78552ad14269e8d696c17ad475dd2 after the qualified source SHA; workflow remains pinned to 4426dbf1bbf714d4759313f10dc643ef0dc46edf.



## Run #83 checkpoint — Stage2 and Stage3 PASS; Stage4 IN_PROGRESS · 2026-12-24 17:05 UTC

- Source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf; Actions 51630512626; job 159588363476.
- Verified job steps: Stage0 PASS; pinned RenkuOS checkout/verification PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 disposable BCS0 source/image staging PASS; Stage4 native BCS0 Jam/minimum-anyboot IN_PROGRESS; Stage5–6 pending.
- This is the first return to Stage4 after the consecutive Stage1 failures in Runs #71–82. No Jam target completion, native output inventory, HPKG, EFI/ESP, ISO or hardware qualification is yet claimed.
- No Actions artifact was listed at the previous check; later-stage output has not been published yet.



## Run #83 failure / Run #84 continuation — 2026-12-24



## Run #83 — completed FAIL at Stage4 · 2026-12-24

- Source SHA: 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent: de6f3af72d9275583b73d934b3b04eac3d18fed2.
- Actions Run #83: 51630512626; job 159588363476.
- Stage0 repository integrity PASS; pinned RenkuOS checkout and hash verification PASS; Stage1 CP37-D BCS0 host PASS; full-project host suite PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0-only disposable source/image staging PASS; Stage4 native BCS0 Jam targets/minimum-anyboot FAIL; Stage5–6 skipped.
- Exact host commands: `bash experiments/run002/run-bcs0-host-tests.sh` and `bash experiments/run002/run-host-tests.sh`; both status files in the evidence artifact report exit code 0. Stage4 exact target invocation: `jam -q -j4` over the nine registered BCS0 target names and `jam -q -j4 @minimum-anyboot` (the first native Jam invocation failed).
- Artifact ID 17786807458, name `CP37D-BCS0-offline-evidence-83`, 75,839 bytes; SHA-256 `57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936`. Downloaded ZIP SHA-256 independently matched GitHub's artifact digest.
- First native compile error: `experiments/run002/kernel/Run002ReportDriver.cpp:180:10`, ambiguating new declaration `status_t releasePlatformReportV4(void*)`; older declaration at line 159 was `void releasePlatformReportV4(void*)`. The V4 access adapter requires `int32_t (*release)(void*)`, so the stale void overload also triggered invalid function-pointer conversion. Strict `-Werror` then reported the new typed acquire/release overloads unused. Linker errors for absent objects were downstream of this source compilation failure.
- Root cause: a previous simple get_module/put_module helper pair remained above the newer cookie-backed `PlatformReportV4ModuleLease` implementation. The simple helper pair bypassed the held-state bookkeeping and was no longer used.
- No Stage5 native output inventory/RC2, Stage6 HPKG/EFI/ESP/ISO, or hardware test was completed.

## Run #84 — started 2026-12-24

- Source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; parent: db3332eca6ebc00c7b1652f939bddc944a0387ee.
- Actions Run #84: 51631553376; job 159591846793.
- Source changes: `experiments/run002/kernel/Run002ReportDriver.cpp` deletes the obsolete raw acquire/release helpers and duplicate include, retaining only the cookie-scoped typed callbacks. `tests/run002_platform_provider_v4.py` now asserts one typed acquire and one typed release, absence of the stale void/raw overload, successful-acquire held-state preconditions and state clearing only after successful put_module.
- At 17:09 UTC: Stage0 repository integrity PASS; pinned RenkuOS source checkout IN_PROGRESS; remaining steps pending. No Stage1 or Stage4 result is claimed yet.
- Next action: capture the complete Run84 Stage1 and native Stage4 results; fix any first compiler/test failure without weakening ABI or safety assertions.



## Run #84 checkpoint — Stage1–3 PASS; Stage4 IN_PROGRESS · 2026-12-24

- Source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; parent: db3332eca6ebc00c7b1652f939bddc944a0387ee. Run #84 is pinned to this exact source SHA.
- Actions Run #84: 51631553376; job 159591846793.
- Verified Actions step outcomes and completion times: Stage0 repository integrity PASS (17:09:51 UTC); pinned RenkuOS checkout PASS (17:09:51–17:10:17); pinned SHA verification PASS (17:10:17); Stage1 BCS0 host + full-project host PASS (17:10:17–17:11:10); Stage2 CP35 immutable baseline replay PASS (17:11:10–17:11:52); Stage3 disposable BCS0 source/image staging PASS (17:11:52–17:11:53); Stage4 native Jam targets/minimum-anyboot IN_PROGRESS since 17:11:53; Stages5–6 pending.
- Exact host commands: `bash experiments/run002/run-bcs0-host-tests.sh` and `bash experiments/run002/run-host-tests.sh`; both passed in Run84. Stage4 exact targets: nine registered BCS0 Jam targets via `jam -q -j4`, followed by `jam -q -j4 @minimum-anyboot`. No native compile result yet.
- Run83 failure/fix are recorded immediately above. Run84 removed obsolete `status_t acquirePlatformReportV4(void*,n150_platform_report_v4_info**)` and `void releasePlatformReportV4(void*)`; only cookie-scoped typed `status_t` callback pair remains. Regression assertions are in `tests/run002_platform_provider_v4.py`.
- At 17:13 UTC Actions still reports Stage4 active. No Stage4 output/error, Stage5–6 result, native image, HPKG, EFI/ESP, ISO or physical test is claimed.
- The branch now has documentation-only commit `800bd8b552073345eeafb4aa900921d09d878e70` after the source commit; the workflow run remains pinned to `6791affc2d567e61c7f335d0e54d21e1857015cc`.



## Run #84 — final successful offline BCS0-only qualification — 2026-12-24

- Repository: Cadiocto/Haiku-GPU; branch fix/intel-extreme-n150.
- Exact source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; source parent: db3332eca6ebc00c7b1652f939bddc944a0387ee.
- Pinned RenkuOS/Haiku source SHA: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d; runner recorded RENKUOS_WORKTREE=clean.
- Actions Run #84: 51631553376; job 159591846793; conclusion SUCCESS; job started 2026-12-24 17:09:48 UTC and completed 2026-12-24 17:22:31 UTC.
- Stage 0 repository integrity: PASS.
- Pinned RenkuOS checkout and hash verification: PASS.
- Stage 1 CP37-D BCS0 host qualification: PASS. Evidence: CP37D_BCS0_HOST_EXIT_CODE=0, CP37D_BCS0_HOST=PASS, CXX_UBSAN=PASS, PYTHON_REGRESSIONS=PASS.
- Full-project host suite: PASS. Evidence: FULL_PROJECT_HOST_EXIT_CODE=0, FULL_PROJECT_HOST=PASS.
- Stage 2 CP35 immutable baseline replay: PASS; CP35_BASELINE_REPLAY_EXIT_CODE=0.
- Stage 3 BCS0 disposable source/image staging: PASS; BCS0_SOURCE_STAGING_EXIT_CODE=0.
- Stage 4 native Jam targets and minimum-anyboot: PASS; NATIVE_BCS0_BUILD_EXIT_CODE=0 and MINIMUM_ANYBOOT_BUILD=PASS.
- Stage 5 native output inventory and RC2: PASS; NATIVE_OUTPUT_RC2_EXIT_CODE=0.
- Native output inventory: 9/9 ELF64 x86-64 targets passed.
- RC2 baseline: 3/3 matched.
- RC2 accelerants: 2/2 identical.
- Native BCS0 stack audit: PASS. Evidence: n150_offscreen_review functions=403, max fixed frame/probe frame=2,824 bytes, estimated direct in-module probe chain=3,080 bytes, kernel usable stack=16,384 bytes, reserve=4,096 bytes. Measurement scope excludes imports, syscall callers and interrupt stack.
- Stage 6 HPKG/EFI/ESP/ISO: PASS. STATIC_HPKG=PASS, EFI_ESP=PASS, LIVE_ISO_GENERATION=PASS. Package check: STOCK_KERNEL_DRIVER_IN_HPKG=ABSENT and APP_SERVER=PRESERVED. EFI BOOTX64.EFI matches compiled loader; loader SHA-256 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19.
- Final status: OFFLINE_BCS0_PIPELINE=PASS; NATIVE_BCS0_BUILD=PASS; NATIVE_OUTPUT_RC2=PASS; STATIC_HPKG=PASS; EFI_ESP=PASS; LIVE_ISO_GENERATION=PASS.

### Artifacts and hashes

ISO: RenkuOS-N150-BCS0-Live-84.iso
- Size: 323,813,376 bytes.
- ISO SHA-256: 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf.
- GitHub artifact ID: 17786348843; artifact name: RenkuOS-N150-BCS0-Live-84.
- ZIP SHA-256: 032cb5faa81b10e6e2038ef7f6abdd3f3a8e17db9227e4d575aec5b35974dd54.

Diagnostics:
- GitHub artifact ID: 17787631200; artifact name: CP37D-BCS0-offline-evidence-84.
- ZIP SHA-256: a21be95b29b89d94c8d66f0220473502adb1b0e80f3895ffe7157827f08043e5.

Both artifact ZIP archives were downloaded and SHA-256 checked against the GitHub artifact digests. The ISO was streamed from the downloaded ISO artifact ZIP and independently hashed; its digest matched 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf. No ISO bytes were changed.

### Explicit non-claims

- ISO generated: YES.
- ISO boot: NOT_RUN.
- QEMU/OVMF: NOT_RUN.
- Physical CHUWI GPU test: NOT_RUN.
- Hardware acceptance: NOT_CLAIMED.
- Hardware 2D/3D and media decode: NOT_QUALIFIED.

Run #84 proves an offline BCS0-only native build, package, EFI/ESP and unbooted ISO pipeline. It does not prove that the ISO boots, that the physical N150 GPU accepts a submission, or that hardware 2D/3D/media decode work.

### Owner-controlled next step

The Project Owner will independently check ISO #84 on CHUWI. The expected Owner return is a hardware report containing:
1. exact ISO SHA-256 verification, boot media/firmware mode, boot result, whether the desktop was reached, and relevant kernel logs;
2. complete read-only n150-report output with PCI identity, DMAR/DRHD/RMRR/address width and EFI inventory;
3. complete read-only n150-candidate-report output including platform_v1, platform_v2, platform_v3, cache_policy_v4 and candidate_execution;
4. complete V4 branch evidence: reason/stage/item, valid flags, native/map statuses, owner and sample stability states, selected PAT, VM MOCS/PAT and L3CC states, sample0/sample1 MOCS3/PAT/L3CC values, cleanup status and first cleanup error;
5. exact first_failure/failure_stage/native_status/cleanup_status/dma_transition/gpu_submission/verification/outcome values.

The candidate report obtains V1–V4 status records through read-only diagnostic ioctls. The report must not be interpreted as a DMA transition or GPU submission. No DMA or submission is authorized by this documentation checkpoint.

The Run #66 MEMORY_POLICY_REJECTED blocker remains open until the Owner's new V4 report identifies the exact refusal branch. Do not weaken VT-d/DMA, DMAR/RMRR, PCI lease, PFN pinning/lifetime, GGTT/PPGTT, cache-coherency, submission/retirement, rollback or quarantine safeguards. Future hardware submission requires separate explicit Owner approval.



## Run #85–#87 engineering events — 2026-12-25

- Run85 commit 24dbddfd67d8839c7ed8b04e561b140c3e7736c0: implemented Gen12 cache-table snapshot/initialization/readback/restoration under full engine quiesce, and adjusted VT-d park lifecycle. Actions 51674361676 failed Stage1 at tests/run002_native_mmio.cpp:181 due to an unused variable under -Werror. Stage0 and pinned RenkuOS SHA verification passed. Artifact 17803977431; sha256 cbd63365df22d45dcd0f2464f14561ba134d87bf90f803cbd30a23d8ef1bb5d2.
- Run86 commit d54bb2bd286db9fa3be76112d38f8d82aa2698fd: fixed that fixture and added ownership-loss rollback coverage. Cache-policy production, native MMIO, V4 handoff and provider host tests passed; the synthetic VT-d integration test later failed because its display snapshot allocator disallowed a separate display snapshot while the newly activated translation root remained active. DMA/SLPT allocation remains inactive-only. Actions 51674721371 failed Stage1; artifact 17804502348; sha256 5c684c7581f8ceb88ca6dca1304a5fff44cdaf82725da5e36b99b42b08bb4871.
- Run87 commit aa18dda0dae8e80d64f9237e5a61e106eafa20ee: corrects the synthetic display snapshot lifecycle in tests/run002-vtd-native/flow.cpp; picture buffers are separately tracked and freed while DMA/SLPT allocation retains !f.active. Actions 51675314702: Stage0 PASS; checkout ongoing at last observation; Stage1–6 pending.
- No new hardware report/ISO or physical GPU operation. Owner's Run84 first blocker remains pre-DMA MEMORY_POLICY_REJECTED.


## Runs #87–#90 — owner evidence and Run85 cache-policy repair follow-ups · 2026-12-25

- Run87 `51675314702` / source `aa18dda0dae8e80d64f9237e5a61e106eafa20ee`: display snapshot mock fixed; LostPark provider case4 remained FAIL. Artifact 17803563471; ZIP SHA 073a1424bad321fef6da9cc353dd309fc0e77878f4704ca2cb04d59a6cdbc0ce.
- Run88 `51676064838` / source `cf47eaf309f04ba4e8614f66b8596d96c4b53877`: failed Stage1 compile due test model referring to Fixture member before declaration. Artifact 17805047415; ZIP SHA 6f00285df31bfe9c269ff88f60d3b1ed7798eb80b369e776d0af36068bbe4d2b.
- Run89 `51676439658` / source `264ff8eedf031e9c8b5334e7d32badb4fe5db253`: test-model global flag scope fixed; Stage1 then found stale static source string expectation in `run002_bcs0_contract.py:382`. Artifact 17803764140; ZIP SHA 774ea317f664766c15e23ab9c36f32645e25b19852b463088ad9c953bc8fe206.
- Run90 `51676769046` / source `7705ae5edef52e1c8caeb76910c62c01b8a7d5bd`: static check aligned with production guard. Stage0–3 PASS; Stage4 native build IN_PROGRESS when recorded; Stage5–6 not yet run.
- Run84 Owner hardware blocker stays `MEMORY_POLICY_REJECTED/acquire_policy/-2147483633` before DMA or submission. No new hardware report or physical GPU action has occurred.


## Run #91 — MMIO bounds/park hardening; native stage failure — 2026-12-25

- Source commit: 462b89dfaa2a551fc192591166d13354b45e08d7; parent bcaac320afef0427f75522dee128fffbee01b2d4.
- Files: NativeEnginePark.cpp/.h; NativeForcewake.cpp/.h; new NativeMmioPage.h; run-bcs0-host-tests.sh; new tests/run002_native_engine_park.cpp; extended tests/run002_native_mmio.cpp.
- Stage0–3 PASS, Stage1 host qualification PASS including production NativeEnginePark and NativeForcewake paths and existing NativeCachePolicy table/rollback/handoff fixtures.
- Stage4 FAIL: source staging omitted NativeMmioPage.h, causing NativeForcewake.cpp fatal include-not-found. Later missing-object linker errors cascaded from that compile failure. Stage5–6 skipped; no Run91 ISO.
- Diagnostics artifact 17840788974; ZIP SHA-256 d6c0d21ed349c51634e8f93ef7deed4b4649b70ecabed6087c58e2cfebb2ea12.
- Run91 did not change RC2, pinned RenkuOS source, workflow or physical hardware. No physical GPU execution occurred.


## Run #92 — header staging correction; qualification active — 2026-12-25

- Staging correction commit: d21536d3e067db588e43c2033e6e4b57cb590930; parent 462b89dfaa2a551fc192591166d13354b45e08d7.
- Changed only experiments/run002/boot/stage-source-bcs0.sh: NativeMmioPage.h added to the existing BCS0 kernel_files staging manifest.
- Actions Run #92: 51767905819; source SHA d21536d3e067db588e43c2033e6e4b57cb590930; Stage0–3 PASS, Stage1 host suite PASS, Stage2 CP35 replay PASS, Stage3 BCS0 staging PASS; Stage4 native Jam/minimum-anyboot IN_PROGRESS at the last check; Stage5–6 pending.
- No Run92 ISO, artifact hash, native target inventory or physical acceptance is claimed until the Actions run completes.


## Run #91 root-cause closure — 2026-12-25

Run #91 / Actions 51767196474, source 462b89dfaa2a551fc192591166d13354b45e08d7, passed Stages0–3 and Stage1 host tests; Stage4 failed at NativeForcewake.cpp:9 because the new NativeMmioPage.h was absent from experiments/run002/boot/stage-source-bcs0.sh kernel_files list. Subsequent linker missing-object diagnostics were downstream effects. Diagnostics artifact 17840788974; ZIP SHA-256 d6c0d21ed349c51634e8f93ef7deed4b4649b70ecabed6087c58e2cfebb2ea12.

The corrective staging commit d21536d3e067db588e43c2033e6e4b57cb590930 adds NativeMmioPage.h to the existing disposable-source copy manifest. It changed only experiments/run002/boot/stage-source-bcs0.sh. Run #92 then passed Stage3 and built all native targets at Stage4.


Run #92 — FINAL SUCCESS, all offline stages 0–6 PASS.

- Actions Run: 51767905819; job: 160038111120; URL: https://github.com/Cadiocto/Haiku-GPU/actions/runs/51767905819
- Build source SHA: d21536d3e067db588e43c2033e6e4b57cb590930; parent: 462b89dfaa2a551fc192591166d13354b45e08d7.
- Pinned RenkuOS source SHA: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.
- Stage0 repository integrity PASS; pinned source verification PASS.
- Stage1 CP37-D BCS0 host suite PASS (exit 0, CXX_UBSAN PASS, Python regressions PASS); full-project host suite PASS.
- Stage2 CP35 immutable baseline replay PASS.
- Stage3 BCS0 source/image staging PASS, including staging NativeMmioPage.h.
- Stage4 native Jam targets and minimum-anyboot PASS.
- Stage5 native inventory/RC2 PASS: 9/9 native ELF64 x86-64 targets; RC2 baseline 3/3 matched; RC2 accelerants 2/2 identical; native BCS0 stack audit PASS.
- Stack evidence: n150_offscreen_review functions=425, max fixed frame=2,824 bytes, estimated direct in-module probe chain=3,080 bytes, kernel usable stack=16,384 bytes, reserve=4,096 bytes. Imported functions, syscall callers and interrupt stack are excluded from this measurement.
- Stage6 static HPKG PASS; STOCK_KERNEL_DRIVER_IN_HPKG=ABSENT; APP_SERVER=PRESERVED; EFI/ESP PASS; compiled loader matches BOOTX64.EFI; Live ISO generation PASS.
- EFI loader SHA-256: 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19.

ISO: RenkuOS-N150-BCS0-Live-92.iso; size=323,813,376 bytes; SHA-256=f88b6f422a0cca7d704de8b348f6e80aeef15b8dd0df529ecb613dbd61518c24.
ISO artifact ID=17841927126; artifact ZIP SHA-256=366c2b911d20f7c073fe471f971e25d044791ac34eba8a8569659717ede914fd.
Diagnostics artifact ID=17841803949; diagnostics ZIP SHA-256=4b794a77b7cc148548588215d651feff200022175ece4b9dc2d9a399dbac616c.
Both ZIP digests were independently recomputed from downloaded archives and matched GitHub artifact digests. The ISO was extracted from the downloaded ZIP; its actual SHA-256 and 323,813,376-byte length matched the embedded SHA file and the artifact manifest.

Mandatory limit: ISO_BOOT=NOT_RUN; QEMU_OVMF=NOT_RUN; PHYSICAL_GPU=NOT_RUN; HARDWARE_ACCEPTANCE=NOT_CLAIMED. ISO is generated for separate Project Owner hardware review. This run proves offline BCS0 build/package/image qualification only.



## MASTER HANDOFF POINTER — 2026-12-25

The Owner's Run #92 physical SMAP panic, source correlation, hardware/USB provenance boundaries, historical attempt matrix, current M0–M8 status and receiving lead's first host-only regression are consolidated in `experiments/run002/evidence/MASTER-HANDOFF-2026-12-25.md`.

Published documentation-only handoff baseline: parent `f69c40db416fa634c20107b1e244c914f3a15a5f`; receiving branch remains `fix/intel-extreme-n150`. Last source/build SHA remains `d21536d3e067db588e43c2033e6e4b57cb590930`. No source patch, build, Actions, QEMU/OVMF, physical boot or GPU command was performed for this transfer. Keep all post-panic DMA/cleanup/restore/quarantine fields UNKNOWN. Photos and raw evidence remain private in the Owner MASTER ZIP, not in Git.
