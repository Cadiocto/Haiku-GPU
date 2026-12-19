#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
os=$(cd "${1:?pass pinned RenkuOS source checkout}" && pwd)
rev=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
p=src/add-ons/media/plugins/ffmpeg
mkdir -p "$t/$p"
for f in AVCodecDecoder.cpp AVCodecDecoder.h; do
	git -C "$os" show "$rev:$p/$f" >"$t/$p/$f"
done
(cd "$t"; git apply "$here/cpu-transfer.patch"; git apply "$here/frame-publication.patch")
python3 - "$t" "$p" <<'PY'
from pathlib import Path
import sys
tmp=Path(sys.argv[1])
source=(tmp / sys.argv[2] / "AVCodecDecoder.cpp").read_text()
with (tmp / "decoder-methods.inc").open("w") as out:
    for name in ("_FlushOneVideoFrameFromDecoderBuffer", "_DeinterlaceAndColorConvertVideoFrame"):
        start=source.index("status_t\nAVCodecDecoder::"+name+"()\n{")
        end=source.index("\n}",start)+2
        print(source[start:end],file=out)
PY
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
	-fno-sanitize-recover=all -I"$t" "$here/../../../tests/run002_media_publication.cpp" -o "$t/test"
"$t/test"
