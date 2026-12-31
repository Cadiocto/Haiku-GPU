#!/usr/bin/env bash
# Usage: bash verify-149.sh SRC NATIVE.zip I41.zip WINDOW.zip
set -euo pipefail
src=$(realpath "$1")
native=$(realpath "$2")
iris=$(realpath "$3")
window=$(realpath "$4")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
extract(){
    echo "$3  $2" | sha256sum --quiet -c -
    unzip -tqq "$2"
    unzip -qq "$2" -d "$1"
    grep -Eq '^(CANDIDATE|SHA)=06472b28d42ea3d386df87c30f049f3d2879cc58$' "$1/source.txt"
    grep -Fxq 'TREE=b88dd4a490b9a934f93c40e85cf5153eb587289a' "$1/source.txt"
    grep -Eq "^(RUN_ID|RUN)=$4$" "$1/source.txt"
    echo "$1 $4 $3 CRC=OK source=06472b28"
}
extract native "$native" 5b50ab7ec3111d72ab0a7e537724b8d5d7e1517da2caabe72a8a566998a1f239 52900614763
extract i41 "$iris" 34e79d6691e34bac7383907ac4cf8fbebc60527a018b2b65b83540019292d1ae 52900614766
extract win "$window" 084b895efc1b120f243d242f36b23f466183cc817a0b938678ce1db431a221f5 52900614759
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
manifest i41/SHA256SUMS 160
manifest win/SHA256SUMS 7
manifest win/clips/SHA256SUMS 14
tar -xOzf native/native-direct/direct-source.tar.gz src/apps/n150-va-direct/media/Run002StreamWorker.h > worker.h
cmp worker.h "$src/experiments/run002/media/Run002StreamWorker.h"
sha256sum worker.h
file native/native-direct/n150-va-direct | grep -Eo 'ELF 64-bit .*x86-64'
tail -1 i41/server16-file-replay.txt
grep 'modeled BLTs' win/composite.log
echo 'ARTIFACTS=PASS GPU=NOT_RUN LIVE=NOT_BUILT'
