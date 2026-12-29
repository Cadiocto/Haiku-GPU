#!/bin/bash
# SPDX-License-Identifier: MIT
# A relocatable object with both consumers. Never a loadable service.
set -euo pipefail
export LC_ALL=C
object=${1:?private controls object}
readelf -h "$object" | grep -Eq 'Type: +REL '
readelf -h "$object" | grep -F 'Advanced Micro Devices X86-64'
nm -C "$object" >"$object.symbols"
grep -Fq ' T n150_media::compileMediaDelegation(' "$object.symbols"
grep -Eq ' [BD] n150_copy::gN150IrisIssuerTable$' "$object.symbols"
grep -Eq ' [BD] n150_media::gN150IssuerTable$' "$object.symbols"
grep -Fq ' T n150_media::compileMediaOwner(' "$object.symbols"
grep -Fq ' T n150_copy::compileIrisOwner(' "$object.symbols"
grep -Eq ' [BD] gN150RenderService$' "$object.symbols"
grep -Eq ' [BD] gN150VideoEngine$' "$object.symbols"
grep -Fq ' T n150_media::NativeVcsBinding::start(' "$object.symbols"
grep -Fq ' T n150_media::NativeVcsBinding::stop(' "$object.symbols"
grep -Fq ' T find_device' "$object.symbols"
grep -aFq 'generic/n150_offscreen_review/render_service/media_file/v1' "$object"
grep -aFq 'generic/n150_offscreen_review/iris_authority/v1' "$object"
grep -aFq 'generic/n150_offscreen_review/media_authority/v1' "$object"
grep -aFq 'renku/n150/vcs-grant/v1' "$object"
grep -aFq 'generic/dpc/v1' "$object"
if grep -aFq 'generic/n150_offscreen_review/render_service/v' "$object"; then exit 1; fi
echo 'PRIVATE_CONTROLS=PASS RELOCATABLE=1 INSTALL=0 OPEN=0 GPU=NOT_RUN'
