#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Adversarial tests for path and mode checks. No target build or HPKG claim."""
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parents[2]/"experiments/run002/integration"))
import direct_payload as app

files = {name: b"mock "+name.encode() for name in app.FILES}
files[".PackageInfo"] = app.INFO
files[app.LICENSE] = b"fixture"
with tempfile.TemporaryDirectory() as work:
    root = Path(work)/"payload"
    app.stage(files, root)
    members = {str(f.relative_to(root)): {1: int(f.is_dir()), 2: f.stat().st_mode & 0o777}
               for f in root.rglob("*")}
    package = SimpleNamespace(entries=members, file=lambda name: (root/name).read_bytes())
    app.verify_members(files, package)
    for name in ("apps/MediaPlayer", "add-ons/media/plugins/ffmpeg", "lib/libmedia.so",
                 "data/n150-direct/lib/libavcodec.so.60", "data/n150-va/libEGL_n150.so.1",
                 "data/launch/system", app.WORKER, app.PLUGIN, app.KIT, app.PLAYER):
        package.entries = dict(members)
        package.entries[name] = {1: 0 if name not in files else 2, 2: 0o755}
        try:
            app.verify_members(files, package)
        except ValueError:
            continue
        raise AssertionError("accepted path or symlink "+name)
    package.entries = dict(members)
    package.entries[app.WORKER] = {1: 0, 2: 0o644}
    try:
        app.verify_members(files, package)
    except ValueError:
        pass
    else:
        raise AssertionError("non-executable worker accepted")
    package.entries = members
    (root/app.PLUGIN).write_bytes(b"changed")
    try:
        app.verify_members(files, package)
    except ValueError:
        pass
    else:
        raise AssertionError("changed plugin accepted")
print("DIRECT_PACKAGE_POLICY=PASS HOST_MODEL=1")
