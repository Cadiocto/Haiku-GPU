#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# $1 = checkout #151, $2 = checkout #152, $3 = directory of Actions archives
set -euo pipefail
A=$(realpath "$1")
B=$(realpath "$2")
D=$(realpath "$3")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
extract(){
    echo "$3  $D/$1.zip" | sha256sum --quiet -c -
    unzip -tqq "$D/$1.zip"
    unzip -qq "$D/$1.zip" -d "$2"
    grep -Eq "^(CANDIDATE|SHA)=$5$" "$2/source.txt"
    grep -Fxq "TREE=$6" "$2/source.txt"
    grep -Eq "^(RUN_ID|RUN)=$4$" "$2/source.txt"
    echo "$1 $4 $3 CRC=OK source=$5"
}
manifest(){
    (cd "$(dirname "$1")" && sha256sum --quiet -c "$(basename "$1")")
    [[ $(wc -l < "$1") == "$2" ]]
    echo "$1 $2 OK"
}

for build in 151 152;do
    mkdir "$work/$build";cd "$work/$build"
    if test "$build" = 151; then
        src="$A"
        extract n151 native aedff7748f65d4d868bac15d044ccd2b5461ac16cc1f212fbbcd16fef808344a 52937956099 1278e824a1a68745fdf67656b9e662c41a011765 567e0edabf0aab03e4e1e0282b476f5e6982dd5b
        extract w37 win e5fc628c8e3637b7f585dc41067c9985dd09c45db04a98081af193da60ee6283 52937956035 1278e824a1a68745fdf67656b9e662c41a011765 567e0edabf0aab03e4e1e0282b476f5e6982dd5b
    else
        src="$B"
        extract n152 native 965c1a8763de85f50158e1ecbd48c35463c1d1bc34df93aded785ae9e30ebf31 52939964228 07404c58f229dfe76e7e6c1f0994fca5d16dfa81 8d429174ee190239d69453e560535206025c100a
        extract w38 win e0ce714b4f166b53f71b3cd98d3455067fce743129a64227f749b108d803c89e 52939964117 07404c58f229dfe76e7e6c1f0994fca5d16dfa81 8d429174ee190239d69453e560535206025c100a
    fi
manifest native/native-components/HOST.sha256 10
manifest native/native-components/OUTPUTS.sha256 9
manifest native/native-mesa/MESA.sha256 17
manifest native/native-iris/IRIS.sha256 7
manifest native/native-direct/DIRECT.sha256 23
manifest native/native-desktop/desktop-elf.sha256 7
manifest native/native-desktop/private-object.sha256 1
manifest native/native-components/media/MEDIA.sha256 6
manifest native/native-components/media/PLAYER.sha256 3
manifest native/native-components/media/DECODER.sha256 3
manifest native/native-components/media/DIRECT-HEADERS.sha256 1
manifest win/SHA256SUMS 7
manifest win/clips/SHA256SUMS 14
tar -xOzf native/native-direct/direct-source.tar.gz src/apps/n150-va-direct/media/Run002StreamWorker.h > worker.h
cmp worker.h "$src/experiments/run002/media/Run002StreamWorker.h"
sha256sum worker.h
file native/native-direct/n150-va-direct | grep -Eo 'ELF 64-bit .*x86-64'
repo="$src/experiments/run002"
for f in IrisClientApi.h RcsGlExchange.h; do
    tar -xOzf native/native-iris/client-source.tar.gz "client/$f" | cmp - "$repo/rcs/$f"
    tar -xOzf native/native-direct/direct-source.tar.gz "src/apps/n150-va-direct/rcs/$f" | cmp - "$repo/rcs/$f"
    sha256sum < "$repo/rcs/$f" | sed "s/  -$/  $f (Iris+Direct)/"
done
for f in N150ScreenDamage.cpp N150DesktopRun.cpp N150Qualification.h; do
    sum=$(sha256sum < "$repo/app_server/$f" | cut -d' ' -f1)
    grep -F "$sum  src/servers/app/" native/native-desktop/desktop.sha256 | grep -F "/$f"
done
client=src/add-ons/media/plugins/ffmpeg/Run002StreamClient.h
mkdir -p "$(dirname "$client")"
cp "$repo/media/Run002StreamClient.h" "$client"
git apply --include='*Run002StreamClient.h' --unidiff-zero --whitespace=error-all "$repo/app_server/direct-video.patch"
tar -xOzf native/native-direct/direct-source.tar.gz "$client" | cmp - "$client"
sha256sum "$client"
for key in IMAGE=EXCLUDED HARDWARE=UNTESTED TARGET_PROGRAMS_EXECUTED=0; do
    grep -Fx "$key" native/native-components/BUILD.txt
done
grep 'modeled BLTs' win/composite.log

    for d in src/apps/mediaplayer/media_node_framework/video src/add-ons/media/plugins/ffmpeg src/apps/n150-va-direct/app_server; do
        tar -xOzf native/native-direct/direct-source.tar.gz "$d/N150DirectSlot.h" | cmp - "$repo/app_server/N150DirectSlot.h"
    done
    echo "N150DirectSlot.h verified in 3 sources"
done
cd "$work"
cmp 151/native/native-desktop/app_server 152/native/native-desktop/app_server
cmp 151/native/native-desktop/n150_render 152/native/native-desktop/n150_render
for f in MediaPlayer ffmpeg-plugin;do
    sha256sum {151,152}/native/native-components/media/"$f" {151,152}/native/native-direct/"$f"
done
extract i42 i42 c62384c1d0600860b9cc85793b1731d45ab1531aa0d27e4147abd6338d64a275 52914338388 e9b5f9697b6f3b99b1b887531844c632d2308d5d 0f5003db3ad5567c847b29e5e63cef1b743c6670
extract i43 i43 944f708528a06bc496a45171cf17e4b293c73e21fb4302902474c2463f5dfae0 52938395362 b2e0e5b4e39eeac331f89c9cc86fcea3a13fca08 d195506ecb7e133999077db34ad03daaff536b63
manifest i42/SHA256SUMS 168
manifest i43/SHA256SUMS 171
files=0
for f in i42/server16*;do cmp "$f" "i43/$(basename "$f")";files=$((files+1));done
test "$files" = 51
test "$(find i43 -maxdepth 1 -name 'server16*' | wc -l)" = 51
echo "PASS native=174 window=42 Iris43=171 server16=$files identical. GPU=NOT_RUN ISO=NOT_BUILT"
