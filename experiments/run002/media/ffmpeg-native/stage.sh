#!/bin/bash
# SPDX-License-Identifier: MIT
# Patch the pinned disposable upstream FFmpeg tree, not the installed SDK.
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
ff=$(cd "${1:?pass FFmpeg n6.1.5 checkout}" && pwd)
test "$(git -C "$ff" rev-parse HEAD)" = a44ab44236a99ae26594fb3e14fe0c956210673d
git -C "$ff" apply --check "$self/renku-vaapi.patch"
git -C "$ff" apply "$self/renku-vaapi.patch"
