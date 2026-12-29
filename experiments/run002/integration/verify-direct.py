#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Inspect the direct player and plugin link without executing target code."""
import argparse
from pathlib import Path
import re
import runpy

media = runpy.run_path(str(Path(__file__).with_name("verify-media.py")))
listing = media["listing"]
require = media["require"]
claim = "n150_player_claim_v2"


def exports(path):
    table = listing("readelf", "--wide", "--dyn-syms", path)
    rows = [line.split() for line in table.splitlines()]
    rows = [row for row in rows if len(row) >= 8 and row[7] == claim]
    require(len(rows) == 1 and rows[0][3:6] == ["FUNC", "GLOBAL", "DEFAULT"]
            and rows[0][6].isdigit(), ("missing MediaPlayer dynamic export", rows))
    return table


def verify_worker(folder):
    worker = folder / "n150-va-direct"
    elf = listing("readelf", "-Whd", worker)
    required = {"libroot.so", "libbe.so", "libavcodec.so.60", "libavutil.so.58", "libva.so.2"}
    needed = set(re.findall(r"\(NEEDED\).*?\[(.*?)\]", elf))
    require("ELF64" in elf and "X86-64" in elf and required <= needed,
            ("private worker dependencies", sorted(needed)))
    require(not re.search(r"\((?:RUNPATH|RPATH)\)|NEEDED.*\[lib(?:c\.|EGL|GL|avformat|swscale)", elf),
            "unexpected window worker dependency")
    definitions = listing("nm", "-C", "--defined-only", worker)
    imports = listing("nm", "-C", "--undefined-only", worker)
    require(re.search(r"\bT main$", definitions, re.M), "missing worker executable")
    for symbol in ("BWindow::BWindow(", "BView::DrawBitmap(", "BBitmap::BBitmap(",
                   "avcodec_send_packet", "avcodec_receive_frame", "av_hwdevice_ctx_create",
                   "vaGetImage", "vaCreateImage", "vaDestroyImage", "vaMapBuffer",
                   "vaUnmapBuffer", "vaSyncSurface2", "av_dict_set", "av_dict_free",
                   "avcodec_get_hw_frames_parameters", "av_hwframe_ctx_init", "dladdr", "dlopen", "dlsym"):
        require(" U " + symbol in imports, ("worker import", symbol))
    require(not re.search(r"\bU (?:gl[A-Z]|egl[A-Z]|__wrap_|__vaDriverInit)", imports),
            "copied test dispatch or global GL binding")
    body = worker.read_bytes()
    for token in ("--direct", "libEGL_n150.so.1", "eglRenkuIrisCurrentDeviceV1",
                  "glReadPixels", "glTexSubImage2D", "/dev/misc/n150_render",
                  "connection_type", "renku-ip", "RenkuOS N150 native VLD",
                  "RenkuOS N150 AVC High IP subset"):
        require(token.encode()+b"\0" in body, ("private worker stage", token))
    (folder / "direct-worker.dynamic").write_text(elf)
    (folder / "direct-worker.symbols").write_text(definitions + imports)
    print("DIRECT_WINDOW_WORKER_LINK=PASS VA_TRANSFER=COMPILED WINDOW_COPY=COMPILED")


def verify_app(folder):
    kit = folder / "libmedia.so"
    info = listing("readelf", "-Whd", kit)
    require("ELF64" in info and "X86-64" in info and "DYN" in info
            and re.findall(r"\(SONAME\).*?\[(.*?)\]", info) == ["libmedia.so"],
            "private Media Kit ABI")
    require(not re.search(r"\((?:RUNPATH|RPATH)\)|NEEDED.*\[lib(?:c\.|EGL|GL|av|va)", info),
            "unexpected Media Kit dependency")
    marker = "n150_direct_plugin_path_v1"
    table = listing("nm", "-D", kit)
    require(re.search(r" T " + marker + "$", table, re.M), "missing Media Kit marker")
    require(re.search(r" U load_add_on(?:@.*)?$", table, re.M), "missing add-on loader")
    needed = [marker, "auto-direct", "/boot/system/data/n150-direct/ffmpeg"]
    for path, tokens in ((kit, [*needed, "renku-ip", "/boot/system/add-ons/media/plugins/ffmpeg"]),
                         (folder/"MediaPlayer", [*needed, "application/x-vnd.RenkuOS-N150Player",
                                                 "N150Player Current Playlist"])):
        body = path.read_bytes()
        for token in tokens:
            require(token.encode()+b"\0" in body, ("private player stage", token))
    (folder/"direct-kit.dynamic").write_text(info)
    print("DIRECT_APP_LINK=PASS PRIVATE_KIT=1 SYSTEM_HANDLERS=0")


