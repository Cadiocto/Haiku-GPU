# RUN002 UEFI inventory qualification

stage.sh applies the reviewed patch only to the pinned disposable RenkuOS
source checkout. No installed system, firmware setting, RC2 graphics source,
or kernel-args ABI changes are made. The x86_64 EFI loader transfers only an
optional inventory of firmware-reserved and NVS spans from the memory map
accepted by ExitBootServices. The kernel copies the item into kernel-owned
memory. The root-only status ioctl reports validity, count and size, not actual
ranges. It grants no DMA authority.

Build @minimum-anyboot locally. Use check-esp.sh to compare BOOTX64.EFI from
the boot partition to the linked loader. Use check-guest.sh with the
disposable image, extracted OVMF/QEMU and host bfs_shell. It checks the guest
Desktop report, exact foreign-PCI rejection and zero submission without
mounting the installed RC2 volume.

Negative controls, in the same disposable lab:
1. Use replace-test-esp.py with the original V5 image as the fixture and a
   fresh output path to pair the old EFI binary with the patched kernel. It
   swaps both the MBR ESP and the ISO/El Torito copy.
2. Generate an alternate arch_start.cpp with make-incompatible-fixture.py.
   Temporarily substitute it in a private test checkout, build haiku-boot-cd.iso
   and restore the original source. Use its generated esp.image as the
   fixture for a second fresh image. The altered loader insists on getting
   EFI_INVALID_PARAMETER for the intentionally stale first key and completing
   the real retry; it then passes an incompatible version only to the
   inventory collector. Expected: the serial QA marker, no boot item, valid
   desktop boot and zero submission. The test mutation is never applied by
   normal staging or shipped in the candidate.
3. For the host replay use the review archive's 02-REPLAY-RU.md before
   applying additional project modifications. Guest tests are separate from
   synthetic EFI/KMessage tests.

No test here executes code on N150 or demonstrates firmware custody through
a dedicated DRHD takeover.

For the opt-in candidate, stage the full boot capture before running
`owner/select-candidate-live.sh`. The selection refuses a capture that does
not call the execution ledger. In QEMU first validate the realized anyboot
with `check-esp.sh` and `check-guest.sh`, then use
`check-candidate-package.sh GUEST_DIR PACKAGE CANDIDATE_ELF GENERIC_ELF STOCK_ELF`.
It rejects the stock Intel kernel driver in the disposable candidate,
compares both newly linked ELFs, checks RC2 hashes (the original kernel
driver is retained separately), and requires the completed NOT_RUN report
on the foreign GPU. None of these steps grant permission to test on Chuwi.
