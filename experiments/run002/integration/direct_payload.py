#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Construct a separate manual Haiku package, with no global providers."""
from pathlib import Path
import argparse
import hashlib
import io
import re
import sys
import tarfile

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent/"boot"))
from anyboot_hpkg import Package, require, sha

PLAYER = "data/n150-direct/N150Player"
PLUGIN = "data/n150-direct/ffmpeg"
KIT = "data/n150-direct/lib/libmedia.so"
WORKER = "data/n150-va/n150-va-direct"
FILES = {PLAYER: "MediaPlayer", PLUGIN: "ffmpeg-plugin", KIT: "libmedia.so",
         WORKER: "n150-va-direct"}
HPKG = "renku_n150_direct-0.1.0-1-x86_64.hpkg"
LICENSE = "data/licenses/Renku N150 Direct"
INFO = b'''name renku_n150_direct
version 0.1.0-1
summary "Experimental N150 video player"
description "Manual application for RenkuOS with matching private VA and Mesa libraries"
vendor "RenkuOS"
packager "RenkuOS"
architecture x86_64
copyrights {
    "Haiku, Inc. and contributors"
    "Be Incorporated"
    "RenkuOS contributors"
}
licenses {
    "Renku N150 Direct"
}
provides {
    renku_n150_direct = 0.1.0
}
requires {
    haiku
    ffmpeg6
}
'''


def read(path):
    require(not path.is_symlink() and path.is_file() and 0 < path.stat().st_size <= 64 << 20,
            "missing or excessive input "+str(path))
    return path.read_bytes()


def manifest(data):
    items = {}
    for line in data.decode().splitlines():
        digest, name = line.split("  ", 1)
        require(re.fullmatch(r"[a-f0-9]{64}", digest) and name and name not in items
                and not name.startswith("/") and ".." not in name.split("/"), "manifest "+name)
        items[name] = digest
    return items


