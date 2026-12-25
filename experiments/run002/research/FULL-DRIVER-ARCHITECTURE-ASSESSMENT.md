## 2026-12-26 · уточнение CP37-D

За последней CI #92 последовала SMAP PANIC на устройстве. После локального исправления есть [результаты хоста](../evidence/CP37D-SMAP-HOST-2026-12-26.md). Допуск к BCS0 остаётся закрытым из-за возможной записи консоли GOP. Новых нативных или физических данных нет. Указания по прежним загрузкам ниже относятся к истории.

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

## Run #84 qualification update — 2026-12-25

Run #84 is a full PASS for the existing offline BCS0 qualification pipeline, not for the complete GPU/media product.

Evidence:
- Actions 51631553376, job 159591846793; source 6791affc2d567e61c7f335d0e54d21e1857015cc; pinned RenkuOS source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.
- Stage0 repository integrity, Stage1 BCS0 and full-project host suites, Stage2 CP35 replay, Stage3 source staging, Stage4 native Jam/minimum-anyboot, Stage5 output/RC2, Stage6 HPKG/EFI/ESP/ISO: all PASS.
- Nine ELF64 x86-64 native targets passed inventory; RC2 reference baseline 3/3 matched; RC2 accelerants 2/2 identical; native BCS0 stack audit PASS.
- Static HPKG passed; app_server preserved; stock kernel driver absent; EFI BOOTX64.EFI matches the compiled loader; unbooted ISO generated.
- ISO RenkuOS-N150-BCS0-Live-84.iso, SHA-256 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf; artifact 17786348843, ZIP SHA-256 032cb5faa81b10e6e2038ef7f6abdd3f3a8e17db9227e4d575aec5b35974dd54. Diagnostics artifact 17787631200, ZIP SHA-256 a21be95b29b89d94c8d66f0220473502adb1b0e80f3895ffe7157827f08043e5. Both archive digests and the inner ISO digest were independently checked.
- Explicit limits: ISO boot NOT_RUN; QEMU/OVMF NOT_RUN; physical CHUWI GPU test NOT_RUN; hardware acceptance NOT_CLAIMED. Hardware 2D/3D, Mesa/Iris/OpenGL and video decode remain NOT_QUALIFIED. This pipeline is BCS0-only.
- Owner hardware blocker still Run66 MEMORY_POLICY_REJECTED/acquire_policy/-2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. It remains open until the Owner returns the full V4 report from ISO84.
- Next: Owner verifies the ISO on CHUWI and provides read-only n150-report plus candidate-report V1/V2/V3/V4. The V4 reason/stage/item, valid flags, map statuses, owner/sample stability, selected PAT, VM MOCS/PAT/L3CC states, sample values and cleanup status must identify the refusal branch. No physical test was performed by this executor; any DMA/submission needs separate Owner approval.

## Qualification evidence update — 2026-12-24 17:13 UTC

- Run83 passed full Stage1 BCS0 and full-project host suites, CP35 immutable baseline replay and BCS0 source staging. Stage4 failed due a stale raw V4 module acquire/release pair in Run002ReportDriver.cpp.
- Run84 source commit 6791affc2d567e61c7f335d0e54d21e1857015cc removes the unused raw provider-info acquire overload and void release overload; keeps the typed cookie-scoped status_t acquire/release pair; tests assert the singular typed callback pair and held/refcount state.
- Run84 Actions 51631553376, job 159591846793: Stage0 and pinned checkout/hash PASS; Stage1 BCS0 and full-project host suites PASS; Stage2 CP35 replay PASS; Stage3 source staging PASS; Stage4 native Jam/minimum-anyboot IN_PROGRESS at 17:13 UTC; Stage5–6 pending.
- No native target completion, HPKG/EFI/ISO artifact or hardware result is available yet. No physical test followed Run66. Exact cache-policy refusal branch from Run66 remains unknown until the Owner reads a qualified V4 diagnostic image.
- M1 real BCS0 submission, M2 full 2D, M3 desktop composition/presentation, M4 RCS/3D, M5 Mesa/Iris/OpenGL, M6 VCS/VDBox decode, M7 decode-to-display and M8 full release/soak remain unaccepted.

