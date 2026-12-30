# TL18 Dot: reproducible codec matrix and independent FF6/FF7

Base 3d94e762c9f6d70abea5b6e47d9ddc7cee201d18. Matrix patch SHA256 0c76874a886759c09b80d3cda9c9f63f0da7e80fe0503a5cc087cc410f606fc1. FF6 test patch SHA256 a5b39eee685dde27a9598b4bab4c1e25769c0dbbd2fc33354cae6cda3f195cde. Synthetic VA worker, CPU rendering, no device execution.

```
TRANSFER VA_bytes=245760 GL_bytes=245760
DIRECT_WINDOW_IPC=PASS codec=h264 depth=8 128x80 visible_frames=16 VCS=NOT_RUN
TRANSFER VA_bytes=245760 GL_bytes=245760
DIRECT_WINDOW_IPC=PASS codec=hevc depth=8 128x80 visible_frames=16 VCS=NOT_RUN
TRANSFER VA_bytes=245760 GL_bytes=245760
DIRECT_WINDOW_IPC=PASS codec=vp9 depth=8 128x80 visible_frames=16 VCS=NOT_RUN
TRANSFER VA_bytes=245760 GL_bytes=245760
DIRECT_WINDOW_IPC=PASS codec=av1 depth=8 128x80 visible_frames=16 VCS=NOT_RUN
TRANSFER VA_bytes=491520 GL_bytes=491520
DIRECT_WINDOW_IPC=PASS codec=hevc depth=10 128x80 visible_frames=16 VCS=NOT_RUN
TRANSFER VA_bytes=491520 GL_bytes=491520
DIRECT_WINDOW_IPC=PASS codec=vp9 depth=10 128x80 visible_frames=16 VCS=NOT_RUN
TRANSFER VA_bytes=491520 GL_bytes=491520
DIRECT_WINDOW_IPC=PASS codec=av1 depth=10 128x80 visible_frames=16 VCS=NOT_RUN
TRANSFER VA_bytes=50135040 GL_bytes=33177600
DIRECT_WINDOW_IPC=PASS codec=h264 depth=8 1920x1080 visible_frames=16 VCS=NOT_RUN
BASELINE_CODED_REPLY=FAIL expected_visible=1080 observed_coded=1088 VCS=NOT_RUN
DIRECT_CODEC_MATRIX=PASS profiles=7 frames=112 explicit_crop_frames=16 SYNTHETIC=1 VCS=NOT_RUN SCANOUT=NOT_RUN
```

Original receiver baseline expected failure on coded 1088, fixed receiver completes 16 visible 1080 frames. Matrix check passes through exact compiled worker using synthetic ioctl adapter. No hardware evidence.

## Actual CPU FF6/FF7 fixtures

```
AV_REFERENCE_HOST=PASS ffmpeg=n6.1.5 fps=25 labels=600 B=0 drained=0 pcm_stereo=1152000 partial_pcm_seek=PASS GPU=NOT_RUN speaker=NOT_RUN
AV_REFERENCE_HOST=PASS ffmpeg=n6.1.5 fps=24 labels=1560 B=0 drained=0 pcm_stereo=3120000 partial_pcm_seek=PASS GPU=NOT_RUN speaker=NOT_RUN
AV_REFERENCE_HOST=PASS ffmpeg=n6.1.5 fps=30 labels=1950 B=1235 drained=2 pcm_stereo=3120000 partial_pcm_seek=PASS GPU=NOT_RUN speaker=NOT_RUN
AV_REFERENCE_HOST=PASS ffmpeg=n6.1.5 fps=60 labels=3900 B=0 drained=0 pcm_stereo=3120000 partial_pcm_seek=PASS GPU=NOT_RUN speaker=NOT_RUN
AV_REFERENCE_HOST=PASS ffmpeg=7.1.6-0+deb13u1 fps=25 labels=600 B=0 drained=0 pcm_stereo=1152000 partial_pcm_seek=PASS GPU=NOT_RUN speaker=NOT_RUN
AV_REFERENCE_HOST=PASS ffmpeg=7.1.6-0+deb13u1 fps=24 labels=1560 B=0 drained=0 pcm_stereo=3120000 partial_pcm_seek=PASS GPU=NOT_RUN speaker=NOT_RUN
AV_REFERENCE_HOST=PASS ffmpeg=7.1.6-0+deb13u1 fps=30 labels=1950 B=1235 drained=2 pcm_stereo=3120000 partial_pcm_seek=PASS GPU=NOT_RUN speaker=NOT_RUN
AV_REFERENCE_HOST=PASS ffmpeg=7.1.6-0+deb13u1 fps=60 labels=3900 B=0 drained=0 pcm_stereo=3120000 partial_pcm_seek=PASS GPU=NOT_RUN speaker=NOT_RUN
```

