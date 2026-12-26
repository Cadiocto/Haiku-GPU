#!/bin/bash
# SPDX-License-Identifier: MIT
# Apply only to the pinned, disposable experimental RenkuOS build tree.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
os=$(cd "${1:?pass disposable RenkuOS source}" && pwd)
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
patch="$here/renku-efi-inventory.patch"
git -C "$os" apply --check --whitespace=error-all "$patch"
git -C "$os" apply "$patch"

# Apply the rendering consumer only to the exact pinned disposable checkout.
appserver_patch="$here/n150-render-appserver.patch"
git -C "$os" apply --check --whitespace=error-all "$appserver_patch"
git -C "$os" apply "$appserver_patch"
drawing="$os/src/servers/app/drawing"
cp "$here/../render/RenderAbi.h" "$drawing/RenderAbi.h"
cp "$here/../app_server/N150RenderAdapter.h" "$drawing/N150RenderAdapter.h"
cp "$here/../app_server/N150RenderAdapter.cpp" "$drawing/N150RenderAdapter.cpp"
cp "$here"/../app_server/{N150TiledRenderer.h,N150TiledRenderer.cpp,N150ScreenDamage.cpp,Run002StageTile.h,Run002FrameClock.h} "$drawing/"
