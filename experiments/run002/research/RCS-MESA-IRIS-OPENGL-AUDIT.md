# RCS / Mesa Iris / OpenGL audit — Run #67

## Existing RenkuOS code inventory

- RcsStage.cpp stages bounded scene/page data and a private PPGTT map. stageRcsProof() modifies a generated batch tail to write nonce/sequence receipts and checkRcsProof() requires independently established retirement and CPU visibility. It does not publish an RCS command itself.
- RcsContext.cpp creates a fixed context image and workaround state, requiring profile booleans including rcs0Primary, restoreWaQualified, auxInvalidateQualified and rpcsQualified. Those booleans are not physical submission proof.
- PinnedRcsMemory.cpp stages owned pages, context and GGTT PTEs; its header explicitly says no RCS publication path until actual render context, CSB and retirement qualify.
- NativeRcsGgtt.cpp installs a bounded RCS GGTT mapping; it is not render submission.
- NativeRenderDriver.cpp handles alloc/read/write and only accepts N150_RENDER_FILL and N150_RENDER_COPY.
- NativeRenderService.cpp turns those requests into BltRequest and calls CandidateEngineOwner::prepareBlt/submit/poll. That is BCS/BLT, not RCS. The device name n150_render is misleading as a product capability claim.
- No accepted Iris winsys ABI or real GL hardware proof exists.

## Mesa Iris requirements

Iris needs a kernel/winsys contract for BO allocation/import, VM bind, command submission, synchronization/fences, cache/coherency, completion/retirement, reset/recovery and query/timestamp. RenkuOS cannot assume the i915 DRM ioctl ABI. Exact Mesa GitLab revision and line-level audit remain open and must be completed before integration.

## Acceptance

No real RCS submission, shader, texture or image validation; no Iris context; no Mesa hardware backend proof; no GL version/extensions conformance. CPU renderer/llvmpipe is not 3D acceleration.


## Run68 pinned Iris source snapshot and RenkuOS ABI gap

- Mesa snapshot: `repo.or.cz/mesa.git@874418e5f76675444b6d3c9ef3fce68019c8a9fb`, mirror committer timestamp 2026-12-23. This remains a reproducible mirror snapshot until official GitLab branch SHA is re-read.
- Review path: `iris_screen.c` (device discovery/caps), `iris_bufmgr.c` (BO lifecycle), `iris_batch.c` (batch/exec path), KMD backend, query/fence/sync and Gallium state tracker.
- RenkuOS `/dev/misc/n150_render` is a small internal QUERY/ALLOC/READ/WRITE/FILL/COPY surface; FILL/COPY delegates to BCS BLT. It is not a GEM/execbuffer backend, VM bind, explicit synchronization API, query/timestamp, or RCS submission service. No direct Iris integration is possible by loader configuration alone.
- A real port requires an explicit RenkuOS kernel/user contract for BOs, private GPU address spaces, execution contexts, RCS/BCS submit, fences/retirement, reset and capability negotiation. No GL hardware backend can be advertised until Iris uses that contract and a physical shader workload is retired and image-checked.
