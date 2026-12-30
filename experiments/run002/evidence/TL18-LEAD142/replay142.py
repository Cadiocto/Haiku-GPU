#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reproduce the two mismatches in Live 142 on Linux. No device I/O."""
import argparse
import hashlib
from pathlib import Path
import re
import runpy
import subprocess as sp
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
PINS = {
    19: "86426704afa5ddac181022b7d0a9f4d9808a81248c8a696331d50e79899a3a89",
    20: "d226eb0fbb2e4a8798df840b6e74b8c07bef8bebd4e77864b98bc881dcf8b8b5",
}


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def requests(path, key, gate):
    with zipfile.ZipFile(path) as archive:
        data = archive.read(key).decode().splitlines()
        rows = [r.split() for r in data if r.startswith("N150_REQ ")]
    inputs = "".join(f"{i} {r[5]}\n" for i, r in enumerate(rows, 1))
    out = sp.run([gate], text=True, input=inputs, capture_output=True, check=True)
    verdicts = [int(x) for x in out.stdout.splitlines()]
    check(len(rows) == len(verdicts), "incomplete slot data")
    return [(r[1], int(r[4]), int(r[5], 16) & 1, int(r[6]), v)
            for r, v in zip(rows, verdicts)]


def replay(root, traces):
    code = root/"experiments/run002"
    fixture = runpy.run_path(str(root/"tests/run002-tl18-desktop/suite-system.py"))
    text = (code/"rcs/RcsContext.h").read_text()
    function = re.search(r"inline bool irisControlSlot.*?\n\}", text, re.S).group()
    # Use the predicate from this build. No kernel module is compiled or loaded.
    test = "#include <stdint.h>\n#include <cstdio>\n" + function + """
int main() {
    unsigned seq, flags;
    while (scanf("%u %x", &seq, &flags) == 2)
        printf("%d\\n", int(irisControlSlot(flags & 1u, seq)));
}
"""
    with tempfile.TemporaryDirectory() as td:
        w = Path(td)
        gate = w/"check"
        sp.run(["g++", "-std=c++17", "-Wall", "-Werror", "-x", "c++", "-", "-o", gate],
               input=test, text=True, check=True)
        for number, pin in PINS.items():
            archive = traces/f"trace{number}.zip"
            check(hashlib.sha256(archive.read_bytes()).hexdigest() == pin, "trace mismatch")
            for cycle in (1, 17):
                d = requests(archive, f"client-draw-{cycle}.txt", gate)
                comp = requests(archive, f"client-compute-{cycle}.txt", gate)
                print("REF", number, "cycle", cycle, "engine,bytes,slot,objects,slot_ok", d, comp)
                check(d[:3] == [("render",448,0,4,1), ("compute",360,1,4,1),
                                ("render",2464,0,12,0)], "draw prefix or predicate changed")
                check(comp[:2] == [("render",448,0,4,1), ("compute",768,1,9,1)], "compute")
        fixture["prepare"](w)
        model = w/"boot/system/data/n150-va/iris-client"
        original = model.read_text()
        cases = [
            ("control",1,"command",11,"reject_safe",7),
            ("objects_only",1,"command",12,"reject_safe",7),
            ("slot_only",0,"command",11,"reject_safe",0),
            ("stage_only",1,"profile",11,"reject_safe",0),
            ("trace_shape",d[2][2],"profile",d[2][3],"reject_safe",0),
            ("no_return",0,"profile",12,"reject_open",0),
            ("lost",0,"profile",12,"reject_lost",0),
            ("wrong_id",0,"profile",12,"reject_wrong",0),
            ("stale",0,"profile",12,"reject_stale",0),
        ]
        for label, slot, stage, count, mode, wanted in cases:
            data = original.replace("local state=refused stage=command seq=3",
                f"local state=refused stage={stage} seq=3 slot={slot}")
            data = data.replace("objects=11 returned=1 state=$state",
                f"objects={count} returned=1 state=$state")
            if label == "trace_shape":
                data = data.replace("objects=11 returned=1 state=completed",
                                    "objects=$nbo returned=1 state=completed")
                data = data.replace("size=2464 slot=1", "size=2464 slot=1 nbo=12; "
                    "if ((i<=2)); then nbo=4; fi; if ((id<=52 && i==2)); then nbo=9; fi")
            check(data != original, "fixture replacement failed")
            model.write_text(data)
            rows, calls, _ = fixture["run"](w, mode)
            actual = calls.count("--verify-stream ")
            print(label, "video_invocations", actual,
                  " | ".join(x for x in rows if x.startswith(("GL draw", "GL texture", "Mixed"))))
            check(wanted == actual, "behavior has changed: " + label)
            if label == "trace_shape":
                check(any("Iris_state_uncertain" in s for s in rows), "reason")
                with zipfile.ZipFile(w/"boot/home/Desktop/N150-Results.zip") as results:
                    log = results.read("kernel.log").decode().splitlines()
                    jobs = [s for s in log if " file=53 " in s and s.startswith("N150_RCS_IRIS ")]
                    check(len(jobs)==3 and "seq=3 slot=0 bytes=2464 objects=12 returned=1 state=refused stage=profile" in jobs[-1], "shape")
                    check(any(" file=53 returned=1" in s and s.startswith("N150_IRIS_RETURN ") for s in log), "file return")
                    for s in log:
                        if " file=53 " in s:
                            print("SIMULATED", s)
        print("REPRODUCED_142=YES cases=9 trace_draw_inputs=4 GPU=NOT_RUN")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--root", type=Path, default=HERE/"source")
    p.add_argument("--traces", type=Path, default=HERE/"traces")
    a = p.parse_args()
    replay(a.root.resolve(), a.traces.resolve())
