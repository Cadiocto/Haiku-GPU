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
