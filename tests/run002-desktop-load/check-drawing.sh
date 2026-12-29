#!/bin/bash
# SPDX-License-Identifier: MIT
# One argument runs the correctness suite. Add the previous FrameClient.cpp
# and an empty directory for a frame-by-frame alternating time comparison.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
desk="$here/../run002-tl18-desktop"
run=$(cd "$here/../../experiments/run002" && pwd)
app="$run/app_server"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
[[ $# == 1 || $# == 3 ]]
python3 -B "$desk/stage.py" "$1" "$work" >&2
# Instrument only the host lock fixture. Use upstream's real stock scroll
# when the frame request is refused, rather than a return-only stub.
python3 -B - "$work/drawing.inc" "$1/src/servers/app/drawing/DrawingEngine.cpp" <<'PY'
from pathlib import Path
import sys
fixture, source = map(Path, sys.argv[1:])
host = fixture.read_text()
draw = source.read_text()
start = draw.index('void\nDrawingEngine::_CopyRect(')
stock = draw[start:draw.index('\n}', start)+2]
for old, new in [
    ('lock.held=!lock.fail;', 'lock.held=!lock.fail; if (lock.held) startLock();'),
    ('~BAutolock() { lock.held=false;', '~BAutolock() { if (lock.held) endLock(); lock.held=false;'),
    ('int32,int32) const { ++stock; }', 'int32,int32) const;'),
]:
    if host.count(old) != 1:
        raise SystemExit('unexpected drawing fixture: '+old)
    host = host.replace(old, new)
fixture.write_text(host + '\n' + stock.replace('\n{', '\n{\n\t++stock;', 1) + '\n')
PY
sed -n '/^status_t transferRegions(/,/^}/p' "$run/kernel/NativeRenderService.cpp" >"$work/transfer.inc"
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -DPAIR_CLOCK -no-pie -I"$work" -I"$here/../run002-mock"
    -I"$here/../run002-tiled" -I"$desk" -I"$app" -I"$run/render" -I"$run")
if [[ ${SCROLL:-0} == 1 ]]; then flags+=(-DN150_OVERLAP_SCROLL=1 -DN150_SCROLL_CLOCK); fi
if [[ ${SCALAR:-0} == 1 ]]; then flags+=(-U__SSE2__); fi
if [[ -n ${SANITIZE:-} ]]; then flags+=(-fsanitize="$SANITIZE" -fno-sanitize-recover=all); fi
build() {
    cp "$1" "$work/N150FrameClient.cpp"
    "${CXX:-g++}" "${flags[@]}" "$here/drawing.cpp" "$here/service.cpp" \
        "$work/N150FrameClient.cpp" "$app"/{N150TiledRenderer,N150ScreenDamage}.cpp \
        -Wl,--wrap=open,--wrap=close,--wrap=ioctl -o "$work/model-$2"
}
build "$app/N150FrameClient.cpp" new
"$work/model-new"
if [[ $# == 3 ]]; then
    [[ -z ${SANITIZE:-} && ${SCALAR:-0} == 0 ]]
    mkdir -p "$3"
    test -z "$(ls -A "$3")"
    cp "$2" "$work/baseline.cpp"
    sha=56275664140a54a5d1d018e8d5ebf4c8bfc834fdf8bcbfba943b466f05ee5e7d
    if [[ ${SCROLL:-0} == 1 ]]; then
        sha=4997d8f3c0f78b53cd94bb0e328e0c237ff6d5ef8b54b68bec793ba4ef0534ab
    fi
    (cd "$work" && printf '%s  baseline.cpp\n' "$sha" | sha256sum --quiet -c -)
    (cd "$work" && sha256sum baseline.cpp N150FrameClient.cpp drawing.inc transfer.inc) >"$3/inputs.sha256"
    build "$work/baseline.cpp" old
    "$work/model-old"
    python3 -B "$here/drawing-report.py" "$work" "$3" | tee "$3/summary.json"
fi
