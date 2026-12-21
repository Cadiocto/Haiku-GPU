#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
file=${1:?pass staged UserBootscript}
capture=${2:?pass canonical capture script}
python3 - "$file" "$capture" <<'PY'
from pathlib import Path
import sys
boot,capture=(Path(x).read_text() for x in sys.argv[1:])
if boot.count(capture.rstrip()) != 1:
    raise SystemExit("capture block missing/duplicated")
if "n150-render" in capture or "NativeRender" in capture or "Rcs" in capture:
    raise SystemExit("non-BCS0 capture dependency")
if "/system/bin/n150-report" not in capture or "/system/bin/n150-candidate-report" not in capture:
    raise SystemExit("both read-only reports must be captured")
if "capture=complete" not in capture:
    raise SystemExit("missing capture completion marker")
print("BCS0_CAPTURE_CONTRACT=PASS")
PY
