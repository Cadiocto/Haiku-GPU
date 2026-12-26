#!/usr/bin/env python3
"""Read a saved probe report. This does not open a device or authorize DMA."""
import argparse
import re
import runpy
from pathlib import Path

UNKNOWN = 'unknown'
STATES = r'(?:unknown|confirmed|rejected)'
FIELD = STATES

def current_idle(data, lines):
    """Narrow diagnostic for CP37-D NOT_RUN. Never issues hardware acceptance."""
    # Reuse the wire grammar. Only the foreign-GPU case runs the guest gate.
    grammar = runpy.run_path(Path(__file__).resolve().parents[1] /
                             'boot/verify-guest-report-bcs0.py')
    if len(data.encode('ascii')) > 16384 or any(ord(c) < 32 and c != '\n' for c in data):
        raise ValueError('bad capture size or control character')
    if len(lines) < 6 or lines[0] != 'RENKU-N150 RUN002 read-only report v5':
        raise ValueError('expected CP37-D v5 capture')
    if lines[2] == 'pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0 revision=0':
        grammar['verify'](data)
        return 'FOREIGN_GPU candidate_execution=NOT_RUN'
    if lines[2] != 'pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0':
        raise ValueError('unsupported PCI inventory for N150 idle diagnostic')
    if lines[-3:] != ['n150_report_exit=0', 'candidate_report_exit=0', 'capture=complete']:
        raise ValueError('incomplete CP37-D report')
    # Locate each versioned record by its wire prefix. V3 was appended
    # between V2 and V4; fixed negative offsets silently misparsed the new
    # report and treated a valid V2/V3 pair as an idle V1/V2 mismatch.
    def one_record(prefix):
        matches = [line for line in lines if line.startswith(prefix)]
        if len(matches) != 1:
            raise ValueError(f'{prefix}: expected exactly one record, found {len(matches)}')
        return matches[0]

    v1_line = one_record('platform_v1=')
    v2_line = one_record('platform_v2=')
    v3_line = one_record('platform_v3=')
    v4 = one_record('cache_policy_v4=')
    candidate_line = one_record('candidate_execution=')
    positions = [lines.index(item) for item in
                 (v1_line, v2_line, v3_line, v4, candidate_line)]
    if positions != sorted(positions):
        raise ValueError('candidate report records are out of protocol order')

    if not grammar['CANDIDATE'].fullmatch(candidate_line):
        raise ValueError('expected an idle ledger with explicit zero masks, inspect raw candidate result')
    v1 = grammar['V1'].fullmatch(v1_line)
    v2 = grammar['V2'].fullmatch(v2_line)
    v3 = grammar['V3'].fullmatch(v3_line)
    if v4 != 'cache_policy_v4=unavailable' and not grammar['V4_EMPTY'].fullmatch(v4):
        raise ValueError('invalid or active cache-policy V4 during idle diagnostic')
    if not v1 or not v2 or not v3:
        raise ValueError('malformed or missing idle V1/V2/V3 records')
    if any(v2[k] != val for k, val in v1.groupdict().items()):
        raise ValueError('invalid or inconsistent idle v1/v2')
    if any(v3[k] != v2[k] for k in
           ('first', 'stage', 'native', 'cleanup', 'cleanup_native',
            'dma', 'gpu', 'verification', 'outcome')):
        raise ValueError('invalid or inconsistent idle v2/v3')
    expected = dict(modules='7f', live='1', phase='none', engines='00', failed='0',
                    parked='0', restored='0', picture='not_checked',
                    prior='unknown', selected='unknown', format='0')
    if any(v1[k] != val for k, val in expected.items()):
        raise ValueError('unexpected platform activity or incomplete Live inventory')
    if (v2['cleanup'], v2['cleanup_native']) not in {('NOT_REPORTED', '-2147483648'), ('OK', '0')}:
        raise ValueError('inconsistent cleanup')
    prefix = lines[:lines.index(v1_line)]
    window = 'single_sample'
    if prefix and prefix[-1].startswith('candidate_observation='):
        if prefix[-1] != ('candidate_observation=bounded first=NOT_RUN samples=6 '
                          'saw_running=0 last=NOT_RUN end=window'):
            raise ValueError('observation contradicts NOT_RUN')
        window = 'bounded_window'
        prefix = prefix[:-1]
    # Require the complete parsed two-remapper profile shown on the N150.
    if len(prefix) != 15 or not re.fullmatch(
            r'efi_boot_inventory=valid records=[1-9][0-9]* bytes=[1-9][0-9]* authority=none', prefix[1]):
        raise ValueError('unexpected record count or EFI inventory')
    if (prefix[3] != 'dmar=confirmed source=ACPICA stage=parsed status=0'
            or not re.fullmatch(r'table_bytes=136 revision=2 flags=05 header_checksum=[0-9a-f]{2}', prefix[4])
            or prefix[5] != 'DRHD=2 RMRR=1 address_bits=39'
            or prefix[6] != 'firmware_scope_0000_00_02_0=confirmed source=DMAR (not an OS attachment)'
            or prefix[9] != 'vtd_snapshot=confirmed identity_dma_candidate=confirmed'
            or prefix[10] != 'boot_layout=confirmed boot_area=confirmed stride=4800 active_scanout=confirmed'
            or not prefix[12].startswith('ggtt_scanout_sample=observed ')
            or not re.fullmatch(r'native_pin_selftest=1 display_owner_module=1 display_owner_state=[01]'
                                r' \(no GPU DMA\)', prefix[13])
            or prefix[14] != 'probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6'):
        raise ValueError('outside the Run 30 idle diagnostic profile')
    if int(v1['cap'], 16) in (0, (1 << 64)-1) or int(v1['ecap'], 16) == (1 << 64)-1:
        raise ValueError('invalid capabilities for the observed IGD')
    # Also validate table, coverage, both GSTS samples, GGTT and owner fields.
    probe = _probe(data)
    if 'probe_only=6' not in probe:
        raise ValueError('missing probe-only evidence')
    return (probe + ' candidate_execution=NOT_RUN NO_START_OBSERVED observation='
            + window + ' cause=UNRESOLVED hardware_acceptance=NOT_CLAIMED')


