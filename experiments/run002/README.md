# RUN002: isolated RenkuOS candidates
Pinned RenkuOS/Source: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
Pinned N100 reference: `9fc9d65eaf65a80269180189d299a726644b8571`. Its
device results do not authorize any write on N150. No files here change the
checked-in RC2 driver or load anything on boot.

- `run-host-tests.sh`: no hardware, Linux mocks and arithmetic/format tests.
- `build-pinned-object.sh TOOLCHAIN_ROOT OUTPUT.o`: cross-compiles the private
  pinned allocator and fixed BCS dispatch into a relocatable kernel object.
  Not a loadable module. A platform broker must independently establish the
  full layout, pinned lifetime, context/profile, idle engine, valid aperture
  ownership, visible memory, IOMMU policy and retrace/RC2 independence.
- `app_server/quarter-turn.patch` + `Run002StageTile.h`: separate CPU
  staging optimization; same clipping/rotation and front-buffer write path.
  `pacing.patch` is optional and separate; apply it to test the timeout fix,
  never as evidence of actual panel retrace.
- `acpi/dmar-provider.patch` + `Run002DmarSnapshot.h` and `Provider.inc`:
  separate kernel-only bounded snapshot submodule, not the existing ACPI ABI
  and not DMA authorization. Copy Provider.inc as Run002DmarProvider.inc.
- `media/cpu-transfer.patch` + `Run002CpuFrame.h`: download a hardware frame
  *if one is already delivered by a configured FFmpeg decoder*. Does not select
  hardware or change Falkon. On failure it does not invent a frame.
- `rcs/build.sh`: starts from the pinned Mesa tarball
  SHA-256, compiles just the fixed test vertex and fragment shaders using the
  actual N150 PCI database entry, and checks deterministic output. Not an Iris
  driver and not an RCS hardware test.

Place additional files next to their patched translation units in a clean,
disposable RenkuOS source checkout. Run `git apply --check` before applying.
Use the x86_64 cross compiler from existing `.github/workflows/n150.yml`, with
native `configure` and separate Jam targets `app_server`, `acpi`, `ffmpeg`.
Keep the rest of the system unchanged. This branch is not an install source.

## Narrow RCS verification

After `rcs/build.sh mesa-26.3.0.tar.xz BUILD`:
```sh
python3 rcs/generate.py BUILD DRAW
python3 rcs/check_image.py BUILD/mesa-26.3.0 --header DRAW/RcsDrawGenerated.h \
  --shader-artifacts BUILD/first
```
The image is *offline only*. Device-info topology values in the compiler are
not measurements of the Chuwi; do not install or submit the generated words.

## TL01–TL04 review checkpoint

- TL01 checks all 1000 unambiguous pixel centers and allows only the two
  scene colors at the remaining 24 exact diagonal centers. The generated
  viewport has positive X/Y scale and bias of 16; the linear target never
  involves the panel's manual rotation. `stageMappedRcs` constructs both
  the resource image and its PPGTT from one DMA page array. None of these
  tests execute shaders.
- TL02 reserves tags 1–2046 before preparing a job. Resetting that bounded
  tag counter requires the retained owner's drain proof; the ticket and
  GPU breadcrumb remain monotonic. Uncertain publication has no reset path.
- TL03 validates referenced CPU plane extents before keeping a converted
  frame. Negative strides and unsupported download formats fail closed;
  ordinary software frames remain on the existing path.
- TL04: `CopyJob` is the kernel-side, single-job resource owner, with
  retryable teardown and permanent quarantine for unknown completion.
  It stages ring, HWSP, evidence and context storage alongside PPGTT,
  independently reads sequence/nonce after the platform retirement/visibility
  proof and verifies the entire copy. The native inspection-only target
  exposes a versioned probe, not an ioctl or a submit interface. It can obtain
  PCI identity and the ACPI snapshot but cannot prove live VT-d GSTS, DMA
  retention, or reserve scanout-disjoint GGTT slots. No N100 context is
  installed or claimed as valid. The fixture `tests/run002_job.cpp` uses CPU
  copying solely to model a completion in Linux; device failure paths
  assert zero releases and zero re-allocation after quarantine.

