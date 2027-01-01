#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 -B -W error::SyntaxWarning "$here/prepare.py" "$tmp"
python3 -B -W error::SyntaxWarning "$here/kernel-package.py" "$tmp"
build() {
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -pthread -O1 -g \
        -fsanitize=undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
        -I"$tmp" -I"$tmp/headers/private/kernel" "$here/console-host.cpp" "$@" -o "$tmp/gop"
}
unsafe() {
    local rc=0
    timeout 15 "$tmp/gop" "$1" || rc=$?
    printf 'GOP %s %s rc=%s expected=%s\n' "$3" "$1" "$rc" "$2"
    test "$rc" = "$2"
}
build -DOLD=1
unsafe glyph 86 pinned
unsafe clone 87 pinned
unsafe vector 88 pinned
unsafe kdl 89 pinned
unsafe scalar 90 pinned
unsafe history 91 pinned
build
for mode in glyph clone vector scalar cursor fill timeout stale kdl mode shutdown no-service \
    history late mirror mirror-late revoke partial-gop partial physical ranges mark-first mark-last changed rebind exhaust closing \
    ggtt-base ggtt-history ggtt-before-bind ggtt-before-permit ggtt-cap ggtt-managed ggtt-failure ggtt-revoke \
    ggtt-mark-first ggtt-mark-last; do
    timeout 15 "$tmp/gop" "$mode"
done
build -DBAD_GLYPH=1
unsafe glyph 86 mutation
build -DBAD_CLONE=1
unsafe clone 87 mutation
build -DBAD_VECTOR=1
unsafe vector 88 mutation
build -DBAD_KDL=1
unsafe kdl 89 mutation
build -DBAD_SCALAR=1
unsafe scalar 90 mutation
build -DBAD_HISTORY=1
unsafe history 91 mutation
build -DBAD_REVOKE=1
unsafe revoke 92 mutation
build -DBAD_MAP=1
unsafe partial-gop 93 mutation
# Candidate-only local publication helper. No external trigger or device.
build -DN150_DESKTOP_SESSION
for mode in passive passive-revoke passive-share return-early return-confirmed return-failed return-share return-remap return-race ram-faults ram-early ram-confirmed ram-cancel ram-release ram-live ram-live-revoke; do
    timeout 15 "$tmp/gop" "$mode"
done
