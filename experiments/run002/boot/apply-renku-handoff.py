#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""One-shot CP37-D Live transform after EFI inventory and GOP staging."""
import hashlib
from pathlib import Path
import subprocess
import sys

HERE = Path(__file__).resolve().parent
PIN = '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
LOADER = 'src/system/boot/loader/main.cpp'
VIDEO = 'src/system/boot/platform/efi/video.cpp'
EXIT = 'src/system/boot/platform/efi/arch/x86_64/arch_start.cpp'
PLATFORM = 'src/system/kernel/arch/x86/arch_platform.cpp'
MAIN = 'src/system/kernel/main.cpp'
HEADER = 'headers/private/kernel/boot/n150_efi_gop.h'
INPUTS = {
    LOADER: '9b90fd1c8ff87fff169a97e15e58ee13779a4759201eadc02b94583c668a85e3',
    VIDEO: '7c3adb52de45841cfd1d2c9d03042d0bd19a9b18f4c26f3be8ae314ae73f0f2f',
    EXIT: '4e9f1fd65e258c468829554d203d7d182c84ae68896086b522e083316a51be92',
    PLATFORM: '2941fc3445547cb8357bcb0dd6c10e6db3d705ccdb6c9f1ab020c7ea18a2a8e8',
    MAIN: '8ff848c2e9834752cd0a21beafaa43d2f0688725c212132abc1940a3b6e6a5ea',
    'headers/private/kernel/boot/n150_efi_message.h':
        '394e67f664238740a9845ee88dc70aacb6f13fd05b85df375c7d6d3afe5efcb4',
    'headers/private/kernel/boot/n150_efi_reservations.h':
        '5fa71d8753b6de234ed5cf831c24201c9f6baa6a1f12b383a316ce09624cace8',
}


def once(s, old, new):
    if s.count(old) != 1:
        raise SystemExit('GOP handoff anchor mismatch: ' + repr(old))
    return s.replace(old, new)


def loader(s):
    s = once(s, '''#	include <boot/n150_efi_message.h>
extern uint8_t* gN150EfiSlot;''', '''#	include <boot/n150_efi_gop.h>
extern uint8_t* gN150EfiSlot;
extern uint8_t* gN150GopSlot;''')
    s = once(s, '''			const int32 n150Offset = n150_efi::reserveSlot(gBootParams);''',
             '''			const bool n150Fresh = gBootParams.FindField(n150_efi::kField, NULL)
				== B_NAME_NOT_FOUND;
			const bool n150Reserved = n150_efi::reserveSlot(gBootParams) >= 0;
			const bool n150NewGop = n150Fresh && n150Reserved
				&& n150_efi::reserveGopSlot(gBootParams);
			// Look up both offsets after the last possible reallocation.
			const int32 n150Offset = n150_efi::slotOffset(gBootParams);
			const int32 n150Gop = n150_efi::gopSlotOffset(gBootParams);''')
    clear = '				memset(gN150EfiSlot, 0, sizeof(n150_efi::Inventory));'
    return once(s, clear, clear + '''
			gN150GopSlot = NULL;
			if (n150Gop >= 0) {
				uint8_t* slot = static_cast<uint8_t*>(buffer) + n150Gop;
				memset(slot, 0, sizeof(n150_efi::GopExit));
				if (n150NewGop && gN150EfiSlot != NULL)
					gN150GopSlot = slot;
			}''')


def video(s):
    return s + '''
#ifdef __x86_64__
// Sample the live GOP before the first attempt to exit Boot Services.
// No mode set, firmware call or physical access during the exit loop.
bool
n150_live_gop()
{
	if (sGraphicsOutput == NULL || sGraphicsOutput->Mode == NULL
		|| sGraphicsOutput->Mode->Info == NULL || gFrameBufferAliasOffset != 0)
		return false;
	const auto* mode = sGraphicsOutput->Mode;
	const auto frame = gKernelArgs.frame_buffer;
	return frame.enabled && mode->FrameBufferBase == frame.physical_buffer.start
		&& mode->FrameBufferSize == frame.physical_buffer.size
		&& mode->Info->HorizontalResolution == frame.width
		&& mode->Info->VerticalResolution == frame.height
		&& mode->Info->PixelsPerScanLine == 1200
		&& depth_from_mode_info(mode->Info) == 32;
}
#endif
'''


