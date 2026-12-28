#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check a single TL17 capture. Read-only host tool, never a hardware verdict."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
CLASSIFIER = ROOT / 'experiments/run002/kernel/classify-candidate.py'
NAMES = ['RENKU-N150-' + key + '.txt' for key in ('RUN002', 'EARLY', 'ROUTE')] + ['syslog']
MODEL = '0123456789abcdef0123456789abcdef01234567'
PHASES = 'start prepare submit visible descriptor load poll proof readback return'.split()
SERVICE = re.compile(r'tl17_service build=([0-9a-f]{40}) session=([0-9a-f]{32}) '
                     r'bound=([01]) verified=([0-4]) rc=(0|-[1-9][0-9]{0,9}) '
                     r'retained=([01]) desktop=BLOCKED end')
POLL = re.compile(r'tl17_poll job=([1-4]) polls=(0|[1-9][0-9]{0,3}) '
                  r'waits=(0|[1-9][0-9]{0,2}) wait_us=(0|[1-9][0-9]{0,18})')


def require(ok, why):
    if not ok:
        raise ValueError(why)


def read(path, limit):
    if not path.is_file():
        raise ValueError('missing regular input ' + path.name)
    with path.open('rb') as f:
        data = f.read(limit + 1)
    require(0 < len(data) <= limit and data.endswith(b'\n'), 'missing, oversized or truncated ' + path.name)
    return data


def classify(blobs, build):
    # Both validators see exactly the same bytes even if an input changes.
    with tempfile.TemporaryDirectory() as work:
        paths = [Path(work) / name for name in NAMES]
        for path, data in zip(paths, blobs):
            path.write_bytes(data)
        proc = subprocess.run([sys.executable, '-B', str(CLASSIFIER), str(paths[0]),
                               '--early', str(paths[1]), '--route', str(paths[2]), '--syslog', str(paths[3]),
                               '--tl17', '--expected-build', build], capture_output=True, timeout=30)
    require(proc.returncode == 0, 'classify-candidate rejected the capture: ' +
            proc.stderr.decode('ascii', 'replace').strip()[:240])
    lines = proc.stdout.decode('ascii').splitlines()
    require(lines, 'missing classifier output')
    line = lines[-1]
    result = re.fullmatch(r'session=matched capture=complete syslog=matched '
                          r'claim=(HARDWARE_PASSED|BLOCKED|FAILED|QUARANTINED) '
                          r'\(text consistency only, no hardware verdict\)', line)
    require(result, 'no terminal classification')
    return result[1]


def fields(text, start):
    rows = [r for r in text.splitlines() if r.startswith(start)]
    require(len(rows) == 1, 'missing or duplicate ' + start)
    return dict(item.split('=', 1) for item in rows[0].split() if '=' in item)


def kernel_stream(log, build, sid, elapsed, profile):
    events = []
    polls = []
    service = None
    for line in log.split('\n'):
        require('n150_session_refused' not in line, 'kernel refused session')
        require(not any(key in line for key in ('candidate_execution=', 'candidate_m2_',
                    'candidate_session_v1=', 'candidate_telemetry=', 'm2_job=')),
                'unexpected userspace receipt in raw kernel log')
        if 'n150_sid=' in line:
            require(line.count('n150_sid=') == 1 and 'n150_sid=' + sid + ' n150_' in line,
                    'mixed kernel session')
            if ' n150_route stage=exercise_enter ' in line:
                events.append('enter')
            if ' n150_route stage=exercise_return ' in line:
                events.append('return')
        if not any(key in line for key in ('tl17_service', 'tl17_scope', 'tl17_poll')):
            continue
        prefix, _, suffix = line.partition('tl17_')
        require(not prefix or prefix.endswith((' ', '\t')), 'damaged kernel prefix')
        row = 'tl17_' + suffix
        if row == f'tl17_scope begin build={build} session={sid}':
            events.append('begin')
        elif row == f'tl17_scope end build={build} session={sid} elapsed_us={elapsed}':
            events.append('end')
        elif match := SERVICE.fullmatch(row):
            require((match[1], match[2]) == (build, sid), 'wrong service identity')
            service = dict(zip(('bound', 'verified', 'rc', 'retained'), map(int, match.groups()[2:])))
            require(service['rc'] >= -(1 << 31), 'invalid service status')
            events.append('service')
        elif match := POLL.fullmatch(row):
            require(events == ['enter', 'begin'], 'poll outside active scope')
            polls.append(tuple(map(int, match.groups())))
        else:
            raise ValueError('damaged kernel markers, elapsed time or service status')
    required = ['enter', 'begin'] + (['service'] if profile == 'joined' else []) + ['end', 'return']
    require(events == required, 'missing, duplicate, reordered or wrong-profile events')
    return service, polls


