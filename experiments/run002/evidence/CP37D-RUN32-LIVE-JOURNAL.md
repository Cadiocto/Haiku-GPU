# CP37-D Run #32 — live journal

**Run opened:** 2026-12-23  
**Production branch:** `fix/intel-extreme-n150`  
**Start HEAD:** `61f60b244949daee047def0ade331d5734a5190e`  
**Source implementation checkpoint:** `246d6e1f61703b5b5becda35f3c9fd2f8653a707`  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`  
**Run status:** IN_PROGRESS  
**Current stage:** A — reproduce and trace predecessor-root ownership failure  
**Physical hardware:** NOT_AUTHORIZED_FOR_RUN32 / NOT_RUN  
**Offline pipeline:** NOT_STARTED

This is an append-only execution journal. Entries record actions actually performed, source revisions, commands/results, evidence, and the next step. A stage is never marked PASS before its result exists.

## Event 0001 — Run opened and remote state verified

- Timestamp: 2026-12-23T16:59:19.014Z
- Status: PASS (scope and starting ref verification only)
- Repository: `Cadiocto/Haiku-GPU`
- Remote branch: `fix/intel-extreme-n150`
- Verified remote HEAD: `61f60b244949daee047def0ade331d5734a5190e` — exact match to the Project Owner order.
- Previous implementation/source checkpoint: `246d6e1f61703b5b5becda35f3c9fd2f8653a707`.
- Commits `08aee5001232a4ccd8e0fbca556dd3fef8e084e2` and `61f60b244949daee047def0ade331d5734a5190e` are documentation-only after the source checkpoint; the current branch tree is the basis for this run.
- Workflow: `.github/workflows/n150-offline-pipeline.yml`; documentation and `experiments/run002/evidence/**` are in `paths-ignore`. This initial journal/checkpoint commit does not schedule a premature native pipeline.
- RenkuOS pin required by the existing workflow: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- No implementation file has been modified. No production build was started by this run.

## Event 0002 — Run #31 physical evidence ingested

- Timestamp: 2026-12-23T16:59:19.014Z
- Status: PASS (evidence transcription; independent source audit remains IN_PROGRESS)
- Owner-provided `RENKU-N150-RUN002.txt` photograph:
  - EFI inventory: valid, 11 records, 3,088 bytes; authority=none.
  - PCI identity: 8086:46D4 / subsystem 1E50:8039 confirmed, revision 0.
  - DMAR: confirmed; two DRHD units and one RMRR; address width 39.
  - Protected DMA ranges and DMA/GGTT/BCS owners remain unknown; scanout sample is explicitly not ownership.
  - First failure: `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY`; failure stage: `prior_efi_inventory`.
  - Native status: `-2147483633` (`B_NOT_ALLOWED)); cleanup status 0.
  - DMA transition: NOT_STARTED; GPU submission: NONE; verification: NONE; outcome: BLOCKED.
- Owner-provided `RENKU-N150-ROUTE.txt` photograph:
  - owner module, PCI reserve, n150 open, display attach and exercise module all returned status 0.
  - `exercise_enter` occurred; `exercise_return` returned `-2147483633`.
- Interpretation: execution was refused during predecessor-root admission before DMA transition or GPU submission. This is not a failed GPU job. `blocker_code=6` remains a separate unresolved observation.
- Photos are owner-supplied evidence. No private image or physical address is copied into this repository journal.

## Event 0003 — Initial source observations (not yet a root-cause conclusion)

- Timestamp: 2026-12-23T16:59:19.014Z
- Status: IN_PROGRESS
- `experiments/run002/boot/renku-efi-inventory.patch` defines an inventory that currently stores only non-runtime EFI ReservedMemoryType (0) and ACPIMemoryNVS (10) descriptors. The patch comments explicitly say inventory is not authority to access RAM or switch the IOMMU root.
- `experiments/run002/kernel/BootReservationCheck.h` calls a prior root "covered" when `n150_efi::classify()` returns a known inventory kind. This proves selected-descriptor coverage only, not allocator exclusion.
- `experiments/run002/kernel/NativeTranslatedDma.cpp` uses `vm_lookup_page()` and `PAGE_STATE_UNUSED` in its `outsideVmAllocator()` preflight. The exact semantics and exclusivity guarantees are not established yet.
- `experiments/run002/kernel/Platform46d4.cpp` repeats page-state checks in `reserved()`. The callback does not yet show an atomic reservation/hold operation in the inspected implementation.
- These are audit leads only. No memory type for the actual firmware root is inferred from the current report.

## Execution stages

| Stage | Status | Notes |
|---|---|---|
| A — Run #31 source-level reproduction and EFI/VM lifecycle trace | IN_PROGRESS | Run #31 evidence ingested; pinned RenkuOS VM/EFI path still to inspect |
| B — Linux / Windows / FreeBSD / WhateverXe research and N100 comparison | NOT_STARTED | Source-specific, versioned evidence required |
| C — Select race-free predecessor-page ownership design | NOT_STARTED | No design selected; fail-closed behavior remains |
| D — Focused ownership/tree tests and full host suite | NOT_STARTED | No Run #32 tests run |
| E — Existing serial offline pipeline and new Run #32 ISO | NOT_STARTED | No workflow run or ISO for Run #32 |
| Physical CHUWI qualification | NOT_RUN | Explicitly excluded by this order |

## Safety boundary

- No physical CHUWI boot or GPU command is authorized by Run #32.
- No VT-d/DMA, DMAR/RMRR, PCI ownership, GGTT/PPGTT, submission/retirement, restore, cache-ordering, or quarantine safeguard may be weakened.
- Do not infer firmware root descriptor type or page ownership without evidence.
- Keep exact hardware and memory details out of user-facing summaries.
- If ownership cannot be proven, retain fail-closed behavior and report BLOCKED.

## Next action

Read and trace the pinned RenkuOS EFI handoff, boot-item publication, physical allocator initialization and VM page-state/reservation APIs; tie each conclusion to exact source paths and symbols before choosing an implementation.
