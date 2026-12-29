#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check a TL18 video handoff against two commits without touching the worktree."""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

MEDIA = "experiments/run002/media/"
OWNED = {MEDIA + f for f in (
    "Run002StreamWorker.h", "Run002VaDecoder.h", "Run002VaProfile.h",
    "libva/renku_iHD.cpp", "libva/Run002VldTiles.h",
    "ffmpeg-native/renku-vaapi.patch", "ffmpeg-native/av1-minimal.patch",
)}
TESTS = "tests/run002-tl18-video/"


def git(*args, index=None, data=None):
    env = os.environ.copy()
    if index:
        env["GIT_INDEX_FILE"] = index
    return subprocess.run(["git", *args], input=data, stdout=subprocess.PIPE,
                          check=True, env=env).stdout


def check(base, patch):
    if not re.fullmatch("[0-9a-f]{40}", base):
        raise SystemExit("Expected the full BASE_SHA")
    if git("rev-parse", "--show-prefix").strip():
        raise SystemExit("Run from the root of the integration checkout")
    head = git("rev-parse", "HEAD").decode().strip()
    git("merge-base", "--is-ancestor", base, head)
    with tempfile.TemporaryDirectory() as tmp:
        index = os.path.join(tmp, "index")
        git("read-tree", base, index=index)
        git("apply", "--cached", "--whitespace=error", "-", index=index, data=patch)
        changes = git("diff", "--cached", "--raw", "--no-renames", "-z",
                      base, "--", index=index).split(b"\0")[:-1]
        if not changes:
            raise SystemExit("Empty patch")
        paths = []
        for record, raw in zip(changes[::2], changes[1::2]):
            path = raw.decode("utf-8")
            old, new, _, _, status = record.split()
            edit = (path in OWNED and status == b"M" and old[1:] == new)
            test = path.startswith(TESTS) and status in (b"A", b"M")
            if new not in (b"100644", b"100755") or not (edit or test):
                raise SystemExit("Outside VIDEO scope or invalid operation: " + repr(path))
            paths.append(path)
        # Compare actual paths, including newly added tests, without pathspec globbing.
        literals = [":(literal)" + p for p in paths]
        changed = git("diff", "--name-only", "--no-renames", base, head, "--", *literals)
        if changed:
            raise SystemExit("Refresh patch against " + head + "\n" + changed.decode())
        dirty = git("--no-optional-locks", "status", "--porcelain", "--untracked-files=all",
                    "--ignored", "--", *literals)
        if dirty:
            raise SystemExit("Local overlap:\n" + dirty.decode())
        git("read-tree", head, index=index)
        git("apply", "--cached", "--check", "--whitespace=error", "-", index=index, data=patch)
        if git("rev-parse", "HEAD").decode().strip() != head:
            raise SystemExit("HEAD moved, repeat the check")
        print("VIDEO paths and patch OK", base, "->", head)
        print(*paths, sep="\n")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("Usage: check-video.py BASE_SHA VIDEO.patch")
    try:
        check(sys.argv[1], Path(sys.argv[2]).read_bytes())
    except subprocess.CalledProcessError as err:
        raise SystemExit("Git check failed: " + str(err))
