## 2026-12-26 · уточнение CP37-D

За последней CI #92 последовала SMAP PANIC на устройстве. После локального исправления есть [результаты хоста](CP37D-SMAP-HOST-2026-12-26.md). Допуск к BCS0 остаётся закрытым из-за возможной записи консоли GOP. Новых нативных или физических данных нет. Указания по прежним загрузкам ниже относятся к истории.

---

## MASTER HANDOFF UPDATE — OWNER PHYSICAL RUN #92 · 2026-12-25

**Remote baseline:** authorized branch `fix/intel-extreme-n150`; incoming HEAD `28aa06d79580cfe1ea8f92fe6714fe2bf06cb8a3`. Latest code commit and Run #92 build source: `d21536d3e067db588e43c2033e6e4b57cb590930`. Two intervening commits are documentation-only. Pinned RenkuOS source: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.

**Build result — PASS, offline only:** Actions Run #92 / `51767905819`, job `160038111120`, source `d21536d...`, attempt 1; Stages 0–6 PASS, 9/9 ELF64 targets, RC2 baseline 3/3 and accelerants 2/2 identical, HPKG/EFI/ESP and unbooted ISO generation PASS. ISO expected payload `RenkuOS-N150-BCS0-Live-92.iso`, 323,813,376 bytes, SHA-256 `f88b6f422a0cca7d704de8b348f6e80aeef15b8dd0df529ecb613dbd61518c24`; artifact 17841927126, ZIP SHA-256 `366c2b911d20f7c073fe471f971e25d044791ac34eba8a8569659717ede914fd`.

**Physical result — PANIC:** a later owner-supplied KDL photograph documents a physical Run #92 attempt. ELF stack verification matches 8/8 frames to the #92 diagnostic modules. This is strong binary attribution but not proof of the USB-written image hash. The ISO ZIP was not re-downloaded during this handoff pass; the inner digest is the previously journaled build verification, not a fresh USB hash.

**BCS0 hardware acceptance — NOT QUALIFIED:** the automatic exercise path entered and panicked with an SMAP violation in `NativeDisplayOwner::picture()` during initial scanout snapshot / cache-policy engine-quiesce preparation. The photograph does not establish a BCS0 submit, retirement, data verification, final DMA state, cleanup, restore or quarantine outcome. These fields are UNKNOWN / NOT ESTABLISHED, not zero and not inherited from Run #66.

**Likely source cause (not hardware-PTE proven):** `N150Panel.inc` creates the kernel-address-space physical scanout mapping with `B_READ_AREA | B_WRITE_AREA`. Pinned x86-64 VM semantics preserve these user bits while adding kernel permissions; PTE construction sets `X86_64_PTE_USER` when `B_USER_PROTECTION` is present. The kernel's raw read from `area_info.address` in `picture()` can therefore fault under SMAP with AC clear. The actual live PTE was not captured. Full evidence and confidence boundaries are in `experiments/run002/evidence/CP37D-RUN92-HARDWARE-SMAP-PANIC.md`.

**Project scope:** BCS0 code and offline qualification are substantial but physical copy/fill is not accepted. Full 2D, GPU composition/present, accelerated rotation, RCS/3D, Mesa Iris/OpenGL, VCS/VDBox decode (H.264/HEVC/VP9/AV1), Media Kit/playback, recovery/soak and complete release remain NOT DELIVERED or NOT HARDWARE QUALIFIED.

**Receiving lead's first task (not executed here):** build a host-side production-path regression for separate supervisor-only kernel and app_server user views of the same panel backing, preserving WC, bounds, both picture(false)/picture(true), lifetime/lease and quarantine. Do not change driver code until the regression distinguishes the mechanism. No SMAP disable, skipped snapshot/compare or weakened VT-d/DMA/retirement/rollback.

**Stop boundary for this handoff:** no driver edits, builds, Actions, QEMU, physical boot or GPU command. Prior image authorization does not transfer to another physical attempt. Preserve the existing 90° policy, RC2, installed RenkuOS, firmware and all safety gates.

---

# FULL DRIVER DELIVERY — EXECUTION JOURNAL

Append-only cross-workstream history. Record actual operations and results; do not backfill unrun tests.

## 2026-12-24 — Run #64 decoder implementation published

