# CP37-D Run #32 — predecessor-root ownership audit

**Status:** IN_PROGRESS  
**Production HEAD at audit start:** `61f60b244949daee047def0ade331d5734a5190e`  
**Source checkpoint:** `246d6e1f61703b5b5becda35f3c9fd2f8653a707`  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`

## 1. Run #31 evidence

Owner-provided photographs of `RENKU-N150-RUN002.txt` and `RENKU-N150-ROUTE.txt` were inspected.

| Observation | Evidence | Meaning |
|---|---|---|
| EFI inventory | valid; 11 records; 3,088 bytes; authority=none | Metadata exists; it does not grant ownership |
| PCI | 8086:46D4 / 1E50:8039, rev 0 | Exact target device was detected |
| DMAR | two DRHD, one RMRR, 39 address bits | Firmware topology was parsed |
| Route | owner module / PCI reserve / device open / attach / exercise module all status 0 | The guarded module path was entered |
| Exercise | enter observed; return `-2147483633` | `B_NOT_ALLOWED` at a pre-submit gate |
| First failure | `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY`, stage `prior_efi_inventory` | Typed failure points to prior-root inventory admission |
| Cleanup / transition | cleanup 0; DMA NOT_STARTED | No root transition had started |
| GPU | submission NONE; verification NONE; outcome BLOCKED | No GPU command or result exists |

`blocker_code=6` is separate and remains unresolved. It is not silently mapped to the typed first failure.

## 2. Initial source inspection

### EFI inventory

Path: `experiments/run002/boot/renku-efi-inventory.patch`.

The current patch adds `n150_efi::Inventory`, `collect()`, `valid()`, and `classify()`. The collector currently selects only EFI type 0 (ReservedMemoryType) and type 10 (ACPIMemoryNVS), and skips descriptors with the EFI runtime attribute. The inventory comment says it is not permission to access RAM or switch the IOMMU root. Whether that filter explains the actual missing root descriptor is NOT_YET_PROVEN; the actual EFI descriptor type for RTADDR has not been captured in the owner report.

### Coverage versus ownership

Path: `experiments/run002/kernel/BootReservationCheck.h`.

`bootCoverage()` maps a known `classify()` result for the root to `CoveredOnly`. Its comments explicitly characterize the check as read-only preflight and say coverage establishes neither table ownership nor requester quiescence. It validates descriptor coverage, not an allocator pin.

### VM page-state preflight

Paths: `experiments/run002/kernel/NativeTranslatedDma.cpp` and `experiments/run002/kernel/Platform46d4.cpp`.

The inspected implementation uses `vm_lookup_page()` and accepts a missing page descriptor or `PAGE_STATE_UNUSED` as evidence that the page is outside/unused by the allocator. The pinned-kernel meaning of `PAGE_STATE_UNUSED`, synchronization against allocator reuse, and any exclusive reservation guarantee have NOT_YET_BEEN_PROVEN. No atomic page retention is identified in these inspected callbacks so far.

## 3. Questions still open

1. What exact EFI descriptor type and attributes covered the real RTADDR page on CHUWI?
2. Which EFI descriptors survive `ExitBootServices()` and how are they mapped into the kernel's physical page allocator?
3. Does RenkuOS reserve loader/boot-services/runtime pages before allocator exposure, and how is each class represented?
4. Is `PAGE_STATE_UNUSED` a stable reservation state or only a transient state under a VM lock?
5. Does any existing page reservation/pinning API atomically claim exact physical pages and prevent reuse?
6. What pages are retained by the predecessor walk, and how long do they remain protected through transition/restore?
7. Are diagnostic labels and stage serialization consistent with the enum mapping?

## 4. Design decision

NOT_SELECTED. At least the required alternatives (early exact-page preservation, atomic kernel reservation, and an alternative takeover contract) must be evaluated using pinned-source evidence. No allowlist expansion and no descriptor-to-authority shortcut is acceptable.

## 5. Cross-platform research

NOT_STARTED. No external platform implementation is claimed as audited yet.

## 6. Run #32 status

- Source implementation: unchanged.
- Host tests: NOT_RUN.
- Native/offline pipeline: NOT_RUN.
- New Live ISO: NOT_RUN.
- Physical CHUWI: NOT_RUN and not authorized by this order.


## 7. Pinned RenkuOS EFI-to-VM ownership findings

Pinned source: `RenkuOS/Source@1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.

