# ADL-N MOCS / PAT / PPAT audit — Run #67

## Run66 evidence and limit

Run66 returns MEMORY_POLICY_REJECTED, native B_NOT_ALLOWED, stage acquire_policy; prior and selected VT-d AW=2. DMA transition NOT_STARTED, GPU submission NONE, cleanup 0. No cache-register values or cache subreason were present in the photo report. The exact branch is unknown.

## Linux i915 source pins

- v6.6 torvalds/linux ffc253263a1375a65fa6c9f62a893e9767fbebfa:
  - gt/intel_mocs.c blob 2c014407225ccbf43ef8406bbf2c205d5ef8e1fd
  - gt/intel_gt_regs.h blob 2cdfb2f713d02631d4001553f2ac89b828d320ea
  - gt/intel_gtt.c blob 13944a14ea2d1b1d7a6082889c92c34addab3031
  - gt/intel_gtt.h blob 4d6296cdbcfdd6c153ede420b52218fcfad5d00b
- v6.16 torvalds/linux 038d61fd642278bab63ee8ef722c50d10ab01e8f:
  - intel_mocs.c blob 5dd8121f4b153c617ca8d47a3d42b7b94ec0e171
  - intel_gtt.c blob afbc5c76930892fbc988766ca4ea8e164bd6e978

## Register facts and Run66 sample mapping

- GEN12_GLOBAL_MOCS(i) = BAR+0x4000+4*i. Run66 p[3] reads MOCS3 at BAR+0x400c.
- GEN12_PAT_INDEX(i) = BAR+0x4800+4*i. Run66 p[0x800/4..0x80c/4] reads PPAT entries0..3 at BAR+0x4800..0x480c.
- GEN9_LNCFCMOCS(i) = BAR+0xb020+4*i. Run66 reads BAR+0xb024, which packs L3CC entries2 and3.
- Linux GEN11_MOCS_ENTRIES index3 is Base - Uncached. LE_1_UC | LE_TC_1_LLC encodes to 0x5; L3_1_UC encodes to 0x10. Current Run66 predicate MOCS3=5 and L3 upper16=0x10 agrees with that Gen12 entry3.
- TGL private PPAT init sets indices0..7 to 3,1,2,0,3,3,3,3. Values mean WB, WC, WT, UC, then WB. Run66 fixedPolicy expects PAT0=3 and selects an index1..3 containing zero (UC), preferring 3.
- i915 maps ADL-N IDs to adl_p_info with TGL cachelevel mapping in audited revisions.

## Critical limitation

Those are Linux driver initialization values, not Run66 raw board values. Linux programs MOCS/L3CC as part of driver-controlled init and uses forcewake. RenkuOS currently only samples read-only. Do not program registers or broaden acceptable values from this comparison alone. Only a new bounded diagnostic can identify the live branch and the relevant observed value.

## Current RenkuOS implementation

- NativeCachePolicy.cpp blob f49672d69afecbed52042efec4c0990d8955ae72. open() lines11–30 validates session/epoch/owner/BAR, checks VM descriptor states at BAR+0x4000 and BAR+0xb000, creates read-only UC mappings, then calls live().
- live() lines31–47 validates epoch/owner/views, double reads MOCS3, PAT0..3 and LNCFCMOCS index1, selects a PAT, then validates the fixed tuple and owner again. No failure subreason is presently recorded.
- NativeCachePolicy.h blob c45a4c6545865bf3a2daf479ee2dfad6b047907c; fixed tuple lines7–27.
- NativeCopySession.cpp blob 654c40dd041f6b81fbe002fd92a1d83217de9ee7; lines64–74 shows forcewake succeeds before cache open and NativeGpuMmio::open is after it.

## Next step

Add a versioned diagnostic channel that distinguishes every guard/mapping/read/value/owner branch without changing the acceptance predicate. Add tests against the actual open/live control flow with fake VM descriptor, map/unmap and owner callbacks; preserve first cause and report cleanup separately. Only the exact Run67 diagnostic can identify which live branch failed.
