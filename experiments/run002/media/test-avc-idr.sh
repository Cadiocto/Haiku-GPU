#!/bin/bash
# SPDX-License-Identifier: MIT
# Private Linux capture of FFmpeg VA 1.22 VLD inputs. No GPU device or output.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd -P)
va=$(cd "${1:?pass staged libva 2.22 headers}" && pwd -P)
grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' "$va/va/va_version.h"
if [[ ${2:-} == --host-ffmpeg7 ]]; then
	sdk=$(cd "${3:?pass FFmpeg 7.1.6 headers}" && pwd -P)
	libs=(-l:libavformat.so.61 -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2)
else
	work=$(cd "${2:?pass private test-va-playback.sh build directory}" && pwd -P)
	sdk=$work/build
	libs=("$work"/build/{libavformat/libavformat,libavcodec/libavcodec,libavutil/libavutil}.a
		"$work/libva.so.2" -Wl,-rpath,"$work")
	# A private direct-player build links the AV1 CPU reference into
	# the same static libavcodec, including for HEVC and AVC captures.
	if grep -Fxq '#define CONFIG_LIBDAV1D_DECODER 1' "$sdk/config_components.h"; then
		if [[ -f "$work/libdav1d.so" ]]; then
			libs+=("$work/libdav1d.so")
		else
			dav_flags=$(pkg-config --libs dav1d)
			read -r -a dav_libs <<<"$dav_flags"
			libs+=("${dav_libs[@]}")
		fi
	fi
fi
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
flags=(-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti
	-isystem "$va" -isystem "$sdk" -I"$here" -I"$here/libva" -I"$here/../render"
	-O2 -fsanitize=undefined -fno-sanitize-recover=all)
link=()
if [[ ${RUN002_AVC_ASAN:-0} == 1 ]]; then
	flags+=(-fsanitize=address -fno-omit-frame-pointer)
	link+=(-no-pie)
fi
"${CXX:-g++}" "${flags[@]}" -fPIC -shared "$here/libva/renku_iHD.cpp" \
	-Wl,--wrap=ioctl -o renku_iHD_drv_video.so
tests="$here/../../../tests"
kernel=(-I"$tests/run002-mock" -I"$tests/run002-buffer-lab" -I"$tests/run002-tiled"
	-I"$here/.." -I"$here/../kernel" -DB_MODULE_INIT=1 -DB_MODULE_UNINIT=2 -DB_KEEP_LOADED=1)
"${CXX:-g++}" "${flags[@]}" "${kernel[@]}" -c "$here/../kernel/NativeRenderDriver.cpp" -o driver.o
"${CXX:-g++}" "${flags[@]}" "${kernel[@]}" -c "$here/../kernel/NativeVcsEngine.cpp" -o vcs.o
"${CXX:-g++}" "${flags[@]}" "${kernel[@]}" -c "$here/../kernel/NativeCache.cpp" -o cache.o
reference=()
if [[ -n ${N150_INTEL_MFX:-} ]]; then
	base="$N150_INTEL_MFX/mhw_vdbox_mfx_hwcmd_g12_X"
	[[ $(git hash-object "$base.h") == e49945fe92b7cc449b59fc6ad68c2f35c7da12ba ]]
	[[ $(git hash-object "$base.cpp") == 7c39bff3e25b469e17b5be45c0983486ac8ec7ff ]]
	cp "$base.h" "$base.cpp" .
	printf '#include <cstring>\n#define MOS_ZeroMemory(a,b) memset((a),0,(b))\n' >mos_utilities.h
	"${CXX:-g++}" "${flags[@]}" -c mhw_vdbox_mfx_hwcmd_g12_X.cpp -o intel.o
	reference+=(-DN150_INTEL_MFX -I.)
	link+=(intel.o)
fi
"${CXX:-g++}" "${flags[@]}" "${kernel[@]}" "${reference[@]}" -c "$tests/run002_vld_session.cpp" -o session.o
"${CXX:-g++}" "${flags[@]}" "${reference[@]}" "${link[@]}" \
	"$tests/run002_avc_idr.cpp" session.o driver.o vcs.o cache.o \
	-Wl,--export-dynamic-symbol=__wrap_ioctl ./renku_iHD_drv_video.so \
	"${libs[@]}" -lm -pthread -ldl -o idr
