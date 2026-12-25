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



# CURRENT QUALIFICATION OVERLAY — AFTER OWNER PHYSICAL RUN #92

This overlay supersedes older IN_PROGRESS and owner-boot-pending summaries without deleting history. Run #92 CI remains a successful offline BCS0 build; the later owner physical attempt is a separate SMAP panic.

| Workstream | Latest truthful status | Evidence | Closure criterion |
|---|---|---|---|
| Repository / pin integrity | PASS at Run #92 build SHA; physical update is docs-only | Stage0, pinned source | Keep branch and pin verified for each change |
| Host/model qualification | PASS in Run #92 | Stage1 BCS0 + full-project host suites; CXX_UBSAN/Python PASS | Add production-path SMAP/panel-area regression |
| Native BCS0 build / minimum-anyboot | PASS for `d21536d...` | Run #92 Stage4 | Rebuild only after approved code fix |
| RC2 immutable comparison | PASS offline: baseline 3/3; accelerants 2/2 identical | Run #92 Stage5; RC2 untouched | Retain exact binary match in future qualification |
| HPKG / EFI / ESP / ISO | PASS offline; ISO physically panicked | Run #92 Stage6 and ISO hash report | Rebuild after fix; separate physical authorization |
| M0 ownership / VT-d / cache / forcewake | Substantial code/host tests; physical Run #92 panicked in cache-policy quiesce; transition and cleanup UNKNOWN | #84 cache refusal; #85 table lifecycle; #90 host PASS; #92 stack | Supervisor-only picture path, lifecycle proof, then owner-controlled hardware evidence |
| M1 BCS0 copy/fill | Native code builds; physical submit/retire/data result NOT ESTABLISHED | No successful physical BCS0 submit record in #92 photo | Real submit, publication proof, retirement and pixel verification |
| M2 full 2D | PARTIAL / NOT DELIVERED | Partial XRGB8888 fill/copy only | Complete accelerant API/format/clipping/overlap/sync/lifecycle and physical tests |
| M3 display/composition | NOT QUALIFIED | display-owner and scanout helpers; no accepted app_server composition/present | Real desktop composition, modes/present/pageflip/fences and recovery tests |
| Rotation / 90° policy | Existing policy preserved; accelerated output not physically qualified | Existing source/patch and host evidence only | Prove complete presentation/rotation path without changing owner policy |
| M4 RCS/3D | NOT DELIVERED / NOT HARDWARE QUALIFIED | Context/PPGTT/staging and synthetic host models only | Real RCS submit/retire, parser/engine safety, shader/image correctness, reset/quarantine |
| M5 Mesa Iris/OpenGL | NOT DELIVERED | No accepted RenkuOS Iris winsys/kernel userspace ABI | Stable BO/VM/exec/sync ABI, Iris build, real GL context/shader test |
| M6 H.264 / HEVC / VP9 / AV1 decode | NOT DELIVERED / NOT HARDWARE QUALIFIED | VAAPI/FFmpeg helpers only; no accepted VCS/VDBox command engine | Prove engine/firmware, codec support, submit/retire and decoded output separately per codec |
| M7 Media Kit / playback | NOT DELIVERED | No qualified hardware decode-to-display path | Media Kit integration, end-to-end playback, frame/CPU/drop metrics |
| M8 recovery / soak / release | NOT DELIVERED | No physically accepted image or sustained workload | Reset, modeset, suspend/resume, recovery, memory pressure, soak and reproducible full-stack release |

Source presence, host mocks, native ELF, HPKG and ISO creation do not qualify a hardware capability. Each claim requires real engine/workload evidence, correct output, completion/retirement and safe cleanup on the exact target. No such BCS0 result is established by the Run #92 panic.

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

# Full-driver gap matrix — current evidence after Run #84 · 2026-12-25

