#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Synthetic consistency tests. No device, service or GUI invocation."""
import json
from pathlib import Path
import re
import runpy
import subprocess
import sys
import tempfile


assert __debug__
BASE = Path(__file__).resolve().parents[2] / "experiments/run002"
TOOL = BASE / "media/check-vcs-idr.py"
api = runpy.run_path(str(TOOL))


def emitter(source):
    return re.sub(r'"\s*"', '', (BASE / source).read_text())


# Keep the fixture tied to the actual emitters. Do not silently accept
# a stale service or a differently numbered qualification operation.
abi = (BASE / "render/RenderFrameAbi.h").read_text()
assert 'N150_FRAME_VCS_IDR=0x10001,' in abi and 'N150_FRAME_RCS_DRAW=0x10002,' in abi
assert "N150_FRAME_VCS_IP=0x10003," in abi
suffix = r' gen=%llu client=%llu completed_before=%llu\n'
assert 'TL18_QUAL op=%u ok=%u completed=%llu elapsed_us=%lld' + suffix in emitter(
    "app_server/N150DesktopRun.cpp")
peer = emitter("kernel/NativePeerSession.h")
assert 'N150_VCS_IDR rc=%ld loaded=%u y_errors=%lu uv_errors=%lu stop=%ld returned=%u' + suffix in peer
assert 'N150_VCS_IP rc=%ld loaded=%u verified=%lu y_errors=%lu uv_errors=%lu stop=%ld returned=%u' + suffix in peer
assert 'N150_RCS_DRAW rc=%ld loaded=%u pixels=%u returned=%u' + suffix in peer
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


vcs = b"KERN: N150_VCS_IDR rc=0 loaded=1 y_errors=0 uv_errors=0 stop=0 returned=1"
ip = b"KERN: N150_VCS_IP rc=0 loaded=1 verified=3 y_errors=0 uv_errors=0 stop=0 returned=1"
rcs = b"KERN: N150_RCS_DRAW rc=0 loaded=1 pixels=1024 returned=1"
binding = b" gen=81 client=33 completed_before=66\n"
exit_ok = b"0\n"