ffmpeg -version | sed -n 1p
python3 -B "$tests/run002-vcs-owner/sequence.py"
# Decode the exact Annex B SPS/PPS + IDR used by the standalone client.
# Validate the independent reference before asking the fixture to tile it.
python3 - "$here/N150AvcIdrProbe.h" <<'PYTHON'
import hashlib, pathlib, re, sys
header=pathlib.Path(sys.argv[1]).read_text()
nal=bytes(int(v,16) for v in re.findall(r'0x[0-9a-f]{2}',header.split('nal[]={',1)[1].split('};',1)[0]))
stream=bytes.fromhex('000000016764000aacd9425ec044000003000400000300f03c4896580000000168ebe0432c8b00000001')+nal
if hashlib.sha256(stream).hexdigest()!='1eb11f4bdcb00c47174d2177fb92c14cdb22e5b85a2c2e0509acd866467f96a8':
    raise ValueError('IDR sample changed')
pathlib.Path('probe.h264').write_bytes(stream)
PYTHON
ffmpeg -nostdin -loglevel error -threads 1 -filter_threads 1 -f h264 -i probe.h264 \
	-frames:v 1 -threads 1 -pix_fmt nv12 -f rawvideo probe.nv12
echo 'ca5299a3ae18656889e844ad8e10baa6be7d34f20924647ffd12ed3ce62cc99b  probe.nv12' | sha256sum -c -
"${CXX:-g++}" "${flags[@]}" -no-pie "$here/n150-vcs-idr.cpp" -o probe
# Never contact a device on this host. The opt-in argument is absent.
rc=0
./probe || rc=$?
[[ $rc == 64 ]]
for row in '128x80 1 1 2' '128x80 2 0 0' '128x80 3 1 2' '272x112 4 1 2' '1920x1088 8 1 2' '3840x2160 16 1 2'; do
	read -r geometry slices cabac bf <<< "$row"
	ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
		-i "testsrc2=size=$geometry:rate=30" -frames:v 4 -c:v libx264 -profile:v high \
		-x264-params "slices=$slices:cabac=$cabac:bframes=$bf" -threads 1 -pix_fmt yuv420p \
		-fflags +bitexact clip.mkv
	sha256sum clip.mkv
	ffmpeg -nostdin -loglevel error -y -threads 1 -filter_threads 1 -i clip.mkv \
		-frames:v 1 -threads 1 -pix_fmt nv12 -f rawvideo cpu.nv12
	./idr clip.mkv "$slices"
done
# Same DSO and pinned inputs as IDR. The host model opts into the
# one-reference IP subset. No playback capability is enabled.
owner=(-I"$tests/run002-vcs-owner" -I"$here/../boot" -I"$here/../owner" -DN150_DESKTOP_SESSION)
"${CXX:-g++}" "${flags[@]}" "${kernel[@]}" "${owner[@]}" -DN150_VCS_IP_TEST \
	-c "$tests/run002-vcs-owner/main.cpp" -o ip-model.o
"${CXX:-g++}" "${flags[@]}" "${kernel[@]}" "${owner[@]}" -c "$here/../kernel/NativeVtdImage.cpp" -o ip-vtd.o
"${CXX:-g++}" "${flags[@]}" "${kernel[@]}" "${owner[@]}" -c "$here/../kernel/NativeVcsEngine.cpp" -o ip-vcs.o
"${CXX:-g++}" "${flags[@]}" "${reference[@]}" "${link[@]}" \
	-I"$here/../kernel" -I"$here/.." "$tests/run002_avc_ip.cpp" ip-model.o ip-vtd.o ip-vcs.o cache.o \
	-Wl,--export-dynamic-symbol=__wrap_ioctl ./renku_iHD_drv_video.so \
	"${libs[@]}" -lm -pthread -ldl -o ip
# keyint 19 exercises both frame_num 15 -> 0 and a second IDR.
for row in '128x80 1 1 0' '128x80 2 0 0' '272x112 4 1 0' '1920x1088 8 1 0' \
	'128x80 1 1 2' '128x80 2 0 2' '128x512 32 1 2' '1920x1088 8 1 2'; do
	read -r geometry slices cabac weight <<< "$row"
	source="testsrc2=size=$geometry:rate=30"
	if [[ $weight == 2 ]]; then source+=",fade=in:n=21"; fi
	ffmpeg -nostdin -loglevel error -y -filter_threads 1 -f lavfi \
		-i "$source" -frames:v 22 -c:v libx264 -profile:v high \
		-x264-params "ref=1:weightp=$weight:bframes=0:slices=$slices:cabac=$cabac:keyint=19:scenecut=0" \
		-threads 1 -pix_fmt yuv420p -fflags +bitexact ip.mkv
	ffmpeg -nostdin -loglevel error -y -threads 1 -filter_threads 1 -i ip.mkv \
		-threads 1 -pix_fmt nv12 -f rawvideo ip.nv12
	sha256sum ip.mkv ip.nv12
	./ip ip.mkv
done
