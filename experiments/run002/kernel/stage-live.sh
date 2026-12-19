#!/bin/bash
# SPDX-License-Identifier: MIT
# Apply only to the disposable source tree of the complete RUN002 Lab Live.
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
d=$(cd "$self/.." && pwd)
os=$(cd "${1:?pass staged disposable RenkuOS checkout}" && pwd)
dst="$os/src/add-ons/kernel/generic/n150_offscreen_review"
cfg="$os/build/jam/UserBuildConfig"
min="$os/build/jam/images/definitions/minimum"
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test -f "$cfg" && test -f "$dst/Jamfile"
! grep -q '^# RUN002 full live development image' "$cfg"
cp "$d/gl_probe.cpp" "$d/media/codec-capabilities.cpp" "$d/media/media-smoke.cpp" "$dst/"
python3 "$d/media/write-smoke-fixtures.py" "$dst/Run002SmokeFixtures.h"
cat "$self/live-tools.jam" >>"$dst/Jamfile"
app="$os/src/servers/app"
ff="$os/src/add-ons/media/plugins/ffmpeg"
for patch in quarter-turn pacing frame-metrics timer-phase; do
	git -C "$os" apply --check "$d/app_server/$patch.patch"
	git -C "$os" apply "$d/app_server/$patch.patch"
done
cp "$d/app_server/Run002StageTile.h" "$app/drawing/"
cp "$d/app_server/Run002FrameClock.h" "$app/"
for patch in cpu-transfer frame-publication vaapi-opt-in video-pump; do
	git -C "$os" apply --check "$d/media/$patch.patch"
	git -C "$os" apply "$d/media/$patch.patch"
done
cp "$d/media/Run002CpuFrame.h" "$d/media/Run002Vaapi.h" "$d/media/Run002VideoPump.h" "$ff/"
git -C "$os" apply --check "$d/media/present-window.patch"
git -C "$os" apply "$d/media/present-window.patch"
cp "$d/media/Run002PresentWindow.h" "$os/src/apps/mediaplayer/media_node_framework/video/"
sed -i 's/N150ProbeV5/N150LabLive/;s/N150RUN002ProbeV5/N150RUN002LabLive/' "$cfg"
cat >>"$cfg" <<'JAM'
# RUN002 full live development image
AddHaikuImageSystemPackages bzip2 mesa mesa_swpipe ffmpeg6 ;
JAM
sed -i '/^\s*n150-report$/a\	n150-gl-probe@mesa\n\tn150-codecs@ffmpeg\n\tn150-media-smoke@ffmpeg' "$min"
sed -i '/^\s*Installer$/c\	MediaPlayer' "$min"
sed -i '/^\s*launch_daemon$/a\	media_server\n\tmedia_addon_server' "$min"
sed -i 's/^SYSTEM_ADD_ONS_MEDIA = ;/SYSTEM_ADD_ONS_MEDIA = mixer.media_addon ;/;s/^SYSTEM_ADD_ONS_MEDIA_PLUGINS =  ;/SYSTEM_ADD_ONS_MEDIA_PLUGINS = [ FFilterByBuildFeatures ffmpeg@ffmpeg ] ;/' "$min"
# Keep actual test collection in the already installed UserBootscript.
python3 - "$os/data/config/boot/UserBootscript" "$self/live-capture.sh" <<'PY'
from pathlib import Path
import sys
a,b=map(Path,sys.argv[1:])
p=a.read_text()
needle="\t\t\t\tprintf 'capture=complete\\n' >>\"$report\""
assert p.count(needle) == 1
p=p.replace(needle,b.read_text().rstrip()+"\n"+needle)
p=p.replace('/bin/mv -f "$report" /boot/home/Desktop/RENKU-N150-RUN002.txt',
            '/bin/mv -f "$report" /boot/home/Desktop/RENKU-N150-RUN002.txt\n\t\t\t/bin/sync')
a.write_text(p)
PY
