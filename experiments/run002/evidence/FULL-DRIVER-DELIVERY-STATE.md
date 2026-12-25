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

## CURRENT PROJECT STATE — RUN #92 COMPLETE · 2026-12-25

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


The older Run #92 IN_PROGRESS block below is a timestamped interim observation and is superseded by this final successful completion record. Historical Run #85–#91 entries remain preserved.

---

## CURRENT EXECUTION CHECKPOINT — RUN #92 IN PROGRESS · 2026-12-25

Repository: Cadiocto/Haiku-GPU  
Branch: fix/intel-extreme-n150  
Current source SHA: d21536d3e067db588e43c2033e6e4b57cb590930  
Source fix commit: 462b89dfaa2a551fc192591166d13354b45e08d7  
Staging correction commit: d21536d3e067db588e43c2033e6e4b57cb590930  
Pinned RenkuOS source: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d

Run #90 (Actions 51676769046, source 7705ae5edef52e1c8caeb76910c62c01b8a7d5bd) is FINAL SUCCESS, all offline Stages 0–6 PASS. Its ISO SHA-256 is b7f2241fd3515123e332d9f27d09befbe16dc9331c56b67f69bfb35c782e30cf; ISO artifact 17805521661. Diagnostics artifact 17804499110, ZIP SHA-256 652765f12eeef604c106272627ba33081650aab9f1e8fc140e26c78ae3f61132. Run90 was offline BCS0-only qualification; ISO boot, QEMU/OVMF and physical GPU remain NOT_RUN.

Run #91 (Actions 51767196474, source 462b89dfaa2a551fc192591166d13354b45e08d7) passed Stage0–3 and Stage1 host qualification, then Stage4 failed because NativeMmioPage.h was absent from the disposable RenkuOS source staging list. The header was copied into the source module in the follow-up staging fix. Run91 diagnostics artifact 17840788974, ZIP SHA-256 d6c0d21ed349c51634e8f93ef7deed4b4649b70ecabed6087c58e2cfebb2ea12. Cascading linker missing-object errors are not separate root causes.

Run #92 / Actions 51767905819, source SHA d21536d3e067db588e43c2033e6e4b57cb590930, is IN_PROGRESS. Stage0 repository integrity PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0 source/image staging PASS; Stage4 native Jam/minimum-anyboot IN_PROGRESS; Stages5–6 pending. No Run92 native inventory, ISO or hardware outcome is claimed until the workflow finishes.

MMIO register-location correction: Intel i915 v6.16 defines FORCEWAKE_ACK_RENDER_GEN9=0xD84, VDBOX ACK at 0xD50+n*4 and VEBOX ACK at 0xD70+n*4. These are BAR page 0 (BAR+0x0000), not BAR+0xD000. BAR+0xD000 would be the wrong MMIO address. Production hardening now enforces 4-KiB bounds and BAR-page-to-DWORD index checks rather than relocating these accesses incorrectly.

Physical qualification remains Owner-controlled. Latest Owner physical blocker still reports MEMORY_POLICY_REJECTED/acquire_policy/-2147483633, cleanup 0, DMA NOT_STARTED, GPU_SUBMISSION NONE, verification NONE. No physical CHUWI test was performed by this executor. RC2 and pinned RenkuOS source remain immutable. Full 2D/display composition, RCS/3D, Mesa/Iris/OpenGL, VCS/VDBox decode, Media Kit, recovery/soak and full release remain unfinished.

---

# FULL DRIVER DELIVERY STATE — current · 2026-12-25

## Run #84 offline BCS0 result

Run #84 / Actions 51631553376 completed SUCCESS at source SHA 6791affc2d567e61c7f335d0e54d21e1857015cc. All offline stages 0–6 PASS: repository integrity, pinned source verification, BCS0 and full-project host suites, CP35 replay, source staging, native Jam/minimum-anyboot, native inventory/RC2, static HPKG, EFI/ESP and unbooted ISO generation.

Native evidence: ELF64 x86-64 9/9; RC2 baseline 3/3 matched; RC2 accelerants 2/2 identical; native stack audit PASS. HPKG preserves app_server and contains no stock kernel driver. EFI/ESP verification PASS and BOOTX64.EFI matches the compiled loader.

ISO: RenkuOS-N150-BCS0-Live-84.iso
SHA-256: 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf
Artifact ID: 17786348843
Artifact ZIP SHA-256: 032cb5faa81b10e6e2038ef7f6abdd3f3a8e17db9227e4d575aec5b35974dd54

Diagnostics artifact ID: 17787631200
Diagnostics ZIP SHA-256: a21be95b29b89d94c8d66f0220473502adb1b0e80f3895ffe7157827f08043e5

## Hardware validation remains open