FF6 before: pkg-config dav1d denied unneeded dependency, config disabled decoder; verify config instead of removing required link. FF6 Intel pre-publication and DPB test:

```
AVC_PREPUBLICATION epoch=1 verified=1950 modified_refused=409500 retired_refused=1950 GPU=NOT_RUN
AVC_PREPUBLICATION epoch=2 verified=30 modified_refused=6300 retired_refused=30 GPU=NOT_RUN
AVC_PREPUBLICATION epoch=3 verified=23 modified_refused=4830 retired_refused=23 GPU=NOT_RUN
AVC_PREPUBLICATION epoch=4 verified=30 modified_refused=6300 retired_refused=30 GPU=NOT_RUN
AVC_DPB=PASS libavcodec=60 labels_CPU=2029 VA=MODEL surfaces=80/80 high_ip=REFUSED GPU=NOT_RUN scanout=UNMEASURED
```

## CPU/host VCS qualification

```
PASS 32 measured subsets, bounded team args, AVC/HEVC/VP9 family selection, AVP closed
PASS freestanding kernel IDR object, no user copy or module lookup
PASS VD0 eviction scenarios=95 STOP=checked ELSQ=empty CSB=matched MMIO_writes=0 VCS=NOT_RUN
PASS delegated VA requires current VCS epoch, role and serial, no stale restart
PASS desktop gate BCS7/RCS18/VCS6 mutually exclusive, 512 drifts, revocation, exact return
PASS VCS queue fixture blank=REJECTED Y_errors=6912 UV_errors=3456 VCS=NOT_RUN
PASS Gen12 VCS0 submission cases=23 ELSQ=5 CSB=2 MFX=checked UC=model VCS=NOT_RUN
PASS private VCS backing scenarios=50 walks=3,4 union=BCS+RCS+VCS activations=0 VCS=NOT_RUN
PASS VD0 eviction scenarios=95 STOP=checked ELSQ=empty CSB=matched MMIO_writes=0 VCS=NOT_RUN
PASS delegated VA requires current VCS epoch, role and serial, no stale restart
PASS desktop gate BCS7/RCS18/VCS6 mutually exclusive, 512 drifts, revocation, exact return
PASS VCS queue fixture blank=REJECTED Y_errors=6912 UV_errors=3456 VCS=NOT_RUN
PASS Gen12 VCS0 submission cases=23 ELSQ=5 CSB=2 MFX=checked UC=model VCS=NOT_RUN
PASS private VCS backing scenarios=50 walks=3,4 union=BCS+RCS+VCS activations=0 VCS=NOT_RUN
PASS VCS 3x IP, 9 loads simulated, 2 UC remaps, stale serial/tag rejected, suspended detach
PASS VCS GGTT v4 nonzero originals, neighbours and repeated IP turn
PASS VCS VM recheck split=0 leaves=16033 queries=133 interior-change=refused short=refused VCS=NOT_RUN
PASS pre-seal VCS pool walk=3 targets=20 capacity=1920x1088 roots=19/0/19 STOP=3 denied=1 UC=model VCS=NOT_RUN
PASS VCS VM recheck split=1 leaves=16033 queries=135 interior-change=refused short=refused VCS=NOT_RUN
PASS pre-seal VCS pool walk=4 targets=20 capacity=1920x1088 roots=19/0/19 STOP=3 denied=1 UC=model VCS=NOT_RUN
PASS VCS VM recheck split=0 leaves=16033 queries=133 interior-change=refused short=refused VCS=NOT_RUN
PASS pre-seal VCS pool with single-shot queue, extra targets denied, VCS=NOT_RUN
PASS terminal VCS receipt cannot restart a fresh owner, unchanged registers and GGTT
PASS kernel AVC IDR/P/P 18 scenarios, roots 0/1/0, exact GGTT return, prior ring drift, NV12=CPU_fixture VCS=NOT_RUN
PASS VCS 3x IP, 9 loads simulated, 2 UC remaps, stale serial/tag rejected, suspended detach
PASS NativePeerSession two IP turns, one intervening BCS completion, no stale caller
PASS failed BCS handoff retains suspended provider, no third issue
PASS VCS fixed IP to two independent files, 9 model LOADs, two remaps, exact GGTT return GPU=NOT_RUN
PASS changed STOP prevents new VCS file attachment
PASS failed bootstrap BCS handoff never admits successor
PASS idle new file cannot replay predecessor STOP or issue twice
PASS forced drain after lost WAIT or MFX error cannot authorize another file
PASS forced drain after lost WAIT or MFX error cannot authorize another file
PASS VD0 AVC to HEVC Main to Main10 to AVC, 18 model LOADs, CSB/CABAC/DEC, STOP, Y+UV, VCS=NOT_RUN
PASS HCP fault=29 STOP retained without next profile GPU=NOT_RUN
PASS HCP fault=30 STOP retained without next profile GPU=NOT_RUN
PASS HCP fault=31 STOP retained without next profile GPU=NOT_RUN
PASS HCP fault=32 STOP retained without next profile GPU=NOT_RUN
PASS HCP fault=33 STOP retained without next profile GPU=NOT_RUN
PASS independent HCP policy required after AVC, no LOAD
PASS AVC 3-11-19, HCP 22-25 publication, exact BCS resumes, model only, VCS=NOT_RUN
PASS HCP skipped BCS completion never authorizes second depth
PASS HCP corrupt depth rejected, no publication
PASS HCP corrupt depth rejected, no publication
PASS HCP failed BCS handoff retains instance, no publication
PASS Hcp unstarted depth=0 stopped=19 cold=0 no new profile
PASS Hcp unstarted depth=0 stopped=19 cold=1 no new profile
PASS VD0 continuation 4095 AVC model jobs, file and in-file tag renewal, GGTT returned GPU=NOT_RUN
PASS repeated IP turns and changed STOP rejection, VCS=NOT_RUN
PASS VD0 close scenarios=8 no-LOAD, drift, revoked lease, pin refusal, release failure VCS=NOT_RUN
PASS kernel IDR scenarios=15 Work=retained WAIT=bounded CPU_TileY=fixture Y=6912 UV=3456 unbind=checked VCS=NOT_RUN
PASS HEVC IPP bits=8 bytes=46080 all pixels CPU only, VCS=NOT_RUN
PASS HEVC IPP bits=10 bytes=92160 all pixels CPU only, VCS=NOT_RUN
PASS VP9 key+inter+inter bits=8 bytes=46080 all pixels CPU only, VCS=NOT_RUN
PASS VP9 key+inter+inter bits=10 bytes=92160 all pixels CPU only, VCS=NOT_RUN
PASS AV1 key+inter+inter bits=8 bytes=46080 all pixels CPU only, VCS=NOT_RUN
PASS AV1 key+inter+inter bits=10 bytes=92160 all pixels CPU only, VCS=NOT_RUN
PASS VCS syslog cross-check synthetic=6 negative=162 VCS=NOT_RUN hardware_verdict=NONE
PASS IP syslog cross-check synthetic=6 negative=168 IP=NOT_RUN hardware_verdict=NONE
PASS RCS syslog cross-check synthetic=6 negative=156 RCS=NOT_RUN hardware_verdict=NONE
PASS render media discovery BCS_ONLY codecs=0 vcs_submit=0 malformed=32 team closed copyin copyout ready cold quarantine backend_error
PASS render media discovery BCS_ONLY codecs=0 vcs_submit=0 malformed=32 team closed copyin copyout ready cold quarantine backend_error
PASS isolated legacy and component stages, VLD headers=6 active_codecs=0 VCS=NOT_RUN
```

