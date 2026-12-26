#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run in a new temporary directory. Uses no installed OS headers or devices.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
root=$(realpath "$1")
run=$root/experiments/run002
intel=$root/src/add-ons/kernel/drivers/graphics/intel_extreme
bash "$here/prepare-probe-mock.sh" "$root"
test ! -e mock/vm/vm.h || exit 1
touch mock/vm/vm.h
cxx=g++
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing
        -fno-exceptions -fno-rtti -fstack-usage -fsanitize=undefined
        -fno-sanitize-recover=all -Imock -I"$run" -I"$run"/{kernel,owner,acpi,pci}
        -I"$root/headers/private/graphics/intel_extreme" -I"$intel")
"$cxx" "${flags[@]}" -c "$run/kernel/Run002Module.bcs0.cpp" -o probe.o
"$cxx" "${flags[@]}" -Dmain=n150_report_main -c "$run/kernel/n150-report.cpp" -o report.o
"$cxx" "${flags[@]}" -Dmain=n150_candidate_report_main -c "$run/kernel/n150-candidate-report.cpp" -o candidate.o
"$cxx" "${flags[@]}" "$here/route-host.cpp" probe.o report.o candidate.o \
   -Wl,--wrap=open -Wl,--wrap=read -Wl,--wrap=__read -Wl,--wrap=__read_chk \
   -Wl,--wrap=ioctl -Wl,--wrap=close -Wl,--wrap=sleep -Wl,--wrap=clock_gettime -o route-host
