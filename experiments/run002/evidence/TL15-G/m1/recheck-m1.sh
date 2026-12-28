#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Only a Linux model. No boot and no device I/O.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1 ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
unset PYTHONOPTIMIZE PYTHONPATH
build=1c27f76876d6bebe95b9ebdfbf89f17232224695
evidence=f903b441334af76eeced3098966a17a3d46c262a
src=$(realpath -e "${1:?clean clone with history}")
out=$(realpath -m "${2:?new output directory}")
mkdir "$out"
export TMPDIR="$out"
cd "$src"
test "$(git rev-parse HEAD)" = "$build"
test "$(git rev-parse HEAD^{tree})" = bdda828993f3d2db3789f4728d136109eed78899
test -z "$(git status --porcelain)"
git merge-base --is-ancestor "$build" "$evidence"
printf 'MODEL ONLY host=%s arch=%s CXX=%s Python=%s\n' "$(uname -s)" "$(uname -m)" "$("${CXX:-g++}" -dumpfullversion)" "$(python3 -V)"
printf 'BUILD=%s EVIDENCE=%s\n' "$build" "$evidence"
base=experiments/run002/evidence
git archive "$evidence" "$base/TL15-D" "$base/TL15-114" | tar -xf - -C "$out"
e="$out/$base"
for sub in TL15-D TL15-114; do
    (cd "$e/$sub" && sha256sum --quiet -c SHA256SUMS.txt)
done
bash "$e/TL15-114/offline/model-inputs.sh" "$out/model" | tee "$out/model.log"
cmp "$e/TL15-114/asan15.log" "$out/model.log"
(cd "$out/model" && sha256sum -c "$e/TL15-D/RAW.sha256")
python3 -B "$e/TL15-114/offline/audit-model.py" "$out/model" > "$out/cases.csv"
sha256sum < "$out/cases.csv"
test -z "$(git status --porcelain)"
echo 'PASS ASan + UBSan model replay and raw matches. No LSan, guest or hardware test.'
