#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Decode all four A/V fixtures. Use TL18 private FFmpeg 6.1.5 or a system SDK."""
import os
from pathlib import Path
import shlex
import subprocess as sp
import sys
import tempfile

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parents[1]/"experiments/run002/boot/media"))
import suite_live

if not __debug__ or len(sys.argv) != 2:
    raise SystemExit("usage: python3 -B check-av-fixtures.py PINNED_RENKUOS")
os_source = Path(sys.argv[1]).resolve()
pin = "1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d"
decoder = "src/add-ons/media/plugins/raw_decoder/RawDecoderPlugin.cpp"
assert sp.check_output(["git", "-C", os_source, "rev-parse", "HEAD"], text=True).strip()==pin
sp.run(["git", "-C", os_source, "diff", "--quiet", "HEAD", "--", decoder], check=True)
raw = (os_source/decoder).read_text()
start = raw.index("status_t\nRawDecoder::SeekedTo(")
end = raw.index("\n}", raw.index("status_t\nRawDecoder::Decode(", start))+3
private = os.environ.get("N150_DIRECT_FFMPEG6")
flags = ["-std=c++17", "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter",
         "-O2", "-fno-omit-frame-pointer", "-fno-sanitize-recover=all", "-fsanitize=address,undefined", "-no-pie"]
if private:
    runtime = Path(private).resolve()
    sdk = runtime/"build"
    assert (sdk/"RELEASE").read_text().strip()=="6.1.5"
    flags += ["-isystem", str(sdk)]
    libs = [sdk/f"libav{unit}/libav{unit}.a" for unit in ("format", "codec", "util")]
    libs += [runtime/"libva.so.2", "-Wl,-rpath,"+str(runtime)]
    # Match the actual static SDK. AVC-only host builds do not need
    # dav1d, while the full private Media Kit build still must link it.
    components = (sdk/"config_components.h").read_text().splitlines()
    enabled = "#define CONFIG_LIBDAV1D_DECODER 1" in components
    disabled = "#define CONFIG_LIBDAV1D_DECODER 0" in components
    assert enabled != disabled, "missing or contradictory libdav1d configuration"
    if enabled:
        dav1d = sp.check_output(["pkg-config", "--libs", "dav1d"], text=True,
                               env={**os.environ, "PKG_CONFIG_PATH": str(runtime)+":"+os.environ.get("PKG_CONFIG_PATH", "")})
        libs += shlex.split(dav1d)
    libs += ["-ldl", "-lm", "-pthread"]
elif os.environ.get("N150_HOST_FFMPEG7"):
    flags += ["-isystem", os.environ["N150_HOST_FFMPEG7"]]
    libs = ["-l:libavformat.so.61", "-l:libavcodec.so.61", "-l:libavutil.so.59"]
else:
    libs = shlex.split(sp.check_output(["pkg-config", "--cflags", "--libs", "libavformat",
                                        "libavcodec", "libavutil"], text=True))
with tempfile.TemporaryDirectory() as work:
    folder = Path(work)
    (folder/"raw.inc").write_text(raw[start:end])
    files = []
    for fps in (25, 24, 30, 60):
        file = folder/suite_live.AV_SPECS[fps][0]
        file.write_bytes(suite_live.av_clip(fps))
        files.append(file)
    binary = folder/"verify"
    sp.run([os.environ.get("CXX", "g++"), *flags, "-I", folder, here/"av-fixtures.cpp",
            "-o", binary, *libs], check=True)
    sp.run([binary, *files], check=True)
