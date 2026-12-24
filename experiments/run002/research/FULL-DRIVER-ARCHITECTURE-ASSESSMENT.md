# RenkuOS Intel N150 — full-driver architecture feasibility assessment

Baseline: RenkuOS source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d; driver repository Cadiocto/Haiku-GPU, branch fix/intel-extreme-n150; Run68 begins from 87f37e381d7c35be48797d8ce6791208ac68648d.

This assessment separates feasibility from current implementation and evidence. A public upstream source supporting a device family does not prove that this physical 46D4 board exposes a particular engine or codec, nor that RenkuOS currently implements the required kernel contract.

| Capability | Technical feasibility | Current RenkuOS state | Required missing contract / evidence |
|---|---|---|---|
| M0 platform/ownership/VT-d/DMA | Feasible; highest safety priority | Native BCS0 candidate and predecessor VT-d decode exist. Run66 reached AW2 and was blocked in NativeCachePolicy before DMA transition. | V4 exact cache failure; verified BAR resource ownership; retained PCI/display owner; DMA/IOMMU transition/restore proof; exact-PFN and cleanup/quarantine tests. |
| M1 BCS0 hardware submit | Feasible but currently blocked | BCS queue/context/BLT code and retirement structures exist. No Run66 command was published. | Cache/forcewake/MMIO gate, GGTT/PPGTT, ring/CSB, DMA sync, proven publish/retire, verified copy/fill output on CHUWI. |
| M2 full 2D | Feasible on BCS for a constrained subset | Experimental XRGB8888 fill/copy only; current request limits 512x512 rectangles and disallows overlap. | Accelerant API, clipping/format/stride handling, overlap-safe paths, allocation/lifetime, synchronization, fences, errors/recovery, wider 2D coverage. |
| M3 display/desktop composition | Feasible if app_server/accelerant ABI is integrated | A partial adapter and device hook exist; Run66 BCS0 staging excludes it. The current native render service delegates fill/copy to BCS BLT; not proven app_server composition. | Native accelerant driver registration, modesetting/scanout ownership, surface/bitmap lifecycle, present/pageflip semantics, damage and fences; real desktop workload and frame pacing evidence. |
| M4 RCS/3D | Hardware family is potentially capable; project path is incomplete | RCS context, PPGTT and staging helpers exist; no accepted RCS command submission/CSB-retirement path. | RCS-specific forcewake/register profile, context and ring lifecycle, command parser/validation, publication receipt, CSB/interrupt and retirement, reset/quarantine; physical shader/image workload. |
| M5 Mesa Iris/OpenGL | Technically feasible only after a stable winsys/kernel ABI | No RenkuOS Iris winsys or DRM-compatible kernel interface has been accepted. | BO lifecycle, VM bind/map, exec submission, sync/fences, cache coherency, query/timestamp, reset/recovery; Gallium integration/build/dependency audit and real GL context/shader tests. |
| M6 hardware media decode | Intel media-driver has ADL-N source support; target-engine presence is not yet proven | VAAPI negotiation and FFmpeg pump helpers exist, but no kernel VCS/VDBox driver. | KMD query of VCS/VDBox and fuses, firmware/HuC and power, codec-specific submission, tiled surfaces/compression and synchronization, libva/Media Kit decoder backend; real decoded output with engine attribution. |
| M7 video and desktop integration | Feasible after M3 and M6 | No qualified hardware decode-to-display pipeline | Surface import/export, zero-copy or measured copy path, decoder queue/fence integration, Media Kit add-on, presentation timing, long playback and CPU/drop-frame data. |
| M8 reliability/release | Feasible after all selected capabilities qualify | Existing pipeline is explicitly BCS0-only and outputs 9 native targets | New full-product qualification matrix/pipeline, reliability workloads, mode changes, memory pressure, cleanup, installable full stack ISO, packages/manifest/checksums and Owner hardware evidence. |

## Transferability and source constraints

- Linux i915 is the strongest Gen12 register/engine behavioral reference. Port contracts, not kernel implementation bodies; Linux GPL code must not be copied into MIT-owned files without a licensing decision.
- FreeBSD drm-kmod is predominantly Linux DRM code adapted through LinuxKPI. It informs OS abstraction design but is not independent hardware programming proof.
- WhateverGreen and Lilu are macOS boot/kext patching and compatibility frameworks. Their framebuffer/connector, property, GuC and power observations are not reusable as a Linux-style engine submission ABI. A booted macOS desktop is not proof of Intel hardware 3D or decode.
- Mesa Iris is a Gallium user-space driver. The existing RenkuOS device hook is not an Iris winsys; a compile-only Mesa build or software renderer does not satisfy OpenGL hardware acceleration.
- Intel media-driver has explicit ADL-N factory/feature registration on the pinned source. It relies on KMD-provided EU/VEBox/VDBox information and kernel/firmware integration. The family support matrix cannot be used to claim exact N150 codecs.

## Acceptance rule

No item in this table is accepted by code presence or host mocks alone. Hardware claims require the exact 46D4 device, the applicable engine, a real submitted workload, retirement/completion evidence, data/frame correctness, and safe cleanup. Run66 has no GPU submission. Current hardware-qualified capability matrix remains UNKNOWN/NOT_TESTED except that the platform was detected and the predecessor reached AW2 before the cache-policy block.
