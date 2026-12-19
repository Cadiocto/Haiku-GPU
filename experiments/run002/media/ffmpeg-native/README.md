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

The native path accepts an explicitly configured /dev/gpu/intel_extreme/
render endpoint only and checks the live versioned native VM/context/decode
interface before creating a VADisplay. The CPU-only buffer lab deliberately
cannot pass it. The native loader will not substitute Linux iHD via
LIBVA_DRIVER_NAME or a different search directory. The old standard paths
keep their original behavior. The FFmpeg pair has H.264, HEVC, VP9, AV1
decode-side VAAPI code enabled; it is not a full FFmpeg distribution and must
not replace the system library or be used as evidence of engine execution.

Remaining dependency: the iHD port needs actual compatible KMD allocation,
mapping, cache, contexts, exec/retirement and media-engine support. Intel's
[media-driver documentation](https://github.com/intel/media-driver/blob/master/README.md)
specifies libva, libdrm and GmmLib for the upstream stack. Native RENKU transport
is intentionally not advertised as Linux DRM; a stock iHD binary is not a
compatible substitute.
