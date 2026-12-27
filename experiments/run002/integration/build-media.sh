#!/bin/bash
# SPDX-License-Identifier: MIT
# Separate decode libraries for the disposable component build. Never boot or register.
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
bash "$here/../media/libva/stage.sh" "$os" "$scratch/va"
bash "$here/../media/ffmpeg-native/stage.sh" "$scratch/ff"
cp "$scratch/va/COPYING" "$out/libva-COPYING"
cp "$scratch/ff/COPYING.LGPLv2.1" "$out/FFmpeg-COPYING.LGPLv2.1"
mkdir -p "$scratch/worker/"{integration,media/gmmlib,render}
cp "$here/NativeVaWorker.cpp" "$scratch/worker/integration/"
cp "$here/../media/"*.h "$scratch/worker/media/"
cp "$here/../media/gmmlib/LinearSurface.h" "$scratch/worker/media/gmmlib/"
cp "$here/../render/RenderMediaAbi.h" "$scratch/worker/render/"
cp "$here/../media/ffmpeg-native/build-objects.sh" "$scratch/worker/"
docker run --rm -i -v "$os:/src" -v "$scratch/ff:/ff:ro" -v "$scratch/worker:/worker:ro" \
	-v "$out:/result" -e HOME=/tmp -e TERM=dumb -w /src/generated.x86_64 \
	"$image" bash -euo pipefail -s <<'BUILD' 2>&1 | tee "$out/container.log"
git config --global --add safe.directory /src
git config --global --add safe.directory /ff
if ! command -v pkg-config; then
	apt-get update -qq
	DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends pkg-config
fi
pkg-config --version
jam -q -j4 libva.so.2 n150-va-core-smoke haiku_devel.hpkg
base=/src/generated.x86_64/objects/haiku/x86_64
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
bash /worker/build-objects.sh /ff /src "${prefix}gcc" /tmp/lib --link
cd /tmp/lib/build
cp config.h config_components.h /result/
for v in avutil avcodec; do
	cp -L "lib$v/lib$v.so" "/result/lib$v.so"
done
"${prefix}g++" -std=c++17 -fno-exceptions -fno-rtti -O2 -fPIC -shared \
	-B"$N150_DEVELOP/lib/" -L"$base/release/system/libroot" \
	-I"$N150_DEVELOP"/headers{,/glibc,/posix,/os,/os/kernel,/os/support} \
	-I. -I/ff -I/src/src/libs/n150_va /worker/integration/NativeVaWorker.cpp \
	-Wl,--no-undefined -Wl,-rpath-link,"$native" -L"$native" -Llibavcodec -Llibavutil \
	-lavcodec -lavutil -l:libva.so.2 -o /result/n150-va-worker.so
BUILD
python3 -B "$here/verify-media.py" "$out" | tee "$out/verify.txt"
(cd "$out" && sha256sum libva.so.2 n150-va-core-smoke libavutil.so libavcodec.so n150-va-worker.so >MEDIA.sha256)
