# TL18 Dot: sparse windows and AVC pre-publication

Base f7772b6f0cf81af7026a63ea7ed73cff5fdbcdc3. Transfer patch SHA256 54a2bda18e8d4205ecaa4b7144b8c9d56142491f5b9fdac1e6e8b218288a2714; AVC prepublication patch SHA256 4c062ebe51c09e5332e97928484a504bcd1e21bf87661df8ff862da016a33c48. Host model only. These changes do not authorize execution or modify protected memory, engine ownership or RC2; the actual native B picture route remains unavailable.

## Independent replay: ASan/UBSan

```
PASS seed=150018 sessions=21 requests=696 full=296 trimmed=270 split=48 keeps=109 failures=21 refused=241 held=21 presents=469 external=179 skipped=167 turns=21 GPU=NOT_RUN
Component staging complete. 224 files inventoried.
TL17_DESKTOP_STAGED 20 render service absent, CPU fallback
TL18_DESKTOP_STAGED 23 frame ABI opt-in, GPU=NOT_RUN
TL18_DESKTOP_RUN=STAGED MANUAL_ONLY DEVICE_OPEN=0 NATIVE_COMPILE=NOT_RUN
TL18_LATE_ROTATION=STAGED ROTATION_CHANGED=0 PROBE=NOT_RUN
TL18_VERIFIED_COMPOSITOR=STAGED files=32 SETTINGS_WRITTEN=0 GPU=NOT_RUN
PROJECT_ROWS angle=90 checks=45 full_B=61122256 edited_B=92376 per_direction=1 GPU=NOT_RUN
PROJECT_SCROLL angle=90 clipped=6 full_clears_after_first=0 deferred=1 gap_refused=1 GPU=NOT_RUN
PROJECT_ROWS angle=270 checks=45 full_B=61122256 edited_B=92376 per_direction=1 GPU=NOT_RUN
PROJECT_SCROLL angle=270 clipped=6 full_clears_after_first=0 deferred=1 gap_refused=1 GPU=NOT_RUN
WINDOW angle=90 sequence=8 copy=4 fill=2 batch=2 pixels=2629604 drop=1 GPU=NOT_RUN
WINDOW steady_ops=472 full_clears=0 GPU=NOT_RUN
WINDOW angle=90 deferred=16 full_clears=0 GPU=NOT_RUN
WINDOW angle=90 sequence=480 copy=240 fill=120 batch=120 pixels=157776240 drop=0 GPU=NOT_RUN
WINDOW angle=270 sequence=8 copy=4 fill=2 batch=2 pixels=2629604 drop=1 GPU=NOT_RUN
WINDOW steady_ops=472 full_clears=0 GPU=NOT_RUN
WINDOW angle=270 deferred=16 full_clears=0 GPU=NOT_RUN
WINDOW angle=270 sequence=480 copy=240 fill=120 batch=120 pixels=157776240 drop=0 GPU=NOT_RUN
PASS staged WindowBuffer to wrapped BCS, guarded pitches, partial fills, stale orientation, lost return
PASS staged window markers, refusal accounting, two dispatch intervals per picture, invalid joins rejected GPU=NOT_RUN
PASS CPU front store timing, fallback accounting, stale ring and owner remap checks scanout=UNMEASURED
PACING model=timer n=120 injected_us=700 baseline_drift_us=83300 drift_us=700 retrace=UNAVAILABLE scanout=UNMEASURED
PACING interrupted=1/3 recovered=2 absolute_deadline=1 retries_bounded=4 hardware_verdict=NONE
CANARY admission_before_share=OK after_share=ALIAS after_remap=ALIAS GPU=NOT_RUN
PASS staged app_server → Live reporter → independent Python replay n=420 scanout=UNMEASURED
PASS suite pacing + traffic synthetic=1 negatives=106 hardware_verdict=NONE
TL18_LOG_SETTINGS_SHA256=57c679f72096738f2bd3a4d55df442c349b42fef5f7641262c212eccd7b2a542
CAPACITY model_s=60 BCScount=14400 KERN_B=199072 total_B=822406 filtered_B=177092 rows=1632 default_lost=0 profile_lost=0
CAPACITY model_s=105 BCScount=25200 KERN_B=344622 total_B=1336596 filtered_B=306054 rows=2814 default_lost=1 profile_lost=0
CAPACITY peak_row_B=293 nine_logs_and_timing_model_B=84790400 directory_B=3751 ZIP_overhead_B=6484 CRC=OK GPU=NOT_RUN
PASS syslog receipt retention, interrupted rotation refusal, sender split, DROP, TRUNC, row limit
```