def check_sources(folder, baseline, worker=True, kit=True):
    checked = manifest(read(folder/"baseline.sha256"))
    expected = {
        "PLAYER.sha256": {"MediaPlayer", "MediaPlayer-source.tar.gz", "PLAYER-SOURCES.sha256"},
        "DECODER.sha256": {"ffmpeg-plugin", "ffmpeg-plugin-source.tar.gz", "DECODER-SOURCES.sha256"},
        "MEDIA.sha256": {"libva.so.2", "libavcodec.so", "libavutil.so", "n150-va-core-smoke",
                         "n150-va-worker.so", "renku_iHD_drv_video.so"},
    }
    if worker:
        expected["DIRECT-HEADERS.sha256"] = {"direct-ffmpeg-headers.tar.gz"}
    require(expected.keys() == checked.keys(), "wrong Direct baseline")
    for subject, digest in checked.items():
        data = read(baseline/subject)
        require(sha(data) == digest, "changed baseline "+subject)
        entries = manifest(data)
        require(entries.keys() == expected[subject], "wrong input inventory "+subject)
        for name, value in entries.items():
            require("/" not in name and sha(read(baseline/name)) == value,
                    "changed media object "+name)
    if worker:
        with tarfile.open(fileobj=io.BytesIO(read(baseline/"direct-ffmpeg-headers.tar.gz"))) as sdk:
            for name in ("libavcodec/avcodec.h", "libavutil/hwcontext_vaapi.h",
                         "libavutil/avconfig.h", "libavutil/ffversion.h"):
                require(sdk.getmember(name).isfile(), "missing Direct SDK "+name)
    targets = "TARGETS=MediaPlayer ffmpeg"
    if worker:
        targets += " n150-va-direct"
    if kit:
        targets += " libmedia.so"
    lines = read(folder/"inputs.txt").decode().splitlines()
    require(lines[3:9] == [targets, "IMAGE=EXCLUDED", "TARGET_PROGRAMS_EXECUTED=0",
            "VCS=UNTESTED", "GPU_IMPORT=UNTESTED", "WORKER=NOT_INSTALLED"], "Direct targets")
    pins = {}
    if worker:
        for line in (HERE.parent/"rcs/mesa.git").read_text().splitlines():
            if re.fullmatch(r"[a-f0-9]{40} include/(?:GL|KHR|EGL)/.+", line):
                digest, name = line.split()
                pins[name] = digest
    require(lines[9:] == [d+" "+name for name, d in pins.items()], "Direct Khronos headers")
    sources = manifest(read(folder/"DIRECT-SOURCES.sha256"))
    required = {"src/apps/mediaplayer/MainApp.cpp", "src/add-ons/media/plugins/ffmpeg/AVCodecDecoder.cpp"}
    if worker:
        required |= {"src/apps/n150-va-direct/"+source for source in
                     ("integration/NativeDirectWorker.cpp", "app_server/N150VaTransfer.h",
                      "app_server/N150WindowWorker.h", "rcs/IrisClientApi.h")}
    if kit:
        required |= {"src/kits/media/"+source for source in ("PluginManager.cpp", "N150PrivatePlugin.h")}
    require(required <= sources.keys(), "missing Direct sources")
    with tarfile.open(fileobj=io.BytesIO(read(folder/"direct-source.tar.gz"))) as archive:
        seen = set()
        for item in archive:
            if item.isdir():
                continue
            name = item.name
            require(item.isfile() and name not in seen and item.size < 8 << 20,
                    "wrong archive member "+name)
            seen.add(name)
            content = archive.extractfile(item).read()
            if name in pins:
                blob = b"blob "+str(len(content)).encode()+b"\0"+content
                require(hashlib.sha1(blob).hexdigest() == pins[name], "wrong Khronos header "+name)
            elif name == "License.md" or name.startswith("data/system/data/licenses/"):
                continue
            else:
                require(name in sources and sha(content) == sources[name], "wrong source "+name)
        require((sources.keys() | pins.keys() | {"License.md"}) <= seen, "incomplete Direct archive")
        notice = archive.extractfile("License.md").read()
    require(sha(notice)=="8dd7908c3fcf600b4d378d5f425eebe45663e0d0d8df1004e1317d4580ce7f10",
            "wrong pinned RenkuOS license")
    print("DIRECT_SOURCES=PASS FILES=%d KHRONOS=%d" % (len(sources), len(pins)))
    return notice


def payload(folder, baseline):
    notice = check_sources(folder, baseline)
    result = {name: read(folder/source) for name, source in FILES.items()}
    result[".PackageInfo"] = INFO
    result[LICENSE] = notice+b"\n"+read(HERE.parent/"media/MediaPlayer-NOTICES.txt")
    return result


def stage(contents, dest):
    dest.mkdir()
    for name, data in contents.items():
        path = dest/name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        path.chmod(0o755 if name in FILES else 0o644)


def verify_members(contents, package):
    expected_dirs = {str(parent) for name in contents for parent in Path(name).parents
                     if str(parent) != "."}
    require(package.entries.keys() == contents.keys() | expected_dirs, "wrong package paths")
    for name, entry in package.entries.items():
        kind = entry.get(1, 0)
        if name in expected_dirs:
            require(kind == 1, "unexpected link or file "+name)
        else:
            require(kind == 0 and entry.get(2, 0o644) == (0o755 if name in FILES else 0o644)
                    and package.file(name) == contents[name], "wrong Direct payload "+name)


def verify(contents, raw):
    verify_members(contents, Package(raw))
    print("DIRECT_PACKAGE=PASS SHA256="+sha(raw)+" SYSTEM_PROVIDERS=0 INSTALLED=0")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("folder", type=Path)
    cli.add_argument("baseline", type=Path)
    cli.add_argument("--stage", type=Path)
    args = cli.parse_args()
    members = payload(args.folder, args.baseline)
    if args.stage:
        stage(members, args.stage)
    else:
        verify(members, read(args.folder/HPKG))
