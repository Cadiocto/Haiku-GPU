#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay a TL17 joined component archive with the matching checkout, without target execution."""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile

import verify

HERE = Path(__file__).resolve().parent
require = verify.require


def manifest(path):
    entries = {}
    for line in path.read_text().splitlines():
        digest, sep, name = line.partition("  ")
        p = Path(name)
        require(sep and re.fullmatch("[0-9a-f]{64}", digest) and name not in entries
                and not p.is_absolute() and ".." not in p.parts and name == str(p), line)
        entries[name] = digest
    require(entries, f"empty manifest {path}")
    return entries


def check(directory, filename):
    records = manifest(directory / filename)
    for name, digest in records.items():
        p = directory / name
        require(p.is_file() and not p.is_symlink() and sha256(p.read_bytes()).hexdigest() == digest, name)
    return records


def media(folder, tmp):
    for group in ("MEDIA", "DECODER", "PLAYER", "STREAMS"):
        check(folder, group + ".sha256")
    for group, archive in (("DECODER", "ffmpeg-plugin"), ("PLAYER", "MediaPlayer")):
        records = manifest(folder / (group + "-SOURCES.sha256"))
        with tarfile.open(folder / (archive + "-source.tar.gz"), "r:gz") as src:
            members = src.getnames()
            for name, digest in records.items():
                require(members.count(name) == 1 and src.getmember(name).isfile(), name)
                require(sha256(src.extractfile(name).read()).hexdigest() == digest, name)
        print(f"{group} sources={len(records)}")
    isolated = tmp / "media"
    shutil.copytree(folder, isolated)
    for script, args, result in (
        ("verify-media.py", [isolated, "--player", "--vld", "--decoder"], "verify.txt"),
        ("check-streams.py", [isolated / "va-playback-host.log", "--require-transport",
                               "--require-conversion"], "va-streams.txt"),
    ):
        output = subprocess.check_output([sys.executable, "-B", HERE / script, *args])
        require(output == (folder / result).read_bytes(), result)


def review(root, build, tree, tmp):
    for digest in (build, tree):
        require(re.fullmatch("[0-9a-f]{40}", digest), "expected full commit and tree IDs")
    source = (root / "source.txt").read_text().splitlines()
    require(source[:2] == ["CANDIDATE=" + build, "TREE=" + tree] and len(source) == 4
            and re.fullmatch("RUN_ID=[1-9][0-9]*", source[2])
            and re.fullmatch("ATTEMPT=[1-9][0-9]*", source[3]), "source identity")
    comp = root / "native-components"
    status = (comp / "BUILD.txt").read_text().splitlines()
    for line in ("CANDIDATE_SHA=" + build, "NATIVE_COMPONENTS=PASS", "NATIVE_MEDIA_LINK=PASS",
                 "TARGET_PROGRAMS_EXECUTED=0", "IMAGE=EXCLUDED", "HARDWARE=UNTESTED", "EXIT_CODE=0"):
        key = line.partition("=")[0] + "="
        require([value for value in status if value.startswith(key)] == [line], key)
    check(comp, "HOST.sha256")
    outputs = check(comp, "OUTPUTS.sha256")
    targets = sorted(line[len("TARGET="):].removeprefix("<driver>") for line in status
                     if line.startswith("TARGET="))
    require(targets == sorted(Path(path).name for path in outputs), "Jam target mismatch")
    verify.inventory(comp, tmp)
    for name in ("OUTPUTS.sha256", verify.KERNEL + ".members", verify.DRAWING + ".members"):
        require((comp / name).read_bytes() == (tmp / name).read_bytes(), name)
    media(comp / "media", tmp)
    iris = root / "native-iris"
    require("iris-client" in check(iris, "IRIS.sha256"), "missing Iris client digest")
    require((iris / "inputs.txt").read_text().splitlines()[0] == "CANDIDATE=" + build, "Iris build")
    client = iris / "iris-client"
    elf = verify.run("readelf", "-W", "-h", "-d", "--dyn-syms", client)
    require(all(token in elf for token in ("X86-64", "ELF64", "[libroot.so]", "dlopen", "dlsym"))
            and not re.search(r"NEEDED.*\[lib(EGL|GL|c\.so)|GLIBC_", elf)
            and all(s in client.read_bytes() for s in (b"libEGL_n150.so.1\0", b"eglRenkuIrisCurrentDeviceV1\0")),
            "Iris dispatch ABI")
    print(f"PASS {source[2]} {source[3]} targets={len(outputs)} + Iris client, target execution=0")


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    cli.add_argument("extracted", type=Path)
    cli.add_argument("build")
    cli.add_argument("tree")
    args = cli.parse_args()
    with tempfile.TemporaryDirectory() as work:
        review(args.extracted.resolve(), args.build, args.tree, Path(work))