## Qualification evidence update — 2026-12-24 17:09 UTC

- Run83 passed full Stage1 BCS0 and full-project host suites, CP35 immutable baseline replay, and BCS0 source staging.
- Stage4 native cross-build failed at Run002ReportDriver.cpp:180 because a stale `void releasePlatformReportV4(void*)` overlapped the new cookie-scoped `status_t releasePlatformReportV4(void*)`; the former callback type could not satisfy PlatformReportAccess.h's int32_t release signature. The obsolete raw acquire helper was also unused under -Werror.
- Artifact #17786807458 independently verified: 75,839 bytes, SHA-256 57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936.
- Run84 removes both unpaired helper overloads and extends tests/run002_platform_provider_v4.py to enforce exactly one typed callback pair and its held/refcount state transitions. Actions 51631553376, source 6791affc2d567e61c7f335d0e54d21e1857015cc; Stage0 PASS and pinned checkout IN_PROGRESS at 17:09 UTC.
- No native build/HPKG/EFI/ISO accepted yet; Run84 has not returned Stage4. No physical test followed Run66. Exact cache-policy refusal branch from Run66 remains unknown until the Owner reads a qualified V4 diagnostic image.
- M1 real BCS0 submission, M2 full 2D, M3 desktop composition/presentation, M4 RCS/3D, M5 Mesa/Iris/OpenGL, M6 VCS/VDBox decode, M7 decode-to-display and M8 full release/soak remain unaccepted.

## Qualification evidence update — 2026-12-24 17:05 UTC

- Run83 passed Stage1 CP37-D host qualification, Stage2 CP35 immutable baseline replay, and Stage3 disposable source/image staging.
- Run83 is now executing Stage4 exact native BCS0 Jam targets and minimum-anyboot. Stages5–6 remain pending.
- Actions 51630512626, source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf, job 159588363476. No native target completion, package inventory, HPKG/EFI/ESP, ISO artifact or hardware status is available yet.
- This is the first qualification run since #67 to advance beyond the Stage1 host gate. It remains a BCS0-only offline pipeline.
- No physical test followed Run66. Exact cache-policy refusal branch from Run66 remains unknown until the Owner reads a qualified V4 diagnostic image.
- M1 real BCS0 submission, M2 full 2D, M3 desktop composition/presentation, M4 RCS/3D, M5 Mesa/Iris/OpenGL, M6 VCS/VDBox decode, M7 decode-to-display and M8 full release/soak remain unaccepted.

## Qualification evidence update — 2026-12-24 17:04 UTC

- Run83 is the first run in this chain to pass Stage1 completely. The V1/V2/V3/V4 diagnostic CLI wrappers, route-host V3/V4 payloads, strict report parser, V4 provider/NativeCachePolicy, translated-DMA host flow and synthetic predecessor matrix all completed.
- The parser change uses unique prefix extraction for V1/V2/V3/V4/candidate, validates protocol ordering, checks V1 vs embedded V2 and V2 vs V3 diagnostic snapshot equality, and derives the probe prefix boundary before V1.
- Actions 51630512626, source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf, job 159588363476: Stage0 PASS; pinned source checkout/verification PASS; Stage1 PASS; Stage2 CP35 immutable baseline replay IN_PROGRESS at 17:04 UTC. Stages3–6 pending.
- No native Jam build or ISO is accepted yet. No physical test followed Run66. Exact cache-policy refusal branch from Run66 remains unknown until the Owner reads a qualified V4 diagnostic image.
- M1 real BCS0 submission, M2 full 2D, M3 desktop composition/presentation, M4 RCS/3D, M5 Mesa/Iris/OpenGL, M6 VCS/VDBox decode, M7 decode-to-display and M8 full release/soak remain unaccepted.

## Qualification evidence update — 2026-12-24 17:03 UTC

