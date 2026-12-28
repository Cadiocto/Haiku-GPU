#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1 PYTHONHASHSEED=0 GIT_NO_REPLACE_OBJECTS=1
unset PYTHONOPTIMIZE PYTHONPATH GIT_DIR GIT_WORK_TREE GIT_INDEX_FILE
if [[ $# != 3 ]]; then echo 'Usage: replay.sh TRUSTED_REPO DOWNLOADS FRESH_OUTPUT' >&2; exit 64; fi
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(realpath -e "$1")
inputs=$(realpath -e "$2")
out=$(realpath -m "$3")
if git -C "$(dirname "$out")" rev-parse --git-dir &>/dev/null; then
    echo 'Choose a destination outside Git' >&2
    exit 64
fi
mkdir -- "$out"
cd "$out"
python3 -B "$here/replay.py" "$repo" "$inputs"
