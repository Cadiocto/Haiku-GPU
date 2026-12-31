#!/usr/bin/env bash
# Usage: bash verify-150.sh SRC NATIVE.zip WINDOW.zip
set -euo pipefail
src=$(realpath "$1")
native=$(realpath "$2")
window=$(realpath "$3")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
extract(){
    echo "$3  $2" | sha256sum --quiet -c -
    unzip -tqq "$2"
    unzip -qq "$2" -d "$1"
    grep -Eq '^(CANDIDATE|SHA)=92cf3520f473ec8bddb990ef7fb2230877f84f25$' "$1/source.txt"
    grep -Fxq 'TREE=1ca95a58ccb51ee7d11bb489b982fe6c927b05be' "$1/source.txt"
    grep -Eq "^(RUN_ID|RUN)=$4$" "$1/source.txt"
    echo "$1 $4 $3 CRC=OK source=92cf3520"
}
extract native "$native" 62be34164b5d986695c067525f173d420b631d72bea1df16b158122e5ee7795b 52928409353
extract win "$window" 6cdd43bb30c01ba20dad5c22fff6a021fb201a85fd3579af28b43eb04ef1e954 52928409425
manifest(){
    (cd "$(dirname "$1")" && sha256sum --quiet -c "$(basename "$1")")
    [[ $(wc -l < "$1") == "$2" ]]
    echo "$1 $2 OK"
}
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
for f in N150ScreenDamage.cpp N150DesktopRun.cpp; do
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
echo 'ARTIFACTS=PASS GPU=NOT_RUN LIVE=NOT_BUILT'