- Run82 advanced past both CLI host wrappers: diagnostic-open modeled V1/V2/V3/V4; route-host supplied V3/V4 objects derived from V2 and validated them.
- Run82 then failed in the real report classifier: classify-report.py used old fixed negative positions for V1/V2/V4 and a prefix slice calibrated to the report before V3 existed. The added V3 line made those offsets stale; check-route.py surfaced ValueError('invalid or inconsistent idle v1/v2'). This does not establish a production snapshot mismatch.
- Run83 changes classify-report.py to find a unique record for each wire prefix, require V1->V2->V3->V4->candidate order, compare V1 with the embedded V2 snapshot and compare all common V3/V2 diagnostic fields. The probe-prefix slice now ends immediately before V1.
- Actions 51630512626, source 4426dbf1bbf714d4759313f10dc643ef0dc46edf; Stage0 PASS and pinned-source checkout was in progress at 17:03 UTC.
- No later native image or ISO is accepted. No physical test followed Run66. Exact cache-policy refusal branch from Run66 remains unknown until the Owner reads a qualified V4 diagnostic image.
- M1 real BCS0 submission, M2 full 2D, M3 desktop composition/presentation, M4 RCS/3D, M5 Mesa/Iris/OpenGL, M6 VCS/VDBox decode, M7 decode-to-display and M8 full release/soak remain unaccepted.

## Qualification evidence update — 2026-12-24 17:00 UTC

- Run81 passed the read-only diagnostic-open test for V1/V2/V3/V4 and the probe stack regression (new bounded stack frame 2,752 bytes). It failed in route-host.cpp:266 because the route fixture still expected only READ_PLATFORM_V2 after V1.
- Run82 adds V3/V4 query support to route-host by projecting the current V2 state into correctly versioned V3/V4 structures, deriving cleanupReported from the V2 sentinel, and validating both before returning. Actions 51630000517, source bcdc2788dd2dedc166b119529b090feced6af028; Stage0 passed and pinned-source checkout was in progress at 17:00 UTC.
- No later native image or ISO is accepted. No physical hardware test followed Run66. Exact cache-policy refusal branch from Run66 remains unknown until the Owner reads a qualified V4 diagnostic image.
- M1 real BCS0 submission, M2 full 2D, M3 desktop composition/presentation, M4 RCS/3D, M5 Mesa/Iris/OpenGL, M6 VCS/VDBox decode, M7 decode-to-display and M8 full release/soak remain unaccepted.

## Qualification evidence update — 2026-12-24 16:58 UTC

- Run80 passed the V4 translated-DMA handoff fixture and synthetic predecessor/VT-d matrix. The probe stack guard showed the old probe stack frame at 18,368 bytes and the revised bounded implementation at 2,752 bytes; RUN19_PROBE_STACK_REGRESSION=PASS.
- Run80 failed after those checks in tests/run002-probe-stack/test-diagnostic-open.cpp:89. Production candidate report issues boot-result and V1/V2/V3/V4 ioctls; test wrapper modeled only boot-result/V1/V2 and aborted on V3. Artifact #80 is independently hash-verified.
- Run81 updates only this read-only host fixture to mock V3/V4 structures, exact sizes, version validators and one request per ABI. Actions 51629652282, source e4a048c36af68079c6dfacb5a9f17836389e0f9c; Stage0 passed and pinned-source checkout was in progress at 16:58 UTC.
- No later native image or ISO is accepted. No physical hardware test followed Run66. Exact cache-policy refusal branch from Run66 remains unknown until the Owner reads a qualified V4 diagnostic image.
- M1 real BCS0 submission, M2 full 2D, M3 desktop composition/presentation, M4 RCS/3D, M5 Mesa/Iris/OpenGL, M6 VCS/VDBox decode, M7 decode-to-display and M8 full release/soak remain unaccepted.

## Qualification evidence update — 2026-12-24 16:52 UTC

This update does not replace the architecture feasibility analysis below; it records current execution evidence:

