#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Require real target definitions, dynamic dependencies and all VA decoder units."""
from pathlib import Path
import argparse
import subprocess as sp
import re


def require(ok, label):
    if not ok:
        raise ValueError(label)


def listing(command, *args):
    return sp.check_output([command, *args], text=True, env={"LC_ALL": "C"})


def verify_hcp(folder):
    """Only newly built components require the private HCP connection."""
    symbol = "vaGetDisplayRenkuN150HCP"
    for name, imported in (("libva.so.2", False), ("libavutil.so", True)):
        entries = [line.split() for line in listing(
            "readelf", "--dyn-syms", "--wide", folder/name).splitlines()]
        require(any(len(row) >= 8 and row[7].split("@")[0] == symbol
                    and row[4] == "GLOBAL" and (row[6] == "UND") == imported
                    for row in entries), (name, symbol))
    require(b"renku-hcp\0" in (folder/"libavutil.so").read_bytes(),
            "private FFmpeg HCP selector")
    require(b"RenkuOS N150 HCP Main/Main10 IP subset\0" in
            (folder/"renku_iHD_drv_video.so").read_bytes(), "private HCP vendor")


def verify_player(folder):
    path = folder / "MediaPlayer"
    info = listing("readelf", "-h", path)
    require("ELF64" in info and "X86-64" in info, "MediaPlayer architecture")
    dynamic = listing("readelf", "-d", path)
    needed = re.findall(r"\(NEEDED\).*?\[(.*?)\]", dynamic)
    require({"libroot.so", "libmedia.so", "libbe.so"} <= set(needed), ("MediaPlayer", needed))
    definitions = listing("nm", "-C", "--defined-only", path)
    imports = listing("nm", "-C", "--undefined-only", path)
    for symbol in ("NodeManager::_StartNodes(", "VideoProducer::SetBufferGroup(",
                   "VideoConsumer::BufferReceived(", "VideoConsumer::_HandleBuffer(",
                   "VideoConsumer::_QueueBuffer(", "VideoConsumer::_DropBuffer("):
        require(symbol in definitions, ("MediaPlayer definition", symbol))
    for symbol in ("dlopen", "dlsym", "dlclose", "find_directory", "BTimeSource::Now(", "BTimedEventQueue::AddEvent(",
                   "BMediaEventLooper::SchedulingLatency(", "BBufferGroup::RequestBuffer(BBuffer*"):
        require(symbol in imports, ("MediaPlayer import", symbol))
    for token in (b"n150-va-worker.so\0", b"n150_va_stage_bitmap_v1\0"):
        require(token in path.read_bytes(), ("MediaPlayer worker lookup", token))
    (folder / "MediaPlayer.dynamic").write_text(dynamic)
    (folder / "MediaPlayer.symbols").write_text(definitions + imports)
    print("NATIVE_MEDIAPLAYER_LINK=PASS TARGET_EXECUTION=0 AUDIO_VIDEO_TIMING=UNTESTED")


def verify_decoder(folder):
    path = folder / "ffmpeg-plugin"
    header = listing("readelf", "-h", path)
    require("ELF64" in header and "X86-64" in header and "DYN" in header, "decoder architecture")
    dynamic = listing("readelf", "-d", path)
    needed = re.findall(r"\(NEEDED\).*?\[(.*?)\]", dynamic)
    for name in ("libroot", "libmedia", "libavcodec", "libavutil", "libswscale"):
        require(any(lib == name + ".so" or lib.startswith(name + ".so.") for lib in needed),
                ("decoder library", name, needed))
    definitions = listing("nm", "-C", "--defined-only", path)
    imports = listing("nm", "-C", "--undefined-only", path)
    for symbol in ("instantiate_plugin", "AVCodecDecoder::_DecodeVideo(",
                   "AVCodecDecoder::_DeinterlaceAndColorConvertVideoFrame(",
                   "n150_media::convertVideoBgra("):
        require(symbol in definitions, ("decoder definition", symbol))
    for symbol in ("avcodec_receive_frame", "av_frame_get_plane_buffer", "av_hwframe_transfer_data",
                   "av_hwdevice_ctx_create", "sws_scale_frame", "sws_scale"):
        require(re.search(r"\b" + symbol + r"\b", imports), ("decoder import", symbol))
    require(re.search(r"\bv?pmaddwd\b", listing("objdump", "-d", path)), "missing SSE2 integer matrix")
    (folder / "ffmpeg-plugin.dynamic").write_text(dynamic)
    (folder / "ffmpeg-plugin.symbols").write_text(definitions + imports)
    print("NATIVE_MEDIAKIT_DECODER_LINK=PASS SYSTEM_FFMPEG=1 TARGET_EXECUTION=0 VCS=UNTESTED")


