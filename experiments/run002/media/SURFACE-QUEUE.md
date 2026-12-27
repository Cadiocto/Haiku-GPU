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
synthetic producer. The MediaPlayer process, a real VCS producer and
`vaSyncSurface2` are not wired to this queue. See the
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