- V4 status/provider/handoff and NativeCachePolicy production-path host fixtures were reached in Run79; V4 report CLI and line-specific V2/V3 cleanup semantics passed before the later integrated-flow failure.
- Run79 Stage1 failed because the test handoff omitted the required V4 cachePolicy callback checked by NativeTranslatedHandoff::complete(). Run80 supplies the callback and asserts epoch==71 plus validCachePolicyDiagnostic(evidence).
- Run80 / Actions 51628571049, source 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c: Stage0 and pinned-source verification PASS; Stage1 in progress at 16:52 UTC; later stages pending.
- No new native ISO has been accepted. No physical test followed Run66. The exact cache-policy refusal branch from Run66 remains unknown until the Owner reads a qualified V4 diagnostic image.
- M1 real BCS0 submission, M2 full 2D, M3 desktop composition/presentation, M4 RCS/3D, M5 Mesa/Iris/OpenGL, M6 VCS/VDBox decode, M7 decode-to-display and M8 release/soak remain unaccepted. Source presence, synthetic host tests and upstream family support are not hardware proof.

# RenkuOS Intel N150 — full-driver architecture feasibility assessment

Baseline: RenkuOS source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d; driver repository Cadiocto/Haiku-GPU, branch fix/intel-extreme-n150; Run68 begins from 87f37e381d7c35be48797d8ce6791208ac68648d.

This assessment separates feasibility from current implementation and evidence. A public upstream source supporting a device family does not prove that this physical 46D4 board exposes a particular engine or codec, nor that RenkuOS currently implements the required kernel contract.

| Capability | Technical feasibility | Current RenkuOS state | Required missing contract / evidence |
|---|---|---|---|
| M0 platform/ownership/VT-d/DMA | Feasible; highest safety priority | Native BCS0 candidate and predecessor VT-d decode exist. Run66 reached AW2 and was blocked in NativeCachePolicy before DMA transition. | V4 exact cache failure; verified BAR resource ownership; retained PCI/display owner; DMA/IOMMU transition/restore proof; exact-PFN and cleanup/quarantine tests. |
| M1 BCS0 hardware submit | Feasible but currently blocked | BCS queue/context/BLT code and retirement structures exist. No Run66 command was published. | Cache/forcewake/MMIO gate, GGTT/PPGTT, ring/CSB, DMA sync, proven publish/retire, verified copy/fill output on CHUWI. |
| M2 full 2D | Feasible on BCS for a constrained subset | Experimental XRGB8888 fill/copy only; current request limits 512x512 rectangles and disallows overlap. | Accelerant API, clipping/format/stride handling, overlap-safe paths, allocation/lifetime, synchronization, fences, errors/recovery, wider 2D coverage. |
| M3 display/desktop composition | Feasible if app_server/accelerant ABI is integrated | A partial adapter and device hook exist; Run66 BCS0 staging excludes it. The current native render service delegates fill/copy to BCS BLT; not proven app_server composition. | Native accelerant driver registration, modesetting/scanout ownership, surface/bitmap lifecycle, present/pageflip semantics, damage and fences; real desktop workload and frame pacing evidence. |
| M4 RCS/3D | Hardware family is potentially capable; project path is incomplete | RCS context, PPGTT and staging helpers exist; no accepted RCS command submission/CSB-retirement path. | RCS-specific forcewake/register profile, context and ring lifecycle, command parser/validation, publication receipt, CSB/interrupt and retirement, reset/quarantine; physical shader/image workload. |
| M5 Mesa Iris/OpenGL | Technically feasible only after a stable winsys/kernel ABI | No RenkuOS Iris winsys or DRM-compatible kernel interface has been accepted. | BO lifecycle, VM bind/map, exec submission, sync/fences, cache coherency, query/timestamp, reset/recovery; Gallium integration/build/dependency audit and real GL context/shader tests. |
| M6 hardware media decode | Intel media-driver has ADL-N source support; target-engine presence is not yet proven | VAAPI negotiation and FFmpeg pump helpers exist, but no kernel VCS/VDBox driver. | KMD query of VCS/VDBox and fuses, firmware/HuC and power, codec-specific submission, tiled surfaces/compression and synchronization, libva/Media Kit decoder backend; real decoded output with engine attribution. |
| M7 video and desktop integration | Feasible after M3 and M6 | No qualified hardware decode-to-display pipeline | Surface import/export, zero-copy or measured copy path, decoder queue/fence integration, Media Kit add-on, presentation timing, long playback and CPU/drop-frame data. |
| M8 reliability/release | Feasible after all selected capabilities qualify | Existing pipeline is explicitly BCS0-only and outputs 9 native targets | New full-product qualification matrix/pipeline, reliability workloads, mode changes, memory pressure, cleanup, installable full stack ISO, packages/manifest/checksums and Owner hardware evidence. |

