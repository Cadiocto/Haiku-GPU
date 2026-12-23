# FULL DRIVER DELIVERY — STATE REGISTER

**Last updated:** 2026-12-24, Run #64 first Actions attempt failed; dprintf host-mock guard prepared.  
**Branch:** `fix/intel-extreme-n150`  
**Base:** `RenkuOS/Source@1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`  
**Product status:** **NOT DELIVERED**.

## Current evidence state

| Workstream | SOURCE | HOST | NATIVE BUILD / IMAGE | HARDWARE | PRODUCT |
|---|---|---|---|---|---|
| VT-d predecessor decode | Run #64 level-aware parser source published; review pending | Run #64 parser unit not reached in first attempt; Run #65 pending | Run #63 BCS0-only image is historical baseline | Run #63 blocked before DMA | Not accepted |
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
