#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the exact SDK selection block. No network or real Docker calls.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
awk '/^mkdir sdk$/ {block=1} block && /^docker run / {exit} block {print}' \
    experiments/run002/rcs/ci-iris-cross.sh >"$work/branch"
cd "$work"
test "$(tail -1 branch)" = fi
mkdir bin
cat >bin/docker <<'MOCK'
#!/bin/bash
set -eu
[[ "$*" == *"--network=none"* && "$*" == *"/input.hpkg:ro"* && "$*" == *"package extract"* ]]
echo extract >>calls
MOCK
chmod +x bin/docker
export PATH="$PWD/bin:$PATH" GITHUB_ACTIONS=true RUNNER_TEMP="$PWD"
export GITHUB_RUN_ID=128 GITHUB_RUN_ATTEMPT=1 scratch="$PWD" sdk="$PWD/base.hpkg" image=fixture
echo pinned >base.hpkg
run_case() {
    rm -rf sdk
    bash -euo pipefail branch
}
run_case
d=iris-sdk-128-1
mkdir -p "$d/develop"
echo test >"$d/develop/checked"
sha256sum "$sdk" >"$d/source.sha256"
(cd "$d" && sha256sum develop/checked >headers.sha256)
run_case
cmp sdk/develop/checked "$d/develop/checked"
echo drift >>"$d/develop/checked"
if run_case 2>/dev/null; then exit 1; fi
echo test >"$d/develop/checked"
echo other >base.hpkg
if run_case >/dev/null 2>&1; then exit 1; fi
mv "$d" other
ln -s other "$d"
if run_case; then exit 1; fi
test "$(cat calls)" = extract
echo "PASS same-job SDK, missing export uses HPKG, header drift, HPKG drift and linked export refused"