| Domain | Source / offline evidence | Native package/image evidence | Physical N150 evidence | Status |
|---|---|---|---|---|
| M0 ownership / VT-d / V4 cache policy | V4 provider, ABI, read-only report and production-path host tests pass; translated handoff and synthetic predecessor tests pass | Native BCS0 modules built and packaged; V4 report CLI/provider present in the 9-target inventory | Run66 blocked at acquire_policy; Run84 ISO not booted; new V4 hardware report pending | OFFLINE QUALIFIED; HARDWARE BLOCKED |
| M1 BCS0 copy/fill | Packet/context/GGTT/PPGTT and submission/retirement host fixtures pass | Candidate kernel module and accelerant outputs are native ELF64; 9/9 target inventory passes | No physical BCS0 submission; Run66 submission NONE | BUILT; NOT HARDWARE QUALIFIED |
| M2 full 2D | Partial experimental XRGB8888 fill/copy only; not a complete accepted accelerant path | No complete native 2D feature inventory or workload evidence | No physical 2D workload | NOT_QUALIFIED |
| M3 display/composition | Partial adapter/hooks only; no accepted app_server composition/presentation integration | app_server preserved in static HPKG; preservation is not proof of GPU composition | No physical composition/presentation workload | NOT_QUALIFIED |
| M4 RCS/3D | Context/PPGTT/staging helpers and host models only; no accepted real RCS submission/retirement | No accepted real RCS hardware execution path in Run84 BCS0-only inventory | No RCS submit or shader workload | NOT_QUALIFIED |
| M5 Mesa Iris/OpenGL | No accepted RenkuOS Iris winsys/kernel userspace ABI | No accepted Iris/OpenGL hardware rendering package/path in this BCS0-only ISO | No GL context/shader test on N150 | NOT_QUALIFIED |
| M6 hardware decode | VAAPI/FFmpeg helpers only; no accepted kernel VCS/VDBox driver | No hardware media engine driver/backend qualified in this ISO | No decode submission or engine attribution | NOT_QUALIFIED |
| M7 media/player integration | No qualified hardware decode-to-display pipeline | No accepted Media Kit/FFmpeg hardware decode chain | No sustained playback or dropped-frame/CPU measurements | NOT_QUALIFIED |
| M8 reliability/release | Offline BCS0 pipeline stages 0–6 pass; complete full-stack release still incomplete | ISO generated, unbooted; HPKG and EFI/ESP offline verification pass; RC2 baseline/accelerants match | ISO boot NOT_RUN; QEMU/OVMF NOT_RUN; physical CHUWI test NOT_RUN | OFFLINE BCS0 RELEASE CANDIDATE; NOT HARDWARE ACCEPTED |

## Run #84 offline evidence

- Source SHA 6791affc2d567e61c7f335d0e54d21e1857015cc; pinned RenkuOS SHA 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.
- Actions Run 51631553376, job 159591846793; workflow/job conclusion SUCCESS.
- Stage0 integrity PASS; Stage1 BCS0 and full-project host suites PASS; Stage2 CP35 replay PASS; Stage3 BCS0 staging PASS; Stage4 native Jam/minimum-anyboot PASS; Stage5 native inventory/RC2 PASS; Stage6 static HPKG/EFI/ESP/ISO generation PASS.
- Native targets: 9/9 ELF64 x86-64. RC2 baseline 3/3 matched. RC2 accelerants 2/2 identical. Native stack audit PASS.
- ISO file: RenkuOS-N150-BCS0-Live-84.iso; SHA-256 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf.
- ISO artifact 17786348843, ZIP SHA-256 032cb5faa81b10e6e2038ef7f6abdd3f3a8e17db9227e4d575aec5b35974dd54.
- Diagnostics artifact 17787631200, ZIP SHA-256 a21be95b29b89d94c8d66f0220473502adb1b0e80f3895ffe7157827f08043e5.
- Both artifact ZIP hashes and the ISO hash streamed from its archive were independently verified.
- Explicit non-claims: ISO boot NOT_RUN; QEMU/OVMF NOT_RUN; physical CHUWI test NOT_RUN; hardware acceptance NOT_CLAIMED; hardware 2D/3D/media decode NOT_QUALIFIED.

## Owner-controlled next evidence

The Project Owner now verifies ISO #84 on CHUWI and returns a report with exact ISO hash, boot/desktop result and kernel logs; n150-report DMAR/PCI/EFI inventory; and complete read-only candidate-report V1/V2/V3/V4 plus candidate_execution. The V4 record must preserve reason/stage/item, valid flags, mapping statuses, owner state, sample stability, selected PAT, VM MOCS/PAT/L3CC state, both samples and cleanup data. This identifies which cache-policy predicate caused Run66 MEMORY_POLICY_REJECTED. Keep that blocker open until the report arrives.

No physical test was run by the executor. Do not infer hardware acceleration from compilation, host tests, ISO generation or app_server preservation. Any DMA transition or GPU submission requires separate explicit Owner approval. RC2 remains immutable.

# Full-driver gap matrix — current evidence overlay · 2026-12-24 17:13 UTC

