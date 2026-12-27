#!/bin/bash
# SPDX-License-Identifier: MIT
# Reader permissions only. No target code, no boot and no installation.
set -euo pipefail
export LC_ALL=C
receipt=$1
test ! -e "$receipt"
mkdir -p "$receipt"/{artifacts,logs}
cd "$receipt"
base="repos/Cadiocto/Haiku-GPU"
fetch() {
   local file=$1 api=$2 n
   for n in 1 2 3; do
      if gh api "$base/$api" >"$file.part"; then mv "$file.part" "$file"; return; fi
      sleep 3
   done
   return 1
}
get() {
   local name=$1 id=$2 size=$3 hash=$4 run=$5
   fetch "artifacts/$name.zip" "actions/artifacts/$id/zip"
   test "$(stat -c %s "artifacts/$name.zip")" = "$size"
   echo "$hash  artifacts/$name.zip" | sha256sum -c -
   printf '%s\t%s\t%s\t%s\t%s\n' "$name" "$id" "$size" "$hash" "$run" >>artifacts.tsv
}
for spec in 52084185169 52101728330 52102619739 52105653423; do
   fetch "logs/$spec.json" "actions/runs/$spec"
   fetch "logs/$spec-jobs.json" "actions/runs/$spec/jobs"
   fetch "logs/$spec-artifacts.json" "actions/runs/$spec/artifacts"
done
get diagnostics104 17966561199 1338309 0f14bff441e439789e20f91857fc6705a88a024b30b2856f37dc2c7aee34251e 52084185169
get components6 17973053279 1721189 b800705c99405c961481081de02a59a565ec1c4a3472562a5805f3b4f205a49d 52101728330
get live 17974441961 323826183 7b9c2d3de39a60d3abb5cbe22a73ddffdda7ee2f8fb49ed14b06debd1f29672a 52102619739
get diagnostics 17974107916 1348449 dcdee1ebb9190d5e56cced776d75787e01eeed4b63c4e815afc40467bad47412 52102619739
get components7 17974647208 3582411 89a108402ae0a354e2717176dae6d37cd8e39cc6302a8e3065a900137835128a 52105653423
