#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Synthetic consistency tests. No device, service or GUI invocation."""
import json
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile


assert __debug__
BASE = Path(__file__).resolve().parents[2] / "experiments/run002"
TOOL = BASE / "media/check-vcs-idr.py"
api = runpy.run_path(str(TOOL))
check = api["check"]
# Keep the fixture tied to the actual emitters. Do not silently accept
# a stale service or a differently numbered RCS operation.
assert 'N150_FRAME_VCS_IDR=0x10001,' in (BASE / "render/RenderFrameAbi.h").read_text()
assert 'TL18_QUAL op=%u ok=%u completed=%llu elapsed_us=%lld\\n' in (
    BASE / "app_server/N150DesktopRun.cpp").read_text()
assert 'N150_VCS_IDR rc=%ld loaded=%u y_errors=%lu uv_errors=%lu stop=%ld returned=%u\\n' in (
    BASE / "kernel/NativePeerSession.h").read_text()
assert 'app_server TL18 frame_total gen=%llu client=%llu src=%llu dst=%llu ' in (
    BASE / "app_server/desktop-session.patch").read_text()
assert 'app_server TL18 frame_clock at_us=%lld angle=%d requests=%llu complete=%llu' in (
    BASE / "app_server/desktop-view.patch").read_text()


def snap(n, t, extra, gen=81, client=33, angle=90):
    src = (client << 32) + 0xfffffffe
    return (f"KERN: app_server TL18 frame_total gen={gen} client={client} src={src} dst={src+1} "
            f"submit={n} complete={n} ctl={n+extra+1} exec={n} verified={n} "
            f"fill={n} copy=0 batch=0 pixels={n*12} upload_B={n*9216000} read_B={n*9216000} "
            f"commit_B={48*n} requests={n+3} declined=3 invalid=0 offline=3 failed=0\n"
            f"KERN: unrelated desktop traffic\n"
            f"KERN: app_server TL18 frame_clock at_us={t} angle={angle} requests={n+3} complete={n}\n"
            ).encode()


before = b"KERN: earlier unrelated text\n" + snap(50, 1000000, 0)
idr = b"KERN: N150_VCS_IDR rc=0 loaded=1 y_errors=0 uv_errors=0 stop=0 returned=1\n"
right = snap(100, 1100000, 1)
client = b"TL18_QUAL op=65537 ok=1 completed=66 elapsed_us=4030\n"
exit_ok = b"0\n"
after = before + idr + right
normal = check(before, after, client, exit_ok)
assert normal["capture"] == "consistent" and normal["hardware_verdict"] is None
assert not normal["playback_tested"] and normal["completed"] == 66 and normal["elapsed_us"] == 4030
assert check(before, before + snap(60, 1010000, 0) + idr + right + snap(105, 1200000, 1),
             client, exit_ok) == normal
stamp = b"2026-12-28 01:02:03 KERN:"
assert check(before.replace(b"KERN:", stamp), after.replace(b"KERN:", stamp), client, exit_ok) == normal
assert check(before.replace(b"angle=90", b"angle=270"), after.replace(b"angle=90", b"angle=270"),
             client, exit_ok)["rotation"] == 270
negative = 0


def refuse(a=before, b=after, c=client, d=exit_ok):
    global negative
    try:
        check(a, b, c, d)
    except ValueError:
        negative += 1
        return
    raise AssertionError("invalid receipt accepted")


for key in (b"rc=0", b"loaded=1", b"y_errors=0", b"uv_errors=0", b"stop=0", b"returned=1"):
    for bad in (b"", key[:-1] + b"2", key + b" " + key, key[:-1] + b"-1",
                key[:-1] + b"00", key[:-1] + b"4294967295"):
        refuse(b=after.replace(key, bad))
