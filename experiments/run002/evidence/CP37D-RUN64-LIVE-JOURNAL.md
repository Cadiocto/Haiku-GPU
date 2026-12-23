# CP37-D Run #64 — live execution journal

**Opened:** 2026-12-24  
**Timestamp UTC:** 2026-12-23T20:37:48Z  
**Repository:** `Cadiocto/Haiku-GPU`  
**Branch:** `fix/intel-extreme-n150`  
**Start HEAD:** `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`  
**Status:** SOURCE AUDIT IN_PROGRESS  
**Code changes:** NONE  
**Tests/build/ISO:** NOT_RUN  
**Physical hardware:** Owner-controlled; no Run #64 attempt made or authorized to executor

Append-only log. This checkpoint records only operations actually completed; subsequent results must be appended with their command, exit code, exact source SHA and evidence.

## Event 0001 — remote branch, history and Run #63 verified

- UTC: 2026-12-23T20:37:48Z.
- GitHub branch commits page was fetched; latest SHA `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`, parent `d17d2de65f4334915ac39b85edb88ad7b01ebe64`. Ten latest commits inspected; no newer commit was present at inspection time.
- GitHub Actions run list was fetched. Run #63 ID `51409085629`, branch `fix/intel-extreme-n150`, source `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`, conclusion `success`; Run #62 cancelled; Run #61 failed.
- Run #63 is the BCS0-only offline workflow. It is not full-driver acceptance.
- Attempted local Git transport command `git ls-remote https://github.com/Cadiocto/Haiku-GPU.git refs/heads/fix/intel-extreme-n150`; exit 128, DNS resolution failed. No local checkout or local clean-worktree status is claimed. GitHub source/ref reads remained available.

## Event 0002 — Run #63 physical evidence boundary reconciled

- Owner photographs/transcription report exact N150 PCI identity and the path reaches exercise entry, then refuses at `LARGE_PAGE_UNSUPPORTED` / `prior_tree_decode`.
- Native status `-2147483632`; cleanup 0; DMA transition NOT_STARTED; GPU submission NONE; verification NONE; outcome BLOCKED.
- This is a parser/admission refusal, not a GPU execution failure. No private physical table contents are copied into this public journal.

## Event 0003 — decoder and active DRHD source trace

- `VtdPredecessor.cpp::Walk::node()` unconditionally rejected bit 7 at every second-level level.
- `VtdRegisterLease::arm()` reads CAP/ECAP from register MMIO mapped using `d.units[0].mmio`. The current DMAR profile verifies unit 0 as the dedicated N150 endpoint DRHD.
- `NativeTranslatedDma::record()` sends the current lease CAP/ECAP to the provider; `Platform46d4.cpp::record()` places them in the diagnostic status. The parser call passes `supportedWalks()` only, so CAP.SLLPS and ECAP.SC are omitted from decoding.
- Intel VT-d Rev. 4.1 §9.8 Tables 37–43 reviewed. Level 3 PS is the 1-GiB form; level 2 PS is the 2-MiB form; level 4 PS is reserved; 4-KiB SS-PTE bit 7 is IGNORED (not PAT) according to Table 43. SLLPS encodings 0,1,3 are valid; ECAP.SC is bit 7 and gates SNP bit 11.
- No actual hardware entry has been positively identified by level/index/PA from the photo report. No claim is made about the concrete Run #63 offending entry.

## Event 0004 — checkpoint end

- No source file changed. No tests/builds/ISO were run. No hardware activity.
- Next action: update `VtdWalk.h`, `VtdRegisterLease`, `VtdPredecessor`, `NativeTranslatedDma` and the synthetic parser suite with capability-gated level-aware decoding; preserve ownership and no-partial-snapshot semantics.


## Event 0005 — level-aware decoder implementation and host qualification wired

- UTC: 2026-12-23T20:50:03Z.
- Source implementation commit is the commit containing this event; its exact SHA and parent are recorded in the following append-only checkpoint after the ref update is confirmed.
- Changed: `VtdWalk.h` adds CAP.MGAW, CAP.SLLPS and ECAP.SC helpers; `VtdRegisterLease.h/.cpp` exposes the same armed unit's capabilities and rejects reserved SLLPS encodings or HAW above MGAW; `VtdPredecessor.h/.cpp` adds explicit capability input, level-specific 4-level/3-level formats, terminal 1-GiB/2-MiB leaves, 4-KiB SS-PTE bit-7-as-IGN handling, HAW/alignment/reserved-bit/SNP validation, table-only retention, and bounded failure level/index data.
- `NativeTranslatedDma.cpp` passes capabilities from its one validated dedicated IGD DRHD into the parser. On decode refusal it emits only failure enum, level and entry index; no PFN or raw entry word is logged.
- Synthetic tests now cover empty, 3/4-level trees, PTE bit 7, all R/W combinations, 2-MiB/1-GiB/mixed terminal leaves, SLLPS/SC mismatches, forbidden level-4 PS, alignment/reserved/HPA overflow, cycle/alias, unreadable tables, 132-page limit, snapshot no-partial-publication and exact-PFN recheck.
- `tests/run002_vtd_aw.cpp` adds CAP field assertions; `tests/run002_vtd_register.cpp` covers reserved SLLPS and MGAW overflow; native flow expects level-4 PS to be an invalid entry, not a supported/unsupported large leaf.
- `.github/workflows/n150-offline-pipeline.yml` now runs `experiments/run002/run-host-tests.sh` after the BCS0 host suite, with a separate log/status artifact. Native source staging/build/ISO stages remain BCS0-only and are not represented as full-stack native acceptance.
- Test/build state: NO_TESTS_RUN / NO_NATIVE_BUILD / NO_ISO. This commit triggers the serialized GitHub Actions pipeline; result must be inspected separately.
- Physical Run #64: NOT_RUN; remains Owner-controlled.