## Transferability and source constraints

- Linux i915 is the strongest Gen12 register/engine behavioral reference. Port contracts, not kernel implementation bodies; Linux GPL code must not be copied into MIT-owned files without a licensing decision.
- FreeBSD drm-kmod is predominantly Linux DRM code adapted through LinuxKPI. It informs OS abstraction design but is not independent hardware programming proof.
- WhateverGreen and Lilu are macOS boot/kext patching and compatibility frameworks. Their framebuffer/connector, property, GuC and power observations are not reusable as a Linux-style engine submission ABI. A booted macOS desktop is not proof of Intel hardware 3D or decode.
- Mesa Iris is a Gallium user-space driver. The existing RenkuOS device hook is not an Iris winsys; a compile-only Mesa build or software renderer does not satisfy OpenGL hardware acceleration.
- Intel media-driver has explicit ADL-N factory/feature registration on the pinned source. It relies on KMD-provided EU/VEBox/VDBox information and kernel/firmware integration. The family support matrix cannot be used to claim exact N150 codecs.

## Acceptance rule

No item in this table is accepted by code presence or host mocks alone. Hardware claims require the exact 46D4 device, the applicable engine, a real submitted workload, retirement/completion evidence, data/frame correctness, and safe cleanup. Run66 has no GPU submission. Current hardware-qualified capability matrix remains UNKNOWN/NOT_TESTED except that the platform was detected and the predecessor reached AW2 before the cache-policy block.


## Run #85 engineering assessment — cache policy and VT-d/engine lifecycle · 2026-12-25

### Physical evidence correlation
Owner Run84 shows the candidate attaches and reaches exercise entry, with PCI 8086:46D4/subsystem 1E50:8039, DMAR (2 DRHD, 1 RMRR), address width39, successful MOCS/PAT and L3CC mappings, owner held and stable double samples. It rejects at MEMORY_POLICY_REJECTED/acquire_policy/-2147483633 before DMA or submission. MOCS3 samples are both 0x31; PAT0–3 are 0x03; L3CC pair is 0x00170013. The selected_pat and VM states are 0xffffffff sentinels. A mapped BAR page and stable read do not prove the firmware table is correct or initialized for our command stream.

### Root-cause classification
- Verified in our source: previous NativeCachePolicy was read-only; it rejected firmware MOCS3 unless equal to 0x05 and did not establish the needed global table state. The code had no lifecycle to snapshot/program/read back/restore Gen12 MOCS/PAT/L3CC.
- Verified upstream: Linux i915 Gen12 table uses MOCS3=0x05, PAT entries [3,1,2,0,3,3,3,3], L3CC entries packed as two 16-bit words and pair1 0x00100030. Source commit a79543c10b2022bbe6bc557a4c2f945f3b959e9e, files gt/intel_mocs.c, gt/intel_gt_regs.h, gt/intel_gtt.c, gt/intel_gtt.h, intel_uncore.c.
- Verified upstream generation distinction: on ADL-N Gen12 below IP12.55, LNCFCMOCS at 0xB020/0xB024 is plain uncore MMIO, not XEHP MCR. The i915 forcewake ranges place MOCS/PAT in GT range 0x4000–0x51ff and L3CC in render range 0xB000–0xB3ff. Both Forcewake domains must remain live.
- Still unverified for physical N150: exact iGPU stepping-specific table applicability, actual register contents after our init on hardware, any device-specific override or documented stepping erratum, and cache coherency correctness under real BCS loads.

