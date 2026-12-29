#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
g++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=undefined -fno-sanitize-recover=all -Itests/run002-vtd-native -Itests/run002-mock -I"$base" -I"$base"/{boot,kernel,owner,acpi,pci,media,app_server} -Itests/run002-m2 -DN150_DESKTOP_SESSION -DN150_M2_LIVE -DN150_TL17_LIVE '-DN150_TRACE_BUILD="0123456789abcdef0123456789abcdef01234567"' tests/run002-tl18/desktop-report.cpp -Wl,--wrap=ioctl -o "$work/n150-candidate-report"
python3 -B tests/run002-tl18/desktop-report.py "$work/n150-candidate-report"
