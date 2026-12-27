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

## M2–M7 implementation options reviewed on 2026-12-26

This is a source and host comparison for planning. It keeps the BCS0-only candidate, existing acceptance criteria, release sequence and owner approvals intact.

- **M2.** Reuse persistent buffer objects and validated GPU addresses. On ADL-N the i915 execbuffer relocation check rejects the Haiku blitter as written. Check object lifetime with two clients, early close, timeout and uncertain publication. Allow CPU retry only when duplicate work and conflicting access are excluded.
- **M3.** Combine damage rectangles before rotation. Keep the 1920×1200 logical to 1200×1920 physical mapping and 4800-byte pitch. Compare bytes copied, frame-time percentiles and missed presents with RC2. Recheck composition with hardware rendering after M4–M5.
- **M4–M5.** Evaluate the Haiku libdrm and Iris ports with one end-to-end buffer sequence covering GEM offsets, map/unmap, binding, context, fences and retirement. Compare the native backend and isolated i915 adaptation against the same tests. Retain one hardware owner and translated DMA. Separate address width, isolation and firmware requirements from PCI ID recognition. Verify the semantics of DEVICE_INFO before trusting the tail field.
- **M6.** Compare GmmLib layout and lifetime across 22.5.5 and 22.10.2. Verify NV12/P010 planes, AUX allocation, address assignment failure and cleanup. Resolve the libva native display versus DRM state contract. Validate the selected device and VDBox capabilities independently of the loader’s preference for iHD.
- **M7.** For H.264, HEVC Main/Main10, VP9 profiles 0/2 and AV1 compare decoded frames against software references. Check seek, repeated teardown, surface reuse, rotation, A/V sync and dropped frames. Record unsupported profiles individually.

Upstream references for comparison under [airos-works](https://github.com/airos-works) are linux-drm `c3868fd`, haiku `e491e6f`, libdrm `9f0c5d5`, mesa `236dab6`, gmmlib `a97ad92`, libva `3aeda1a` and media-driver `02d2ba8`. The reported media results are for Tiger Lake 9A40 at `fedd096`. The later AUX change and the N150 target require separate validation. Review file licenses before taking code.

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

## 2026-12-26 · TL09 isolated host milestones

The RCS arm path now verifies the complete fixed inactive image and the receipt bounds. See [RCS lifecycle](../rcs/LIFECYCLE.md). BufferLab rejects inherited team access and supports explicit CPU unmap. The [surface queue](../media/SURFACE-QUEUE.md) checks visible NV12/P010 planes, holds display references over seek and prevents early recycling. Tests cover eight FFmpeg software decode cases. The native Iris backend, VDBox, player and real presentation are still open. CP37-D remains a separate BCS0 target.

## 2026-12-26 · TL09 execution status

- M1. Kernel v4 VA takeover, seven exact originals and the one-attempt paired BCS path passed Linux host tests through the native OS interfaces with modeled hardware. The candidate for Actions 51984804088 is 19c5c7390d9febb78b738943d5a328faaf4fa52a. The actual firmware PTE population, STOP and lease handoff, execution, restoration and display remain unqualified.
- M2–M3. The separate renderer supports clipped/overlapping tiled Copy, Fill, verified readback, CPU fallback and merged damage rotation. It is not in the automatic BCS0 Live route. Native multi-job lifetime and scanout pacing remain open.
- M4–M7. See research/TL09-MESA-MEDIA.md for component versions and ABI differences. RCS validation, buffer isolation and surface queue tests do not establish native Iris, iHD or codec support.
- M8. integration/ stages eight separate build targets. The native archive has no boot registration. The second build uses its own RenkuOS checkout and the same n150-build lock. Host program results are separate from cross compilation and hardware execution.

## 2026-12-26 · TL09 qualification boundary after Live 102

M1 build [19c5c739](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088) passed host, native and [static ISO qualification](TL09-102-REVIEW/README.md). Run 51986655624 from [8e4fa085](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51986655624) passed [eight separate native targets](TL09-COMPONENTS/README.md). The component tree is deliberately not selectable by the CP37-D boot exercise.

The first unknown on the board is the new ggtt-gate/v4 takeover and allocation, followed by actual Copy/Fill, retirement, validated pixel results, restoration and safe release. Further hardware decisions require independent review of the exact ISO digest. M2 needs a qualified persistent engine owner separate from the single-attempt exercise. M3 needs an active compositor and frame timings. M4–M7 require RCS execution, Iris and a real media backend and player. M8 awaits joint integration. Do not equate any test using synthetic client memory, compiler output or software decoding with a hardware result.

## 2026-12-27 · RUN002 TL10

| Milestone | Implemented and checked | Remaining product evidence |
| --- | --- | --- |
| M1 | Retired BCS0 return barrier, stage-specific diagnostics, GGTT v4. One pair per boot. | Physical ownership and seven slots, native LOAD, Copy and Fill, CSB, exact release and predecessor restoration. |
| M2 | Offscreen fill and clipped scroll use private staging. Actual calls checked in isolated app_server. | A renewable hardware queue distinct from the one-shot boot provider, repeated BLTs and timing. |
| M3 | Dirty CPU composition compared with full redraw at both rotation angles. | GPU presentation, vblank and frame pacing on the panel. |
| M4 | Private PPGTT and immutable resource verification before arm and on retirement. | Qualified RCS context, hardware publication, fence and reset path. |
| M5 | CPU buffer ownership ABI and desktop OpenGL reference from the shared vertices via EGL llvmpipe. | Iris memory, context, submission and synchronization ABI, hardware rendering on RenkuOS. |
| M6 | Four software codecs, Intel layout tests, CPU surface and frame checks. | VDBox submission and firmware path, iHD backend, verified hardware frames. |
| M7 | Staged Media Kit code, AVFrame lifetime, planar and semiplanar conversion, seek and target handover. | Native player and sustained playback with presentation timing. |
| M8 | [Eight isolated targets](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51994897048), the Live payload is restricted to M1. | Integrated image after separate hardware qualifications. |

The GL reference and planar adapter extension are outside Live 103. The last
owner capture remains 101 BLOCKED. The 102 HOLD regression is preserved.

### TL11 · 27 December 2026 · CP37-D

[Live 104 static review](TL11-104-REVIEW/README-RU.md) and [all 16 sections](TL11-104-REVIEW/SECTIONS-RU.md).
M1 has one guarded BCS0 pair in the unbooted image. Initial legacy is
unsupported, including the case where the ring would later clear. Verified
pre-LOAD withdrawal requires a current recovery grant, the exact ticket
and preserved state through parking and readback. An uncertain LOAD must
never be retried. The physical result remains the owner capture for #101.
No permission to boot follows from these checks.

M2 and M3 have queue, frame ownership, rotation and cancellation exercises.
M4 has a post-retirement check for the immutable ring. M5 uses pitched
llvmpipe readbacks. M6 and M7 use software codec references and host color
conversion. M8 has a separate eight-output native build. No end-user
promotion of the experimental rendering or decoding paths is claimed.
Hardware acceptance remains open across M1–M8.
