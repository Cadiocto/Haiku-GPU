# Open-source comparison — Run #67 research docket

Target: CHUWI MiniBook X N150, PCI 8086:46D4, subsystem 1E50:8039, rev 0.
Pinned OS: RenkuOS Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.
Branch snapshot: fix/intel-extreme-n150 at ef6120939f7bdeef95462a829ea63837489f3d3c.

## Linux i915 primary-source revisions

- Linux v6.6: torvalds/linux commit ffc253263a1375a65fa6c9f62a893e9767fbebfa (tag v6.6).
- Linux v6.16: torvalds/linux commit 038d61fd642278bab63ee8ef722c50d10ab01e8f.
- Current upstream snapshot 2026-12-23: 86d355d34e65da9a2d131bbebaa247b6b049823a.
- Audited files: drivers/gpu/drm/i915/i915_pci.c; gt/intel_mocs.c; gt/intel_gtt.c; gt/intel_gt_regs.h; gt/intel_engine_regs.h; intel_uncore.c/.h.
- i915 maps INTEL_ADLN_IDS to adl_p_info. The platform engine ceiling is RCS0, BCS0, VECS0, VCS0 and VCS2; DMA mask 39 bits and PPGTT size 48. This is a family ceiling, not fuse/runtime proof for this board.
- Gen12 MOCS index 3 is Base - Uncached: LE_1_UC | LE_TC_1_LLC, L3_1_UC. Encodings reduce to MOCS control 0x5 and L3CC 0x10.
- GEN12_GLOBAL_MOCS(i) = 0x4000 + 4*i; GEN9_LNCFCMOCS(i) = 0xb020 + 4*i; GEN12_PAT_INDEX(i) = 0x4800 + 4*i. LNCFCMOCS packs two 16-bit L3CC entries.
- PPAT values in i915 TGL setup for indices 0..7 are WB, WC, WT, UC, WB, WB, WB, WB. GEN8_PPAT encodings are WB=3, WC=1, WT=2, UC=0.
- ADL-N is dispatched through ADL-P device info and TGL cache-level mapping in the audited versions. These are driver initialization defaults, not evidence that firmware runtime values on this board match them.
- i915 initializes MOCS/L3CC within forcewake and platform-specific setup. Do not copy init writes into this driver without an owned, reviewed restore contract.

## BSD / LinuxKPI

- freebsd/drm-kmod commit a6dd136bda189c218af82fb446a7f3f7b1ae32ab (2026-12-22). The repository describes its DRM drivers as Linux drivers ported to FreeBSD using LinuxKPI. It is not a separate native FreeBSD i915 implementation.
- freebsd/freebsd-src main snapshot from R3: e7b40f6cd4185e7b8ee4d8618869b4022b97168c.
- Use this source to understand LinuxKPI/PCI/VM adaptation, not to infer different hardware cache semantics.

## macOS / WhateverXe

- b00t0x/WhateverXe main commit 6a928354b034fa6f43eafba795d0293a6d8ea37c (2026-12-14).
- b00t0x/WhateverXe-Graphics main commit 85767abfcebaa200b4fee22a1a198d08c9bdb1b0 (2026-12-01).
- Public device-selection table includes Alder Lake-N/Twin Lake IDs 46D0–46D4. The project warns that backend selection is not validation for every ID or connector.
- Public tests include Alder Lake-N 16/24 EU machines, and a separate MiniBook X N100/U300 configuration. N100 evidence is not N150/46D4 proof.
- Use for identity, connector and power clues only. macOS IOService, framebuffer, IOKit and Metal contracts are OS-specific.

## Mesa Iris

Iris is a Gallium Intel driver whose operation depends on buffer-object allocation/import, VM bind, batch submission, sync/fences, cache coherency and reset/recovery. The RenkuOS kernel/userspace interface does not yet expose an accepted Iris winsys ABI. Exact GitLab pin and line-level audit are still open; do not claim Mesa integration from library availability.

## Intel media stack

- intel/media-driver commit 23f86d14d063add894e1dba98519823424071533 (2026-12-23).
- intel/libva commit ef55beca983c7a6b0fa43ca6ae45a5a8e27a5a42 (2026-12-21).
- intel/gmmlib commit 9bb7b2c24ce5b1fce3c92c6f8de7e8cf8d8ae9a1 (2026-12-18).
- Media-driver groups ADL-N under the TGLx family and references VDBox/VEBox paths. Actual 46D4 codec/profile/bit-depth support still requires source-table and hardware-engine proof.

## Transferability rules

- i915 register formats and Gen12 behavior: conceptually transferable after matching ADL-N programming reference. i915 init routines are not permission to write.
- Linux DRM GEM/VM/exec/sync ABI: conceptually transferable, but no such ABI can be assumed present on RenkuOS.
- FreeBSD LinuxKPI: useful porting/glue evidence; its VM/DMA/PCI abstractions are OS-specific.
- WhateverXe: useful hardware-ID/display clues; macOS kernel/userspace behavior is not portable.
- Mesa and Intel media: user-space reference implementations; need reviewed RenkuOS kernel interfaces and compatible dependency builds.

## License boundary

Project-owned driver files declare SPDX MIT. Linux i915 is GPL-2.0-only/or-later. Do not copy Linux source bodies into MIT files without an explicit licensing decision. This docket records behavior/register facts and independent implementation requirements, not permission to transplant GPL implementation code.