## exact CI artifacts

Iris #40 (f7772b6) SHA-256 ZIP 6518c932990b7a16e1da0eb49a8bf52e5029223dce541b5d7fc391f369c9a3a2, 159 SHA entries PASS; repeated series-state.py and image-storage.py on pinned Mesa and compared #39, same cold-renew storage observations. Window #33 ZIP a3e84f2a6043680d65ca97be1df7c1b6b818e804d6712c140069c874913e0215, 7 SHA entries PASS, exact same f7772b6.

```
COMPOSITE renderer=llvmpipe (LLVM 20.1.2, 256 bits) version=4.5 (Core Profile) Mesa 25.2.8-0ubuntu0.24.04.5
COMPOSITE PASS frames=112 swaps=224 X11=1 visible_rgb=516096000 model_only=1
PASS 7 clips, 112 CPU frames, 112 GL overlays, 1792 modeled BLTs in 112 LOADs, 224 RAM rotations and 448 held presents
Each frame has two rotation records. Shared decode and list samples counted once. YUV includes GL comparison. No VCS, physical GPU, actual retrace or audio.
yuv us n=112 p50=432 p95=520 p99=45599
prepare us n=112 p50=8281 p95=8453 p99=10212
scalar us n=112 p50=1 p95=1 p99=1
model_blt us n=112 p50=2760 p95=2811 p99=2921
rotate us n=224 p50=942 p95=1123 p99=1431
```

#147 remains on parent f7772b6, earlier than these new patches. No physical approval, new native output not yet available.
