# SPDX-License-Identifier: MIT
"""Construct nontrivial DPBs and resolve display order independently of libva."""
from pathlib import Path
import re
import struct
import subprocess
import sys

codec, depth = sys.argv[1:]
assert codec in ("av1", "vp9", "hevc") and depth in ("8", "10")
base = ["ffmpeg", "-nostdin", "-loglevel", "error", "-filter_threads", "1",
        "-threads", "1", "-y", "-xerror"]
source = ["-f", "lavfi", "-i", "testsrc2=size=256x144:rate=30", "-frames:v", "36",
          "-threads", "1", "-pix_fmt", "yuv420p10le" if depth == "10" else "yuv420p"]
if codec == "hevc":
    # The private HCP endpoint is restricted to Main or Main10 IP.
    settings = "log-level=error:pools=none:frame-threads=1:wpp=0:ref=1:weightp=0:" \
               "bframes=0:scenecut=0:open-gop=0:keyint=12"
    subprocess.run(base + source + ["-c:v", "libx265", "-x265-params", settings, "clip.mkv"], check=True)
    order = list(range(1, 37))
    submitted, hidden = 36, 0
else:
    encoder = (["-c:v", "libaom-av1", "-cpu-used", "5"] if codec == "av1" else
               ["-c:v", "libvpx-vp9", "-deadline", "good", "-speed", "4"])
    for stage in ("1", "2"):
        subprocess.run(base + source + encoder + ["-b:v", "800k", "-lag-in-frames", "25",
                       "-auto-alt-ref", "1", "-g", "60", "-pass", stage, "clip.ivf"], check=True)
    trace = subprocess.run(base + ["-loglevel", "info", "-i", "clip.ivf", "-c", "copy",
                           "-bsf:v", "trace_headers", "-f", "null", "-"],
                           text=True, stderr=subprocess.PIPE, check=True).stderr
    parts = re.split(r"\bshow_existing_frame\s+[01] = ", trace)[1:]
    submitted = hidden = 0
    slots, order = [0]*8, []
    for part in parts:
        if part[0] == "1":
            k = int(re.search(r"frame_to_show_map_idx\s+[01]+ = (\d+)", part)[1])
            assert slots[k]
            order.append(slots[k])
            continue
        submitted += 1
        flags = re.search(r"refresh_frame_flags\s+[01]+ = (\d+)", part)
        assert flags or submitted == 1
        refresh = int(flags[1]) if flags else 255
        for k in range(8):
            if refresh & (1 << k):
                slots[k] = submitted
        if re.search(r"\bshow_frame\s+1 = 1", part):
            order.append(submitted)
        else:
            hidden += 1
    assert len(order) == 36 and hidden > 0, (codec, order, hidden)
    # Display an older slot twice. Both packets require a new PTS but
    # neither may cause a submission or read the latest reconstruction.
    seq = max(n for n in slots if n in order and n != order[-1])
    slot = slots.index(seq)
    if codec == "av1":
        assert not re.search(r"(?:decoder_model_info_present_flag|frame_id_numbers_present_flag|"
                             r"reduced_still_picture_header)\s+1 = 1", trace)
        packet = bytes((0x12, 0, 0x1a, 1, 0x88 | (slot << 4)))
    else:
        packet = bytes([(0x88 if depth == "8" else 0x98) | slot])
    data = bytearray(Path("clip.ivf").read_bytes())
    assert data[:4] == b"DKIF"
    offsets, pos = [], 32
    while pos < len(data):
        size, pts = struct.unpack_from("<IQ", data, pos)
        pos += 12 + size
        offsets.append(pts)
    assert pos == len(data) and offsets == list(range(36)), offsets
    struct.pack_into("<I", data, 24, 38)
    for stamp in (36, 37):
        data += struct.pack("<IQ", len(packet), stamp) + packet
        order.append(seq)
    Path("clip.ivf").write_bytes(data)
    subprocess.run(base + ["-i", "clip.ivf", "-c:v", "copy", "clip.mkv"], check=True)

# Decode every visible byte with the host FFmpeg on the CPU. The model
# uses the first appearance of each sequence, never a presentation counter.
subprocess.run(base + ["-i", "clip.mkv", "-threads", "1", "-fps_mode", "passthrough",
               "-pix_fmt", "p010le" if depth == "10" else "nv12", "-f", "rawvideo", "clip.raw"], check=True)
frames = Path("clip.raw").read_bytes()
size = 256*144*3//(1 if depth == "10" else 2)
assert len(frames) == len(order)*size
if codec != "hevc":
    off = size*order.index(order[-1])
    assert frames[-2*size:] == frames[off:off+size]*2
    assert frames[-3*size:-2*size] != frames[-size:]
Path("clip.order").write_text(f"{submitted} {hidden} {len(order)}\n" + " ".join(map(str, order)) + "\n")
