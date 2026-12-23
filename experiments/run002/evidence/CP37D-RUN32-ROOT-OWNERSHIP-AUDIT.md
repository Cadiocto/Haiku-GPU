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