## Event 0006 — first Run #64 Actions attempt and compiler correction

- UTC: 2026-12-23T20:53:52Z.
- Source under test: `8f68b3e7af25f64cf2a5773beed76bf7771bea3b`; Actions Run #64 ID `51435281402`, head SHA matched.
- Stage 0 repository integrity PASS. Pinned RenkuOS checkout and SHA/worktree verification PASS.
- Stage 1 BCS0 host: multiple existing tests passed; the synthetic VT-d transition suite reported `233/233 passed, 0 failed`; the four-level VT-d image/AW test also passed.
- Stage 1 then failed compiling `tests/run002-vtd-native/check.sh` because `NativeTranslatedDma.cpp:360` called kernel-only `dprintf` without a declaration in the POSIX host mock. Exact compiler diagnostic: `error: 'dprintf' was not declared in this scope`.
- This is a test-harness portability issue. The new `run002_vtd_predecessor.cpp` suite was not reached, and the newly wired full project host suite was not started.
- Stages 2–6 skipped; no Jam build, package, EFI, ISO or physical operation.
- Diagnostic artifact `CP37D-BCS0-offline-evidence-64`, ID `17705487111`, size 4144 bytes, ZIP SHA-256 `a93edf55465a5b69488bafe65cfe1055783e7b7f07cd8ed73ee4014ef8815c07`.
- Corrective edit staged: wrap the level/index `dprintf` in `#if defined(__HAIKU__)`. The log contains no PFNs or raw page-table entries. The actual target-kernel logging path remains enabled under the Haiku target macro.
- Next: commit guard and docs using expected-head CAS, then inspect Run #65. No PASS is claimed until parser and full host suites complete.


## Event 0007 — R/W=00 reachability correction

- Intel VT-d Rev. 4.1 §3.5, page 3-14: an SS paging entry with R=W=0 is used neither to reference another table nor to map a page.
- The first Run #64 parser revision would recurse into an R=W=0 non-leaf pointer. This could read and claim an unreachable PFN. The Owner's Run #63 photos do not identify the concrete raw entry; no claim is made that this condition occurred on hardware.
- Correction: skip any second-level entry with `(entry & 3)==0` before PS/reserved/address handling. R-only, W-only and RW remain active/parseable.
- New deterministic tests verify an inactive pointer with stale address/reserved bit is not read or retained and an inactive PTE is not mapped. Existing active permission tests cover masks 01, 10 and 11.
- Run #65 (ID 51435908916) was running the prior source SHA `7a8d220a...`; this correction is outside that run. It must be validated by the serialized next workflow. No PASS is claimed for this correction yet.


## Event 0008 — Run #65 successful offline build and artifact verification

- Run ID `51435908916`, source `7a8d220af2465f0615242aa9191f25a2d23ff336`, conclusion SUCCESS. Stages 0–6 all succeeded.
- BCS0 host suite PASS; CXX UBSan and Python regressions PASS; full repository host suite PASS. The predecessor decoder synthetic matrix passed on the source under test, but its test set preceded the subsequent R=W=00 correction.
- CP35 immutable baseline replay PASS; BCS0 source staging PASS; Jam BCS0 native targets and minimum-anyboot PASS; native output and RC2 qualification PASS (9/9 ELF64 x86-64 targets, 2/2 accelerants identical, RC2 baseline 3/3, native stack audit PASS); static HPKG and EFI/ESP byte comparison PASS; unbooted ISO generated.
- ISO: 323,813,376 bytes; SHA-256 `3ae77425e9c59e46c17235fb5fdf7979e75b9331f06e07ba779777916dcbf4fd`. The SHA from the ZIP manifest matched an independent hash of the extracted ISO.
- ISO artifact: ID `17706173314`, artifact ZIP SHA-256 `494d06efda467cceca5c7e4296f726e87099b8733def2ee4dfc77c16937307ae`. Evidence artifact: ID `17706292936`, artifact ZIP SHA-256 `27183008719ecdabc8acc19bd805330084a5bb286ce665fa842cd6232c056aaf`.
- Both downloaded artifact ZIPs passed `unzip -t`. Full output-tree SHA256SUMS was not fully rechecked locally because the ZIP does not contain every `out/` entry; artifact ZIP digests and ISO file digest were checked independently.
- No ISO boot, QEMU/OVMF or physical hardware operation; hardware acceptance remains not claimed.

## Event 0009 — Run #66 corrected source qualification

- Current source commit `4c064aea9c1c634046da784999d6f9655dc2b61b`; Run #66 ID `51437411454`.
- Stage0 repository integrity and pinned source verification PASS. Stage1 BCS0 host + full repository host suites PASS on R=W=00 skip correction. Stage2 CP35 baseline PASS; Stage3 BCS0 staging PASS. Stage4 exact native BCS0 Jam/minimum-anyboot IN_PROGRESS at journal checkpoint.
- Next: verify Stage4–6 and Run #66 artifacts; no physical operation is part of CI.
