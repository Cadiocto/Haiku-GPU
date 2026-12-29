#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Add a manual Interface Kit benchmark target to a disposable desktop tree."""
from pathlib import Path
import hashlib
from os import environ
import runpy
import sys


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def stage(os, manifest):
    here = Path(__file__).resolve().parent
    app = Path("src/servers/app")
    jam = app/"Jamfile"
    files = set()
    for line in manifest.read_text().splitlines():
        sha, name = line.split("  ", 1)
        p = Path(name)
        require(app in p.parents and p not in files and not p.is_absolute()
                and ".." not in p.parts and (os/p).resolve() == os/p, "bad path " + name)
        require(hashlib.sha256((os/p).read_bytes()).hexdigest() == sha, "desktop drift " + name)
        files.add(p)
    require(len(files) == 23 and app/"drawing/N150FrameClient.cpp" in files
            and app/"drawing/N150FrameSampler.h" in files
            and "TL18 frame_clock" in (os/app/"drawing/interface/local/AccelerantHWInterface.cpp").read_text(),
            "need the staged TL18 desktop")
    require((os/jam).resolve() == os/jam and hashlib.sha256((os/jam).read_bytes()).hexdigest()
            == "56d39cc4d56e23da8e6fabe967322d1658dd4af6f538d3b3c2fe7a45b47ac584", "app Jamfile drift")
    sources = [app/"N150DesktopRun.cpp", app/"N150DesktopRun.h", app/"drawing/N150Qualification.h"]
    client = os/app/"drawing/N150FrameClient.h"
    require(client.read_bytes() == (here/client.name).read_bytes(), "frame client drift")
    for rel in sources:
        require((here/rel.name).is_file() and not (os/rel).exists() and not (os/rel).is_symlink(),
                "benchmark collision " + str(rel))
    for rel in sources:
        (os/rel).write_bytes((here/rel.name).read_bytes())
    client.write_bytes(b"#define N150_DESKTOP_QUALIFY 1\n" + client.read_bytes())
    entry = "Application app_server :"
    (os/jam).write_text((os/jam).read_text().replace(entry,
        "Application n150_desktop_run : N150DesktopRun.cpp : libbe.so [ TargetLibstdc++ ] ;\n\n"+entry))
    manifest.write_text("".join(hashlib.sha256((os/p).read_bytes()).hexdigest()+"  "+str(p)+"\n"
                                for p in sorted(files | set(sources) | {jam})))
    print("TL18_DESKTOP_RUN=STAGED MANUAL_ONLY DEVICE_OPEN=0 NATIVE_COMPILE=NOT_RUN")


if __name__ == "__main__":
    # Only the explicitly selected desktop profile opts in.
    profile = environ.get('TL18_PROFILE', '0')
    require(profile in ('0', '1'), 'bad TL18_PROFILE')
    # Desktop Live often starts in portrait and the owner rotates after
    # Deskbar is ready. Respect saved settings and the explicit opt-out.
    late = environ.get('TL18_LATE_ROTATION', profile)
    require(late == '0' or (late == '1' and profile == '1'), 'bad TL18_LATE_ROTATION')
    tree, manifest = (Path(arg).resolve() for arg in sys.argv[1:])
    stage(tree, manifest)
    if profile == '1':
        verify = Path(__file__).with_name('stage-verified-compositor.py')
        runpy.run_path(str(verify))['stage'](tree, manifest, late=late == '1')
