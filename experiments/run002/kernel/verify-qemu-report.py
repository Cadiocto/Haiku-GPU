#!/usr/bin/env python3
"""Verify the unsupported-GPU report was produced inside a throwaway guest disk."""
import mmap
import sys
version = sys.argv[2] if len(sys.argv) > 2 else "3"
if version not in ("3","4","5"): raise SystemExit("expected report version 3, 4 or 5")
sig = ("RENKU-N150 RUN002 read-only report v" + version + "\n").encode()
done = b"capture=complete\n"
with open(sys.argv[1], "rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as disk:
    pos = -1
    while True:
        pos = disk.find(sig, pos + 1)
        if pos < 0:
            raise SystemExit("complete guest report not found")
        found = disk[pos:pos + 16384]
        end = found.find(done)
        if end >= 0:
            report = found[:end + len(done)]
            if b"pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0" in report:
                for required in (b"submission_enabled=0 hardware_acceleration_tested=0 blocker_code=2",
                                 b"vtd_snapshot=unknown identity_dma_candidate=unknown",
                                 b"dmar=unknown source=ACPICA stage=not_run",
                                 b"DRHD=unknown RMRR=unknown address_bits=unknown"):
                    if required not in report:
                        raise SystemExit("unexpected foreign-device result")
                if version in ("4","5") and b"ggtt_scanout_sample=not_run table_kib=0 pages=0 runs=0" not in report:
                    raise SystemExit("unexpected foreign-device GGTT result")
                if version == "5" and b"native_pin_selftest=1 display_owner_module=1 display_owner_state=0" not in report:
                    raise SystemExit("native VM test failed or foreign GPU incorrectly registered an owner")
                print(report.decode("ascii"), end="")
                break
