#!/bin/bash
# SPDX-License-Identifier: MIT
# Disposable decode libraries and the Media Kit client. Never boot or register.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd -P)
os=$(cd "${1:?staged OS}" && pwd -P)
out=$(realpath -m "${2:?fresh media evidence}")
image=ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test -d "$os/generated.x86_64" && test ! -e "$os/src/libs/n150_va" && test ! -e "$out" || exit 1
mkdir "$out"
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
source_at() {
	local directory=$1 repo=$2 pin=$3
	git init -q "$scratch/$directory"
	git -C "$scratch/$directory" fetch --no-tags --depth=1 "https://github.com/$repo.git" "$pin"
	git -C "$scratch/$directory" checkout --detach -q FETCH_HEAD
	test "$(git -C "$scratch/$directory" rev-parse HEAD)" = "$pin"
	printf '%s=%s\n' "$repo" "$pin" | tee -a "$out/inputs.txt"
}
source_at va intel/libva 217da1c28336d6a7e9c0c4cb8f1c303968a675f1
source_at ff FFmpeg/FFmpeg a44ab44236a99ae26594fb3e14fe0c956210673d
source_at dav1d videolan/dav1d 42b2b24fb8819f1ed3643aa9cf2a62f03868e3aa
bash "$here/../media/libva/stage.sh" "$os" "$scratch/va"
# Use an archive of the exact source for the Linux packet/VA model first.
# The separate native build below receives the original unconfigured checkout.
ffmpeg -version >"$out/host-encoder.txt"
JOBS=4 bash "$here/../media/test-va-playback.sh" "$scratch/ff" "$os/src/libs/n150_va" "$os" \
	2>&1 | tee "$out/va-playback-host.log"
python3 -B "$here/check-streams.py" "$out/va-playback-host.log" --require-transport --require-conversion | tee "$out/va-streams.txt"
(cd "$out" && sha256sum va-streams.txt va-playback-host.log host-encoder.txt >STREAMS.sha256)
bash "$here/../media/ffmpeg-native/stage.sh" "$scratch/ff"

# Stage the Media Kit plugin against the system FFmpeg packages. Keep it
# separate from the private minimal VA build, which lacks the full plugin ABI.
plugin=src/add-ons/media/plugins/ffmpeg
test "$(git hash-object "$os/$plugin/Jamfile")" = 6d1e79902b80b6014f88d2aa77700d5047b10bfc
test "$(git hash-object "$os/$plugin/gfx_util.cpp")" = 07c7acb22eadd237c4eb96f397a836981d3c9adf
bash "$here/../media/stage-decoder.sh" "$os"
git -C "$os" diff --check -- "$plugin"
(cd "$os" && find "$plugin" -type f -print0 | sort -z | xargs -0 sha256sum) >"$out/DECODER-SOURCES.sha256"
tar -C "$os" -czf "$out/ffmpeg-plugin-source.tar.gz" "$plugin" License.md data/system/data/licenses

# Apply the same MediaPlayer changes as stage-live.sh, confined to this second
# tree. Keep the application sources and notices with the unstripped ELF.
player=src/apps/mediaplayer/media_node_framework
test ! -e "$os/$player/video/Run002PresentWindow.h"
git -C "$os" apply --whitespace=error-all --check "$here/../media/present-window.patch"
git -C "$os" apply --whitespace=error-all "$here/../media/present-window.patch"
cp "$here/../media/Run002PresentWindow.h" "$os/$player/video/"
git -C "$os" diff --check -- "$player"
(cd "$os" && sha256sum "$player/"{NodeManager.cpp,NodeManager.h,PlaybackManager.cpp} "$player/video/"{VideoConsumer.cpp,VideoConsumer.h,VideoProducer.cpp,Run002PresentWindow.h}) >"$out/PLAYER-SOURCES.sha256"
test -f "$os/data/system/data/licenses/Be Sample Code License"
tar -C "$os" -czf "$out/MediaPlayer-source.tar.gz" src/apps/mediaplayer License.md data/system/data/licenses
cp "$scratch/dav1d/COPYING" "$out/dav1d-COPYING"
cp "$scratch/va/COPYING" "$out/libva-COPYING"
cp "$scratch/ff/COPYING.LGPLv2.1" "$out/FFmpeg-COPYING.LGPLv2.1"
mkdir -p "$scratch/worker/"{integration,media/gmmlib,render}
cp "$here/../media/libva/"{renku_iHD.cpp,Run002VldTiles.h} "$here/../render/RenderMediaVld.h" "$scratch/worker/"
cp "$here/NativeVaWorker.cpp" "$scratch/worker/integration/"
cp "$here/../media/"*.h "$scratch/worker/media/"
cp "$here/../media/gmmlib/LinearSurface.h" "$scratch/worker/media/gmmlib/"
cp "$here/../render/RenderMediaAbi.h" "$scratch/worker/render/"
cp "$here/../media/ffmpeg-native/"{build-objects.sh,build-dav1d.sh} "$scratch/worker/"
docker run --rm -i -v "$os:/src" -v "$scratch/ff:/ff:ro" -v "$scratch/dav1d:/dav1d:ro" -v "$scratch/worker:/worker:ro" \
	-v "$out:/result" -e HOME=/tmp -e TERM=dumb -w /src/generated.x86_64 \
	"$image" bash -euo pipefail -s <<'BUILD' 2>&1 | tee "$out/container.log"