| Domain | Source / host evidence now known | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|
| M0 ownership / VT-d / V4 cache policy | V4 provider/ABI, cache-policy production mock, epoch handoff, synthetic predecessor matrix and full host suites pass | Run83 Stage4 failed at V4 consumer callback overload; Run84 removed stale overloads; native retest IN_PROGRESS | Run66 blocked at acquire_policy; DMA not started | HOST-SIMULATED PARTIAL; HARDWARE BLOCKED |
| M1 BCS0 copy/fill | Packet/context/GGTT/PPGTT, submission-order mocks and synthetic integrated flow pass host tests; no physical submission | Run84 Jam/minimum-anyboot Stage4 in progress | No GPU submission in Run66 | NOT HARDWARE TESTED |
| M2 full 2D | Partial experimental XRGB8888 fill/copy only; no complete accelerant semantics | Not full-native qualified | No physical 2D workload | NOT_QUALIFIED |
| M3 display/composition | Partial adapter/hooks only; no accepted app_server composition/present integration | Not full-native qualified | No physical composition workload | NOT_QUALIFIED |
| M4 RCS/3D | Context/PPGTT/staging helpers; no accepted real RCS submission/retirement | RCS staging/host fixtures only; no native/hardware RCS execution | No RCS submit | NOT_QUALIFIED |
| M5 Mesa Iris/OpenGL | No accepted RenkuOS Iris winsys/kernel ABI | No accepted Iris build | No hardware GL context/shader test | NOT_QUALIFIED |
| M6 hardware decode | VAAPI/FFmpeg helpers only; no accepted kernel VCS/VDBox driver | No full media backend build | No decode submission/engine attribution | NOT_QUALIFIED |
| M7 media/player integration | No qualified hardware decode-to-display pipeline | Not qualified | No long-playback measurements | NOT_QUALIFIED |
| M8 release/soak | Existing pipeline remains explicitly BCS0-only | Run84 Stage0–3 PASS, Stage4 IN_PROGRESS; Stage5–6 pending | Latest physical report remains Run66 | NOT_DELIVERED |

Run83 passed Stage0–3 including BCS0 and full-project host suites, CP35 replay and staging, but Stage4 native compilation found a duplicate V4 release callback. Run84 removed the obsolete unpaired acquire/release helper overloads and added source invariants; Stage0–3 have passed again, and native Jam is running. No Stage4 result or release artifacts yet. Run66 is still the latest physical Owner evidence: MEMORY_POLICY_REJECTED / acquire_policy / -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. Host/synthetic tests are not hardware acceptance. RC2 remains immutable.

# Full-driver gap matrix — current evidence overlay · 2026-12-24 17:09 UTC

| Domain | Source / host evidence now known | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|
| M0 ownership / VT-d / V4 cache policy | V4 provider/ABI, cache-policy production mock, epoch handoff, synthetic predecessor matrix and full host suites pass | Run83 native build failed compiling V4 diagnostic consumer; Run84 removes duplicate helper pair, retest pending | Run66 blocked at acquire_policy; DMA not started | HOST-SIMULATED PARTIAL; HARDWARE BLOCKED |
| M1 BCS0 copy/fill | Packet/context/GGTT/PPGTT, submission-order mocks and synthetic integrated flow pass host tests; no physical submission | Stage4 pending retry | No GPU submission in Run66 | NOT HARDWARE TESTED |
| M2 full 2D | Partial experimental XRGB8888 fill/copy only; no complete accelerant semantics | Not full-native qualified | No physical 2D workload | NOT_QUALIFIED |
| M3 display/composition | Partial adapter/hooks only; no accepted app_server composition/present integration | Not full-native qualified | No physical composition workload | NOT_QUALIFIED |
| M4 RCS/3D | Context/PPGTT/staging helpers; no accepted real RCS submission/retirement | RCS staging host fixture passes only; no native/hardware RCS execution | No RCS submit | NOT_QUALIFIED |
| M5 Mesa Iris/OpenGL | No accepted RenkuOS Iris winsys/kernel ABI | No accepted Iris build | No hardware GL context/shader test | NOT_QUALIFIED |
| M6 hardware decode | VAAPI/FFmpeg helpers only; no accepted kernel VCS/VDBox driver | No full media backend build | No decode submission/engine attribution | NOT_QUALIFIED |
| M7 media/player integration | No qualified hardware decode-to-display pipeline | Not qualified | No long-playback measurements | NOT_QUALIFIED |
| M8 release/soak | Existing pipeline remains explicitly BCS0-only | Run83 Stage0–3 PASS, Stage4 FAIL; Run84 Stage0 PASS with checkout active | Latest physical report remains Run66 | NOT_DELIVERED |

