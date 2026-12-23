# CP37-D Run #64 — second-stage large-page decode audit

**Status:** LEVEL-AWARE PARSER IMPLEMENTATION PUBLISHED; host/native validation pending.  
**Source baseline:** `fc17c6284c824c891b2d7fa9949a0a9007d9cd00` (Run #63)  
**Implementation commit:** exact source commit is recorded in Run64 Live Journal Event 0005/0006.  
**Intel reference:** VT-d Architecture Specification Rev. 4.1, Order No. D51397-016, §9.8, Figure 9-8, Tables 37–43.  
**Target:** CHUWI MiniBook X N150 / IGD `8086:46D4` / subsystem `1E50:8039`.

## 1. Physical evidence and limits

The Owner-provided Run #63 photographs/transcription report first failure `LARGE_PAGE_UNSUPPORTED` at `prior_tree_decode`; native status `-2147483632`; cleanup status 0; DMA transition NOT_STARTED; GPU submission NONE; verification NONE. This establishes that the driver refused before DMA transition and GPU execution. It does **not** reveal the exact raw predecessor entry, level, index or table PFN. No actual PS/PTE form is yet proven from the photos. Raw report bytes and a SHA digest were not supplied.

## 2. Proven source-level CAP/ECAP provenance

- DMAR acquisition validates the unit profile: `d.units[0].endpointN150` is true and the unit is not include-all.
- `NativeTranslatedDma::acquire()` maps the register page at `d.units[0].mmio` and arms one `VtdRegisterLease`.
- `VtdRegisterLease::arm()` reads CAP at offset 0x08 and ECAP at 0x10 from that same MMIO mapping and retains both raw values.
- `NativeTranslatedDma::record()` passes `fRegisters.capability()` and `fRegisters.extendedCapability()`; `Platform46d4.cpp::record()` stores these into diagnostic `cap/ecap` fields.
- Therefore diagnostic CAP/ECAP values produced by this path originate from the dedicated N150 endpoint DRHD, not the include-all unit, assuming the report corresponds to this current path.
- The Owner photo transcription shows CAP `0x01c0000c40660462`. Recomputed fields: CAP.SLLPS[37:34]=3 (2-MiB and 1-GiB encodings); SAGAW[10:8]=4 (four-level walk bit only); MGAW[21:16]=0x26 (39-bit width when interpreted as width-minus-one). This arithmetic is a transcription-derived lead, not a substitute for the raw report file.
- Before Run #64, the parser received only `supportedWalks()`; the implementation now receives `VtdPredecessorCaps{supportedWalks, supportedLargePages, snoopControl}` from the armed lease for that same dedicated DRHD.

## 3. Level-dependent second-stage entry formats

- Level 4 PML4E: pointer only in this supported 3/4-level profile; bit 7 is reserved zero.
- Level 3 PDPE: bit 7=1 is a 1-GiB leaf, only when SLLPS[1] is set; otherwise bit 7=0 is a pointer to a page directory.
- Level 2 PDE: bit 7=1 is a 2-MiB leaf, only when SLLPS[0] is set; otherwise bit 7=0 is a pointer to a page table.
- Level 1 PTE: always a 4-KiB leaf; bit 7 must not be treated as PS. **Correction to the handoff's PAT wording:** Intel Rev. 4.1 Table 43 marks second-stage PTE bit 7 as IGNORED. IPAT is bit 6; EMT bits 5:3 are ignored in legacy TT=00 mode. Do not copy CPU page-table PAT assumptions into VT-d second-stage entries.
- A superpage leaf is terminal and does not cause the parser to read its mapped data pages. The snapshot retains only the table pages actually traversed.

## 4. Reserved and capability-controlled fields to enforce

- All formats: bit 62 and address bits 51:HAW are reserved zero; bits 63 and 61:52 are ignored per the tables. The HAW mask must be exact and CAP.MGAW compatible.
- Pointer formats: bit 11 reserved zero; bit 7 reserved zero; bit 8 accessed; bits 10:9 and 6:2 ignored; bits 1:0 are independent R/W permissions (the decoder preserves all four combinations); address is 4-KiB aligned and nonzero in this closed table-pointer profile.
- 2-MiB leaf: bits 20:12 reserved zero; SNP bit 11 is legal only if ECAP.SC=1; bit 7 PS=1; address is aligned to 2 MiB. D/A bits 9:8 are defined; bit 6 IPAT and bits 5:3 EMT are ignored for legacy TT=00; bit 10 and bit 2 are ignored; R/W bits 1:0 are independent.
- 1-GiB leaf: bits 29:12 reserved zero; SNP/SC and remaining leaf fields follow the 1-GiB table; bit 7 PS=1; address is aligned to 1 GiB; R/W bits 1:0 are independent.
- CAP.SLLPS bits 37:34 legal values are 0, 1, 3. Value 2 and bits 2/3 are reserved; 1-GiB support implies 2-MiB support. ECAP.SC is bit 7.
- R/W=00 denotes no permitted access in the legacy second-stage permission model; W-only is also representable. Neither is reinterpreted as a separate Present bit. Do not silently allow unknown reserved formats, impossible capabilities, unsupported walk formats, HAW overflow or bad alignment.

## 5. Existing safety behavior to preserve

- Reader callback validates each PFN's EFI provenance and atomically claims exact table PFNs before read.
- Cycle/alias detection, maximum 132 table pages, no partial snapshot after failure, immutable snapshot and byte-for-byte re-read remain mandatory.
- Recheck may only reread the same retained PFN set; it may not extend ownership.
- Do not change `VtdSecondLevel.h`'s 4-KiB private image builder into a superpage builder.
- Failure must remain pre-DMA; no transition or GPU submission may be inferred.

## 6. Open evidence questions

1. Which exact level/index/raw entry triggered the Run #63 refusal? It is not present in the photo transcription.
2. The photo says `prior_aw=unknown selected_aw=unknown`, while the source registers the selected SAGAW after `arm()`. The Run #64 parser retains bounded level/index diagnostics and emits those two values on failure; validate the emitted line in the next physical report.
3. Confirm no mismatch between report CAP arithmetic and the exact binary version that produced the photo; source provenance is established, but raw report bytes are absent.
4. Confirm ECAP.SC and the old tree's SNP bits in controlled diagnostics; do not assume snoop support from the PCI ID.

## 7. Required synthetic matrix

Empty root; three-level and four-level 4-KiB trees; level-1 bit-7 ignored non-PS entry; valid 2-MiB and 1-GiB leaves with matching CAP; mixed supported leaves; capability mismatch; forbidden PS at level 4; malformed superpage alignment/reserved fields; bad pointer/PTE reserved fields; all four R/W combinations; HAW/MGAW overflow; unsupported AW; invalid context; cycle/alias; page cap; unreadable table; snapshot recheck byte drift; exact ownership PFN set; no partially published snapshot.

No test result is claimed until executed.


## 8. Run #64 implementation snapshot — 2026-12-23T20:50:03Z

- Code path now distinguishes level 4 pointer only, level 3 1-GiB PS, level 2 2-MiB PS, and level 1 4-KiB terminal PTE (bit 7 ignored).
- Capability input is explicitly from the armed IGD DRHD: SLLPS[0]/[1] gates 2-MiB/1-GiB; ECAP.SC gates SNP; CAP.MGAW bounds HAW.
- Table pointer PFNs remain the only retained PFNs. Large-page mapped data PFNs are terminal and never read/retained.
- Reader/ownership, maximum 132 table pages, cycle/alias detection, no partial published count and unchanged-set byte re-read are preserved.
- Kernel failure diagnostic contains only typed failure code, walk level and entry index; it intentionally omits physical addresses and raw entry contents.
- The synthetic matrix and native flow have been extended, and the serialized Actions workflow runs the full repository host suite as a distinct stage before continuing its historical BCS0-only native pipeline.
- **No tests have been run and no native build/ISO has yet been produced for this implementation.** Do not treat source publication as a test or hardware PASS.


## 9. R/W=00 reachability correction — 2026-12-23T21:01:48.979Z

Intel VT-d Rev. 4.1 §3.5, page 3-14, states that a second-stage paging entry with both Read and Write fields zero is used neither to reference another paging entry nor to map a page. The first Run #64 parser revision incorrectly followed an R=W=0 non-leaf pointer, which could read and retain a PFN that is not reachable in the effective translation tree. The parser now skips such entries before checking PS, reserved fields or address. R-only, W-only and RW entries are still parsed. The synthetic regression uses an inactive pointer with a stale address and reserved bit and verifies that the child table is not read or retained; a separate inactive leaf test checks the no-map case.

This is a source-format correction found during post-implementation review. It does not assert that the Run #63 hardware predecessor contained an R=W=0 entry; the exact hardware entry is unknown from the supplied photos.


## 10. Run #65 image evidence versus Run #66 parser correction

Run #65 / source `7a8d220af2465f0615242aa9191f25a2d23ff336` successfully produced an unbooted BCS0 ISO. The independent ISO SHA-256 is `3ae77425e9c59e46c17235fb5fdf7979e75b9331f06e07ba779777916dcbf4fd`; artifact ID `17706173314`. This image is not suitable to validate the later R=W=00 correction, because that code had not yet been committed. Run #66 on source `4c064aea...` is the validation run for the inactive-entry fix. Run #65 passing does not prove hardware predecessor decode.
