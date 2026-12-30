#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Exercise the Live protocol, real private decoder and Linux VA I/O model."""
import os
from pathlib import Path
import re
import subprocess
import sys

from prepare import CASES

have_dav1d = "#define CONFIG_LIBDAV1D_DECODER 1" in Path(sys.argv[1]).read_text().splitlines()


def run(argv, mode, rc=0):
    env = dict(os.environ, N150_MODEL=mode)
    env.pop("N150_VIDEO_FIRST", None)
    if mode == "priority":
        env["N150_VIDEO_FIRST"] = "av1-10"
    if mode == "invalid":
        env["N150_VIDEO_FIRST"] = "../av1-10"
    p = subprocess.run(argv, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                       text=True, timeout=15)
    assert p.returncode == rc, (mode, argv, p.returncode, p.stdout, p.stderr)
    assert "AddressSanitizer" not in p.stderr and "runtime error:" not in p.stderr
    if len(argv) == 3 and argv[1] == "--verify-stream":
        if mode == "pending":
            assert "N150_VLD_FAILURE stage=WAIT reason=pending " in p.stderr, p.stderr
        if mode == "no-offer":
            assert "N150_VA_NEGOTIATION reason=capability " in p.stderr, p.stderr
    return p.stdout


reference = run(["./worker", "--verify-cpu-corpus"], "reference", 0 if have_dav1d else 1)
if have_dav1d:
    assert len(reference.splitlines()) == 7
    for line, (name, *_) in zip(reference.splitlines(), CASES):
        fmt = "P010" if name.endswith("10") else "NV12"
        rep = int(name.startswith(("vp9-", "av1-")))
        assert line == (f"N150_CPU_CLIP {name} format={fmt} frames={8+rep} repeats={rep} "
                        "pixels=OK pts=OK GPU=NOT_RUN"), line
    print(reference, end="")
else:
    assert "missing_cpu_decoder" in reference


def probe(name, mode, rc):
    return run(["./worker", "--verify-stream", name], mode, rc)


def shell(mode, rc):
    folder = Path("results " + mode)
    folder.mkdir()
    raw = run(["/bin/bash", "./run.sh", folder], mode, rc)
    assert (folder/"video/SUMMARY.txt").read_text() == raw and " PASS" not in raw
    rows = raw.splitlines()
    assert len(rows) == len(CASES)
    order = CASES[-1:] + CASES[:-1] if mode == "priority" else CASES
    for row, (name, *_) in zip(rows, order):
        assert row.startswith(f"VIDEO {name} "), row
    return rows