Run83 is the first run in this chain to complete both BCS0 and full-project host suites plus CP35 replay and source staging. Its native Jam stage uncovered a real C++ duplicate V4 release callback; the subsequent linker failures are cascading. Run84 removes the stale overloads and adds static checks. No Stage4 retry result or release artifacts are available yet. Run66 is still the latest physical Owner evidence: MEMORY_POLICY_REJECTED / acquire_policy / -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. Host/synthetic tests are not hardware acceptance. RC2 remains immutable.

# Full-driver gap matrix — current evidence overlay · 2026-12-24 17:05 UTC

| Domain | Source / host evidence now known | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|
| M0 ownership / VT-d / V4 cache policy | V4 provider/lifecycle/ABI, cache-policy production mock, translated-DMA host flow and synthetic predecessor matrix pass Stage1 | Native qualification now in Stage4; not yet built/qualified | Run66 blocked at acquire_policy; DMA not started | HOST-SIMULATED PARTIAL; HARDWARE BLOCKED |
| M1 BCS0 copy/fill | Packet/context/GGTT/PPGTT, submission-order mocks and synthetic integrated flow pass host tests; no physical submission | Stage4 Jam/minimum-anyboot in progress, no result yet | No GPU submission in Run66 | NOT HARDWARE TESTED |
| M2 full 2D | Partial experimental XRGB8888 fill/copy only; no complete accelerant semantics | Not full-native qualified | No physical 2D workload | NOT_QUALIFIED |
| M3 display/composition | Partial adapter/hooks only; no accepted app_server composition/present integration | Not full-native qualified | No physical composition workload | NOT_QUALIFIED |
| M4 RCS/3D | Context/PPGTT/staging helpers; no accepted real RCS submission/retirement | Not in a qualified image | No RCS submit | NOT_QUALIFIED |
| M5 Mesa Iris/OpenGL | No accepted RenkuOS Iris winsys/kernel ABI | No accepted Iris build | No hardware GL context/shader test | NOT_QUALIFIED |
| M6 hardware decode | VAAPI/FFmpeg helpers only; no accepted kernel VCS/VDBox driver | No full media backend build | No decode submission/engine attribution | NOT_QUALIFIED |
| M7 media/player integration | No qualified hardware decode-to-display pipeline | Not qualified | No long-playback measurements | NOT_QUALIFIED |
| M8 release/soak | Existing pipeline remains explicitly BCS0-only | Run83 Stage0–3 PASS; Stage4 IN_PROGRESS; Stage5–6 pending | Latest physical report remains Run66 | NOT_DELIVERED |

Run83 is the first current sequence to pass Stage1 and the immutable CP35 replay plus disposable staging; it has reached native Jam/minimum-anyboot Stage4. This does not yet prove any native target built. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain outside the present BCS0 offline pipeline. Run66 is still the latest physical Owner evidence: MEMORY_POLICY_REJECTED / acquire_policy / -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. Host/synthetic tests are not hardware acceptance. RC2 remains immutable.

# Full-driver gap matrix — current evidence overlay · 2026-12-24 17:04 UTC

| Domain | Source / host evidence now known | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|
| M0 ownership / VT-d / V4 cache policy | V4 provider/lifecycle/ABI, cache-policy production mock, translated-DMA integration fixtures and synthetic predecessor matrix pass Stage1 | Native qualification pending later stages; none after Run67 | Run66 blocked at acquire_policy; DMA not started | HOST-SIMULATED PARTIAL; HARDWARE BLOCKED |
| M1 BCS0 copy/fill | Packet/context/GGTT/PPGTT, submission-order mocks and synthetic integrated flow pass host tests; no physical submission | No new image qualified | No GPU submission in Run66 | NOT HARDWARE TESTED |
| M2 full 2D | Partial experimental XRGB8888 fill/copy only; no complete accelerant semantics | Not full-native qualified | No physical 2D workload | NOT_QUALIFIED |
| M3 display/composition | Partial adapter/hooks only; no accepted app_server composition/present integration | Not full-native qualified | No physical composition workload | NOT_QUALIFIED |
| M4 RCS/3D | Context/PPGTT/staging helpers; no accepted real RCS submission/retirement | Not in a qualified image | No RCS submit | NOT_QUALIFIED |
| M5 Mesa Iris/OpenGL | No accepted RenkuOS Iris winsys/kernel ABI | No accepted Iris build | No hardware GL context/shader test | NOT_QUALIFIED |
| M6 hardware decode | VAAPI/FFmpeg helpers only; no accepted kernel VCS/VDBox driver | No full media backend build | No decode submission/engine attribution | NOT_QUALIFIED |
| M7 media/player integration | No qualified hardware decode-to-display pipeline | Not qualified | No long-playback measurements | NOT_QUALIFIED |
| M8 release/soak | Existing pipeline remains explicitly BCS0-only | Run83 Stage1 PASS; Stage2 CP35 replay IN_PROGRESS at 17:04 UTC; Stages3–6 pending | Latest physical report remains Run66 | NOT_DELIVERED |

