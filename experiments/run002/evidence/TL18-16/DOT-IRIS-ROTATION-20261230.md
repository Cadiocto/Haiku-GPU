# TL18 Dot: production Iris texture allocations and screen rotation

Base f88bcffcc8d774dbba134ec9044cee13b8747a06; pinned Mesa 236dab66a36e8976c4774f49ebf828bec17f6df1; #39 artifact SHA 5b291b18bc320c9b496dc3215b2d894e933d4cb600420a3d1d7cd4f9f76bf9ba. SHA256SUMS 159 PASS. New source allocation policy only; no new GPU authorization, no hardware command submission change or altered fence logic.

## Host artifact analysis

```
IMAGE_STORAGE cold draw 1 writer_bytes=[2464] shared_with_vertex_slab=8 extra_writable=0 direct_inputs=8 targets=2 post_sync=233 GPU=NOT_RUN
IMAGE_STORAGE cold draw 17 writer_bytes=[2464] shared_with_vertex_slab=8 extra_writable=0 direct_inputs=8 targets=2 post_sync=233 GPU=NOT_RUN
IMAGE_STORAGE cold texture 1 writer_bytes=[3408] shared_with_vertex_slab=0 extra_writable=30 direct_inputs=2 targets=1 post_sync=277 GPU=NOT_RUN
IMAGE_STORAGE cold texture 17 writer_bytes=[3408] shared_with_vertex_slab=0 extra_writable=30 direct_inputs=2 targets=1 post_sync=277 GPU=NOT_RUN
IMAGE_STORAGE cold-separated draw 1 writer_bytes=[2464] shared_with_vertex_slab=0 extra_writable=0 direct_inputs=16 targets=4 post_sync=233 GPU=NOT_RUN
IMAGE_STORAGE cold-separated draw 17 writer_bytes=[2464] shared_with_vertex_slab=0 extra_writable=0 direct_inputs=16 targets=4 post_sync=233 GPU=NOT_RUN
IMAGE_STORAGE cold-separated texture 1 writer_bytes=[3408] shared_with_vertex_slab=0 extra_writable=30 direct_inputs=2 targets=1 post_sync=277 GPU=NOT_RUN
IMAGE_STORAGE cold-separated texture 17 writer_bytes=[3408] shared_with_vertex_slab=0 extra_writable=30 direct_inputs=2 targets=1 post_sync=277 GPU=NOT_RUN
IMAGE_STORAGE cold-renew draw 1 writer_bytes=[2464] shared_with_vertex_slab=0 extra_writable=0 direct_inputs=16 targets=4 post_sync=233 GPU=NOT_RUN
IMAGE_STORAGE cold-renew draw 17 writer_bytes=[2464] shared_with_vertex_slab=0 extra_writable=0 direct_inputs=16 targets=4 post_sync=233 GPU=NOT_RUN
IMAGE_STORAGE cold-renew texture 1 writer_bytes=[1624] shared_with_vertex_slab=0 extra_writable=0 direct_inputs=32 targets=1 post_sync=217 GPU=NOT_RUN
IMAGE_STORAGE cold-renew texture 17 writer_bytes=[1624] shared_with_vertex_slab=0 extra_writable=0 direct_inputs=32 targets=1 post_sync=217 GPU=NOT_RUN
```

Full pinned production Mesa stage-iris.py PASS; no-op prepare.py PASS; standalone check-image-storage.py PASS 6144 combinations; wrong blob refused. Client-source/series-reader/server-series generators succeeded and one renew switch present.

## EGL host replay