def classify(data):
    lines = data.splitlines()
    current = any(line.startswith(('platform_v1=', 'platform_v2=valid', 'candidate_observation=',
                                   'candidate_report_exit=', 'n150_report_exit=')) for line in lines)
    # R17 used the same probe label with the historical combined platform line.
    if any(line.startswith('probe_only ') for line in lines) and not any(
            line.startswith('platform_v2=loaded ') for line in lines):
        current = True
    if current:
        validation = runpy.run_path(Path(__file__).resolve().with_name('classify-candidate.py'))
        validation['validate_capture'](lines)
        outcomes = [line for line in lines if line.startswith('candidate_execution=')]
        if len(outcomes) != 1:
            raise ValueError('missing or duplicate candidate ledger')
        if outcomes[0].startswith('candidate_execution=NOT_RUN'):
            return current_idle(data, lines)
        if not outcomes[0].startswith(('candidate_execution=BLOCKED ', 'candidate_execution=FAILED ',
                                       'candidate_execution=QUARANTINED ', 'candidate_execution=HARDWARE_PASSED ')):
            raise ValueError('unsupported or nonterminal candidate state')
        if not any(line.startswith('probe_only ') for line in lines):
            raise ValueError('missing probe-only marker')
        return _probe(data) + ' scope=PROBE_ONLY candidate=REVIEW_SEPARATELY'
    return _probe(data)


def _probe(data):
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
    modern = version == 5 and any(line.startswith('probe_only ') for line in lines)
    if modern:
        if sum(line.startswith(('probe_only ', 'submission_enabled=')) for line in lines) != 1:
            raise ValueError('ambiguous probe format')
        (blocker,) = match(r'probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=(\d+)')
    else:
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
            (' probe_only=6 dma_owner=unknown' if modern else '; BLOCKED: DMA ownership not proved'))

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
