#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run only against the reviewed source snapshot and its pinned inputs.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE TL18_PROFILE TL18_LATE_ROTATION N150_TILE_VA N150_MESA_TABLES N150_NATIVE_MESA
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(realpath "$1")
pin=$(realpath "$2")
native=$(realpath "$3")
iris=$(realpath "$4")
va=$(realpath "$5")
tables=$(realpath "$6")
w=$(mktemp -d)
trap 'rm -rf -- "$w"' EXIT
cd "$repo"
run=experiments/run002
echo 'TL18 LEAD154 HOST ONLY'
g++ --version | sed -n 1p
python3 --version
ffmpeg -version | sed -n 1p
python3 -B "$here/check-archives.py" "$repo" "$native" "$iris"
unzip -qq "$native" -d "$w/native"
unzip -qq "$iris" -d "$w/iris"
mkdir "$w/staged"
tar xzf "$w/native/native-direct/direct-source.tar.gz" -C "$w/staged"
bash "$here/check-stage.sh" "$repo" "$pin" "$w/native"
python3 -B "$here/check-bind.py" "$repo"
python3 -B "$here/check-return.py" "$repo"
python3 -B "$here/check-mixed.py" "$repo"
python3 -B "$here/check-iris-second.py" "$repo" "$w/iris"
python3 -B "$here/check-iris-panel.py" "$repo"
python3 -B "$here/check-tiles.py" "$repo" "$va" "$tables"
python3 -B "$here/check-profiles.py" "$repo"
python3 -B "$here/check-patch.py" "$repo" "$va" "$tables"
g++ -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all \
    -I"$run/kernel" -I"$run/render" tests/run002-vcs-owner/selection.cpp -o "$w/selection"
"$w/selection"
for t in sequence hevc-sequence vp9-sequence av1-sequence; do
    python3 -B "tests/run002-vcs-owner/$t.py"
done
python3 -B tests/run002-tl18-desktop/check-av-session.py "$w/staged"
python3 -B "$run/evidence/TL18-LEAD152/check-history.py" "$repo" "$w/iris"
python3 -B "$run/evidence/TL18-LEAD150/check-first-frame.py" "$repo" "$w/iris"
SANITIZE=undefined bash tests/run002-iris/check-file.sh
echo 'REPLAY_154=PASS LIMITS_REPRODUCED=1 NATIVE_EXECUTION=0 GPU=NOT_RUN'
