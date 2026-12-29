#!/bin/bash
# SPDX-License-Identifier: MIT
# Exact published components. No target execution, install or boot.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
root=$(cd "$(dirname "$0")/../.." && pwd)
zip=$(realpath -e "${1:?N150-native-components-134.zip}")
args=()
if [[ $# -eq 2 ]]; then args=(--reference-iso "$(realpath -e "$2")"); else [[ $# -eq 1 ]]; fi
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
echo "b1d7d2a3b110fc5e70963f7456f07fb26c79f7dc01cb722b87444846e139513f  $zip" | sha256sum --quiet -c -
unzip -q "$zip"
diff -u - source.txt <<'SOURCE'
CANDIDATE=1b47c9406b11940ab64c69883e980210b35fa1f4
TREE=e0cc2a562703563382eb87f11e3481e0100cb722
RUN_ID=52541351470
ATTEMPT=1
SOURCE
entries=0
for f in native-{iris/IRIS,mesa/MESA,direct/DIRECT,desktop/desktop-elf,desktop/private-object,components/media/{MEDIA,PLAYER,DECODER,DIRECT-HEADERS}}.sha256; do
    (cd "$(dirname "$f")" && sha256sum --quiet --strict -c "$(basename "$f")")
    entries=$((entries+$(wc -l <"$f")))
done
[[ $entries == 68 ]]
grep -Fxq NATIVE_MESA_BUILD=PASS native-mesa/result.txt
grep -Fxq NATIVE_IRIS_CLIENT=PASS native-iris/result.txt
grep -Fxq DESKTOP_COMPILE_RC=0 native-desktop/result.txt
grep -Fxq DESKTOP_CLEANUP_RC=0 native-desktop/result.txt
for f in n150_offscreen_review n150_render intel_extreme_n150_candidate; do
    grep -aFq 'generic/n150_offscreen_review/render_service/v7' "native-desktop/$f"
done
for f in n150_offscreen_review n150_platform_46d4_contract; do
    grep -aFq 'generic/n150_platform_46d4_contract/peer/v3' "native-desktop/$f"
done
readelf -h native-desktop/n150_private_controls.o >private.elf
grep -Eq 'Type:[[:space:]]+REL ' private.elf
nm -C native-desktop/n150_private_controls.o >private.nm
grep -Fq ' T n150_media::compileMediaOwner(' private.nm
grep -Fq ' T n150_copy::compileIrisOwner(' private.nm
echo '2c2f1d0fc715648248eeaf11bd4dd88626aec9156462fe36ad0c5ab84c2fe1d4  native-direct/renku_n150_direct-0.1.0-1-x86_64.hpkg' | sha256sum --quiet -c -
python3 -B "$root/experiments/run002/integration/check-direct-runtime.py" "$scratch" "${args[@]}" | tee review.log
grep -Fq 'PRIVATE_HCP_ABI=1 HCP_EXECUTED=0' review.log
grep -Fq 'DIRECT_SOURCES=PASS FILES=320 KHRONOS=5' review.log
grep -Fq 'DIRECT_PACKAGE=PASS' review.log
grep -Fq 'PRIVATE_DEPENDENCIES=PASS ALIASES=5 TARGET_EXECUTION=0' review.log
if [[ $# -eq 2 ]]; then grep -Fq 'MODEL_CLOSURE=PASS' review.log; fi
echo "DIRECT_134=PASS MANIFEST_ENTRIES=$entries SERVICE=7 PEER=3 PRIVATE_REL=1 INSTALLED=0 GPU=NOT_RUN"
