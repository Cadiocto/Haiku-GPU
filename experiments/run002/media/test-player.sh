#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the patched methods with host media clocks and buffers. Never boot.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd -P)
os=$(cd "${1:?pass pinned RenkuOS source}" && pwd -P)
if [[ $# != 1 && ( $# != 2 || ${2:-} != --methods-only ) ]]; then
	echo "usage: $0 PINNED_OS [--methods-only]" >&2
	exit 2
fi
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
src=src/apps/mediaplayer/media_node_framework
mkdir -p "$src/video"
cp "$os/$src/"{NodeManager.cpp,NodeManager.h,PlaybackManager.cpp} "$src/"
cp "$os/$src/video/"{VideoConsumer.cpp,VideoConsumer.h,VideoProducer.cpp} "$src/video/"
(cd "$src" && sha256sum --check <<'PIN'
d40dabdff785b5fc4d464df6d10f99154cb633a6bf46847e4e6dc04d70fa0cc5  NodeManager.cpp
f379ac7ca8b4ae2754c2470d21b15a5115b7a75d72cf82b376a32ebdd69266fd  NodeManager.h
57437debbb72fdbb9e8cf07950c49559748af9d04bf9db9170cdf79cec3fb625  PlaybackManager.cpp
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
        ("NodeManager", ["FormatChanged", "_StartNodes", "RealTimeForTime", "TimeForRealTime"]),
        ("video/VideoProducer", ["SetBufferGroup"]),
        ("video/VideoConsumer", ["BufferReceived", "DeleteBuffers", "Connected", "Disconnected",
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
manager=(src/"NodeManager.cpp").read_text()
with open("nodes.inc","w") as out:
    for method in ("_SetUpAudioNodes", "_TearDownNodes"):
        at=manager.index("\nNodeManager::"+method+"(")
        print(manager[manager.rindex("\n",0,at)+1:manager.index("\n}",at)+2],file=out)
producer=(src/"video/VideoProducer.cpp").read_text()
at=producer.index("\nVideoProducer::_FrameGeneratorThread(")
Path("producer.inc").write_text(producer[producer.rindex("\n",0,at)+1:producer.index("\n}",at)+2]+"\n")
playback=(src/"PlaybackManager.cpp").read_text()
with open("playback.inc","w") as out:
    print(next(line for line in playback.splitlines() if line.startswith("#define SUPPORT_SPEED_CHANGES")),file=out)
    for method in ("FrameForTime", "TimeForFrame", "NextFrame", "_TimeForLastFrame"):
        at=playback.index("\nPlaybackManager::"+method+"(")
        print(playback[playback.rindex("\n",0,at)+1:playback.index("\n}\n\n",at)+2],file=out)
PY
worker_flags=()
if [[ -n ${RUN002_TEST_WORKER_DSO:-} ]]; then
	test -f "$RUN002_TEST_WORKER_DSO"
	worker_flags=(-DRUN002_PLAYER_TEST_DSO -ldl)
fi
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -Wno-unused-parameter -O1 -g \
    -fsanitize=address,undefined -fno-sanitize-recover=all -fno-pie -no-pie \
    -I. "$here/../../../tests/run002_video_consumer.cpp" "${worker_flags[@]}" -o player
if [[ -n ${RUN002_TEST_WORKER_DSO:-} ]]; then
	RUN002_EXPECT_FALLBACK=1 ./player
	printf 'int other_worker(void) { return 0; }\n' | "${CXX:-g++}" -shared -fPIC -x c++ - -o n150-va-worker.so
	RUN002_EXPECT_FALLBACK=1 ./player
	cp "$RUN002_TEST_WORKER_DSO" n150-va-worker.so
fi
./player
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O1 -g \
    -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all -fno-pie -no-pie \
    -I. "$here/../../../tests/run002_media_nodes.cpp" -o nodes
./nodes
if [[ ${2:-} != --methods-only ]]; then
	bash "$here/test-surface-queue.sh" --player "$work/player"
fi