def verify_pair(folder, baseline, *, historical=False):
    require(folder.resolve() != baseline.resolve(), "use separate target and baseline directories")
    player = folder / "MediaPlayer"
    plugin = folder / "ffmpeg-plugin"
    media["verify_player"](folder)
    media["verify_decoder"](folder)
    table = exports(player)
    (folder / "direct-export.txt").write_text(table)
    defs = listing("nm", "-C", "--defined-only", player)
    for symbol in ("ProxyVideoSupplier::FillBuffer(", "MediaTrackVideoSupplier::ReadFrame(",
                   "VideoProducer::_FrameGeneratorThread("):
        require(symbol in defs, ("player definition", symbol))
    require("n150_direct::current" in defs or "_ZN11n150_direct7currentE" in defs,
            "missing MediaPlayer direct thread-local state")
    definitions = listing("nm", "-C", "--defined-only", plugin)
    imports = listing("nm", "-C", "--undefined-only", plugin)
    require("AVCodecDecoder::_OpenVideoCodec(" in definitions, "missing stream negotiation")
    for symbol in ("dlsym", "posix_spawn", "socketpair"):
        require(re.search(r"\b" + symbol + r"\b", imports), ("plugin import", symbol))
    require(claim not in imports + definitions, "plugin must look up the player export at runtime")
    payload = plugin.read_bytes()
    tokens = [claim, "RENKU_N150_PRIVATE_VA", "direct",
              "/boot/system/data/n150-va/n150-va-direct"]
    if not historical:
        tokens += ["auto-direct", "renku-ip"]
        require(b"reason=direct-unavailable" in payload, "missing software recovery")
    for token in tokens:
        require(token.encode() + b"\0" in payload, ("plugin lookup", token))
    for path in (player, plugin):
        other = baseline / path.name
        require(path.read_bytes() != other.read_bytes(), ("baseline reused", path.name))
        current = listing("readelf", "-Wd", path)
        previous = listing("readelf", "-Wd", other)
        needed = r"\(NEEDED\).*?\[(.*?)\]"
        require(set(re.findall(needed, current)) == set(re.findall(needed, previous)),
                ("changed dependencies", path.name))
        require(not re.search(r"\((?:RUNPATH|RPATH)\)|NEEDED.*\[lib(?:va|GL|EGL)", current),
                ("unexpected private dependency", path.name))
    print("DIRECT_PAIR=PASS HISTORICAL_PAIR=%d" % historical)


def verify_loaders(folder):
    player = folder / "MediaPlayer"
    kit = folder / "libmedia.so"
    worker = folder / "n150-va-direct"
    plugin = folder / "ffmpeg-plugin"
    symbol = "n150_direct_probe_plugin_v1"
    for image, args in ((player, [b"--verify-private-loader", b"N150_PLAYER_LINK=PASS",
                                  b"instantiate_plugin", symbol.encode()]),
                        (worker, [b"--verify-window-loader", b"N150_WINDOW_LINK=PASS"])):
        payload = image.read_bytes()
        for arg in args:
            require(arg in payload, ("missing Direct loader check", image.name, arg))
    for image, name in ((kit, symbol), (plugin, "instantiate_plugin")):
        require(re.search(r" T "+name+"$", listing("nm", "-D", image), re.M),
                ("missing loader export", image.name, name))
    imports = listing("nm", "-D", player)
    for name in ("dladdr", "dlsym", "get_image_symbol", "unload_add_on"):
        require(re.search(r" U "+name+r"(?:@.*)?$", imports, re.M), ("missing loader import", name))
    print("DIRECT_LOADER_SYMBOLS=PASS EXECUTED=0")


def verify(folder, baseline, *, require_loaders=False):
    verify_pair(folder, baseline)
    verify_worker(folder)
    verify_app(folder)
    if require_loaders:
        verify_loaders(folder)
    print("DIRECT_PLAYER_LINK=PASS CLAIM_EXPORT=PASS PLUGIN_LOOKUP=STATIC")
    print("BASELINE=UNCHANGED EXECUTED=0 WORKER=NOT_INSTALLED GPU=NOT_RUN")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("folder", type=Path)
    cli.add_argument("baseline", type=Path)
    cli.add_argument("--require-loaders", action="store_true")
    args = cli.parse_args()
    verify(args.folder, args.baseline, require_loaders=args.require_loaders)