For a reproducible RenkuOS build, pin the checkout and toolchain as above,
run `bash kernel/stage-source.sh /path/to/disposable/RenkuOS-Source`, and
build the separate Jam target `n150_offscreen_review`. For FFmpeg use the
`ffmpeg` target against the pinned RenkuOS packages. The probe optionally
consumes the previously documented ACPI module. It must not be added to the
working RC2 image or interpreted as a driver installer.

## Read-only report image

The candidate probe module ABI is v3 (504 bytes). Rebuild the module,
report device and n150-report together in a fresh disposable tree. Older
readers cannot interpret v3. Archived ABI v2 reports remain historical.
The generic DMAR decoder still requires revision 1. Only the read-only
probe can also inspect the restricted revision 2 layout in ProbeDmar.h.
Snapshot status, table format and decode failure stage are reported
separately. No fallback DMA mapping or submission is available. Build the kernel targets together (`n150_offscreen_review`,
`<driver>n150_run002`) and `n150-report`. Preserve the source revision
and use the previous ACPI snapshot patch and provider headers. The
root-only device has read/open/close hooks; neither ioctl nor write can
submit anything. The user reader rejects incompatible reports.

The probe validates the exact PCI board, DMAR scope, DRHD pages and stable
VT-d version/status observations with **read-only, uncached mappings**. The
active display check uses the RC2 plane predicate and boot mapping; it
does not claim full GGTT protection. There is no live DMA/engine owner,
BCS register access, IOMMU setting change or context submission.

To stage the separate image in a disposable RenkuOS checkout, use
`kernel/stage-source.sh`, apply the ACPI snapshot patch and copy its two
headers, and then use `kernel/stage-image.sh`. With the pinned local
toolchain, invoke `jam -q -j4 @minimum-anyboot` as a separate command.
The image includes unchanged RC2 sources and boots independently. Use
`kernel/extract-anyboot-test.sh` with the native host bfs_shell to compare
the packaged files and retrieve the actual Desktop report from a stopped VM,
then run `kernel/verify-qemu-report.py` on that disposable disk (v2 is rejected).
The UserBootscript produces `~/Desktop/RENKU-N150-RUN002.txt`. If needed
in the test image, run `n150-report > ~/Desktop/RENKU-N150-RUN002.txt`
and append `capture=complete` only if the command succeeded. Use
`kernel/classify-report.py` to summarize a physical v3 report. No installation,
writes to installed RenkuOS, or permission to submit GPU commands.

## Media and desktop follow-up

Rebuild the compositor with `quarter-turn.patch`, `Run002StageTile.h`,
`pacing.patch`, `frame-metrics.patch`, then `timer-phase.patch` and `Run002FrameClock.h`. The new
RUN002 line in app_server's log measures compositor work vs wait aggregated
over 120 wake batches. A CPU budget overrun is not a measured dropped frame.
The timer keeps its nominal phase on ordinary wake jitter and re-anchors
after a substantial delay. This is a separate app_server build; not v3.

`media/build-capabilities.sh SDK FFmpegPackages OUTPUT` builds a decoder
catalogue reader against RenkuOS FFmpeg 6.1.5-2. It enumerates the available
device types and VA-API surface methods for H.264, HEVC, VP9 and AV1, and
opens no devices. The pinned **stock** libavutil.so.58 returns
AV_HWDEVICE_TYPE_NONE directly from av_hwdevice_iterate_types; the
existing copyback path does not create an Intel decode backend. These are
static facts about that package, not acceleration measurements.


The experimental DMA allocator requires separate host physical and
device-I/O exclusion lists and bounds. It enumerates and checks all
pinned host pages before calling the native owner mapper, then checks
every returned device address before writing PTE images. The platform
still has to provide those complete exclusions and hold the domain;
identity observations from Probe v3 are not authorization.

For the separate Media Kit candidate, apply `media/frame-publication.patch`
after `media/cpu-transfer.patch`. On Linux,
`bash media/test-frame-publication.sh /path/to/pinned/RenkuOS-Source`
replays mocked codec/filter failures through the actual patched methods.
Neither patch enables a hardware decoder, and neither is in Probe v3.

## Physical v3 and unified Lab Live

The physical v3 review confirmed the bounded DMAR revision-2 parser,
both VT-d samples with TES clear in that diagnostic boot, and the same
RC2 boot layout and active plane. The source was a photograph, not a
fresh IOMMU lease or raw report. The physical result was blocker 6.
Do not infer what the next boot will do from this observation.