def measure(report, route, counts, polls, build):
    timing = fields(route, 'timing ')
    floor = int(timing['start_us'])
    end = int(timing['return_us'])
    total = counts['attempted']
    require((not polls and build == MODEL) or len(polls) == total, 'incomplete per-job poll data')
    jobs = []
    for i in range(1, total + 1):
        row = fields(report, f'm2_job={i} ')
        t = {p: int(row[p + '_us']) for p in PHASES}
        stamps = [v for v in t.values() if v]
        require(stamps == sorted(stamps) and all(floor <= v <= end for v in stamps),
                'invalid or overlapping timestamps')
        if stamps:
            floor = stamps[-1]
        if i == total:
            require(all(t[p] == int(timing[p + '_us']) for p in ('prepare', 'submit', 'poll')),
                    'inconsistent terminal timestamps')
        proved = i <= counts['proved']
        require(proved == bool(t['proof']), 'missing or unexplained proof')
        if proved:
            require(all(t.values()) and int(row['tag']) == i and 0 < t['proof'] - t['submit'] < 90000,
                    'incomplete, stale or late proof')
        item = {'job': i, 'operation': row['op'], 'status': int(row['status']),
                'verified': i <= counts['verified'], 'tag': int(row['tag'])}
        if proved:
            for a, b in (('descriptor', 'load'), ('load', 'proof'), ('proof', 'readback'),
                         ('readback', 'return'), ('submit', 'proof'), ('start', 'return')):
                item[a + '_to_' + b + '_us'] = t[b] - t[a]
        if polls:
            job, n, waits, wait_us = polls[i - 1]
            require(job == i and waits <= n <= 1000 and (waits or not wait_us)
                    and bool(n) == bool(t['poll']) and wait_us <= t['return'] - t['poll']
                    and (not proved or waits + 1 == n), 'invalid poll accounting')
            item.update(polls=n, waits=waits, wait_us=wait_us)
        jobs.append(item)
    return jobs


def check(blobs, build, profile):
    require(profile in ('joined', 'bcs0'), 'select a known profile')
    require(re.fullmatch('[a-f0-9]{40}', build) and build != '0' * 40, 'invalid BUILD SHA')
    outcome = classify(blobs, build)
    report, early, route = [data.decode('ascii') for data in blobs[:3]]
    log = blobs[3].decode('latin-1')
    require(not any('tl17_' in text for text in (report, early, route)), 'misplaced kernel marker')
    for text in (report, early, route, log):
        require(not re.search(r'(?:^|\s)(?:stage=(?:BCS0|RCS\w*|VCS\w*|Iris|desktop_GPU|MediaPlayer_GPU)\b|'
                              r'(?:desktop|hardware|Iris|VCS|RCS0)=(?:PASS\w*|READY|HARDWARE_PASSED)\b)', text),
                'unexpected hardware claim')
    meta = fields(report, 'candidate_m2_v3=')
    counts = {key: int(meta[key]) for key in ('attempted', 'submitted', 'proved', 'verified', 'pixels')}
    job = fields(report, 'candidate_execution=')
    platform = fields(report, 'platform_v3=')
    sid, elapsed = meta['sid'], int(job['elapsed_us'])
    service, polls = kernel_stream(log, build, sid, elapsed, profile)
    rows = measure(report, route, counts, polls, build)
    passed = outcome == 'HARDWARE_PASSED'
    mismatch = platform['first_failure'] == 'GPU_DATA_MISMATCH'
    if mismatch:
        require(counts['verified'] + 1 == counts['attempted'] == counts['proved']
                and rows[-1]['status'] == 9 and counts['pixels'] != 3, 'lost mismatch evidence')
    if service:
        ok = service['rc'] == 0
        require(service['verified'] == counts['verified'] and (service['bound'] or not rows)
                and (not ok or service['bound'] and counts['verified'] == 4)
                and (not service['retained'] or outcome == 'QUARANTINED')
                and (not passed or ok and not service['retained']), 'service/ledger contradiction')
        if mismatch and not service['retained']:
            require(service['rc'] == int(platform['native_status']) < 0, 'lost service error')
        service.update(desktop='BLOCKED', status='PASS' if ok and not service['retained'] else 'FAIL')
    else:
        service = {'status': 'NOT_RUN'}
    return {
        'scope': 'MODEL' if build == MODEL else 'TEXT_ONLY', 'hardware_verdict': 'NOT_DETERMINED',
        'profile': profile, 'build': build, 'session': sid, 'elapsed_us': elapsed,
        'start_us': int(fields(route, 'timing ')['start_us']),
        'offscreen_BCS0': 'PASS' if passed else outcome,
        'service': service, 'counters': counts, 'jobs': rows,
        'platform': {key: platform[key] for key in ('first_failure', 'failure_stage', 'native_status',
                                                    'cleanup_status', 'cleanup_native_status', 'dma_transition')},
        'stages': {key: 'NOT_RUN' for key in ('desktop_GPU', 'RCS0', 'Iris', 'VCS', 'MediaPlayer_GPU',
                                              'GPU_rotation', 'GPU_composition', 'panel_timing')}
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__, allow_abbrev=False)
    parser.add_argument('directory', type=Path, help='RUN002, EARLY, ROUTE and syslog from one boot')
    parser.add_argument('--syslog', type=Path, help='override the raw syslog path')
    parser.add_argument('--expected-build', required=True)
    parser.add_argument('--profile', required=True, choices=['joined', 'bcs0'])
    args = parser.parse_args()
    try:
        blobs = [read(args.directory / name, 16384) for name in NAMES[:3]]
        blobs.append(read(args.syslog or args.directory / 'syslog', 16 << 20))
        result = check(blobs, args.expected_build, args.profile)
    except (ValueError, OSError, subprocess.TimeoutExpired) as error:
        parser.exit(2, f'invalid TL17 session: {error}\n')
    print(json.dumps(result, indent=2))
    return int(result['offscreen_BCS0'] != 'PASS')


if __name__ == '__main__':
    sys.exit(main())