- Scope: repair the Run #63 pre-DMA predecessor decoder refusal, while opening the full M0–M8 product acceptance program.
- Source changes: level-aware pointer/leaf parser; CAP.MGAW/SLLPS and ECAP.SC plumbing; failure level/index diagnostic; synthetic 3-/4-level, 2-MiB/1-GiB/mixed and ownership matrix; full host suite added to the serialized workflow as a separate evidence stage.
- Evidence: source commit published; exact commit SHA and parent recorded in CP37D Run64 Live Journal.
- Not performed at this entry: host tests, native target build, ISO generation, ISO boot, physical hardware run.
- Next: inspect Actions Run #64; fix all failures; verify native/package/image artifacts and digests. Only then prepare a single Owner-controlled physical test package.
- Full scope remains open: M1 BCS0 real hardware; M2 full 2D; M3 compositor/present; M4 RCS/3D; M5 Mesa/Iris/OpenGL; M6 media hardware decode; M7 app/video integration; M8 full soak/release.



## 2026-12-24 — Run #64 host-harness correction

- Actions Run #64 (51435281402) failed Stage 1 after successful repository/source checkout and multiple tests, including 233/233 VT-d register transitions.
- Root cause was a kernel-only `dprintf` call being visible to the POSIX host mock while its `KernelExport.h` does not declare that facility.
- Follow-up patch guards only the diagnostic call with `#if defined(__HAIKU__)`; actual kernel logging remains compiled for Haiku. No security validation or parser rule is relaxed.
- Parser-specific unit suite and full repo host suite remain pending.


## 2026-12-24 — Run #65 interim status and inactive-entry correction

- Run #65 / 51435908916 on source 7a8d220af2465f0615242aa9191f25a2d23ff336: Stage1 complete PASS including BCS0 host and full repository host suites; Stage2 CP35 replay PASS; Stage3 source staging PASS; Stage4 Jam build still active at checkpoint.
- Follow-up source review identified R=W=0 reachability: VT-d Rev.4.1 §3.5 says such an entry is neither a table reference nor a leaf mapping. Parser/test correction is prepared for the next serialized run; Run #65 does not contain it.
- Still not proven: full RCS, full 2D and desktop, media decode, Mesa/Iris, hardware acceleration. No Owner physical test by executor.


## Run #65 — 2026-12-24 — offline BCS0 build/ISO complete

- Source SHA: `7a8d220af2465f0615242aa9191f25a2d23ff336`; Actions Run #65 `51435908916`; conclusion SUCCESS, stages 0–6 PASS.
- Host: CP37-D BCS0 host PASS, CXX UBSan PASS, Python regressions PASS, full repository host suite PASS. Host RCS/media/renderer/app_server models are synthetic/mock tests, not hardware acceptance.
- Native: BCS0 Jam build/minimum-anyboot PASS; nine ELF64 x86-64 outputs; RC2 baseline 3/3 and accelerants 2/2 identical; native BCS0 stack audit PASS.
- Package: static HPKG PASS; no stock kernel driver in HPKG; app_server preserved; EFI/ESP BOOTX64.EFI byte-equal to compiled loader; package/ESP checks pass.
- ISO size `323813376`, SHA-256 `3ae77425e9c59e46c17235fb5fdf7979e75b9331f06e07ba779777916dcbf4fd`; artifact ZIP ID `17706173314` digest `494d06efda467cceca5c7e4296f726e87099b8733def2ee4dfc77c16937307ae`; evidence artifact ZIP ID `17706292936` digest `27183008719ecdabc8acc19bd805330084a5bb286ce665fa842cd6232c056aaf`.
- Both artifact ZIPs integrity-tested; independent ISO hash matched manifest.
- Image is unbooted; no QEMU, physical hardware, GPU submission, DMA or runtime acceleration claim. This image predates the R=W=00 correction.

## Run #66 — corrected decoder qualification underway

- Source: `4c064aea9c1c634046da784999d6f9655dc2b61b`; Actions ID `51437411454`.
- Stage0–3 PASS; Stage4 native BCS0 Jam/minimum-anyboot active at last status check.
- This run validates the R=W=00 inactive-entry correction and child-PFN non-retention test. Stage5/6 pending.


## 2026-12-24 — Run #67 started from Run66 cache-policy failure