git config --global --add safe.directory /src
git config --global --add safe.directory /ff
git config --global --add safe.directory /dav1d
if ! command -v pkg-config; then
	apt-get update -qq
	DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends pkg-config
fi
pkg-config --version
jam -q -j4 libva.so.2 n150-va-core-smoke MediaPlayer ffmpeg haiku_devel.hpkg
base=/src/generated.x86_64/objects/haiku/x86_64
mapfile -t player < <(find "$base/release" -type f -name MediaPlayer)
test "${#player[@]}" -eq 1
cp "${player[0]}" /result/MediaPlayer
cp "$base/release/add-ons/media/plugins/ffmpeg/ffmpeg" /result/ffmpeg-plugin
mkdir /tmp/current-sdk
package extract -C /tmp/current-sdk "$base/packaging/packages/haiku_devel.hpkg"
export N150_DEVELOP=/tmp/current-sdk/develop
test -f "$N150_DEVELOP/lib/start_dyn.o"
native=$base/release/libs/n150_va
prefix=/tools/cross-tools-x86_64/bin/x86_64-unknown-haiku-
cp -L "$native"/{libva.so.2,n150-va-core-smoke} /result/
exit_log() {
	rc=$?
	if [[ -f /tmp/lib/build/ffbuild/config.log ]]; then
		cp /tmp/lib/build/ffbuild/config.log /result/config.log
		if ((rc)); then tail -100 /result/config.log; fi
	fi
	exit "$rc"
}
trap exit_log EXIT
bash /worker/build-objects.sh /ff /src "${prefix}gcc" /tmp/lib --link /dav1d
cd /tmp/lib/build
cp config.h config_components.h /result/
# Hand off headers from this exact private FFmpeg build for the isolated
# window worker. No system SDK, plugin or Live path uses this archive.
make -s INCDIR=/tmp/direct-sdk install-libavcodec-headers install-libavutil-headers
test -s /tmp/direct-sdk/libavutil/avconfig.h
tar -czf /result/direct-ffmpeg-headers.tar.gz -C /tmp/direct-sdk libavcodec libavutil
(cd /result && sha256sum direct-ffmpeg-headers.tar.gz >DIRECT-HEADERS.sha256)
for v in avutil avcodec; do
	cp -L "lib$v/lib$v.so" "/result/lib$v.so"
done
"${prefix}g++" -std=c++17 -fno-exceptions -fno-rtti -O2 -fPIC -shared \
	-B"$N150_DEVELOP/lib/" -L"$base/release/system/libroot" \
	-I"$N150_DEVELOP"/headers{,/glibc,/posix,/os,/os/kernel,/os/support} \
	-I. -I/ff -I/src/src/libs/n150_va /worker/integration/NativeVaWorker.cpp \
	-Wl,--no-undefined -Wl,-rpath-link,"$native" -L"$native" -Llibavcodec -Llibavutil \
	-lavcodec -lavutil -l:libva.so.2 -o /result/n150-va-worker.so
"${prefix}g++" -std=c++17 -fno-exceptions -fno-rtti -O2 -fPIC -shared \
	-B"$N150_DEVELOP/lib/" -L"$base/release/system/libroot" \
	-I"$N150_DEVELOP"/headers{,/glibc,/posix,/os,/os/kernel,/os/support} \
	-I/src/src/libs/n150_va /worker/renku_iHD.cpp -Wl,--no-undefined \
	-o /result/renku_iHD_drv_video.so
BUILD
(cd "$os" && sha256sum --quiet -c "$out/PLAYER-SOURCES.sha256" "$out/DECODER-SOURCES.sha256")
python3 -B "$here/verify-media.py" "$out" --player --vld --decoder --hcp --cpu-fallback | tee "$out/verify.txt"
(cd "$out" && sha256sum libva.so.2 n150-va-core-smoke libavutil.so libavcodec.so n150-va-worker.so renku_iHD_drv_video.so >MEDIA.sha256)
(cd "$out" && sha256sum MediaPlayer MediaPlayer-source.tar.gz PLAYER-SOURCES.sha256 >PLAYER.sha256)
(cd "$out" && sha256sum ffmpeg-plugin ffmpeg-plugin-source.tar.gz DECODER-SOURCES.sha256 >DECODER.sha256)
