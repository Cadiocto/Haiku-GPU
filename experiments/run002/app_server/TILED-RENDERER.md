# TL09 · Tiled rendering and logical damage

The full development build stages `N150TiledRenderer.cpp` and `N150ScreenDamage.cpp` into the app_server drawing target through `boot/stage.sh` and `boot/n150-render-appserver.patch`. CP37-D uses its separate BCS0 staging path. These files introduce no automatic Live probe, GGTT permission, render ABI change, hardware tag renewal or additional engine.

## M2

`TiledRenderer` accepts borrowed linear XRGB8888 surfaces with explicit byte bounds and pitch. The caller serializes access and keeps both surfaces alive until the synchronous return. Copy clipping advances both origins by the same amount. Views that might overlap take a snapshot of the clipped source before any destination store, including views with different origins or pitches. Snapshot allocation failure returns before drawing.

An explicit open creates one file descriptor and two private render-v1 handles. They persist across tiles and operations until close. Arbitrary logical rectangles become packed 64×32 or smaller operations with zero offsets. The client poisons the target and checks the complete output, source and padding after a successful synchronous control call. Only readback reaches the caller as verified pixels. The first failure disables further submissions by that client. CPU fallback uses separate caller-owned memory and increments distinct counters. Neither CPU composition nor CPU fallback contributes to verified tiles. A close error remains visible on later close calls.

The full-build BitmapDrawingEngine fill adapter uses a private transaction for larger or unaligned clipped rectangles. It commits only after every tile verified and both handles and the file closed successfully. A failure leaves the original bitmap intact for DrawingEngine. This adapter opens a client per operation. The reusable client also exposes Copy and constant-opacity composition. The desktop compositor and accelerant do not yet route their general operations through it.

## M3

`ScreenDamage` takes the exact union of logical damage in a heap-resident 1920×1200 bitset. It merges contiguous runs before rotating. Overlapping updates publish each dirty pixel once and preserve clean holes. The existing quarter-turn staging and front-row store routines support 90 and 270 degrees. The physical buffer must be a distinct 1200×1920 surface with a 4800-byte pitch. Only the display owner may supply it. The module performs no device mapping, display takeover, page flip or mode change.

The caller supplies monotonic timestamps and an observed frame interval. A deferred or invalid presentation retains all dirty pixels. A published result means the CPU stores completed. Display retrace, missed presents, tear-free output and frame latency require separate measurements.

## Reproduction and limits

From the repository root run `bash tests/run002-tiled/check.sh` and `python3 -B tests/run002_app_server_adapter.py`. The host target links the production ioctl driver, adapter and CopyJob. It substitutes OS hooks, the render service and the physical device. In particular the service model cannot demonstrate ownership transfer, repeated hardware dispatch or GPU activity. The real CP37-D one-attempt rule remains in force.

Tests include signed clipping, unequal pitches, overlapping scrolls, composition, readback faults, failed middle tiles and close, handle isolation between clients and teams, and stale handles after reopen. A full-size fill needs 1,140 verified model tiles. A subsequent copy reaches the existing 2,046-tag limit and finishes through counted CPU fallback. The damage tests compare both SIMD and scalar output against a pixel-by-pixel reference, including guard bytes, clipping, holes, deadline deferral and clock rollback.

The private render-v1 handles persist, while CopyJob still creates per-request DMA storage. Repeated native submissions require a separately qualified long-lived owner. Native compilation, actual compositor activation, throughput against RC2 and physical verification remain distinct qualification steps.
