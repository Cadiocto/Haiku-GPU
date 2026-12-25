## 2026-12-26 · уточнение CP37-D

За последней CI #92 последовала SMAP PANIC на устройстве. После локального исправления есть [результаты хоста](CP37D-SMAP-HOST-2026-12-26.md). Допуск к BCS0 остаётся закрытым из-за возможной записи консоли GOP. Новых нативных или физических данных нет. Указания по прежним загрузкам ниже относятся к истории.

---

# MASTER HANDOFF — RUN002 / CP37-D / OWNER PHYSICAL RUN #92

Date: 2026-12-25
Repository: Cadiocto/Haiku-GPU
Branch: fix/intel-extreme-n150
Verified branch before this documentation sync: b99a5b83b421b409ca2e8c5343cda839b8243ca6
Last source/build SHA: d21536d3e067db588e43c2033e6e4b57cb590930
Pinned RenkuOS source: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d

## Three distinct results
1. Run #92 Actions 51767905819, job 160038111120, source d21536d..., completed SUCCESS, offline Stages 0–6 PASS. It proves host tests, CP35 replay, native Jam/minimum-anyboot, 9/9 ELF64 x86-64 targets, RC2 baseline 3/3, RC2 accelerants 2/2 identical, HPKG/EFI/ESP and unbooted ISO creation.
2. Owner's later physical Run #92 attempt is evidenced by KDL photo. ELF verifier reports 8/8 frames compatible with #92 diagnostic modules (vs 2/8 for #84 and #90). It identifies the loaded module set, not the USB written ISO hash.
3. BCS0 hardware acceptance is NOT QUALIFIED. Panic: SMAP violation in NativeDisplayOwner::picture() during initial panel snapshot under Platform46d4 park / NativeCachePolicy quiesce. The stack reaches picture before NativeEnginePark::begin and before the normal BCS submit flow. No successful BCS submission, retirement or data verification is established. Final DMA state, cleanup, restoration and quarantine after panic are UNKNOWN, not zero.

## ISO and USB provenance
Run #92 ISO artifact 17841927126: expected filename RenkuOS-N150-BCS0-Live-92.iso; size 323,813,376 bytes; SHA256 f88b6f422a0cca7d704de8b348f6e80aeef15b8dd0df529ecb613dbd61518c24; artifact ZIP SHA256 366c2b911d20f7c073fe471f971e25d044791ac34eba8a8569659717ede914fd. The ISO ZIP was available in the transfer environment from an earlier download; its outer hash and inner ISO hash were recomputed and matched. This does not prove that the physical USB contained those exact bytes. No USB readback image, imaging log or post-write hash is preserved.

Run #84 source 6791affc2d567e61c7f335d0e54d21e1857015cc, Actions 51631553376, all offline stages PASS; five Owner photos document a physical attempt with memory-policy refusal. Expected ISO SHA256 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf. No USB-written hash.
Run #90 source 7705ae5edef52e1c8caeb76910c62c01b8a7d5bd, Actions 51676769046, all offline stages PASS; expected ISO SHA256 b7f2241fd3515123e332d9f27d09befbe16dc9331c56b67f69bfb35c782e30cf. No Owner physical attempt is confirmed by preserved evidence. Do not infer boot from artifact publication.

## Earlier hardware evidence
R17: historical hardware acceptance FAILED; do not repeat.
#19: distinct Double Fault in probe()/kernel stack path; do not repeat.
#30: desktop reached, candidate execution NOT_RUN, blocker_code 6; desktop is not acceleration.
#31: prior root not reserved in EFI inventory, acquire path -2147483633; no accepted DMA/submit.
#63: LARGE_PAGE_UNSUPPORTED at prior_tree_decode, -2147483632; DMA NOT_STARTED, GPU NONE.
#66: MEMORY_POLICY_REJECTED at acquire_policy, -2147483633; cleanup0, DMA NOT_STARTED, GPU NONE; prior/selected AW=2.
#84 physical V4: reason=mocs3_mismatch, stage=policy, item=mocs3. MOCS3 samples both 0x31; PAT0..3 all 0x03; L3 pair 0x00170013. cleanup0; DMA NOT_STARTED; GPU submission NONE; verification NONE. Five Owner photos exist in prior snapshot. Full runtime TXT/V4 binary was not preserved.
#85–89: CI/host/model failures only; no physical evidence preserved.
#91: offline Stage4 failed because NativeMmioPage.h was absent from disposable staging manifest; no ISO.
#92: SMAP panic, no final runtime report.

