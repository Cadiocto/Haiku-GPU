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
mode=${7:-pristine}
[[ "$expected" == valid && "$transport" == usb && ( "$mode" == pristine || "$mode" == probes ) && $# -le 7 ]] || {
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
# The runner's bfs_shell needs its own libroot_build after the VM exits.
# Never propagate guest host library paths to the filesystem utility.
export LC_ALL=C
expected_sha=${GITHUB_SHA:-$(git -C "$here" rev-parse --verify 'HEAD^{commit}')}
[[ "$expected_sha" =~ ^[0-9a-f]{40}$ ]]
sha256sum "$iso" >"$out/ISO-SHA256.txt"
cmp "$iso" "$out/guest.img"
# Primary run must always exercise the exact, unmodified ISO. Only the
# explicitly requested secondary TCG run uses a private test harness.
if [[ "$mode" == probes ]]; then
    python3 -B "$here/media/guest_probes.py" prepare "$out/guest.img" "$bfs" "$expected_sha"
    sha256sum "$out/guest.img" >"$out/QEMU-PROBES-INPUT.sha256"
fi

# q35 standard VGA is deliberately foreign to Intel 46D4. No IGD device,
# PCI passthrough, or fabricated 8086:46D4 identity is supplied.
LD_LIBRARY_PATH="$qroot/usr/lib/x86_64-linux-gnu" "$qroot/usr/bin/qemu-system-x86_64" -L "$out/roms" \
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

# TCG and delayed BFS flushes can take several minutes under load.
# Raw strings are only a wakeup hint. The final gate rereads the file via BFS.
# The desktop probe is last. Six userspace commands may each take
# 60 seconds after the 120 second wait for primary capture. Budget the
# guest boot separately and search for the final marker first to avoid
# rereading the entire image three times on every unsuccessful poll.
budget=360
if [[ "$mode" == probes ]]; then budget=600; fi
started=$SECONDS
hint=0
while (( SECONDS - started < budget )); do
	kill -0 "$vm"
	if { [[ "$mode" == pristine ]] || grep -aFxq "probes=complete" "$out/guest.img"; } \
		&& grep -aFxq "capture=complete" "$out/guest.img" \
		&& grep -aFq "efi_boot_inventory=valid records=" "$out/guest.img"; then
		hint=1
		break
	fi
	sleep 2
done
printf 'QEMU_WAIT mode=%s elapsed_s=%u budget_s=%u marker_hint=%u\n' \
	"$mode" "$((SECONDS-started))" "$budget" "$hint"
sleep 8
printf 'system_powerdown\n' >&8
for i in {1..20}; do kill -0 "$vm" 2>/dev/null || break; sleep 1; done
if kill -0 "$vm" 2>/dev/null; then printf 'quit\n' >&8; fi
wait "$vm" || true
trap - EXIT
sha256sum -c "$out/ISO-SHA256.txt"

bash "$here/../kernel/extract-anyboot-test.sh" "$out/guest.img" "$bfs" "$out" --after-boot
report="$out/RENKU-N150-RUN002.txt"
python3 "$here/verify-guest-report-bcs0.py" "$report" "$expected_sha"
if [[ "$mode" == probes ]]; then
    python3 -B "$here/media/guest_probes.py" verify "$out/guest.img" "$bfs" "$expected_sha"
fi
cp "$report" "$out/BCS0-GUEST-REPORT.txt"
sha256sum "$report"
printf 'M2_GUEST_BUILD=%s\n' "$expected_sha"
printf 'CP37D_QEMU_OVMF_USB_FOREIGN_GPU=PASS\n'
