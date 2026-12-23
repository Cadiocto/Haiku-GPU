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


## Event 0004 — Pinned EFI/VM allocator lifecycle established

- Timestamp: 2026-12-23T17:48:51.308Z
- Source HEAD inspected: `f30acaa547d5266f17d2966f0d83628a3447f708`
- Pinned RenkuOS: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`
- Status: PASS (source semantics established); implementation and qualification remain NOT_RUN.
- Files/functions inspected:
  - `src/system/boot/platform/efi/arch/x86_64/arch_start.cpp::arch_start_kernel()`: final `GetMemoryMap()` is retried after failed `ExitBootServices()`; after success, the final map is passed to `arch_mmu_post_efi_setup()`.
  - `src/system/boot/platform/efi/arch/x86_64/arch_mmu.cpp::arch_mmu_post_efi_setup()`: EFI LoaderCode, LoaderData, BootServicesCode, BootServicesData and ConventionalMemory enter `physical_memory_range`; **only LoaderData** is explicitly inserted into `physical_allocated_range`. Reserved/runtime/ACPI classes are removed from usable physical ranges in the second pass.
  - `src/system/kernel/vm/vm.cpp::vm_init()`: page structures are initialized by `vm_page_init()`, then boot-loader ranges are reserved; area and architecture post-area initialization follows.
  - `src/system/kernel/vm/vm_page.cpp::vm_page_init()`: page descriptors initially enter FREE; gaps between usable physical ranges are changed to UNUSED; physical allocated ranges are changed to WIRED.
  - `headers/private/kernel/vm/vm_types.h`: enum order makes `PAGE_STATE_UNUSED == 3`; `page_queue_for()` returns no queue for UNUSED and WIRED.
  - `src/system/kernel/vm/vm_page.cpp::mark_page_range_in_use()`: under `sFreePageQueuesLock`, FREE/CLEAR pages are removed from free/clear queues and changed to UNUSED (or WIRED); the operation accepts pages already UNUSED/WIRED. Its FREE/CLEAR path has `ASSERT(gKernelStartup)`.
  - `src/system/kernel/vm/vm_page.cpp::vm_page_free_etc()` / `free_page()`: a non-FREE/CLEAR UNUSED page can be returned to the FREE queue by a caller that frees it. UNUSED is therefore not an irrevocable ownership token.
  - `src/system/kernel/vm/vm.cpp::vm_map_physical_memory()`: a device-cache mapping with B_FULL_LOCK and CREATE_AREA_DO_NOT_COMMIT_MEMORY maps physical addresses but does not itself claim their PFNs from the physical page allocator.
- Consequence: `PAGE_STATE_UNUSED` alone cannot distinguish (a) a hole between physical memory ranges, (b) a page intentionally withheld from the allocator, or (c) a page previously removed from a free queue. Accepting NULL/UNUSED from `vm_lookup_page()` is not a sufficient ownership proof.
- EFI handoff consequence: BootServicesCode/Data are intentionally considered usable by this pinned EFI kernel path, but the current project inventory records only ReservedMemoryType and ACPIMemoryNVS. The exact EFI type/attributes of the live RTADDR page were not present in the Run #31 report, so its concrete type remains UNOBSERVED.
- Direct failure path is confirmed: the Run #31 first failure is `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY`; `NativeTranslatedDma::readPrior()` refuses when `n150_efi::classify()` returns UNKNOWN, before predecessor read or DMA transition. The inventory collector's descriptor-type filter is a direct cause of this gate. The precise omitted type is not yet proven.
- Next: add typed EFI provenance for Loader/BootServices ranges without making them authority; add an exact-PFN, atomic FREE/CLEAR-only claim API with explicit VM reservation accounting; track claims per boot epoch; add synthetic race/state tests; then run host qualification and the serial offline pipeline. No physical CHUWI boot is permitted.


## Event 0005 — Correction: full vm_types enum verified

- Timestamp: 2026-12-23T17:50:49.777Z
- Status: PASS (source verification and correction).
- The complete pinned `headers/private/kernel/vm/vm_types.h` enum is ACTIVE=0, INACTIVE=1, MODIFIED=2, CACHED=3, FREE=4, CLEAR=5, WIRED=6, UNUSED=7. Earlier progress text incorrectly stated UNUSED=3 based on an incomplete excerpt; that number is withdrawn.
- `PAGE_STATE_UNUSED` is value 7. The ownership conclusion does not change: the state is used for holes and deliberately withheld pages, has no page queue, and `vm_page_free_etc()` can otherwise pass it to `free_page()`.
- New design refinement: do not claim a page by setting WIRED and manually touching `WiredCount`; `vm_page::IncrementWiredCount()` calls into `cache_ref->cache` and is not valid for an un-cached free PFN. Use a dedicated exact-PFN claim API and explicitly prohibit freeing claimed UNUSED PFNs.
- Next: inspect VM page-init cleanup paths and implement the exact-PFN claim API with reservation-count accounting and no partial mutation.


## Event 0006 — Refine pin semantics after full call-site audit

- Timestamp: 2026-12-23T17:53:39.042Z
- Status: PASS (additional source audit); kernel implementation NOT_YET_COMMITTED.
- Additional references: `src/system/kernel/device_manager/IOCache.cpp`, `src/system/kernel/cache/file_cache.cpp`, `src/add-ons/kernel/file_systems/packagefs/package/CachedDataReader.cpp`, `src/system/kernel/vm/PageCacheLocker.cpp`, `src/system/kernel/vm/vm_init.cpp`.
- Finding: PAGE_STATE_UNUSED is also a normal allocation state used by IOCache/packagefs. A blanket ban on freeing UNUSED pages would break legitimate VM clients and is rejected.
- Pinned-source `vm_page::IncrementWiredCount()` updates `cache_ref->cache`, so it cannot pin an uncached PFN and is rejected for this design.
- Safer design refinement: repurpose the existing unused one-bit field in `vm_page` as a permanent claim bit; set it only within the new exact-PFN claim helper, and guard state changes/freeing on that bit. This does not change `sizeof(vm_page)`.
- The claim helper must first reserve page-count capacity via `vm_page_try_reserve_pages()`, then under `sFreePageQueuesLock` atomically verify every page is FREE/CLEAR and backed, make no partial changes on failure, and mark claims. BootServices/Loader metadata is provenance only; exact ownership comes from the kernel claim.
- Cross-platform comparison and implementation continue.


## Event 0007 — Run #44/#46 host test failure isolated

- Timestamp: 2026-12-23T18:13:06.311Z
- Source commits tested:
  - Run #44: `fc33957beb69f6802ca1dda2e2d085535f7fdae0`, Actions run `51402644445`.
  - Run #46: `b83dd5e20f81f162765fe022ed33099a3d47b396`, Actions run `51403329869`.
- Stage 0 repository integrity: PASS in both runs.
- Pinned RenkuOS checkout and pin verification: PASS in both runs.
- Stage 1 host qualification: FAIL at compile of `tests/run002-vtd-native/flow.cpp` and `experiments/run002/kernel/Platform46d4.cpp`.
- The preceding host suites passed through the four-level VT-d checks; failure was two fixture portability/size declarations, not a runtime test assertion:
  - `flow.cpp` referenced undefined `pageCount` when declaring the synthetic VM page array and implementing its mock lookup/claim.
  - host mock headers intentionally do not declare kernel-private `page_num_t`; Platform46d4 used it for static claim bookkeeping.
- Corrective commits:
  - `ddc0300d3f35de6ba584a50608f0d173a4656c7f`: platform claim bookkeeping now stores PFNs as `uint64_t`, avoiding a production-only typedef in host adapter code.
  - `0b10c2703c75a27c13441eddd5bfeb441805281a`: fixture uses explicit `priorPageCount=6`, matching the six-page synthetic `prior[6][512]` backing, rather than an unrelated undefined symbol.
  - `5bd84ec13c6c0cd75d0ea84617809626f469dca3`: inserted InteriorRmrr fixture into the expected-array index range.
  - `2b1d183ee9ae2664cf5ef4cb54b4e0524d824e56`: corrected phase expectation: VM root claim occurs after N150_PRIOR record; RMRR policy failure occurs before it.
- Both failed workflow runs stopped in Stage 1. Stage 2 CP35 replay, Stage 3 source staging, native build, RC2 qualification, ISO generation were SKIPPED. No Run32 ISO was produced.
- Next: verify current HEAD's new push-triggered Actions run, capture full Stage 1 result, then continue sequentially.

## Event 0008 — Claim root reservation stage explicitly

- Timestamp: 2026-12-23T18:13:06.311Z
- Pinned source call-order review found `NativeTranslatedDma::acquire()` first calls the handoff `reserved()` callback for the original RTADDR root with `N150_FAIL_STAGE_PRIOR_RESERVATION`, before `snapshotVtdPredecessor()` calls the reader with `N150_FAIL_STAGE_PRIOR_TABLE_READ`.
- Earlier callback logic handled the latter but not the former. It would therefore still reject a new Loader/BootServices root under the strict Reserved/NVS branch.
- Commit `b83dd5e20f81f162765fe022ed33099a3d47b396` adds `priorReservation` to the same exact-page typed-provenance claim path. The root is claimed once during PRIOR_RESERVATION; its first data read and later tree recheck must reuse that same PFN claim. Recheck never extends the claim set.
- This is a source-order correction; it is not a hardware result. The exact RTADDR EFI descriptor type on the CHUWI remains unobserved, and WIRED/allocated PFNs still fail closed.

## Event 0009 — Windows DMA ownership comparison completed (documentation-level)

- Timestamp: 2026-12-23T18:13:06.311Z
- Microsoft OEM Kernel DMA Protection requirements: firmware should isolate DMA-capable devices before ExitBootServices, restore the IOMMU to ON at ExitBootServices, and prevent devices from DMA outside RMRR/IVMD until their OS driver is loaded and started.
- Microsoft WDDM GPU isolation (WDDM 2.4 / Windows 10 1803) uses IOMMU translations to restrict GPU-visible logical addresses to valid accessible physical pages.
- Microsoft WDDM 3.0 / Windows 11 22H2 adds non-1:1 logical DMA remapping; Dxgkrnl establishes a single DMA domain per logical adapter, shared by physical adapters in a linked adapter chain. Integrated GPU remapping support is optional/recommended; discrete GPUs must support it for WDDM 3.0 certification.
- This is a comparison of documented ownership architecture, not evidence that the Windows model can be transplanted into RenkuOS or that the firmware RTADDR table may be adopted without a RenkuOS lifetime claim.
- References: Microsoft Learn, `oem-kernel-dma-protection`; `iommu-based-gpu-isolation`; `iommu-dma-remapping`; `iommu-model`.


## Reconciliation — CP37-D Run #64 opened · 2026-12-24

The historical Run #32 entries above remain unchanged as records of that earlier investigation. The live project state is now reconciled to Run #63: Actions `51409085629` passed the BCS0-only offline pipeline at source `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`; the Owner's physical Run #63 photo transcription shows `LARGE_PAGE_UNSUPPORTED` at `prior_tree_decode`, cleanup 0, DMA NOT_STARTED and GPU submission NONE. Run #64 is a new level-aware predecessor decode investigation. No parser patch, tests, build, ISO or physical Run #64 has yet been completed.