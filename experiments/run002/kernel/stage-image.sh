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
printf 'HAIKU_REVISION = "%s" ;\nRENKUOS_BUILD = "N150RUN002ProbeV5" ;\n' "$rev" >>"$os/build/jam/UserBuildConfig"
cat "$self/capture-boot.sh" >>"$os/data/config/boot/UserBootscript"
# These must live in haiku.hpkg, not loose in system/ where packagefs hides
# them. Do not change packaging of the working RC2 image.
sed -i '/^SYSTEM_BIN = /a\	n150-report\n\tn150-buffer-lab-smoke' "$os/build/jam/images/definitions/minimum"
sed -i '/^[[:space:]]*libbe\.so$/a\			libgame.so\n			libmedia.so\n			libscreensaver.so' "$os/build/jam/images/definitions/minimum"
sed -i '/^[[:space:]]*vesa\.accelerant$/a\		intel_extreme.accelerant\n		intel_extreme_n150.accelerant' "$os/build/jam/images/definitions/minimum"
sed -i '/^[[:space:]]*vesa$/a\		intel_extreme' "$os/build/jam/images/definitions/minimum"
sed -i '/^AddFilesToPackage add-ons kernel generic :/a\	n150_offscreen_review\n\tn150_display_owner' "$os/build/jam/packages/Haiku"
sed -i '/^AddDriversToPackage misc :/a\	<driver>n150_run002\n\t<driver>n150_buffer_lab' "$os/build/jam/packages/Haiku"
sed -i '/launch \/bin\/sh ~\/config\/settings\/boot\/UserBootscript/a\	\ton initial_volumes_mounted' "$os/data/launch/user"