Path("player").write_text("""#!/bin/bash
[[ $1 == --verify-private-loader ]] || exit 1
echo 'N150_PLAYER_LINK=PASS claim=idle kit=private ffmpeg=private factory=resolved unloaded=1 decoder=NOT_RUN GPU=NOT_RUN'
""")
Path("player").chmod(0o755)
script = (Path("clips")/"run.sh").read_text()
script = script.replace("/boot/system/data/n150-direct/N150Player", "./player")
script = script.replace("/boot/system/data/n150-va/n150-va-direct", "./worker")
# Short ticks for this Linux fixture only.
script = script.replace("/bin/sleep 1", "/bin/sleep 0.02").replace("ticks >= 20", "ticks >= 100")
Path("run.sh").write_text(script)
rows = shell("model", 0)
cpu = shell("cpu", 0)
no_offer = shell("no-offer", 0)
other_depth = shell("other-depth", 0)
planes = 0
assert shell("priority", 0)[0].startswith("VIDEO av1-10 BLOCKED reason=VCS_receipt_missing ")
Path("invalid").mkdir()
assert not run(["/bin/bash", "./run.sh", "invalid"], "invalid", 2)
assert not Path("invalid/video").exists()
for row, software, unqualified, other, (name, codec, _, depth) in zip(rows, cpu, no_offer, other_depth, CASES):
    replay = int(codec in ("vp9", "av1"))
    for folder, backend in (("results model", "VA"), ("results cpu", "CPU")):
        if backend == "CPU" and codec == "av1" and not have_dav1d:
            continue
        raw = (Path(folder)/"video"/(name+".log")).read_text().splitlines()
        stage = "ready" if backend == "VA" else "device"
        assert len([r for r in raw if r.startswith(f"N150_VA_OPEN clip={name} stage={stage} ")]) == 1
        decoded_by = "libdav1d" if backend == "CPU" and codec == "av1" else codec
        read = 256*144*3*(8+replay)//(1 if depth == 10 else 2) if backend == "VA" else 0
        row_re = (rf"N150_DECODE clip={name} backend={backend} decoder={decoded_by} depth={depth} "
                  rf"duration_us=[1-9]\d* cpu_us=\d+ YUV_read_bytes={read} latency_p50_us=(\d+) "
                  rf"latency_p95_us=(\d+) latency_p99_us=(\d+) scanout=NOT_RUN")
        times, = [m.groups() for r in raw if (m := re.fullmatch(row_re, r))]
        assert list(map(int, times)) == sorted(map(int, times))
    count = 8 + replay
    fmt = "NV12" if depth == 8 else "P010"
    suffix = rf"pixels=OK close=OK drops=0 repeats={replay} check_fps=\d+\.\d+ cpu_pct=\d+\.\d+ p95_us=\d+ p99_us=\d+"
    assert re.fullmatch(f"VIDEO {name} BLOCKED reason=VCS_receipt_missing path=VA format={fmt} "
                        f"decoded={count} synced={count} retired={count} " + suffix, row), row
    if codec == "av1" and not have_dav1d:
        assert software == f"VIDEO {name} BLOCKED reason=VA_unavailable CPU_decoder_missing=libdav1d"
        assert unqualified == other == software, (unqualified, other)
    else:
        fallback = [software, unqualified]
        if codec != "h264":
            fallback.append(other)
        for response in fallback:
            assert re.fullmatch(f"VIDEO {name} SOFTWARE reason=VA_unavailable path=CPU format={fmt} "
                                f"decoded={count} synced=0 retired=0 " + suffix, response), response
        # Damage one real Y, U or V sample in the last newly reconstructed
        # picture. This leaves show-existing copies and all timestamps valid.
        # The render file opens, MEDIA_QUERY returns no offer, no VLD occurs.
        meta = Path("clips") / (name + ".nvp")
        good = meta.read_bytes()
        unit = 1 if depth == 8 else 2
        y = 256 * 144 * unit
        end = len(good) - replay * y * 3 // 2
        for offset in (end - y // 2 - 1, end - unit - 1, end - 1):
            changed = bytearray(good)
            changed[offset] ^= 1
            meta.write_bytes(changed)
            failed = probe(name, "no-offer", 1)
            assert "FAIL reason=CPU_pixels_or_PTS" in failed and " verified=7 " in failed, failed
            planes += 1
        meta.write_bytes(good)
    assert "FAIL reason=VA_pixels" in probe(name, "uv", 2)
    assert "FAIL reason=receive_or_drain" in probe(name, "pending", 2)
    print(f"HOST_MODEL {name} submits=8 waits=8 reads={count} unbinds=1 VCS=BLOCKED "
          f"CPU={software.split()[2]} bad_uv=refused pending=refused")
rows = shell("uv", 2)
assert "FAIL reason=VA_pixels" in rows[0] and all(" NOT TESTED " in row for row in rows[1:])
# Corrupt just the final chroma byte, then truncate the metadata.
meta = Path("clips/h264-ip.nvp")
saved = meta.read_bytes()
meta.write_bytes(saved[:-1] + bytes([saved[-1] ^ 1]))
assert "FAIL reason=CPU_pixels_or_PTS" in probe("h264-ip", "cpu", 1)
meta.write_bytes(saved[:12])
assert "FAIL reason=corpus" in probe("h264-ip", "cpu", 1)
meta.write_bytes(saved)
assert not probe("../other", "cpu", 1)
# A zero exit or loader marker cannot become evidence of actual decoding.
Path("worker").rename("decoder")
Path("worker").write_text("""#!/bin/bash
if [[ $1 == --verify-window-loader ]]; then exec ./decoder "$@"; fi
if [[ $N150_MODEL == hang ]]; then exec /bin/sleep 0.5; fi
if [[ $N150_MODEL == emptycpu ]]; then
    echo "VIDEO $2 SOFTWARE reason=VA_unavailable path=CPU decoded=0"
    exit 0
fi
echo "VIDEO $2 PASS"
""")
Path("worker").chmod(0o755)
for mode in "forged", "emptycpu":
    rows = shell(mode, 2)
    assert "FAIL reason=worker_protocol" in rows[0] and all(" NOT TESTED " in r for r in rows[1:])
Path("run.sh").write_text(script.replace("ticks >= 100", "ticks >= 8"))
rows = shell("hang", 2)
assert "FAIL reason=watchdog_timeout" in rows[0] and all(" NOT TESTED " in r for r in rows[1:])
print(f"HOST_VIDEO_SUITE clips=7 models=7 no_offer=7 corrupt_cpu_planes={planes} "
      "other_depth=6 priority=checked watchdog=bounded GPU=NOT_RUN")