ISO boot NOT_RUN; QEMU/OVMF NOT_RUN; physical CHUWI GPU test NOT_RUN. Hardware 2D, 3D, Mesa/Iris/OpenGL and hardware media decode remain NOT_QUALIFIED. Full driver delivery remains incomplete.

Last Owner hardware result remains Run #66 MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE; verification NONE; outcome BLOCKED.

## Next gate: Owner report from CHUWI

The Project Owner will verify ISO #84 and return:
- exact ISO SHA-256, boot/desktop status, boot media/firmware mode and relevant kernel logs;
- n150-report output: PCI 8086:46D4/subsystem 1E50:8039, DMAR/DRHD/RMRR/address width and EFI inventory;
- n150-candidate-report complete V1/V2/V3/V4 and candidate_execution output;
- V4 reason/stage/item, valid_flags, native and mapping statuses, owner/sample stability, selected PAT, VM MOCS/PAT/L3CC states, sample0/sample1 MOCS3/PAT/L3CC and cleanup fields;
- exact first failure and DMA/submission/verification/outcome state.

V4 is required to classify the old cache-policy refusal. Diagnostics do not authorize a GPU exercise. Any DMA transition or GPU submission needs separate explicit Owner approval. Keep the Run #66 blocker open until evidence is received.

## Current delivery state — 2026-12-24 17:13 UTC · Run #84

Run #84 / Actions 51631553376, source 6791affc2d567e61c7f335d0e54d21e1857015cc: Stage0, pinned source verification, Stage1 BCS0 host suite, full-project host suite, Stage2 CP35 replay and Stage3 source/image staging all PASS. Stage4 native Jam/minimum-anyboot is IN_PROGRESS since 17:11:53 UTC; Stages5–6 pending. No native output, HPKG, EFI/ESP or ISO result yet.

## Current delivery state — 2026-12-24 17:09 UTC · Run #84

Run #83 / Actions 51630512626, source 4426dbf1bbf714d4759313f10dc643ef0dc46edf: Stage0, pinned source verification, Stage1 BCS0 host suite, full-project host suite, Stage2 CP35 replay and Stage3 source/image staging all PASS. Stage4 native Jam/minimum-anyboot FAIL at the first C++ compile of Run002ReportDriver.cpp because an obsolete void releasePlatformReportV4 helper conflicted with the status_t callback and bypassed the cookie-managed module reference. Artifact 17786807458, 75,839 bytes, SHA-256 57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936 (downloaded hash matched).

Run #84 source 6791affc2d567e61c7f335d0e54d21e1857015cc (parent db3332eca6ebc00c7b1652f939bddc944a0387ee) removes obsolete raw V4 acquire/release helpers and adds static regression assertions in tests/run002_platform_provider_v4.py. Actions 51631553376 / job 159591846793: Stage0 PASS; pinned source checkout IN_PROGRESS at 17:09 UTC; Stage1–6 pending. No new native output/ISO yet.

## Current delivery state — 2026-12-24 17:05 UTC · Run #83

Run #83 / Actions 51630512626, source 4426dbf1bbf714d4759313f10dc643ef0dc46edf: Stage0, pinned source verification, Stage1 host suite, Stage2 CP35 immutable baseline replay, and Stage3 disposable BCS0 source/image staging all PASS. Stage4 exact native Jam targets/minimum-anyboot is IN_PROGRESS; Stage5–6 pending. This is the first run since #67 to reach Stage4. No Jam target, native inventory, HPKG, EFI/ESP or ISO result is yet claimed.

## Current delivery state — 2026-12-24 17:04 UTC · Run #83

Run #83 / Actions 51630512626, source 4426dbf1bbf714d4759313f10dc643ef0dc46edf: Stage0, pinned source checkout/verification and Stage1 CP37-D BCS0 host qualification all PASS; Stage2 CP35 immutable baseline replay IN_PROGRESS; Stages3–6 pending. Stage1 passed the V1/V2/V3/V4 report fixtures, V4 provider/NativeCachePolicy and handoff, translated-DMA host flow, synthetic predecessor parser matrix, probe stack, diagnostic-open, route-host and strict idle report parser. No artifact/native image/ISO is yet claimed at this checkpoint.

Run #82 (source bcdc2788dd2dedc166b119529b090feced6af028; Actions 51630000517) failed Stage1 because classify-report.py used fixed negative line offsets from before V3 was added. Artifact 17785128303, 8,781 bytes, SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd (downloaded hash matched). Run #83 changed the parser to locate unique versioned report records by prefix and check order plus snapshot consistency.

## Current delivery state — 2026-12-24 17:03 UTC · Run #83

Run #82 (source bcdc2788dd2dedc166b119529b090feced6af028; Actions 51630000517) passed the diagnostic-open and route-host V3/V4 mocks, but failed Stage1 when classify-report.py used fixed negative line offsets from the pre-V3 report grammar. Inserting the V3 record shifted positions and led to ValueError('invalid or inconsistent idle v1/v2'). Artifact 17785128303, 8,781 bytes, SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd (downloaded hash matched).

