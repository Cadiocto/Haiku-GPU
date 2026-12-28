#!/bin/bash
# SPDX-License-Identifier: MIT
# Run only after build-media.sh. No target execution, image or package.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(cd "$here/../../.." && pwd -P)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
image=ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767
player=src/apps/mediaplayer
plugin=src/add-ons/media/plugins/ffmpeg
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
	for tool in docker python3 readelf nm objdump; do command -v "$tool" >/dev/null; done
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
	(cd "$base" && sha256sum --quiet -c PLAYER.sha256 DECODER.sha256 MEDIA.sha256)
	(cd "$os" && sha256sum --quiet -c "$base/PLAYER-SOURCES.sha256" "$base/DECODER-SOURCES.sha256")
}
if (( !stage_only )); then
	check_baseline
	{
		printf 'CANDIDATE=%s\n' "$(git -C "$repo" rev-parse HEAD)"
		printf 'RENKUOS_SOURCE=%s\nCOMPILER=%s\n' "$pin" "$image"
		printf 'TARGETS=MediaPlayer ffmpeg\nIMAGE=EXCLUDED\nTARGET_PROGRAMS_EXECUTED=0\n'
		printf 'VCS=UNTESTED\nGPU_IMPORT=UNTESTED\nWORKER=NOT_INSTALLED\n'
	} >"$out/inputs.txt"
	(cd "$base" && sha256sum PLAYER.sha256 DECODER.sha256 MEDIA.sha256) >"$out/baseline.sha256"
fi

# Never patch through a symlink into os-full. The only modified sources
# are two private copies, overlaid read-only on the original checkout.
for tree in "$player" "$plugin"; do
	test -d "$os/$tree" && test ! -L "$os/$tree" || exit 1
	test -z "$(find "$os/$tree" -type l -print -quit)"
	mkdir -p "$stage/$(dirname "$tree")"
	cp -R "$os/$tree" "$stage/$tree"
done
inventory() {
	(cd "$1" && find "$player" "$plugin" -type f -print0 | sort -z | xargs -0 sha256sum)
}
inventory "$os" >"$out/original-sources.sha256"
python3 -B "$here/../boot/media/stage-direct-video.py" "$stage" | tee "$out/staging.log"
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
tar -czf "$out/direct-source.tar.gz" -C "$stage" "$player" "$plugin" \
	-C "$os" License.md data/system/data/licenses

# Jam uses /src-relative paths recorded by build-native.sh. Copy its
# generated tree into an anonymous Docker volume (removed with --rm).
# Neither os-full nor native-components/media is ever writable here.
docker run --rm -i --network=none -e HOME=/tmp -e TERM=dumb -e GIT_OPTIONAL_LOCKS=0 \
	-e GIT_CONFIG_COUNT=1 -e GIT_CONFIG_KEY_0=safe.directory -e GIT_CONFIG_VALUE_0=/src \
	-v "$os:/src:ro" -v "$stage/$player:/src/$player:ro" -v "$stage/$plugin:/src/$plugin:ro" \
	-v "$os/generated.x86_64:/baseline:ro" -v "$out:/result" \
	--mount type=volume,destination=/src/generated.x86_64,volume-nocopy \
	-w /src/generated.x86_64 "$image" bash -euo pipefail -s <<'BUILD' 2>&1 | tee "$out/direct-container.log"
cp -a --reflink=auto /baseline/. .
release=$PWD/objects/haiku/x86_64/release
player=$release/apps/mediaplayer
plugin=$release/add-ons/media/plugins/ffmpeg
test -f "$player/MediaPlayer" && test -f "$plugin/ffmpeg" || exit 1
# Recompile both complete targets. A stale FFmpegPlugin.o could allocate
# a smaller AVCodecDecoder after the stream client's class layout changed.
mv "$player" /tmp/original-player
mv "$plugin" /tmp/original-ffmpeg
jam -n MediaPlayer ffmpeg >/result/direct-dryrun.log 2>&1 || { tail -100 /result/direct-dryrun.log; exit 1; }
for unit in VideoProducer ProxyVideoSupplier MediaTrackVideoSupplier AVCodecDecoder AVFormatReader FFmpegPlugin; do
	grep -Fq "$unit.cpp" /result/direct-dryrun.log || { echo "missing direct rebuild: $unit"; exit 1; }
done
jam -j4 MediaPlayer ffmpeg
cp "$player/MediaPlayer" /result/MediaPlayer
cp "$plugin/ffmpeg" /result/ffmpeg-plugin
BUILD
verify_sources
check_baseline
(cd "$base" && sha256sum --quiet -c "$out/baseline.sha256")
python3 -B "$here/verify-direct.py" "$out" "$base" | tee "$out/verify-direct.txt"
(
	cd "$out"
	find . -maxdepth 1 -type f ! -name DIRECT.sha256 -printf '%f\0' | sort -z | xargs -0 sha256sum >DIRECT.sha256
	sha256sum --quiet -c DIRECT.sha256
)
