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
