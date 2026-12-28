#!/usr/bin/env bash
# Isolated static examination. Do not execute target binaries.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
kit=$(cd "$(dirname "$0")/.." && pwd)
if [[ -n ${TL17_KIT:-} ]]; then kit=$TL17_KIT; fi
[[ -f $kit/reference/actions.json ]] || { echo "Run the script from the extracted kit or set TL17_KIT to its absolute path." >&2; exit 2; }
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
artifact="$kit/reference/N150-native-components-17.zip"
echo "48d5b02d994cd32645bdd233ac5d19d28ed02ae8b34d844b313719bf075afd1e  $artifact" | sha256sum --quiet -c -
if [[ $# -eq 1 ]]; then
    root=$(cd "$1" && pwd)
else
    python3 -B "$kit/tools/check_snapshot.py" --export components17 "$tmp/repo" >/dev/null
    root=$tmp/repo
fi
scripts=$root/experiments/run002/integration
unzip -q "$artifact" -d "$tmp/files"
cd "$tmp/files/native-components"
grep -Fx 'CANDIDATE=ef86779c5d4745d4b69f1915fcad26a8b819fe33' ../source.txt
grep -Fx 'TREE=ea3f4279c53c3ab7b9bf3088f414bf2e41b7a264' ../source.txt
grep -Fx 'RUN_ID=52317349844' ../source.txt
grep -Fx 'NATIVE_COMPONENTS=PASS' BUILD.txt
grep -Fx 'NATIVE_MEDIA_LINK=PASS' BUILD.txt
grep -Fx 'TARGET_PROGRAMS_EXECUTED=0' BUILD.txt
sha256sum --quiet -c HOST.sha256 OUTPUTS.sha256
(cd media && sha256sum --quiet -c MEDIA.sha256 STREAMS.sha256 PLAYER.sha256 DECODER.sha256)
python3 -B - <<'PY'
from pathlib import Path
import tarfile, hashlib
for name,archive,count in [('DECODER','ffmpeg-plugin',39), ('PLAYER','MediaPlayer',7)]:
    rows=(Path('media')/(name+'-SOURCES.sha256')).read_text().splitlines()
    with tarfile.open('media/'+archive+'-source.tar.gz','r:gz') as f:
        seen=set()
        for row in rows:
            expected,key=row.split('  ',1)
            item=f.getmember(key)
            if key in seen or not item.isfile() or hashlib.sha256(f.extractfile(item).read()).hexdigest()!=expected:
                raise SystemExit('FAIL source '+key)
            seen.add(key)
        if len(seen)!=count:
            raise SystemExit('FAIL source count')
        print('PASS',name,'sources',len(seen))
PY
mkdir "$tmp/verified"
python3 -B "$scripts/verify.py" "$PWD" "$tmp/verified"
cmp OUTPUTS.sha256 "$tmp/verified/OUTPUTS.sha256"
cmp libn150_components.a.members "$tmp/verified/libn150_components.a.members"
test "$(wc -l < libn150_components.a.members)" -eq 14
python3 -B "$scripts/verify-media.py" "$PWD/media" --player --vld --decoder >"$tmp/verify.txt"
diff -u media/verify.txt "$tmp/verify.txt"
python3 -B "$scripts/check-streams.py" media/va-playback-host.log --require-transport --require-conversion >"$tmp/streams.txt"
diff -u media/va-streams.txt "$tmp/streams.txt"
cat "$tmp/streams.txt"
echo 'PASS 14 members, native target files and media symbols. Hardware NOT_RUN.'