### 7.1 EFI memory handoff and allocator inputs

- `src/system/boot/platform/efi/arch/x86_64/arch_start.cpp`, `arch_start_kernel()`: the loader fetches the final EFI map, retries `ExitBootServices()` if needed, and after success passes that final map to `arch_mmu_post_efi_setup()`. The map retained by the existing N150 inventory patch is therefore the correct post-EBS map, not an earlier stale snapshot.
- `src/system/boot/platform/efi/arch/x86_64/arch_mmu.cpp`, `arch_mmu_post_efi_setup()`: LoaderCode, LoaderData, BootServicesCode, BootServicesData and ConventionalMemory are included in usable `physical_memory_range` entries. LoaderData alone is explicitly copied to `physical_allocated_range`. BootServicesCode/Data are therefore eligible for VM allocation unless another kernel-args allocated-range rule covers them.
- The second EFI-map pass removes memory types outside LoaderCode, LoaderData, BootServicesCode, BootServicesData and ConventionalMemory from the usable physical ranges.
- `src/system/kernel/vm/vm.cpp::vm_init()` orders `vm_page_init()` before `reserve_boot_loader_ranges(args)`. This matters: allocator descriptors are created first, then boot-loader/kernel-args spans are wired.

### 7.2 Exact meaning of PAGE_STATE_UNUSED

- `headers/private/kernel/vm/vm_types.h`: enum order is ACTIVE=0, INACTIVE=1, MODIFIED=2, CACHED=3, FREE=4, CLEAR=5, WIRED=6, UNUSED=7. `PAGE_STATE_UNUSED` is therefore **7**, not 3.
- `vm_page_init()` in `src/system/kernel/vm/vm_page.cpp` initially places page descriptors in FREE. It later marks gaps between usable physical ranges as UNUSED and marks `physical_allocated_range[]` entries WIRED.
- `mark_page_range_in_use()` takes `sFreePageQueuesLock` and removes FREE/CLEAR pages from their queues before changing them to UNUSED/WIRED. It also accepts existing UNUSED/WIRED states without proving who established them. Its FREE/CLEAR path asserts `gKernelStartup`.
- `page_queue_for()` returns NULL for UNUSED/WIRED: those states are not allocator queues.
- `vm_page_free_etc()` reaches `free_page()`; for UNUSED, the source queue is NULL and the function changes the page to FREE (or CLEAR). Thus UNUSED is not a permanent per-owner lease and can be undone by a later free call.
- `vm_lookup_page()` returns a descriptor for indices in the contiguous descriptor span, including gaps between actual `physical_memory_range[]` entries. Such gap descriptors are UNUSED too. Therefore “descriptor exists and State()==UNUSED” does not prove that the PFN is backed by usable RAM or held by this driver.
- `vm_map_physical_memory()` creates a device cache and a B_FULL_LOCK mapping; it is not a physical-page allocator reservation. Mapping a PFN is not proof that the allocator cannot reuse it.

### 7.3 Direct Run #31 gate and root-cause status

The observed first failure is `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY` at `prior_efi_inventory`. The current `n150_efi::collect()` in `experiments/run002/boot/renku-efi-inventory.patch` retains only EFI type 0 (ReservedMemoryType) and type 10 (ACPIMemoryNVS), excluding Loader and BootServices descriptors. `NativeTranslatedDma::readPrior()` immediately rejects an UNKNOWN classification. This is a proven direct code-path cause of the pre-submit block.

The actual descriptor type and attributes containing the live RTADDR page were not captured in Run #31 evidence. It is not yet permissible to state that the page is BootServicesData (even though that is a plausible firmware allocation class). Add the type to diagnostics and prove it on a later authorized run.

### 7.4 Safe correction selected for implementation

1. Extend the boot inventory to retain typed LoaderCode/LoaderData/BootServicesCode/BootServicesData provenance alongside Reserved/NVS. This is diagnostic provenance only; it must not change the DMA allowlist or itself authorize reading or using a page.
2. Keep RMRR and scanout checks restricted to their existing Reserved/NVS classes. A predecessor candidate may proceed only when the exact root/tree PFN is covered by a loader/boot-services descriptor class supported by the pinned kernel allocator path.
3. Add a kernel exact-PFN claim helper, distinct from `vm_mark_page_range_inuse()`. It must reserve page-count capacity through the VM reservation mechanism, hold the free/clear queue write lock, verify that **every** PFN in the requested run is FREE or CLEAR and backed by a page descriptor, then remove all pages from queues and mark them UNUSED atomically. It must reject NULL, gaps/UNUSED, WIRED, ACTIVE, INACTIVE, MODIFIED and CACHED pages; no partial claims on failure.
4. Track successfully claimed predecessor PFNs in the platform owner for the current boot epoch. A repeated tree snapshot may reuse only a PFN already in that claim set. Do not treat an unrelated pre-existing UNUSED/WIRED page as our claim.
5. Keep predecessor pages claimed across the original-root restore and until reboot; freeing them while VT-d may reference the old root is prohibited. Keep current quarantine behavior on uncertain register/restore completion.

