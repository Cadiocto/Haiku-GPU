#!/usr/bin/env python3
"""Read a saved v3 report. This does not open a device or authorize DMA."""
import argparse
import re
from pathlib import Path

UNKNOWN = 'unknown'
STATES = r'(?:unknown|confirmed|rejected)'
FIELD = STATES

def classify(data):
    lines = data.splitlines()
    if not lines or lines[0] not in (
        'RENKU-N150 RUN002 read-only report v3', 'RENKU-N150 RUN002 read-only report v4',
        'RENKU-N150 RUN002 read-only report v5'
    ):
        raise ValueError('not a v3/v4/v5 report')
    version = int(lines[0][-1])
    if lines[-1] != 'capture=complete':
        raise ValueError('capture not complete')

    def match(expr):
        result = [p for line in lines if (p := re.fullmatch(expr, line))]
        if len(result) != 1:
            raise ValueError('missing or duplicate field: ' + expr.split('=')[0])
        return result[0].groups()

    pci, matches, stepping = match(
        rf'pci_8086_46d4_1e50_8039=({FIELD}) source=pci\.bus_manager matches=(\d+) revision=(\d+)')
    dmar, stage, status = match(
        rf'dmar=({FIELD}) source=ACPICA stage=([a-z0-9_]+) status=(-?\d+)')
    counts = match(r'DRHD=(\d+|unknown) RMRR=(\d+|unknown) address_bits=(\d+|unknown)')
    vtd, can_id = match(rf'vtd_snapshot=({FIELD}) identity_dma_candidate=({FIELD})')
    boot_layout, boot_area, stride, scan = match(
        rf'boot_layout=({FIELD}) boot_area=({FIELD}) stride=(\d+) active_scanout=({FIELD})')
    proof = match(
        rf'protected_dma_ranges=({FIELD}) dma_owner=({FIELD}) ggtt_owner=({FIELD}) '
        rf'bcs_owner=({FIELD}) bcs_context_46d4=({FIELD})')
    (blocker,) = match(r'submission_enabled=0 hardware_acceleration_tested=0 blocker_code=(\d+)')
    physical_stamp = ''
    if version >= 4:
        stage_ggtt, kib, pages, runs = match(
            r'ggtt_scanout_sample=([a-z0-9_]+) table_kib=(\d+) pages=(\d+) runs=(\d+) \(not ownership\)')
        kib, pages, runs = int(kib), int(pages), int(runs)
        if stage_ggtt == 'observed':
            if (pci != 'confirmed' or scan != 'confirmed' or vtd != 'confirmed'
                    or can_id != 'confirmed' or kib not in (2048,4096,8192)
                    or pages != 2250 or not (1 <= runs <= 58)):
                raise ValueError('inconsistent scanout GGTT observation')
        elif pages or runs:
            raise ValueError('failed scanout observation may not claim physical coverage')
        if pci != 'confirmed' and (stage_ggtt != 'not_run' or kib):
            raise ValueError('foreign or missing device cannot have GGTT observations')
        physical_stamp = f'; GGTT sample={stage_ggtt}, pages={pages}, runs={runs}'
    if version == 5:
        pin, mod, display = map(int, match(
            r'native_pin_selftest=(\d+) display_owner_module=(\d+) display_owner_state=(\d+) \(no GPU DMA\)'))
        if pin > 6 or mod > 1 or display > 3 or (not mod and display):
            raise ValueError('inconsistent native owner status')
        if pci != 'confirmed' and display:
            raise ValueError('foreign or missing device cannot have an attached display owner')
        physical_stamp += f'; native VM proof={pin}, display fence={display}'
    if proof != (UNKNOWN,) * 5:
        raise ValueError('unexpected ownership claim in v3')
    if pci != 'confirmed':
        if stage != 'not_run' or counts != (UNKNOWN,) * 3 or vtd != UNKNOWN or can_id != UNKNOWN:
            raise ValueError('foreign or missing device cannot have VT-d conclusions')
        return 'NO MATCH: no hardware acceleration tested'
    if matches != '1':
        raise ValueError('confirmed device must match exactly once')

    summary = f'46D4 stepping={stepping}; boot={boot_layout}/{boot_area}, stride={stride}, scanout={scan}' + physical_stamp
    if stage != 'parsed':
        if dmar == 'confirmed' or counts != (UNKNOWN,) * 3 or vtd != UNKNOWN or can_id != UNKNOWN:
            raise ValueError('unparsed table cannot have VT-d conclusions')
        return f'{summary}; DMAR NOT PARSED: stage={stage} status={status} blocker={blocker}'

    if dmar != 'confirmed' or status != '0' or UNKNOWN in counts:
        raise ValueError('inconsistent DMAR result')
    table_bytes, rev, flags, checksum = match(
        r'table_bytes=(\d+) revision=(\d+) flags=([0-9a-f]{2}) header_checksum=([0-9a-f]{2})')
    n, rmrr, width = map(int,counts)
    if not (1 <= n <= 16 and 0 <= rmrr <= 16 and 32 <= width <= 52 and 48 <= int(table_bytes) <= 4096):
        raise ValueError('DMAR extents outside the v3 ABI')
    if rev == '2' and (table_bytes, flags, n, rmrr, width) != ('136','05',2,1,39):
        raise ValueError('unexpected profile for a parsed rev=2')
    observed = {}
    covered = []
    for line in lines:
        if not line.startswith('drhd['):
            continue
        row = re.fullmatch(
            rf'drhd\[(\d+)\]: segment=(\d+) endpoint=([01]) include_all=([01]) '
            rf'vtd_sample=({FIELD}) VER=([0-9a-f]{{8}}) GSTS=([0-9a-f]{{8}})', line)
        if row is None:
            raise ValueError('malformed DRHD row')
        index, seg, endpoint, include_all, sample, ver, gsts = row.groups()
        index = int(index)
        if index in observed or index >= n:
            raise ValueError('duplicate/out-of-range DRHD index')
        observed[index] = (sample, int(gsts,16))
        covered.append((seg, endpoint, include_all))
    if len(observed) != n:
        raise ValueError('incomplete DRHD list')
    if rev == '2' and sorted(covered) != [('0','0','1'),('0','1','0')]:
        raise ValueError('unexpected scope in parsed rev=2')
    if vtd != 'confirmed':
        if can_id != UNKNOWN:
            raise ValueError('partial snapshot cannot establish a candidacy')
        return f'{summary}; DMAR rev={rev} parsed; VT-d snapshot incomplete, blocker={blocker}'
    if any(sample != 'confirmed' or status == 0xffffffff for sample,status in observed.values()):
        raise ValueError('claimed complete snapshot without confirmed registers')
    state = ['on' if observed[j][1] & (1 << 31) else 'off' for j in range(n)]
    if can_id != ('rejected' if 'on' in state else 'confirmed') or blocker != '6':
        raise ValueError('VT-d snapshot contradicts translation and blocker summary')
    return (f'{summary}; DMAR rev={rev} parsed; translation snapshot: ' +
            ', '.join(f'DRHD[{i}]={s}' for i,s in enumerate(state)) +
            '; BLOCKED: DMA ownership not proved')

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('report',type=Path)
    p = parser.parse_args()
    try:
        with p.report.open('rb') as f:
            data = f.read(16385)
        if len(data) > 16384:
            raise ValueError('report exceeds size limit')
        print(classify(data.decode('ascii')))
    except (OSError,ValueError) as e:
        parser.exit(2, f'invalid report: {e}\n')

if __name__ == '__main__':
    main()
