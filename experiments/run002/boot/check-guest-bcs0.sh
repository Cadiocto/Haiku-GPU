#!/bin/bash
# SPDX-License-Identifier: MIT
# Strict USB-only OVMF/TCG foreign-GPU negative control.
# This script is never run against a physical device or GPU.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
iso=$(realpath "${1:?usage: check-guest-bcs0.sh ISO QEMU_ROOT BFS_SHELL valid EMPTY_DIR usb}")
qroot=$(realpath "${2:?pass extracted QEMU root}")
bfs=$(realpath "${3:?pass host bfs_shell}")
expected=${4:?expected mode must be valid}
out=$(realpath "${5:?pass an existing empty output directory}")
transport=${6:?explicit usb transport is mandatory}
[[ "$expected" == valid && "$transport" == usb ]] || {
	echo "BCS0 negative control requires valid mode and explicit USB transport" >&2
	exit 64
}
[[ "$out" =~ ^/[a-zA-Z0-9._/-]+$ ]]
test -d "$out" && test -z "$(ls -A "$out")"
test -x "$qroot/usr/bin/qemu-system-x86_64"
test -s "$qroot/usr/share/OVMF/OVMF_CODE_4M.fd"
test -s "$qroot/usr/share/OVMF/OVMF_VARS_4M.fd"
test -s "$qroot/usr/share/seabios/vgabios-stdvga.bin"
test -s "$qroot/usr/share/qemu/kvmvapic.bin"
test -x "$bfs"

mkdir -p "$out/roms"
ln -sf "$qroot/usr/share/seabios/vgabios-stdvga.bin" "$out/roms/vgabios-stdvga.bin"
ln -sf "$qroot/usr/share/qemu/kvmvapic.bin" "$out/roms/kvmvapic.bin"
cp --reflink=auto "$iso" "$out/guest.img"
cp "$qroot/usr/share/OVMF/OVMF_VARS_4M.fd" "$out/vars.fd"
mkfifo "$out/ctl"
exec 8<>"$out/ctl"
export LD_LIBRARY_PATH="$qroot/usr/lib/x86_64-linux-gnu"

# q35 standard VGA is deliberately foreign to Intel 46D4. No IGD device,
# PCI passthrough, or fabricated 8086:46D4 identity is supplied.
"$qroot/usr/bin/qemu-system-x86_64" -L "$out/roms" \
	-machine q35,accel=tcg -cpu qemu64 -m 2048 -smp 2 -vga std \
	-drive "if=pflash,format=raw,readonly=on,file=$qroot/usr/share/OVMF/OVMF_CODE_4M.fd" \
	-drive "if=pflash,format=raw,file=$out/vars.fd" \
	-device qemu-xhci \
	-drive "if=none,id=live,format=raw,file=$out/guest.img" \
	-device usb-storage,drive=live,bootindex=1 \
	-nic none -display none -serial "file:$out/serial.log" \
	-monitor stdio -no-reboot <&8 >"$out/qemu.log" 2>&1 &
vm=$!
trap 'kill "$vm" 2>/dev/null || true' EXIT

for i in {1..75}; do
	kill -0 "$vm"
	if grep -aFq "efi_boot_inventory=valid records=" "$out/guest.img" \
		&& grep -aFxq "capture=complete" "$out/guest.img"; then
		break
	fi
	sleep 2
done
grep -aFq "efi_boot_inventory=valid records=" "$out/guest.img"
grep -aFxq "capture=complete" "$out/guest.img"
sleep 8
printf 'system_powerdown\n' >&8
for i in {1..20}; do kill -0 "$vm" 2>/dev/null || break; sleep 1; done
if kill -0 "$vm" 2>/dev/null; then printf 'quit\n' >&8; fi
wait "$vm" || true

bash "$here/../kernel/extract-anyboot-test.sh" "$out/guest.img" "$bfs" "$out" --after-boot
report="$out/RENKU-N150-RUN002.txt"
python3 "$here/verify-guest-report-bcs0.py" "$report"
cp "$report" "$out/BCS0-GUEST-REPORT.txt"
sha256sum "$iso" | tee "$out/ISO-SHA256.txt"
printf 'CP37D_QEMU_OVMF_USB_FOREIGN_GPU=PASS\n'
