#!/usr/bin/env bash
# Use the CP35 fixtures already tracked in the full repository.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
r=experiments/run002/review
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
(cd "$r" && sha256sum --check cp35-replay-inputs.tar.xz.sha256)
tar -xJf "$r/cp35-replay-inputs.tar.xz" -C "$tmp"
export CP35_REFERENCE_KIT="$tmp"
if [[ ! -s "$tmp/evidence/blobs-cp35.tsv" ]]; then export CP35_REFERENCE_KIT="$tmp/reference-kit"; fi
bash "$r/replay-cp35.sh" --check-paths
bash "$r/replay-cp35.sh"
