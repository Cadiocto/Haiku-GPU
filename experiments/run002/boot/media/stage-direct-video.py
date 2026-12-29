#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Opt-in post-stage for disposable trees prepared by stage-live-media.sh."""
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys


def stage(os):
    source = Path(__file__).resolve().parents[2] / "app_server"
    plugin = os / "src/add-ons/media/plugins/ffmpeg"
    player = os / "src/apps/mediaplayer/media_node_framework/video"
    pinned = {
        plugin / "AVFormatReader.cpp": "6813e31f7b8358d054e240c8b6f35db19f5ac2739fb959ed77e9666683ff9a90",
        os / "src/apps/mediaplayer/supplier/ProxyVideoSupplier.cpp": "818d351a79864bdb21ba3320374df8c3e45616641499fb576cd800099468fc35",
        os / "src/apps/mediaplayer/supplier/MediaTrackVideoSupplier.cpp": "45b816a6e431fc38330bbfff3b5805bf8e5e3f7d042d81953991f0127f656c3d",
        os / "src/apps/mediaplayer/Jamfile": "a7841fe26dd79e7f8977b76f6314841d245bfc5ed8e25e8804ea8d8d41c777ef",
        plugin / "AVCodecDecoder.cpp": "c8e536484e69424d21446b2e71624e997c9416354493c65f673185cd42c710da",
        plugin / "Run002StreamClient.h": "6f7937df5dd5e797334df238903d7a00db6c6b5b7930d55886873b3f22c6921d",
        plugin / "Run002TimeWindow.h": "7caf270934a0442e6bc203ab89338222fc7941c12a864041424698d73cb02fe0",
        plugin / "Run002StreamWire.h": "cb745c56bffa453e5c893bd82b2242d94f206795a255384d84c1514d5aa76396",
        player / "VideoProducer.cpp": "ec9c8d9b01b5e3c8c36389d434826c1fc0612b255b97795c015f059b8655bf88",
    }
    added = (plugin / "N150DirectProtocol.h", plugin / "N150DirectSlot.h",
             player / "N150DirectSlot.h")
    for path, digest in pinned.items():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"unexpected staged blob {path}")
    for path in added:
        if path.exists() or path.is_symlink() or not (source / path.name).is_file():
            raise SystemExit(f"cannot stage {path}")
    apply = ["git", "-C", str(os), "apply", "--unidiff-zero", "--whitespace=error-all", str(source / "direct-video.patch")]
    subprocess.run(apply + ["--check"], check=True)
    subprocess.run(apply, check=True)
    for path in added:
        shutil.copyfile(source / path.name, path)
    for path in (*pinned, *added):
        print(hashlib.sha256(path.read_bytes()).hexdigest(), path.relative_to(os))
    print("TL18_DIRECT=opt_in default=unchanged native_worker=not_installed")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: stage-direct-video.py STAGED_OS")
    stage(Path(sys.argv[1]).resolve(strict=True))
