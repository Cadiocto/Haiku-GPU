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
                   "vaUnmapBuffer", "vaSyncSurface2", "dladdr", "dlopen", "dlsym"):
        require(" U " + symbol in imports, ("worker import", symbol))
    require(not re.search(r"\bU (?:gl[A-Z]|egl[A-Z]|__wrap_|__vaDriverInit)", imports),
            "copied test dispatch or global GL binding")
    body = worker.read_bytes()
    for token in ("--direct", "libEGL_n150.so.1", "eglRenkuIrisCurrentDeviceV1",
                  "glReadPixels", "glTexSubImage2D", "/dev/misc/n150_render"):
        require(token.encode()+b"\0" in body, ("private worker stage", token))
    (folder / "direct-worker.dynamic").write_text(elf)
    (folder / "direct-worker.symbols").write_text(definitions + imports)
    print("DIRECT_WINDOW_WORKER_LINK=PASS VA_TRANSFER=COMPILED WINDOW_COPY=COMPILED")


def verify(folder, baseline):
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
    for token in (claim, "RENKU_N150_PRIVATE_VA", "direct", "auto-direct"):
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
    verify_worker(folder)
    print("DIRECT_PLAYER_LINK=PASS CLAIM_EXPORT=PASS PLUGIN_LOOKUP=STATIC")
    print("BASELINE=UNCHANGED EXECUTED=0 WORKER=NOT_INSTALLED GPU=NOT_RUN")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("folder", type=Path)
    cli.add_argument("baseline", type=Path)
    args = cli.parse_args()
    verify(args.folder, args.baseline)
