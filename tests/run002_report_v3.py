#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
from pathlib import Path
import runpy

classify = runpy.run_path(Path(__file__).resolve().parents[1] /
                         "experiments/run002/kernel/classify-report.py")["classify"]
# Synthetic records only; no physical addresses or owner data.
text = """RENKU-N150 RUN002 read-only report v3
pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0
dmar=confirmed source=ACPICA stage=parsed status=0
table_bytes=136 revision=2 flags=05 header_checksum=2a
DRHD=2 RMRR=1 address_bits=39
firmware_scope_0000_00_02_0=confirmed source=DMAR (not an OS attachment)
drhd[0]: segment=0 endpoint=1 include_all=0 vtd_sample=confirmed VER=00000011 GSTS=80000000
drhd[1]: segment=0 endpoint=0 include_all=1 vtd_sample=confirmed VER=00000011 GSTS=00000000
vtd_snapshot=confirmed identity_dma_candidate=rejected
boot_layout=confirmed boot_area=confirmed stride=4800 active_scanout=confirmed
protected_dma_ranges=unknown dma_owner=unknown ggtt_owner=unknown bcs_owner=unknown bcs_context_46d4=unknown
submission_enabled=0 hardware_acceleration_tested=0 blocker_code=6
capture=complete
"""
assert 'DRHD[0]=on, DRHD[1]=off; BLOCKED:' in classify(text)
both_off = text.replace('GSTS=80000000','GSTS=00000000').replace(
    'identity_dma_candidate=rejected','identity_dma_candidate=confirmed')
assert 'DRHD[0]=off, DRHD[1]=off; BLOCKED:' in classify(both_off)
partial = text.replace('vtd_snapshot=confirmed identity_dma_candidate=rejected',
                       'vtd_snapshot=unknown identity_dma_candidate=unknown').replace(
    'vtd_sample=confirmed VER=00000011 GSTS=80000000','vtd_sample=unknown VER=00000000 GSTS=00000000'
).replace('blocker_code=6','blocker_code=5')
assert 'snapshot incomplete' in classify(partial)
for old,new in (('report v3','report v2'),('capture=complete','capture=failed'),
                ('drhd[1]:','drhd[0]:'),('address_bits=39','address_bits=38'),
                ('submission_enabled=0','submission_enabled=1'),
                ('dma_owner=unknown','dma_owner=confirmed'),
                ('GSTS=80000000','GSTS=00000000'),('blocker_code=6','blocker_code=3')):
    try:
        classify(text.replace(old,new))
    except ValueError:
        pass
    else:
        raise AssertionError(f'accepted mismatch: {old} / {new}')
print("PASS: v3 report classifier (synthetic mixed/off/unknown VT-d, stale and inconsistent reports)")
