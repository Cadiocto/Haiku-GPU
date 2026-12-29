#!/bin/bash
# SPDX-License-Identifier: MIT
# Repeatable host assay with a complete second uninterrupted playthrough.
set -euo pipefail
unset N150_TEST_RENKU_IP N150_TEST_RENKU_HCP N150_TEST_WINDOW N150_TEST_VA_TRANSFER
export N150_TEST_TIMELINE=only N150_TIMELINE_SOAK=1 N150_TIMELINE_SECONDS=${N150_TIMELINE_SECONDS:-45}
export N150_TIMELINE_O2=${N150_TIMELINE_O2:-1}
if [[ -n ${N150_SOAK_REPORT:-} ]]; then
    mkdir -- "$N150_SOAK_REPORT"
    N150_SOAK_REPORT=$(realpath -e -- "$N150_SOAK_REPORT")
    export N150_SOAK_REPORT
fi
exec bash "$(dirname "$0")/check-direct.sh" "$@"
