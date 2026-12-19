#!/bin/bash
# SPDX-License-Identifier: MIT
# Changes a disposable source tree, never a mounted boot volume.
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$self/../../.." && pwd)
os=$(cd "${1:?pass disposable RenkuOS source checkout}" && pwd)
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test -f "$os/src/add-ons/kernel/generic/n150_offscreen_review/Jamfile"
test ! -e "$os/build/jam/UserBuildConfig"
rev=$(git -C "$os" describe --tags --match='hrev*' --abbrev=1 | sed 's/-g[0-9a-f]*$//;s/-/+/g')
[[ "$rev" =~ ^hrev[0-9]+([+][0-9]+)?$ ]]
! grep -q '^# Appended only to the separate RUN002' "$os/data/config/boot/UserBootscript"
cp -r "$repo/src" "$repo/headers" "$os/"
cp "$self/image-config.jam" "$os/build/jam/UserBuildConfig"
printf 'HAIKU_REVISION = "%s" ;\nRENKUOS_BUILD = "N150RUN002Probe" ;\n' "$rev" >>"$os/build/jam/UserBuildConfig"
cat "$self/capture-boot.sh" >>"$os/data/config/boot/UserBootscript"
