#!/bin/bash
# SPDX-License-Identifier: MIT
# Optional argument is RenkuOS headers/os/drivers/PCI.h at 1bc93cc8.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=experiments/run002
t=tests/run002-iris
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
(cd "$w" && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h -) < "$d/boot/renku-efi-inventory.patch"
flags=(-std=c++17 -Wall -Wextra -Werror -O2 -fno-exceptions -fno-rtti
    -fsanitize="${SANITIZE:-undefined}" -fno-sanitize-recover=all -fno-omit-frame-pointer -no-pie
    -DN150_DESKTOP_LIVE_PORTS -DN150_DESKTOP_MEDIA_FILE -DN150_DESKTOP_VCS -DN150_DESKTOP_SESSION -DN150_DESKTOP_RCS -DN150_DESKTOP_IRIS -DN150_DESKTOP_IRIS_PORT
    -Itests/run002-vtd-native -Itests/run002-mock -I"$d/kernel" -I"$d" -I"$d/boot"
    -I"$d/media" -I"$d/owner" -I"$d/acpi" -I"$d/pci" -I"$d/render" -Itests/run002-buffer-lab
    -I"$w/headers/private/kernel")
if (( $# )); then
    test "$#" = 1
    test "$(git hash-object "$1")" = 0d38df0d5dce80adc56388d1e18ef3d247a01e43
    # Keep the separate VT-d fixture's abbreviated pci_info intact.
    sed -n '/^typedef struct pci_info {/,/^} pci_info;/p' "$1" |
        sed 's/pci_info/MeasuredPci/g' > "$w/PciInfo.inc"
    flags+=(-DN150_PCI_RECORD -I"$w")
fi
"${CXX:-g++}" "${flags[@]}" "$t/measurements.cpp" -o "$w/measurements"
"$w/measurements"
"${CXX:-g++}" "${flags[@]}" -UN150_DESKTOP_VCS -UN150_DESKTOP_MEDIA_FILE "$t/bootstrap.cpp" -o "$w/bootstrap"
"$w/bootstrap"