```
PROBE driver=llvmpipe workload=draw reclaim=client
PASS adapter=llvmpipe cycles=2 contexts=4 frames=32 exact_pixels=35840 resizes=6 stale_refused=32 rcs_receipts=NOT_RUN scanout=NOT_RUN
EXCHANGE frames=32 released_sync=96 released_targets=8 released_pbo=2 cpu_already=32 cpu_satisfied=0 client_reclaims=32 server_reclaims=0 retired_inputs=0 GPU=NOT_RUN
PROBE driver=llvmpipe workload=draw reclaim=server
PASS adapter=llvmpipe cycles=2 contexts=4 frames=32 exact_pixels=35840 resizes=6 stale_refused=32 rcs_receipts=NOT_RUN scanout=NOT_RUN
EXCHANGE frames=32 released_sync=96 released_targets=8 released_pbo=2 cpu_already=32 cpu_satisfied=0 client_reclaims=0 server_reclaims=32 retired_inputs=0 GPU=NOT_RUN
MATCH driver=llvmpipe workload=draw pixels=35840 sha256=7572640ea1027610f25af460c0721eab315936a1118b9e919e0a155e3d2af70a
PROBE driver=llvmpipe workload=texture reclaim=client
PASS adapter=llvmpipe cycles=2 contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0 scanout=NOT_RUN
EXCHANGE frames=36 released_sync=108 released_targets=4 released_pbo=4 cpu_already=36 cpu_satisfied=0 client_reclaims=36 server_reclaims=0 retired_inputs=60 GPU=NOT_RUN
PROBE driver=llvmpipe workload=texture reclaim=server
PASS adapter=llvmpipe cycles=2 contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0 scanout=NOT_RUN
EXCHANGE frames=36 released_sync=108 released_targets=4 released_pbo=4 cpu_already=36 cpu_satisfied=0 client_reclaims=0 server_reclaims=36 retired_inputs=60 GPU=NOT_RUN
MATCH driver=llvmpipe workload=texture pixels=9740288 sha256=2dd9a6ba14aed50ec0659f92ba351697cd01101c11745085ed951c3b23dd7475
NEGATIVE driver=llvmpipe reclaim=client refused=5
NEGATIVE driver=llvmpipe reclaim=server refused=5
PROBE driver=softpipe workload=draw reclaim=client
PASS adapter=softpipe cycles=2 contexts=4 frames=32 exact_pixels=35840 resizes=6 stale_refused=32 rcs_receipts=NOT_RUN scanout=NOT_RUN
EXCHANGE frames=32 released_sync=96 released_targets=8 released_pbo=2 cpu_already=32 cpu_satisfied=0 client_reclaims=32 server_reclaims=0 retired_inputs=0 GPU=NOT_RUN
PROBE driver=softpipe workload=draw reclaim=server
PASS adapter=softpipe cycles=2 contexts=4 frames=32 exact_pixels=35840 resizes=6 stale_refused=32 rcs_receipts=NOT_RUN scanout=NOT_RUN
EXCHANGE frames=32 released_sync=96 released_targets=8 released_pbo=2 cpu_already=32 cpu_satisfied=0 client_reclaims=0 server_reclaims=32 retired_inputs=0 GPU=NOT_RUN
MATCH driver=softpipe workload=draw pixels=35840 sha256=7572640ea1027610f25af460c0721eab315936a1118b9e919e0a155e3d2af70a
PROBE driver=softpipe workload=texture reclaim=client
PASS adapter=softpipe cycles=2 contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0 scanout=NOT_RUN
EXCHANGE frames=36 released_sync=108 released_targets=4 released_pbo=4 cpu_already=36 cpu_satisfied=0 client_reclaims=36 server_reclaims=0 retired_inputs=60 GPU=NOT_RUN
PROBE driver=softpipe workload=texture reclaim=server
PASS adapter=softpipe cycles=2 contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0 scanout=NOT_RUN
EXCHANGE frames=36 released_sync=108 released_targets=4 released_pbo=4 cpu_already=36 cpu_satisfied=0 client_reclaims=0 server_reclaims=36 retired_inputs=60 GPU=NOT_RUN
MATCH driver=softpipe workload=texture pixels=9740288 sha256=2dd9a6ba14aed50ec0659f92ba351697cd01101c11745085ed951c3b23dd7475
NEGATIVE driver=softpipe reclaim=client refused=5
NEGATIVE driver=softpipe reclaim=server refused=5
PASS two-context software EGL, original CPU readback, client/server reclaim, fault_injections=20 GPU=NOT_RUN
```

## Screen rotation host replay

```
PASS TL14 host model rotation=90 frames=40 + 1 lost ACK, clipped Fill/Copy, cursor hole and exact full buffers, draw_to_front_us p50=2123 p95=2334 front_only_us p50=41 p95=71 (no GPU or vblank)
PASS TL14 host model rotation=270 frames=40 + 1 lost ACK, clipped Fill/Copy, cursor hole and exact full buffers, draw_to_front_us p50=2052 p95=2295 front_only_us p50=34 p95=38 (no GPU or vblank)
PASS aligned front stores and short/four-row transpose, 43520 clips, all 64 phases, 90/270, exactly one fence, guards
PASS TL14 host front order 90/270, one fence per nonempty disjoint or union batch, small rows, streaming stores, retained cursor and deferral
PASS TL09 M3 logical union, clipped composition, monotonic pacing, 90/270, 1920x1200 -> 1200x1920 stride 4800
PASS TL09 M3 logical union, clipped composition, monotonic pacing, 90/270, 1920x1200 -> 1200x1920 stride 4800
```

Full tests/run002-tiled/check.sh rc=0. Host timings only; physical memory, panel and GPU not tested. No claim of native or physical approval. Native build requested on integration commit following this evidence.

## AVC reference lifetimes and Media Kit geometry

AVC patch SHA256 e24bbae51948a71d507e1c187ba77090b794b0c92ff62ceec1d5c57040415393. Integrated `check-dpb.sh` with FFmpeg 7.1.6/libva 2.22, ASan/UBSan rc=0:

