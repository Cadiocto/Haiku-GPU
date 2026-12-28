#!/bin/bash
# SPDX-License-Identifier: MIT
# Regenerate the same testsrc2 streams without a native VA dependency.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")/../../media" && pwd)
RUN002_CLIP_DIR=$(realpath -e "${1:?existing fresh directory}")
export RUN002_CLIP_DIR
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
run002_consume_clip() { :; }
source "$here/generate-clips.sh"
(cd "$RUN002_CLIP_DIR" && sha256sum *.json *.mkv >SHA256SUMS)
(
    cd "$RUN002_CLIP_DIR"
    test "$(wc -l < SHA256SUMS)" -eq 14
    sha256sum --quiet -c SHA256SUMS
)