### Implemented design
Run85 adds a table lifecycle under the existing all-engine park path. It snapshots all 64 MOCS, 8 PAT and 32 L3CC registers, programs the Gen12 profile, fences and reads back every entry, and restores exact prior firmware state on close. Writes require the retained owner and verified engine quiesce; failure to restore/unpark leaves resources quarantined. PPGTT PAT bit encoding was already compatible with i915 and is now protected by round-trip tests. The translated VT-d root path now unparks after verified activation so BCS0 can run and re-parks before restoring its predecessor.

### Verification status
Run86 host log explicitly records PASS for NativeCachePolicy production open/live/close, native MMIO, DmaSession handoff and V4 provider tests. Stage1 as a whole remains FAIL because the VT-d test mock disallowed its display snapshot allocator during the second park. Run87 fixes the mock's picture-buffer lifetime only; DMA/SLPT allocation remains inactive-only. No native build or hardware result yet.


## Run #85–#90 architecture verification update — 2026-12-25

Pinned upstream reference: Linux i915 commit `a79543c10b2022bbe6bc557a4c2f945f3b959e9e`.
- Gen12 MOCS table values match i915 `GEN11_MOCS_ENTRIES` plus Gen12 indices48–51 and60–61; unused entries on non-TGL/RKL Gen12 resolve to entry2. Entry3 control value is 0x05 and L3 UC.
- PAT register encodings are actual values: `GEN8_PPAT_WB=3`, `WC=1`, `WT=2`, `UC=0`; PAT0–7 are [3,1,2,0,3,3,3,3].
- Gen12 PPGTT PAT bits are PTE[3], PTE[4], PTE[7]. The extra PAT3 at PTE[62] is MTL-specific and is not part of this ADL-N Gen12 layout.
- ADL-N uses the Gen12 branch in i915 `get_mocs_settings()`: `uc_index=3`, `unused_entries_index=2`. This is the source basis for MOCS3/PAT3/unused values, not yet proof for the precise physical N150 stepping.
- Gen12 L3CC pairs are formed with `l3cc_combine(low, high)`; before IP12.55, i915 uses `GEN9_LNCFCMOCS(i)` via uncore, while XEHP MCR multicast starts at IP12.55. Thus don't apply MCR steering to 0xB024 without evidence the N150 GT IP reaches that generation.
- i915 `setup_private_pat()` uses the TGL Gen12 PPAT table [WB,WC,WT,UC,WB,WB,WB,WB] for Gen12 versions below IP12.55.

Run90 Stage1 passed the complete BCS0 host suite after the production table init/restore changes and lifecycle tests. Runs87–89 failures were test harness compile/static-contract issues or a corrected LostPark stimulus, not physical GPU failures. Run90 Stage4 is still in progress at the time of this update.

Physical validation still needed: GT IP/stepping identity, actual register writes/readbacks from N150, forcewake instance correctness on hardware, cache coherency under BCS source/destination, and Owner-controlled DMA/submission/retirement.


## MASTER HANDOFF POINTER — 2026-12-25

The Owner's Run #92 physical SMAP panic, source correlation, hardware/USB provenance boundaries, historical attempt matrix, current M0–M8 status and receiving lead's first host-only regression are consolidated in `experiments/run002/evidence/MASTER-HANDOFF-2026-12-25.md`.

Published documentation-only handoff baseline: parent `f69c40db416fa634c20107b1e244c914f3a15a5f`; receiving branch remains `fix/intel-extreme-n150`. Last source/build SHA remains `d21536d3e067db588e43c2033e6e4b57cb590930`. No source patch, build, Actions, QEMU/OVMF, physical boot or GPU command was performed for this transfer. Keep all post-panic DMA/cleanup/restore/quarantine fields UNKNOWN. Photos and raw evidence remain private in the Owner MASTER ZIP, not in Git.
