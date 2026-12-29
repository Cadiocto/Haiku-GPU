#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Decode exactly the three private slices with the independent CPU decoder."""
import hashlib
from pathlib import Path
import re
import subprocess

header = Path(__file__).resolve().parents[2] / "experiments/run002/kernel/NativeVcsPrediction.h"
source = header.read_text()
# libx264 progressive High, ref=1, weightp=0, bframes=0, slices=1, cabac=1,
# keyint=19, scenecut=0. First three frames of a moving red stripe on blue.
sps = bytes.fromhex("6764000aacb4105d8088000003000800000301e0789135")
pps = bytes.fromhex("68ee0f2c8b")
frames = []
for name in ("idr", "p1", "p2"):
    body = source.split(name + "[]={", 1)[1].split("};", 1)[0]
    frames.append(bytes(int(word, 16) for word in re.findall("0x[0-9a-f]{2}", body)))
stream = b"".join(b"\x00\x00\x00\x01" + unit for unit in (sps, pps, *frames))
raw = subprocess.run(["ffmpeg", "-nostdin", "-loglevel", "error", "-threads", "1",
                      "-filter_threads", "1", "-f", "h264", "-i", "pipe:0",
                      "-threads", "1", "-pix_fmt", "nv12", "-f", "rawvideo", "pipe:1"],
                     input=stream, stdout=subprocess.PIPE, check=True).stdout
expected = bytearray()
for frame in range(3):
    left = frame * 32
    right = 96 - left
    expected += (b")" * left + b"Q" * 32 + b")" * right) * 80
    expected += (bytes([240, 110]) * (left // 2) + bytes([90, 240]) * 16
                 + bytes([240, 110]) * (right // 2)) * 40
if len(raw) != 46080 or raw != expected:
    raise ValueError("IDR / P / P does not match the analytical NV12 reference")
print("PASS AVC 128x80 IDR/P/P 46080 bytes FFmpeg CPU NV12", hashlib.sha256(raw).hexdigest())
