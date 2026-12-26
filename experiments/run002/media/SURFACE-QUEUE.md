# M6 and M7 linear surface verification

The optional host path uses CPU mappings and an independent planar reference
for every frame. It is isolated from Live staging, the Media Kit patches and
hardware capability reporting.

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
The H.264 lossless encoder can signal High 4:4:4 Predictive with 4:2:0
samples. These fixtures do not establish which profiles the 46D4 supports.

No native linkage, VA device, VDBox activity, physical display, A/V sync
or player performance is established. The host command tests raw decoded
bytes directly. AVFrame references are exercised separately with mocks.
