#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Opt-in post-stage for disposable trees prepared by stage-live-media.sh."""
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys


WORKER = (
    "integration/NativeDirectWorker.cpp",
    "app_server/N150DirectWorker.h", "app_server/N150DirectDisplay.h",
    "app_server/N150DirectGeometry.h",
    "app_server/N150DirectSlot.h", "app_server/N150DirectProtocol.h",
    "app_server/N150VideoImport.h", "app_server/N150VideoSession.h",
    "app_server/N150VaTransfer.h", "app_server/N150WindowWorker.h",
    "research/tl17-window/present/AvPlaneUpload.h",
    "research/tl17-window/present/DesktopVideo.h",
    "rcs/IrisClientApi.h", "rcs/RcsGlExchange.h",
    "media/Run002StreamWorker.h", "media/Run002StreamWire.h",
    "media/Run002VaDecoder.h", "media/Run002VaProfile.h", "media/Run002VaPlayback.h",
    "media/Run002PlaneProtocol.h", "media/Run002VideoConvert.h", "media/Run002YuvDisplay.h",
    "media/Run002CpuFrame.h", "media/Run002CopySurface.h", "media/Run002SurfaceQueue.h",
    "media/Run002PresentWindow.h", "media/gmmlib/LinearSurface.h", "render/RenderMediaAbi.h",
)


def stage(os):
    source = Path(__file__).resolve().parents[2] / "app_server"
    plugin = os / "src/add-ons/media/plugins/ffmpeg"
    player = os / "src/apps/mediaplayer/media_node_framework/video"
    pinned = {
        plugin / "AVFormatReader.cpp": "f1847e7d3717199be967c2adb52696482677f33e93d52be74f9a8d5453c0ef71",
        os / "src/apps/mediaplayer/supplier/ProxyVideoSupplier.cpp": "818d351a79864bdb21ba3320374df8c3e45616641499fb576cd800099468fc35",
        os / "src/apps/mediaplayer/supplier/MediaTrackVideoSupplier.cpp": "45b816a6e431fc38330bbfff3b5805bf8e5e3f7d042d81953991f0127f656c3d",
        os / "src/apps/mediaplayer/Jamfile": "a7841fe26dd79e7f8977b76f6314841d245bfc5ed8e25e8804ea8d8d41c777ef",
        plugin / "AVCodecDecoder.cpp": "c8e536484e69424d21446b2e71624e997c9416354493c65f673185cd42c710da",
        plugin / "Run002StreamClient.h": "8f67ed355adbd5e044dcbe0477dd69628e87ae3f0c9cd8c94ee89cdd96becd1a",
        plugin / "Run002TimeWindow.h": "7caf270934a0442e6bc203ab89338222fc7941c12a864041424698d73cb02fe0",
        plugin / "Run002StreamWire.h": "a891b04e1c1657c20fa9cb154d5a3b6b84f390b3e5d0ecc79799dde3da80aa41",
        player / "VideoProducer.cpp": "ec9c8d9b01b5e3c8c36389d434826c1fc0612b255b97795c015f059b8655bf88",
    }
    worker = os / "src/apps/n150-va-direct"
    added = (plugin / "N150DirectProtocol.h", plugin / "N150DirectSlot.h",
             player / "N150DirectSlot.h")
    for path, digest in pinned.items():
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"unexpected staged blob {path}")
    for path in added:
        if path.exists() or path.is_symlink() or not (source / path.name).is_file():
            raise SystemExit(f"cannot stage {path}")
    if worker.exists() or worker.is_symlink() or worker.parent.is_symlink():
        raise SystemExit(f"cannot stage {worker}")
    for name in WORKER:
        if not (source.parent / name).is_file():
            raise SystemExit(f"missing worker source {name}")
    apply = ["git", "-C", str(os), "apply", "--unidiff-zero", "--whitespace=error-all", str(source / "direct-video.patch")]
    subprocess.run(apply + ["--check"], check=True)
    subprocess.run(apply, check=True)
    for path in added:
        shutil.copyfile(source / path.name, path)
    for name in WORKER:
        path = worker / name
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source.parent / name, path)
    for path in (*pinned, *added, *(worker / name for name in WORKER)):
        print(hashlib.sha256(path.read_bytes()).hexdigest(), path.relative_to(os))
    print("TL18_DIRECT=opt_in default=unchanged native_worker=staged_only")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: stage-direct-video.py STAGED_OS")
    stage(Path(sys.argv[1]).resolve(strict=True))
