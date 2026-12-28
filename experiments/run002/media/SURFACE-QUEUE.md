# M6 and M7 linear surface verification

The qualification path uses CPU mappings and an independent planar reference
for every frame. A separate playback adapter accepts CPU AVFrames. Both
paths are isolated from Live staging and hardware capability reporting.

1. Configure `SurfaceQueue<N>` with distinct, owner-provided mappings and
   actual lengths. The owner guarantees that different virtual mappings do
   not alias physical storage. Serialize queue access and keep the queue and
   storage alive until successful close or replacement while idle.
2. Reserve a writer with `begin` in decoded presentation order. Timestamps
   use the media clock in microseconds. A full pool returns backpressure.
   `copyCpuSurface` copies visible NV12/P010 rows from a CPU AVFrame into the
   reserved slot. Keep the AVFrame alive for that call. The copy retains
   neither the source planes nor the decoder's hardware surface.
3. After writing has stopped and CPU visibility is established, call
   `complete` with that frame's tightly packed YUV420P or YUV420P10LE
   reference, or `cancel` on failure. Completion checks every visible
   component and excludes padding. A timeout does not establish retirement.
   The queue cannot provide a GPU fence or verify the origin of a reference.
4. Poll with the current media clock. Early frames remain queued, a late
   frame is dropped, and a pending write blocks overtaking. Only the Display
   event returns a read lease. Keep its ticket until the consumer has stopped
   reading, then release it. Pause suspends delivery. Seek discards ready
   frames, keeps active readers and defers recycling old writes until they
   complete or cancel. Close fails with outstanding slots.

For asynchronous production, use `beginFenced` before starting work. Keep
the callback and its cookie alive. Serialize calls and never reenter this
queue from the callback. The owner must observe the exact ticket and storage
in `completeFenced`. Pending or unknown results hold the mapping even across
a seek. Only `CpuVisible` authorizes reference checking. A retired failure
can free a slot without publication. Cancel and plain completion cannot end
a fenced write. The reference must be disjoint from the entire pool.

Use `copyBgra` during an active display lease. The destination must be
disjoint from every slot. After a seek, retained tickets allow release only.
The converter supports explicitly selected limited-range BT.601 and BT.709
SDR using nearest chroma and fixed-point math through the last rounding
step. P010 is little-endian with ten significant high bits. Use the existing
player converter for full-range, HDR, unsupported or unknown color metadata.

## CPU playback adapter

`CpuPlayback` in `Run002CopySurface.h` owns its queue. Configure a pool and
matrix, then push decoded CPU AVFrames with their media timestamps. Each
successful push copies both planes synchronously. The source may then be
released. A full pool requires retry. This path does no reference comparison.

For presentation supply a spare B_RGB32 bitmap, a media clock and a swap
callback. The adapter checks time again after conversion. A late frame is
discarded. A clock rollback or a failed swap retains the same frame for
retry. The old bitmap remains protected across seek until a successful swap
ends all reads or the detach callback succeeds on close. Keep bitmap storage
alive and serialize these callbacks with seek, pause and close.

