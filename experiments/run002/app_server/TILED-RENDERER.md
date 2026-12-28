# Tiled rendering and logical damage

The full development build stages `N150TiledRenderer.cpp` and `N150ScreenDamage.cpp` into the app_server drawing target through `boot/stage.sh` and `boot/n150-render-appserver.patch`. CP37-D uses its separate BCS0 staging path. These files introduce no automatic Live probe, GGTT permission, render ABI change, hardware tag renewal or additional engine.

## M2

`TiledRenderer` accepts borrowed linear XRGB8888 surfaces with explicit byte bounds and pitch. The caller serializes access and keeps both surfaces alive until the synchronous return. Copy clipping advances both origins by the same amount. The opaque CPU path uses directional row memmove for equal pitches, including overlapping views. The device path traverses the same bitmap in directional tiles for opaque scrolls. Other potentially overlapping views take a snapshot of the clipped source before any destination store. Snapshot allocation failure returns before drawing.

An explicit open creates one file descriptor and two private render-v1 handles. They persist across tiles and operations until close. Arbitrary logical rectangles become packed 64×32 or smaller operations with zero offsets. The client poisons the target and checks the complete output, source and padding after a successful synchronous control call. Only readback reaches the caller as verified pixels. The first failure disables further submissions by that client. CPU fallback uses separate caller-owned memory and increments distinct counters. Neither CPU composition nor CPU fallback contributes to verified tiles. A close error remains visible on later close calls.

The full-build BitmapDrawingEngine adapter uses a private transaction for larger or unaligned clipped fills and for overlapping offscreen CopyRect. It commits only after every tile verified and both handles and the file closed successfully. A failure leaves the original bitmap intact for DrawingEngine. This adapter opens a client per operation. The desktop compositor and accelerant do not yet route their general operations through it.

## M3

`ScreenDamage` takes the exact union of logical damage in a heap-resident 1920×1200 bitset. It merges contiguous runs before rotating. Overlapping updates publish each dirty pixel once and preserve clean holes. The existing quarter-turn staging and front-row store routines support 90 and 270 degrees. The physical buffer must be a distinct 1200×1920 surface with a 4800-byte pitch. Only the display owner may supply it. The module performs no device mapping, display takeover, page flip or mode change.

The caller supplies monotonic timestamps and an observed frame interval. A deferred or invalid presentation retains all dirty pixels. A published result means the CPU stores completed. Display retrace, missed presents, tear-free output and frame latency require separate measurements.

## TL11 desktop handoff

`DesktopQueue` connects one drawing thread to one display thread. It limits work in flight to one borrowed logical bitmap. The default path is CPU-only. An explicit `open()` before drawing requests a persistent render-v1 client for Fill and opaque Copy. Compositing with intermediate opacity stays on the CPU. The isolated component supplies this API. Live never opens this client.

1. The drawing thread calls `begin()` with an initialized 1920×1200 bitmap, a nonzero generation and a ticket to fill. Increment the generation after replacing or remapping either surface, changing logical pitch or rotating. A new generation forces a full redraw even when both virtual addresses repeat. Within a generation preserve the logical contents and modify them only through the queue's Fill and Copy calls. The display owner keeps front contents intact between updates.
2. Drawing and any verified readback complete synchronously. `submit()` publishes the damage and pixels with release ordering. The producer must keep the logical mapping alive and stop writing to it.
3. Only the display thread calls `present()`, passing the generation and a distinct, writable 1200×1920 front with pitch 4800. It acquires exclusive read access before inspecting pixels. Invalid and early attempts retain the frame. An empty damage set completes with a zero-pixel receipt. Polling while no frame is queued also returns Empty without issuing a receipt.
4. `reclaim()` acquires the matching ticket's receipt after all front stores, including the streaming-store fence. A successful `cancel()` returns ownership before the reader claims the frame. Cancellation leaves logical edits and dirty regions for the next submission. If the reader already claimed the frame, wait for a receipt or retry cancellation after deferral. No timeout revokes a reader. Close requires an idle queue. Join both threads before destruction.

This handoff synchronizes access to CPU-addressable memory. It issues no page flip and provides no GPU fence or evidence of panel scanout. The private render-v1 staging handles and the application bitmap have separate lifetimes.

## TL12 isolated desktop transfer

Only `integration/stage.py` applies `desktop-queue.patch` to the pinned
`AccelerantHWInterface`. The compositor still paces frames, notifies observers,
clips the invalidated rectangle, subtracts the software cursor and redraws it
after a successful transfer. With page flipping disabled, the locked
`_CopyBackToFront` override passes zero to four already clipped rectangles
from the synchronous RGBA32 MallocBuffer to `DesktopQueue::presentCompleted`.
It never opens render-v1. Page flips and rotations other than quarter-turns
keep the stock route. A different valid rotated resolution can use the stock
routine. An inconsistent shape or format blocks the transfer.
The CP37-D Live staging remains unchanged.

