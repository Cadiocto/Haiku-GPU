# FULL DRIVER DELIVERY ROADMAP — N150 ACCEPTANCE PROGRAM

**Project:** RenkuOS Intel N150 native graphics stack  
**Target:** CHUWI MiniBook X N150 / PCI 8086:46D4 / subsystem 1E50:8039  
**Pinned base:** RenkuOS Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d  
**Branch:** fix/intel-extreme-n150

BCS0 is the first safe hardware milestone. It is not the final product and its evidence may never be represented as 3D, media decode, desktop composition or full-driver acceptance.

## M0 — VT-d predecessor ownership and decode

Repair level-dependent second-stage formats; validate CAP.SLLPS and ECAP.SC from the exact active DRHD; preserve DMAR/RMRR, HAW/MGAW, EFI provenance and VM ownership; retain only actual page-table PFNs; keep cycle/alias, page budget, no-partial-snapshot, immutable recheck and restore invariants. Complete host/synthetic tests, native build and fresh offline image. Physical follow-up is separately owner-controlled.

**Acceptance:** synthetic positive/negative matrix; source and full host checks; native target build and packaging; on real N150, safe advance beyond predecessor decode with exact report and no DMA/GPU claim unless separate gates pass.

## M1 — BCS0 real engine and DMA foundation

Prove BCS engine selection, park/unpark, register custody, DMA domain ownership, preserved scanout, pinned page lifetimes, cache synchronization, command-buffer bounds, publication, completion, retirement and restore. Run bounded copy/fill only after complete proofs. Keep CPU fallback.

**Acceptance:** distinct copy/fill submitted and verified masks, completion receipts, readback checks, DMA state and restoration evidence, no corruption, no uncertainty/quarantine. CPU memcpy is not GPU acceleration.

## M2 — Full 2D and accelerant

Audit BLT packets, copy/fill/solid primitives, clipping, pitch, formats, overlap, alignment, GGTT/PPGTT residency, surface lifetime, fences, cache coherence and errors. Connect each operation to the native BCS job API; preserve safe CPU fallback.

**Acceptance:** real BCS workloads for each operation, output comparison, repeatability, time/CPU measurement and clean fallback under injected failures.

## M3 — Desktop composition, present and display

Integrate app_server/compositor hooks, safe present/flip lifecycle, scanout protection, frame fences, page retention, mode switches, rotation and refresh pacing. Stress move/resize/scroll/animation and long desktop sessions.

**Acceptance:** hardware present evidence,  frame-time percentiles, missed/dropped frame count, refresh/present timing, compositor CPU/GPU use, no tearing/corruption/hangs, recovery and CPU fallback.

## M4 — RCS/3D and private PPGTT

Determine exact N150 render topology and engine registers. Implement contexts/LRC, VM binding, private PPGTT, GGTT coexistence, memory residency, command validation, submission, preemption, fences, retirement, timeout, reset and quarantine. Do not turn RCS on until memory, publication and recovery invariants are implemented.

**Acceptance:** real RCS submission and completion; context isolation and PPGTT lifecycle tests; output validation; reset/recovery; no unknown completion released as success.

## M5 — Mesa/Iris/OpenGL

Define and review the kernel/userspace ABI for VM, exec, sync and resources. Pin a compatible Mesa version and adapt Iris only after RCS/PPGTT/sync is proven. Distinguish Iris hardware selection from llvmpipe or other software fallback.

**Acceptance:** OpenGL smoke and selected conformance workloads render on N150; RCS activity and hardware backend are logged; output, timing and fallback are explicit.

## M6 — Hardware media decode

Identify actual N150 media engines, supported codec/profile/bit-depth/chroma/resolution, MMIO/interrupt/firmware requirements and memory interface. Implement secure kernel ownership and a compatible userspace backend (iHD/libva where ABI permits, otherwise a reviewed compatible path). Do not confuse library availability with decode.

**Acceptance:** physical media-engine activity and decoded frames for each validated profile, with exact engine path, output verification, CPU use, dropped frames, frame timing and error/recovery data.

## M7 — Smooth video and application integration

Connect validated decode buffers to Media Kit/FFmpeg/MediaPlayer/browser clients as supported. Prove surface lifetime and synchronization before zero-copy. Measure decode-to-present timing, A/V sync where available, buffering and long playback.

**Acceptance:** hardware decode + display path for each claimed codec/resolution; frame-time distribution, dropped frames, CPU use, A/V sync and repeatable playback results.

## M8 — Full product qualification and release

Run combined desktop/2D/3D/media soak; mode/rotation changes; suspend/resume where supported; app launch/exit and context churn; failure/recovery and quarantine tests; packaging, upgrade strategy and checksums. Document unsupported features, known limits and rollback.

**Acceptance:** every feature claim ties to exact source SHA, native artifacts/ISO SHA and physical N150 evidence. No claim may be derived from source presence, synthetic tests, QEMU or a booting ISO alone.

## Serialized qualification pipeline

The historical `n150-offline-pipeline.yml` remains a BCS0 native-image pipeline. It now also runs the full repository host suite as a separate check, but its source staging and native image targets remain BCS0-only.

A dedicated full-driver workflow must contain these ordered, serialized gates: (1) source/host, (2) BCS0, (3) 2D/BLT, (4) RCS/3D, (5) media decode, (6) compositor/accelerant/application integration, (7) native full build, (8) package/EFI/ISO, and (9) evidence/artifact/hash verification. Each stage must build/test concrete targets; empty placeholders and configure-only checks are not PASS. Hardware-only evidence remains manual/owner-controlled and separate from CI.

## Evidence classes

- **SOURCE:** implementation exists and has been reviewed.
- **HOST:** deterministic host/synthetic tests.
- **NATIVE BUILD:** target OS binaries compiled/linked and inventoried.
- **IMAGE:** package/EFI/ISO validated and hashed; not a runtime test.
- **EMULATED:** emulator-only evidence, always labelled.
- **HARDWARE:** physical N150 engine activity, completion and output verification.
- **PRODUCT:** integrated desktop/application/media use with measurements.

Never collapse these into one generic PASS.
