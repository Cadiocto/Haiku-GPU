#!/usr/bin/env python3
"""Verify the unsupported-GPU report was produced inside a throwaway guest disk."""
import mmap
import sys
sig = b"RENKU-N150 RUN002 read-only report v2\n"
done = b"capture=complete\n"
with open(sys.argv[1], "rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as disk:
    pos = -1
    while True:
        pos = disk.find(sig, pos + 1)
        if pos < 0:
            raise SystemExit("complete guest report not found")
        found = disk[pos:pos + 2048]
        end = found.find(done)
        if end >= 0:
            report = found[:end + len(done)]
            if b"pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0" in report:
                assert b"submission_enabled=0 hardware_acceleration_tested=0" in report
                assert b"vtd_snapshot=unknown" in report
                print(report.decode("ascii"), end="")
                break