```
AVC_DPB_TRACE dpb=4 reorder=2 B=1235 reference_B=585 av30=59e24e9cab7566fd40192956f3d5f78052334324545fbe3523e73f12d34c3b03
AVC_DPB_EPOCH epoch=1 idr=0 cut=0 stop=1950 preroll=0 tail=2 pending=0
AVC_REFERENCES epoch=1 L0_L1=3120 stale_refused=41860 MFX_FIELDS=LOCAL allocator=MODEL GPU=NOT_RUN
AVC_STORES epoch=1 dummy_idr=65 slots_differ=3900 lists_differ=1950 overlaps=520 unused=25220 reused=1945 objects=17810 refused=160290 addresses=NONE GPU=NOT_RUN
AVC_LIFETIME epoch=1 presentation_only=650 retained_after_output=1236 ended_after_output=714 refs=5980 stale_reuse=1945 idr_discard=64 refused=7795 GPU=NOT_RUN
AVC_DPB_FULL va_pictures=1950 idr=65 B=1235 reference_B=585 modified=585 mmco1=1105 frame_num_wraps=65 missing_initial_DTS=2 dpb_peak=4 asymmetric=585 rejected=23
AVC_DPB_EPOCH epoch=2 idr=120 cut=127 stop=148 preroll=7 tail=0 pending=2
AVC_REFERENCES epoch=2 L0_L1=48 stale_refused=644 MFX_FIELDS=LOCAL allocator=MODEL GPU=NOT_RUN
AVC_STORES epoch=2 dummy_idr=1 slots_differ=60 lists_differ=30 overlaps=8 unused=388 reused=25 objects=274 refused=2466 addresses=NONE GPU=NOT_RUN
AVC_LIFETIME epoch=2 presentation_only=10 retained_after_output=19 ended_after_output=9 refs=92 stale_reuse=25 idr_discard=0 refused=115 GPU=NOT_RUN
AVC_DPB_EPOCH epoch=3 idr=0 cut=5 stop=21 preroll=5 tail=0 pending=2
AVC_REFERENCES epoch=3 L0_L1=36 stale_refused=483 MFX_FIELDS=LOCAL allocator=MODEL GPU=NOT_RUN
AVC_STORES epoch=3 dummy_idr=1 slots_differ=42 lists_differ=21 overlaps=6 unused=299 reused=18 objects=207 refused=1863 addresses=NONE GPU=NOT_RUN
AVC_LIFETIME epoch=3 presentation_only=7 retained_after_output=14 ended_after_output=7 refs=69 stale_reuse=18 idr_discard=0 refused=87 GPU=NOT_RUN
AVC_DPB_EPOCH epoch=4 idr=1920 cut=1939 stop=1950 preroll=19 tail=2 pending=0
AVC_REFERENCES epoch=4 L0_L1=48 stale_refused=644 MFX_FIELDS=LOCAL allocator=MODEL GPU=NOT_RUN
AVC_STORES epoch=4 dummy_idr=1 slots_differ=60 lists_differ=30 overlaps=8 unused=388 reused=25 objects=274 refused=2466 addresses=NONE GPU=NOT_RUN
AVC_LIFETIME epoch=4 presentation_only=10 retained_after_output=20 ended_after_output=10 refs=92 stale_reuse=25 idr_discard=0 refused=115 GPU=NOT_RUN
AVC_DPB=PASS libavcodec=61 labels_CPU=2029 VA=MODEL surfaces=80/80 high_ip=REFUSED GPU=NOT_RUN scanout=UNMEASURED
```

DIRECT geometry patch SHA256 f29d870aac673cb024e37d2ebb257525631f7e1c9d769932e3c482fc2e5bfecd. `g++ -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all -Iexperiments/run002/app_server tests/run002-tl18-desktop/direct-geometry.cpp` rc=0: DIRECT_VISIBLE_GEOMETRY=PASS crop=validated bitdepth=pinned resize=requires_reopen GPU=NOT_RUN. Synthetic direct-worker linked by isolated worker; physical and native not tested. No hardware admission change.

Strict `-Wshadow -Werror` compile initially caught a parameter shadowing Data::pitch; corrected name to frontPitch, same address arithmetic, strict compile rc=0. Updated rotation patch SHA256 86c6c5911cf92a53e058ad20fa5f63098bedaca71bcf8e2912b04992203d9478.

```

TRANSFER VA_bytes=245760 GL_bytes=245760
BITMAP verified=36864000 saved=0
WINDOW 128x80 coded=128x80 frames=16 reads=16 checked=9216000 synthetic=1 scanout=NOT_RUN

DIRECT_WINDOW_IPC=PASS 128x80 visible_frames=16 VCS=NOT_RUN


TRANSFER VA_bytes=50135040 GL_bytes=33177600
BITMAP verified=33638400 saved=3225600
WINDOW 1920x1080 coded=1920x1088 frames=16 reads=16 checked=9216000 synthetic=1 scanout=NOT_RUN

DIRECT_WINDOW_IPC=PASS 1920x1080 visible_frames=16 VCS=NOT_RUN

```

Intel reference pinned d3c30f6dddb43bd7b1b0a4d38a0d0ba47dda5726 checked 10 blobs; model 65 empty IDR dummy constructors PASS.
