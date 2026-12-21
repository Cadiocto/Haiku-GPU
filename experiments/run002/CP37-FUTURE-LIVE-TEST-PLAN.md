# CP37 — future combined Live qualification plan

# NOT AUTHORIZED — NOT EXECUTED — REQUIRES SEPARATE TEAM LEAD APPROVAL

**Project:** RenkuOS Intel N150 GPU Driver / RUN002  
**Target:** CHUWI MiniBook X N150, Intel 8086:46D4 / subsystem 1E50:8039  
**Purpose:** one combined, evidence-complete qualification after CP37 offline fixes and review  
**Current disposition:** PLAN ONLY. This document grants no permission to build, dispatch, boot, install, reboot, access live hardware, or submit a GPU command.

## 1. Entry conditions — all must be met before scheduling

A future run must not be proposed as ready until all of these conditions are independently confirmed:

1. CP37 source audit defects are fixed or explicitly dispositioned by Team Lead, and all required offline host regressions pass on the exact source commit.
2. If native source changes, the established serial native workflow has completed once on that exact source commit. No parallel build is permitted. The artifact has been independently inspected.
3. The final candidate is a disposable Live package only. The installed RC2 environment and its release payloads remain unchanged.
4. The v2 diagnostic producer, merger, validator and CLI pass a producer-to-CLI round-trip fixture, including terminal first-failure and uncertain-publication cases.
5. The report contract requires version 2, exact size 112 bytes, zero reserved fields, and successful semantic validation. Missing or invalid v2 means STOP, not fallback to a guessed legacy cause.
6. Owner and Team Lead have reviewed the complete candidate manifest, source/build hashes, artifact hashes, rollback evidence and stop conditions.
7. A new, explicit Team Lead authorization names the exact source SHA, artifact SHA, target, allowed action and one-run scope. Approval of this plan is not that authorization.

If any entry condition is absent, do not create or dispatch a Live workflow, do not create a bootable image, and do not touch the laptop.

## 2. Immutable build and artifact identity

The eventual evidence bundle must capture, before any device action:

- Git repository and authorized branch name.
- Exact candidate source commit SHA and parent SHA.
- Exact RenkuOS source repository and pinned commit SHA.
- Workflow file path, workflow run ID, run number, attempt number, conclusion and the source SHA actually checked out.
- Artifact name, artifact ID, byte size and SHA-256 of the downloaded archive.
- SHA-256 manifest for every artifact member and independent verification result.
- Hashes of the candidate kernel module, platform provider, report utility and all packaged accelerants.
- Confirmation that the candidate package contains only the intended candidate driver path, that the stock driver is not present as a competing owner, and that both RC2 accelerants match the approved baseline.
- Build log and artifact-inspection log retained verbatim.

The build source SHA, the workflow's checked-out SHA and the artifact's contents must agree. Any mismatch is a hard stop. A previous artifact or CP36 Run #24 artifact is not a substitute for the newly authorized candidate.

## 3. Report v2 contract and collection

The owner-provided raw report must contain the actual 112-byte v2 payload rendered by the approved report utility, not a manually reconstructed summary.

Required checks:

- v2 version is exactly 2.
- v2 size is exactly sizeof(n150_platform_status_v2), currently 112 bytes.
- Both reserved fields are zero.
- The report utility's validator accepts the complete snapshot.
- The legacy 64-byte v1 prefix and the v2 extension are identified separately.
- The candidate result version/size is validated independently.
- The v2 tuple is captured before cleanup mutates cleanupStatus and again after cleanup. The first-failure fields must remain byte-for-byte unchanged between snapshots.
- The following four fields are printed with symbolic name and raw integer value: firstFailure, failureStage, nativeStatus and cleanupStatus.
- Also capture dmaTransition, gpuSubmission, verification and outcome, along with candidate startup, teardown, submitted mask, verified mask, per-operation statuses and result values.
- Preserve the exact command output and the original report file bytes. Calculate SHA-256 before copying or redacting anything.
- A missing provider, unsupported v2 ioctl, malformed snapshot, nonzero reserved field or failed validator is a hard stop. Do not silently downgrade to a generic v1 status.

The report must distinguish these states:
- NOT_RUN: no candidate exercise ran; GPU submission NONE; verification NOT_RUN.
- BLOCKED: an attempt was blocked before publication; masks remain zero; GPU submission NONE only when non-publication is proven.
- FAILED: an attempt failed after starting; report its typed first cause and independent cleanup result.
- QUARANTINED: ownership/custody remains retained or uncertain; do not report cleanup as successful.
- GPU_UNCERTAIN: dispatch may have published; this is not GPU_NONE and not a definite submitted-mask bit.
- GPU_PUBLISHED: publication is known to have occurred but retirement/verification is pending.
- GPU_RETIRED plus VERIFY_COMPLETE: only after actual retirement and data verification.
- HARDWARE_PASSED: only when all required command, data, DMA restore, display and cleanup conditions are independently satisfied.

If no GPU command is submitted, require submitted_mask=0, verified_mask=0 and gpuSubmission=NONE. Verification must be NOT_RUN when no exercise ran, or NONE when the candidate ran but never reached verification. A zero mask alone must not be used to infer GPU_NONE where dispatch state was uncertain.

## 4. Pre-publication stop gate — absolute

There must be a strict stop immediately before the first BCS0 publication point.

Do not cross that gate if any of the following is true:

