#!/bin/bash
# SPDX-License-Identifier: MIT
# Apply only to a disposable RenkuOS plugin tree. Accept a minimal export
# of the pinned decoder blobs for the host method test.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd -P)
os=$(cd "${1:?pass disposable pinned RenkuOS checkout}" && pwd -P)
src=src/add-ons/media/plugins/ffmpeg
dst="$os/$src"
test "$(git hash-object "$dst/AVCodecDecoder.cpp")" = ba255872c8687fc3ee80a1d6fe21dc180e4560fa
test "$(git hash-object "$dst/AVCodecDecoder.h")" = 9708f0d0fb0c43a0ad9485519829e8c97c6acaec
test "$(git hash-object "$dst/Utilities.h")" = 790f95ead346c7ccaf9d64f41135884d1e2fcba2
headers=(Run002CpuFrame.h Run002Vaapi.h Run002VideoPump.h Run002VideoConvert.h Run002YuvDisplay.h gmmlib/LinearSurface.h)
for h in "${headers[@]}"; do
	test -f "$here/$h" && test ! -e "$dst/$h" || exit 1
done
# Validate the complete chain in isolation before touching the caller's tree.
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/$src"
cp "$dst/"{AVCodecDecoder.cpp,AVCodecDecoder.h} "$work/$src/"
for patch in cpu-transfer frame-publication vaapi-opt-in video-pump yuv-conversion; do
	git -C "$work" apply --whitespace=error-all "$here/$patch.patch"
done
cp "$work/$src/"{AVCodecDecoder.cpp,AVCodecDecoder.h} "$dst/"
mkdir -p "$dst/gmmlib"
for h in "${headers[@]}"; do cp "$here/$h" "$dst/$h"; done
