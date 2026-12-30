# Inactive RCS image and CPU staging lifecycle

The isolated RCS fixture builds a single fixed triangle. The caller must hold
exclusive ownership of all 33 pinned pages through staging and arm. It must
serialize access and supply the qualified context profile and GGTT lease.
The minimal BCS0 route does not use this path.

| Step | Evidence checked |
| --- | --- |
| Stage | Private PPGTT and fixed resources on 16 disjoint pages. Only the target and receipt leaves are writable. |
| Stage context | Ring and context on 17 further pages, a qualified profile, synchronization and a live GGTT lease. |
| Arm | Compare every active and scratch entry, the fixed batch including its two post-sync writes, state, shaders, vertices, pristine output, receipt, ring, context and workarounds. Recheck ownership before returning the view. |
| Retire | Require independently supplied switched-away idle and ordered GPU writeback evidence, CPU visibility, the current sequence and nonce with complements, and the pixel oracle. Sync all 16 private pages. A change to any of the 14 fixed pages or a nonzero word beyond the first two receipt qwords quarantines the allocation. |
| Clear | Before arm or after known retirement, revoke GGTT before dropping DMA ownership and deleting the area. An uncertain published job stays pinned. |

A verified inactive image does not establish hardware qualification. The owner
still owes real RCS publication, completion evidence, timeout and recovery.
The host fixture writes synthetic pixels and receipts. Its negative cases
include a changed word in each page, stale receipts and unexpected writes.
The test isolates each mutation after arm in a child process. Even a fresh
receipt and correct pixels cannot release a changed tree, scratch page,
shader or state. The saved hardware context is outside this comparison.
A failed arm clears its output view. The fixed-page check currently admits
no changes to PTE bits. Any hardware-updated bits need device-specific
evidence before this isolated fixture can be used on hardware.

## BufferLab CPU views

An open owns its handles and the opening team owns the control operations.
A successful `N150_LAB_CPU_MAP` returns a read-only view. Pass the same
`n150_buffer_cpu_map` back to `N150_LAB_CPU_UNMAP` to revoke the view and
retain the BO contents. A repeated map of a live view shares that view.
Free and close revoke any remaining views. The v1 query still returns 1.
A client on an older driver must handle an unsupported unmap operation.

For an immutable CPU handoff, submit the successful map reply in
`n150_buffer_cpu_lease` with a zero serial to `N150_LAB_CPU_PUBLISH`.
Publish and write use the same per-open mutex. A successful publish seals
the existing read-only view and issues a new serial for that BO. Even a
failed copyout consumes its serial. While sealed, write, free, map and unmap
return busy. After the last reader stops, submit the full reply to
`N150_LAB_CPU_RELEASE`. Revocation must succeed before writes resume.
Retry a failed release with the original reply. The last close revokes
outstanding views, so the owner keeps an open descriptor through all reads.
These operations synchronize CPU access only.

The host suite compiles the real driver hooks and client against simulated
OS services. It checks duplicate descriptors, last close, independent opens,
cross-team rejection and stale release after reusing both area ID and
address. The fixed layouts are 4128 bytes for control, 40 for CPU map and
48 for the lease. The isolated native build also checks field offsets.
BufferLab currently supplies CPU storage only. The native and i915 routes
still need a common BO → bind → exec → sync → retire test and a qualified
RCS owner before Iris can use either route.

From the repository root, run `bash tests/run002-buffer-lab/check.sh` for
the driver hooks or `bash experiments/run002/run-host-tests.sh` for the
host suite including the pinned RCS tests. Neither test submits GPU work.

## Desktop OpenGL reference on a Linux host