This design does not change EFI/VM allocation semantics, weaken DMAR/RMRR/VT-d, or promote descriptor metadata to hardware authority. The implementation must account for `vm_page_try_reserve_pages()`/reservation count semantics and lock ordering before it is accepted.

## 8. Cross-platform evidence (first pass)

- Linux Intel VT-d `drivers/iommu/intel/iommu.c`: `copy_translation_tables()` reads the firmware `DMAR_RTADDR_REG` root and copies accepted structures into separately allocated kernel-owned root/context tables. `iommu_alloc_root_entry()` obtains the new root through `iommu_alloc_pages_node_sz()`; `iommu_set_root_entry()` publishes it with SRTP and waits for RTPS. This is a different ownership model from keeping an arbitrary firmware PFN and merely checking its VM state.
- FreeBSD `sys/x86/iommu/intel_drv.c`: `ctx_obj` is an OBJT_PHYS VM object; `iommu_pgalloc()` allocates its root page, then `dmar_load_root_entry_ptr()` publishes it. `intel_idpgtbl.c::dmar_domain_alloc_pgtbl()` similarly allocates a physical page-table object and explicitly wires the root page. Context/page-table construction does not rely on PAGE_STATE_UNUSED.
- WhateverXe/macOS: repository `b00t0x/WhateverXe` device selection lists ADL-N/Twin Lake IDs 46D0–46D4. Its README reports hardware tests on Alder Lake-N 16/24-EU systems and separately on MiniBook X N100, but says some ADL-N/Twin Lake internal eDP configurations remain unverified. This supports family/device recognition and tested platform scope, not a proof of RenkuOS EFI page ownership or VT-d root lifetime.
- Windows: detailed DMA-remapping ownership comparison is still pending official WDDM/DMA-remapping documentation and must not be inferred from PCI recognition or from Windows kernel DMA protection alone.

## 9. Run #32 checkpoint status

- Remote source HEAD at this checkpoint: `f30acaa547d5266f17d2966f0d83628a3447f708`; only the journal and audit are being updated in this checkpoint.
- Root cause: direct EFI inventory type-filter gate confirmed; live RTADDR descriptor type remains unobserved.
- Proposed correction: exact-PFN VM claim plus typed EFI provenance; implementation NOT_YET_COMMITTED.
- Host tests / offline pipeline / ISO: NOT_RUN.
- Physical CHUWI: NOT_RUN and NOT_AUTHORIZED.


## 10. Enum-value correction

The full pinned enum is ACTIVE=0, INACTIVE=1, MODIFIED=2, CACHED=3, FREE=4, CLEAR=5, WIRED=6, UNUSED=7. A prior progress note used 3 for UNUSED; this was an incorrect inference from a truncated excerpt and is withdrawn. The correct value is **7**.


## 11. Further correction — UNUSED is also a normal VM allocation state

Additional pinned-source searches found ordinary VM paths that allocate or move pages into `PAGE_STATE_UNUSED`:

- `src/system/kernel/device_manager/IOCache.cpp`: `vm_page_allocate_page(..., PAGE_STATE_UNUSED)` and `vm_page_set_state(..., PAGE_STATE_UNUSED)`.
- `src/system/kernel/cache/file_cache.cpp` / packagefs `CachedDataReader.cpp`: same pattern for cached data pages.
- `src/system/kernel/vm/PageCacheLocker.cpp`: UNUSED is treated as a state that must not be cache-locked.
- `src/system/kernel/vm/vm_init.cpp`: boot-loader cleanup intentionally excludes UNUSED pages from bulk free.

Therefore the state is **not** synonymous with “unowned”, “permanently reserved”, or “outside the allocator”. It is a valid non-queued state for ordinary allocated pages too. The fact that `vm_page_free_etc()` accepts it is required by normal VM allocation paths and must not be changed globally.