Run83 is the first of this chain to pass the entire Stage1 host suite. It passed strict V1/V2/V3/V4 ABI/report tests, V4 lifecycle/provider/NativeCachePolicy, handoff and synthetic translated-DMA flow, VT-d predecessor decode matrix, probe stack regression, diagnostic-open, route-host and prefix-based report classification. The current qualification has only reached Stage2; no Jam build/HPKG/EFI/ISO or hardware test is yet established. Run66 is still the latest physical Owner evidence: MEMORY_POLICY_REJECTED / acquire_policy / -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. Host/synthetic tests are not hardware acceptance. RC2 remains immutable.

# Full-driver gap matrix — current evidence overlay · 2026-12-24 17:03 UTC

| Domain | Source / host evidence now known | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|
| M0 ownership / VT-d / V4 cache policy | V4 lifecycle/provider/ABI, cache-policy production mock, translated-DMA integration tests pass before report-parser tail | No post-Run67 native qualification | Run66 blocked at acquire_policy; DMA not started | HOST-SIMULATED PARTIAL; HARDWARE BLOCKED |
| M1 BCS0 copy/fill | Packet/context/GGTT/PPGTT and synthetic pair tests exist; synthetic integration path advanced in Run80 | No new image qualified | No GPU submission in Run66 | NOT HARDWARE TESTED |
| M2 full 2D | Partial experimental XRGB8888 fill/copy only; no complete accelerant semantics | Not full-native qualified | No physical 2D workload | NOT_QUALIFIED |
| M3 display/composition | Partial adapter/hooks only; no accepted app_server composition/present integration | Not full-native qualified | No physical composition workload | NOT_QUALIFIED |
| M4 RCS/3D | Context/PPGTT/staging helpers; no accepted real RCS submission/retirement | Not in a qualified image | No RCS submit | NOT_QUALIFIED |
| M5 Mesa Iris/OpenGL | No accepted RenkuOS Iris winsys/kernel ABI | No accepted Iris build | No hardware GL context/shader test | NOT_QUALIFIED |
| M6 hardware decode | VAAPI/FFmpeg helpers only; no accepted kernel VCS/VDBox driver | No full media backend build | No decode submission/engine attribution | NOT_QUALIFIED |
| M7 media/player integration | No qualified hardware decode-to-display pipeline | Not qualified | No long-playback measurements | NOT_QUALIFIED |
| M8 release/soak | Existing pipeline remains explicitly BCS0-only | Run83 Stage0 PASS; pinned RenkuOS checkout in progress at 17:03 UTC; Stage1–6 pending | Latest physical report remains Run66 | NOT_DELIVERED |

Run82 passed the diagnostic-open V1–V4 wrapper and route-host V3/V4 reports. It then failed because classify-report.py continued to use fixed trailing record indices from the grammar before V3 was added. Run83 changes the parser to locate unique versioned report records by prefix, verify their order and enforce V1/V2 and V2/V3 consistency. Actions 51630512626 is active. Run66 is still the latest physical Owner evidence: MEMORY_POLICY_REJECTED / acquire_policy / -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. Host mocks are not hardware acceptance. RC2 remains immutable.

# Full-driver gap matrix — current evidence overlay · 2026-12-24 17:00 UTC