Run #83 source 4426dbf1bbf714d4759313f10dc643ef0dc46edf (parent de6f3af72d9275583b73d934b3b04eac3d18fed2) updates only experiments/run002/kernel/classify-report.py to locate unique versioned report records by prefix, verify V1/V2/V3/V4 order, and enforce snapshot consistency. Actions 51630512626 / job 159588363476: Stage0 PASS; pinned source checkout IN_PROGRESS at 17:03 UTC; Stage1–6 pending. No new native image or ISO.

## Current delivery state — 2026-12-24 17:00 UTC · Run #82

Run #81 (source e4a048c36af68079c6dfacb5a9f17836389e0f9c; Actions 51629652282) passed the read-only CLI diagnostic-open test for V1–V4 and the probe stack regression, but failed Stage1 at route-host.cpp:266 because that host mock still expected only the V2 ioctl after V1. Artifact 17786271968, 8,779 bytes, SHA-256 3d7d2002b5a7673e09b6786b9050b39054790effa01cc2b5fb91b8e29f74e16a (downloaded hash matched).

Run #82 source bcdc2788dd2dedc166b119529b090feced6af028 (parent 56eba70dd1bc331cf7fb61a2c4dc23d959d78f25) updates only tests/run002-probe-stack/route-host.cpp with validated V3/V4 payloads consistent with V2. Actions 51630000517 / job 159586697725: Stage0 PASS; pinned source checkout IN_PROGRESS at 17:00 UTC; Stage1–6 pending. No new native image or ISO.

## Current delivery state — 2026-12-24 16:58 UTC · Run #81

Run #80 (source 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c; Actions 51628571049) failed Stage1 after its V4 translated-DMA fixture and VT-d regression matrix passed. The first terminal error was in tests/run002-probe-stack/test-diagnostic-open.cpp:89: the fixture rejected the valid V3 ioctl because it only modeled boot result/V1/V2, while the production CLI requests V1–V4. Artifact 17786151097, 7658 bytes, SHA-256 ac163eac456513cf876598df22ca50ab2979be17edc14853b4a546d3a307e18e (downloaded hash matched).

Run #81 source e4a048c36af68079c6dfacb5a9f17836389e0f9c (parent b23a04ceaba95d059c6af0f3686e888f628f7716) updates only the read-only CLI test wrapper with V3/V4 payloads, size checks and validators. Actions 51629652282 / job 159585535770: Stage0 PASS; pinned source checkout was IN_PROGRESS at 16:58 UTC; Stage1–6 pending. No new ISO or physical test.

## CURRENT EXECUTION STATE — 2026-12-24 16:52 UTC · Run #80

- Current source SHA: 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c (parent aa84a44585f8052c3c2e58e7e916c44a3a498dc4), branch fix/intel-extreme-n150.
- Run #80 / Actions 51628571049, job 159581914470: Stage 0 PASS; pinned RenkuOS checkout and verification PASS; Stage 1 IN_PROGRESS; Stages 2–6 pending.
- Run #79 / Actions 51627994106 failed Stage 1 in tests/run002-vtd-native/check.sh because the integration mock omitted required V4 cachePolicy callback. Run #80 adds an epoch-checked callback and validates CachePolicyDiagnostic.
- Run #79 artifact 17785301925, ZIP SHA-256 ba3f3e0e611bfd98520f5005cf98b51eeec68883b65232d577817a0e5a16f9bd; downloaded hash matched.
- Run #78 CLI blocker corrected in #79: V2 is sentinel-based; V3 is presence-bit based. V1/V2/V3 ABI unchanged; process regressions reached/passed in #79.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs absent. No local git status or local host-suite result claimed.
- Latest Owner physical evidence remains Run #66 MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No hardware exercise was run.
- Runs #71–#80 have not qualified a new native image/HPKG/EFI/ESP/ISO. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run #80 Stage 1, then continue serialized qualification and M0–M8. No physical test without explicit Owner approval.

## CP37-D Run #67 — Run66 MEMORY_POLICY_REJECTED diagnosis opened · 2026-12-24

**Branch:** fix/intel-extreme-n150  
**Source HEAD:** `ef6120939f7bdeef95462a829ea63837489f3d3c`  
**Parent:** `4c064aea9c1c634046da784999d6f9655dc2b61b`  
**Run66:** SUCCESS offline BCS0 stages 0–6; physical run BLOCKED before DMA/GPU submission.  
**Run67 status:** source trace and primary-source research in progress.  

### Run66 evidence reconciled

