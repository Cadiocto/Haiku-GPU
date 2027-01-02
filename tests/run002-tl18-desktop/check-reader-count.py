#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile GetStreamInfo from the chosen tree; optional FFmpeg 7.1 SDK replay."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess as sp
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("root", type=Path, help="pinned RenkuOS or staged plugin tree")
parser.add_argument("--old", action="store_true", help="assert reproduced old miscount")
parser.add_argument("--ff7-sdk", type=Path, help="configured matching FFmpeg 7.1 headers")
a = parser.parse_args()
source = (a.root / "src/add-ons/media/plugins/ffmpeg/AVFormatReader.cpp").read_text()
start = source.index("status_t\nAVFormatReader::Stream::GetStreamInfo(")
end = source.index("\n}\n", start) + len("\n}\n")
here = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as work:
    tmp = Path(work)
    (tmp/"reader-count.inc").write_text(source[start:end])
    exe = tmp/"test"
    flags = []
    libs = []
    args = []
    if a.ff7_sdk:
        flags = ["-DREADER_FF7", "-isystem", str(a.ff7_sdk.resolve(strict=True))]
        libs = ["-l:libavformat.so.61", "-l:libavutil.so.59"]
        film = tmp/"vfr.mp4"
        sp.run(["ffmpeg", "-nostdin", "-v", "error", "-f", "lavfi", "-i",
                "testsrc2=size=96x64:rate=30", "-frames:v", "8", "-vf",
                r"setpts=PTS+2*gte(N\,2)+10*gte(N\,6)", "-fps_mode", "passthrough",
                "-c:v", "libx264", "-threads", "1", str(film)], check=True)
        args = [str(film)]
    sp.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
            "-Wno-unused-variable", "-I", str(tmp), f"-DOLD={int(a.old)}", *flags,
            *shlex.split(os.environ.get("PLAYBACK_FLAGS", "-fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all")),
            str(here/"reader-count.cpp"), *libs, "-o", str(exe)], check=True)
    sp.run([str(exe), *args], check=True, timeout=15)
