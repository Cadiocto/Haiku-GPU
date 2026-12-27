#!/bin/bash
# SPDX-License-Identifier: MIT
# Apply only to a private copy. No RenkuOS checkout, target or network required.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd -P)
cd "$here/../../../.."
sha256sum --check "$here/INPUTS.sha256"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
media=experiments/run002/media
mkdir -p "$out/$media" "$out/tests"
cp "$media/Run002PresentWindow.h" "$out/$media/"
cp tests/run002_present_window.cpp "$out/tests/"
# Reuse the repository's BBuffer, queue and clock fixtures and the consumer
# methods already present in the added and unchanged lines of its patch.
python3 - "$out/tests/consumer.inc" <<'PY'
from pathlib import Path
import sys
tests=Path("tests/run002_video_consumer.cpp").read_text()
stubs=tests[:tests.index('#include "methods.inc"')]
patch=Path("experiments/run002/media/present-window.patch").read_text()
video=patch.split("/video/VideoConsumer.cpp\n@@",1)[1].split("\ndiff --git",1)[0]
methods=[]
for hunk in video.split("\n@@"):
    header,body=hunk.split("\n",1)
    result="\n".join(line[1:] for line in body.splitlines() if line.startswith((" ","+")))
    if header.endswith("@@ void"):
        result="void\n"+result
    # The DeleteBuffers hunk ends on the exit trace, before the final brace.
    if body.startswith(" VideoConsumer::DeleteBuffers()"):
        assert result.endswith('FUNCTION("VideoConsumer::DeleteBuffers - EXIT\\n");')
        result+="\n}"
    if "VideoConsumer::BufferReceived(" in header:
        result="void\n"+header.split("@@ ",1)[1]+"\n"+result
    for name in ("BufferReceived","DeleteBuffers","_QueueBuffer","_DropBuffer","_UnsetTargetBuffer"):
        signature="\nVideoConsumer::"+name+"("
        if signature in result:
            pos=result.index(signature)
            methods.append(result[result.rfind("\n",0,pos)+1:result.index("\n}",pos)+2])
assert len(methods)==5
Path(sys.argv[1]).write_text(stubs+"\n".join(methods)+"\n")
PY
cd "$out"
flags=(-std=c++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined
       -fno-sanitize-recover=all -fno-pie -no-pie)
for stage in original candidate; do
    if [[ $stage == candidate ]]; then
        patch --batch --forward -F0 -p1 < "$here/queue-horizon.patch"
    fi
    echo "$stage"
    "${CXX:-g++}" "${flags[@]}" tests/run002_present_window.cpp -o present
    ./present
    "${CXX:-g++}" "${flags[@]}" -Itests "$here/check.cpp" -o check
    ./check "$stage"
done