| Domain | Source / host evidence now known | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|
| M0 ownership / VT-d / V4 cache policy | V4 lifecycle/provider/ABI, cache-policy production mock, translated-DMA integration tests pass before CLI fixture tails | No post-Run67 native qualification | Run66 blocked at acquire_policy; DMA not started | HOST-SIMULATED PARTIAL; HARDWARE BLOCKED |
| M1 BCS0 copy/fill | Packet/context/GGTT/PPGTT and synthetic pair tests exist; synthetic integration path advanced in Run80 | No new image qualified | No GPU submission in Run66 | NOT HARDWARE TESTED |
| M2 full 2D | Partial experimental XRGB8888 fill/copy only; no complete accelerant semantics | Not full-native qualified | No physical 2D workload | NOT_QUALIFIED |
| M3 display/composition | Partial adapter/hooks only; no accepted app_server composition/present integration | Not full-native qualified | No physical composition workload | NOT_QUALIFIED |
| M4 RCS/3D | Context/PPGTT/staging helpers; no accepted real RCS submission/retirement | Not in a qualified image | No RCS submit | NOT_QUALIFIED |
| M5 Mesa Iris/OpenGL | No accepted RenkuOS Iris winsys/kernel ABI | No accepted Iris build | No hardware GL context/shader test | NOT_QUALIFIED |
| M6 hardware decode | VAAPI/FFmpeg helpers only; no accepted kernel VCS/VDBox driver | No full media backend build | No decode submission/engine attribution | NOT_QUALIFIED |
| M7 media/player integration | No qualified hardware decode-to-display pipeline | Not qualified | No long-playback measurements | NOT_QUALIFIED |
| M8 release/soak | Existing pipeline remains explicitly BCS0-only | Run82 Stage0 PASS; pinned RenkuOS checkout in progress at 17:00 UTC; Stage1–6 pending | Latest physical report remains Run66 | NOT_DELIVERED |

Run81 passed tests/run002-probe-stack/check-diagnostic-opens.sh, which now models all V1/V2/V3/V4 candidate-report requests. It next failed in route-host.cpp because that separate mock accepted only V2 and asserted on V3. Run82 updates route-host to emit validated V3/V4 structures derived from the exact V2 snapshot. Actions 51630000517 is active. Run66 is still the latest physical Owner evidence: MEMORY_POLICY_REJECTED / acquire_policy / -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. Host mocks are not hardware acceptance. RC2 remains immutable.

# Full-driver gap matrix — current evidence overlay · 2026-12-24 16:58 UTC

| Domain | Source / host evidence now known | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|
| M0 ownership / VT-d / V4 cache policy | V4 lifecycle/provider/ABI, cache-policy production mock, translated-DMA integration tests reached/passed in Run80 | No post-Run67 native qualification | Run66 blocked at acquire_policy; DMA not started | HOST-SIMULATED PARTIAL; HARDWARE BLOCKED |
| M1 BCS0 copy/fill | Packet/context/GGTT/PPGTT and synthetic pair tests exist; synthetic integration path advanced in Run80 | No new image qualified | No GPU submission in Run66 | NOT HARDWARE TESTED |
| M2 full 2D | Partial experimental XRGB8888 fill/copy only; no complete accelerant semantics | Not full-native qualified | No physical 2D workload | NOT_QUALIFIED |
| M3 display/composition | Partial adapter/hooks only; no accepted app_server composition/present integration | Not full-native qualified | No physical composition workload | NOT_QUALIFIED |
| M4 RCS/3D | Context/PPGTT/staging helpers; no accepted real RCS submission/retirement | Not in a qualified image | No RCS submit | NOT_QUALIFIED |
| M5 Mesa Iris/OpenGL | No accepted RenkuOS Iris winsys/kernel ABI | No accepted Iris build | No hardware GL context/shader test | NOT_QUALIFIED |
| M6 hardware decode | VAAPI/FFmpeg helpers only; no accepted kernel VCS/VDBox driver | No full media backend build | No decode submission/engine attribution | NOT_QUALIFIED |
| M7 media/player integration | No qualified hardware decode-to-display pipeline | Not qualified | No long-playback measurements | NOT_QUALIFIED |
| M8 release/soak | Existing pipeline remains explicitly BCS0-only | Run81 Stage0 PASS; pinned RenkuOS checkout in progress at 16:58 UTC; Stage1–6 pending | Latest physical report remains Run66 | NOT_DELIVERED |

Run80 passed the V4 handoff fixture, synthetic predecessor decoder matrix, NativeCachePolicy production mock, and stack-probe regression (old 18,368-byte frame rejected by guard; new bounded frame 2,752 bytes). It failed at the final diagnostic-open fixture because it modeled only V1/V2 queries. Run81 adds the missing V3/V4 ioctl cases and exact structure validation; Actions 51629652282 is active. Run66 is still the latest physical Owner evidence: MEMORY_POLICY_REJECTED / acquire_policy / -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. Host mocks are not hardware acceptance. RC2 remains immutable.

# Full-driver gap matrix — current evidence overlay · 2026-12-24 16:52 UTC

