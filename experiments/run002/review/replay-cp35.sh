#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# CP35 baseline replay. All paths are anchored to this script or CP35_REFERENCE_KIT.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
here=$(cd "$(dirname "$0")" && pwd)
base=6ad37a384037100e5f5d0fbecedf7a82af5bf10c

kit=\${CP35_REFERENCE_KIT:-}
if [[ -z "$kit" ]]; then
    for candidate in "$here/reference-kit" "$here/../../reference-kit" \
        "$here/../../../reference-kit"; do
        if [[ -s "$candidate/evidence/blobs-cp35.tsv" \
            && -s "$candidate/review/R17-ledger.patch" ]]; then
            kit=$(cd "$candidate" && pwd)
            break
        fi
    done
fi
if [[ -z "$kit" || ! -s "$kit/evidence/blobs-cp35.tsv" \
    || ! -s "$kit/review/R17-ledger.patch" ]]; then
    echo "CP35 replay assets NOT_FOUND: set CP35_REFERENCE_KIT to extracted reference-kit/" >&2
    exit 2
fi
manifest="$kit/evidence/blobs-cp35.tsv"
review="$kit/review"
for input in R17-ledger.patch R17-prior-fixtures.patch ledger-before.txt ledger-after.txt prior-model.txt; do
    test -s "$review/$input" || { echo "missing review asset: $review/$input" >&2; exit 2; }
done
if [[ $# == 1 && "$1" == --check-paths ]]; then
    python3 - "$manifest" <<'PY'
from pathlib import Path
import re,sys
rows=Path(sys.argv[1]).read_text(encoding="ascii").splitlines()
if len(rows)!=221: raise SystemExit(f"expected 221 manifest entries, got {len(rows)}")
seen=set()
for row in rows:
    sha,path=row.split("\t")
    if not re.fullmatch(r"[0-9a-f]{40}",sha) or not path or path in seen:
        raise SystemExit("malformed/duplicate CP35 manifest row")
    seen.add(path)
print(f"CP35_PATHS_OK manifest_entries={len(rows)} review_inputs=5")
PY
    exit 0
fi
mode=git
repo_root=
src=
if [[ $# == 2 && "$1" == --dir ]]; then
    mode=directory
    src=$(cd "$2" && pwd)
elif [[ $# != 0 ]]; then
    echo "Usage: replay-cp35.sh [--check-paths | --dir exported-files]" >&2
    exit 2
fi
if [[ "$mode" == git ]]; then
    repo_root=$(git rev-parse --show-toplevel 2>/dev/null) || {
        echo "NOT_RUN: git baseline mode requires a repository worktree or use --dir" >&2
        exit 3
    }
fi
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
printf 'reference=%s input=%s\n' "$base" "$mode"
python3 --version
git --version
"\${CXX:-g++}" --version | sed -n 1p
python3 - "$manifest" "$tmp/tree" "$base" "$mode" "\${src:-.}" "$repo_root" <<'PY'
from pathlib import Path
import subprocess as sp,sys,re
manifest,dst,base,mode,src,repo_root=sys.argv[1:]
tree=Path(dst); source=Path(src).resolve()
lines=Path(manifest).read_text(encoding="ascii").splitlines()
if len(lines)!=221: sys.exit("unexpected input count")
seen=set()
for line in lines:
    expected,filename=line.split("\t"); p=Path(filename)
    if p.is_absolute() or ".." in p.parts or p in seen or not re.fullmatch("[a-f0-9]{40}",expected):
        sys.exit("unexpected manifest entry")
    seen.add(p)
    if mode=="git":
        data=sp.check_output(["git","-C",repo_root,"cat-file","blob",base+":"+filename])
    else:
        f=source/p
        if not f.is_file() or f.is_symlink() or source not in f.resolve().parents:
            sys.exit("invalid file: "+filename)
        data=f.read_bytes()
    actual=sp.check_output(["git","hash-object","--stdin"],input=data).decode().strip()
    if actual!=expected: sys.exit("blob mismatch: "+filename)
    out=tree/p; out.parent.mkdir(parents=True,exist_ok=True); out.write_bytes(data)
print("frozen input blobs matched:",len(seen))
PY
cd "$tmp/tree"
echo "--- baseline / no patch ---"
git apply --check "$review/R17-ledger.patch"
git apply --check "$review/R17-prior-fixtures.patch"
bash experiments/run002/run-host-tests.sh
echo "baseline host exit=0"
echo "--- only the new ledger tests against old classifier ---"
git apply --include=tests/run002_candidate_ledger_r17.py "$review/R17-ledger.patch"
rc=0
python3 -B tests/run002_candidate_ledger_r17.py > "$tmp/before" || rc=$?
test "$rc" = 1
diff -u "$review/ledger-before.txt" "$tmp/before"
tail -1 "$tmp/before"
echo "--- local trial / both TL patches ---"
git apply --exclude=tests/run002_candidate_ledger_r17.py "$review/R17-ledger.patch"
git apply "$review/R17-prior-fixtures.patch"
python3 -B tests/run002_candidate_ledger_r17.py > "$tmp/after"
diff -u "$review/ledger-after.txt" "$tmp/after"
tail -1 "$tmp/after"
python3 -B experiments/run002/kernel/classify-candidate.py experiments/run002/evidence/R17-USB-QEMU.txt
bash experiments/run002/run-host-tests.sh | tee "$tmp/combined.log"
grep '^PASS mock=' "$tmp/combined.log" > "$tmp/observed"
grep '^PASS mock=' "$review/prior-model.txt" > "$tmp/expected"
test "$(wc -l < "$tmp/expected")" = 7
diff -u "$tmp/expected" "$tmp/observed"
git apply --check --reverse "$review/R17-prior-fixtures.patch"
git apply --check --reverse "$review/R17-ledger.patch"
echo "combined host exit=0; all seven independent simulated refusals observed"
echo "Linux host only. No target build, QEMU boot, laptop, firmware, or GPU activity."
