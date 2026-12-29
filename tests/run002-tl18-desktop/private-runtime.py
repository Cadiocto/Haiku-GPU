#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay the unpackaged #133 Direct targets. No HPKG or target execution claim."""
import argparse
from pathlib import Path
import runpy
import sys
import tempfile
from types import SimpleNamespace

HERE = Path(__file__).resolve().parents[2]/"experiments/run002/integration"
sys.path.insert(0, str(HERE))
audit = runpy.run_path(str(HERE/"check-direct-runtime.py"))
va, app = audit["va"], audit["app"]
CANDIDATE = "1e28e9525d37d0c0ed6231e871a2c7baeccd8743"
# sha256sum of the sorted sha256sum manifest of all 22 native-direct files.
UNPACKAGED = "0ee75f4eab47bd2036b0a951ab0ddd784d2254fea7b16d55e30818e99f37bc52"


def test_subset():
    name = "vaGetDisplayRenkuN150HCP"
    for mask in range(16):
        frontend = SimpleNamespace(exports={name} if mask & 1 else set())
        util = SimpleNamespace(imports={name} if mask & 2 else set())
        bins = {"libavutil.so": b"renku-hcp\0" if mask & 4 else b"renku-ip\0",
                va.DRIVER: b"RenkuOS N150 HCP Main/Main10 IP subset\0" if mask & 8 else b""}
        try:
            actual = va.check_hcp(frontend, util, bins)
        except ValueError as exc:
            va.require(0 < mask < 15 and "incomplete private HCP" in str(exc), (mask, str(exc)))
        else:
            va.require(mask in (0, 15) and actual == bool(mask), ("accepted HCP subset", mask))
    print("PRIVATE_HCP_MODEL=PASS PARTIAL_REJECTED=14 HISTORIC=1 COMPLETE=1")


def replay(root, iso):
    # This fixture has no DIRECT.sha256 or HPKG. Keep it separate from
    # check-direct-runtime.py's mandatory finished-package verification.
    folder = root/"native-direct"
    media = root/"native-components/media"
    va.require(app.read(root/"source.txt").splitlines()[0] == b"CANDIDATE="+CANDIDATE.encode(),
               "expected #133 source")
    manifest = b"".join((va.sha(app.read(path))+"  "+path.name+"\n").encode()
                        for path in sorted(folder.iterdir()))
    va.require(va.sha(manifest) == UNPACKAGED, "expected exact #133 Direct files")
    with tempfile.TemporaryDirectory() as work:
        scratch = Path(work)
        staged = app.payload(folder, media)
        app.stage(staged, scratch/"data")
        payload = {}
        for member, source in app.FILES.items():
            raw = payload[member] = app.read(scratch/"data"/member)
            (scratch/source).write_bytes(raw)
        audit["CHECK"]["verify"](scratch, media)
        payload.update(audit["runtime"](media.parent, CANDIDATE, scratch/"lib"))
        tree = va.closure.Tree()
        if iso:
            audit["reference"](iso, tree, scratch/"target")
        audit["routes"](payload, tree, scratch/"target", iso)
    print("DIRECT_133_UNPACKAGED=PASS HPKG=ABSENT TARGET_EXECUTION=0")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("artifact", type=Path, help="unpacked components artifact from #133")
    cli.add_argument("--reference-iso", type=Path)
    args = cli.parse_args()
    test_subset()
    replay(args.artifact, args.reference_iso)