- Actions 51437411454, source 4c064aea9c1c634046da784999d6f9655dc2b61b, conclusion SUCCESS, stages 0–6.
- ISO artifact 17705554328; ZIP SHA-256 aa1451f1759acdc634f059c582189f67021c63e47442c89d3f7d0af732df49d0; inner ISO 323813376 bytes, SHA-256 38a8bd0389d5ac4619e3f7b713fdca40e1a58f2a6d2123e1fd790afabe70491b.
- Evidence artifact 17708035376, ZIP SHA-256 1b99c3c6b56639e95206a8b69e13f3052f1d6fb315087ea95abf2b9e6514c28a.
- Owner photographs: phase armed; prior_aw=2; selected_aw=2; format_known=1; first_failure MEMORY_POLICY_REJECTED; failure_stage acquire_policy; native_status -2147483633 (B_NOT_ALLOWED); cleanup_status 0; candidate_execution BLOCKED; DMA NOT_STARTED; GPU submission NONE; verification NONE.
- This confirms predecessor decode and register arm advanced beyond the previous Run63 large-page failure. It does not confirm DMA transition or a submitted GPU command.

### Exact source trace and unresolved branch

- CandidateBootExercise.cpp::launch() invokes CandidateEngineOwner::start().
- CandidateEngineOwner.cpp::start() invokes NativeCopySession::start().
- NativeCopySession.cpp lines64–74: NativeForcewake acquire succeeds; the powered/exclusive BCS0 owner is rechecked; then NativeCachePolicy::open() is called. A non-B_OK result is mapped to N150_FAIL_STAGE_ACQUIRE_POLICY / N150_FAIL_MEMORY_POLICY_REJECTED. NativeGpuMmio::open() is after this point and was not reached.
- CandidateBootExercise maps JobStatus::Blocked/StageFailed to the same summary and B_NOT_ALLOWED, so the public Run66 report cannot identify the inner cache-policy predicate.
- NativeCachePolicy.cpp open() has independent rejection points for epoch/owner/BAR validity; VM descriptor states at BAR+0x4000 and BAR+0xb000; map_physical_memory return; null view; and live() sample/owner validation. live() samples MOCS3, PAT0..3, and LNCFCMOCS1 twice, selects a common UC PAT index, validates the fixed tuple and rechecks owner. No current V4 subreason exists.
- The exact failing inner branch remains UNKNOWN. No guard was modified.

### VM source semantics verified against pinned RenkuOS

- RenkuOS Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, src/system/kernel/vm/vm_page.cpp, vm_lookup_page() line3149: returns NULL outside the physical page-descriptor array range, otherwise returns the corresponding vm_page slot.
- headers/private/kernel/vm/vm_types.h lines181–193 define page states, including PAGE_STATE_UNUSED.
- src/system/kernel/vm/vm.cpp lines2277–2369: vm_map_physical_memory creates a device cache, maps the area, requests arch_vm_set_memory_type with the selected memory type (B_UNCACHED_MEMORY in this driver), then maps pages. It can fail before the mapping is established.
- A NULL vm_lookup_page result is not proof of RAM ownership conflict or proof of safety outside the managed descriptor range. The existing State()!=UNUSED guard is preserved pending exact evidence.

### Primary-source pins and initial findings

- Linux v6.6 ffc253263a1375a65fa6c9f62a893e9767fbebfa; v6.16 038d61fd642278bab63ee8ef722c50d10ab01e8f; current 86d355d34e65da9a2d131bbebaa247b6b049823a.
- FreeBSD drm-kmod a6dd136bda189c218af82fb446a7f3f7b1ae32ab; its README says the DRM drivers are Linux source ported using LinuxKPI.
- WhateverXe 6a928354b034fa6f43eafba795d0293a6d8ea37c; WhateverXe-Graphics 85767abfcebaa200b4fee22a1a198d08c9bdb1b0.
- Intel media-driver 23f86d14d063add894e1dba98519823424071533; libva ef55beca983c7a6b0fa43ca6ae45a5a8e27a5a42; gmmlib 9bb7b2c24ce5b1fce3c92c6f8de7e8cf8d8ae9a1.
- Linux Gen12 MOCS entry3 = Base-Uncached: control 0x5 and L3CC 0x10. GEN12 global MOCS offsets, PAT index offsets and L3CC register packing are documented in research docket. Linux TGL PPAT default slots0..7 are 3,1,2,0,3,3,3,3. These are initialization references, not Run66 raw live values; no programming or policy broadening is authorized.
- Exact Mesa GitLab revision and exact ADL-N forcewake request/ack pair verification remain open.

### Files published in this checkpoint

- experiments/run002/research/OPEN-SOURCE-COMPARISON.md
- experiments/run002/research/ADLN-MOCS-PAT-PPAT-AUDIT.md
- experiments/run002/research/ADLN-FORCEWAKE-ENGINE-TOPOLOGY-AUDIT.md
- experiments/run002/research/RCS-MESA-IRIS-OPENGL-AUDIT.md
- experiments/run002/research/MEDIA-VDBox-VAAPI-AUDIT.md
- experiments/run002/research/HAIKU-APPSERVER-MEDIAKIT-INTEGRATION-AUDIT.md
- experiments/run002/research/LICENSING-PROVENANCE.md
- experiments/run002/research/FULL-DRIVER-GAP-MATRIX.md
- experiments/run002/evidence/CP37D-RUN67-LIVE-JOURNAL.md