| Domain | Source / host evidence now known | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|
| M0 ownership / VT-d / V4 cache policy | V4 lifecycle/provider/ABI and NativeCachePolicy production mocks reached in Run79; translated-DMA test handoff corrected in Run80 | No post-Run67 native qualification | Run66 blocked at acquire_policy; DMA not started | HOST-SIMULATED PARTIAL; HARDWARE BLOCKED |
| M1 BCS0 copy/fill | Packet/context/GGTT/PPGTT and synthetic pair tests exist; Run80 reruns integrated flow | No new image qualified | No GPU submission in Run66 | NOT HARDWARE TESTED |
| M2 full 2D | Partial experimental XRGB8888 fill/copy only; no complete accelerant semantics | Not full-native qualified | No physical 2D workload | NOT_QUALIFIED |
| M3 display/composition | Partial adapter/hooks only; no accepted app_server composition/present integration | Not full-native qualified | No physical composition workload | NOT_QUALIFIED |
| M4 RCS/3D | Context/PPGTT/staging helpers; no accepted real RCS submission/retirement | Not in a qualified image | No RCS submit | NOT_QUALIFIED |
| M5 Mesa Iris/OpenGL | No accepted RenkuOS Iris winsys/kernel ABI | No accepted Iris build | No hardware GL context/shader test | NOT_QUALIFIED |
| M6 hardware decode | VAAPI/FFmpeg helpers only; no accepted kernel VCS/VDBox driver | No full media backend build | No decode submission/engine attribution | NOT_QUALIFIED |
| M7 media/player integration | No qualified hardware decode-to-display pipeline | Not qualified | No long-playback measurements | NOT_QUALIFIED |
| M8 release/soak | Existing pipeline remains explicitly BCS0-only | Run80 Stage1 in progress; Stage2–6 pending | Latest physical report remains Run66 | NOT_DELIVERED |

Run79 fixed V2/V3 report semantics and reached/passed report-process and V4 production-mock coverage, but later failed because the integration test handoff omitted the newly mandatory cachePolicy callback. Run80 adds an epoch-checked callback and validates validCachePolicyDiagnostic. Actions 51628571049 was Stage1 IN_PROGRESS at 16:52 UTC, with Stage0 and pinned RenkuOS verification PASS. Run66 is still the latest physical Owner evidence: MEMORY_POLICY_REJECTED / acquire_policy / -2147483633; cleanup 0; DMA NOT_STARTED; GPU submission NONE. Host mocks are not hardware acceptance. RC2 remains immutable.

# Full-driver gap matrix — Run #67 opening checkpoint

| Domain | Source inventory | Host model | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|---|
| VT-d predecessor | Level-aware parser and R=W=00 handling committed in Run64 | Run66 host suite PASS | Run66 BCS0-only build PASS | Run66 reached prior/selected AW=2 | Decode progressed; DMA not tested |
| BCS0 cache policy / forcewake | Native read-only cache gate and forcewake | Pure BcsCacheWords tests; no actual open-path VM/map mock | Run66 BCS0-only build PASS | Run66 B_NOT_ALLOWED at acquire_policy | BLOCKED, exact branch unknown |
| BCS0 copy/fill | Native job/controller and BLT packet code | Synthetic model tests | Built, not submitted in Run66 | No submission | NOT_TESTED |
| Full 2D accelerant | Source and partial BLT hooks | Unit/model tests | Not full-native qualified | No workload | NOT_QUALIFIED |
| RCS/3D | RcsStage/Context, PPGTT and pinned memory helpers | Synthetic host tests | Not in Run66 image | No RCS submit | NOT_QUALIFIED |
| Mesa Iris/OpenGL | No proven RenkuOS kernel winsys ABI | API/probe models | No accepted Iris hardware backend | No real GL context | NOT_QUALIFIED |
| Video decode | VAAPI negotiation/FFmpeg pump helpers; no accepted VCS/VDBox kernel driver | Synthetic tests | No full media backend build acceptance | No decode submission | NOT_QUALIFIED |
| app_server composition | Render adapter/patch sources staged separately | Adapter model tests | Not in Run66 image | No composited GPU workload | NOT_QUALIFIED |
| Full product | Partial subsystems only | Host tests are synthetic | BCS0-only ISO built | Only pre-DMA physical path | NOT_DELIVERED |

Run67 first task is to instrument NativeCachePolicy open/live without changing acceptance logic, add actual open-path host mocks and continue primary-source research. No physical CHUWI test is authorized by this order.


## Run68 update — 2026-12-24

