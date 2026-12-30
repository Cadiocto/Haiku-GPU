#!/bin/bash
# SPDX-License-Identifier: MIT
# Run in a checkout with the build SHA. Uses only uncompressed manifests.
set -euo pipefail
root=$(realpath -e "${1:?extracted components}")
sha=${2:?commit}
run=${3:?run ID}
attempt=${4:-1}
test "$(git rev-parse "$sha^{commit}")" = "$sha"
tree=$(git rev-parse "$sha^{tree}")
printf 'CANDIDATE=%s\nTREE=%s\nRUN_ID=%s\nATTEMPT=%s\n' "$sha" "$tree" "$run" "$attempt" | cmp - "$root/source.txt"
cd "$root"
for f in native-{iris/IRIS,mesa/MESA,direct/DIRECT,desktop/desktop-elf}.sha256; do
    (cd "$(dirname "$f")" && sha256sum --quiet --strict -c "$(basename "$f")")
    echo "PASS $f $(wc -l <"$f")"
done
grep -Fx NATIVE_IRIS_CLIENT=PASS native-iris/result.txt
grep -Fx NATIVE_MESA_BUILD=PASS native-mesa/result.txt
grep -Fx DESKTOP_COMPILE_RC=0 native-desktop/result.txt
grep -Fx DESKTOP_CLEANUP_RC=0 native-desktop/result.txt
grep -Fx 'DIRECT_PLAYER_LINK=PASS CLAIM_EXPORT=PASS PLUGIN_LOOKUP=STATIC' native-direct/verify-direct.txt
cat source.txt
echo 'COMPONENTS_VERIFIED=1 GPU=NOT_RUN'