- Run66 physical report establishes predecessor AW2 and failure in acquire_policy before DMA or submission; public summary MEMORY_POLICY_REJECTED / B_NOT_ALLOWED. Exact NativeCachePolicy inner branch not recorded.
- Run67 research docket identifies Linux Gen12 entry3 Base-Uncached values (MOCS0x5, L3CC0x10) and TGL PPAT default pattern, while explicitly treating these as initialization references, not board live values.
- The current renderer device path executes BCS BLT, not RCS. RCS preparation helpers do not constitute a command submission path. Media files are VAAPI negotiation/FFmpeg models, not a kernel VCS decoder.
- No Run67 tests/build/physical operation yet. Next is V4 subreason diagnostics and an actual open/live host-mock test.


## Run #68 — NativeCachePolicy V4 instrumentation authored · 2026-12-24

**Base HEAD:** `87f37e381d7c35be48797d8ce6791208ac68648d` (Run #67 / Actions 51447471465, SUCCESS).  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.  
**Status at this checkpoint:** implementation blobs authored and structurally reviewed; not yet committed, compiled, host-tested, natively built, or hardware-tested.

### Run66 first blocker remains unresolved

Run66 physical record remains `MEMORY_POLICY_REJECTED`, `acquire_policy`, `B_NOT_ALLOWED`, cleanup 0. Prior/selected AW=2, format known. DMA transition NOT_STARTED, GPU submission NONE, verification NONE. No live MOCS/PAT/L3CC raw values were reported. The actual inner NativeCachePolicy refusal remains UNKNOWN until a V4-equipped image is tested by the Project Owner. No acceptance guard or register programming sequence has been changed.

### V4 wire and evidence model

- V1 64 bytes, V2 112 bytes, V3 128 bytes are frozen and unchanged.
- V4 is a separate read-only ioctl and module, 248 bytes (V3 snapshot + version/size + 104-byte CachePolicyDiagnostic + two reserved words). The two reserved words explicitly satisfy the embedded V3 8-byte alignment; both must be zero.
- Per branch reasons cover BAR validation, the two distinct VM-managed BAR pages, owner checks before/after each map, mapping failures/null views, epoch/view failures, separate MOCS3/PAT0/L3CC3 mismatches, inter-sample instability by register, no common PAT, selected PAT becoming unusable, and cleanup error.
- BAR+0x4000 is one mapped page containing both global MOCS and PAT; diagnostics correctly name it MOCS/PAT and do not invent separate mapping failures. BAR+0xb000 is a distinct L3CC page.
- V4 stores signed mapping/native/cleanup results, VM page states, owner state, two bounded register samples, selected PAT, flags and cleanup-first-error. It does not expose BAR physical addresses, PFNs, or arbitrary memory dumps.
- Instrumentation keeps existing acceptance logic read-only: UC mapping remains UC; MOCS3=5, PAT0=3, L3CC3=0x10 and a common PAT are still required; forcewake or cache registers are not written.
- First cache-policy cause is immutable. Cleanup status and first cleanup error are separate fields; owner loss after a previously successful policy sample still prevents unmap and retains resources.

### Production path changed

- NativeCachePolicy open/live/close now accepts private injection callbacks for deterministic VM lookup, mapping, unmapping and register reads. Target defaults call the same production VM/MMIO APIs; host test compiles the actual NativeCachePolicy.cpp rather than a rewritten model.
- Cache evidence is forwarded through NativeCopySession → DmaSession → NativeTranslatedDma → the existing retained platform owner epoch and lock. No independent user-facing diagnostic module is consulted mid-operation.
- Candidate report driver supports V4 ioctl, candidate reporter emits one machine-readable V4 line, and report/guest validators preserve older V1/V2/V3 reports.
- BCS0 and full source staging add CachePolicyEvidence.h; BCS0 and full host scripts add a strict UBSan test of NativeCachePolicy.cpp.
- Deterministic cases cover success; invalid epoch/owner/BAR; both descriptor conflicts; owner loss at each map boundary; first/second map failure and null view; MOCS/PAT0/L3 mismatch; L3 and PAT/MOCS sample instability; stable no-common-PAT; selected PAT instability; post-sample owner loss/quarantine; cleanup failure and safe retry.

### Source research additions

- WhateverGreen `17a78749cde13c9fbb4151a6b217266f8c14a478` (2026-12-06); Lilu `05001c3997eb2d7f342ebf006068702732710e37` (2026-12-05). Pinned README describes WhateverGreen as a Lilu plugin that applies macOS GPU-selection/display/backlight/firmware and compatibility patches; Lilu is a macOS kext/process/framework patching platform with a plugin API. Neither is a portable Intel GPU execution driver or proof of 2D/3D/media acceleration.
- Mesa mirror snapshot `repo.or.cz/mesa.git@874418e5f76675444b6d3c9ef3fce68019c8a9fb`, commit record timestamp 2026-12-23. This is recorded as a mirror snapshot, not an asserted direct official GitLab API response.
- Intel media-driver remains pinned at `23f86d14d063add894e1dba98519823424071533`; libva `ef55beca983c7a6b0fa43ca6ae45a5a8e27a5a42`; gmmlib `9bb7b2c24ce5b1fce3c92c6f8de7e8cf8d8ae9a1`.
- Pinned media-driver explicitly registers PCI 0x46D4 as ADL-N. ADL-N uses TGL-LP-derived interface factories and its own SKU/WA init. Its sysinfo initialization expects KMD to supply EU counts and enabled VDBox/VEBox counts; current RenkuOS has no media engine query contract. No codec is hardware-qualified.

### Local environment and tests

- R3 package extraction and all SHA256 manifest entries passed.
- Full local Git checkout attempt failed because the execution environment could not resolve/reach GitHub. R3 is a selected-source evidence package, not a complete checkout; therefore no local C++ suite is claimed.
- Strict host scripts use g++ C++17, -Wall/-Wextra/-Werror and UBSan. New test is registered in the BCS0 and full host scripts but has not yet been executed.
- No GitHub Actions Run68, target build, ISO generation or hardware test has run at this checkpoint.

### Next action

Publish this source/test/staging/diagnostic change as one meaningful commit, then allow one serialized Actions workflow to run. Inspect exact job logs and fix compile/test failures before considering a new ISO candidate. Even if offline qualification passes, the V4 root cause is not known until the Project Owner runs the V4-enabled diagnostic image and returns its report. No hardware run is authorized by this agent.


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


## Event 0010 — Run #71 V4 integration checkpoint · 2026-12-24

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



## Run #74–80 continuation — 2026-12-24

Run #74: source 7cb11d73dea923a1d92a81e83ae8d7ae2059aa7a, parent 6d75964acc4303fd36a997b00554b72b847a9d0f, Actions 51614037725. Stage 1 failed because V2/V3 status helper declarations preceded the type declarations. Artifact 17780165587; SHA-256 3cca61b2a6660cf4e92da13177336e14ee3bb922ebc8f37c7a82103f3b1b7eb7. Follow-up Run75 reordered declarations.

Run #75: source 2d0b1c3394ab4b8479c988cee517cebdf8948fc1, parent 7cb11d73dea923a1d92a81e83ae8d7ae2059aa7a, Actions 51614692077. Stage 1 failed because the V4 provider callback fixture signature did not match production ABI. Artifact 17779434917; SHA-256 1120dc8f0df38f2176c94fd3ab3a9c2506e6da625053dd01fd865e27751ef5fa. Follow-up Run76 corrected the signature.

Run #76: source 909d21750536a0d00e951925b175c5febeb38889, parent 2d0b1c3394ab4b8479c988cee517cebdf8948fc1, Actions 51615015807. Stage 1 failed at tests/run002_platform_provider_v4.py:51 because the static fixture expected obsolete literal version/size assignments. Artifact 17779823669; SHA-256 298f74c4699b3400ddfdcfec60e75b81fdf06f3e618554c6f797c11e891e6eee. Follow-up Run77 updated the fixture without weakening lifecycle assertions.

Run #77: source d53b507dff620c664faf958e6c90887cb6cc4e68, parent 909d21750536a0d00e951925b175c5febeb38889, Actions 51615349433. Stage 1 failed in report-process cleanup_oom: V3 cleanup_reported=1 plus INT32_MIN was incorrectly shown as NOT_REPORTED. Artifact 17779789347; SHA-256 f3830fa753ebcb7fb316b1be8791b9ee3d307801c6ed50185d13389303c7819a. Follow-up Run78 added V3 presence semantics but had a new V2 compile error.

Run #78: source ee98bdd5e1cde5a90ac0d82e40a9c85e173bf23f, parent d53b507dff620c664faf958e6c90887cb6cc4e68, Actions 51615737743. Stage 1 failed at n150-candidate-report.cpp:57 because printV2 referenced nonexistent x.cleanupReported. Artifact 17780094013; SHA-256 a99cfd03fd5e4d4895b9cb7b12ddf025fbc99d948c2ffe5b79741801f753b07b. Follow-up Run79 separated V2 sentinel and V3 presence semantics.

Run #79: source aa84a44585f8052c3c2e58e7e916c44a3a498dc4, parent ee98bdd5e1cde5a90ac0d82e40a9c85e173bf23f, Actions 51627994106. Stage0 and pinned source verification passed; Stage1 failed in bash tests/run002-vtd-native/check.sh; Stages2–6 skipped. Report process, ABI, V4 provider and NativeCachePolicy production mocks passed before integrated flow fixtures failed before acquisition (cmds=0). Root cause: NativeTranslatedHandoff::complete requires V4 cachePolicy, but tests/run002-vtd-native/flow.cpp omitted it. Artifact 17785301925, 5945 bytes; SHA-256 ba3f3e0e611bfd98520f5005cf98b51eeec68883b65232d577817a0e5a16f9bd (download verified).

Run #80 started: source 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c, parent aa84a44585f8052c3c2e58e7e916c44a3a498dc4, Actions 51628571049, job 159581914470. At 16:52 UTC Stage0 and pinned checkout/verification passed; Stage1 was in progress; Stages2–6 pending. Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh. No final result or artifact claimed.

All Runs #74–80 used the serialized offline pipeline on exact source commits; no physical GPU/DMA test was run. Runs #74–79 failed Stage1; each later run fixed the preceding first blocker, and Run80 is testing the current fixture correction.



## Run #80 completion / Run #81 start — 2026-12-24

Run #80 source 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c, parent aa84a44585f8052c3c2e58e7e916c44a3a498dc4; Actions 51628571049, job 159581914470. Stage0 and pinned RenkuOS verification PASS; Stage1 FAIL (exit 134), Stages2–6 skipped. The corrected V4 translated-DMA fixture passed. The stack probe regression passed (old frame 18,368 bytes; new bounded frame 2,752 bytes). First terminal failure was tests/run002-probe-stack/test-diagnostic-open.cpp:89: production candidate CLI correctly requested V3, but the wrapper only modeled boot result/V1/V2 and aborted on the V3 ioctl. Artifact 17786151097, size 7658, SHA-256 ac163eac456513cf876598df22ca50ab2979be17edc14853b4a546d3a307e18e; downloaded hash matched.

Run #81 source e4a048c36af68079c6dfacb5a9f17836389e0f9c, parent b23a04ceaba95d059c6af0f3686e888f628f7716; Actions 51629652282, job 159585535770. The only source change is the test wrapper tests/run002-probe-stack/test-diagnostic-open.cpp adding V3/V4 report payloads, sizes, validators and exact query counts. Run81 started at 2026-12-24 16:57:57 UTC; Stage0 PASS, pinned source checkout in progress at 16:58 UTC; Stage1–6 pending. No Run81 result is claimed.



## Run #81 completion / Run #82 start — 2026-12-24

Run #81 source e4a048c36af68079c6dfacb5a9f17836389e0f9c, parent b23a04ceaba95d059c6af0f3686e888f628f7716; Actions 51629652282, job 159585535770. Stage0 and pinned source verification PASS; Stage1 FAIL; Stages2–6 skipped. The updated diagnostic-open wrapper passed V1/V2/V3/V4 query checks and the probe stack regression passed (new bounded probe frame 2,752 bytes). First remaining failure was route-host.cpp:266, where __wrap_ioctl asserted the request must be READ_PLATFORM_V2 after V1; production CLI also requests V3/V4. Artifact 17786271968, 8779 bytes; SHA-256 3d7d2002b5a7673e09b6786b9050b39054790effa01cc2b5fb91b8e29f74e16a; downloaded hash matched.

Run #82 source bcdc2788dd2dedc166b119529b090feced6af028, parent 56eba70dd1bc331cf7fb61a2c4dc23d959d78f25; Actions 51630000517, job 159586697725. Only source change is tests/run002-probe-stack/route-host.cpp: model V3/V4 from V2, derive cleanupReported from the sentinel, validate versioned structures. At 17:00 UTC Stage0 PASS; pinned-source checkout IN_PROGRESS; Stage1–6 pending. No result or artifact claimed.



## Run #82 completion / Run #83 start — 2026-12-24

Run #82 source bcdc2788dd2dedc166b119529b090feced6af028, parent 56eba70dd1bc331cf7fb61a2c4dc23d959d78f25; Actions 51630000517, job 159586697725. Stage0 and pinned RenkuOS verification PASS; Stage1 FAIL; Stages2–6 skipped. diagnostic-open and route-host V3/V4 tests progressed past their former failures. The first remaining failure was check-route.py:120 -> classify-report.py current_idle: ValueError('invalid or inconsistent idle v1/v2'). Root cause: fixed offsets lines[-7]/[-6]/[-5] and prefix lines[:-7] were not updated after V3 insertion. Artifact 17785128303, 8781 bytes, SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd; downloaded hash matched.

Run #83 source 4426dbf1bbf714d4759313f10dc643ef0dc46edf, parent de6f3af72d9275583b73d934b3b04eac3d18fed2; Actions 51630512626, job 159588363476. Only source change is experiments/run002/kernel/classify-report.py: unique prefix-based V1/V2/V3/V4/candidate extraction, protocol order validation, V1/V2 and V2/V3 consistency, prefix boundary before V1. At 17:03 UTC Stage0 PASS; pinned checkout IN_PROGRESS; Stage1–6 pending. No result or artifact claimed.



## Run #83 Stage1 PASS / Stage2 in progress — 2026-12-24

Run #83 source 4426dbf1bbf714d4759313f10dc643ef0dc46edf, parent de6f3af72d9275583b73d934b3b04eac3d18fed2; Actions 51630512626; job 159588363476. Stage0 repository integrity PASS; pinned RenkuOS checkout and verification PASS; Stage1 CP37-D BCS0 host suite PASS; Stage2 CP35 immutable baseline replay IN_PROGRESS at 17:04 UTC; Stages3–6 pending. Stage1 covered V1/V2/V3/V4 report/ABI, V4 provider registration/lifecycle, NativeCachePolicy production open/live/close, epoch-aware handoff, translated-DMA synthetic flow, predecessor VT-d decoder matrix, reservation policy, probe stack, diagnostic-open, route-host and strict report parser. No final run conclusion/artifact/native ISO is claimed. Workflow source SHA remains 4426dbf1bbf714d4759313f10dc643ef0dc46edf; branch has a later documentation-only commit 24a728ababd78552ad14269e8d696c17ad475dd2.



## Run #83 Stage2/3 PASS; Stage4 in progress — 2026-12-24

Run #83 source 4426dbf1bbf714d4759313f10dc643ef0dc46edf; Actions 51630512626; job 159588363476. Stage0 PASS; pinned RenkuOS checkout/verification PASS; Stage1 CP37-D BCS0 host suite PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 disposable source/image staging PASS; Stage4 native BCS0 Jam targets/minimum-anyboot IN_PROGRESS at 17:05 UTC; Stage5–6 pending. This is the first run since #67 to reach native Jam. No Jam target completion, output inventory, HPKG, EFI/ESP or ISO result is claimed yet. No physical test.



## Run #83 Stage4 failure / Run #84 start — 2026-12-24

Run #83 source 4426dbf1bbf714d4759313f10dc643ef0dc46edf, parent de6f3af72d9275583b73d934b3b04eac3d18fed2; Actions 51630512626, job 159588363476. Stage0/pinned-source verification/Stage1 BCS0 host/Stage1 full-project host/Stage2 CP35 replay/Stage3 source staging PASS; Stage4 native Jam/minimum-anyboot FAIL; Stage5–6 skipped. Exact first C++ failure: Run002ReportDriver.cpp:180, duplicate status_t releasePlatformReportV4(void*) conflicts with earlier void releasePlatformReportV4(void*) at line159; access initializer then attempts to pass void(*)() to int32_t(*)(void*), with new typed acquire/release also unused under -Werror. Follow-on linker failures are missing objects caused by failed translation unit. Artifact 17786807458, size 75839; SHA-256 57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936; downloaded hash matched.

Run #84 source 6791affc2d567e61c7f335d0e54d21e1857015cc, parent db3332eca6ebc00c7b1652f939bddc944a0387ee; Actions 51631553376, job 159591846793. Removes old raw V4 module acquire/release overloads in Run002ReportDriver.cpp and adds tests in run002_platform_provider_v4.py requiring a singular typed callback pair and verifying held/refcount state. At 17:09 UTC Stage0 PASS, pinned RenkuOS checkout IN_PROGRESS, rest pending. No retest result claimed.



## Run #84 checkpoint — Stage1–3 PASS; Stage4 IN_PROGRESS · 2026-12-24

Run #84 source 6791affc2d567e61c7f335d0e54d21e1857015cc; parent db3332eca6ebc00c7b1652f939bddc944a0387ee; Actions 51631553376; job 159591846793. Stage0 repository integrity PASS; pinned RenkuOS checkout/hash verification PASS; Stage1 CP37-D BCS0 host and full-project host suites PASS (17:10:17–17:11:10 UTC); Stage2 CP35 immutable replay PASS (17:11:10–17:11:52); Stage3 disposable BCS0 source/image staging PASS (17:11:52–17:11:53); Stage4 native Jam targets/minimum-anyboot IN_PROGRESS since 17:11:53; Stage5–6 pending.
Exact host commands: bash experiments/run002/run-bcs0-host-tests.sh; bash experiments/run002/run-host-tests.sh. Stage4 target command: jam -q -j4 over the nine registered BCS0 targets, then jam -q -j4 @minimum-anyboot. No native result yet.
Run83 first Stage4 error was a duplicate void releasePlatformReportV4 conflicting with the typed status_t callback, plus unused raw overload under -Werror. Run84 deletes the stale unpaired functions and adds static regression assertions in tests/run002_platform_provider_v4.py.
At the 17:13 UTC checkpoint the Actions step remained active; no Stage4 conclusion, native inventory, HPKG/EFI/ISO or hardware test is claimed.


## Run #84 execution journal — completed SUCCESS · 2026-12-24

Run metadata:
- Repository: Cadiocto/Haiku-GPU.
- Branch: fix/intel-extreme-n150.
- Source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc.
- Parent SHA: db3332eca6ebc00c7b1652f939bddc944a0387ee.
- Pinned RenkuOS source SHA: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.
- Actions run: 51631553376; job: 159591846793.
- Job start: 2026-12-24 17:09:48 UTC; completion: 2026-12-24 17:22:31 UTC; conclusion SUCCESS.

Stage-by-stage final record:
- Stage0 repository integrity: PASS at 17:09:51.
- Pinned RenkuOS checkout: PASS, 17:09:51–17:10:17; hash verification PASS at 17:10:17; clean pinned worktree.
- Stage1 CP37-D BCS0 host suite: PASS, 17:10:17–17:11:10. CP37D_BCS0_HOST_EXIT_CODE=0; CXX_UBSAN=PASS; PYTHON_REGRESSIONS=PASS.
- Full-project host suite: PASS; FULL_PROJECT_HOST_EXIT_CODE=0.
- Stage2 CP35 immutable baseline replay: PASS, 17:11:10–17:11:52.
- Stage3 BCS0-only disposable source and image staging: PASS, 17:11:52–17:11:53.
- Stage4 exact native BCS0 Jam targets and minimum-anyboot: PASS, 17:11:53–17:22:22. NATIVE_BCS0_BUILD_EXIT_CODE=0; MINIMUM_ANYBOOT_BUILD=PASS.
- Stage5 native output inventory and RC2 qualification: PASS, 17:22:22–17:22:23. NATIVE_OUTPUT_RC2_EXIT_CODE=0; ELF64_X86_64=9/9; RC2 baseline=3/3 matched; RC2 accelerants=2/2 identical.
- Stage6 static HPKG, EFI/ESP and unbooted ISO finalization: PASS, 17:22:23–17:22:25. STATIC_HPKG=PASS; EFI_ESP=PASS; LIVE_ISO_GENERATION=PASS.
- ISO artifact upload: PASS, 17:22:25–17:22:28.
- Diagnostics artifact upload: PASS, 17:22:28–17:22:29.
- Pinned RenkuOS and candidate checkout post steps: PASS.
- Overall pipeline: OFFLINE_BCS0_PIPELINE=PASS.

Native stack evidence:
- n150_offscreen_review functions=403.
- max fixed frame and probe frame=2,824 bytes.
- direct in-module probe chain estimate=3,080 bytes.
- kernel usable stack=16,384 bytes; reserve=4,096 bytes.
- NATIVE_BCS0_STACK_AUDIT=PASS.
- Scope excludes imported functions, syscall callers and interrupt stack.

Package/EFI:
- CP37D_STATIC_PACKAGE=PASS.
- STOCK_KERNEL_DRIVER_IN_HPKG=ABSENT.
- APP_SERVER=PRESERVED.
- RC2_BASELINE=3/3_MATCHED.
- EFI BOOTX64.EFI matches the compiled loader; loader SHA-256 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19.

ISO:
- RenkuOS-N150-BCS0-Live-84.iso; 323,813,376 bytes.
- ISO SHA-256 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf.
- Artifact ID 17786348843; ZIP SHA-256 032cb5faa81b10e6e2038ef7f6abdd3f3a8e17db9227e4d575aec5b35974dd54.
- Diagnostics artifact ID 17787631200; ZIP SHA-256 a21be95b29b89d94c8d66f0220473502adb1b0e80f3895ffe7157827f08043e5.
- Both downloaded artifact ZIPs were hashed and matched the GitHub digests. The ISO was streamed from the ISO artifact ZIP and independently hashed; digest matched. The ISO itself was not modified.

Non-claims and next owner step:
- ISO generated; ISO boot NOT_RUN; QEMU/OVMF NOT_RUN; physical CHUWI GPU test NOT_RUN.
- Hardware acceptance NOT_CLAIMED; hardware 2D/3D and media decode NOT_QUALIFIED.
- Latest physical report remains Owner Run66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE; verification NONE; outcome BLOCKED.
- Project Owner independently verifies ISO #84 on CHUWI and returns ISO hash/boot/desktop/kernel evidence, read-only n150-report, and full n150-candidate-report V1/V2/V3/V4 including cache_policy_v4 reason/stage/item, valid flags, mapping/native statuses, owner/sample stability, selected PAT, VM MOCS/PAT/L3CC states, both samples and cleanup fields.
- No physical work was performed by this executor. The report is diagnostic only; DMA transition or GPU submission requires separate explicit Owner approval. Keep the Run66 blocker open until its exact V4 branch is proven.



## Run #85–#87 execution journal — 2026-12-25

1. Run85 source: 24dbddfd67d8839c7ed8b04e561b140c3e7736c0; 12 changed files; Gen12 cache-table lifecycle + all-engine quiesce + VT-d park/unpark correction + new tests. Actions 51674361676 failed Stage1 at tests/run002_native_mmio.cpp:181 (l3Regs unused, strict -Werror). Stage0 and pinned RenkuOS SHA verification passed. Artifact 17803977431, sha256 cbd63365df22d45dcd0f2464f14561ba134d87bf90f803cbd30a23d8ef1bb5d2.
2. Run86 test follow-up: d54bb2bd286db9fa3be76112d38f8d82aa2698fd; 2 test files changed. Actions 51674721371 passed native MMIO, NativeCachePolicy production open/live/close, handoff and V4 provider tests. 233/233 synthetic VT-d transitions and 18/18 translated integration profiles also passed; later per-provider cases 1, 4 and 6 hit flow.cpp:327 assertion because the display snapshot area was incorrectly prohibited while active root was in place. Artifact 17804502348, sha256 5c684c7581f8ceb88ca6dca1304a5fff44cdaf82725da5e36b99b42b08bb4871.
3. Run87 test-model fix: aa18dda0dae8e80d64f9237e5a61e106eafa20ee; only tests/run002-vtd-native/flow.cpp changed. Picture snapshot is now independently tracked; only that small display buffer may be allocated during active translated VT-d lifetime. DMA data and SLPT allocations still require inactive root. Release checks snapshot area has been deleted. Actions 51675314702 in progress; Stage0 PASS; pinned checkout still running at last query.
4. No Stage2–6 result, native image, HPKG, EFI/ESP or ISO from Runs85–87. No physical test or GPU submission. RC2 and pinned RenkuOS source are unchanged.


## Run #87–#90 execution update — 2026-12-25

- Run87: source aa18dda0dae8e80d64f9237e5a61e106eafa20ee; Stage1 failed at LostPark provider case4 after display snapshot fix. Artifact 17803563471.
- Run88: source cf47eaf309f04ba4e8614f66b8596d96c4b53877; Stage1 compile failed due undeclared test-model flag in modelPost. Artifact 17805047415.
- Run89: source 264ff8eedf031e9c8b5334e7d32badb4fe5db253; Stage1 failed stale static contract assertion. Artifact 17803764140.
- Run90: source 7705ae5edef52e1c8caeb76910c62c01b8a7d5bd; Stage0–3 PASS, Stage4 native Jam/minimum-anyboot IN_PROGRESS. No Stage5/6 results yet.
- Run90 includes passing whole Stage1 host suite, which covers the NativeCachePolicy production mock, native MMIO, handoff, VT-d predecessor tests, RCS STOP timeout/quarantine simulation and static contracts.
- No new ISO, physical test or GPU submission. RC2 and pinned source are unchanged.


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
