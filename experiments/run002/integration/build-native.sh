#!/bin/bash
# SPDX-License-Identifier: MIT
# Run as a separate, serialized host step. Never reuse the Live checkout.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(cd "$here/../../.." && pwd -P)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
image=ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767
if (( $# != 2 )); then
	echo "usage: $0 FRESH_RENKU_CHECKOUT NEW_EVIDENCE_DIRECTORY" >&2
	exit 2
fi
os=$(cd "$1" && pwd -P)
out=$(realpath -m "$2")
if [[ $os == "$repo/os" || $os == "$repo" || $out == "$os" || $out == "$os/"* \
	|| $os == "$out/"* || -e $out ]]; then
	echo "Use a separate disposable source tree and a new external evidence directory." >&2
	exit 2
fi
mkdir -p "$out"
building=0
finish() {
	local code=$?
	trap - EXIT
	if (( building )) && [[ -f $os/generated.x86_64/component-dryrun.log ]]; then
		cp "$os/generated.x86_64/component-dryrun.log" "$out/" || code=1
	fi
	printf 'EXIT_CODE=%d\n' "$code" >>"$out/BUILD.txt"
	if (( code )); then
		printf 'NATIVE_COMPONENTS=FAIL\n' >>"$out/BUILD.txt"
	else
		printf 'NATIVE_COMPONENTS=PASS\n' | tee -a "$out/BUILD.txt"
	fi
	exit "$code"
}
trap finish EXIT
targets=(
	libn150_components.a
	'<driver>n150_render'
	'<driver>n150_buffer_lab'
	n150-render-client
	n150-buffer-lab-smoke
	libasdrawing.a
	app_server
	n150-surface-check
	n150-area-check
)
candidate=$(git -C "$repo" rev-parse HEAD)
{
	printf 'CANDIDATE_SHA=%s\n' "$candidate"
	printf 'RENKUOS_REQUIRED=%s\nCOMPILER=%s\n' "$pin" "$image"
	printf 'TARGET=%s\n' "${targets[@]}"
	printf 'IMAGE=EXCLUDED\nHARDWARE=UNTESTED\nTARGET_PROGRAMS_EXECUTED=0\n'
} >"$out/BUILD.txt"
test "$(git -C "$os" rev-parse --show-toplevel)" = "$os"
test "$(git -C "$os" rev-parse HEAD)" = "$pin"
changes=$(git -C "$os" status --porcelain --untracked-files=all)
test -z "$changes"
printf 'RENKUOS_SOURCE_SHA=%s\nRENKUOS_WORKTREE=clean\n' "$pin" >>"$out/BUILD.txt"
test ! -e "$os/generated.x86_64"
for tool in docker python3 readelf ar nm objdump; do command -v "$tool" >/dev/null; done
# Run the additional CPU checks against the clean pinned inputs.
bash "$here/qualify-host.sh" "$os" "$out"
python3 -B "$here/stage.py" "$os" "$out"
git -C "$os" diff --check
git -C "$os" diff --stat >"$out/source-diff.txt"
(cd "$os" && sha256sum --quiet -c "$out/STAGED.sha256")

# Only this clean, second RenkuOS checkout is mounted. The compiler never
# receives the repository, primary source tree, credentials or Live outputs.
building=1
docker run --rm -i -v "$os:/src" -w /src -e HOME=/tmp -e TERM=dumb \
	-e GIT_CONFIG_COUNT=1 -e GIT_CONFIG_KEY_0=safe.directory -e GIT_CONFIG_VALUE_0=/src \
	"$image" bash -euo pipefail -s -- "${targets[@]}" <<'BUILD' 2>&1 | tee "$out/container.log"
mkdir generated.x86_64
cd generated.x86_64
../configure --cross-tools-prefix /tools/cross-tools-x86_64/bin/x86_64-unknown-haiku- \
	--distro-compatibility default
jam -n "$@" >component-dryrun.log 2>&1 || { tail -100 component-dryrun.log; exit 1; }
for unit in NativeRenderService NativeRenderDriver BufferLabDriver CopyJob \
	Run002Rcs FrameRing NativeFrameArena NativeFrameRoute NativeVtdImage NativeRcsGgtt NativeRcsDma NativeRcsWindow PinnedRcsMemory PinnedAddressSpace PpgttAddressSpace \
	N150RenderAdapter N150TiledRenderer N150ScreenDamage NativeAreaCheck NativeSurfaceCheck UserRcsImage; do
	grep -Fq "$unit.cpp" component-dryrun.log || { echo "missing dry-run unit $unit"; exit 1; }
done
if grep -E 'CandidateBootExercise\.cpp|Run002Module\.cpp|Run002ReportDriver\.cpp|@minimum-anyboot' component-dryrun.log; then
	echo 'Unexpected boot, probe or image target in component run.' >&2
	exit 1
fi
# Report independent compiler failures from every requested target.
jam -j4 "$@"
BUILD
(cd "$os" && sha256sum --quiet -c "$out/STAGED.sha256")
python3 -B "$here/verify.py" "$os/generated.x86_64" "$out"
printf '%s\n' "${targets[@]}" | sed 's/^<driver>//' | sort >"$out/JAM-TARGETS.txt"
awk -F/ '{print $NF}' "$out/OUTPUTS.sha256" | sort >"$out/ELF-TARGETS.txt"
sort -cu "$out/JAM-TARGETS.txt"
cmp "$out/JAM-TARGETS.txt" "$out/ELF-TARGETS.txt"
(cd "$os/generated.x86_64" && sha256sum --quiet -c "$out/OUTPUTS.sha256")
(cd "$out" && sha256sum --quiet -c OUTPUTS.sha256)

# Only after every isolated output passed its own unmodified checks.
bash "$here/build-media.sh" "$os" "$out/media"
printf 'NATIVE_MEDIA_LINK=PASS\n' >>"$out/BUILD.txt"