def exercise(engine):
    is_ip = engine == "ip"
    is_vcs = engine != "rcs"
    op, other_op = (b"65537", b"65538") if is_vcs else (b"65538", b"65537")
    if is_ip:
        op = b"65539"
    command = (ip if is_ip else vcs if is_vcs else rcs) + binding
    other = (rcs if is_vcs else vcs) + binding
    client = b"TL18_QUAL op=" + op + b" ok=1 completed=66 elapsed_us=4030" + binding
    before = b"KERN: earlier unrelated text\n" + snap(50, 1000000, 0)
    right = snap(100, 1100000, 1)
    after = before + command + right
    negative = 0

    def check(a, b, c=client, d=exit_ok):
        return api["check"](a, b, c, d, engine)

    def refuse(a=before, b=after, c=client, d=exit_ok):
        nonlocal negative
        try:
            check(a, b, c, d)
        except ValueError:
            negative += 1
            return
        raise AssertionError(f"invalid {engine} capture accepted")

    normal = check(before, after)
    assert normal["capture"] == "consistent" and normal["hardware_verdict"] is None
    assert normal["op"] == int(op) and normal["gen"] == 81 and normal["client"] == 33
    assert normal["completed_before"] == normal["completed"] == 66 and normal["elapsed_us"] == 4030
    if is_vcs:
        assert not normal["playback_tested"] and normal["uv_errors"] == normal["y_errors"] == 0
        assert normal["operation"] == ("AVC_HIGH_IP_128x80" if is_ip else "AVC_HIGH_IDR_144x48")
        assert "pixels" not in normal
        if is_ip:
            assert normal["verified"] == 3
            refuse(b=before + vcs + binding + right)
            for bad in (b"0", b"2", b"4", b"03", b"4294967299"):
                refuse(b=after.replace(b"verified=3 y_errors", b"verified=" + bad + b" y_errors"))
    else:
        assert not normal["opengl_tested"] and normal["pixels"] == 1024
        assert normal["operation"] == "RCS_DRAW_32x32" and "y_errors" not in normal
    assert check(before, before + snap(60, 1010000, 0) + command + right + snap(105, 1200000, 1)) == normal
    stamp = b"2026-12-28 01:02:03 KERN:"
    assert check(before.replace(b"KERN:", stamp), after.replace(b"KERN:", stamp)) == normal
    assert check(before.replace(b"angle=90", b"angle=270"),
                 after.replace(b"angle=90", b"angle=270"))["rotation"] == 270
    # A previous other-engine request may precede the baseline.
    assert check(other + before, other + after) == normal
    big_gen, big_serial = (1 << 64) - 1, (1 << 32) - 1
    big_binding = f" gen={big_gen} client={big_serial} completed_before=66\n".encode()
    left = snap(50, 1000000, 0, big_gen, big_serial)
    big = check(left, left + command.replace(binding, big_binding)
                + snap(100, 1100000, 1, big_gen, big_serial), client.replace(binding, big_binding))
    assert big["gen"] == big_gen and big["client"] == big_serial
    # All request identifiers are mandatory. Neither a plausible counter
    # inside the same interval nor two matching replies for a foreign
    # desktop can be associated with these snapshots.
    for bad in (b"\n", binding + binding, binding.replace(b"gen=81", b"gen=82"),
                binding.replace(b"client=33", b"client=32"), binding.replace(b"=66", b"=67"),
                binding.replace(b"=81", b"=081"), binding.replace(b"=33", b"=033"),
                binding.replace(b"=66", b"=066"), binding.replace(b"=81", b"=0"),
                binding.replace(b"=33", b"=0"), binding.replace(b"=33", b"=4294967296"),
                binding.replace(b"=81", b"=18446744073709551616"),
                binding.replace(b"=66", b"=18446744073709551616"),
                b" client=33 gen=81 completed_before=66\n", b" gen=81 client=33\n"):
        reply = client.replace(binding, bad)
        journal = after.replace(binding, bad)
        refuse(b=journal)
        refuse(c=reply)
        refuse(b=journal, c=reply)
    for count in (b"49", b"100", b"18446744073709551616"):
        refuse(b=after.replace(b"completed_before=66", b"completed_before=" + count),
               c=client.replace(b"=66", b"=" + count))
    keys = [b"rc=0", b"loaded=1", b"returned=1"]
    if is_vcs:
        keys += [b"y_errors=0", b"uv_errors=0", b"stop=0"]
    else:
        keys += [b"pixels=1024"]
        for pixels in (b"0", b"1023", b"1025", b"01024", b"1024.0", b"4294968320"):
            refuse(b=after.replace(b"pixels=1024", b"pixels=" + pixels))
    for key in keys:
        for bad in (b"", key[:-1] + b"2", key + b" " + key, key[:-1] + b"-1",
                    key[:-1] + b"00", key[:-1] + b"4294967295"):
            refuse(b=after.replace(key, bad))
    for row in (b"", command * 2, command.rstrip() + b" extra=1\n", command.lstrip(b"KERN: "),
                command.replace(b"KERN:", b"USER:"), b"2026-13-28 01:02:03 " + command,
                command.replace(b"KERN:", b"KERN 'spoof'[1]:"), b"KERN: forged " + command,
                other, other + command, command + other,
                b"KERN: N150_VCS_IDR=VISIBLE width=144 height=48 Y=6912/6912 UV=3456/3456 playback=UNTESTED\n"):
        refuse(b=before + row + right)
    for extra in (b"KERN: N150_VCS_IDR rc=-1", b"KERN: N150_RCS_DRAW rc=0", b"TL18_QUAL op=65538",
                  b"KERN: VT-d fault", b"KERN: DMAR fault", b"KERN: kernel panic", b"n150_vcs_idr rc=0",
                  b"KERN: app_server TL18 frame_total", b"VCS=NOT_RUN", b"RCS=NOT_RUN",
                  b"KERN: <DROP>", b"Last message repeated 2 times", b"GPU=NOT_RUN"):
        refuse(b=after + extra + b"\n")
    refuse(a=command + before, b=command + after)
    refuse(a=before + other, b=before + other + command + right)
    refuse(a=before, b=before)
    refuse(a=before, b=after[1:])
    refuse(a=right, b=after)
    refuse(b=before + command)
    refuse(b=before + right + command)
    refuse(b=after + snap(120, 1200000, 2))
    for changed in (snap(100, 1100000, 1, gen=99), snap(100, 1100000, 1, client=1),
                    snap(100, 1100000, 1, angle=270), snap(100, 1100000, 0),
                    snap(100, 1100000, 2), snap(66, 1100000, 1),
                    snap(100, 999999, 1), snap(100, 1004000, 1)):
        refuse(b=before + command + changed)
    for original, bad in ((b"src=", b"src=1"), (b"dst=", b"dst=0"), (b"submit=100", b"submit=99"),
                          (b"verified=100", b"verified=101"), (b"offline=3", b"offline=4"),
                          (b"failed=0", b"failed=1"), (b"upload_B=", b"upload_B=0"),
                          (b"requests=103", b"requests=104"), (b"angle=90", b"angle=0"),
                          (b"frame_clock", b"other_clock"), (b"commit_B=", b"commit_B=1"),
                          (b"KERN:", b"USER:"), (b"ctl=102", b"ctl=18446744073709551616")):
        assert original in right
        refuse(b=before + command + right.replace(original, bad))
    for row in (b"", command, client * 2, client.rstrip(), client + b"extra\n",
                b"TL18_QUAL reply missing or invalid\n", client.replace(op, other_op),
                client.replace(b"ok=1", b"ok=0"), client.replace(b"=66 ", b"=49 "),
                client.replace(b"=66 ", b"=100 "), client.replace(b"=66 ", b"=066 "),
                client.replace(b"=4030", b"=0"), client.replace(b"=4030", b"=15000001"),
                client.replace(b"=4030", b"=-2")):
        refuse(c=row)
    for code in (b"", b"0", b"00\n", b"1\n", b"0\n0\n"):
        refuse(d=code)

    with tempfile.TemporaryDirectory() as work:
        inputs = [Path(work) / x for x in ("before", "after", "client", "status")]
        for path, data in zip(inputs, (before, after, client, exit_ok)):
            path.write_bytes(data)

        def cli(choice=engine):
            option = ["--engine", choice] if choice else []
            return subprocess.run([sys.executable, "-B", TOOL, *option, *inputs],
                                  capture_output=True, timeout=5)

        result = cli()
        assert result.returncode == 0 and not result.stderr and json.loads(result.stdout) == normal
        assert cli(None).returncode == (0 if engine == "vcs" else 1)
        result = cli("rcs" if is_vcs else "vcs")
        assert result.returncode == 1 and not result.stdout
        negative += 1
        for data in (after[:-1], after + b"\x00\n", after + b"USER: N150_VCS_IDR nobody\n"):
            inputs[1].write_bytes(data)
            result = cli()
            assert result.returncode == 1 and not result.stdout and b"nobody" not in result.stderr
            negative += 1
        inputs[1].unlink()
        inputs[1].symlink_to(inputs[0])
        assert cli().returncode == 1
        negative += 1

    print(f"PASS {engine.upper()} syslog cross-check synthetic=6 negative={negative} "
          f"{engine.upper()}=NOT_RUN hardware_verdict=NONE")


exercise("vcs")
exercise("ip")
exercise("rcs")
