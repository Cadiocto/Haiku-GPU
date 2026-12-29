# Native decode-side build, not an installed media stack

Pinned sources: [FFmpeg n6.1.5](https://github.com/FFmpeg/FFmpeg/tree/n6.1.5)
(`a44ab44236a99ae26594fb3e14fe0c956210673d`) and
[Intel libva 2.22.0](https://github.com/intel/libva/tree/2.22.0)
(`217da1c28336d6a7e9c0c4cb8f1c303968a675f1`).
Stage the native libva core first with `../libva/stage.sh`, build
`libva.so.2 n150-va-core-smoke` with native Jam, then apply `stage.sh`
here to a disposable FFmpeg checkout. Run `build-objects.sh` with the
patched FFmpeg checkout, already built RenkuOS tree, Haiku target GCC, and
an output directory. With `--link` in argument five, also link the small
experimental libavutil/libavcodec pair, separate from the installed FFmpeg.

The native path accepts an explicitly configured `/dev/misc/n150_render`
render endpoint only and checks the live versioned native VM/context/decode
interface before creating a VADisplay. The CPU-only buffer lab deliberately
cannot pass it. The native loader will not substitute Linux iHD via
LIBVA_DRIVER_NAME or a different search directory. The old standard paths
keep their original behavior. The FFmpeg pair has H.264, HEVC, VP9, AV1
decode-side VAAPI code enabled; it is not a full FFmpeg distribution and must
not replace the system library or be used as evidence of engine execution.

The [private VLD adapter](../libva/renku_iHD.cpp) requires kernel allocation,
mapping, cache, contexts, exec/retirement and media-engine support. Intel's
[media-driver documentation](https://github.com/intel/media-driver/blob/master/README.md)
specifies libva, libdrm and GmmLib for the upstream stack. Native RENKU transport
is intentionally not advertised as Linux DRM; a stock iHD binary is not a
compatible substitute.

### Private AV1 software fallback

The native component job passes the sixth argument to `build-objects.sh`
with the [dav1d 1.5.1 source](https://github.com/videolan/dav1d/tree/42b2b24fb8819f1ed3643aa9cf2a62f03868e3aa).
[build-dav1d.sh](build-dav1d.sh) exports that exact commit, checks the
license, compiles all 51 portable C objects with the same Haiku compiler
and archives them for the private libavcodec. The Live payload carries
the source, version and license alongside FFmpeg. The ELF checker rejects
a shared dav1d dependency, exported dav1d symbols or missing decoder units.

The AV1 VA worker explicitly selects `av1` by name. FFmpeg can return
`libdav1d` first for the AV1 codec ID. The verification command selects
`libdav1d` by name only when opening the VA path returns ENODEV, before
the first packet. Hardware failures after opening never trigger CPU retry.
For the Linux model, run `bash build-dav1d.sh "$dav1d" "$work/dav" gcc`.
Use the emitted dav1d.pc when configuring the private test FFmpeg with
`--enable-libdav1d --enable-decoder=libdav1d`. Copy the static archive
next to its build directory and run the [video tests](../../research/tl18-coordination/video-139/README-RU.md).

### Minimal AV1 link dependency

The pinned [decoder](https://github.com/FFmpeg/FFmpeg/blob/a44ab44236a99ae26594fb3e14fe0c956210673d/libavcodec/av1dec.c)
calls ff_av1_framerate. With the four decoders selected and unrelated
parsers and filters disabled, the upstream Makefile omits av1_parse.o.
The final executable link failed on that symbol. Building the missing unit
also exposed an undeclared AVRational in av1_parse.h.
[av1-minimal.patch](av1-minimal.patch) adds the object to the decoder and
includes the defining rational header. The patch applies to disposable
sources under the upstream FFmpeg license. Both stage.sh and the
[compressed worker test](../SURFACE-QUEUE.md#reproduce-the-worker-test)
apply it. The Linux test links and exercises the resulting codec library.
A fresh target cross-link remains separate.
