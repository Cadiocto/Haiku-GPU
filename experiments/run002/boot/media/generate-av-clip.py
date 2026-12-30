#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reproduce the CPU A/V fixtures with FFmpeg 7.1.6-0+deb13u1 and libx264."""
import json
from pathlib import Path
import subprocess as sp
import tempfile
import suite_live as suite


def generate(path, fps=25):
    # The independent transport test keeps its original bytes. For the minute
    # runs retain 5 extra seconds for warm-up and a tail beyond the sample.
    seconds, bits = (24, 10) if fps == 25 else (65, 12)
    speed = 16 if fps == 25 else 600//fps
    b_frames = 2 if fps == 30 else 0
    x264 = 'scenecut=0:threads=1' + (':b-adapt=0:open-gop=0' if b_frames else '')
    video = (f"color=c=0x142444:size=1920x1080:rate={fps}:duration={seconds},"
             f"drawbox=x=0:y=0:w={96*bits}:h=96:color=black:t=fill")
    for bit in range(bits):
        video += f",drawbox=x={bit*96}:y=0:w=96:h=96:color=white:t=fill:enable='bitand(n,{1<<bit})'"
    video += (",drawbox=x=0:y=512:w=1920:h=64:color=0x315272:t=fill[bg];"
              f"color=c=0xf5c242:size=96x64:rate={fps}:duration={seconds}[bar];"
              f"[bg][bar]overlay=x='mod(n*{speed},2016)-96':y=512,format=yuv420p")
    sp.run(["ffmpeg", "-nostdin", "-v", "error", "-n", "-filter_threads", "1",
            "-filter_complex_threads", "1", "-f", "lavfi", "-i", video,
            "-f", "lavfi", "-i", f"sine=frequency=1000:sample_rate=48000:duration={seconds}",
            "-map", "0:v:0", "-map", "1:a:0", "-g", str(fps), "-bf", str(b_frames),
            "-c:v", "libx264", "-preset", "veryfast", "-x264-params", x264,
            "-threads:v", "1", "-crf", "20", "-color_range", "tv", "-colorspace", "bt709",
            "-color_primaries", "bt709", "-color_trc", "bt709", "-c:a", "pcm_s16le",
            "-ac", "2", "-threads:a", "1", "-fflags", "+bitexact", path], check=True)


def check(path, fps=25):
    seconds, bits = (24, 10) if fps == 25 else (65, 12)
    frames = seconds*fps
    streams = json.loads(sp.check_output(["ffprobe", "-v", "error", "-show_streams", "-of", "json", path]))
    v, a = streams['streams']
    assert (v['codec_name'], v['width'], v['height'], v['avg_frame_rate']) == ('h264', 1920, 1080, f'{fps}/1')
    assert (a['codec_name'], a['sample_rate'], a['channels']) == ('pcm_s16le', '48000', 2)
    assert (v['has_b_frames'] > 0) == (fps == 30)
    ff = ["ffmpeg", "-nostdin", "-v", "error", "-threads", "1", "-filter_threads", "1",
          "-hwaccel", "none", "-i", path]
    width = bits*96
    pixels = sp.check_output(ff + ["-map", "0:v:0", "-vf", f"crop={width}:2:0:48,format=gray",
                                   "-f", "rawvideo", "pipe:1"])
    assert len(pixels) == frames*width*2
    for frame in range(frames):
        for bit in range(bits):
            gray = pixels[frame*2*width + 96*bit + 48]
            assert (gray > 192 if frame & (1 << bit) else gray < 64), (frame, bit, gray)
    pcm = sp.check_output(ff + ["-map", "0:a:0", "-f", "s16le", "pipe:1"])
    assert len(pcm) == 48000*seconds*4
    size = 48000*4//fps
    for frame in range(frames):
        assert any(pcm[frame*size:(frame+1)*size])
    print(f"AV_CLIP_HOST=PASS h264=1920x1080 frames={frames} fps={fps} pcm_s16le=48000x2 samples={len(pcm)//4}")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as work:
        for fps, (name, _, _) in suite.AV_SPECS.items():
            clip = Path(work)/name
            generate(clip, fps)
            if clip.read_bytes() != suite.av_clip(fps):
                raise SystemExit("different encoding, check FFmpeg/libx264 versions")
            check(clip, fps)