Window model compares 5 distant edits: old modeled full envelopes 30530336 -> 61584 per direction per orientation, preexisting one-row optimization 30792 B unchanged. 61122256 B field is hypothetical full-window comparison, not actual measured old transfer. No physical DMA measurements.

## Typed AVC prepare verification with pinned Intel reference

```
AVC_DPB_TRACE dpb=4 reorder=2 B=1235 reference_B=585 av30=59e24e9cab7566fd40192956f3d5f78052334324545fbe3523e73f12d34c3b03
AVC_DPB_EPOCH epoch=1 idr=0 cut=0 stop=1950 preroll=0 tail=2 pending=0
AVC_REFERENCES epoch=1 L0_L1=3120 stale_refused=41860 MFX_FIELDS=INTEL_GEN12 allocator=INTEL_ORDERED GPU=NOT_RUN
AVC_STORES epoch=1 dummy_idr=65 slots_differ=3900 lists_differ=1950 overlaps=520 unused=25220 reused=1945 objects=17810 refused=160290 addresses=NONE GPU=NOT_RUN
AVC_PREPUBLICATION epoch=1 verified=1950 modified_refused=409500 retired_refused=1950 GPU=NOT_RUN
AVC_LIFETIME epoch=1 presentation_only=650 retained_after_output=1236 ended_after_output=714 refs=5980 stale_reuse=1945 idr_discard=64 refused=7795 GPU=NOT_RUN
AVC_DPB_FULL va_pictures=1950 idr=65 B=1235 reference_B=585 modified=585 mmco1=1105 frame_num_wraps=65 missing_initial_DTS=2 dpb_peak=4 asymmetric=585 rejected=23
AVC_DPB_EPOCH epoch=2 idr=120 cut=127 stop=148 preroll=7 tail=0 pending=2
AVC_REFERENCES epoch=2 L0_L1=48 stale_refused=644 MFX_FIELDS=INTEL_GEN12 allocator=INTEL_ORDERED GPU=NOT_RUN
AVC_STORES epoch=2 dummy_idr=1 slots_differ=60 lists_differ=30 overlaps=8 unused=388 reused=25 objects=274 refused=2466 addresses=NONE GPU=NOT_RUN
AVC_PREPUBLICATION epoch=2 verified=30 modified_refused=6300 retired_refused=30 GPU=NOT_RUN
AVC_LIFETIME epoch=2 presentation_only=10 retained_after_output=19 ended_after_output=9 refs=92 stale_reuse=25 idr_discard=0 refused=115 GPU=NOT_RUN
AVC_DPB_EPOCH epoch=3 idr=0 cut=5 stop=21 preroll=5 tail=0 pending=2
AVC_REFERENCES epoch=3 L0_L1=36 stale_refused=483 MFX_FIELDS=INTEL_GEN12 allocator=INTEL_ORDERED GPU=NOT_RUN
AVC_STORES epoch=3 dummy_idr=1 slots_differ=42 lists_differ=21 overlaps=6 unused=299 reused=18 objects=207 refused=1863 addresses=NONE GPU=NOT_RUN
AVC_PREPUBLICATION epoch=3 verified=23 modified_refused=4830 retired_refused=23 GPU=NOT_RUN
AVC_LIFETIME epoch=3 presentation_only=7 retained_after_output=14 ended_after_output=7 refs=69 stale_reuse=18 idr_discard=0 refused=87 GPU=NOT_RUN
AVC_DPB_EPOCH epoch=4 idr=1920 cut=1939 stop=1950 preroll=19 tail=2 pending=0
AVC_REFERENCES epoch=4 L0_L1=48 stale_refused=644 MFX_FIELDS=INTEL_GEN12 allocator=INTEL_ORDERED GPU=NOT_RUN
AVC_STORES epoch=4 dummy_idr=1 slots_differ=60 lists_differ=30 overlaps=8 unused=388 reused=25 objects=274 refused=2466 addresses=NONE GPU=NOT_RUN
AVC_PREPUBLICATION epoch=4 verified=30 modified_refused=6300 retired_refused=30 GPU=NOT_RUN
AVC_LIFETIME epoch=4 presentation_only=10 retained_after_output=20 ended_after_output=10 refs=92 stale_reuse=25 idr_discard=0 refused=115 GPU=NOT_RUN
AVC_DPB=PASS libavcodec=61 labels_CPU=2029 VA=MODEL surfaces=80/80 high_ip=REFUSED GPU=NOT_RUN scanout=UNMEASURED
```

