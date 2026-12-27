#!/bin/bash
# SPDX-License-Identifier: MIT
# Run from this directory. Pass the TL12 Haiku-GPU root.
set -eu
src=$(realpath "$1")
cd "$(dirname "$0")"
run=$src/experiments/run002
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
g++ -std=c++17 -fno-access-control -Wno-invalid-offsetof -I"$src/tests/run002-vtd-native" -I"$src/tests/run002-mock" -I"$run" -I"$run"/{boot,kernel,owner,acpi,pci} -I"$src/headers/private/graphics/intel_extreme" layout.cpp -o "$work/layout"
"$work/layout"