def verify_cpu(folder, required):
    """Match the five decoder objects to the exact registry and static dav1d."""
    binary = folder / "libavcodec.so"
    config = (folder / "config_components.h").read_text().splitlines()
    features = (folder / "config.h").read_text().splitlines()
    definitions = {s.split()[-1] for s in listing("nm", "--defined-only", binary).splitlines() if s.split()}
    for codec in ("h264", "hevc", "vp9", "av1"):
        require(f"#define CONFIG_{codec.upper()}_DECODER 1" in config
                and f"ff_{codec}_decoder" in definitions, ("missing native decoder", codec))
    present = "ff_libdav1d_decoder" in definitions
    require(not required or present, "AV1 CPU decoder not linked")
    require(f"#define CONFIG_LIBDAV1D_DECODER {int(present)}" in config
            and f"#define CONFIG_LIBDAV1D {int(present)}" in features, "dav1d configuration mismatch")
    require("libdav1d.so" not in listing("readelf", "-d", binary)
            and not re.search(r"\bdav1d_", listing("nm", "-D", binary)), "non-private dav1d dependency")
    for api in ("version", "open", "send_data", "get_picture", "close"):
        require((f"dav1d_{api}" in definitions) == present, ("incomplete static dav1d", api))
    # review-components.py replays historical verify.txt byte for byte.
    if present:
        print("PRIVATE_CPU_DECODERS=h264,hevc,vp9,libdav1d AV1_VA=av1 TARGET_EXECUTION=0")


def verify(folder, player=False, vld=False):
    config = (folder / "config_components.h").read_text().splitlines()
    require("#define HAVE_VAAPI_RENKU 1" in (folder / "config.h").read_text().splitlines(),
            "missing Renku transport")
    codes = ("h264", "hevc", "vp9", "av1")
    for code in codes:
        require(f"#define CONFIG_{code.upper()}_VAAPI_HWACCEL 1" in config, code)
    for name, definitions, imports, libraries in (
            *((("renku_iHD_drv_video.so", ["__vaDriverInit_1_22"], ["__ioctl"], ["libroot"]),) if vld else ()),
            ("libva.so.2", ["vaGetDisplayRenkuN150", "vaGetDisplayRenkuN150IP", "vaInitialize", "vaSyncSurface"], [], ["libroot"]),
            ("n150-va-core-smoke", ["main"], ["vaGetDisplayRenkuN150"], ["libva", "libroot"]),
            ("libavutil.so", ["av_hwdevice_ctx_create", "av_hwframe_transfer_data"],
             ["vaGetDisplayRenkuN150", "vaGetDisplayRenkuN150IP"], ["libva", "libroot"]),
            ("libavcodec.so", ["avcodec_receive_frame", "avcodec_send_packet", "ff_av1_framerate",
                               *[f"ff_{code}_vaapi_hwaccel" for code in codes]],
             ["vaBeginPicture", "vaRenderPicture", "vaEndPicture"], ["libavutil", "libva"]),
            ("n150-va-worker.so", ["n150_va_attach", "n150_va_frame"],
             ["avcodec_is_open", "av_rescale"], ["libavcodec", "libavutil", "libva"])):
        path = folder / name
        header = listing("readelf", "-h", path)
        require("ELF64" in header and "X86-64" in header, name)
        needed = re.findall(r"\(NEEDED\).*?\[(.*?)\]", listing("readelf", "-d", path))
        for lib in libraries:
            require(any(t == lib + ".so" or t.startswith(lib + ".so.") for t in needed), (name, lib, needed))
        require(not any(t.startswith(("libc.so", "libdrm.so", "libva-drm.so")) for t in needed), name)
        entries = [line.split() for line in listing("readelf", "-Ws", path).splitlines()]
        defined = {row[7].split("@")[0] for row in entries if len(row) >= 8 and row[6] != "UND"}
        undefined = {row[7].split("@")[0] for row in entries if len(row) >= 8 and row[6] == "UND"}
        if player and name == "n150-va-worker.so":
            definitions += ["n150_va_stage_bitmap_v1", "n150_va_configure", "n150_va_release_probe", "n150_va_advance",
                            "n150_va_seek", "n150_va_pause", "n150_va_present", "n150_va_close"]
            imports += ["vaCreateSurfaces", "vaCreateContext", "vaDestroyContext",
                        "vaDestroySurfaces", "vaSyncSurface2", "av_hwframe_transfer_data", "av_buffer_create", "av_buffer_alloc"]
        require(set(definitions) <= defined, (name, "missing definitions", set(definitions) - defined))
        require(set(imports) <= undefined, (name, "missing imports", set(imports) - undefined))
        require("ff_av1_framerate" not in undefined, name)
        print(name, "definitions", *definitions, "imports", *imports, "NEEDED", *needed)
    if player:
        verify_player(folder)
    print("NATIVE_MEDIA_LINK=PASS TARGET_EXECUTION=0 HARDWARE_DECODE=UNTESTED")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("folder", type=Path)
    parser.add_argument("--player", action="store_true", help="require TL13 MediaPlayer ELF")
    parser.add_argument("--vld", action="store_true", help="require the native N150 VLD transport DSO")
    parser.add_argument("--cpu-fallback", action="store_true", help="require static AV1 software fallback")
    parser.add_argument("--hcp", action="store_true", help="require the explicit private HCP route")
    parser.add_argument("--decoder", action="store_true", help="require the native Media Kit FFmpeg plugin")
    args = parser.parse_args()
    verify_cpu(args.folder, args.cpu_fallback)
    if args.hcp:
        verify_hcp(args.folder)
    if args.decoder:
        verify_decoder(args.folder)
    verify(args.folder, args.player, args.vld)
