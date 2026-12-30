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
	[[ $(git hash-object "$root/common/codec/hal/codechal_decode_avc.cpp") == 16d737dab37107b5f4f97cc207f5f607d0e7a37d ]]
	[[ $(git hash-object "$root/gen12/hw/vdbox/mhw_vdbox_mfx_g12_X.cpp") == 1a48c8581c067eef8713916a9c1fb491f40a8983 ]]
	ddi="$root/../linux/gen12/ddi"
	[[ $(git hash-object "$ddi/media_sku_wa_g12.cpp") == 1f6abf643d517a8cd8291e9e7d6de6fdeda0e995 ]]
	[[ $(git hash-object "$ddi/media_sysinfo_g12.cpp") == fc572144c6f2686374e20ed0f44234198ffd4e02 ]]
	[[ $(git hash-object "$root/common/codec/hal/codechal_decoder.cpp") == 11ce66fdca41a30f5c7de166666ec049874cc15f ]]
	# Compile Intel's ordered store allocator verbatim with the minimal
	# host-side record definitions in intel-stores.h.
	constants="$root/../../media_common/agnostic/common/codec/shared/codec_def_common_avc.h"
	[[ $(git hash-object "$constants") == 7f6e81b12bef4c670643c877b7106edfcef681db ]]
	grep -Eq '^#define CODEC_AVC_MAX_NUM_REF_FRAME[[:space:]]+16$' "$constants"
	python3 -B - "$root/common/codec/hal/codechal_decode_avc.cpp" "$work" "$ddi" <<'PY'
from pathlib import Path
import sys
src = Path(sys.argv[1]).read_text()
ddi = Path(sys.argv[3])
assert "RegisterDevice(0x46D4, &adlnGt1Info)" in (ddi/'media_sysinfo_g12.cpp').read_text()
wa=(ddi/'media_sku_wa_g12.cpp').read_text()
adln=wa.split("InitAdlnMediaWa(",1)[1].split('\n}',1)[0]
tgl=wa.split("InitTglMediaWa(",1)[1].split('\n}',1)[0]
assert "InitTglMediaWa(" in adln and "WaDummyReference" not in adln
assert "WaDummyReference, 1" in tgl
assert "MEDIA_IS_WA(m_waTable, WaDummyReference)" in src and "refIdxParams.bDummyReference = true;" in src
a=src.index('MOS_STATUS CodechalDecodeAvc::SetFrameStoreIds(')
b=src.index('\n}\n',a)+3
(Path(sys.argv[2])/'set-stores.inc').write_text(src[a:b])
PY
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