Run `bash test-egl-reference.sh EGL-Registry OpenGL-Registry` with local
clones of [EGL-Registry](https://github.com/KhronosGroup/EGL-Registry)
and [OpenGL-Registry](https://github.com/KhronosGroup/OpenGL-Registry).
The script exports the required headers at the commits recorded in the
script and uses the installed Mesa llvmpipe with EGL surfaceless pbuffers.
It does not build or load a Haiku module.

The reference checks the uploaded 48 bytes of vertices against the RCS
staging function, draws with a GLSL 330 vertex and fragment program, then waits
on GLsync before mapping either pixel pack buffer for reuse. Every BGRA
word is checked against an independent triangle edge test. On diagonal
centers either triangle color or the untouched clear color is allowed.
A GL fence supplies no proof of completion for a native RCS job. In this
test the native status must remain Pending for every frame.

## TL11 ring and readback

Arm synchronizes and compares the global image again after the private VM
sync. At retirement the CPU refreshes and checks the immutable GGTT ring
including the batch address and all unused words. The saved context and
status pages have legitimate writers and are excluded from this immutable
comparison. A discrepancy retains the entire allocation and both leases.
No function here publishes an RCS descriptor.

The independent software EGL reference packs a 32×32 BGRA rectangle into
alternating buffers with 4800-byte stride, one guard row on either side
and 73 pixels of left padding. GLsync authorizes only the GL readback.

## TL12 BufferLab vertex upload and GL completion

The same `test-egl-reference.sh` now builds the BufferLab driver with the
host OS services used by the control tests. It runs a deterministic upload
test before the EGL reference. Each of the two readback slots has a BO,
a separate 16-page inactive RCS image, a GL pixel pack buffer and a fence.
The host generates three independent float vertices at byte offset 4080
of a 4128-byte BO. The upload spans a 4 KiB boundary.

`RcsReferenceUpload::submit` maps and publishes the BO through the existing
CPU ABI. It takes a generation-checked copy under the BO lock, checks the
entire inactive PPGTT and fixed proof image after publication, compares all
48 copied bytes with the fixed vertex page, then passes that copy to the
draw callback. The serialized caller
owns the open, the private staging pages and the fence. It keeps the open
alive until all readers stop. A successful draw returns a BO handle and
lease serial as its ticket. Reusing an area ID and address cannot make an
old ticket valid again.

| Result | Required action |
| --- | --- |
| `Rejected` | No draw was queued. The caller can correct the input. |
| `RetryRelease` from submit | Retry `rollback()` for the unsubmitted map or lease. |
| `Pending` | Keep the BO sealed and the GL pack buffer unread. Retry `finish(ticket)`. |
| `RetryRelease` from finish | Retry `finish(ticket)`. The signaled fence is remembered and the original lease is reused. |
| `Lost` | Keep the lease. A missing or failed fence gives no permission to reuse storage. The fake reader in the fault test stops before last close. |
| `Complete` | The GL wait and CPU lease release succeeded. The caller can map the pack buffer and check the pixels. |

The EGL test checks that writes and frees fail while the BO is sealed,
rejects two empty and 62 previous tickets, and rechecks the untouched
private image after each of 64 GL reads. The mock test also injects
bad PPGTT permissions, scratch and batch changes, modified output and
receipt pages, failed control transfers, failed revocation and lost fences.

TL14 also holds the active state across synchronous control callbacks.
A nested finish during lease release previously consumed the lease and
left the outer call requesting a retry with a stale ticket. The host test
tries nested submit, finish and rollback at seven boundaries from map
through failed and successful release. Each lease has one outer decision
and a retry after successful fence observation never waits a second time.
The caller still serializes operations across threads.

This is a CPU copy into an OpenGL buffer on Mesa llvmpipe. No GPU binds
the BufferLab area. No GEM, i915 or Iris ABI is advertised. The remaining
native step is an owner-controlled BO binding with independent context
retirement and cache visibility evidence before any native result is read.
See [the earlier backend comparison](../research/TL09-MESA-MEDIA.md).

## TL12 binding a published BO to a private RCS image

The missing interface between the CPU producer and the existing pinned RCS
context is a generation-checked BO import and a separate retirement ticket.
The isolated implementation handles the four fixed proof triangles only.

1. Publish a BO on its owning open. The new 72-byte `N150_LAB_CPU_VERTEX`
   request identifies the handle, lease serial and aligned byte offset.
   BufferLab validates them against the live read-only view and copies
   48 bytes from its own kernel mapping under the session lock. An invalid
   or superseded view, an inherited descriptor or a read into page padding
   fails. The software GL reference uses this snapshot. No new GPU
   capability is advertised in the original v1 query.
2. On the private path the owner retains the open and calls
   `stageBound` with `n150_lab_copy_vertex` in the producer team's context.
   The same locked read supplies a kernel-local snapshot. Its twelve words
   must exactly match the selected proof triangle before any DMA lease.
   Only those words go to the private read-only vertex leaf at 0x403000.
   The producer BO is never DMA mapped. Once the copy has returned its
   mapping may be released, rewritten and closed independently.
3. The bound path requires per-page access and a successful DMA seal.
   Of the 33 private and global pages only the target, receipt and 16
   context pages get device write access. The rest, including the ring and
   page tables, request read-only mappings. The owner must independently
   qualify this policy on the actual device before hardware use.
4. The owner allocates strictly increasing sequences per retained
   `PinnedRcsMemory` instance. It supplies the nonce and keeps each
   context's tickets separate. The handle, serial, offset, sequence and
   nonce must all match at `armBound` and `retireBound`. The unbound
   calls reject such a job. A ticket is only a key. The existing independent
   idle, writeback, receipt, image and pixel checks still govern retirement.
   An uncertain publication or loss of integrity retains the native backing.

Run `bash tests/run002-buffer-lab/check.sh` from the repository root.
The linked host fixture combines real BufferLab hooks, pinned staging and
private PPGTT code with simulated OS services, DMA, GGTT, pixels and receipts.
It checks all 33 permissions, producer closure, 40 stale arm or retirement
requests, 12 quarantine cases and cleanup retry. The native component
build places the adapter in the isolated lab add-on and the consumer in
the kernel archive. No native service connects them at runtime yet. There
is no Iris KMD implementation, arbitrary batch submission, RCS publication,
hardware fence provider, reset path or change to the BCS0 Live payload.

## TL16 readback and software Mesa control

`readBound` leaves the destination intact on every refusal. The serialized
owner snapshots one 32×32 BGRA target into 4096 bytes of CPU-only storage
inside `PinnedRcsMemory`. Keep that owner off the kernel stack. The snapshot
has no PPGTT or GGTT entry. After the last lease callback, the driver checks
the immutable image, ring, sequence, nonce, receipt padding, triangle pixels
and exact correspondence with the still-visible target. It then copies the
verified snapshot to the owner and clears the internal storage. A failed
final validation retains all mappings and prevents further reads. This
contract assumes exclusive ownership of the destination during the call.

`tests/run002-buffer-lab/check.sh` exercises all five owner checks on each
of four orientations and changes pixels, both receipt qwords, padding, a
private PTE and the ring at both late callbacks. All 68 refusals check the
entire caller buffer and retained state. The original implementation wrote
into the destination before confirming the final lease and pixel proof.

The EGL reference queries the active display's device through
`EGL_EXT_device_query`. It requires the exact `EGL_MESA_device_software`
extension and a matching llvmpipe renderer. The BufferLab driver hook
rejects an unknown ABI and reports CPU staging for v1. A second shared
GL context waits on the producer's flushed fence and checks all 64
readbacks including the margins. These observations cover software GL on
the host. Iris still needs a compatible kernel interface, independently
observed RCS retirement and comparison of a hardware-rendered image.

## TL17 kernel ownership and presentation controls

`RcsEngineOwner` serializes one fixed draw. The owner takes a shared-engine
gate before pinning and keeps it through GGTT restoration and DMA teardown.
A busy BCS owner prevents acquisition. The kernel transport must keep the
same gate exclusive throughout publication, and supply its own monotonic
generation, clock, observed completion and ordered writeback. It must bind
the engine timeline to the retained submission and keep that record available
until release. The receipt and the 32×32 target provide separate evidence.
An ambiguous store, expired deadline, lost gate, stale context, changed ticket
or unprovable visibility leaves the resources pinned. There is no inferred
retirement or automatic reset. Call close after pre-arm refusal or definitive
retirement, retrying partial teardown with the same resident owner.

The last DMA lease check now runs before the final immutable image and
context validation. An old callback could change a private PTE after the
image had already been accepted. The fixed path rejects a changed PTE,
ring, target and receipt, including receipt padding.

The kernel may capture the fixed vertices from a retained render session
using `n150_render_vertex_serial` and `n150_render_copy_vertex`. A serial
is invalidated on writes and even uncertain BLTs. Capture checks ownership
and bounds under the session mutex. Only the 48-byte snapshot enters the
private image. No new public render ioctl or arbitrary command is exposed.

The BufferLab suite exercises both actual driver hooks, a modeled shared
gate and a synthetic engine timeline. Its image writes and observations
are test fixtures. No RCS MMIO publication or physical CSB reader is
registered. The Mesa control uses a third, unshared context for isolation
and copies the verified shared PBO through a texture into a second pbuffer.
The software path checks all pixels and margins in both orientations. No
Iris loader, hardware renderer, native window or physical scanout was tested.

## TL17 after K · bounded RCS0 transport

`RcsExeclist.h` and `PinnedRcsMemory.cpp` carry the fixed submission path
in the kernel archive. For native builds `RcsEngineOwner::start` and
the two boolean retirement entry points are private. The native interface
is `RcsExeclist::submit`, `poll`, `close`. Keep the instance off the
kernel stack and alive across retries. A single resident instance owns
the lifetime of the hardware tags. Exhaustion refuses further work.

The binding needs a distinct pinned engine HWSP, a cold, empty Gen12.0
RCS0 queue and its own protected, uncached register page. The context
ppHWSP remains part of the 33 private image pages. The separate engine
HWSP requires its own mapping and VT-d policy. The platform supplies
exclusive ownership, pinning, visibility, power, ordered STOP, detachment
and release. Its callbacks must keep the owner and pages alive until
release, even after the engine has been unbound. The BCS-only owner
cannot provide this contract. No RCS binding is registered on boot.

The writer builds the RCS0 descriptor from the fixed LRCA and a fresh tag.
It checks all 16 SQ words, the pristine image and the zero cursor before
each of four SQ writes and one LOAD. It samples the posting register
immediately after the store. A failed operation retains the binding.
Completion requires two stable class-zero, instance-zero CSB records
with that tag, the exact ring and tail, idle status, a matching MMIO
cursor, write ordering and STOP. The same events must still be present
after parking, at readback and before clearing SQ. A failed detach retains
GGTT, DMA and the engine gate. Once detached, partial DMA teardown can
resume without touching the old registers.

Run `bash tests/run002-buffer-lab/check.sh` from the repository root.
The model writes simulated register pages, HWSP, pixels and receipts.
Its four variants use the actual BufferLab hooks, fixed VM, descriptor
writer, event reader and rollback code. An earlier host fixture still
injects observations directly for independent device-loss tests.
The latter test API is private in native builds. Neither fixture executes
a shader. Platform-specific admission, forcewake, zero-cursor setup,
cache ordering, RPCS, PTE behavior, STOP, reset, and physical completion
need qualification on 46D4. The fixed batch does not accept Iris command
buffers or advertise a Mesa device.

Register and format references are pinned to Linux v6.6 in
[intel_engine_regs.h](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_engine_regs.h),
[intel_lrc.c](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_lrc.c#L1439-L1446),
[intel_lrc.h](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_lrc.h#L90-L108)
and [intel_execlists_submission.c](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_execlists_submission.c#L1666-L1690).
The two-event, zero-cursor restriction and the observed tail are
conservative acceptance conditions for this fixture.

## Gen12 fixed draw packet check

The pinned Mesa 26.3.0 source image still contains 323 dwords.
`stageRcsProof` inserts one `MI_NOOP` before the L3ALLOC register load.
This follows the LRI precaution in
[Linux v6.6 intel_gpu_commands.h](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_gpu_commands.h#L148-L155).
The runtime batch includes two 64-bit post-sync tickets, ending at
dword 329. The GGTT ring still points to VA 0x400000 in the private
PPGTT. Arm and retirement compare the entire batch page.

From the repository root run
`bash tests/run002-rcs-mesa/check.sh /path/to/mesa-26.3.0`.
A full Mesa build is unnecessary for this check. The required files
and hashes are in `tests/run002-rcs-mesa/mesa.sha256`. The test generates
`gen120_pack.h` from the XML, independently packs the ring, the command
prefix and the draw through the end of the batch, then compares them to
the driver's staged bytes. The middle 299 dwords and shader bytes are
the pinned emitter output. The XML pass independently decodes all
71 commands and checks all eight inactive resource pages. For a fresh
shader compile, keep using `build.sh`, `generate.py` and
`check_image.py --shader-artifacts`.

No platform RCS owner, Iris winsys or renderer is attached by this
test. The LRI precaution has no physical measurement on 46D4.

## TL17-AS · One RCS queue across native DMA transactions

Keep one resident RcsExeclist per engine. Under a qualified, exclusive
platform epoch, prepare the separate NativeRcsDma plan, obtain a distinct
18-page RcsWindowTicket from that same owner and construct a resident
NativeRcsWindow. The issuer must support pre-activation verification by
owns() and unbound(). Its GGTT I/O still requires the live remapper.
NativeRcsLaunch::submit now derives resources, engine status address and
CPU page visibility from those exact objects. Never substitute a BCS grant.

The platform binds HWS only *after* the 18 PTEs are installed and before
arm. Every attempt, including a partial bind, requires positive unbind on
close. An uncertain LOAD or failed detach keeps everything resident. The
queue's tag, last epoch and image serial survive a change of status page.
Poll the same queue. Only the owning epoch may close it. After a successful
close call NativeRcsDma::cancel (idempotent if already dropped), release
the original translation lease and finally return the outer grant. A busy
submission without acquisition retains its own prepared plan for cancel.
A failed close, a lost publication or a failed release forbids reuse.

The Live owner still lacks a separate RCS aperture grant and a qualified
RCS register binding. The integration test operates on RAM and never
claims physical completion. A fixed draw is not an Iris KMD backend.

## TL18 · Mesa 25.3.6 private submission and readback

The pinned [Iris screen](https://github.com/airos-works/mesa/blob/236dab66a36e8976c4774f49ebf828bec17f6df1/src/gallium/drivers/iris/iris_screen.c)
allocates a dedicated 4 KiB scratch BO and computes its offset after the
identifier. [Batch reset](https://github.com/airos-works/mesa/blob/236dab66a36e8976c4774f49ebf828bec17f6df1/src/gallium/drivers/iris/iris_batch.c)
adds the BO as read-only and excludes it from regular dependencies. Private
Haiku staging marks only this same backing object writable in the final GEM
list. It preserves the dependency bitmap, ASYNC, capture and existing data
writes. Never grant a scratch exception by list index, address or size.

The [i915 context code](https://github.com/airos-works/mesa/blob/236dab66a36e8976c4774f49ebf828bec17f6df1/src/gallium/drivers/iris/i915/iris_batch.c)
requests render, render and copy on Gen12. With RCS0 alone this can fall
back to distinct legacy contexts, each selecting RENDER. In the legacy
path DEFAULT and RENDER both select slot zero. An explicit one-entry map
permits only index zero. A two-entry RCS0 map preserves two logical slots
for the provider to track separately within the open, VM and context.
The restricted boot owner rejects the second slot and retains its exact
scene and isolation checks. There is still no general registered RCS
provider qualified to execute arbitrary Iris work.

The private QEMU profile runs the loader check and then a CPU-only
`iris-client --software` with softpipe. It checks 32 frames across two
opens, two shared contexts per open, six texture resizes and 35,840
pixels. Both processes verify the loaded EGL and DRM files by device
and inode. The Live client expects `/boot/system/data/n150-va/`, with
relative links under `%A/lib`. A standalone Haiku build records its own
`prefix/lib/` directory at compile time. Moving the executable cannot
disable these checks. The explicit device path `--require-iris` additionally requires
a verified 46D4, the current winsys file and fresh drained RCS receipts.
The client renders offscreen. These checks do not establish presentation.

`--compute-software` tests the desktop GLSL 430 counterpart of the CROSS
control on host llvmpipe. The target build disables GLES. Each of two
independent opens submits a one-thread XOR at word 1535, binds only
the middle 4 KiB and compares every word of all three pages. The second
open uses a different seed. Haiku softpipe may lack GL 4.3. Keep the
required QEMU software draw at GL 3.3.

Once a general provider is available and the owner has agreed to a Live
trial, capture the isolated compute probe in a private directory on the
target, then validate the trace on the host.

```sh
N150_IRIS_TRACE=1 /boot/system/data/n150-va/iris-client --compute-iris >compute.log 2>compute.trace
python3 -B tests/run002-iris/check-trace.py compute.trace
```

Record the exit codes separately. A client exit of 77 is unsupported.
The private hardware client flushes its file identity before issuing work.
If EXECBUFFER2 fails, it opts out of Mesa's normal failed-batch syncobj
signal and context recovery by terminating the process at that boundary.
Status 1 on EOPNOTSUPP requires an independent pre-submit refusal and
a matching file return in the kernel log before the suite can continue.
Other submission errors exit 2. Missing or contradictory evidence remains
terminal. The exit status alone cannot prove a return or a completion.
The trace includes only request metadata, file-local GEM and syncobj
handles, GPU virtual addresses, access masks, the scratch destination and
the last fine fence. The checker compares the raw BO list to the final
deduplicated flags, verifies 39-bit ranges, the 128 MiB budget per request,
post-sync storage and render followed by compute. It assumes no fixed
number of objects or common context between the two batches. It checks
metadata only. Command decoding, indirect shader resources, actual
device execution, cache visibility and the client's readback and receipts
need separate verification. The host trace fixture never submits a job.

## Haiku EGL and the RCS hardware boundary

In the desktop profile the disposable foreign-VGA boot runs two client
processes. The loader probe checks both private file identities, all 16
EGL entry points and the two private queries without a current context.
The software probe sets both driver-selection variables before loading
EGL. The [Haiku frontend](https://github.com/airos-works/mesa/blob/236dab66a36e8976c4774f49ebf828bec17f6df1/src/egl/drivers/haiku/egl_haiku.cpp)
supports shared desktop core contexts and advertises KHR_surfaceless_context.
The offscreen draw uses the producer and consumer FBOs with EGL_NO_SURFACE
on EGL 1.5 or with the KHR extension. It neither requests a pbuffer-capable
config nor allocates a default drawable in this case. Older EGL without KHR
retains a pbuffer for draw only. The explicit framebuffers still need their
own texture storage. This change does not qualify Iris AUX mappings.
The host fixture refuses pbuffer allocation and checks both bindings. A
second variant also refuses an unnecessary pbuffer config filter. The
legacy variant supplies a similarly named but different extension and
requires a real pbuffer on both bindings.
The [softpipe screen](https://github.com/airos-works/mesa/blob/236dab66a36e8976c4774f49ebf828bec17f6df1/src/gallium/drivers/softpipe/sp_screen.c)
reports vendor `Mesa` and renderer `softpipe`. The client checks GL 3.3
or newer on both contexts and requires both private queries to reject
hardware access. The Linux driver label `swrast` is irrelevant to Haiku.
The compute test separately needs a GL 4.3 or newer core context.

The hardware path currently stops at [the render service table](../kernel/NativeRenderService.cpp).
Its [rcs field](../kernel/NativeRenderService.h) defaults to null.
[NativeRcsFile::control](../kernel/NativeRcsFile.h) then refuses device
identification and [NativeFrameArena](../kernel/NativeFrameArena.cpp)
skips the Iris pool. A restricted draw cannot satisfy the Iris screen's
context isolation requirement. Early screen rejection in the private
build drops the acquired BOs, duplicate descriptor and manager reference
so a later open starts cleanly.

A hardware run requires a registered provider with measured topology
and timestamps, isolated context state, validated execution, retirement
and visible writeback. The draw and compute probes must then pass on the
physical 46D4 with fresh per-open completion counters. The host loader
fixture uses Linux software GL with private query stubs. It establishes
the client and report contract only.

### Cold Iris image and last writeback

In the desktop profile the owner can prepare a cold GGTT ring and a
context against the current private PPGTT via RcsIrisContext::stage.
All seventeen global pages and the VM revision have to remain distinct
and stable until bindIris. The owner retains the storage until retirement.
The fixture recognizes one specific ending of an unchained batch, based
on iris_finish_batch in Mesa 236dab66. It requires a final PIPE_CONTROL
immediate qword into a writable private object, a fresh sequence,
MI_BATCH_BUFFER_END and at most one alignment word. A mismatch after
confirmed eviction is sticky. The output remains private even if a later
read matches. Without confirmed eviction the owner can retry.

This is a necessary completion check, not a command validator. It does
not walk all packets, resolve indirect state or authorize a LOAD. The
owner must separately admit the whole job, complete the engine protocol,
check the result and retire the ticket. No general Iris owner is registered
by this change. The two RAM images in tests/run002-iris/context.cpp and
the backing test do not establish the layout of a live Haiku submission.

## TL18 cold Iris pair

The render service can reserve an Iris pool only with an owner that can
authorize individual clients. A restricted scene or a missing callback
leaves this pool out of the VT-d plan. The shipped service does not yet
register a general executor.

For the initializer profile, bindIris accepts a render initializer in logical
slot 0 and its dependent compute in slot 1. The owner remembers an earlier
step only after independent retirement, cache synchronization, verified
writeback and copyback. Validation checks the same generation, context, VM,
root, AUX and workaround objects. It requires a different ticket and a
separate fine fence. The caller must retain a trusted immutable 64 KiB
program reference across execution. It cannot be supplied by a GEM view,
a private snapshot or an ioctl. Absence of the reference rejects compute.
No part of this test supplies an executable shader to the kernel.

After the initializer pair the same file can submit complete compute
requests in slot 1. Each consumes the preceding compute fence and advances
it by one at the same address in the same object. The context, VM, root,
state layout, program and target object IDs must all persist. Every request
rebuilds the private image, checks the entire program against the independent
reference and verifies all 3072 result words. The session stops at logical
sequence 2046 or earlier if physical tags run out. Short batches depending
on retained physical state remain unsupported.

The additional RAM test opens two sessions with one render and five full
compute requests each. It checks 30720 words, 396 PTE restorations and
rejections on the third request. The extra dispatches repeat the initial
768-byte profile with updated fences and input data. They are synthetic
and do not establish the command layout of a live Mesa repeat.

The two-context host test in tests/run002-iris/pair.inc uses a sentinel in
place of executable instructions and simulated writes to private memory.
It checks all 6144 words, stale eviction, sticky disagreement after eviction
and scrubbing on reopen. A working loader, context isolation, real retirement,
a qualified program from the target build and a separate policy for draw and
texture commands remain necessary. The cold pair does not qualify OpenGL.

For the compute-only Core 4.3 check the client makes its EGL context
current without draw/read surfaces. The Haiku backend supports surfaceless
contexts. A 32×32 pbuffer remains part of the shared drawing check. In
Linux CPU reference run 12 the pbuffer changed the binding table and left
16 nonzero AUX bytes. Both surfaceless Core captures had empty AUX and
identical layouts, including the shader allocation hash. The parser still
requires the original run 9 records. A digest of the shim's allocation is
a regression reference only. It cannot replace an independent immutable
program supplied by the target owner.

## Cold control pair through the retained execlist

NativeRcsIrisQueue consumes a bound, private control image. The display
epoch selects the backing domain. A distinct increasing GGTT grant serial
selects the window and is also the engine transaction ID. An owner must
check all 18 mappings against the retained pages under its pin. The queue
rechecks a private preimage before each store, including the final LOAD,
without reopening public VM input lookups after binding. The ordinary draw
continues to require its own image, window and lease checks.

The queue uses the shared two-event CSB observer, submitted ring tail,
idle/STOP and unbind path. Only an exact eviction allows the backing to
synchronize and validate its output. Retain the queue, grants, reference
and all storage on any contradiction after acquisition. A caller must
keep polling with a finite owner deadline and may never replay a lost
submission. A stale ticket cannot complete a later grant.

The host regression uses RAM registers and a sentinel instead of shader
code. It checks two generations and 55 faults. This layer by itself
does not acquire the physical GGTT window, authorize a team, attest a
program, or register a production RcsFileProvider.

NativeRcsDesktop::submitIris now acquires the same display-authorized
18-entry GGTT lease as the fixed control path. An instance cannot switch
between fixed and Iris submissions. The pool revalidates the 33 retained
pages after the separate HWSP, builds the private context against the
leased ring and installs only these 18 entries. A missing shader reference
on the second request rolls the window back before LOAD. At completion
the platform must first unbind and prove quiescence. The exact window is
then restored, the 512 entries compared, and the borrowed page ledger
returned before any private output reaches the client. An uncertain
operation retains the owner. The outer caller must close the grant after
the last poll. The host test uses RAM for registers, the grant and CSB.
NativeIrisControl.h identifies the exact program from the Mesa CPU capture.
Running it on RCS0 still requires independent hardware qualification.

## Iris completion while the file is idle

The desktop Live profile after cf885fd6 builds N150_DESKTOP_IRIS_PORT into
the display service. The start, cloned, client and stop entry points retain
the v7 layout. Registration of the port does not authorize hardware access.

1. Before ensureOwner seals the display arena, startDesktop looks up the
   optional kernel module generic/n150_offscreen_review/iris_authority/v1.
   In the Live profile the service first seals the board registration for
   this publisher. If lookup returns B_ENTRY_NOT_FOUND with a null table,
   it tries generic/n150_platform_46d4_contract/iris_authority/v1.
   Absence of both preserves the existing footprint. A malformed contract fails
   startup. The independent authority must certify the complete 65536-byte
   instruction allocation, including padding. The service copies it once
   and checks the boot RCS grant. No file supplies code or grant callbacks.
2. The service acquires generic/dpc/v1 and creates a dedicated queue. The
   reserved provider table lets the arena reserve 128 table pages, 2048
   input pages and 3072 output pages with four guard holes. Until bind,
   ready and client admission both return false.
3. After the panel clone, only a vacant delegated slot can bind the peer.
   The authority must independently approve the publisher, team, epoch and
   exact next file serial and supply measured topology, timestamp rate and
   context isolation. A second program at this point is rejected. The peer
   rechecks the owner and live authorization. All provider operations take
   the display mutex except allowClient, which already holds it. VFS keeps
   the file lock during waits. The worker never takes that lock.
4. Arm one callback before entering submit. A failed enqueue cannot issue
   hardware work. A delayed wakeup can still deliver a callback, so preserve
   the port until it runs or the dedicated queue has been drained. Polling
   releases the display mutex between observations. The owner enforces the
   original 350 ms budget. The worker never consumes the file's completion.
5. The file must finish VFS cleanup and the worker must retire active
   work before panel detach. stopDesktop returns B_BUSY while either is
   outstanding. The current unbindPanelOwner retains the panel on failure
   and does not retry. After admission stops, delete_dpc_queue joins the
   worker outside the display mutex. The service then verifies the queue
   identity and releases module references. A failed join or put retains
   the owner. A late callback from a failed post cannot issue work.
6. On the next open, detach a former peer only after the previous file
   disappeared and its completions, DPC and private pool are idle. Require
   a fresh serial and authority decision. Keep the queue tag, grant history,
   prior park proof and ticket counter. An uncertain callback, failed
   retirement or incomplete scrub prevents reuse.

A reserved Iris or media service excludes the corresponding fixed peer
even before the first delegated file opens. A well-formed fixed test on an
active, unpaused desktop returns the exact N150_FRAME_NOT_STARTED echo.
The app_server reports a failed qualification and retains its BCS file.
No peer turn, GGTT grant, command submission or completion was attempted.
A malformed packet, stale counter, paused engine or owner loss still
invalidates the requesting stream.

Run N150_TEST_ENGINES=1 N150_TEST_IRIS=1 bash tests/run002-tl18/check.sh
for the host service, display publisher and file driver. The fixture
supplies a RAM-only authority and a copy of the control program. GGTT claim
is deliberately refused before any RCS store. This authority can approve
each new serial. General draws and texture workloads remain outside the
control profile.

### Second file for the isolated compute test

The canonical board issuer supports the two EGL cycles required by
iris-client --compute-iris. Only the canonical authority retains a board
registration reference. The display checks that the issuer owns the exact
program received on its single reference call. Other v1 providers keep
their own lifecycle and receive no board return notification.

After client(false) removes the old binding under the display mutex,
the service checks that the serial has disappeared. Only an exact
unbindOwner can now notify the issuer. A pending DPC delays detach until
a later open. An incomplete scrub, uncertain callback or lost peer prevents
the notification. The issuer rechecks the previous grant and isolation.
Revocation and the return of the second file both end the sequence.

The second validator has a separate cookie and starts with no samples
or permissions. All three readings must follow the return. The first
tick must exceed the last timestamp seen by the previous file. The
global reset count cannot go backwards. Per-context counts start fresh.
The independent owner must explicitly delegate a higher serial for the
same publisher, epoch, device, topology and clock. The service still checks
the exact team and next available serial. The independent physical
qualification, sampling and delegation calls remain necessary. Desktop
telemetry cannot issue a grant or start another measurement.

Run `N150_TEST_ENGINES=1 N150_TEST_LIVE_PORTS=1 bash tests/run002-tl18/check.sh --desktop`
for an isolated RAM boot with the real issuer, two file opens,
a separate desktop binding between them and negative cases for revocation,
a stale timestamp, delayed DPC and reset regression. This fixture performs
only discovery on the files and never submits a render job.

The check-file.sh fixture reuses one session and port for both generations.
A late worker prevents detaching the first binding even when the file has
observed completion and finished its scrub. A new binding requires the
worker to retire and the exact previous epoch and serial to match.

Reference at RenkuOS revision 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
includes headers/os/drivers/dpc.h (blob 549622b45f6c5cd75abefa896990254658953584)
and src/add-ons/kernel/generic/dpc/dpc.c (4557972c186ed7d21181615cd89b32e131e40114).
The Linux timing fixture models callbacks before and after the waiting
file, a failed queue wakeup and a delayed callback. It does not measure
the native scheduler, validate a GPU run or register a general GL driver.

### Desktop final file return

At RenkuOS 1bc93cc8, devfs_free_cookie destroys its wrapper after calling
Free once, including B_BUSY. The driver retries only outstanding cleanup
once before returning. A still-busy file remains closed and accounts for
one of the eight opens. Each new read/write open detaches the pending list
atomically and makes one pass before allocating another client. No release
callback borrows the new caller's permissions. Unknown device state retains
the original service, mappings and binding. There is no automatic replay.
LegacyDevice keeps the published immutable Live driver resident between
opens. Driver uninitialization makes a last pass and reports retained
resources. A permanent device failure is still a hold for teardown.

### Inactive GGTT entries in desktop mode

The desktop RCS and VCS grants now select slots under the same v4
eligibility rule as BCS. A page must already be sealed, held and
observed stable. Exclude live entries, LM, stolen/GOP payloads, the seven
live BCS slots and guard 511. The RCS owner must find 16 consecutive
context slots plus two independent pages. VCS must find six consecutive
slots. Neither can use a second mapping or take the other's turn.
The RCS grant exposes raw reads. Only its 18 selected original values
mean empty in the window adapter. On release the kernel writes back each
saved 64-bit entry, checks posting and compares the entire page. A changed
inactive word, including an unexpected zero, blocks release. This is
eligibility under the original VA lease, never discovery of free space
by interpreting PTE bits alone. The target's contiguous spans are unknown.

## Repeating the measured Mesa compute control

The captured five-request sequence is a render setup, a full compute and
three shorter compute dispatches. NativeRcsFile records a predecessor
cookie only for a WAIT on the last retired signal. A CPU signal, reset or
destroy invalidates that link. The retained arena stores the setup and
interface descriptor load of a verified full batch. It reconstructs a
private full batch for the 184-byte form, then uses the normal cold
parser, PPGTT and post-eviction checks. Other command lengths keep their
existing path. Program, context, state BOs, target, fine fence and sequence
must match. The expected single-word XOR alternates, including the final
readback and both guard pages. Closing the generation erases the setup.

Run bash tests/run002-iris/check-file.sh for the RAM fixture. For the
captured inputs use research/tl18-iris/capture.sh in the isolated Mesa
build. A control shader is insufficient to qualify general OpenGL.

## Live qualification following a fixed RCS0 draw

The private Live path starts with the display owner's fixed render job.
Only a verified 32×32 readback, its hardware park receipt and a successful
return to BCS allow the service to take that result once. The Iris peer
inherits the previous descriptor tag and grant serial. It also checks that
the engine still has that exact endpoint before every later loan.

Each of the three client commands can open twice. Each open needs a fresh
authorized team and serial. The platform retains the actual 46D4 identity,
DMAR and scanout. The issuer re-reads PCI function 00:02.0 through the
display owner's PCI module, samples the render topology and independent
clock source twice and takes three raw timestamp readings under an RCS
loan. The service holds its mutex through this short admission sequence
and must return the lease to BCS before the client is delegated. A failed
measurement stops the sequence. A failed engine return keeps the loan.

An exclusive claim on a single executor and the original sealed VT-d map
ties each file to dedicated, guarded private banks. Verify the map and all
zeroed banks at both ends of a claim. Rebuild and compare the entire ring,
context and private page tables before submission. A snapshot refused before
the first LOAD has no completion ticket. Cancel and scrub it under the same
loan before returning to BCS. Later refusals preserve the existing ticket
and its ordinary eviction and scrub requirement. The N150_RCS_IRIS record
distinguishes a clean refusal, a completed job and a lost return. It carries
no GPU addresses, BO payloads or authority.

The first two requests of the shared GL draw on the pinned Mesa CPU trace
are a 448-byte render initializer and a 360-byte compute initializer.
The latter requires the existing common header, GPGPU state, a zero AUX
object, exactly two final control packets and a fresh fine fence in the
same context. It has no program or dispatch and can supply no image proof.
The 2464-byte graphics request in the same trace still lacks independently
qualified indirect state, shaders and AUX data. It stays outside this
allowlist. The full compute control still needs the entire pinned program
and an independently checked result with both guard pages.

Run `bash tests/run002-iris/check-file.sh` and
`bash tests/run002-iris/check-measurements.sh`. These host fixtures use
RAM for registers and completion events. Their results describe command
validation and ownership only. Hardware testing requires the actual device.

### TL18 fixed D24 scene on 46D4

The private depth client uses Mesa 236dab66 with CCS, fast clears and HiZ
disabled for this scene. The reference generator compares two fresh captures
at each of the two uniform values. Only byte 0 of BO 2 may differ. The
read-only comparison table is never used to construct the GPU batch.

`3DSTATE_DEPTH_BUFFER` in the pinned gen120.xml encodes Surface Format in
DW1 bits 26:24. Both active records require D24_UNORM_X8_UINT (3), a
128×128 surface, 512-byte pitch and write access. The color and Z slices
are in the first two 64 KiB intervals of BO 6. The unused 128 KiB stays
zero. BO 9 is a separate linear pixel-pack buffer. Ten post-sync stores
target only the identified workaround object at +128, followed by one
fine-fence write. The second submission is the same context's shaderless
compute initialization with its own fence. Changes to VAs, permissions,
input bytes, padding or sequence invalidate this profile.

After the independent eviction and cache checks, the validator walks the
Y0 tiles and compares the color, the 24 defined depth bits and every PBO
pixel. Each pixel center has an exact rational window depth. The integer
bounds are floor and ceiling after UNORM conversion. X8 is unspecified.
The orientation and actual Z representation remain to be tested on the
physical panel and GPU. Any discrepancy fails the readback.

```sh
d=experiments/run002
python3 -B "$d/research/tl18-iris/test-depth.py" "$MESA/src/intel/genxml" "$CAPTURE"
python3 -B "$d/research/tl18-iris/triangle-reference.py" "$CAPTURE" depth | cmp - "$d/rcs/RcsDepthData.h"
SANITIZE=address,undefined bash tests/run002-iris/check-file.sh
```

These tests verify command comparison and simulated writeback in RAM.
They do not measure display rate, general GL coverage or device completion.