### Updated safe implementation detail

- Do not use PAGE_STATE_UNUSED alone as the claim identity.
- `vm_page::IncrementWiredCount()` is not usable for an uncached free PFN: its implementation dereferences `cache_ref->cache` to update the cache's wired-page count.
- `vm_page` contains a one-bit `_unused` field that is only initialized to zero in its constructor in the pinned source; repository code search found no other use. Re-purpose this existing bit as an explicit permanent-PFN-claim flag without changing the structure size.
- Add accessors for the flag; set it only during the strict VM claim operation, under the free/clear queue write lock.
- `vm_page::SetState()` must refuse to change a permanently claimed page away from UNUSED. `free_page()` must refuse to free a permanently claimed page. Ordinary UNUSED pages with the flag clear retain existing behavior.
- Exact claim still reserves page-count capacity with `vm_page_try_reserve_pages()`, validates all PFNs are backed FREE/CLEAR pages before any mutation, removes them from their queues, sets the permanent flag and changes them to UNUSED. On any validation failure the reservation is returned and no PFN is changed.


## 12. Host run failures and test corrections

Run #44 (`51402644445`, HEAD `fc33957...`) and Run #46 (`51403329869`, HEAD `b83dd5e...`) both passed repository integrity and pinned source verification, then failed in Stage 1 during host compilation:
- `tests/run002-vtd-native/flow.cpp`: undefined `pageCount` in the synthetic page fixture.
- `experiments/run002/kernel/Platform46d4.cpp`: `page_num_t` was not defined by the host-only mock headers.
No runtime assertion failed before compilation stopped. All later qualification stages were skipped, so no ISO was emitted.
Corrections are on the current branch:
- Platform PFN bookkeeping now uses `uint64_t`.
- Flow uses explicit `priorPageCount=6`, equal to `sizeof(prior)/B_PAGE_SIZE`.
- VM-root fixture now expects failure at PRIOR_TABLE_READ after the N150_PRIOR state record; RMRR-interior fixture expects ACQUIRE_POLICY while still in EFI phase.
- Provider enum order places InteriorRmrr in the checked expected-failure index range.

## 13. VM claim reservation accounting refinement

The implementation no longer calls `vm_page_try_reserve_pages()`: that helper invokes the generic `reserve_pages(..., dontWait=true)`, whose path may free cached pages to satisfy an aggregate reservation. That is inappropriate for a provenance-sensitive old VT-d page. The new helper uses internal `reserve_some_pages(count, kPageReserveForPriority[VM_PRIORITY_SYSTEM])`, which reserves only already-unreserved free-page capacity and does not evict caches. It then validates exact PFNs under the queue write-lock. On any mismatch it returns the whole aggregate count and changes no descriptor; success consumes the count permanently with the PFNs removed from FREE/CLEAR queues.
This is stricter than the generic VM API and may refuse when the system's free-page reserve floor cannot support the claim. Such refusal is intentional and safe.

## 14. EFI prior-root callback order

Pinned driver call order is explicit:
1. `NativeTranslatedDma::acquire()` records N150_PRIOR after VT-d arm.
2. It calls `fHandoff.reserved(..., N150_FAIL_STAGE_PRIOR_RESERVATION)` for the original root PFN.
3. `snapshotVtdPredecessor()` then reads the root through `readPrior()`, which invokes `PRIOR_TABLE_READ`.
4. Tree equality recheck invokes `PRIOR_TREE_RECHECK`.

All three callbacks now route predecessor PFNs through the same candidate-type and exact-claim logic. First reservation can create a claim; root read reuses it; new child table reads create their own exact claims; recheck may only use already recorded PFNs.


## Reconciliation — Run #64 decoder scope · 2026-12-24

This Run #32 ownership audit is retained as historical evidence and is not rewritten. Current branch HEAD is `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`; Run #63 offline BCS0 pipeline passed, while the Owner's physical Run #63 photo transcription is blocked at predecessor-tree decode (`LARGE_PAGE_UNSUPPORTED`, before DMA/GPU submission). Run #64 is investigating the level-specific second-stage entry format. Ownership and the new private 4-KiB builder remain separate invariants; no ownership relaxation is authorized. The Run #64 CAP/ECAP provenance trace is recorded in `CP37D-RUN64-LARGEPAGE-DECODE-AUDIT.md`.