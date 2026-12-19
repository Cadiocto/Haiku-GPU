#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
os=$(cd "${1:?pass disposable RenkuOS source tree}" && pwd)
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
parent="$os/src/add-ons/kernel/generic"
dst="$parent/n150_offscreen_review"
test ! -e "$dst"
mkdir "$dst"
cp "$src"/*.h "$src"/{PinnedCopyMemory,CopyJob,BcsDispatch}.cpp "$dst/"
cp "$src"/kernel/{Jamfile,Run002Module.cpp,Run002Probe.h,Run002Report.h,ProbeDmar.h,Run002ReportDriver.cpp,ProbePolicy.h,n150-report.cpp} "$src/acpi/Run002DmarSnapshot.h" "$dst/"
cp "$src/../../headers/private/graphics/intel_extreme/N150Layout.h" "$dst/"
printf '\nSubInclude HAIKU_TOP src add-ons kernel generic n150_offscreen_review ;\n' >>"$parent/Jamfile"
