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
