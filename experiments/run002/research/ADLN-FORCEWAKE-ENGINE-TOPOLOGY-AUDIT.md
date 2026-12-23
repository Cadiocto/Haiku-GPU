# ADL-N forcewake and engine-topology audit — Run #67

## Source revisions

- Linux v6.6 torvalds/linux ffc253263a1375a65fa6c9f62a893e9767fbebfa: intel_uncore.c blob dfefad5a5fec9e6fd1da6dd9bf9ec64905d8e958; intel_uncore.h blob f419c311a0dea4d439c615d20e1e1308b7b77df6; intel_gt_regs.h blob 2cdfb2f713d02631d4001553f2ac89b828d320ea.
- Linux v6.16 038d61fd642278bab63ee8ef722c50d10ab01e8f: intel_uncore.c blob 48a10ff801486ed539c120abbe8c9cc0bc0c4e07; intel_uncore.h blob e3958295062745a3c21ed169e21aa7caaf9dbdf7.
- Current Linux master 86d355d34e65da9a2d131bbebaa247b6b049823a.

## Engine ceiling

i915 maps ADL-N IDs to adl_p_info. Platform engine ceiling is RCS0, BCS0, VECS0, VCS0 and VCS2; DMA mask 39 and PPGTT 48. This is not a fuse/firmware/runtime proof for the target board.

## Forcewake observations

- RenkuOS NativeForcewake.cpp maps BAR pages at offsets 0xa000, 0x130000 and 0; request words at 0xa188 and 0xa278; ack reads at 0x130044 and 0x130d84. It refuses to clear an already-set request, counts a write as attempted before the posted store, polls in a bounded 50ms budget and quarantines uncertain writes/releases.
- Linux uses forcewake domains selected by register ranges, intel_uncore_forcewake_get/put, ACK handling and posting reads. Exact ADL-N mapping of the RenkuOS two request/ack pairs remains to be verified against source domain tables and the programming reference.
- Run66 ordering: translated DMA acquire, forcewake acquire, powered/exclusive BCS0 recheck, NativeCachePolicy::open, NativeGpuMmio::open. The cache rejection occurs after forcewake and before native engine aperture open; no BCS command was submitted.
- Do not infer forcewake ownership solely from a high ack bit. Do not clear another actor's request. Do not add a generic fallback sequence without a matched ADL-N source/spec basis.

## Open items

- Verify BAR0 aperture/length against the exact PCI report and ADL-N programming reference.
- Verify request/ack pairs 0xa188/0x130044 and 0xa278/0x130d84 and their domains using i915 v6.6/v6.16 intel_uncore tables plus ADL-N specification.
- Confirm actual engine fuses from twice-sampled topology under the same retained lease. Never infer live VCS from i915's platform engine ceiling.
