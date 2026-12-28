#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Recover only six pinned input files and the header. No target execution.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE PYTHONPATH
ulimit -c 0
repo=$(realpath -e "${1:?full Git checkout}")
media=$(realpath -e "${2:?extracted native-components/media}")
sha=8651ed25e5712256636a782c7545c795909b6afa
old=91520a3bfbbbc1c817cd31cc2e864ec1a26c94ab
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
cd "$t"
p=experiments/run002/evidence/TL15-COMPONENTS
m=experiments/run002/media
src=src/apps/mediaplayer/media_node_framework
mkdir reference current os
git -C "$repo" archive "$old" "$m" tests "$p" |tar xf - -C reference
git -C "$repo" archive "$sha" "$m" tests experiments/run002/render |tar xf - -C current
(cd reference && bash "$p/check.sh" | diff -u "$p/host.log" -)
echo 'PASS original TL15 experiment on the exact pre-integration inputs'
python3 -B - "$media" "$src" <<'PY'
from pathlib import Path
import hashlib,sys,tarfile
media,src=map(Path,sys.argv[1:])
known={str(src/name) for name in ('NodeManager.cpp','NodeManager.h','PlaybackManager.cpp',
      'video/VideoConsumer.cpp','video/VideoConsumer.h','video/VideoProducer.cpp','video/Run002PresentWindow.h')}
with tarfile.open(media/'MediaPlayer-source.tar.gz','r:gz') as t:
    assert len(set(t.getnames()))==len(t.getnames())
    for line in (media/'PLAYER-SOURCES.sha256').read_text().splitlines():
        h,name=line.split('  ')
        known.remove(name)
        member=t.getmember(name)
        assert member.isfile() and member.size<2**20
        data=t.extractfile(member).read()
        assert hashlib.sha256(data).hexdigest()==h
        p=Path('os')/name
        p.parent.mkdir(parents=True,exist_ok=True)
        p.write_bytes(data)
assert not known
PY
header="$src/video/Run002PresentWindow.h"
if [[ ${3:-} == --baseline ]]; then
	git -C "$repo" show "85d9fb05033a3eac6c7affdb2fb9611f76644d0f:$m/present-window.patch" > actual.patch
	cmp "os/$header" "reference/$m/Run002PresentWindow.h"
else
	cp "current/$m/present-window.patch" actual.patch
	cmp "os/$header" "current/$m/Run002PresentWindow.h"
fi
(cd os && git apply --whitespace=nowarn -R "$t/actual.patch")
# The original pinned hashes are checked by test-player.sh after reversal.
(cd os && git apply --whitespace=error-all "$t/actual.patch" &&
	sha256sum --quiet -c "$media/PLAYER-SOURCES.sha256" &&
	git apply --whitespace=nowarn -R "$t/actual.patch")
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all)
compile() {
	"${CXX:-g++}" "${flags[@]}" current/tests/run002_present_window.cpp -o timing
}
expect_assert() {
	local expected=$1 rc=0
	shift
	"$@" >rejection.log 2>&1 || rc=$?
	test "$rc" = 134 && grep -Fq "$expected" rejection.log || { cat rejection.log; exit 1; }
	echo "PASS original header rejected by $expected"
}
cp "reference/$m/Run002PresentWindow.h" "current/$m/"
compile
expect_assert queueTimeTests ./timing
# Isolate the header effect with the same current consumer in both tests.
expect_assert queueHorizonTests bash "current/$m/test-player.sh" "$t/os" --methods-only
if [[ ${3:-} == --baseline ]]; then
	echo 'PASS old artifact reproduces both failures'
	exit 0
fi
cp "os/$header" "current/$m/"
compile
./timing
bash "current/$m/test-player.sh" "$t/os"
echo 'PASS source replay using six restored RenkuOS files and the actual component header'
