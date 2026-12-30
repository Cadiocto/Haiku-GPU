#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reproduce the CPU A/V fixture with FFmpeg 7.1.6-0+deb13u1 and libx264."""
from pathlib import Path
import subprocess as sp
import tempfile
import suite_live as suite


def generate(path):
    # Ten 96px squares encode the frame number LSB first. A moving yellow
    # marker makes freezes and repeats visible independently to the viewer.
    video = ("color=c=0x142444:size=1920x1080:rate=25:duration=24,"
             "drawbox=x=0:y=0:w=960:h=96:color=black:t=fill")
    for bit in range(10):
        video += f",drawbox=x={bit*96}:y=0:w=96:h=96:color=white:t=fill:enable='bitand(n,{1<<bit})'"
    video += (",drawbox=x=0:y=512:w=1920:h=64:color=0x315272:t=fill[bg];"
              "color=c=0xf5c242:size=96x64:rate=25:duration=24[bar];"
              "[bg][bar]overlay=x='mod(n*16,2016)-96':y=512,format=yuv420p")
    sp.run(["ffmpeg", "-nostdin", "-v", "error", "-n", "-filter_threads", "1",
            "-filter_complex_threads", "1", "-f", "lavfi", "-i", video,
            "-f", "lavfi", "-i", "sine=frequency=1000:sample_rate=48000:duration=24",
            "-map", "0:v:0", "-map", "1:a:0", "-g", "25", "-bf", "0",
            "-c:v", "libx264", "-preset", "veryfast", "-x264-params", "scenecut=0:threads=1",
            "-threads:v", "1", "-crf", "20", "-color_range", "tv", "-colorspace", "bt709",
            "-color_primaries", "bt709", "-color_trc", "bt709", "-c:a", "pcm_s16le",
            "-ac", "2", "-threads:a", "1", "-fflags", "+bitexact", path], check=True)


def check(path):
    ff = ["ffmpeg", "-nostdin", "-v", "error", "-threads", "1", "-filter_threads", "1",
          "-hwaccel", "none", "-i", path]
    pixels = sp.check_output(ff + ["-map", "0:v:0", "-vf", "crop=960:2:0:48,format=gray",
                                   "-f", "rawvideo", "pipe:1"])
    assert len(pixels) == 600*960*2
    for frame in range(600):
        for bit in range(10):
            gray = pixels[frame*1920 + 96*bit + 48]
            assert (gray > 192 if frame & (1 << bit) else gray < 64), (frame, bit, gray)
    pcm = sp.check_output(ff + ["-map", "0:a:0", "-f", "s16le", "pipe:1"])
    assert len(pcm) == 48000*24*4
    for frame in range(600):
        assert any(pcm[frame*7680:(frame+1)*7680])
    print("AV_CLIP_HOST=PASS h264=1920x1080 frames=600 fps=25 pcm_s16le=48000x2 samples=1152000")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as work:
        clip = Path(work)/suite.AV_NAME
        generate(clip)
        if clip.read_bytes() != suite.av_clip():
            raise SystemExit("different encoding, check FFmpeg/libx264 versions")
        check(clip)
