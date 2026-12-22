#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run both production diagnostic CLIs against wrapped read-only device syscalls.
set -euo pipefail
repo=$(cd "$(dirname "$0")/../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$repo"
cxx=${CXX:-g++}
flags=(-std=c++17 -O2 -Wall -Wextra -Werror)
inc=(-Iexperiments/run002/kernel -Iexperiments/run002/owner -Iexperiments/run002)
"$cxx" "${flags[@]}" "${inc[@]}" -Dmain=n150_report_main \
	experiments/run002/kernel/n150-report.cpp -c -o "$work/n150-report.o"
"$cxx" "${flags[@]}" "${inc[@]}" -Dmain=n150_candidate_report_main \
	experiments/run002/kernel/n150-candidate-report.cpp -c -o "$work/n150-candidate-report.o"
nm -u "$work/n150-report.o" | grep -E ' (open|open64|read|__read|__read_chk|ioctl|close)(@.*)?"$work/diagnostic-open"
 | tee "$work/n150-report-imports.txt" || true
"$cxx" "${flags[@]}" "${inc[@]}" \
	tests/run002-probe-stack/test-diagnostic-open.cpp \
	"$work/n150-report.o" "$work/n150-candidate-report.o" \
	-Wl,--wrap=open -Wl,--wrap=read -Wl,--wrap=__read -Wl,--wrap=__read_chk \
	-Wl,--wrap=ioctl -Wl,--wrap=close \
	-o "$work/diagnostic-open"
"$work/diagnostic-open"
