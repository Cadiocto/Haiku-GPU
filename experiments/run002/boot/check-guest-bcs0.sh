#!/bin/bash
# SPDX-License-Identifier: MIT
# Boots a disposable raw copy in TCG; no physical disk, host mount or network.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
iso=$(realpath "${1:?pass disposable base image}")
qroot=$(realpath "${2:?pass extracted QEMU root}")
bfs=$(realpath "${3:?pass host bfs_shell}")
expected=${4:?expected valid/missing}
case "$expected" in valid|missing) ;; *) exit 64;; esac
out=$(realpath "${5:?pass empty test directory}")
transport=${6:-ide}
[[ "$transport" == usb ]] || { echo "BCS0 QEMU qualification requires USB boot" >&2; exit 64; }
case "$transport" in
	ide) disk=(-drive "if=ide,format=raw,file=$out/guest.img" -boot order=c) ;;
	usb) disk=(-device qemu-xhci -drive "if=none,id=live,format=raw,file=$out/guest.img"
		   -device usb-storage,drive=live,bootindex=1) ;;
	*) exit 64 ;;
esac
[[ "$out" =~ ^/[a-zA-Z0-9._/-]+$ ]]
test -d "$out" && test -z "$(ls -A "$out")"
mkdir -p "$out/roms"
ln -sf "$qroot/usr/share/seabios/vgabios-stdvga.bin" "$out/roms/vgabios-stdvga.bin"
ln -sf "$qroot/usr/share/qemu/kvmvapic.bin" "$out/roms/kvmvapic.bin"
cp --reflink=auto "$iso" "$out/guest.img"
cp "$qroot/usr/share/OVMF/OVMF_VARS_4M.fd" "$out/vars.fd"
mkfifo "$out/ctl"
exec 8<>"$out/ctl"
export LD_LIBRARY_PATH="$qroot/usr/lib/x86_64-linux-gnu"
"$qroot/usr/bin/qemu-system-x86_64" -L "$out/roms" -machine q35,accel=tcg -cpu qemu64 -m 2048 -smp 2  -drive "if=pflash,format=raw,readonly=on,file=$qroot/usr/share/OVMF/OVMF_CODE_4M.fd"  -drive "if=pflash,format=raw,file=$out/vars.fd"  "${disk[@]}" -nic none  -display none -serial "file:$out/serial.log" -monitor stdio -no-reboot <&8 >"$out/qemu.log" 2>&1 &
vm=$!
trap 'kill "$vm" 2>/dev/null || true' EXIT
for i in {1..75}; do
	kill -0 "$vm"
	if grep -aFq "efi_boot_inventory=$expected records=" "$out/guest.img" \
		&& grep -aFxq "capture=complete" "$out/guest.img"; then break; fi
	sleep 2
done
grep -aFq "efi_boot_inventory=$expected records=" "$out/guest.img"
grep -aFxq "capture=complete" "$out/guest.img"
sleep 8 # allow BFS file creation/rename to commit before powerdown
printf 'system_powerdown\n' >&8
for i in {1..20}; do kill -0 "$vm" 2>/dev/null || break; sleep 1; done
if kill -0 "$vm" 2>/dev/null; then printf 'quit\n' >&8; fi
wait "$vm" || true
bash "$here/../kernel/extract-anyboot-test.sh" "$out/guest.img" "$bfs" "$out" --after-boot
report="$out/RENKU-N150-RUN002.txt"
grep -E "^efi_boot_inventory=${expected} records=[0-9]+ bytes=[0-9]+ authority=none$" "$report"
# Stock-display boot intentionally excludes the experimental submit driver.
grep -E '^pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0 ' "$report"
if grep -q '^candidate_execution=' "$report"; then
	grep -E '^candidate_execution=NOT_RUN$|^candidate_execution=BLOCKED([[:space:]]|$)' "$report"
fi
grep -E '^(submission_enabled=0 hardware_acceleration_tested=0|probe_only submission_enabled=0 see_candidate_execution=1) blocker_code=[0-9]+$' "$report"
if [[ "$transport" == usb ]]; then
	grep -E '^platform_v2=loaded modules=7f live_usb=1 ' "$report"
	grep -Fx 'candidate_execution=NOT_RUN' "$report"
	grep -Fx 'candidate_masks submitted_mask=0 verified_mask=0' "$report"
fi
grep -Fx 'capture=complete' "$report"
grep -Fx 'n150_report_exit=0' "$report"
grep -Fx 'candidate_report_exit=0' "$report"
grep -Fx 'candidate_execution=NOT_RUN' "$report"
grep -Fx 'candidate_masks submitted_mask=0 verified_mask=0' "$report"
printf 'PASS: native guest imported only the expected handoff, with no BCS command\n'
