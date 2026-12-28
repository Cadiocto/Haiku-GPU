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
python3 -B - "$here" <<'PY'
from pathlib import Path
import sys
here=Path(sys.argv[1])
body=(here/'test-va-streams.sh').read_text()
start=body.index('ffmpeg -version |')
stop=body.index('python3 -B "$here/verify-clip.py" --controls',start)
section=body[start:stop]
# Only encode and verify the source clips here. Both VA consumers
# are built separately by the native component workflow.
for program in ('streams', 'transport'):
    call='./'+program+' clip.mkv "$codec" "$bits"'
    if section.count(call)!=1: raise SystemExit('unexpected consumer '+program)
    section=section.replace(call,'')
if any(line.lstrip().startswith('./') for line in section.splitlines()):
    raise SystemExit('unexpected consumer in encoder section')
Path('encode.sh').write_text(section)
PY
source ./encode.sh
(cd "$RUN002_CLIP_DIR" && sha256sum *.json *.mkv >SHA256SUMS)
