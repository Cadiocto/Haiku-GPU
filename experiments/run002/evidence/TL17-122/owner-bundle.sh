#!/bin/bash
# SPDX-License-Identifier: MIT
# Read saved files only. This never boots, runs a guest program or writes to media.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
kit=$(cd "$(dirname "$0")/.." && pwd)
input=$(realpath -e "${1:?pass the folder with RUN002 EARLY ROUTE and syslog}")
(cd "$kit" && sha256sum --quiet -c SHA256SUMS)
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
tar -xzf "$kit/build-source.tar.gz" -C "$w"
rev=$(python3 -B -c 'import json,sys; print(json.load(open(sys.argv[1]))["build"])' "$kit/build.json")
cd "$w"
python3 -B tests/run002-tl17/session.py "$input" --expected-build "$rev" --profile joined
python3 -B experiments/run002/kernel/classify-candidate.py "$input/RENKU-N150-RUN002.txt" \
    --early "$input/RENKU-N150-EARLY.txt" --route "$input/RENKU-N150-ROUTE.txt" \
    --syslog "$input/syslog" --tl17 --expected-build "$rev" --mode-detail