## SMAP source correlation
Build-source N150Panel.inc maps the firmware scanout with B_ANY_KERNEL_ADDRESS | B_WRITE_COMBINING_MEMORY and B_READ_AREA | B_WRITE_AREA. The app-server clone is created with vm_clone_area and the same user read/write protection. DisplayPublisher passes panel_area to NativeDisplayOwner::attach; the owner stores sArea. picture() calls get_area_info(sArea) and directly reads info.address in kernel context. Pinned RenkuOS vm.cpp::fix_protection adds kernel permissions when missing but preserves supplied user permissions; x86-64 PTE construction sets X86_64_PTE_USER when B_USER_PROTECTION is present. This is a strong source-level explanation for SMAP with AC clear, but no live PTE/CR2 capture exists. WC clone semantics must be preserved and proven.

The failing instruction is at picture+0xeb: mov (%rcx),%ecx, a source load from src[i]. Platform46d4::park calls picture(false) before sEngines.begin. NativeCachePolicy::open calls quiesce before snapshotTables/programTables. CandidateBootExercise's paired prepare/submit path follows successful NativeCopySession::start; the KDL does not establish that it was reached.

## Exact next host-only task
Create a production-path host regression for a shared framebuffer backing with two aliases: supervisor-only kernel reader mapping and legal app_server user clone. Prove same physical backing, WC cache type, exact bounds/alignment (4800×1920), page lifetime, owner/PCI lease checks, both picture(false) and picture(true), compare mismatch detection and rollback/quarantine on map/clone/unmap/delete/lease failure. The fixture must exercise the production mapping/API boundary; a plain memcpy mock is insufficient. Stop before source patch if pinned VM semantics cannot prove supervisor-only kernel access with same backing/WC/lifetime. Never disable SMAP, skip snapshot/compare or weaken VT-d/DMA/retirement/restore/quarantine.

## Product roadmap
M0 platform ownership/VT-d/DMAR/RMRR/scanout/forcewake/cache/MOCS/PAT/L3CC/engine quiesce: substantial offline code, hardware blocked.
M1 BCS0 copy/fill: native build, no accepted physical submit/retire/data result.
M2 full 2D: partial XRGB8888 fill/copy only.
M3 app_server composition/present/rotation: partial hooks, not qualified.
M4 RCS/3D: context/PPGTT/staging and host models; no real hardware submit.
M5 Mesa Iris/OpenGL: no accepted RenkuOS winsys/kernel/userspace ABI.
M6 H.264/HEVC/VP9/AV1 VCS/VDBox decode: helpers only; no hardware decoder.
M7 Media Kit/player decode-to-display: not delivered.
M8 recovery/soak/release: not delivered.

## Missing primary evidence
- USB write/readback/hash for #84/#90/#92.
- Full raw Run #84 RENKU-N150-RUN002.txt / route report / n150-report / n150-candidate-report / cache_policy_v4 binary or text; only five photos and transcriptions.
- Full raw Run #92 KDL dump, syslog, n150-report, n150-candidate-report, V4 report and post-panic hardware state.
- Prior executor local worktree, uncommitted diff and untracked files.
- Current full repository checkout/git bundle and full RenkuOS source checkout were unavailable in the transfer environment.

Photos and raw evidence are retained in the private MASTER ZIP and not committed to public GitHub. Full source and current journal recovery instructions are in the private handoff zip. See 02-SOURCE/fetch-source-and-manifest.sh to clone exact branch/source/pins and generate complete path/mode/blob/SHA256 manifests.
