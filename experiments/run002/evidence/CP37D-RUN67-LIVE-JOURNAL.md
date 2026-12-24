# CP37-D Run #67 — live execution journal

Repository: Cadiocto/Haiku-GPU  
Branch: fix/intel-extreme-n150  
Start HEAD: ef6120939f7bdeef95462a829ea63837489f3d3c  
Pinned RenkuOS: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d  
Start timestamp UTC: 2026-12-23T21:24:00Z  
Status: Run66 cache-policy diagnosis and primary-source research  
Code changes: NONE at journal opening  
Tests/builds: none in Run67 at opening checkpoint  
Physical hardware: not authorized; Run66 is latest owner-run.

## Event 0001 — state reconciliation

- Branch history and Actions were re-fetched. HEAD ef6120939f7bdeef95462a829ea63837489f3d3c; parent 4c064aea9c1c634046da784999d6f9655dc2b61b. No newer commit.
- Run66 ID 51437411454, source 4c064aea9c1c634046da784999d6f9655dc2b61b, concluded SUCCESS, stages 0–6. ISO artifact 17705554328, 323813376-byte ISO SHA-256 38a8bd0389d5ac4619e3f7b713fdca40e1a58f2a6d2123e1fd790afabe70491b. Evidence artifact 17708035376, ZIP SHA-256 1b99c3c6b56639e95206a8b69e13f3052f1d6fb315087ea95abf2b9e6514c28a.
- Run66 physical photo transcription: phase armed; prior_aw=2; selected_aw=2; format_known=1; first_failure MEMORY_POLICY_REJECTED; stage acquire_policy; native -2147483633 (B_NOT_ALLOWED); cleanup 0; candidate BLOCKED; DMA NOT_STARTED; GPU submission NONE; verification NONE.
- The report shows the route, display and device owner paths succeeded and entered exercise; no GPU command was submitted.

## Event 0002 — exact source trace

- CandidateBootExercise.cpp::launch() creates CandidateEngineOwner and calls start().
- CandidateEngineOwner.cpp::start() delegates to NativeCopySession::start().
- NativeCopySession.cpp lines64–74: NativeForcewake acquire succeeds, powered/exclusive-BCS0 is checked, then NativeCachePolicy::open() is called; on non-B_OK it calls fail(ACQUIRE_POLICY, MEMORY_POLICY_REJECTED, cache). NativeGpuMmio::open() is only called after cache success.
- CandidateBootExercise.cpp maps JobStatus::Blocked/StageFailed to the same MEMORY_POLICY_REJECTED/B_NOT_ALLOWED summary, so that later mapping cannot identify the original cache subreason.
- NativeCachePolicy.cpp lines11–30 has distinct rejection branches: session already open; invalid epoch/owner/BAR; VM page descriptor conflict/owner loss at offset0x4000 or 0xb000; map_physical_memory failure with returned status; live() refusal.
- live() lines31–47 checks epoch/owner/views, samples MOCS3, PAT0..3 and L3CC twice, chooses a shared valid PAT index and rechecks owner. It returns bool only, so the public status loses the predicate.
- The actual first failing inner branch was NOT present in Run66 report. No claim is made about which predicate failed.

## Event 0003 — pinned RenkuOS VM semantics

- Pinned source vm_page.cpp defines vm_lookup_page(page_num_t) at line3149. It returns NULL if PFN is before sPhysicalPageOffset or outside sNumPages; otherwise returns the page-descriptor array slot.
- vm_types.h defines PAGE_STATE_ACTIVE/INACTIVE/MODIFIED/CACHED/FREE/CLEAR/WIRED/UNUSED.
- vm.cpp::vm_map_physical_memory() line2277 creates a VM device cache, maps the area, calls arch_vm_set_memory_type with the requested memory type, and maps the pages. B_UNCACHED_MEMORY is a real cache-type request; the function may return errors before mapping. Thus a NULL vm_lookup_page result is not by itself a proof of RAM conflict or safety outside the managed descriptor range.
- No guard or acceptance policy changed in this checkpoint.

## Event 0004 — primary source pins

- Linux v6.6: ffc253263a1375a65fa6c9f62a893e9767fbebfa.
- Linux v6.16: 038d61fd642278bab63ee8ef722c50d10ab01e8f.
- Current Linux: 86d355d34e65da9a2d131bbebaa247b6b049823a.
- FreeBSD drm-kmod: a6dd136bda189c218af82fb446a7f3f7b1ae32ab.
- WhateverXe: 6a928354b034fa6f43eafba795d0293a6d8ea37c.
- WhateverXe-Graphics: 85767abfcebaa200b4fee22a1a198d08c9bdb1b0.
- Intel media-driver: 23f86d14d063add894e1dba98519823424071533.
- Intel libva: ef55beca983c7a6b0fa43ca6ae45a5a8e27a5a42.
- Intel gmmlib: 9bb7b2c24ce5b1fce3c92c6f8de7e8cf8d8ae9a1.
- Mesa exact pin still OPEN.
- MOCS3=0x5 and L3CC entry3=0x10 are consistent with i915 Gen12 Base-Uncached entry3; TGL PPAT indices0..7 are 3,1,2,0,3,3,3,3. Those are driver initialization references, not Run66 raw hardware state. No writes or relaxed checks are authorized.
- Required details are in experiments/run002/research/*.md.

## Next action

Add stable cache-policy subreason instrumentation and a read-only V4 report extension. Keep public v1/v2/v3 layouts stable. Implement a host mock that exercises actual open/live path, including VM page descriptor conflicts, both mapping failures, null views, owner loss, double-sample mismatch, every fixed-policy value and cleanup failure. No runtime policy change. Then run local host checks, full suite and one serialized GitHub pipeline.


## Run68 checkpoint — 2026-12-24

- Base branch head: 87f37e381d7c35be48797d8ce6791208ac68648d; Run #67 Actions 51447471465 SUCCESS. Run67 contained no effective NativeCachePolicy correction.
- Authored V4 cache-policy evidence and production-path hooks, V4 report module/ioctl/CLI, host mock that compiles production NativeCachePolicy.cpp, report fixtures/validators, and BCS0/full staging and strict UBSan test registrations.
- V1/V2/V3 are frozen (64/112/128 bytes); V4 is 248 bytes due embedded 8-byte-aligned V3 plus two reserved words. No register writes or acceptance changes.
- Exact Run66 inner refusal remains UNKNOWN until new V4 diagnostic is collected by Project Owner. DMA not started and no GPU submit in Run66.
- All R3 package SHA256 entries checked. Local git clone/complete host tests unavailable because GitHub DNS/network unreachable; no local pass is claimed. No Actions #68, ISO, target build or physical test yet.
- Source research updated: WhateverGreen 17a78749cde13c9fbb4151a6b217266f8c14a478; Lilu 05001c3997eb2d7f342ebf006068702732710e37; Mesa dated mirror snapshot 874418e5f76675444b6d3c9ef3fce68019c8a9fb; pinned Intel media-driver shows 46D4 ADL-N registration and KMD dependency for actual VDBOX/VEBOX engine counts.
- Next: commit source/test/staging/journal checkpoint, run one serialized Actions pipeline, inspect failures, and prepare Owner-only V4 hardware diagnostic after offline pass.
