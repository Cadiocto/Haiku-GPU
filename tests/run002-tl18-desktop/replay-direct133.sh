#!/bin/bash
# SPDX-License-Identifier: MIT
# Reproduce the input to the failed packaging step from the exact published
# archive. Do not execute binaries from the archive or create a substitute HPKG.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
root=$(cd "$(dirname "$0")/../.." && pwd)
d="$root/experiments/run002/integration"
zip=$(realpath -e "${1:?N150-native-components-133.zip}")
os=$(realpath -e "${2:?RenkuOS pin}")
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
echo "761a4f47e6cdeb8731b792379f00272d6ec966a8ba89a57c244b133e30770e48  $zip" | sha256sum --quiet -c -
unzip -q "$zip"
grep -Fxq 'CANDIDATE=1e28e9525d37d0c0ed6231e871a2c7baeccd8743' source.txt
grep -Fxq 'RUN_ID=52534325493' source.txt
grep -Fxq 'ATTEMPT=1' source.txt
grep -Fxq 'unable to find system data path: No such file or directory!' direct.log
grep -Fxq 'DIRECT_EXIT_CODE=1' direct.log
for f in native-{iris/IRIS,mesa/MESA,desktop/desktop-elf,components/media/{MEDIA,PLAYER,DECODER,DIRECT-HEADERS}}.sha256; do
    (cd "$(dirname "$f")" && sha256sum --quiet -c "$(basename "$f")")
done
git -C "$os" rev-parse HEAD | grep -Fxq 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
grep -Fq 'Link objects/linux/x86_64/release/tools/package/package ' build.log
grep -Fq 'Link /src/generated.x86_64/objects/linux/lib/libpackage_build.so ' build.log
grep -Fq 'HAIKU_BUILD_SYSTEM_DATA_DIRECTORY' "$os/src/build/libpackage/Jamfile"
grep -Fq 'systemLicensePath.SetTo(HAIKU_BUILD_SYSTEM_DATA_DIRECTORY)' "$os/src/kits/package/hpkg/PackageWriterImpl.cpp"
grep -Fq 'if (!isBuildPackage)' "$os/src/bin/package/command_create.cpp"
python3 -B "$d/verify-direct.py" native-direct native-components/media
python3 -B "$d/direct_payload.py" native-direct native-components/media --stage package
echo 'c115a21adb8ad7df0a8c6f06ebbd66254ce81edc2506d49fb07268843ded87d5  package/.PackageInfo
74e8ac04020e818de72509f590780681123fd21976c8d0cccbf87c579bd12d98  package/data/licenses/Renku N150 Direct' | sha256sum --quiet -c -
cmp native-direct/MediaPlayer package/data/n150-direct/N150Player
cmp native-direct/ffmpeg-plugin package/data/n150-direct/ffmpeg
cmp native-direct/libmedia.so package/data/n150-direct/lib/libmedia.so
cmp native-direct/n150-va-direct package/data/n150-va/n150-va-direct
test "$(find package -type f | wc -l)" = 6
# Check the actual Docker arguments with a local capture function.
python3 -B - "$d/build-direct.sh" <<'PY'
from pathlib import Path
import sys
s = Path(sys.argv[1]).read_text()
a = s.index('tools=generated.x86_64/objects/linux')
b = s.index('python3 -B "$here/direct_payload.py"',a)
Path('pack.sh').write_text(s[a:b])
PY
os="$scratch/checkout"
scratch_dir="$scratch"
tools=generated.x86_64/objects/linux
mkdir -p "$os/$tools"/{lib,x86_64/release/tools/package}
echo fixture >"$os/$tools/lib/libpackage_build.so"
touch "$os/$tools/x86_64/release/tools/package/package"
chmod 755 "$os/$tools/x86_64/release/tools/package/package"
out=$scratch/native-direct
image=fixture
docker() { printf '%s\n' "$@" >"$scratch_dir/args"; }
source pack.sh
grep -Fxq "$os:/src:ro" args
grep -Fxq "LD_LIBRARY_PATH=/src/$tools/lib" args
grep -Fxq "$scratch/package:/payload:ro" args
grep -Fxq '/src/generated.x86_64' args
grep -Fxq "/src/$tools/x86_64/release/tools/package/package" args
tail -n 5 args | paste -sd ' ' | grep -Fxq 'create -q -C /payload /result/renku_n150_direct-0.1.0-1-x86_64.hpkg'
echo 'REPLAY_133=PASS SOURCES=320 HEADERS=5 ELF=4 INPUTS=6 DOCKER=MOCK HPKG=NOT_BUILT'
