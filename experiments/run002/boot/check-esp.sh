#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
iso=$(realpath "${1:?pass disposable image}")
fat=$(realpath "${2:?pass the host fat_shell}")
expected=$(realpath "${3:?pass freshly built EFI application}")
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
[[ "$out" =~ ^/[a-zA-Z0-9._/-]+$ ]]
read -r start end < <(python3 - "$iso" <<'PY'
import os, struct, sys
with open(sys.argv[1],"rb") as f:
    mbr=f.read(512)
    if len(mbr)!=512 or mbr[510:]!=b"\x55\xaa": raise SystemExit("not an MBR image")
    entries=[mbr[i:i+16] for i in range(446,510,16)]
    [(start,count)]=[struct.unpack_from("<II",e,8) for e in entries if e[4]==0xef]
    if not start or not count or (start+count)*512>os.fstat(f.fileno()).st_size:
        raise SystemExit("out-of-range ESP")
    print(start*512,(start+count)*512)
PY
)
printf 'ls /myfs/EFI/BOOT\ncp /myfs/EFI/BOOT/BOOTX64.EFI :%s/BOOTX64.EFI\nexit\n' "$out" 	| timeout 20 "$fat" --start-offset "$start" --end-offset "$end" "$iso"
cmp "$out/BOOTX64.EFI" "$expected"
printf 'PASS: EFI boot partition BOOTX64.EFI matches the compiled loader\n'
sha256sum "$expected"
LC_ALL=C grep -aFq '_boot_efi n150_gop_exit_v1' "$out/BOOTX64.EFI"
# Validate all packages on the same pristine image as the ESP check.
notices=()
if [[ -n ${TL17_NOTICES:-} ]]; then notices=(--notices "$TL17_NOTICES"); fi
python3 -B "$(dirname "$0")/check-live-closure.py" "$iso" "${notices[@]}"