for row in (b"", idr * 2, idr.rstrip() + b" extra=1\n", idr.lstrip(b"KERN: "),
            idr.replace(b"KERN:", b"USER:"), b"2026-13-28 01:02:03 " + idr,
            idr.replace(b"KERN:", b"KERN 'spoof'[1]:"), b"KERN: forged " + idr,
            b"KERN: N150_VCS_IDR=VISIBLE width=144 height=48 Y=6912/6912 UV=3456/3456 playback=UNTESTED\n"):
    refuse(b=before + row + right)
for other in (b"KERN: N150_VCS_IDR rc=-1", b"KERN: N150_RCS_DRAW rc=0", b"TL18_QUAL op=65538",
              b"KERN: VT-d fault", b"KERN: DMAR fault", b"KERN: kernel panic", b"n150_vcs_idr rc=0",
              b"KERN: app_server TL18 frame_total", b"VCS=NOT_RUN", b"KERN: <DROP>", b"Last message repeated 2 times", b"GPU=NOT_RUN"):
    refuse(b=after + other + b"\n")
refuse(a=idr + before, b=idr + after)
refuse(a=before, b=before)
refuse(a=before, b=after[1:])
refuse(a=right, b=after)
refuse(b=before + idr)
refuse(b=before + right + idr)
refuse(b=after + snap(120, 1200000, 2))
for changed in (snap(100, 1100000, 1, gen=99), snap(100, 1100000, 1, client=1),
                snap(100, 1100000, 1, angle=270), snap(100, 1100000, 0),
                snap(100, 1100000, 2), snap(66, 1100000, 1),
                snap(100, 999999, 1), snap(100, 1004000, 1)):
    refuse(b=before + idr + changed)
for original, bad in ((b"src=", b"src=1"), (b"dst=", b"dst=0"), (b"submit=100", b"submit=99"),
                      (b"verified=100", b"verified=101"), (b"offline=3", b"offline=4"),
                      (b"failed=0", b"failed=1"), (b"upload_B=", b"upload_B=0"),
                      (b"requests=103", b"requests=104"), (b"angle=90", b"angle=0"),
                      (b"frame_clock", b"other_clock"), (b"commit_B=", b"commit_B=1"),
                      (b"KERN:", b"USER:"), (b"ctl=102", b"ctl=18446744073709551616")):
    assert original in right
    refuse(b=before + idr + right.replace(original, bad))
for row in (b"", idr, client * 2, client.rstrip(), client + b"extra\n", b"TL18_QUAL reply missing or invalid\n",
            client.replace(b"65537", b"65538"), client.replace(b"ok=1", b"ok=0"),
            client.replace(b"=66 ", b"=49 "), client.replace(b"=66 ", b"=100 "),
            client.replace(b"=66 ", b"=066 "), client.replace(b"=4030", b"=0"),
            client.replace(b"=4030", b"=15000001"), client.replace(b"=4030", b"=-2")):
    refuse(c=row)
for code in (b"", b"0", b"00\n", b"1\n", b"0\n0\n"):
    refuse(d=code)

with tempfile.TemporaryDirectory() as work:
    inputs = [Path(work) / x for x in ("before", "after", "client", "status")]
    for path, data in zip(inputs, (before, after, client, exit_ok)):
        path.write_bytes(data)
    def cli():
        return subprocess.run([sys.executable, "-B", TOOL, *inputs], capture_output=True, timeout=5)
    result = cli()
    assert result.returncode == 0 and not result.stderr and json.loads(result.stdout) == normal
    for data in (after[:-1], after + b"\x00\n", after + b"USER: N150_VCS_IDR nobody\n"):
        inputs[1].write_bytes(data)
        result = cli()
        assert result.returncode == 1 and not result.stdout and b"nobody" not in result.stderr
        negative += 1
    inputs[1].unlink()
    inputs[1].symlink_to(inputs[0])
    assert cli().returncode == 1
    negative += 1

print(f"PASS VCS IDR syslog cross-check synthetic=4 negative={negative} VCS=NOT_RUN hardware_verdict=NONE")
