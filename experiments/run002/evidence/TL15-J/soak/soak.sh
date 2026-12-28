#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repo=${1:-.}
base=8651ed25e5712256636a782c7545c795909b6afa
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export TMPDIR="$work"
git -C "$repo" archive "$base" experiments/run002/media | tar xf - -C "$work"
cd "$work/experiments/run002/media"
echo "SOURCE $base"
sha256sum Run002SurfaceQueue.h Run002PresentWindow.h Run002YuvDisplay.h gmmlib/LinearSurface.h
g++ -dumpfullversion
g++ -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -I. "$here/surface-soak.cpp" -o "$work/check"
ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 "$work/check"
# The control headers exist only in the temporary export. Each independent
# defect must hit the expected assertion in the same test.
ulimit -c 0
python3 -B - "$here/surface-soak.cpp" "$work" <<'PY'
import pathlib,signal,subprocess,sys
source,work=sys.argv[1:]
header=pathlib.Path('Run002SurfaceQueue.h')
clean=header.read_text()
for name,old,new,expected in [
    ('early writer return','s.state=State::Discard;', 's.state=State::Free;', 'i.calls==calls+1'),
    ('retained read','s.state=State::Retained;', 's.state=State::Displayed;', 'q.copyBgra(i.key'),
    ('reused serial','fConfigured=fPaused=false;', 'fConfigured=fPaused=false; fSerial=0;', 'i.key.serial==issued'),
]:
    if clean.count(old)!=1:
        raise SystemExit('unexpected source')
    header.write_text(clean.replace(old,new))
    exe=work+'/control'
    subprocess.run(['g++','-std=c++17','-O1','-I.',source,'-o',exe],check=True)
    p=subprocess.run([exe],capture_output=True,text=True)
    if p.returncode!=-signal.SIGABRT or expected not in p.stderr:
        raise SystemExit(f'{name} rc={p.returncode} {p.stderr}')
    print(f'PASS negative control {name}: detected by {expected}')
PY
