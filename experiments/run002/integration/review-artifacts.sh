#!/bin/bash
# SPDX-License-Identifier: MIT
# Qualification of the archived control inputs before testing a new Live.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE
receipt=$1
evidence=experiments/run002/evidence
bash "$evidence/TL12-REPLAY/verify-components-6.sh" "$PWD" "$receipt/artifacts/components6.zip"
python3 -B "$evidence/TL11-104-REVIEW/replay/arguments.py" "$receipt/artifacts/diagnostics104.zip"
