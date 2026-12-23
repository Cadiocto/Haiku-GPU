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