The display owner serializes the whole call. A queue using this mode cannot
also own a borrowed frame. Mode and rotation updates advance the mapping
generation even if both addresses repeat. The caller guarantees that CPU
drawing for the specified region has completed. Only a completion matching
the current generation is accepted. An unknown result, stale binding, alias
or invalid rectangle holds the transfer without permitting a stock read.
Up to four pairwise disjoint rectangles go directly to the quarter-turn
store loop after snapshotting the descriptors. Overlapping or larger lists
use the exact dirty union. The receipt covers only those
pixels, even after a binding change. A full automatic refresh here could
read outside the finished region and erase the cursor. The display owner
remains responsible for initializing a new screen.

For opaque equal-pitch CPU scrolls the source-to-destination displacement
is constant. Copying in address order opposite to that displacement protects
unread rows, and memmove protects overlaps within a row. A failed device
operation still has its original source snapshot. Subsequent CPU scrolls
avoid allocating or copying that snapshot again. Tile counters represent
the equivalent 64 × 32 coverage.

### TL12 command completion and cursor ownership

The pinned `HWInterface::CopyBackToFront` called `_DrawCursor` even if
the accelerated override rejected the copy. A stale angle therefore still
allowed a back-buffer read. A fully excluded clip also took the stock path
without checking its binding. The component rebuilds both sides of the
private virtual call with a status return. It propagates failure before
drawing the software cursor, holds on lock failure, validates an empty clip
and checks direct cursor redraws under the same lock. Cursor damage while
a frame is pending is added to the existing pending region for the next
present. Mode changes still advance the mapping generation.

In the separate borrowed-surface mode, optional `CommandReceipt` outputs
are written on successful synchronous Fill and Copy calls. They include
the ticket, generation, per-ticket ordinal and per-call work counters.
A verified tile requires readback. A lost acknowledgement on a private
tile disables that client and records CPU work for the affected tile.
Failure to accept a call leaves its output untouched. A frame receipt
identifies the ticket, generation and number of successful commands on
that ticket. Pending damage inherited from cancellation is still repainted.

The display owner can pass a clipped cursor rectangle to `present` to
keep its pixels out of the rotated stores. The complete footprint is
retained for restoration on movement or removal. Invalid and early frames
leave damage intact. The owner draws the cursor separately and must
serialize front access. An Empty receipt can mean that the entire dirty
area is under the cursor.

## TL13 synchronous desktop drawing

The isolated component patch extends the real `DrawingEngine` caller and
`AccelerantHWInterface`. The default virtual hook declines drawing on all
other interfaces. The producer uses the existing back-buffer lock and
the floating overlay lock, completes synchronously and preserves the
normal drawing transaction, invalidation and cursor exclusion. Only the
1920×1200 RGBA32 back buffer with a separate rotated 1200×1920 front and
pitch 4800 qualifies. No framebuffer pointer crosses the render ioctl.

The solid-color overload of `FillRect` uses Painter's aligned clip, requires
a single clip box and an identity transform, and preserves BGRA including
alpha. The sorted `CopyRegion` calls to `CopyRect` use the common clipped
source and destination. An offset at least as large as the drawing surface
in either axis leaves no shared pixels. Reject it before negating the
offset or converting the clipped width to an unsigned size. This also fixes
the case where a very wide source and its shifted copy each intersect the
screen separately but have no common visible displacement. Renderer
offsets, unsupported formats and page flipping keep the stock path.

`DesktopQueue::tryBlt` checks the same binding as completed presentation.
Only a render-v1 query reporting READY allows a desktop client to allocate
two private handles. A clean NOT_STARTED result permits another query
after one second. A repaint cannot start the engine. A failed operation
permanently disables this client. Overlapping copies snapshot the clipped
source before any store. A failed private tile is finished on CPU from
that source and the stock scroll is never replayed. A return of false
guarantees no destination pixel changed. Counters separate verified private
tiles from fallback work. Ticket-based drawing stays mutually exclusive
with this display-owned path. Software rotation still writes the front.

The pinned `PresentRegion` consumed pending cursor damage before
`InvalidateRegion`, which can stop at its first error. On a failed rotated
presentation the full frame now rejoins pending damage. Retrying the
presentation copies pixels again without repeating a drawing operation.
Hardware retirement, recovery and a persistent qualified native 2D owner
remain prerequisites for target use. A lost acknowledgement must keep
private DMA buffers isolated until retirement. No CP37-D Live route changes.

