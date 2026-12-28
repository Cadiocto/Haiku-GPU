#!/usr/bin/env bash
# Run the repository's original host scripts with their exact historical inputs.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
kit=$(cd "$(dirname "$0")/.." && pwd)
suite=${1:-all}
case "$suite" in prepare|cp35|full|bcs0|all) ;; *) echo "choose prepare, cp35, full, bcs0 or all" >&2; exit 2 ;; esac
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
mkdir "$scratch/tree"
tar -xzf "$kit/build-source.tar.gz" -C "$scratch/tree"
cd tree
git init -q --initial-branch=offline-test
git index-pack --stdin < "$kit/history/host-baselines.pack"
probe=43a09ab4df7f9adf9d76eacb4461dc249a09bc44
cp35=6ad37a384037100e5f5d0fbecedf7a82af5bf10c
printf '%s\n%s\n' "$probe" "$cp35" >.git/shallow
test "$(git rev-parse "$probe^{tree}")" = 918512caa51016fd56c57797c8037d7ec4ae1e59
test "$(git rev-parse "$cp35^{tree}")" = 6701567d042e52fb7e02b303c06c967a1150ded2
git archive "$probe" >/dev/null
git archive "$cp35" >/dev/null
test -z "$(git remote)"
git -c core.filemode=true -c core.autocrlf=false add -f -A .
git ls-files -s | cmp "$kit/history/build.git" -
echo "PASS isolated historical inputs and snapshot $(git write-tree)"
review=experiments/run002/review
(cd "$review" && sha256sum -c cp35-replay-inputs.tar.xz.sha256)
export CP35_REFERENCE_KIT="$scratch/ref35"
mkdir "$CP35_REFERENCE_KIT"
tar -xJf "$review/cp35-replay-inputs.tar.xz" -C "$CP35_REFERENCE_KIT"
bash "$review/replay-cp35.sh" --check-paths
case "$suite" in prepare) exit 0 ;; esac
if [[ $suite == cp35 || $suite == all ]]; then bash "$review/replay-cp35.sh"; fi
if [[ $suite == full || $suite == all ]]; then bash experiments/run002/run-host-tests.sh; fi
if [[ $suite == bcs0 || $suite == all ]]; then bash experiments/run002/run-bcs0-host-tests.sh; fi
echo "PASS Linux host suite $suite. No target execution."