def exit_boot_services(s):
    s = once(s, '#include <boot/n150_efi_reservations.h>',
             '#include <boot/n150_efi_gop.h>')
    s = once(s, 'uint8_t* gN150EfiSlot = NULL;', '''uint8_t* gN150EfiSlot = NULL;
uint8_t* gN150GopSlot = NULL;
extern bool n150_live_gop();''')
    s = once(s, '	// Prepare to exit EFI boot services.', '''	const auto retained = gKernelArgs.frame_buffer;
	n150_efi::GopExit gop = {
		retained.physical_buffer.start, retained.physical_buffer.size,
		retained.width, retained.height, retained.bytes_per_row, retained.depth, 0, 0
	};
	const bool liveGop = gN150GopSlot != NULL && n150_efi::matchesGop(gop, retained)
		&& n150_live_gop();

	// Prepare to exit EFI boot services.''')
    return once(s, '''				descriptorSize, descriptorVersion))
			memcpy(gN150EfiSlot, &sInventory, sizeof(sInventory));
		gN150EfiSlot = NULL;
	}''', '''				descriptorSize, descriptorVersion)) {
			memcpy(gN150EfiSlot, &sInventory, sizeof(sInventory));
			// kernel_args is packed. Take an aligned, fresh copy.
			const auto finalFrame = gKernelArgs.frame_buffer;
			if (liveGop && n150_efi::matchesGop(gop, finalFrame)) {
				gop.reservations = sInventory.count;
				gop.exited = n150_efi::kGopExited;
				memcpy(gN150GopSlot, &gop, sizeof(gop));
			}
		}
		gN150EfiSlot = NULL;
	}
	gN150GopSlot = NULL;''')


def platform(s):
    s = once(s, '#	include <boot/n150_efi_message.h>',
             '#	include <boot/n150_efi_gop.h>\n#	include <N150GateKernel.h>')
    return once(s, '''	bootVolume.SetTo(args->boot_volume, args->boot_volume_size);
#ifdef __x86_64__
	// add_boot_item stores the pointer, not a copy. Do not retain loader memory.
	static n150_efi::Inventory sN150Inventory;
	if (n150_efi::importSlot(bootVolume, sN150Inventory)) {
		add_boot_item(N150_EFI_INVENTORY_ITEM, &sN150Inventory,
			sizeof(sN150Inventory));
	}
#endif''', '''#ifdef __x86_64__
	// Publish only owned storage. Inherit the actual GOP reservation, never
	// a list of free GPU addresses from the EFI physical memory inventory.
	static n150_efi::Inventory sN150Inventory;
	if (args->boot_volume_size > 0
		&& bootVolume.SetTo(args->boot_volume, args->boot_volume_size) == B_OK
		&& bootVolume.ContentSize() == args->boot_volume_size
		&& n150_efi::importSlot(bootVolume, sN150Inventory)
		&& add_boot_item(N150_EFI_INVENTORY_ITEM, &sN150Inventory,
			sizeof(sN150Inventory)) == B_OK) {
		size_t bytes = 0;
		const auto frame = args->frame_buffer;
		if (get_boot_item(N150_EFI_INVENTORY_ITEM, &bytes) == &sN150Inventory
			&& bytes == sizeof(sN150Inventory)
			&& n150_efi::importedGop(bootVolume, sN150Inventory, frame)
			&& n150_gate::exact(frame.physical_buffer.start, 4800 * 1920)
			&& n150_gate::get(n150_gate::state.gop) >= 0
			&& !(n150_gate::sample() & (n150_gate::Revoked | n150_gate::Unknown)))
			n150_gate::inheritGop(frame.physical_buffer.start, frame.physical_buffer.size);
	}
#else
	bootVolume.SetTo(args->boot_volume, args->boot_volume_size);
#endif''')


def stage(root):
    if (root / HEADER).exists():
        raise SystemExit('GOP handoff already staged')
    source = {}
    for name, digest in INPUTS.items():
        data = (root / name).read_bytes()
        if hashlib.sha256(data).hexdigest() != digest:
            raise SystemExit('GOP handoff input drift: ' + name)
        source[name] = data.decode()
    outputs = {name: transform(source[name]).encode() for name, transform in (
        (LOADER, loader), (VIDEO, video), (EXIT, exit_boot_services), (PLATFORM, platform))}
    outputs[HEADER] = (HERE / 'N150EfiGop.h').read_bytes()
    for name, data in outputs.items():
        (root / name).write_bytes(data)
        print('CP37D_GOP_HANDOFF', name, hashlib.sha256(data).hexdigest())


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit('usage: apply-renku-handoff.py DISPOSABLE_RENKUOS_CHECKOUT')
    root = Path(sys.argv[1]).resolve()
    if subprocess.check_output(['git', '-C', str(root), 'rev-parse', 'HEAD'],
                               text=True).strip() != PIN:
        raise SystemExit('GOP handoff requires RenkuOS ' + PIN)
    stage(root)