The adapter and observer have host tests. The native component test uses a
synthetic producer. The separate VA adapter below calls `vaSyncSurface2`. MediaPlayer and
a real VCS producer remain disconnected. See the
[libva synchronization API](https://intel.github.io/libva/group__api__core.html),
[FFmpeg coefficient tables](https://ffmpeg.org/doxygen/6.1/yuv2rgb_8c_source.html)
and the [Iris and iHD source comparison](../research/TL09-MESA-MEDIA.md).

## Reproduction on Linux

The existing host suite builds `tests/run002_linear_surface.cpp` and
`tests/run002_media.cpp`. They cover odd dimensions, padded storage,
corrupt samples, mocked FFmpeg copyback, clock decisions, backpressure,
out-of-order completion, stale tickets, seek, pause and reopen. For each
format 36,000 synthetic clock steps exercise 60 seeks and 30 opens using
5×3 frames. This is a lifetime test without real playback timing.

Run `bash experiments/run002/media/test-surface-queue.sh` with FFmpeg,
ffprobe, libx264, libx265, libvpx-vp9 and libaom-av1. It generates six
96×64 frames per lossless codec and bit depth, probes the encoded profile,
decodes in software, then compares NV12 or P010 against the original
planar input and exercises the queue with synthetic presentation times.
Every frame is converted with both matrices. An independent floating-point
oracle checks each color channel to within one code value and alpha exactly.
The H.264 lossless encoder can signal High 4:4:4 Predictive with 4:2:0
samples. These fixtures do not establish which profiles the 46D4 supports.

No native linkage, VA device, VDBox activity, physical display, A/V sync
or player performance is established. The host command tests raw decoded
bytes directly. AVFrame references are exercised separately with mocks.

### Real AVFrame ownership test on Linux

With FFmpeg n6.1.5 checked out at a44ab44236a99ae26594fb3e14fe0c956210673d
in a disposable directory, configure it with --disable-everything
--disable-x86asm --disable-programs --disable-autodetect, then run
`make libavutil/libavutil.a`. Pass that directory to
`bash test-surface-queue.sh /absolute/path/to/FFmpeg`.
The host ffmpeg/ffprobe tools supply eight software streams. A second
test links the pinned libavutil and allocates real AVFrames with 128-byte
alignment, replacing their samples and freeing them before the queued
conversion. A bitmap callback compares every displayed pixel to the
independent planar reference, checks row padding, detaches and tests seek.
No hardware context or installed player is involved.
The independent command `bash gmmlib/test-host.sh /absolute/path/to/gmmlib`
uses a fresh export of the pinned Intel sources. It builds the Linux x86-64
SSE4.1 metadata calculator without installing a shared library.

### Three-plane SDR input

The playback adapter also accepts YUV420P and YUV420P10LE on the same
8-bit and 10-bit queues. The player supplies the matching limited-range
matrix. YUVJ420P and mismatched formats are refused. For 10-bit planar
input every sample must fit in the low ten bits before any output is
written. Chroma uses rounded-up dimensions and independent U and V pitches.
Input is repacked into NV12 or P010. The three source ranges are validated
before writing either destination plane. The optional libavutil test above
exercises both paths for every software stream and color matrix.

## TL11 output orientation

VideoRotation defaults to None for a rotated desktop. For an explicitly
portrait destination, supply Right or Left with swapped output dimensions.
The converter writes each B_RGB32 pixel at its rotated coordinate in one
pass. It checks bounds and overlap before writing, including the last
active row, and keeps the reader lease until conversion and presentation
checks finish. The front bitmap is never an implicit conversion target.

Run bash experiments/run002/media/test-surface-queue.sh --panel from the
repository root to verify 1920×1200 and 1200×1920 with 4800-byte portrait
pitch. The source frames are decoded on the CPU. PTS are taken from the
file. The playback clock is modeled. Neither conversion timing nor a
successful decode proves hardware acceleration or delivery at vblank.

## TL12 VA decode configuration and playback

The two C++17 adapters are isolated from the installed Media Kit plug-in and
Live staging. Use them on a serialized decoder worker with the
[staged native libva](libva/stage.sh) and the [pinned FFmpeg ABI](ffmpeg-native/README.md).

1. Before opening the decoder, pass the initialized display, the validated
   codec mask from that same native endpoint, the stream profile, depth and
   coded allocation dimensions to `probeVaDecode` in
   [Run002VaProfile.h](Run002VaProfile.h). It tries a temporary VLD config
   for the exact 4:2:0 render target and requires an explicit settable
   NV12/P010 format and both maximum dimensions. TL13 checks explicit
   minima when available and handles the Gen12 VLD layout below. A partial,
   ambiguous or oversized attribute list fails. Check `advertised()`.
   The query and cleanup statuses are separate. Failed cleanup preserves
   the unresolved handles in the original result.
2. With the decoder's initialized fixed-size AVHWFramesContext, supply
   `VaPlayback<N>` in [Run002VaPlayback.h](Run002VaPlayback.h) a fresh
   `av_frame_alloc()` slot, a mapped linear output pool and a limited-range
   SDR matrix. Preserve exclusive access to that slot until close succeeds.
   Configure again after a pool or format change. A successful `submit`
   keeps its own reference to the exact pool and surface and accepts a
   presentation timestamp in microseconds. The caller can release its
   frame. Unsupported color metadata, frame flags or cropping require a
   different conversion path.
3. Call `advance()` once per scheduling opportunity. `Pending` preserves
   the VA reference and does no copy. Only a successful zero-timeout
   `vaSyncSurface2` permits FFmpeg transfer. FFmpeg 6.1.5 performs its own
   synchronous wait, image read and map. The overall call can block.
   `Full` retains the downloaded CPU frame for retry without another VA
   read. `Queued` makes it eligible for the existing clock and bitmap
   checks. Use `present`, `pause` and `seek` as for CPU playback.
4. A seek drops copied output and marks pending VA work for discard.
   A sync or copy error also makes the frame discard-only. A later
   successful synchronization is required to release it. Stop accepting
   new frames on persistent errors. The caller retains the unresolved slot
   and its device references if the driver cannot establish completion.
   Never spin indefinitely, free the slot on timeout or use destruction
   as a substitute for `close` and bitmap detach.

### Host reproduction

Run the following from the project root using disposable pinned sources.
Skip staging if the second command already has its staged input.

```sh
bash experiments/run002/media/libva/stage.sh ../os ../va
bash experiments/run002/media/test-va-playback.sh ../ffmpeg ../os/src/libs/n150_va
```

The test builds a temporary libva core and VA-enabled libavutil from the
pinned FFmpeg Git tree. The [fixture](../../../tests/run002_va_playback.cpp)
provides the driver vtable. FFmpeg manages real VA frame pools, references,
copyback and release through libva. The fixture tests nine VLD combinations
across H.264, HEVC, VP9 and AV1, with twelve fault scenarios per combination.
Separate NV12 and P010 runs use surface IDs zero and 73, compare rotated
pixels and row padding, and check timeout, seek, copy failure, backpressure
and close. The upstream VA API and FFmpeg sources retain their respective
licenses. The build does not install or redistribute libraries.

### TL14 direct download to the playback queue

When the coded and visible extents match and every destination holds full
strides, the serialized worker reserves a free CPU slot after successful
VA synchronization. A short-lived AVFrame wraps its two mapped planes.
[FFmpeg transfer](https://github.com/FFmpeg/FFmpeg/blob/a44ab44236a99ae26594fb3e14fe0c956210673d/libavutil/hwcontext.c)
uses the provided buffer and the
[VAAPI backend](https://github.com/FFmpeg/FFmpeg/blob/a44ab44236a99ae26594fb3e14fe0c956210673d/libavutil/hwcontext_vaapi.c)
copies into that frame synchronously. The queue retains the mapping and
publishes it only after successful transfer and layout validation.
This avoids one additional full-frame CPU copy. The VA image download,
SDR conversion and display bitmap still consume bandwidth.

`lastTransfer()` distinguishes direct and staged downloads. The staged
path handles oversized coded surfaces, incomplete final strides and full
queues, freeing the VA reference while preserving the CPU frame on a
full queue. A failed transfer cancels its writer and restores the previous
timestamp. The source remains discard-only until synchronization succeeds.
There is no second transfer attempt. The NV12 and P010 fixtures check
padding, four injected transfer failures with decreasing retry timestamps,
and transitions between direct and staged output. The seven compressed
stream cases also require direct transfer on each synthetic VA frame.

The synthetic driver generates test pixels. No compressed stream passes
through a hardware decoder here. The next integration requires the native
KMD, compatible iHD backend, verified per-profile capabilities and the
player worker. Validate actual VCS retirement and compare decoded frames to
independent references before claiming hardware playback.

## TL12 compressed input and decoder negotiation

[Run002VaDecoder.h](Run002VaDecoder.h) connects the existing VLD probe and
playback adapters. It runs in a separate serialized decoder worker. The
decoder owner supplies an initialized FFmpeg VA device and the codec mask
previously checked on that native endpoint. Attach once to a new context
with thread_count set to 1. The adapter reserves opaque and get_format for
the lifetime of that context. Keep it alive until avcodec_free_context.

The get_format callback checks the parsed stream profile, planar 4:2:0
depth, coded size, offered formats and the exact device display. One pool
per worker is supported. A changed format, a retry, unknown capabilities
or a failed probe ends the hardware route. Inspect `probe().cleanup` and
resolve outstanding objects with `releaseProbe()` before closing the display. Start
a new worker for software fallback if necessary. After an accepted VA frame,
configure VaPlayback with the decoder pool and call VaDecoder::submit.
This checks the device, pool and allocation dimensions, then converts the
reordered timestamp from packet units to microseconds with checked rounding.
Missing best_effort_timestamp falls back to frame PTS. Negative, absent
and overflowing times are rejected. The input owner retains failed frames.
Only a successful handoff permits immediately dropping the input reference.
Keep advancing the output and detach the front bitmap before shutdown.

The isolated [Media Kit patch](video-pump.patch) now clears consumed packet
metadata and resets drain state on seek. A plain chunk after a packet with
metadata previously carried PTS 44000, flags 2, duration 24, position 210
and stream 13 into a chunk with DTS 33000. The same extracted method now
returns AV_NOPTS_VALUE, flags and duration zero, position −1 and stream zero.
The unread packet remains intact on retry. An empty chunk, an impossible
FFmpeg packet size and a failed packet allocation propagate an error.

### Reproduce the worker test

Use the same pinned FFmpeg and staged libva trees as above. The third
argument adds compressed streams to the two-argument test. The host ffmpeg
command must support libx264, libx265, libvpx-vp9 and libaom-av1.

```sh
bash experiments/run002/media/test-va-playback.sh ../ffmpeg ../os/src/libs/n150_va ../os
bash experiments/run002/media/gmmlib/test-host.sh ../gmm
bash experiments/run002/media/test-surface-queue.sh
bash experiments/run002/media/test-surface-queue.sh --panel
```

The [stream harness](../../../tests/run002_va_streams.cpp) builds four
patched AVCodecDecoder methods extracted from RenkuOS
1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. The chunk source uses libavformat.
The output callback hands the frame to the VA worker in the harness.
No Media Kit server or player is launched. The pinned FFmpeg build parses
compressed Matroska streams and submits real picture and slice buffers to
a synthetic libva driver. Its VLD callback records submissions. Its image
callback stamps each surface with a synthetic pattern tied to submission
order. It cannot verify decoded content or run a video engine.

The Linux x86-64 run used FFmpeg 6.1.5, libva 2.22.0, GCC 14.2 and UBSan
on the C++ harness. Seven 128×80 streams cover AVC High, HEVC Main/Main10,
VP9 0/2 and AV1 Main 8/10. Each contains 16 pictures and a two-frame PTS gap.
AVC and HEVC also exercise reordered pictures. The test counted 112 VLD
submissions, 105 successful bitmap swaps in RAM, seven deliberately late
drops and 124/124 returned decoder surfaces. Observed p95 for a worker
iteration ranged from 204 to 977 µs across these small synthetic fixtures.
Each iteration includes the packet pull, sync checks, transfer and timing
decision. The sample includes one deliberately skipped conversion per
stream. The clock for presentation decisions is simulated. Real-time
playback, native VCS operation and panel latency remain unmeasured.

### Surface budgets

GmmLib 22.5.5 returned the following linear ADL-N allocations for 1920×1200
on the Linux host. The last two columns project surface storage using the
pool counts observed in this particular worker test.

| Format | Y and UV pitch | UV offset | Bytes per allocation | 12 allocations | 20 allocations |
| --- | ---: | ---: | ---: | ---: | ---: |
| NV12 | 1920 | 2304000 | 3457024 | 41484288 | 69140480 |
| P010 | 3840 | 4608000 | 6914048 | 82968576 | 138280960 |

These figures exclude tiled/CCS layout, AUX, work buffers, output queues
and bitmap storage. Actual driver allocation must follow the negotiated
pool and GMM layout. [Intel media-driver 24.4.4](https://github.com/intel/media-driver/blob/d3c30f6dddb43bd7b1b0a4d38a0d0ba47dda5726/media_driver/linux/gen12/ddi/media_sysinfo_g12.cpp#L539-L575)
registers 46D4 under the ADL-N build flag. The native KMD, a compatible
iHD transport and per-engine completion evidence are still required.
The isolated worker does not change the Live image's hardware consumers.

## TL13 VLD and MediaPlayer

### Decode setup

[Gen12 iHD VLD attributes](https://github.com/intel/media-driver/blob/8d86c52ce485cf134c6a6da919743273d1e34cdb/media_driver/linux/gen12/ddi/media_libva_caps_g12.cpp#L1400-L1710)
include pixel formats, both maximum dimensions and memory types. Both
minimum dimensions can be absent. Rejecting that layout excluded this
iHD path before any decoder could open. When both minima are absent,
require explicit VA-managed memory support and try exactly one target
with the selected FOURCC and coded dimensions, then a progressive VLD
context of that size. No picture is sent. Context, target and configuration
are released in that order. On any failure keep the unresolved IDs,
including ID zero, together with the original display. Retry cleanup only
on the owning worker. Even a successful retry leaves that probe failed.

Use [test-va-vld.sh](test-va-vld.sh) with the staged libva 2.22 include
root and optionally its host library directory. The test uses libva's
dispatcher with a synthetic driver. It covers nine combinations of profile
and bit depth, both complete and Gen12-style limits, malformed reports,
allocation errors, failed cleanup and retries.

The private [worker](../integration/NativeVaWorker.cpp) exposes all
steps from configuration to detach. Keep the FFmpeg frame slot, decoder,
display and mapped storage live until cleanup succeeds. Call advance on
the decoder worker only. Even [vaSyncSurface2](https://github.com/intel/media-driver/blob/8d86c52ce485cf134c6a6da919743273d1e34cdb/media_driver/linux/common/ddi/media_libva.cpp#L4195-L4266)
with a zero BO timeout can first wait on the current-frame semaphore.
A seek does not establish completion. The native KMD, a compatible
renku_iHD implementation and actual VDBox retirement remain prerequisites
for hardware playback.

### Media clock and buffer ownership

[MediaEventLooper](https://github.com/RenkuOS/Source/blob/1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d/src/kits/media/MediaEventLooper.cpp#L251-L270)
subtracts scheduling and event latency when dispatching performance
events. The previous consumer discarded frames dispatched over 3 ms early.
The updated queue key compensates for that lead while preserving the
producer's original timestamp. Early callbacks can requeue the same
reference twice. This avoids sleeping in the control loop. A stalled or
wrong clock, invalid size, expired deadline, failed insertion or missing
bitmap results in a drop. After both latency corrections, the queue key
must be strictly within 2^23 microseconds of the current time in both
directions. This leaves headroom for the drifting time source's 24-bit
delta. Rejection leaves the queue key and startup output unchanged.
Offline presentation bypasses the clock check.

Both producers use the same start time with the larger reported pipeline
latency. Audio clock selection and startup errors propagate to the caller.
Seek, warp, stop, disconnect and buffer replacement drain pending frames.
The displayed pointer is the actual buffer held. Once a buffer group is
sent to the producer, only the producer may request from it. Concurrent
requests on cloned groups can block in
[SharedBufferList](https://github.com/RenkuOS/Source/blob/1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d/src/kits/media/SharedBufferList.cpp#L473-L505)
even for a zero timeout. Drop unexpected foreign frames while retaining
the displayed frame. A private group, including an overlay group, can
still receive foreign copies after reserving an idle bitmap. Clock loss
ends the producer loop and retires the last video timestamp after unlock.
PlaybackManager excludes the retirement marker from frame calculations.
It follows the remaining producer, or the playback cursor if both have
stopped. This prevents a floating-point conversion beyond the signed
64-bit range at end of playback.

A mixer reference is acquired before connection. Errors selecting the
clock, discovering endpoints or connecting must still release that
reference. An empty input or output list fails before Connect. The
[roster](https://github.com/RenkuOS/Source/blob/1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d/src/kits/media/MediaRoster.cpp#L774-L792)
releases its own time source reference. Only a fully started set of nodes
can be reused with identical active audio and video preferences.

Run `bash experiments/run002/media/test-player.sh ../os` on Linux with
the pinned OS sources and the same FFmpeg tools as the surface test.
It verifies six input hashes, applies the patch to temporary copies and
compiles the changed methods with simulated Media Kit services. The
software streams add 48 kHz PCM and preserve an irregular video PTS gap.
The clock offset statistics are modeled with 64-sample ticks. They cannot
measure speaker latency, screen delivery, sustained CPU usage or smoothness.

The separate native component build applies the player patch, builds
MediaPlayer, verifies its Media Kit imports and retains source and license
files alongside the ELF. The VA worker remains isolated from MediaPlayer.
Neither component changes the BCS0 Live route. Original notices and
redistribution terms are in [MediaPlayer-NOTICES.txt](MediaPlayer-NOTICES.txt).

Use the optional second argument `--methods-only` for the six pinned
source files when FFmpeg is unavailable. The regular timing test checks
28,561 queue keys and 371,293 startup combinations against independent
128-bit arithmetic. The consumer test checks both strict boundaries,
seek flushes, offline teardown and one recycle per buffer. The original
TL15-COMPONENTS experiment uses the older inputs from the handoff.
Replay it in a temporary tree from a full clone.

```bash
set -euo pipefail
d=$(mktemp -d)
git archive 91520a3bfbbbc1c817cd31cc2e864ec1a26c94ab | tar -xf - -C "$d"
p=experiments/run002/evidence/TL15-COMPONENTS
(cd "$d" && bash "$p/check.sh" | diff -u "$p/host.log" -)
```

## TL16 · Fixed decode pools and stream changes

A fixed pool must expose distinct VA IDs and the same FFmpeg owner, device,
display, coded size, formats and list of targets from registration through
retirement. ID zero is valid on multiple displays. The serialized worker
copies the ID list once at registration and checks it on submission and on
every sync attempt. A change while pending prevents polling the wrong display
and keeps the frame referenced. After restoration the original owner must
still confirm retirement. The worker discards that frame. A permanent loss
of the owner still requires recovery outside this worker.

FFmpeg 6.1.5 remains the native baseline. In an additional Linux build,
FFmpeg 7.1.6 with VA-API 1.x requested a dynamic pool with zero initial
targets. For libavcodec 61 and newer the format callback now requests
the FFmpeg frame parameters and initializes a fixed pool. For dynamic
defaults it reserves four working surfaces and eight VP9 or sixteen
H.264, HEVC or AV1 references, plus requested extra surfaces. The single
decoder thread restriction is unchanged.

Run the additional compatibility check from the repository root with
Linux FFmpeg 7.1.6 libraries, matching headers, libva 2.22, and the same
RenkuOS source revision as the native build. The three plugin files may
also come from a source export, verified individually by Git blob ID.

```bash
bash experiments/run002/media/test-va-streams.sh "$RENKU_SRC" "$VA" --host-ffmpeg7 "$FF7_HEADERS"
```

The test uses the real Matroska parser, patched packet methods, FFmpeg
VA parameter generation, sync and transfer code with a synthetic VA
driver. It checks every reused surface against the previous read and
rejects stale frames after a seek between two distinct displays sharing
the same numeric ID. The CPU metric covers the process during each
16-frame loop including verification and drain. Timing and drops use
a simulated presentation clock with one deliberate late frame per clip.
Physical VCS output, audio clock drift and real-time playback remain
unmeasured here.
