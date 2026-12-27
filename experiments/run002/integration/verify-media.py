#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Require real target definitions, dynamic dependencies and all VA decoder units."""
from pathlib import Path
import subprocess as sp
import sys
import re


def require(ok, label):
    if not ok:
        raise ValueError(label)


def listing(command, *args):
    return sp.check_output([command, *args], text=True, env={"LC_ALL": "C"})


def verify(folder):
    config = (folder / "config_components.h").read_text().splitlines()
    require("#define HAVE_VAAPI_RENKU 1" in (folder / "config.h").read_text().splitlines(),
            "missing Renku transport")
    codes = ("h264", "hevc", "vp9", "av1")
    for code in codes:
        require(f"#define CONFIG_{code.upper()}_VAAPI_HWACCEL 1" in config, code)
    for name, definitions, imports, libraries in (
            ("libva.so.2", ["vaGetDisplayRenkuN150", "vaInitialize", "vaSyncSurface"], [], ["libroot"]),
            ("n150-va-core-smoke", ["main"], ["vaGetDisplayRenkuN150"], ["libva", "libroot"]),
            ("libavutil.so", ["av_hwdevice_ctx_create", "av_hwframe_transfer_data"],
             ["vaGetDisplayRenkuN150"], ["libva", "libroot"]),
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
        require(set(definitions) <= defined, (name, "missing definitions", set(definitions) - defined))
        require(set(imports) <= undefined, (name, "missing imports", set(imports) - undefined))
        require("ff_av1_framerate" not in undefined, name)
        print(name, "definitions", *definitions, "imports", *imports, "NEEDED", *needed)
    print("NATIVE_MEDIA_LINK=PASS TARGET_EXECUTION=0 HARDWARE_DECODE=UNTESTED")


if __name__ == "__main__":
    verify(Path(sys.argv[1]))
