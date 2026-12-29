#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Offline regression for the video patch check, in a disposable repository."""
from pathlib import Path
import subprocess as sp
import sys
import tempfile

guard = Path(__file__).with_name("check-video.py").resolve()
video = "experiments/run002/media/Run002StreamWorker.h"
shared = "experiments/run002/media/N150VcsGateCore.h"
case = "tests/run002-tl18-video/playback.cpp"


def git(*args):
    return sp.check_output(["git", *args], cwd=root)


def write(name, text):
    path = root / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def commit():
    git("add", "-A")
    git("-c", "user.name=Test", "-c", "user.email=test@example.invalid",
        "-c", "commit.gpgSign=false", "commit", "-qm", "test")


def make_patch(name, contents):
    if contents is None:
        (root / name).unlink()
    else:
        write(name, contents)
    git("add", "--", name)
    patch = git("diff", "--cached", "--binary", "HEAD")
    git("restore", "--source=HEAD", "--staged", "--worktree", "--", name)
    return patch


def state():
    return (git("rev-parse", "HEAD"), git("write-tree"), git("diff", "--binary"),
            git("status", "--porcelain", "-uall"))


def expect(label, patch, reason=None):
    before = state()
    f.write_bytes(patch)
    result = sp.run([sys.executable, guard, base, f], cwd=root, capture_output=True)
    if state() != before:
        raise RuntimeError("checkout changed in " + label)
    if ((result.returncode == 0) != (reason is None)
            or (reason and reason not in result.stderr)):
        raise RuntimeError((label, result.stdout, result.stderr))
    print("PASS", label)


with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp) / "repo"
    f = Path(tmp) / "VIDEO.patch"
    root.mkdir()
    git("init", "--quiet", "--object-format=sha1")
    write(video, "video\n")
    write(shared, "shared\n")
    commit()
    base = git("rev-parse", "HEAD").decode().strip()
    change = make_patch(video, "video changed\n")
    add = make_patch(case, "test\n")
    outside = make_patch(shared, "kernel change\n")
    delete = make_patch(video, None)
    expect("video + new test", change + add)
    expect("shared file in mixed patch", change + outside, b"Outside VIDEO")
    expect("deletion", delete, b"Outside VIDEO")
    expect("empty", b"", b"Git check failed")
    write(video, "pending\n")
    expect("uncommitted edit", change, b"Local overlap")
    git("restore", video)
    write(case, "pending test\n")
    expect("untracked file", add, b"Local overlap")
    (root / case).unlink()
    write(shared, "new platform version\n")
    commit()
    expect("independent changes", change + add)
    write(video, "concurrent edit\n")
    commit()
    expect("changed since base", change, b"Refresh patch")
