# Candidate 8086:46D4 submission admission

This is an experimental kernel path for subsystem 1E50:8039, revision 0,
not an option in the stock RC2 release. PCI identification by itself supplies
no power, DMA, GGTT, or execution ownership.

| Boundary | Enforced here | Not inferred |
|---|---|---|
| Device and panel | The separate Intel candidate reserves the PCI function first. The PCI/D0 gate compares raw segment-0 ECAM with the bus manager. A single RC2 primary plane, BAR2 offset, stable GGTT PTEs and actual stolen backing are rechecked. | Matching a PCI ID does not prove a panel or secure ownership. |
| Platform contract | `generic/n150_offscreen_review/candidate_46d4_profile/v1` exists and checks an independently retained kernel contract against exact BARs, ECAM, freshly parsed DMAR, and scanout. The separate lower-level boot contract is deliberately not exported in this build. | A saved diagnostic, copied N100 data, or AML write exclusion cannot prove SMM and other non-ACPICA writers are out of the picture. |
| DMA | Parent profile retains firmware/other writers first, then the native AML veto covers relevant CPU-side writes. The identity backend rechecks both live remappers. Pinned pages cannot alias BARs, RMRR, stolen or scanout. | GSTS.TES=0 is only a hardware state, not permission to change translation or release pinned buffers. |
| Power / cache | Native PCI config fence and held GT/render forcewake acknowledgements; read-only PAT and MOCS validation before BCS. | No global PAT/MOCS programming, no display re-init, no blind reset. |
| Mapping and submission | Retained GGTT window, exact zero PTEs, private PPGTT, qualified context and fenced hardware status page before ordered ELSQ stores. | An invalid-looking PTE is not a reservation. |
| Retirement | Remove external callbacks that merely restated “retired”. Real native EIR/ESR + stable empty/idle evidence, fresh CSB activation and switch-away, ordered breadcrumb, nonce, WB cache sync and the guarded data check. Recheck protected scanout once before marking retirement, then restore HWSP before PTEs. | Idle alone or a single cookie/bit does not constitute execution or correct pixels. |
| Recovery | Before any published descriptor, exact guarded rollback. After uncertain publication/retirement, retain context, pins, PTEs and parent locks rather than attempting an unqualified reset. Terminal restart remains possible. | Neither forced bus reset nor speculative page unpin is safe on this board. |

The old circular dependency between the platform's “idle/retired” answers and
the driver's own retirement observations is removed. The contract only
grants resource custody; observations come from native mappings and the job.
The platform does not perform GPU retirement or accept an ioctl to bless a report.
Candidate startup avoids packager aliasing one Intel driver over the other.

A minimal change to make a positive boot actionable is an audited lower
platform provider that actually excludes competing firmware/VT-d/GT writers
for the scoped lease, or a separately qualified kernel IOMMU ownership design
with explicit device mappings. A weak provider that just samples GSTS would
not close this gate. Changing TES globally would affect other DMA users and
is outside this experiment.

Sources: [Intel VT-d architecture](https://cdrdv2-public.intel.com/831418/vt-directed-io-spec.pdf),
[Intel UEFI/IOMMU DMA mapping](https://www.intel.com/content/dam/develop/external/us/en/documents/intel-whitepaper-using-iommu-for-dma-protection-in-uefi-820238.pdf),
[i915 ADL-N IDs](https://github.com/torvalds/linux/blob/v6.16/include/drm/intel/pciids.h),
[i915 execlists](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_execlists_submission.c),
and the pinned RenkuOS PCI, ACPICA and VM sources used by the local build.

See [the scoped takeover audit and implementation boundary](VTD-TAKEOVER.md).