- V4 diagnostic instrumentation and an actual-production-open/live host mock are authored and registered in the BCS0 and full host scripts; these registrations are not yet executed.
- Run66 first inner cache-policy predicate remains UNKNOWN; no live cache register words were present. V4 must be read before any policy correction.
- This diagnostic change is not a cache correction, DMA qualification, BCS submission, 2D, desktop, RCS, Iris, media decode or release ISO.
- The pinned Intel media-driver maps 46D4 to ADL-N, but obtains actual VCS/VDBox and VEBox engine counts from KMD. RenkuOS has no media engine query/submit interface at this point.


## Run #85–#87 gap-matrix update — 2026-12-25

| Area | Current status | Evidence / remaining gate |
|---|---|---|
| Run84 physical cache-policy failure | OPEN | Stable MOCS3=0x31, PAT0–3=0x03, L3CC pair=0x00170013; rejected before DMA/submission. |
| Gen12 MOCS/PAT/L3CC source implementation | IMPLEMENTED, HOST TESTED | Run85 source; Run86 NativeCachePolicy production mock, native MMIO and handoff tests PASS. Full Stage1 not yet PASS. |
| Table ownership/quiesce/rollback | IMPLEMENTED, HOST TESTED | Full table snapshot/write/readback/restore with all-engine park; ownership-loss and rollback fault cases in host mock. Hardware unqualified. |
| VT-d translated-root park lifecycle | IMPLEMENTED, INTEGRATION TEST PENDING | Unpark after verified root activation; repark before restoring predecessor. Run86 exposed a mock-only display snapshot allocator assumption; Run87 repairs that test fixture. |
| BCS0 physical submission/retirement/data verification | NOT QUALIFIED | No DMA or GPU command was submitted in Owner Run84. Requires Owner-authorized physical test. |
| Native 2D/display composition | NOT QUALIFIED | No complete hardware surface/presentation path qualification. |
| RCS/3D, Mesa/Iris/OpenGL | NOT QUALIFIED | Engine, winsys and real hardware renderer acceptance pending. |
| VCS/VDBox hardware decode/Media Kit | NOT QUALIFIED | Hardware command path, codec capabilities and firmware validation pending. |
| Release ISO | NOT QUALIFIED | Latest generated ISO is Run84, BCS0-only and hardware unaccepted. |

Next gate: Run87 Stage1 host suite. If it passes, continue serial offline stages and inspect exact build artifacts; do not claim physical acceptance. If it fails, preserve the first failing trace, repair the actual harness or production defect, and run another serial checkpoint.


## Run #87–#90 gap update — 2026-12-25

| Area | Status | Evidence / next gate |
|---|---|---|
| Gen12 MOCS/PAT/L3CC source implementation | IMPLEMENTED, HOST TESTED | Run90 Stage1 PASS; native build still in progress. Hardware unqualified. |
| Ownership/quiesce/rollback | IMPLEMENTED, HOST TESTED | Full table snapshot/readback/restore and fault-injection tests; no physical N150 execution. |
| VT-d repark and LostPark quarantine | HOST TESTED | Run90 Stage1 PASS includes deterministic RCS STOP timeout and retained resource checks. |
| Native BCS0 build/anyboot | IN PROGRESS | Run90 Stage4. |
| RC2 immutable qualification | PENDING | Run90 Stage5 must verify no reference modifications. |
| HPKG/EFI/ESP/unbooted Live ISO | PENDING | Run90 Stage6 only after native build and RC2 pass. |
| Physical BCS0 submit/retire/copy verification | NOT QUALIFIED | Owner Run84 blocked before DMA. Requires separate Owner-controlled physical validation. |
| Native 2D/display, RCS/3D, Mesa/Iris/OpenGL, VCS/VDBox/media | NOT QUALIFIED | Future engine and desktop integration milestones. |

Run90 next gate: complete Stage4, then Stage5/6. Do not claim a new ISO until the workflow produces it; do not claim physical acceptance from host tests.


## MASTER HANDOFF POINTER — 2026-12-25

The Owner's Run #92 physical SMAP panic, source correlation, hardware/USB provenance boundaries, historical attempt matrix, current M0–M8 status and receiving lead's first host-only regression are consolidated in `experiments/run002/evidence/MASTER-HANDOFF-2026-12-25.md`.

Published documentation-only handoff baseline: parent `f69c40db416fa634c20107b1e244c914f3a15a5f`; receiving branch remains `fix/intel-extreme-n150`. Last source/build SHA remains `d21536d3e067db588e43c2033e6e4b57cb590930`. No source patch, build, Actions, QEMU/OVMF, physical boot or GPU command was performed for this transfer. Keep all post-panic DMA/cleanup/restore/quarantine fields UNKNOWN. Photos and raw evidence remain private in the Owner MASTER ZIP, not in Git.
