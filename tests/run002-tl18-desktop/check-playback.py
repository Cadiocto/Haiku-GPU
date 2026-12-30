#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile pinned player methods before and after the private overlay."""
from pathlib import Path
import os
import shlex
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
MEDIA = HERE.parents[1] / "experiments/run002/media"


def methods(root):
    app = root / "src/apps/mediaplayer"
    base = app / "media_node_framework"

    def part(path, first, last):
        value = path.read_text()
        start = value.index(first)
        return value[start:value.index(last, start + len(first))]

    return {
        "start": part(base/"NodeManager.cpp", "status_t\nNodeManager::_StartNodes()",
                      "void\nNodeManager::_StopNodes()"),
        "audio": part(base/"audio/AudioProducer.cpp", "if (RunState() != B_STARTED) {\n"
                      "\t\t\t\tfFramesSent = 0;", '\n\t\t\tTRACE("AudioProducer::HandleEvent(B_START) done'),
        "supplier": part(app/"supplier/MediaTrackAudioSupplier.cpp",
                         "bigtime_t\nMediaTrackAudioSupplier::InitialLatency()", "status_t\nMediaTrackAudioSupplier::Read"),
        "interval": part(app/"supplier/ProxyAudioSupplier.cpp", "struct PlayingInterval {",
                         "ProxyAudioSupplier::ProxyAudioSupplier("),
        "frames": part(app/"supplier/ProxyAudioSupplier.cpp",
                       "status_t\nProxyAudioSupplier::GetFrames(", "void\nProxyAudioSupplier::SetFormat"),
        "round": part(app/"supplier/ProxyAudioSupplier.cpp",
                      "int64\nProxyAudioSupplier::_AudioFrameForTime(", "int64\nProxyAudioSupplier::_VideoFrameForTime("),
        "open": part(app/"Controller.cpp", "if (InitCheck() != B_OK) {\n\t\t",
                     "\n}\n\n\nvoid\nController::PlayerActivated"),
    }


def main():
    before, after = map(Path, sys.argv[1:])
    with tempfile.TemporaryDirectory() as work:
        for index, tree in enumerate((before, after)):
            source = (HERE / "playback.cpp.in").read_text()
            for name, body in methods(tree).items():
                token = f"// @{name}@"
                assert source.count(token) == 1
                source = source.replace(token, body)
            unit = Path(work)/"playback.cpp"
            unit.write_text(source)
            binary = Path(work)/"playback"
            subprocess.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall",
                            "-Wextra", "-Werror", "-Wno-empty-body", "-I", MEDIA,
                            f"-DPRIVATE={index}", *shlex.split(os.environ.get("PLAYBACK_FLAGS", "")),
                            unit, "-o", binary], check=True)
            subprocess.run([binary], check=True)


if __name__ == "__main__":
    main()
