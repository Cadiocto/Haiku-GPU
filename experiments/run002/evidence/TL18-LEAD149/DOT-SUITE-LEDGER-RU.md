# Dot · real suite boundary and result index

31.12.2026 · RUN002/TL18 · base 92cf3520f473ec8bddb990ef7fb2230877f84f25. The UI correction in №150's input is not the whole reporting chain: the historical live script uses a greedy status regex. Offline reproduction of the actual old result_index function: a synthetic `2D    FAIL  failure detail PASS  not a verdict` was indexed as `2D    FAIL  failure detail / decode / VCS0 / PASS`. This is a false routing success, not GPU execution. New script splits at the declared status/detail boundary, handles padded CPU/2D labels, checks header/build, rejects unknown and duplicate labels, missing LF, and leaves words in details unchanged. It never gives a failing row a GPU backend. This is a production shell correction, no changes to any submission or authority.

The current actual suite snapshot still requires active route at boot, and FINISH is an active completed-frame path. The lead's RAM-first solution needs a distinct trusted activation and return receipt to be implemented alongside the real script, not a fictional early success. Six new actual-script fixtures exercise passive/no activation, start only, bind refusal, stale route session, stale build, replayed bind. They all withhold workloads, record first boot_ledger_incomplete, Release NOT TESTED and produce verified ZIP, repeat launch refuses. This is negative fail-closed evidence only. No successful post-click activation or zero-frame recovery yet. Current historical evidence still interpreted exactly as before. No device commands executed.

## Reproduce

`bash -n experiments/run002/app_server/N150-Run.sh`
`python3 -B tests/run002-tl18-desktop/suite-system.py`

Targeted result-index fixture: first verdict, padded labels, 6 malformed cases; rc0. [Log](DOT-RESULT-INDEX.log), SHA-256 0a0a8950e39fc3eff135fbbed459b1562da0cc4f3f0792670595db44309ec29e. [Passive six fixtures](DOT-PASSIVE-SUITE.log), SHA-256 db547c783d18e86da7713710aefe864f5578a349423d140813af8c03b112aa79. Full suite executed on the final source, rc=0, 152 scenarios, archive CRC and repeat=73; [log](DOT-SUITE-SYSTEM.log) SHA-256 62efbbf23e8037117678dda489f5cd1ebb90419d80c4f38e1bd6bd04966392b4.

Native #150 is currently compiling exact parent and does not package or execute this shell; don't start duplicate CI for this small host-qualified script change. No new Live. Correct future integration needs separate passive snapshot / explicit request / fresh same-identity start+bind receipts / zero-frame return evidence, preserving existing protections. No hardware status change. RC2 untouched. RUN002 OPEN.