New native experimental components:
- `IdentityDmaOwner` builds an epoch-bound identity mapping policy from
  complete host backing, MMIO, stolen memory and RMRR supplied by the
  device and address-space owner. A fresh, contradictory VT-d result
  invalidates the epoch. CopyJob links this validation to publish and
  retirement. Neither a PCI identity, a report, nor RenkuOS's cooperative
  PCI legacy reservation can attach the unchanged RC2 as a proven owner.
- `GgttReservation` validates seven private slots against scanout and
  forbidden spans, saves exact words, verifies stores, restores only its
  own mutation, and requires synchronous invalidation. An uncertain
  restore keeps the pinned job. The native PCI/PM/GGTT owner must hold
  the hardware lock and implement the qualified MMIO/TLB provider.
- The v4 probe sizes a **read-only** Gen12 GGTT window from BAR0 and GGC.
  Under a complete transient TES-off observation, it samples the exact
  2250 pages for RC2 twice and reports just summary counts or a reason
  for refusal. This is not a reservation or proof of protected ranges.
- RCS gets a separate native pinned PPGTT and test triangle staging path.
  An ordered private post-sync receipt binds the sequence and nonce to
  the pixel verifier, with independent retirement and cache visibility
  required first. The context and actual 46D4 execution remain unqualified.
- Media Kit can try VA-API only with an explicitly configured
  `RENKU_N150_VAAPI_DEVICE`, a compiled libavutil backend and a compatible
  decoder config. The existing copyback then validates returned planes.
  The stock FFmpeg in the Lab has no compiled VAAPI device backend.
  This changes neither Falkon nor QtWebEngine's own decode path.

For the unified Lab, stage source and ACPI provider as above, run
`kernel/stage-image.sh`, then `kernel/stage-live.sh` (requires host FFmpeg
with the four fixture encoders). Build `@minimum-anyboot`. The external
runtime dependencies are the pinned RenkuOS/HaikuPorts packages already
used by the native stack. It includes a test app_server, Mesa software
renderer, MediaPlayer, patched FFmpeg, GL pixels test, decoder catalogue,
and a software Media Kit smoke test for four synthetic streams. On its
separate boot volume it writes one Desktop report, appends the software
test outcomes and syncs. There is no operation to dispatch or publish a
hardware command from this Live. Preserve and compare all three RC2
binaries before any test; do not install the Lab on the user's system.

