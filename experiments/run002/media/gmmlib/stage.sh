#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
up=$(cd "${1:?pass pinned GmmLib checkout}" && pwd)
test "$(git -C "$up" rev-parse HEAD)" = 6ea2f1d66b7904ce004d940a5ed157e485066a52
git -C "$up" apply --check "$self/renku-posix.patch"
git -C "$up" apply "$self/renku-posix.patch"
