#!/usr/bin/env python3
"""Verify the unsupported-GPU report from a disposable guest."""
import argparse
import mmap

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("input", help="guest disk, or extracted Desktop file with --report")
p.add_argument("version", nargs="?", choices=("3", "4", "5"), default="3")
p.add_argument("--report", action="store_true", help="verify the actual file extracted from BFS")
a = p.parse_args()
sig = ("RENKU-N150 RUN002 read-only report v" + a.version + "\n").encode()
done = b"capture=complete\n"

def verify(report):
    if b"candidate_execution=HARDWARE_PASSED" in report:
        raise SystemExit("a foreign simulated GPU cannot pass the candidate hardware exercise")
    if not report.startswith(sig) or not report.endswith(done):
        return False
    if b"pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0" not in report:
        return False
    for required in (b"submission_enabled=0 hardware_acceleration_tested=0 blocker_code=2",
                     b"vtd_snapshot=unknown identity_dma_candidate=unknown",
                     b"dmar=unknown source=ACPICA stage=not_run",
                     b"DRHD=unknown RMRR=unknown address_bits=unknown"):
        if required not in report:
            raise SystemExit("unexpected foreign-device result")
    if a.version in ("4","5") and b"ggtt_scanout_sample=not_run table_kib=0 pages=0 runs=0" not in report:
        raise SystemExit("unexpected foreign-device GGTT result")
    if a.version == "5":
        for tag in (b"native_pin_selftest=1 display_owner_module=1 display_owner_state=0",
                    b"buffer_lab=PASS native_pinned_cpu_storage=1 cross_open=denied gpu_dma=0 submission=0"):
            if tag not in report:
                raise SystemExit("native pin or buffer qualification failed")
    try:
        print(report.decode("ascii"), end="")
    except UnicodeDecodeError:
        return False
    return True

with open(a.input, "rb") as f:
    if a.report:
        if not verify(f.read(16385)):
            raise SystemExit("unexpected or incomplete extracted guest report")
    else:
        # Legacy fallback for contiguous short reports only. A grown BFS
        # report can cross independent blocks; then use the real file.
        with mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ) as disk:
            pos=-1
            while True:
                pos=disk.find(sig,pos+1)
                if pos<0:
                    raise SystemExit("complete guest report not found; extract it from BFS")
                found=disk[pos:pos+16384]
                end=found.find(done)
                if end>=0 and verify(found[:end+len(done)]):
                    break
