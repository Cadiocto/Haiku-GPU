# CP36 implementation checkpoint — WIP

Дата: 21 декабря 2026 года  
Проект: RenkuOS Intel N150 GPU Driver / RUN002  
Рабочая ветка: \`fix/intel-extreme-n150\`  
CP35 reviewed base: \`6ad37a384037100e5f5d0fbecedf7a82af5bf10c\`

## Persisted checkpoints

| Commit | Parent | Scope | State |
|---|---|---|---|
| \`ce472c1421f84c51572f0f53ff7bbd4de0068bb4\` | \`6ad37a384037100e5f5d0fbecedf7a82af5bf10c\` | Disable automatic push trigger for Live ISO/QEMU workflow; keep manual dispatch | Published, remote verified |
| \`4b4d132c6c508afc16782d64dc761aaacf1f8230\` | \`ce472c1421f84c51572f0f53ff7bbd4de0068bb4\` | Typed VT-d predecessor failures, immutable first failure, separate cleanup/DMA/GPU states, v1/v2 report ABI, host fixtures and ledger validator | Published WIP; tests not yet run |

## CP36 P0 — TL-022 / first failure

Implemented in the WIP commit:
- A typed failure reason is propagated from predecessor snapshot/traversal, including read failure, map/null/unmap failure, invalid addresses, foreign root/context entries, unsupported old AW, reserved bits, large pages, invalid entries, cycle/alias, page limit, depth and changed reread.
- First failure is latched once. Cleanup status and DMA transition are independent; cleanup retry cannot replace the original cause.
- Acquisition separates \`N150_PRIOR\` from \`N150_ARMED\`; \`N150_TRANSLATE\` is only recorded after successful remapper activation.
- The report does not publish physical addresses, IOVAs or page-table contents.
- Reservation callback distinguishes the requested failure stage and can latch EFI/VM-ownership refusals before the caller's generic fallback reason.
- Platform `grant()` now classifies snapshot, profile, scanout, DMAR scope, RMRR, EFI inventory and aperture refusals instead of allowing a generic `GRANT_REJECTED` to mask the first cause.
- The model integration fixture now includes absent and invalid EFI inventory during `grant()` and checks the first-failure code/stage independently from successful cleanup.

Outstanding:
- Run the full host suite against this exact commit.
- Verify every platform grant and late cleanup path in native compilation.
- Review whether early profile/describe failures need additional first-failure coverage.

## V2 reporting ABI

WIP v2 keeps the 64-byte v1 structure as its exact prefix. V2 is 108 bytes and has explicit version and size, failure stage/reason/native status, cleanup status, DMA state, GPU submission, verification state, outcome and reserved-field validation. Compile-time offsets and host tests were added. Producer, consumer and CLI were updated together.

Not accepted until the producer, consumer, native module and host ABI test compile in the native build and the complete host suite passes.

## TL-020 ledger validation

The validator bounds input size, requires ASCII, rejects duplicate/malformed records and contradictory board, platform, engine, CAP/ECAP/AW, status/result, masks and completion evidence. Historical QEMU \`NOT_RUN\` remains \`NOT_RUN\`. The output explicitly says it checks text consistency only, not authenticity or GPU execution.

The R17 test fixtures encode 13 known negative cases and 20 synthetic positive consistency controls. These are parser fixtures, not hardware evidence.

## CP35 baseline replay path

The first supplied replay log failed before replay because it resolved:

\`review-inputs/../evidence/blobs-cp35.tsv\`

The actual assets are under \`reference-kit/evidence/\` and \`reference-kit/review/\`. The original archive is preserved. A path-aware replay script was added at \`experiments/run002/review/replay-cp35.sh\`; it accepts \`CP35_REFERENCE_KIT\`, resolves assets independently of the caller's working directory, and offers \`--check-paths\`.

Local extracted-kit path check: PASS — 221 manifest rows and five review assets found.  
Full CP35 replay: NOT_RUN — the current execution environment has no local Git checkout or clean 221-file CP35 export. The earlier FileNotFoundError is not a baseline failure. Run the full replay in a GitHub runner with CP35 commit objects and the extracted review kit.

## Qualification and build status

- Local project Git worktree: NOT_AVAILABLE.
- Remote source of truth: GitHub branch only.
- Host tests against the newly committed WIP: NOT_RUN.
- Native RenkuOS x86_64 build: NOT_RUN.
- QEMU/model: no new result in this checkpoint.
- Physical N150 GPU test: NOT_RUN; R17 remains FAILED/BLOCKED as recorded in history.
- Live ISO workflow: push trigger disabled; manual dispatch only.
- Installation/working RenkuOS/RC2: untouched.

## Next execution

1. Add and verify regression coverage for platform \`grant()\` first-failure reasons and cleanup contradictions.
2. Run the exact committed host-test runner in CI.
3. Isolate the ordinary native workflow from all Live/ISO jobs and expand it to stage/build the RUN002 kernel modules and candidate report.
4. Execute one native x86_64 runner build, inspect logs/artifact/ELF ABI/dependencies/SHA-256.
5. Update this document with exact run ID, source SHA, exit code and artifact hash. No ISO or physical test is authorized by this checkpoint.
