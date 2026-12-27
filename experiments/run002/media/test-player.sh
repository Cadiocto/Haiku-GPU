#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the patched methods with host media clocks and buffers. Never boot.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd -P)
os=$(cd "${1:?pass pinned RenkuOS source}" && pwd -P)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
src=src/apps/mediaplayer/media_node_framework
mkdir -p "$src/video"
cp "$os/$src/NodeManager.cpp" "$src/"
cp "$os/$src/video/"{VideoConsumer.cpp,VideoConsumer.h,VideoProducer.cpp} "$src/video/"
(cd "$src" && sha256sum --check <<'PIN'
d40dabdff785b5fc4d464df6d10f99154cb633a6bf46847e4e6dc04d70fa0cc5  NodeManager.cpp
a2d3ed5f13b7704e716cbcbb3444a013b6f8444bcd387e028b77bc1634de6f66  video/VideoProducer.cpp
146d0df60176613686f7a376b612b15dd4491948cfb6e16f81056e88c6ca466a  video/VideoConsumer.cpp
fffbc10db6e7098d6c25dc58221179debeef3d91bdc7c66b3758c08d9bdc3ab4  video/VideoConsumer.h
PIN
)
git apply --whitespace=error-all "$here/present-window.patch"
python3 - "$src" >methods.inc <<'PY'
from pathlib import Path
import sys
src=Path(sys.argv[1])
for unit, methods in [
        ("NodeManager", ["FormatChanged", "_StartNodes"]),
        ("video/VideoProducer", ["SetBufferGroup"]),
        ("video/VideoConsumer", ["BufferReceived", "DeleteBuffers", "Disconnected",
            "FormatChanged", "HandleEvent", "_SetPerformanceTimeBase", "_QueueBuffer",
            "_DropBuffer", "_HandleBuffer", "_UnsetTargetBuffer"])]:
    path=src/(unit+".cpp")
    name=path.stem
    text=path.read_text()
    if name=="VideoConsumer":
        print(next(line for line in text.splitlines() if line.startswith("static const bigtime_t kMaxBufferLateness")))
    for method in methods:
        at=text.index("\n"+name+"::"+method+"(")
        print(text[text.rindex("\n",0,at)+1:text.index("\n}",at)+2])
PY
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -Wno-unused-parameter -O1 -g \
    -fsanitize=address,undefined -fno-sanitize-recover=all -fno-pie -no-pie \
    -I. "$here/../../../tests/run002_video_consumer.cpp" -o player
./player
bash "$here/test-surface-queue.sh" --player "$work/player"