Programming references: [Intel Xe-LP Copy Engine PRM](https://cdrdv2-public.intel.com/705824/intel-gfx-prm-osrc-tgl-vol-10-copy-engine.pdf),
[Linux v6.6 i915 GGTT](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_ggtt.c)
and [Gen12 command definitions](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_gpu_commands.h).
These establish format constraints, not evidence that the hardware ran.

## Native v5 development profile

The alternative display add-on is built with `owner/stage-display-candidate.sh`
in the disposable pinned Source tree and the separate Jam target
`intel_extreme_n150_candidate`. It is not packed into the normal Live and
must not be installed alongside Intel Extreme RC2. It uses the same fixed
panel path, takes a cooperating PCI reservation when binding the resident
kernel owner, and revokes its display token before the last panel clone
goes away. A lost display during render retains the reference/reservation.
This is software co-ownership only, **not** an ACPI/SMM power or IOMMU lease.

The native core now has bounded UC GGTT/BCS0 mappings, a posting-read TLB
invalidate, ordered exact ELSQ writes, and a distinct GT/render forcewake
lease with no speculative clears on uncertainty. These require an actual
qualified native owner before even mapping writable registers. The BCS
stage connects the seven pinned pages, context and GGTT transaction under
that owner. The controller also requires a real engine startup/detach
provider; HWSP detachment precedes GGTT revocation. A fresh CPU-visible
CSB activation and matching switch-away on the pinned HWSP are necessary
alongside current lease, full output, breadcrumb and external retirement
checks. CPU cache maintenance is per-owned WB page, separate from device
coherency/flush. There is no warm reset/GuC bypass or armed public submission.

The v5 report adds a native VM pin exercise (two independent kernel areas,
four pages; map and re-read addresses without revealing them) and the
presence/state of the resident display gate. The temporary root-only
`/dev/misc/n150_buffer_lab` actually uses native B_FULL_LOCK pages and
per-open generation handles. On Lab boot its smoke tests validate write,
read, close/free, zero-init, bounds and cross-open rejection. No MMIO or
GPU mapping is exposed from this node; it is not a DRI/Iris render node.

The separate follow-on qualification objects also include a reversible
idle-execlists HWSP/CSB binding helper (no reset, IRQ or mode writes) and
a multi-PD/PT Gen12 PPGTT builder. Neither is included in the already
boot-tested v5 hotfix artifact or reachable through the Lab device.
The FFmpeg follow-on pump preserves the packet when the decoder reports
EAGAIN, drains once per end-of-stream, and bounds a no-progress decoder.
For FFmpeg-header-matched mock replay use `media/test-video-pump.sh`.
See [per-direction qualification](QUALIFICATION.md) for what is built,
what runs in Lab, and what remains unavailable on physical Chuwi.

### Exclusive experimental candidate, not an installed upgrade
The default Live manifest is still stock RC2. Build the disposable candidate
separately using the ACPI snapshot patch and staging files above, then
`owner/stage-display-candidate.sh`, `pci/stage-pci-lease.sh`, and
`owner/select-candidate-live.sh` (invoke with bash and the pinned disposable
checkout). The last step replaces exactly one Intel kernel driver in the
minimum manifest and preserves both release accelerants. Recheck that the
actual package contains no stock Intel kernel driver plus candidate together
before any distribution. The validated RC2 release ISO remains outside this
flow. No candidate ISO from checkpoints 17–18 has been booted or delivered.

Native render admission requires a single matching MCFG segment-0 ECAM
and PCI configuration view, live D0/PCI exclusion, stolen scanout backing,
and a separate platform VT-d lease. A VT-d status snapshot is not the latter.
RCS now builds a fixed, private Gen12 render context/ring after an explicit
46D4 topology/RPCS/restore qualification, not by accepting a different PCI
ID in the N100 implementation. Neither RCS nor BCS can be enabled by a
user setting or by the presence of these compiled objects.

### Candidate kernel exercise and VT-d boundaries
Before the candidate-only Live selector, apply `acpi/stage-vtd-aml.sh`
after staging the baseline DMAR/MCFG provider. This interlocks the two ACPICA
memory-write paths, ACPI config paths and managed sleep, in the experimental
ACPI build only. A fence covers ACPI writes to the actual DRHD, BAR and ECAM
ranges; a separate trusted firmware/platform hold is still mandatory. No
VT-d command registers, IOMMU enable/disable, PAT, display or GT reset are
written by this fence. Authority ordering: display/PCI → firmware → AML →
readonly DRHD → forcewake → BCS/GGTT; on teardown unwind after retirement.
Do not declare firmware safe because firmware measurements showed TES=0.

The exact candidate's successful display open calls the resident kernel
exercise once. With a trusted kernel profile, it submits bounded fixed copy
and direct fill operations, verifies the entire pixel ranges and certificates,
and distinguishes cleanup/quarantine from a passing hardware operation. With
no positive module profile installed (the current build), it does not start
DMA. The report ioctl snapshots a ledger; it never begins a job. New bits are
not part of the already verified v5 Live ISO.

Primary register references: [Intel Alder Lake datasheet, VT-d](https://cdrdv2-public.intel.com/655258/655258-011.pdf#page=33),
[Linux v6.6 i915 engine registers](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_engine_regs.h)
and [execlists initialization and CSB](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_execlists_submission.c).

ADL-N upstream classification is not inferred from the N100 reference:
[Linux v6.16 PCI IDs](https://github.com/torvalds/linux/blob/v6.16/include/drm/intel/pciids.h)
lists 46D4 under ADL-N and [its i915 table](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/i915_pci.c)
uses the ADL-P Gen12 engine policy for that group. The candidate independently
samples the actual N150 cache tables rather than programming Linux defaults:
[i915 PAT](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_gtt.c)
and [i915 MOCS](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_mocs.c).

For the separately linked media components see
`media/ffmpeg-native/README.md`. These libraries must not replace the stock
Media Kit stack, and they cannot decode in hardware without the native
context/VM/fence/media KMD and a port of the iHD backend.