## TL14 desktop scroll and front publication

The synchronous desktop and borrowed queue now share in-place scrolling
without a full rectangle snapshot on render-v1. Identical pixel origins,
pitch and opaque Copy establish one grid. A positive vertical displacement
consumes tile bands from the bottom. A positive horizontal displacement
consumes each band from the right. Both directions matter for diagonal
scrolling. Inside a band the destination can cover source bytes in the
same tile or in earlier tiles only. The client already stages the whole
tile before writing the bitmap. If a device acknowledgement or readback
fails, CPU fallback starts on the still-untouched tile with the same row
order and memmove, then finishes the remaining tiles. No second submission
or stock replay occurs. Offset views, differing pitches and intermediate
opacity retain the prior overlap protections.

The previous presentation routine only issued an x86 store fence if it
explicitly used streaming instructions. A short memcpy can also write a
write-combined front mapping. Both the exact union and the disjoint path
now fence once per nonempty batch before publishing its receipt. A batch
never reads the front, and the rotated writes concern disjoint pixels.
This orders CPU stores before the receipt. It gives no vblank or physical
scanout evidence. See [write-combined framebuffers](https://docs.kernel.org/driver-api/device-io.html#ioremap-wc)
and [SFENCE](https://www.felixcloutier.com/x86/sfence).

`tests/run002-tiled/check.sh` starts the scroll matrix in a separate host
process with its own 2,046-tag budget. It checks 81 shifts including both
sides of each tile boundary and 441 lost acknowledgements covering every
tile position. The 1,962 modeled operations stay within one tag budget.
The host rejects allocation of any full snapshot and checks the rejection
with a misaligned alias. Every byte, including padding, is compared to an
independent snapshot reference. A second fixture on SSE2 hosts counts
row stores and real fences for both rotations, including a one-pixel
transfer, cursor exclusion, deferred and empty frames, duplicated damage
and mixed small and streaming rows. These checks cover only the isolated
component. The CP37-D Live route stays unchanged.

## Reproduction and limits

From the repository root run `bash tests/run002-tiled/check.sh` and `python3 -B tests/run002_app_server_adapter.py`. The host target links the production ioctl driver, adapter and CopyJob. It substitutes OS hooks, the render service and the physical device. In particular the service model cannot demonstrate ownership transfer, repeated hardware dispatch or GPU activity. The real CP37-D one-attempt rule remains in force.

The drawing fixture compiles the patched methods directly from both
patches. It times 40 host iterations of a 64×32 fill and overlapping copy,
followed by a 101×51 completed transfer at 270 degrees. Its nearest-rank
p50, p95 and count above 16,667 microseconds include simulated execution.
Neither that count nor the separate full-buffer CPU timings measure
missed hardware retraces. The native component verifier also requires
the drawing override's actual queue call in the linked app_server.

The adapter test compiles the patched caller, local copy override and
direct cursor guard against host buffer fixtures. The queue tests reject
inaccessible unfinished surfaces and a
stale completion, preserve cursor holes and compare all pixels of 32 packed
full frames per angle against a host implementation of the pinned scalar
tile loop. Another 32 overlapping CPU scrolls are compared with the
previous snapshot and tile algorithm, including padding. Order alternates
within each comparison. Wall time excludes the byte comparisons. The
samples measure host RAM and cannot predict write-combined panel latency.
A separate 48-frame test per angle moves, resizes and scrolls a window
with an excluded cursor. It times only the presentation copy. Four disjoint
pieces are compared with the general union forced by repeating the first
piece as a fifth rectangle. Both outputs are checked independently against
a per-pixel reference including the untouched area. The 16.667 ms counter
is a host budget comparison only.
The lost-acknowledgement case allows only handle release after the ioctl
and verifies nine exact CPU copies without a second submission.

The queue test exercises twelve frames through one modeled client and corrupts a Copy readback. The threaded CPU test races cancellation against presentation for 128 tickets. It then verifies 48 frames per angle, including 12 full redraws and 36 partial updates. Wall time runs from begin through reclaim. The CPU sample adds the drawing thread's work through the final draw and the display thread's successful present. Verification runs outside both intervals. The 16.667 ms comparison counts host work over a reference budget. The unpaced test cannot measure dropped display frames.

For a timing run without sanitizer overhead, run the following from the repository root. Add `-fsanitize=thread -no-pie` for a separate Linux race check.

```bash
set -e
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pthread -I"$base"/{render,app_server} \
    tests/run002-tiled/present.cpp \
    "$base"/app_server/{N150TiledRenderer,N150ScreenDamage}.cpp -o "$work/present"
"$work/present"
```

Tests include signed clipping, unequal pitches, overlapping scrolls, composition, readback faults, failed middle tiles and close, handle isolation between clients and teams, and stale handles after reopen. A full-size fill needs 1,140 verified model tiles. A subsequent copy reaches the existing 2,046-tag limit and finishes through counted CPU fallback. The damage tests compare both SIMD and scalar output against a pixel-by-pixel reference, including guard bytes, clipping, holes, deadline deferral and clock rollback.

The private render-v1 handles persist, while CopyJob still creates per-request DMA storage. Repeated native submissions require a separately qualified long-lived owner. Native compilation, actual compositor activation, throughput against RC2 and physical verification remain distinct qualification steps.

## TL16 · Persistent tile contents and compositor sampling

The isolated app_server component uses render-v1 controls and consumes
`READY` only. Both the single-surface bitmap shortcut and the tiled
offscreen adapter leave owner startup to an explicit client. The desktop
queue admits at most four readiness probes in the lifetime of an instance,
spaced by at least one second. A later startup after this window requires
a new queue. The original CPU hooks remain usable at all times. A terminal
device error drops the private slots immediately.

A single serialized fd owns two private 8 KiB handles. The source alternates
between two local staging images. The destination retains its last complete
readback while preparing the next poisoned input. An upload can omit an
entire 4 KiB chunk only if every byte already matches the fully verified
private image for that handle. The first upload is unconditional. No client
pointer, surface address or mapping generation is a content cache key.
Every BLT, destination poison change, whole output comparison and whole
Copy source check remains mandatory. Damaged device contents or lost
acknowledgements tear down the renderer before any further use. A fallback
works from the remaining bitmap pixels in scroll order. The application
bitmap is never exposed to DMA. The additional cache costs 16 KiB per
opened renderer. Full upload remains selectable for differential testing.

The independent component staging step applies `m2-compositor.patch`
after the two drawing patches. The early diagnostic Live remains distinct.
The sampler groups 120 returns from the actual compositor loop with one
progressive mode timing. A zero interval means the clock or totals are
missing, invalid or interlaced. Changes in timing reset the group. It
measures existing waits without changing scheduling. The wait result
is recorded separately for successful retrace, timeout and other results.
Wake-to-return and oldest-damage-to-return measure software processing.
A gap includes idle periods. A return can include a cancelled, empty or
failed update. Hardware scanout, event-to-photon latency, torn frames and
actual dropped frames require independent evidence.

The TL16 queue line is cumulative for one desktop queue. Verified pixels
require complete private readback. CPU pixels include work performed
inside the renderer. Stock drawing, compositor bands and rotation are
outside these counts. The renderer takes a snapshot under the overlay
lock and releases the lock before printing. Main thread CPU utilization
uses deltas of successive valid cumulative CPU times and return times.
It excludes helpers. See the [replay and counter definitions](../../../tests/run002-m2-desktop/README-RU.md).

## TL17. Bound work under the overlay lock

The externally managed DesktopQueue::tryBlt path packs a stripe of up to
2048 pixels into one private surface before writing to the destination.
The previous source is frozen for self-overlap. An eligible uniform fill
needs only one fully verified readback, including when a partial final
column or row is smaller. Replication counts as CPU work. A packed Copy
still compares bytes and requires equal tile dimensions before reuse.

The synchronous desktop path limits one call to at most 16 tile submissions
(128 KiB of tile payload per side before transfers and verification).
Above this limit a Copy uses the existing CPU row moves in overlap order.
An inactive renderer defers the large Copy to stock drawing without a
probe. In either case the decision is made before the first submission.
The explicit ticket client and raw tiled benchmarks retain all their
original tile coverage. This is a limit on requests per call, independent
of display timing. It gives no frame deadline guarantee and large unique
surfaces still need a native multi-page buffer path.

## TL17 resumed. Prepared scrolls and bounded synchronous copies

The existing Painter call now packs uneven Copy rectangles when this
saves at least two submissions and the original 16-tile bound allows
the operation. The queue retains at most 128 KiB for this synchronous
path. A 129×65 move uses five private readbacks in place of nine. The
back buffer changes only after the last result or a terminal failure.
A missing reply closes that device. The verified prefix and the frozen
CPU suffix are written once in a single logical commit.

For a producer with advance notice of a scroll, the queue also exposes
a separate off-thread interface. There is one producer under the drawing
lock. Only the worker calls `advanceScroll`. The two CPU arrays occupy
18,432,000 bytes, allocated lazily on the first preparation. They neither
extend the device mappings nor change render-v1/v2. Only a READY backend
may serve a request. Host counters are snapshots of the previous committed
state while work is outstanding.

1. Call `prepareScroll` under the lock with an already clipped source,
   destination and current binding. It freezes the source into a private
   array, records the mapping generation and issues a single-use ticket.
2. On the worker, call `advanceScroll` until Ready or Failed. More permits
   one further step. Each step submits at most one checked 8 KiB tile.
   The worker never touches borrowed logical or physical memory. Each
   byte reused from the previous committed image requires exact equality.
   Dirty pixels are gathered into a compact block and scattered after a
   full source, destination and padding check. Unchanged pixels count as
   CPU reuse. A mode change invalidates all reuse.
3. On Ready, call `tryBlt` under the lock with the same parameters and
   the ticket. All source bytes must still match. Only then can stores
   to the logical bitmap begin. A changed source discards the result.
   A wrong ticket or binding cannot publish or cancel someone else's
   request. Pass the completed damage to `presentCompleted` as usual.
4. Cancel a failed, obsolete or no-longer-needed request with
   `cancelScroll`. A running step keeps ownership until its return.
   Stop scheduling, join the worker and cancel outstanding work before
   closing or destroying the queue. No pending result authorizes a
   front-buffer read or a retry of the submitted device command.

The synchronous DrawingEngine call has no advance notice. It retains
the existing CPU route for oversized copies. The prepared interface is
exercised with a separate worker in the desktop fixture. The compositor
does not yet schedule that worker in RenkuOS. Cold population of a unique
1919×1199 image still needs 1124 LOADs. A physical multi-page GPU
allocation, panel timing and a visible target test remain outstanding.

## TL17-AQ. Live drawing call and bounded transfers

This revision supersedes the earlier large-scroll behavior above.
The staged AccelerantHWInterface calls prepareScroll and advanceScroll
for clipped moving stripes wider than 64 pixels or taller than 32 pixels
that fit in 2048 pixels. The caller still holds the overlay lock.
The public preparation default rejects larger transfers before allocation.
Only an explicit ScrollMode::Exhaustive opts into the diagnostic worker.
Private images are allocated on demand, each 8192 bytes in bounded mode.
A missed reply cancels the private ticket, leaves the logical bitmap
unchanged and allows one stock copy. No device retry is issued.

The first large desktop Copy now uses the same counted CPU move as on an
already open queue. It needs no readiness probe, scan or full snapshot.
Full-width moves in packed storage use one memmove. Padded and diagonal
moves retain overlap-safe row order. A terminal device failure still
returns the next large call to stock. The separate BitmapDrawingEngine
adapter declines both Copy and Fill above 16 rectangular tiles before
opening any device, even when the owner is ready.

Telemetry adds committed prepared scrolls, exact CPU cache hits in pixels,
direct CPU scroll pixels and discarded tickets. CPU work outside the queue
is excluded. Neither rotation nor direct large moves use a GPU frame
mapping. See [measurements and limitations](../evidence/TL17-AQ/README-RU.md).

## TL17-BD. CPU scroll totals and quarter turns

The actual CopyRect now reports an empty result if either endpoint is
entirely outside the bitmap. Zero displacement preserves its clipped
return rectangle without probing or submitting a private copy.

For an accepted synchronous Copy, cpu_scroll_px now includes CPU replicas
and recovery of a partially completed scroll. A discarded ticket contributes
no committed pixels. Prepared hits remain in cached_px. Both counters
are subsets of cpu_px. The stock path after a rejected request is outside
this queue. The compositor thread reports CPU time separately.

ScreenDamage uses an 8 KiB tile with a specialized SSE2 transpose for
complete 8 by 256 regions and the existing helper for edges. Front stores
and their final fence are unchanged. See [the paired comparison and
limitations](../evidence/TL17-BD/README-RU.md).

## TL17-DOPT. Stream aligned quarter turns from SSE2 registers

For a complete group of eight output rows, at least 256 pixels per row
and a pixel-aligned front address, ScreenDamage writes the interior
directly from the transposed registers. It finishes four output rows
per block before starting four more. Only full 64-byte lines within
the exact damage are eligible. Partial edges still use the tile.
The fixed 4800-byte front pitch and the single final fence remain
mandatory. All other layouts keep the previous staging path.

Large synchronous scrolls still use overlap-safe CPU moves. No new
GPU submission or device probe occurs. See [measurements on first-use
images and limitations](../evidence/TL17-DOPT/README-RU.md).
