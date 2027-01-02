#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise staging and the symbol policy locally. No container or target ELF.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
root=$(cd "$(dirname "$0")/../../experiments/run002" && pwd -P)
check=$root/integration
os=$(cd "${1:?RenkuOS with stage-live-media.sh already applied}" && pwd -P)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
tests=$(cd "$(dirname "$0")" && pwd -P)
cd "$tmp"
bash "$check/build-direct.sh" --stage-only "$os" "$tmp/ok"
grep -Fxq 'DIRECT_STAGING=PASS NATIVE_COMPILE=NOT_RUN' ok/stage-only.txt
test ! -e ok/DIRECT.sha256
for unit in N150VaTransfer.h N150DirectWorker.h N150DirectGeometry.h N150WindowWorker.h NativeDirectWorker.cpp; do
    grep -Eq " src/apps/n150-va-direct/.+/$unit$" ok/DIRECT-SOURCES.sha256
done
(cd "$os" && sha256sum --quiet -c "$tmp/ok/original-sources.sha256")
for tree in src/apps/mediaplayer src/add-ons/media/plugins/ffmpeg src/kits/media; do
	mkdir -p "copy/$(dirname "$tree")"
	cp -R "$os/$tree" "copy/$tree"
done
python3 -B "$root/boot/media/stage-direct-video.py" copy >/dev/null
# Every private rate/gain source is pinned before any app file changes.
for unit in AudioResampler.cpp AudioResampler.h AudioVolumeConverter.cpp SampleBuffer.h AudioFormatConverter.cpp; do
    path=src/apps/mediaplayer/media_node_framework/audio/$unit
    cp "copy/$path" saved-unit
    printf '\n' >>"copy/$path"
    if python3 -B "$root/boot/media/stage-direct-app.py" copy >audio-reject.log 2>&1; then
        echo "accepted modified $unit" >&2
        exit 1
    fi
    grep -Fq "unexpected staged blob $path" audio-reject.log
    mv saved-unit "copy/$path"
done
echo HOST_AUDIO_PIN=PASS rejected=5
python3 -B "$root/boot/media/stage-direct-app.py" copy >/dev/null
python3 -B "$tests/check-playback.py" "$os" copy
python3 -B "$tests/check-player-routes.py" "$os" copy
python3 -B "$tests/check-reader-count.py" copy
python3 -B "$tests/check-playback-trace.py" copy
bash "$tests/check-audio-phase.sh" copy
python3 -B "$tests/check-av-session.py" copy
(cd copy && sha256sum --quiet -c "$tmp/ok/DIRECT-SOURCES.sha256")
# Exercise the exact staged geometry contract without needing a GPU.
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
    -fno-sanitize-recover=all -Icopy/src/apps/n150-va-direct/app_server \
    "$tests/direct-geometry.cpp" -o direct-geometry
./direct-geometry
reject() {
	if bash "$check/build-direct.sh" --stage-only "$1" "$2" >reject.log 2>&1; then
		echo "unexpected staging success: $1 $2" >&2
		exit 1
	fi
	test ! -e "$2/DIRECT.sha256"
}
reject copy "$tmp/reapply"
grep -q 'unexpected staged blob' reject.log
reject copy "$tmp/copy/nested"
test ! -e copy/nested
reject "$os" "$tmp/ok"
ln -s "$os/src/apps/mediaplayer/Jamfile" copy/src/apps/mediaplayer/bad-link
reject copy "$tmp/symlink"
test ! -e symlink/staging.log
(cd "$os" && sha256sum --quiet -c "$tmp/ok/original-sources.sha256")

# Mock the Media Kit registry, including a different user ffmpeg entry.
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -Icopy/src/kits/media \
    "$tests/private-plugin.cpp" -o private-plugin
./private-plugin
python3 -B "$tests/private-package.py"
grep -Eq ' src/apps/mediaplayer/N150PlayerCheck.h$' ok/DIRECT-SOURCES.sha256
grep -Eq ' src/apps/mediaplayer/N150PlayerWindow.h$' ok/DIRECT-SOURCES.sha256
grep -Eq ' src/apps/mediaplayer/N150DesktopRun.h$' ok/DIRECT-SOURCES.sha256
python3 -B "$tests/loader-checks.py" copy
if [[ -f $os/headers/os/media/MediaTrack.h ]] && command -v ffmpeg >/dev/null; then
    python3 -B "$tests/check-player-window.py" "$os" copy
fi
! grep -q 'resource file_types' copy/src/apps/mediaplayer/MediaPlayer.rdef || exit 1
grep -q 'N150Player Current Playlist' copy/src/apps/mediaplayer/MainApp.cpp
grep -q 'n150LoadRegisteredPlugin' copy/src/kits/media/PluginManager.cpp
# Check an actual exported claim and an otherwise identical non-exporting
# executable. Neither is a Haiku program and neither may pass full validation.
cat > owner.cpp <<'CPP'
#define N150_DIRECT_PRODUCER 1
#include "N150DirectSlot.h"
int main() { return 0; }
CPP
flags=(-Icopy/src/apps/mediaplayer/media_node_framework/video -std=c++17 -Wall -Wextra -Werror -O2)
"${CXX:-g++}" "${flags[@]}" -Wl,--export-dynamic-symbol=n150_player_claim_v2 owner.cpp -o ok/MediaPlayer
"${CXX:-g++}" "${flags[@]}" owner.cpp -o unexported
python3 -B - "$check/verify-direct.py" <<'PY'
from pathlib import Path
import runpy
import sys
v=runpy.run_path(sys.argv[1])
v['exports'](Path('ok/MediaPlayer'))
try:
    v['exports'](Path('unexported'))
except ValueError as e:
    if 'missing MediaPlayer dynamic export' not in str(e):
        raise
else:
    raise SystemExit('unexported claim accepted')
try:
    v['verify'](Path('ok'), Path('copy'))
except ValueError as e:
    if 'MediaPlayer' not in str(e):
        raise
else:
    raise SystemExit('Linux ELF accepted')
PY
echo 'DIRECT_NATIVE_STAGING=PASS IMMUTABLE=PASS ELF_POLICY=PASS HOST_ONLY=1 NATIVE_COMPILE=NOT_RUN'