### Not performed yet

No Run67 source modification, test, native build, ISO generation or hardware run. No physical CHUWI operation is authorized by this order beyond the already-completed Run66.

### Next action

Add a versioned cache-policy V4 diagnostic subreason channel while preserving public v1/v2/v3 layouts and all acceptance checks. Distinguish VM descriptor conflict, owner loss, mapping failure (with returned native status), null mapping, MOCS/PAT/L3 mismatch, no common PAT, read instability and owner loss after sampling. Build an actual open/live host mock and forcewake host mocks, run focused/local/full host tests, then one serialized GitHub pipeline.

## CP37-D Run #66 — inactive R/W entry fix under qualification · 2026-12-24

**Current branch HEAD:** `4c064aea9c1c634046da784999d6f9655dc2b61b` (Run #66 source).  
**Run #66 Actions:** `51437411454`, current status IN_PROGRESS. At this checkpoint Stage 0–3 PASS, Stage 4 exact native BCS0 Jam targets/minimum-anyboot IN_PROGRESS. Stage 5/6 not yet reported.

### Last completed build: Run #65

- Actions Run #65 ID `51435908916`, source `7a8d220af2465f0615242aa9191f25a2d23ff336`, conclusion SUCCESS; all Stages 0–6 PASS.
- BCS0 host suite PASS, CXX UBSan PASS, Python regressions PASS; full repository host suite PASS. The synthetic predecessor decoder matrix passed on this version, including 3-/4-level trees, bit 7 at PTE, 2-MiB/1-GiB leaves, capabilities, permissions as then tested, invalid formats, page ownership and recheck.
- CP35 baseline replay PASS; BCS0 source staging PASS; native BCS0 Jam and minimum-anyboot PASS; nine ELF64 x86-64 targets; RC2 baseline 3/3; accelerants 2/2 identical; native stack audit PASS; HPKG static checks and EFI/ESP verification PASS.
- Run #65 ISO artifact ID `17706173314`; ZIP size 323,825,984 bytes; GitHub ZIP digest `sha256:494d06efda467cceca5c7e4296f726e87099b8733def2ee4dfc77c16937307ae`. Inside: ISO size 323,813,376 bytes; SHA-256 `3ae77425e9c59e46c17235fb5fdf7979e75b9331f06e07ba779777916dcbf4fd` (matched extracted manifest and independent sha256sum). Evidence artifact ID `17706292936`; ZIP digest `sha256:27183008719ecdabc8acc19bd805330084a5bb286ce665fa842cd6232c056aaf`.
- Both artifact ZIP archives passed `unzip -t`. The ISO was not booted. No QEMU/OVMF or physical GPU test. Hardware acceptance remains NOT_CLAIMED.
- Note: the evidence ZIP's internal `SHA256SUMS` references the complete runner `out/` tree; the ISO artifact does not contain all 103 referenced files, so full-tree manifest verification was not attempted locally. The ISO digest and both artifact ZIP digests were independently verified.

### Current correction under Run #66

Intel VT-d Rev.4.1 §3.5: an SS entry with R=W=0 is not used to reference another paging entry or map a page. Run #64 source commit `4c064aea...` now skips it before any level/address/reserved-field processing; the new test proves an inactive child table is never read or retained. Run #65 predates this correction and does not qualify it. Run #66 Stage 1 has passed on the corrected source; Stage 4 remains in progress.

**Full product status: NOT DELIVERED.** The pipeline still builds a BCS0-only image. RCS/3D, Mesa/Iris, hardware media decode, full 2D and compositor/present are not physically qualified.

---

## CP37-D Run #65 — intermediate runner state + R/W=00 source correction queued · 2026-12-24

**Latest source HEAD at checkpoint:** `7a8d220af2465f0615242aa9191f25a2d23ff336`. The following R/W=00 parser correction is prepared in the next commit and is NOT part of the current Run #65 source.

- Run #65 Actions ID `51435908916`, source `7a8d220af2465f0615242aa9191f25a2d23ff336`: Stage 1 host qualification PASS, Stage 2 CP35 immutable baseline PASS, Stage 3 BCS0 source/image staging PASS. Stage 4 exact native BCS0 Jam targets and minimum-anyboot was still in progress at this checkpoint. Stage 5/6 and ISO result are not yet claimed.
- Stage 1 now includes both the existing BCS0 host contract suite and the full repository host suite as separate checks; the complete Stage 1 job passed.
- A follow-up spec review caught an additional decoder issue: VT-d Rev.4.1 §3.5 says R=W=0 second-level entries are not used to reference tables or map memory. The first parser revision would follow such a pointer. The next commit skips inactive entries before address/format handling and tests that the child PFN is neither read nor retained.
- Run #66 is expected to validate that follow-up through the serialized Actions group. Do not mix it with the Run #65 source currently building.
- Product status remains NOT DELIVERED. Current Jam build is BCS0-only; RCS/3D/media/compositor native acceptance remains unqualified.

---

# FULL DRIVER DELIVERY — STATE REGISTER

**Last updated:** 2026-12-24, Run #65 Stage1–3 PASS, Stage4 active; R/W=00 follow-up prepared for Run #66.  
**Branch:** `fix/intel-extreme-n150`  
**Base:** `RenkuOS/Source@1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`  
**Product status:** **NOT DELIVERED**.

## Current evidence state

| Workstream | SOURCE | HOST | NATIVE BUILD / IMAGE | HARDWARE | PRODUCT |
|---|---|---|---|---|---|
| VT-d predecessor decode | Run #64 level-aware parser source published; review pending | Run #65 full host Stage1 PASS; R/W=00 follow-up host validation pending Run #66 | Run #63 BCS0-only image is historical baseline | Run #63 blocked before DMA | Not accepted |
| BCS0 copy/fill | Existing code; execution proof absent | Existing historical tests; Run #64 full suite pending | Run #63 BCS0 image only | No GPU command was submitted in Run #63 | Not accepted |
| Full 2D/BLT | Partially present; integration audit pending | Full host suite pending | Not qualified | Not qualified | Not qualified |
| Desktop composition/present | Not qualified | Not qualified | Not qualified | Not qualified | Not qualified |
| RCS/3D/PPGTT | Source exists; completeness not audited | Full host suite pending | Not qualified | Not qualified | Not qualified |
| Mesa/Iris/OpenGL | ABI/integration not accepted | Not qualified | Not qualified | Not qualified | Not qualified |
| Hardware media decode | Not qualified | Not qualified | Not qualified | Not qualified | Not qualified |
| Video/application integration | Not qualified | Not qualified | Not qualified | Not qualified | Not qualified |

## Run #63 anchor

- Actions run 51409085629 / Run #63 / source fc17c6284c824c891b2d7fa9949a0a9007d9cd00 / conclusion SUCCESS.
- This run's workflow was BCS0-only; it built nine BCS0-related targets and an unbooted ISO. ISO SHA-256: `ca1066f3b2878a41cd92dc7d15898cd04ea49eea512a64dcd0419f7ed329f8ee`.
- Owner physical photo transcription: `LARGE_PAGE_UNSUPPORTED` at `prior_tree_decode`; cleanup OK; DMA NOT_STARTED; GPU submission NONE; verification NONE. No raw entry/level/index was recoverable from the photo.

## Run #64 current checkpoint

- Source implements level-aware second-stage decoding, SLLPS/SC plumbing and bounded failure location output. New synthetic tests and full host-suite workflow wiring are present in the implementation commit; exact SHA is recorded in Run64 Live Journal.
- Run #64 Actions 51435281402 failed Stage 1 on kernel-only `dprintf` not declared in POSIX native-flow host mock, after earlier BCS0 and VT-d transition tests passed. The new parser suite and full project suite were not reached. Native build/ISO were skipped. A `__HAIKU__` guard correction is being committed for the next run.
- Full driver remains incomplete. M0–M8 acceptance program is in `FULL-DRIVER-DELIVERY-ROADMAP.md`.

## Release and safety invariants

VT-d/IOMMU/DMA isolation, DMAR/RMRR, PCI ownership, GGTT/PPGTT memory lifetime, command validation, cache coherence, fences, retirement, reset and quarantine are non-negotiable. Unknown completion is GPU_UNCERTAIN/QUARANTINED. No physical CHUWI operation is performed by CI or the executor.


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


## Historical checkpoint — Run #71 was pending at this time · 2026-12-24 (superseded by Runs #72–#80)

Current source checkpoint is `cfe26aa5dce9af8c4e41cbbba75ca306a45db5f3` (parent `0db55d8ea9047e80fc50b586f987ceb55bed3b49`). Run #71 / `51612128670` was queued against that exact SHA. Source implementation is published, but no current host, native or hardware PASS is recorded until runner evidence and (separately) Owner hardware evidence exist.

V4 provider, cache-policy epoch callback, report CLI and tests are source-level changes only at this checkpoint. BCS0 remains the only target selected by the current offline image workflow. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT DELIVERED. No release ISO is claimed. RC2 remains immutable.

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


## Run #71 result / Run #72 status — 2026-12-24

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

Full graphics/media stack remains NOT DELIVERED. No current ISO or hardware qualification PASS exists.

## Run #72 / Run #73 status — 2026-12-24

## Run #72 failure and Run #73 evidence-order correction — 2026-12-24

- Run #72 / Actions ID `51612717014`, source SHA `e882a8f368b268d517081e0d70c9afd3754fd8e9`: Stage 0 and pinned RenkuOS verification passed; Stage 1 failed in `tests/run002_native_cache_policy.cpp:120`; Stages 2–6 were skipped.
- Exact failing condition was the test expecting SAMPLE0 to remain unset immediately after successful `NativeCachePolicy::open()`. Source inspection established that `open()` itself calls `live(epoch)` before setting `CACHE_VALID_OPEN_COMPLETE`. Therefore the two bounded samples, sample-stability flag and selected PAT must already be present when OPEN_COMPLETE is published.
- Run72 artifact ID `17777904883`; uploaded ZIP SHA-256 `0a7a00bb207187f091fae750edd3fdd6542530b9a271484f32ceff067dc1c277`.
- Correction: `validCachePolicyDiagnostic()` now requires EPOCH, OWNER_CHECK, BAR, both VM slots, both mappings and views, SAMPLE0, SAMPLE1, SAMPLE_STABILITY and SELECTED_PAT before accepting OPEN_COMPLETE. The production-path test now expects those evidence flags immediately after open and before the subsequent explicit `privatePat()` read.
- Source commit: `22fbe49a12a0a54eef2c5bd846f17345c75be6c3`, parent `ab796808d0bff1a57ea649b5267980ce7f8825a9`.
- Run #73 / Actions ID `51613399063` was created from this exact source SHA and is `in_progress` at this journal timestamp.
- The V4 handoff/provider fixtures still have not been reached by a successful Stage 1. No native build, ISO or physical test is claimed.

Full graphics/media stack remains NOT DELIVERED; no native ISO or hardware qualification PASS exists.


## Run #74–80 continuation — 2026-12-24

Run #74: source 7cb11d73dea923a1d92a81e83ae8d7ae2059aa7a, parent 6d75964acc4303fd36a997b00554b72b847a9d0f, Actions 51614037725. Stage 1 failed because V2/V3 status helper declarations preceded the type declarations. Artifact 17780165587; SHA-256 3cca61b2a6660cf4e92da13177336e14ee3bb922ebc8f37c7a82103f3b1b7eb7. Follow-up Run75 reordered declarations.

Run #75: source 2d0b1c3394ab4b8479c988cee517cebdf8948fc1, parent 7cb11d73dea923a1d92a81e83ae8d7ae2059aa7a, Actions 51614692077. Stage 1 failed because the V4 provider callback fixture signature did not match production ABI. Artifact 17779434917; SHA-256 1120dc8f0df38f2176c94fd3ab3a9c2506e6da625053dd01fd865e27751ef5fa. Follow-up Run76 corrected the signature.

Run #76: source 909d21750536a0d00e951925b175c5febeb38889, parent 2d0b1c3394ab4b8479c988cee517cebdf8948fc1, Actions 51615015807. Stage 1 failed at tests/run002_platform_provider_v4.py:51 because the static fixture expected obsolete literal version/size assignments. Artifact 17779823669; SHA-256 298f74c4699b3400ddfdcfec60e75b81fdf06f3e618554c6f797c11e891e6eee. Follow-up Run77 updated the fixture without weakening lifecycle assertions.

Run #77: source d53b507dff620c664faf958e6c90887cb6cc4e68, parent 909d21750536a0d00e951925b175c5febeb38889, Actions 51615349433. Stage 1 failed in report-process cleanup_oom: V3 cleanup_reported=1 plus INT32_MIN was incorrectly shown as NOT_REPORTED. Artifact 17779789347; SHA-256 f3830fa753ebcb7fb316b1be8791b9ee3d307801c6ed50185d13389303c7819a. Follow-up Run78 added V3 presence semantics but had a new V2 compile error.

Run #78: source ee98bdd5e1cde5a90ac0d82e40a9c85e173bf23f, parent d53b507dff620c664faf958e6c90887cb6cc4e68, Actions 51615737743. Stage 1 failed at n150-candidate-report.cpp:57 because printV2 referenced nonexistent x.cleanupReported. Artifact 17780094013; SHA-256 a99cfd03fd5e4d4895b9cb7b12ddf025fbc99d948c2ffe5b79741801f753b07b. Follow-up Run79 separated V2 sentinel and V3 presence semantics.

Run #79: source aa84a44585f8052c3c2e58e7e916c44a3a498dc4, parent ee98bdd5e1cde5a90ac0d82e40a9c85e173bf23f, Actions 51627994106. Stage0 and pinned source verification passed; Stage1 failed in bash tests/run002-vtd-native/check.sh; Stages2–6 skipped. Report process, ABI, V4 provider and NativeCachePolicy production mocks passed before integrated flow fixtures failed before acquisition (cmds=0). Root cause: NativeTranslatedHandoff::complete requires V4 cachePolicy, but tests/run002-vtd-native/flow.cpp omitted it. Artifact 17785301925, 5945 bytes; SHA-256 ba3f3e0e611bfd98520f5005cf98b51eeec68883b65232d577817a0e5a16f9bd (download verified).

Run #80 started: source 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c, parent aa84a44585f8052c3c2e58e7e916c44a3a498dc4, Actions 51628571049, job 159581914470. At 16:52 UTC Stage0 and pinned checkout/verification passed; Stage1 was in progress; Stages2–6 pending. Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh. No final result or artifact claimed.

All Runs #74–80 used the serialized offline pipeline on exact source commits; no physical GPU/DMA test was run. Runs #74–79 failed Stage1; each later run fixed the preceding first blocker, and Run80 is testing the current fixture correction.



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



## Full driver delivery — engineering checkpoint Runs #85–#87 · 2026-12-25

The immediate Run84 physical blocker remains open: stable MOCS3 0x31, PAT0–3 0x03, L3CC pair 0x00170013; failure MEMORY_POLICY_REJECTED/acquire_policy/-2147483633; cleanup 0; DMA not started; no GPU submission or verification.

Implemented in Run85 source commit 24dbddfd67d8839c7ed8b04e561b140c3e7736c0: 64-entry Gen12 global MOCS table, 8-entry GPU PAT table, 32 L3CC pair registers; snapshot and restore of pre-driver table values; owner-gated full-engine quiesce, forcewake-held writes, readback; diagnostic table-ready state; PAT3 UC selection; and explicit unpark/repark around the translated VT-d active interval. Upstream reference i915 SHA: a79543c10b2022bbe6bc557a4c2f945f3b959e9e.

Host qualification history: Run85 failed Stage1 on an unused variable; Run86 passed the new NativeCachePolicy/MMIO/V4 mock tests and failed at a stale display snapshot allocator assumption in the VT-d integration harness. Both attempts had Stages2–6 skipped. Run87 is changing the test harness only; Stage0 has passed, the pinned checkout was in progress at last observation, Stage1–6 are pending.

Capability matrix remains:
- Platform discovery/DMAR/PCI attach: observed by Owner.
- Cache policy initialization: implemented; host fixtures passed in Run86, overall BCS0 host suite not yet PASS.
- VT-d active-root/engine park lifecycle: modified; integration suite remains blocked by Run86 test fixture and is awaiting Run87.
- Physical BCS0 submission/retirement/copy verification: NOT QUALIFIED.
- Native 2D/app_server composition, RCS/3D, Mesa/Iris/OpenGL, VCS/VDBox, Media Kit and full release: NOT QUALIFIED.

No new ISO; no physical operation or submission performed by this executor.


## Full driver checkpoint — Runs #87–#90 · 2026-12-25

Cache table initialization and park lifecycle from Run85 are now through the full Stage1 host suite in Run90. Stage1, CP35 replay and disposable BCS0 staging all pass; native RenkuOS build is still executing. Previous Runs87–89 contain three test model/contract failures that are preserved in RUN-LOG.md; none is a hardware result.

Current status:
- Gen12 MOCS/PAT/L3CC initialization/restore: IMPLEMENTED; production-path host tests have passed in Run86/87 and Run90 Stage1.
- VT-d park/repark and LostPark quarantine semantics: source changed; the latest synthetic LostPark host case is part of Run90 Stage1 PASS.
- Native BCS0 Jam build/minimum-anyboot: IN PROGRESS in Run90.
- RC2 inventory, HPKG/EFI/ESP/ISO: NOT YET RUN in Run90.
- Physical N150 BCS0 submission/retirement/copy verification: NOT QUALIFIED; Owner Run84 failed before DMA/submission.
- 2D/app_server composition, RCS/3D, Mesa/Iris/OpenGL, VCS/VDBox/media decode and complete release: NOT QUALIFIED.

No new ISO or physical qualification is claimed at this checkpoint.


## MASTER HANDOFF POINTER — 2026-12-25

The Owner's Run #92 physical SMAP panic, source correlation, hardware/USB provenance boundaries, historical attempt matrix, current M0–M8 status and receiving lead's first host-only regression are consolidated in `experiments/run002/evidence/MASTER-HANDOFF-2026-12-25.md`.

Published documentation-only handoff baseline: parent `f69c40db416fa634c20107b1e244c914f3a15a5f`; receiving branch remains `fix/intel-extreme-n150`. Last source/build SHA remains `d21536d3e067db588e43c2033e6e4b57cb590930`. No source patch, build, Actions, QEMU/OVMF, physical boot or GPU command was performed for this transfer. Keep all post-panic DMA/cleanup/restore/quarantine fields UNKNOWN. Photos and raw evidence remain private in the Owner MASTER ZIP, not in Git.
