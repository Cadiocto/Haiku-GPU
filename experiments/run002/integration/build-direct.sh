#!/bin/bash
# SPDX-License-Identifier: MIT
# Run only after build-media.sh. Manual package only. No target execution or boot image.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(cd "$here/../../.." && pwd -P)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
image=ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767
player=src/apps/mediaplayer
plugin=src/add-ons/media/plugins/ffmpeg
worker=src/apps/n150-va-direct
kit=src/kits/media
if (( $# != 3 )); then
	echo "usage: $0 STAGED_OS BASELINE_MEDIA NEW_OUTPUT" >&2
	echo "       $0 --stage-only STAGED_OS NEW_OUTPUT" >&2
	exit 2
fi
stage_only=0
if [[ $1 == --stage-only ]]; then
	stage_only=1
	os=$(cd "$2" && pwd -P)
else
	os=$(cd "$1" && pwd -P)
	base=$(cd "$2" && pwd -P)
fi
out=$(realpath -m "$3")
reject_nested() {
	local parent=$1
	if [[ $out == "$parent" || $out == "$parent/"* || $parent == "$out/"* ]]; then
		echo "Use a separate output directory outside $parent." >&2
		exit 2
	fi
}
reject_nested "$os"
test ! -e "$out" && test ! -L "$3" || exit 2
if (( !stage_only )); then
	reject_nested "$base"
	test "$(git -C "$os" rev-parse --show-toplevel)" = "$os"
	test "$(git -C "$os" rev-parse HEAD)" = "$pin"
	test -d "$os/generated.x86_64/objects/haiku/x86_64/release"
	test -f "$os/data/system/data/licenses/Be Sample Code License"
	test -f "$os/License.md"
	for tool in docker python3 readelf nm objdump curl; do command -v "$tool" >/dev/null; done
fi
mkdir -p "$out"
scratch=$(mktemp -d)
stage=$scratch/source
cleanup() {
	local rc=$?
	trap - EXIT
	rm -rf "$scratch"
	if ((rc)); then echo "DIRECT_EXIT_CODE=$rc" | tee -a "$out/failure.txt" >&2; fi
	exit "$rc"
}
trap cleanup EXIT
check_baseline() {
	(cd "$base" && sha256sum --quiet -c PLAYER.sha256 DECODER.sha256 MEDIA.sha256 DIRECT-HEADERS.sha256)
	(cd "$os" && sha256sum --quiet -c "$base/PLAYER-SOURCES.sha256" "$base/DECODER-SOURCES.sha256")
}
if (( !stage_only )); then
	check_baseline
	{
		printf 'CANDIDATE=%s\n' "$(git -C "$repo" rev-parse HEAD)"
		printf 'RENKUOS_SOURCE=%s\nCOMPILER=%s\n' "$pin" "$image"
		printf 'TARGETS=MediaPlayer ffmpeg n150-va-direct libmedia.so\nIMAGE=EXCLUDED\nTARGET_PROGRAMS_EXECUTED=0\n'
		printf 'VCS=UNTESTED\nGPU_IMPORT=UNTESTED\nWORKER=NOT_INSTALLED\n'
	} >"$out/inputs.txt"
	(cd "$base" && sha256sum PLAYER.sha256 DECODER.sha256 MEDIA.sha256 DIRECT-HEADERS.sha256) >"$out/baseline.sha256"
fi

# Patch only copies. Overlay those trees and mount the separate worker
# read-only, with no writes to the original checkout or media artifacts.
for tree in "$player" "$plugin" "$kit"; do
	test -d "$os/$tree" && test ! -L "$os/$tree" || exit 1
	test -z "$(find "$os/$tree" -type l -print -quit)"
	mkdir -p "$stage/$(dirname "$tree")"
	cp -R "$os/$tree" "$stage/$tree"
done
inventory() {
	local trees=("$player" "$plugin" "$kit")
	if [[ $1 == "$stage" ]]; then trees+=("$worker"); fi
	(cd "$1" && find "${trees[@]}" -type f -print0 | sort -z | xargs -0 sha256sum)
}
inventory "$os" >"$out/original-sources.sha256"
python3 -B "$here/../boot/media/stage-direct-video.py" "$stage" | tee "$out/staging.log"
python3 -B "$here/../boot/media/stage-direct-app.py" "$stage" | tee -a "$out/staging.log"
python3 -B "$repo/tests/run002-stream/check-terminal-lifecycle.py" "$stage" \
    | tee "$out/terminal-lifecycle.log"
# Guard the exact isolated suite's bounded terminal close before compiling.
python3 -B "$repo/tests/run002-tl18-desktop/check-av-close-watchdog.py" \
    "$stage/$player/N150AVPlayback.h" | tee "$out/suite-close-watchdog.log"
# Test the exact staged mixed-window cleanup without running target programs.
python3 -B "$repo/tests/run002-tl18-desktop/check-player-window.py" "$os" "$stage" --model-only \
    | tee "$out/mixed-close-host.log"
grep -q '^MIXED_CLOSE_HOST=PASS .* GPU=NOT_RUN$' "$out/mixed-close-host.log"
inventory "$stage" >"$out/DIRECT-SOURCES.sha256"
verify_sources() {
	inventory "$os" | cmp "$out/original-sources.sha256" -
	inventory "$stage" | cmp "$out/DIRECT-SOURCES.sha256" -
}
verify_sources
if ((stage_only)); then
	echo 'DIRECT_STAGING=PASS NATIVE_COMPILE=NOT_RUN' | tee "$out/stage-only.txt"
	exit 0
fi
# Same Khronos blobs and Mesa revision as build-iris-client.sh.
mesa=236dab66a36e8976c4774f49ebf828bec17f6df1
while read -r hash file; do
	case "$file" in include/GL/*|include/EGL/*|include/KHR/*) ;; *) continue;; esac
	mkdir -p "$scratch/mesa/$(dirname "$file")"
	curl -fsSL --retry 4 --max-time 60 \
		"https://raw.githubusercontent.com/airos-works/mesa/$mesa/$file" -o "$scratch/mesa/$file"
	test "$(git hash-object "$scratch/mesa/$file")" = "$hash"
	printf '%s %s\n' "$hash" "$file" >>"$out/inputs.txt"
done < "$here/../rcs/mesa.git"
tar -czf "$out/direct-source.tar.gz" -C "$stage" "$player" "$plugin" "$worker" "$kit" \
	-C "$scratch/mesa" include \
	-C "$os" License.md data/system/data/licenses

# Jam uses /src-relative paths recorded by build-native.sh. Copy its
# generated tree into an anonymous Docker volume (removed with --rm).
# Neither os-full nor native-components/media is ever writable here.
docker run --rm -i --network=none -e HOME=/tmp -e TERM=dumb -e GIT_OPTIONAL_LOCKS=0 \
	-e GIT_CONFIG_COUNT=1 -e GIT_CONFIG_KEY_0=safe.directory -e GIT_CONFIG_VALUE_0=/src \
	-v "$os:/src:ro" -v "$stage/$player:/src/$player:ro" -v "$stage/$plugin:/src/$plugin:ro" \
	-v "$os/generated.x86_64:/baseline:ro" -v "$out:/result" \
	-v "$stage/$kit:/src/$kit:ro" -v "$stage/$worker:/worker:ro" -v "$base:/media:ro" -v "$scratch/mesa/include:/khronos:ro" \
	--mount type=volume,destination=/src/generated.x86_64,volume-nocopy \
	-w /src/generated.x86_64 "$image" bash -euo pipefail -s <<'BUILD' 2>&1 | tee "$out/direct-container.log"
cp -a --reflink=auto /baseline/. .
release=$PWD/objects/haiku/x86_64/release
player=$release/apps/mediaplayer
plugin=$release/add-ons/media/plugins/ffmpeg
kit=$release/kits/media
test -f "$player/MediaPlayer" && test -f "$plugin/ffmpeg" || exit 1
# Recompile all three complete Jam targets. A stale FFmpegPlugin.o could allocate
# a smaller AVCodecDecoder after the stream client's class layout changed.
mv "$player" /tmp/original-player
mv "$plugin" /tmp/original-ffmpeg
mv "$kit" /tmp/original-media-kit
jam -n MediaPlayer ffmpeg libmedia.so >/result/direct-dryrun.log 2>&1 || { tail -100 /result/direct-dryrun.log; exit 1; }
for unit in MainApp Controller NodeManager PluginManager VideoProducer ProxyVideoSupplier MediaTrackVideoSupplier AVCodecDecoder AVFormatReader FFmpegPlugin; do
	grep -Fq "$unit.cpp" /result/direct-dryrun.log || { echo "missing direct rebuild: $unit"; exit 1; }
done
jam -j4 MediaPlayer ffmpeg libmedia.so
cp "$kit/libmedia.so" /result/libmedia.so
cp "$player/MediaPlayer" /result/MediaPlayer
cp "$plugin/ffmpeg" /result/ffmpeg-plugin

# The separate process uses only the private FFmpeg and VA interfaces.
# Its BWindow owns the application copy. GL dispatch is loaded from the
# private EGL library, without importing system libGL or BGLView.
mkdir /tmp/{direct-sdk,ffmpeg}
package extract -C /tmp/direct-sdk "$PWD/objects/haiku/x86_64/packaging/packages/haiku_devel.hpkg"
tar -xzf /media/direct-ffmpeg-headers.tar.gz -C /tmp/ffmpeg
dev=/tmp/direct-sdk/develop
cxx=/tools/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++
headers=()
for dir in "$dev/headers" "$dev/headers/"{glibc,posix,os,os/app,os/kernel,os/interface,os/storage,os/support,os/add-ons/graphics}; do
	headers+=(-idirafter "$dir")
done
"$cxx" -std=c++17 -fPIC -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Wno-multichar \
	-B"$dev/lib/" "${headers[@]}" -isystem /tmp/ffmpeg -isystem /src/src/libs/n150_va -isystem /khronos \
	-I/worker/rcs -I/worker/media -I/worker/app_server /worker/integration/NativeDirectWorker.cpp \
	-L"$release/system/libroot" -L"$release/kits" -Wl,-rpath-link,"$release/system/libroot" \
	-Wl,-rpath-link,/media -Wl,--no-undefined /media/libavcodec.so /media/libavutil.so /media/libva.so.2 -lbe \
	-o /result/n150-va-direct
BUILD
verify_sources
check_baseline
(cd "$base" && sha256sum --quiet -c "$out/baseline.sha256")
python3 -B "$here/verify-direct.py" "$out" "$base" --require-loaders | tee "$out/verify-direct.txt"
# The package contains only the player, add-on, app-local Media Kit, window
# child and licensing. Never stage this package in the system or boot tree.
python3 -B "$here/direct_payload.py" "$out" "$base" --stage "$scratch/package"
# The host writer compiled by Jam resolves its system license directory
# against /src/generated.x86_64/../data/system/data. Keep the same mount
# and build libraries as the successful Haiku package build. Never use
# package create -b: that mode would omit the application's payload.
tools=generated.x86_64/objects/linux
writer=$tools/x86_64/release/tools/package/package
test -x "$os/$writer"
test -s "$os/$tools/lib/libpackage_build.so"
test -s "$scratch/package/data/licenses/Renku N150 Direct"
docker run --rm --network=none -e HOME=/tmp -e TERM=dumb \
    -v "$os:/src:ro" -w /src/generated.x86_64 -e LD_LIBRARY_PATH="/src/$tools/lib" \
    -v "$scratch/package:/payload:ro" -v "$out:/result" "$image" \
    "/src/$writer" create -q -C /payload /result/renku_n150_direct-0.1.0-1-x86_64.hpkg
python3 -B "$here/direct_payload.py" "$out" "$base" | tee "$out/direct-package.txt"
check_baseline
verify_sources
(
	cd "$out"
	find . -maxdepth 1 -type f ! -name DIRECT.sha256 -printf '%f\0' | sort -z | xargs -0 sha256sum >DIRECT.sha256
	sha256sum --quiet -c DIRECT.sha256
)
# The Actions artifact has a complete sibling component tree. Also keep
# standalone rebuilds possible with just the pinned baseline media folder.
artifact=$(dirname "$out")
if [[ $out == "$artifact/native-direct" && $base == "$artifact/native-components/media" ]]; then
	python3 -B "$here/check-direct-runtime.py" "$artifact"
else
	echo 'DIRECT_RUNTIME=DEFERRED NEEDS_COMPLETE_COMPONENTS_ARTIFACT=1'
fi