## Private Media Kit staged source baseline

```
534bd7e8aa50f3caaed13e92fe46e82f52cedf943a1dc6d2b7e2fe62cb5d78fe src/add-ons/media/plugins/ffmpeg/AVFormatReader.cpp
6067a755228ba8b046df25841cf789ecc3fd56ad389e14ffa1c159539d13ff0d src/apps/mediaplayer/supplier/ProxyVideoSupplier.cpp
5e5146def2893328ff42b23b9e61a718256447adef435abb7081a4cc2f4fa4f5 src/apps/mediaplayer/supplier/MediaTrackVideoSupplier.cpp
5a4360dcbe8ed1de384fb46c08c4f3100613d53c7d000e5406e0759fa623b442 src/apps/mediaplayer/Jamfile
da2b45cbbd73321981f6e0008b3893798062bb5a8e500765072e02ce411ef995 src/add-ons/media/plugins/ffmpeg/AVCodecDecoder.cpp
daabd330441effbdcd2b7fdb8f416fab205c5fcde9ac1ee1fa7154b3335e85a3 src/add-ons/media/plugins/ffmpeg/Run002StreamClient.h
7caf270934a0442e6bc203ab89338222fc7941c12a864041424698d73cb02fe0 src/add-ons/media/plugins/ffmpeg/Run002TimeWindow.h
a891b04e1c1657c20fa9cb154d5a3b6b84f390b3e5d0ecc79799dde3da80aa41 src/add-ons/media/plugins/ffmpeg/Run002StreamWire.h
039f5d101f4a085cf3f4dc4a4393fe06a96c9b4b7e921f224316d38848b933f5 src/apps/mediaplayer/media_node_framework/video/VideoProducer.cpp
8fb82194ee93e4efc55ac20bd61f58ab90c707b9d0067cb8d6ee76cf1bc3f007 src/add-ons/media/plugins/ffmpeg/N150DirectProtocol.h
ab5bf884053271dd012c93bfb18548bf833e34971dd7aa84d4688cc3986f1d37 src/add-ons/media/plugins/ffmpeg/N150DirectSlot.h
ab5bf884053271dd012c93bfb18548bf833e34971dd7aa84d4688cc3986f1d37 src/apps/mediaplayer/media_node_framework/video/N150DirectSlot.h
0606d9356fb2c730e0c5be6c28ecd765f240a3b3015c1935f18e05b3b0bc988d src/apps/n150-va-direct/integration/NativeDirectWorker.cpp
0a558835de5ce5eef0d664d37119e7db6d0c7dd152d79eb9004cf1c8fc369a1f src/apps/n150-va-direct/app_server/N150DirectWorker.h
0561c73f1f079a0e32bd61c095c19f28aa3df1768c6fb8c3ff4114db1e709f1a src/apps/n150-va-direct/app_server/N150DirectDisplay.h
d1315e0ef41fd94b760dec58c19f61bd7406b6f8b52139cf3adc8c0b452251aa src/apps/n150-va-direct/app_server/N150DirectGeometry.h
ab5bf884053271dd012c93bfb18548bf833e34971dd7aa84d4688cc3986f1d37 src/apps/n150-va-direct/app_server/N150DirectSlot.h
8fb82194ee93e4efc55ac20bd61f58ab90c707b9d0067cb8d6ee76cf1bc3f007 src/apps/n150-va-direct/app_server/N150DirectProtocol.h
29715f4096915ce950051054d506aa93f89a4009cf1f3e4758c77ae44d36cf56 src/apps/n150-va-direct/app_server/N150VideoImport.h
9cbdf68c8d4c1384c53403386228ee6d795401f2fe2a0e686bdadc77feeb0dc0 src/apps/n150-va-direct/app_server/N150VideoSession.h
ce87ef81fd992f45d6df7229ca61ef34eab76bc5922232db5086bb8382efde86 src/apps/n150-va-direct/app_server/N150VaTransfer.h
603b7691d1e8313e078a1340766140c34691768a8cc8e389a26f87c44876dfa0 src/apps/n150-va-direct/app_server/N150WindowWorker.h
9c60a33bd1f49c946d8c679ebd7cc50ed0c3b7a46fe7175d7c4960d049e916da src/apps/n150-va-direct/research/tl17-window/present/AvPlaneUpload.h
6237fd2b0b7ba70bce6972619a8aaf48eb3f69a93987d8b84c4677c411aef55b src/apps/n150-va-direct/research/tl17-window/present/DesktopVideo.h
7ed97f856f71a57ca88e09fe0b1163792e1e583848207717f22bf8cc88d43a41 src/apps/n150-va-direct/rcs/IrisClientApi.h
4070e57ea746c4758806231a3fba938173e0d0cb29e091abc496a3eb253e172c src/apps/n150-va-direct/rcs/RcsGlExchange.h
434dafbb6c1e41fe5a33c650fc514018c9b57c0b76d43d0d8ae8787eae94c26f src/apps/n150-va-direct/media/Run002StreamWorker.h
a891b04e1c1657c20fa9cb154d5a3b6b84f390b3e5d0ecc79799dde3da80aa41 src/apps/n150-va-direct/media/Run002StreamWire.h
efc276f8e0bbb7c3549b3f6d72f9f6a97053ac1538298f15a042aa3695dc9a2b src/apps/n150-va-direct/media/Run002VaDecoder.h
b1433da7d48dae38e24fd13979c0c74bda15db15448795861c950d31798d8bfe src/apps/n150-va-direct/media/Run002VaProfile.h
57fc03db7f8b1db1d9eefbf77d0336e40c5f2273b7d2db5ea08f91e35b2b731f src/apps/n150-va-direct/media/Run002VaPlayback.h
0079dc8b6b81f53092773b4d062e29ad1e689fcd7e7ad8f3bb2f65fe5dbd6beb src/apps/n150-va-direct/media/Run002PlaneProtocol.h
417ff78eed4bae0662d50628b32c0e4e65cce06050736b4b9aaafdbc433fc90f src/apps/n150-va-direct/media/Run002VideoConvert.h
642a7813a8aecb86a37981de725416722b46e5c451da8d50b2bcf8b2ea62a658 src/apps/n150-va-direct/media/Run002YuvDisplay.h
a38ad72590c5d70187d7aa4880ca7459e729184c827d44d357a17d25e03ee7fe src/apps/n150-va-direct/media/Run002CpuFrame.h
43769ae71afa2edcbf6173faef9db9c3c1cf7d91421cf6a33f970e76372ccd7a src/apps/n150-va-direct/media/Run002CopySurface.h
9753d79a2bdea2b04d547425ad49aaedf5555a17bc8f739ac3476cdaf6d917c2 src/apps/n150-va-direct/media/Run002SurfaceQueue.h
ff9f4ccc07878f633abf86bb74901b38e9b6c99bf472c7bf17337b9ce467ce03 src/apps/n150-va-direct/media/Run002PresentWindow.h
60121206f7c432cd151d98de216cc4ca1231c774d538072bb5cce640f42abb8f src/apps/n150-va-direct/media/gmmlib/LinearSurface.h
4e62a8355e6220fe23c9645813bafe114d7fcd143f4186fe3df8a1009c8d4add src/apps/n150-va-direct/render/RenderMediaAbi.h
TL18_DIRECT=opt_in default=unchanged native_worker=staged_only
DIRECT_APP_STAGING=PASS PRIVATE_KIT=1 SYSTEM_HANDLERS=0
DIRECT_STAGING=PASS NATIVE_COMPILE=NOT_RUN
HOST_PLAYER private=0 audio_minus_video_base_us=100000 buffers=12000 short=2017 crossed_guard=2008 wrong_offset=6983 devices=NONE
HOST_PLAYER private=1 audio_minus_video_base_us=0 buffers=12000 short=0 crossed_guard=0 wrong_offset=0 devices=NONE
HOST_PLAYER_ROUTE private=0 stride_first_pts=33333 failed_attempts=2 invalid_audio_rejected=0 registry=MOCK clock=MOCK hardware=NOT_RUN
HOST_PLAYER_ROUTE private=1 stride_first_pts=0 failed_attempts=1 invalid_audio_rejected=8 registry=MOCK clock=MOCK hardware=NOT_RUN
HOST_PCM_CACHE=PASS stereo_cases=3075 mismatched=0 long_position_cases=1025 long_mismatched=0 sync_refill=48/48 error_reported=1 suffix_intact=1 hits=4096 temporary_list_adds=0 mixer=MOCK speaker=UNMEASURED
HOST_PLAYBACK_TRACE=PASS transitions=play-pause-seek-resume reopen=1 replay=1 concurrent=2000 overflow=REJECTED prefetch=1 cache_miss=1 mixer=MOCK panel=UNMEASURED
AV_SESSION_HOST=PASS model_frames=400 negative=12 tamper_rejected=8 decoded_label_tests=1200 clock=MOCK media=MOCK closed=1 GPU=NOT_RUN
AV24_HOST=PASS model_labels=1440 rate_mismatches_rejected=3 CPU_ONLY=1
AV_MISSING_VLD_WORKER=BLOCKED decode=NONE
AV_MINUTE_HOST=PASS model_rates=24,30,60 altered_logs=17 negative=18 logical_reads=2 output_hz=44100 missed_run=2 late_run=3 gap_us=500000 clock=MOCK cpu=MOCK media=MOCK closed=1 GPU=NOT_RUN
AV_REPLAY_HOST=PASS fps=24,30,60 edge_skips=5 repeat_gap=1 drift_us=-5000 clock_delta_us=5995 missing_edge_drift=UNKNOWN altered_returns=4 CRC=OK GPU=NOT_RUN
DIRECT_VISIBLE_GEOMETRY=PASS crop=validated bitdepth=pinned resize=requires_reopen GPU=NOT_RUN
N150Player private_ffmpeg=-1 fallback=software system_image=2
N150Player private_ffmpeg=-1 fallback=software system_image=2
N150Player private_ffmpeg=-1 fallback=software system_image=2
N150Player private_ffmpeg=-1 fallback=software system_image=2
DIRECT_PACKAGE_POLICY=PASS HOST_MODEL=1
HOST_WINDOW_PUBLISH=PASS synchronous=18 retained=1 expose=2 invalid=8 resize=2 lock_failure=1
DIRECT_LOADER_SYMBOLS=PASS EXECUTED=0
HOST_DIRECT_LOADERS=PASS STAGED_SOURCE=1 RUNTIME=Linux WINDOW=fixture NEGATIVE=25 ELF_REFUSALS=4 GPU=NOT_RUN
HOST_DIRECT_HOOK=PASS STAGED_PROGRAMS=2 FAILURES_REJECTED=2 QEMU=NOT_RUN
PASS private player host headers + model windows=2 frames=8 moves=16 negative=38 decode=CPU TARGET=NOT_RUN GPU=NOT_RUN
DIRECT_NATIVE_STAGING=PASS IMMUTABLE=PASS ELF_POLICY=PASS HOST_ONLY=1 NATIVE_COMPILE=NOT_RUN
```

First integration system suite PASS 146. #147 is in progress on the parent code and does not contain this update; no overlapping Live build. No hardware or physical panel qualification.
