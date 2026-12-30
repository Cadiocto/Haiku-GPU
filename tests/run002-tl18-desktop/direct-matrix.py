#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Local socket fixture for the linked synthetic host direct-window worker."""
import argparse
import json
import os
import socket
import struct
import subprocess
from pathlib import Path


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("fixture", type=Path)
parser.add_argument("--baseline", action="store_true", help="expect the old coded-height reply")
args = parser.parse_args()
# This program runs only in the disposable build directory prepared by
# check-direct-matrix.sh. The worker there wraps the VA transport itself;
# do not substitute a native driver executable or a physical device.
assert Path("worker").is_file() and Path("renku_iHD_drv_video.so").is_file()
probe = json.loads(subprocess.check_output([
    "ffprobe", "-v", "error", "-select_streams", "v:0", "-show_packets",
    "-show_streams", "-show_data", "-of", "json", str(args.fixture)]))
s = probe["streams"][0]
w, h = s["width"], s["height"]
codec, bits = s["codec_name"], 10 if s["pix_fmt"] == "yuv420p10le" else 8
profiles = {
    ("h264", 8): (1, 7), ("hevc", 8): (2, 17), ("hevc", 10): (2, 18),
    ("vp9", 8): (4, 19), ("vp9", 10): (4, 21), ("av1", 8): (8, 32), ("av1", 10): (8, 32),
}
which, profile = profiles[codec, bits]
assert len(probe["packets"]) == 16 and s["time_base"] == "1/1000"
assert (w, h) in ((128, 80), (1920, 1080))
assert not args.baseline or (codec, bits, w, h) == ("h264", 8, 1920, 1080)
Path("setting").write_text(f"{profile} {int(bits == 10)} 16\n")
Path("window").touch()
if (w, h) == (1920, 1080):
    Path("hd").touch()
else:
    Path("hd").unlink(missing_ok=True)


def payload(rows):
    return bytes.fromhex("".join(line.split(": ", 1)[1].split("  ", 1)[0].replace(" ", "")
                                 for line in rows.strip().splitlines()))


va, client = socket.socketpair()
client.settimeout(8)
proc = subprocess.Popen(["./worker", "--direct"], stdin=va, stdout=subprocess.PIPE,
                        stderr=subprocess.PIPE,
                        env={**os.environ, "LIBGL_ALWAYS_SOFTWARE": "1", "GALLIUM_DRIVER": "llvmpipe",
                             "MESA_SHADER_CACHE_DISABLE": "true", "LP_NUM_THREADS": "4"})
va.close()
serial = 0
pics = []
abi = 0x18415602


def receive_exact(n):
    out = bytearray()
    while len(out) < n:
        part = client.recv(n - len(out))
        assert part, ("closed", serial)
        out.extend(part)
    return out


def request(op, pts=0, dts=0, duration=0, codec=0, width=0, height=0, data=b"", key=0, extra=b""):
    global serial
    serial += 1
    q = struct.pack("<IIQqqqIIIIII", abi, op, serial, pts, dts, duration, codec, width, height,
                    len(data), key, 0)
    assert len(q) == 64
    client.sendall(q + extra + data)
    r = struct.unpack("<IIQqIIIIIIIIII", receive_exact(64))
    assert r[0] == abi and r[2] == serial, r
    return r


class BaselineMismatch(Exception):
    pass


def pictures():
    while True:
        r = request(3)
        if r[1] in (2, 3):
            return r[1]
        assert r[1] == 5, r
        if args.baseline:
            # This exact valid crop used to advertise 1088 rows as if all
            # were visible. No further frame is consumed on the bad format.
            assert (r[4], r[5], r[6], r[7], r[-1]) == (1920, 1088, 8, 0, 0), r
            raise BaselineMismatch
        assert (r[4], r[5], r[6], r[7], r[-1]) == (w, h, bits, 0, 0), r
        pics.append(r[3])
        assert request(6, pts=r[3])[1] == 1


observed = False
try:
    extra = payload(s.get("extradata", ""))
    assert len(extra) == s.get("extradata_size", 0)
    assert request(1, codec=which, width=w, height=h, data=extra,
                   extra=struct.pack("<IIIIII", 1, 1, 1, 1, 0, 0))[1] == 1
    for p in probe["packets"]:
        data = payload(p["data"])
        assert len(data) == int(p["size"])
        while True:
            # A missing FFmpeg packet duration is zero, not a nominal FPS.
            reply = request(2, pts=int(p["pts"]) * 1000,
                            dts=int(p["dts"]) * 1000 if p.get("dts") is not None else -9223372036854775808,
                            duration=int(p.get("duration", 0)) * 1000, data=data, key=int("K" in p["flags"]))
            if reply[1] == 1:
                break
            assert reply[1] == 2, reply
            pictures()
        pictures()
    assert request(4)[1] == 1 and pictures() == 3
    assert pics == sorted(int(p["pts"]) * 1000 for p in probe["packets"])
    assert request(5)[1] == 1
except BaselineMismatch:
    observed = True
finally:
    client.close()
    out, err = proc.communicate(timeout=10)
    print(out.decode(errors="replace"), end="")
    print(err.decode(errors="replace"), end="")
    if args.baseline:
        assert observed and proc.returncode != 0, proc.returncode
    else:
        assert proc.returncode == 0, proc.returncode
if args.baseline:
    print("BASELINE_CODED_REPLY=FAIL expected_visible=1080 observed_coded=1088 VCS=NOT_RUN")
else:
    print(f"DIRECT_WINDOW_IPC=PASS codec={codec} depth={bits} {w}x{h} visible_frames={len(pics)} VCS=NOT_RUN")
