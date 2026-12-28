#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux query test. Build upstream libva and the real driver and intercept
# only the fd boundary. No installed system files or device access.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../experiments/run002" && pwd)
sdk=$(realpath -e "${1:?FFmpeg 7.1.6 headers}")
va=$(realpath -e "${2:?Intel libva 2.22.0 source}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
unset LIBVA_TRACE LIBVA_DRIVER_NAME LIBVA_DRIVERS_PATH
for record in \
    va.c:6d6ed1810c834968a74f61bde2c0c5ef11f5b281 \
    va_compat.c:44d69562bcad0d990de85f1e79caa4d6e7ce42bd \
    va_str.c:9d651d0a0c2d35cc50905b9f24f08c58682b24aa \
    va_trace.c:8993d6218884eb154b96e710d842bfb7f661e217 \
    libva.syms:b3f91f93569e38c6ce94bb580f95c666feac10a1; do
    file=${record%:*}
    test "$(git hash-object "$va/va/$file")" = "${record#*:}"
    cp "$va/va/$file" .
done
mkdir va
cp "$va"/va/*.h va/
if [[ ! -f va/va_version.h ]]; then
    sed 's/@VA_API_MAJOR_VERSION@/1/g;s/@VA_API_MINOR_VERSION@/22/g;s/@VA_API_MICRO_VERSION@/0/g;s/@VA_API_VERSION@/1.22.0/g' \
        "$va/va/va_version.h.in" > va/va_version.h
fi
grep -Eq '^#define VA_MINOR_VERSION[[:space:]]+22$' va/va_version.h
python3 -B "$root/media/libva/native-loader.py" va.c
cc=${CC:-gcc}
cxx=${CXX:-g++}
san=(-fsanitize=undefined -fno-sanitize-recover=all)
if [[ ${N150_QUERY_ASAN:-0} == 1 ]]; then san+=(-fsanitize=address -fno-omit-frame-pointer); fi
flags=( -std=c++17 -Wall -Wextra -Werror -O2 "${san[@]}"
        -I "$root/render" -I "$root/media/libva" -isystem . -isystem "$sdk")
"$cc" -O2 -fPIC -shared -DHAVE_SECURE_GETENV -D_GNU_SOURCE -DVA_DRIVERS_PATH="\"$work\"" \
    -DSYSCONFDIR="\"$work\"" -I. -Iva -I"$root/render" -I"$root/media/libva" \
    va.c va_compat.c va_str.c va_trace.c "$root/media/libva/va_renku.c" \
    -Wl,--wrap=ioctl -Wl,-soname,libva.so.2 -Wl,--version-script,libva.syms -ldl -o libva.so.2
"$cxx" "${flags[@]}" -fPIC -shared "$root/media/libva/renku_iHD.cpp" \
    -Wl,--wrap=ioctl -o renku_iHD_drv_video.so
for file in libavcodec.so.61 libavutil.so.59; do
    ln -s "$(realpath -e "$("$cxx" -print-file-name="$file")")" "$file"
done
"$cxx" "${flags[@]}" -fPIC -shared "$root/integration/NativeVaWorker.cpp" \
    -L. -l:libavcodec.so.61 -l:libavutil.so.59 -l:libva.so.2 \
    -Wl,-rpath,"$work" -o n150-va-worker.so
# Use local absolute names only, leave the 60/58 version check intact first.
sed -e "s|/boot/system/data/n150-va/|$work/|g;s|/boot/system/add-ons/va/|$work/|g" \
    -e 's/libavcodec.so.60/libavcodec.so.61/g;s/libavutil.so.58/libavutil.so.59/g' \
    "$root/boot/media/n150-va-link-check.cpp" >query.cpp
compile_query() {
    "$cxx" "${flags[@]}" -I. "$here/host.cpp" -no-pie -rdynamic \
        -Wl,--wrap=ioctl,--wrap=open,--wrap=dlopen -ldl -o probe
}
query_case() {
    local name=$1 rc=$2 marker=$3 status=0
    shift 3
    QUERY_CASE="$name" timeout 10 ./probe "$@" >log 2>&1 || status=$?
    if [[ $status != "$rc" ]] || ! grep -Fq "$marker" log; then
        cat log
        echo "FAIL case=$name expected=$rc got=$status expected_marker=$marker" >&2
        exit 1
    fi
    if [[ ${1:-} == --query ]]; then
        test "$(grep -c '^N150_VA_PROFILE ' log)" == 7
        grep -Fq 'SUBMITTED=0 VCS=NOT_RUN' log
    fi
    echo "PASS $name rc=$rc $(grep -E '^(N150_VA_QUERY|N150_VA_LINK|HOST )' log | tr '\n' ' ')end"
}
compile_query
query_case strict 1 'WRONG_FFMPEG' --query
# Additional compatibility run, explicit host 61/59 instead of target 60/58.
sed -i 's/>> 16) != 60/>> 16) != 61/;s/>> 16) != 58/>> 16) != 59/' query.cpp
compile_query
query_case link 0 'N150_VA_LINK=PASS'
query_case usage 64 'usage:' --bad
query_case absent 1 'OPEN_FAILED' --query
query_case denied 1 'QUERY_FAILED' --query
query_case zero 2 'NO_CODECS' --query
query_case features 2 'NO_MEDIA_OWNER' --query
query_case wrong-card 1 'WRONG_DEVICE' --query
query_case unknown 1 'BAD_ABI' --query
query_case reserved 1 'BAD_ABI' --query
query_case baseline 2 'PARTIAL advertised=0/7' --query
query_case subset-idr 1 'INIT_FAILED' --query
query_case lost 1 'STALE_DEVICE advertised=0/7' --query
for one in h264 hevc10 vp98 av18 av110; do
    query_case "$one" 2 'PARTIAL advertised=1/7' --query
    case $one in
        h264) match='h264 profile=High depth=8 format=NV12' ;;
        hevc10) match='hevc profile=Main10 depth=10 format=P010' ;;
        vp98) match='vp9 profile=Profile0 depth=8 format=NV12' ;;
        av18) match='av1 profile=Main depth=8 format=NV12' ;;
        av110) match='av1 profile=Main depth=10 format=P010' ;;
    esac
    test "$(grep -c 'status=ADVERTISED' log)" == 1
    grep -Fx "N150_VA_PROFILE codec=$match status=ADVERTISED max=4096x2304" log
done
query_case all 0 'ADVERTISED advertised=7/7' --query
test "$(grep -c 'status=ADVERTISED max=4096x2304' log)" == 7
grep '^N150_VA_PROFILE .*status=ADVERTISED ' log
echo 'HOST_ONLY=1 VA=1.22 FFMPEG=7 FD=MOCK BIND=0 SUBMIT=0 VCS=NOT_RUN'