- exact source/build/artifact identity is absent or mismatched;
- platform provider is missing, incomplete or does not supply diagnosticsV2;
- v2 status version/size/reserved values are invalid;
- terminal refusal lacks a typed firstFailure/failureStage/nativeStatus tuple;
- prior EFI/DMAR/DRHD scope, device routing, display ownership or translated DMA prerequisites are unknown, contradictory, stale or not fully qualified;
- predecessor inventory, reservation, mapping, read/decode/re-read or unmapping validation fails;
- native status and cleanup status cannot be distinguished;
- resource ownership is uncertain or already quarantined;
- panel/scanout snapshot cannot be safely preserved;
- the report cannot prove no prior command was published;
- the owner or Team Lead requests stop.

At this gate, preserve the first failure and capture cleanup independently. If any prerequisite is missing, do not invoke submit, do not retry, and do not attempt a second narrow diagnostic run. A pre-submit failure is not a reason to bypass admission checks.

## 5. Safe display and RC2 fallback evidence

The combined run must collect only the minimum observations needed to determine whether the display remained safe:

- panel remains visible during the candidate's read-only preparation and any authorized operation;
- no blanking, persistent corruption, unexpected mode change or loss of display owner;
- exact initial and final display/scanout comparison result;
- whether the stock RC2 display path remains available as a fallback;
- candidate driver and both accelerants identified by SHA-256 against the approved package manifest;
- no package or binary from the candidate is written into the installed RC2 system.

A software-rendered desktop, llvmpipe output, CPU buffer test or successful boot is not evidence of GPU acceleration. No result from this plan may claim 2D/3D acceleration, Iris/Mesa integration, hardware video decode, iHD or VAAPI without separate evidence and authorization.

## 6. DMA ownership, quarantine and cleanup evidence

Capture the symbolic state transitions, without exposing physical addresses, IOVAs, page-table contents, firmware secrets or private memory data.

Required evidence includes:

- initial DMA transition state;
- whether translated ownership was acquired and by which typed provider result;
- whether the previous domain/root was retained, reserved, mapped and revalidated;
- whether a transition was NOT_STARTED, ATTEMPTED, ACTIVE, RESTORED or QUARANTINED;
- whether ownership remains retained after cleanup;
- whether any register transition was uncertain;
- whether GPU submission is NONE, PUBLISHED, UNCERTAIN or RETIRED;
- independent submitted and verified masks;
- cleanupStatus and final outcome.

Do not label DMA_RESTORED as full cleanup success by itself. Any uncertainty about register state, previous owner, mapping revocation, unmapping, resource release or command retirement must remain QUARANTINED and must prevent a success outcome.

## 7. Required operation/verification evidence

Only after a separate Team Lead authorization and the pre-publication stop gate are satisfied may the specifically authorized candidate exercise proceed.

The evidence must independently show:

- whether the copy operation was submitted;
- whether the fill operation was submitted;
- whether each operation retired;
- whether each data verification passed;
- which completion receipt was used and whether it was valid;
- whether the display/scanout remained unchanged;
- whether the DMA domain was restored;
- whether all resources were safely released.

The two operation masks must remain independent. Do not set a verified bit without proof of real command retirement and successful data verification. Do not set a definite submitted bit merely because publication was possible. Use GPU_UNCERTAIN for the ambiguous dispatch case.

## 8. Owner-provided report artifact and provenance

The owner must provide the original report file produced on the device, with no transcription:

- original report filename and exact byte size;
- SHA-256 of the original file as received;
- exact date/time and timezone of collection;
- exact source/build SHA and artifact SHA actually booted;
- exact hardware identity and PCI/subsystem IDs;
- exact boot medium identity at the level needed to bind it to the authorized artifact;
- original unedited report bytes as an attachment;
- supplementary photographs only as separate supporting evidence, never as the authoritative report;
- a statement identifying any missing lines, incomplete capture, manual intervention or collection error.

If the raw report is missing, incomplete, manually reconstructed, or cannot be bound to the exact authorized image, classify it as incomplete evidence. Do not derive a precise hardware failure from a photograph or from a prior build's expected checksum.

Do not include physical memory addresses, IOVAs, page-table contents or firmware-private information in the published diagnostics or evidence narrative.

## 9. Stop, rollback and environment protection

This is a non-installing, disposable Live-only concept. The installed RC2 environment must remain untouched throughout.

Before the authorized action, record the approved RC2 baseline hashes and confirm the candidate media is separate and removable. After the run, the owner must remove the external candidate media and return to the already-installed RC2 boot path only under the exact separate authorization.

The rollback record must confirm:

- no installed package or driver was replaced;
- no RC2 accelerant or kernel driver was changed;
- no candidate file was copied into the installed system;
- firmware/BIOS settings were not changed;
- the installed RC2 baseline hashes still match;
- the original report and logs were preserved;
- any uncertain ownership or failed cleanup is explicitly reported and is not described as safe release.

If the display is lost, the system hangs, cleanup is uncertain, the report is incomplete, or any stop condition occurs, stop the experiment. No retry is implied. The owner must report the state and wait for Team Lead review.

## 10. Approval and execution record

Required separate authorization must identify:
- exact approved source SHA;
- exact approved artifact SHA-256;
- exact target device;
- exactly one permitted combined run;
- precise operation scope and pre-publication gate;
- stop/rollback owner;
- permitted evidence collection;
- prohibited follow-on actions.

**Current status remains: NOT AUTHORIZED — NOT EXECUTED — REQUIRES SEPARATE TEAM LEAD APPROVAL.**

This document is a plan only. It does not create, build, boot, install, dispatch, or run anything. It does not authorize hardware access or any BCS0/GPU command.
