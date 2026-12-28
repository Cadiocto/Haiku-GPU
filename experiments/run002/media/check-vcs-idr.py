#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read-only cross-check of one TL18 VCS IDR request and its desktop interval.

RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d formats KERN rows
in src/servers/syslog_daemon/syslog_output.cpp. Both debug_printf and dprintf
reach the same kernel buffer (src/system/kernel/debug/debug.cpp). These
records do not authenticate the device, the boot image or the caller.
"""
import argparse
import datetime
import json
from pathlib import Path
import re
import sys


LIMIT = 16 << 20
NUMBER = rb"(0|[1-9][0-9]{0,19})"
CLIENT = re.compile(rb"TL18_QUAL op=65537 ok=1 completed=" + NUMBER + rb" elapsed_us=" + NUMBER + rb"\n")
KERNEL = re.compile(rb"(?:(\d{4}-\d\d-\d\d \d\d:\d\d:\d\d) )?KERN: ([ -~]+)")
IDR = b"N150_VCS_IDR rc=0 loaded=1 y_errors=0 uv_errors=0 stop=0 returned=1"
TOTAL = b"app_server TL18 frame_total "
CLOCK = b"app_server TL18 frame_clock "
COUNTERS = ("gen client src dst submit complete ctl exec verified fill copy batch pixels "
            "upload_B read_B commit_B requests declined invalid offline failed").split()
IDENTITY = ("gen", "client", "src", "dst")
TIME = ("at_us", "angle", "requests", "complete")
FOREIGN = (b"N150_RCS", b"TL18_QUAL", b"VCS=", b"GPU=NOT_RUN", b"<DROP>",
           b"LAST MESSAGE REPEATED", b"CANDIDATE_EXECUTION=", b"N150_SESSION_REFUSED",
           b"VT-D FAULT", b"DMAR FAULT", b"KERNEL PANIC")


def require(ok, why):
    if not ok:
        raise ValueError(why)


def read(path, size):
    require(path.is_file() and not path.is_symlink(), "expected a regular file")
    with path.open("rb") as stream:
        raw = stream.read(size + 1)
    require(0 < len(raw) <= size and raw.endswith(b"\n") and b"\x00" not in raw,
            "empty, oversized or incomplete input")
    return raw


def fields(text, keys):
    parts = text.split(b" ")
    require(len(parts) == len(keys), "incomplete desktop counters")
    result = {}
    for key, part in zip(keys, parts):
        name, _, number = part.partition(b"=")
        require(name == key.encode() and re.fullmatch(NUMBER, number)
                and int(number) < 1 << 64, "invalid desktop field")
        result[key] = int(number)
    return result


def kernel(line):
    m = KERNEL.fullmatch(line)
    require(m, "unexpected log source or malformed row")
    if m[1]:
        try:
            datetime.datetime.strptime(m[1].decode("ascii"), "%Y-%m-%d %H:%M:%S")
        except ValueError:
            raise ValueError("invalid log timestamp") from None
    return m[2]


def snapshot(total, clock):
    f = fields(total, COUNTERS)
    t = fields(clock, TIME)
    client = f["client"]
    n = f["verified"]
    require(f["gen"] and 0 < client < 1 << 32 and f["src"] == (client << 32) + 0xfffffffe
            and f["dst"] == f["src"] + 1, "unexpected desktop binding")
    require(0 < t["at_us"] < 1 << 63 and t["angle"] in (90, 270)
            and t["requests"] == f["requests"] == n + f["declined"]
            and t["complete"] == f["complete"] == f["submit"] == f["exec"] == n
            and f["ctl"] > n and not f["failed"]
            and n == f["fill"] + f["copy"] + f["batch"]
            and f["upload_B"] == f["read_B"] == n * 9216000
            and f["commit_B"] == 4 * f["pixels"] and n <= f["pixels"] <= n * 1920 * 1200,
            "inconsistent desktop snapshot")
    return dict(f, at_us=t["at_us"], angle=t["angle"])


def check(before, after, client, status):
    require(status == b"0\n", "command did not exit successfully")
    reply = CLIENT.fullmatch(client)
    require(reply, "wrong command, refusal or incomplete client result")
    completed, elapsed = map(int, reply.groups())
    require(completed < 1 << 64 and 0 < elapsed <= 15000000, "invalid reply counter or latency")
    require(after.startswith(before) and len(after) > len(before), "syslog changed, rotated or stale")
    require(not re.search(rb"N150_VCS|TL18_QUAL", before, re.I), "prior qualification in syslog")

    # The kernel row has no request ID. Require two complete app_server
    # snapshots around it and exactly one control beyond the verified EXECs.
    start = before.rfind(TOTAL)
    require(start >= 0, "missing pre-command desktop snapshot")
    initial = before[before.rfind(b"\n", 0, start) + 1:]
    current = pending = None
    count = 0
    compared = False
    for prior, data in ((True, initial), (False, after[len(before):])):
        for line in data.split(b"\n"):
            upper = line.upper()
            require(not any(marker in upper for marker in FOREIGN), "foreign, dropped or repeated result")
            if b"N150_VCS" in upper:
                require(not prior and not count and not pending and kernel(line) == IDR,
                        "duplicate, unrelated or failed VCS result")
                count = 1
            elif b"APP_SERVER TL18 FRAME_TOTAL" in upper:
                body = kernel(line)
                require(not pending and body.startswith(TOTAL), "ambiguous frame record")
                pending = body[len(TOTAL):]
            elif b"APP_SERVER TL18 FRAME_CLOCK" in upper:
                body = kernel(line)
                require(pending and body.startswith(CLOCK), "orphan frame clock")
                f = snapshot(pending, body[len(CLOCK):])
                pending = None
                if current is not None:
                    require(all(current[k] == f[k] for k in IDENTITY + ("angle",))
                            and all(current[k] <= f[k] for k in COUNTERS)
                            and current["at_us"] < f["at_us"], "changed binding, rotation or counter reset")
                    require(all(current[k] == f[k] for k in ("invalid", "offline", "failed")),
                            "client lost the desktop binding")
                    extra = f["ctl"] - current["ctl"] - (f["exec"] - current["exec"])
                    require(extra == int(count and not compared), "unexpected number of controls")
                    if count and not compared:
                        require(current["complete"] <= completed < f["complete"]
                                and elapsed <= f["at_us"] - current["at_us"],
                                "client result outside IDR interval")
                        compared = True
                current = f
        require(current and not pending, "incomplete frame snapshot")
    require(count and compared, "missing kernel result or post-command frame")
    return dict(capture="consistent", operation="AVC_HIGH_IDR_144x48", completed=completed,
                elapsed_us=elapsed, rotation=current["angle"], y_errors=0, uv_errors=0,
                hardware_verdict=None, playback_tested=False)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("before", "after", "client", "status"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    try:
        result = check(read(args.before, LIMIT), read(args.after, LIMIT), read(args.client, 256),
                       read(args.status, 8))
    except (OSError, ValueError) as error:
        # Never copy a line or an arbitrary path from the system log.
        reason = "unreadable input" if isinstance(error, OSError) else str(error)
        print(f"VCS IDR capture rejected ({reason})", file=sys.stderr)
        return 1
    print(json.dumps(result, sort_keys=True))
    return 0


if __name__ == "__main__":
    sys.exit(main())
