#!/bin/bash
# SPDX-License-Identifier: MIT
# Scale the stock host fixture to 60 seconds. Only the fixture lengths change.
set -euo pipefail
export PYTHONDONTWRITEBYTECODE=1 LC_ALL=C
source_tree=$(realpath -e "${1:?pass unpacked build tree}")
system=$(realpath -e "${2:?pass pinned renku-media}")
sdk=$(realpath -e "${3:?pass FFmpeg 7.1.6 SDK headers}")
out=$(realpath -m "${4:?pass fresh output directory}")
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
m=experiments/run002/media
mkdir -p experiments/run002 tests
cp -R "$source_tree/$m" "$m"
cp "$source_tree"/tests/{run002_playback_hd.cpp,run002_yuv_reference.h} tests/
python3 - <<'PY'
from pathlib import Path
base=Path('experiments/run002/media')
def edit(path,replacements):
    text=path.read_text()
    for before,after,count in replacements:
        assert text.count(before)==count,(path,before,text.count(before))
        text=text.replace(before,after)
    path.write_text(text)
edit(base/'fixtures-playback-hd.sh', [
    ('240 pictures in 242', '1800 pictures in 1802',1),
    ('duration=8','duration=60',2),
    ('-fs 10M','-fs 64M',1),('-eq 240','-eq 1800',1)])
edit(Path('tests/run002_playback_hd.cpp'), [('pts.size()==240','pts.size()==1800',1),
    ('387200','2883200',2)])
edit(base/'check-playback-hd.py',[('4410','37170',2),
     ('cursor + 240 - first','cursor + 1800 - first',1),
     ('387200','2883200',1),('2710400','20182400',1)])
PY
bash "$m/test-playback-hd.sh" "$system" "$sdk" "$out"
cp "$m/check-playback-hd.py" "$out/check-long.py"
sha256sum "$m"/{test-playback-hd.sh,fixtures-playback-hd.sh,check-playback-hd.py} tests/run002_playback_hd.cpp > "$out/inputs.sha256"
