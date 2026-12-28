#!/bin/bash
# SPDX-License-Identifier: MIT
# Pinned userland only. No driver, render module, playback worker or autorun.
set -euo pipefail
here=$(cd "$(dirname "$0")/../media" && pwd)
os=$(cd "${1:?pass staged disposable source}" && pwd)
plugin=src/add-ons/media/plugins/ffmpeg
player=src/apps/mediaplayer/media_node_framework
test ! -e "$os/$player/video/Run002PresentWindow.h"
git -C "$os" apply --check --whitespace=error-all "$here/present-window.patch"
bash "$here/stage-decoder.sh" "$os"
git -C "$os" apply --whitespace=error-all "$here/present-window.patch"
cp "$here/Run002PresentWindow.h" "$os/$player/video/"
(
 cd "$os"
 sha256sum "$player/"{NodeManager.cpp,NodeManager.h,PlaybackManager.cpp} \
  "$player/video/"{VideoConsumer.cpp,VideoConsumer.h,VideoProducer.cpp,Run002PresentWindow.h} \
  "$plugin/"{AVCodecDecoder.cpp,AVCodecDecoder.h,Run002*.h,gmmlib/LinearSurface.h}
)
echo 'TL17_LIVE_MEDIA=MediaPlayer+MediaKit+ffmpeg6 CPU path, no VCS provider'
