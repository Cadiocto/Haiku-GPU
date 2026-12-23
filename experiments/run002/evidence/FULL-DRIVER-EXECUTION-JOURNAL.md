# FULL DRIVER DELIVERY — EXECUTION JOURNAL

Append-only cross-workstream history. Record actual operations and results; do not backfill unrun tests.

## 2026-12-24 — Run #64 decoder implementation published

- Scope: repair the Run #63 pre-DMA predecessor decoder refusal, while opening the full M0–M8 product acceptance program.
- Source changes: level-aware pointer/leaf parser; CAP.MGAW/SLLPS and ECAP.SC plumbing; failure level/index diagnostic; synthetic 3-/4-level, 2-MiB/1-GiB/mixed and ownership matrix; full host suite added to the serialized workflow as a separate evidence stage.
- Evidence: source commit published; exact commit SHA and parent recorded in CP37D Run64 Live Journal.
- Not performed at this entry: host tests, native target build, ISO generation, ISO boot, physical hardware run.
- Next: inspect Actions Run #64; fix all failures; verify native/package/image artifacts and digests. Only then prepare a single Owner-controlled physical test package.
- Full scope remains open: M1 BCS0 real hardware; M2 full 2D; M3 compositor/present; M4 RCS/3D; M5 Mesa/Iris/OpenGL; M6 media hardware decode; M7 app/video integration; M8 full soak/release.



## 2026-12-24 — Run #64 host-harness correction

- Actions Run #64 (51435281402) failed Stage 1 after successful repository/source checkout and multiple tests, including 233/233 VT-d register transitions.
- Root cause was a kernel-only `dprintf` call being visible to the POSIX host mock while its `KernelExport.h` does not declare that facility.
- Follow-up patch guards only the diagnostic call with `#if defined(__HAIKU__)`; actual kernel logging remains compiled for Haiku. No security validation or parser rule is relaxed.
- Parser-specific unit suite and full repo host suite remain pending.
