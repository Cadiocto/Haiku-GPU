#!/bin/bash
# SPDX-License-Identifier: MIT
# FFmpeg VA H.264 parameter packing. CPU pixel labels. No physical device.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd -P)
src=$here/../../experiments/run002
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
va=$(cd "${1:?pass staged libva headers}" && pwd -P)
if [[ ${2:-} == --host-ffmpeg7 ]]; then
	sdk=$(cd "${3:?pass host FFmpeg 7 development headers}" && pwd -P)
	libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2)
else
	private=$(cd "${2:?pass private FFmpeg 6 host build directory}" && pwd -P)
	sdk=$private/build
	libs=("$sdk"/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a
		"$private/libva.so.2" -Wl,-rpath,"$private")
	if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
		if [[ -f "$private/libdav1d.so" ]]; then
			libs+=("$private/libdav1d.so")
		else
			read -r -a extra <<<"$(pkg-config --libs dav1d)"
			libs+=("${extra[@]}")
		fi
	fi
fi
python3 -B - "$here" "$src" "$work" <<'PY'
from pathlib import Path
import sys
here, src, work = map(Path, sys.argv[1:])
# Reuse the VA display and surface lifetime checks from the 16-picture
# streams test, without its Media Kit emulation or stamped image reads.
text = (here.parent/'run002_va_streams.cpp').read_text()
a=text.index("struct Driver {")
(work/'driver.inc').write_text(text[a:text.index('\n};',a)+3])
sys.path[:0] = [str(here), str(src/'boot/media')]
import suite_live
import reference
clip = work/'n150-av-30.mkv'
clip.write_bytes(suite_live.av_clip(30))
reference.metadata(clip, 2, 4, av30=True)
PY
intel=()
if [[ -n ${N150_MFX_REFERENCE:-} ]]; then
	root=$(realpath -e "$N150_MFX_REFERENCE/media_driver/agnostic")
	hw=$root/gen12/hw/vdbox/mhw_vdbox_mfx_hwcmd_g12_X
	common=$root/common/hw/vdbox/mhw_vdbox_mfx
	[[ $(git hash-object "$hw.h") == e49945fe92b7cc449b59fc6ad68c2f35c7da12ba ]]
	[[ $(git hash-object "$hw.cpp") == 7c39bff3e25b469e17b5be45c0983486ac8ec7ff ]]
	[[ $(git hash-object "${common}_generic.h") == cc069c91f140f31cb22168376b64ee23d4a232b0 ]]
	[[ $(git hash-object "${common}_interface.h") == d6ad2f03f570734e283b3affe31d1910462c495a ]]
	# Only the memset wrapper is needed by these generated constructors.
	# Do not link the media-driver OS layer into the FFmpeg fixture.
	cat >"$work/mos_utilities.h" <<'HEADER'
#include <cstring>
#define MOS_ZeroMemory(p,n) std::memset((p),0,(n))
HEADER
	intel=(-DN150_AVC_MFX_REFERENCE -isystem "$(dirname "$hw")" "$hw.cpp")
fi
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fno-exceptions -fno-rtti \
	-fno-omit-frame-pointer -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all -no-pie \
	-isystem "$va" -isystem "$sdk" -I"$work" -I"$src/media" -I"$src/media/libva" \
	-I"$src/app_server" -I"$src/integration" "$here/dpb.cpp" "${intel[@]}" \
	"${libs[@]}" -lm -pthread -ldl -o "$work/dpb"
"$work/dpb" "$work/n150-av-30.mkv"
