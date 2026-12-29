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
headers=(Run002TimeWindow.h Run002StreamWire.h Run002StreamClient.h Run002CpuFrame.h Run002Vaapi.h Run002VideoPump.h Run002VideoConvert.h Run002YuvDisplay.h gmmlib/LinearSurface.h)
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
# A zero-context patch is accepted only on both exact staged blobs.
test "$(git hash-object "$work/$src/AVCodecDecoder.h")" = 0c27c51905c3eea6cf4ffa62a465080a4b1957f6
test "$(git hash-object "$work/$src/AVCodecDecoder.cpp")" = 48566435e3caa3b3e55a9123ac77b7beefb4ee2e
git -C "$work" apply --whitespace=error-all --unidiff-zero "$here/stream-decoder.patch"
# Host fixtures can omit the reader. A full checkout must match the pinned
# RenkuOS reader before applying its exact zero-context timing adapter.
if [[ -f "$dst/AVFormatReader.cpp" ]]; then
	test "$(git hash-object "$dst/AVFormatReader.cpp")" = b2091b2fae934d3953d9771f1daacbb181608f12
	cp "$dst/AVFormatReader.cpp" "$work/$src/"
	git -C "$work" apply --whitespace=error-all --unidiff-zero "$here/reader-time.patch"
fi
# The host method fixture has only decoder sources. Native Haiku puts
# socketpair and send in libnetwork, used for a local AF_UNIX pair only.
if [[ -f "$dst/Jamfile" ]]; then
	test "$(git hash-object "$dst/Jamfile")" = 6d1e79902b80b6014f88d2aa77700d5047b10bfc
	sed -i '/^[[:space:]]*media$/a\	\t\tnetwork' "$dst/Jamfile"
	grep -Eq '^[[:space:]]*network$' "$dst/Jamfile"
fi
cp "$work/$src/"{AVCodecDecoder.cpp,AVCodecDecoder.h} "$dst/"
if [[ -f "$work/$src/AVFormatReader.cpp" ]]; then
	cp "$work/$src/AVFormatReader.cpp" "$dst/"
fi
mkdir -p "$dst/gmmlib"
for h in "${headers[@]}"; do cp "$here/$h" "$dst/$h"; done
