# RUN002: integrated-graphics-only VT-d takeover

The exact rev-2 DMAR decoder in `N150DmarProfile.h` requires a single
segment-0 endpoint 00:02.0 in the first DRHD, INCLUDE_PCI_ALL with IOAPIC/HPET
scopes in the second, and a single GPU RMRR. The result is a routing inventory,
not native ownership. Chuwi v3 saw GSTS=0x40000000 on both units once; it did
not capture their quiesced register state or rule out firmware activity.
Keep the identity path closed in the current Live.

| Phase / actor | Ownership actually established / missing |
|---|---|
| UEFI and GOP before CPU handoff | Firmware owns boot-time configuration, including possible VT-d setup. [UEFI ExitBootServices](https://uefi.org/specs/UEFI/2.10/07_Services_Boot_Services.html#efi-boot-services-exitbootservices) ends boot services, not runtime services or platform management execution. Pinned RenkuOS `src/system/boot/platform/efi/arch/x86_64/arch_start.cpp:109–149` retries the map key and enters the kernel, with no IGD-specific VT-d/GT ownership transfer. |
| RenkuOS kernel and drivers | No Intel IOMMU bus manager or kernel device DMA-domain API was found in the pinned `src/system/kernel` and `src/add-ons/kernel/bus_managers`. VM `B_FULL_LOCK` and `get_memory_map` retain CPU RAM and return physical addresses, not a requester-specific DMA map. The experimental PCI manager owns managed configuration/D0 and prevents a second Intel driver; the ACPICA fence covers known OS-side AML/GAS/config/PM writers. Neither stops SMM nor proves exclusive access from other privileged code. |
| Candidate owner before submission | `CandidateVendorProfile.cpp::qualified` loads the lower contract; without it, no vendor callbacks are returned. `NativeVtdOwner::hold` requires that provider and the AML fence; `NativeIdentityBackend.cpp` uses protected resources and live remapper reads. `NativeForcewake.cpp` establishes GT/render wake separately and `NativeCachePolicy.cpp` validates live PAT/MOCS. Forcewake does not give the requester a private DMA domain. |
| Engine running or uncertain | GPU can autonomously fetch GGTT, ring, context and PPGTT and post data. Neither closing the handle nor revoking software admission proves those reads and writes stopped. Require actual CSB switch-away, idle/empty queue, no fault, ordered completion and cache visibility; restore HWSP and GGTT, then revoke DMA and release pages. Quarantine on uncertain completion. |

[VT-d architecture](https://cdrdv2-public.intel.com/831418/vt-directed-io-spec.pdf)
distinguishes second-level host physical address width (validated against
platform and remapper capabilities), IOVA/AGAW, and Intel graphics virtual
addresses (GGTT/PPGTT). The 39-bit test aperture is not 48-bit PPGTT
qualification and does not widen device DMA. [Linux intel IOMMU](https://github.com/torvalds/linux/blob/v6.16/drivers/iommu/intel/iommu.c)
owns DMA domains and handles device-scoped reserved regions; [i915 GGTT](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/gt/intel_ggtt.c)
consumes DMA-addressed scatterlists, not assumed CPU physical addresses.
[OpenIndiana ADL-N matrix](https://github.com/Cadiocto/WhateverXe-MiniBook-X-N150/blob/a40a4ea9d5807eb0521639d48c67463cc0d875b2/gpu-n150/docs/ADLN_PORTING_MATRIX.md)
supports separate limits and a runtime fuse census for media; it does not
qualify the RenkuOS kernel or give permission to enable engines.

A prospective qualified takeover touches only the explicit IGD DRHD, not the
INCLUDE_PCI_ALL unit. Before any store: prove that only 00:02.0 routes through
it; establish documented authority to replace root/context and preserve the
effective GPU RMRR, boot scanout, and any firmware-dependent mappings; prove
live legacy capabilities and cache coherence/mode. Preserve exact original
state with a quiescence policy across the handoff. A retained VT-d context
should map only verified resources, including the original display/firmware
ranges where needed, plus owned BCS pins. It needs real context-cache/IOTLB
invalidation and write drain before any page can be freed. A per-device domain
limits DMA by that requester; it cannot protect an MMIO/GT takeover against
arbitrary privileged firmware writes. Linux assumes a supported/trusted
platform and does not infer a firmware lease from GSTS or a PCI ID.

`VtdSecondLevel.h` now builds a detached legacy VT-d second-level image for
that alternative: 39-bit IOVA, explicit 4 KiB RO/RW leaves, independently
bounded host PA, no present holes, no PA aliases or table-as-payload mappings.
It does not acquire or install a context and is never called by the identity
path. The missing kernel boundary is the device-scoped boot transfer and
activation/restore/invalidation owner to replace the absent provider checked
by `CandidateVendorProfile.cpp::qualified`. To change the decision, implement
that owner and verify effective preserved mappings, remapper state and
firmware/GT cooperation without any writes to the other DRHD. QEMU can then
check an emulated VT-d invalidation/rollback path, but only real Chuwi can
qualify takeover with scanout preserved. Another v2–v5 snapshot cannot.

Checkpoint 25 packages the second-level image in real native pinned pages,
and emits a detached legacy root with exactly one context entry for requester
00:02.0. It has no operation to publish the root. Reject host-page aliases,
including root/context backing accidentally selected as DMA payload. A
failed pre-installation discard retains the area. Native compilation and
a mock VM checked allocation, image bytes, all five partial map failures
and deferred discard; no remapper walked these tables. The boot-owner gap
and qualification criteria above remain unchanged.
