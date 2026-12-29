#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare the same mixed frames before and after the FrameClient change."""
from pathlib import Path
import hashlib
import json
import sys
from report import parse, require, summary

OLD = '94bf376136d75b6919b4d0ff4baaafb3c2b1b9a7afa4d299875e0d336b7c1813'


def compare(directory):
    environment = None
    samples = {}
    report = {}
    for version in ('old', 'new'):
        signatures = []
        batches = []
        for iteration in (1, 2, 3):
            prefix = directory/f'{version}-{iteration}'
            raw = prefix.with_suffix('.trace')
            record = json.loads(prefix.with_suffix('.json').read_text())
            digest = hashlib.sha256(raw.read_bytes()).hexdigest()
            require(record['trace_sha256'] == digest, f'trace mismatch {prefix}')
            signatures.append(digest)
            properties = {k: record[k] for k in ('kind', 'GPU', 'physical_wait_us', 'physical_fps',
                                                'renku', 'kernel', 'cpu', 'compiler', 'sanitizers')}
            environment = environment or properties
            require(properties == environment and properties['GPU'] == 'NOT_RUN'
                    and not properties['sanitizers'], 'incompatible benchmark runs')
            sha = record['frame_client_sha256']
            if iteration == 1:
                client = sha
            require((sha == OLD) == (version == 'old') and client == sha, 'client identity')
            rows = parse(raw, version == 'new')
            for angle in (90, 270):
                require(summary(rows[angle, 0]) == record[str(angle)]['all'], 'changed report')
                if batches:
                    for part in ('pixels', 'transport', 'scratch'):
                        require(summary(rows[angle, 0])[part] == summary(batches[0][angle, 0])[part],
                                'different geometry or transport between runs')
            batches.append(rows)
        first = summary(batches[0][90, 0])
        del first['us_p50_p95_p99']
        samples[version] = batches
        report[version] = {
            'client_sha256': client, 'traces_sha256': signatures,
            'one_run_one_orientation': first, 'pooled_us_p50_p95_p99': {},
        }
        for angle in (90, 270):
            run = [r for batch in batches for r in batch[angle, 0]]
            fault = [r for batch in batches for r in batch[angle, 1]]
            groups = {
                'active': [r for r in run if r['frame'] and not r['repeat']],
                'repeat': [r for r in run if r['repeat']],
                'lost_download': [r for r in fault if r['frame'] == 8],
                'stopped': [r for r in fault if r['frame'] > 8],
            }
            times = {key: summary(value)['us_p50_p95_p99'] for key, value in groups.items()}
            for key in ('repeat', 'lost_download', 'stopped'):
                times[key] = {k: times[key][k] for k in ('stock', 'draw', 'ioctl', 'rotate', 'client')}
            report[version]['pooled_us_p50_p95_p99'][str(angle)] = times

    for old, new in zip(samples['old'], samples['new']):
        for key in old:
            require(len(old[key]) == len(new[key]), 'different run lengths')
            for a, b in zip(old[key], new[key]):
                fields = ['changed', 'painted', 'cpu', 'fallback']
                if not a['repeat']:
                    fields.extend(['controls', 'blits', 'transfers', 'upload_B', 'download_B'])
                require(all(a[k] == b[k] for k in fields), 'different frame contents or workload')
                require(a['accelerated'] == b['accelerated'] + b['reused'], 'unexpected pixel coverage')
    return {'environment': environment, **report}


if __name__ == '__main__':
    print(json.dumps(compare(Path(sys.argv[1])), indent=2))
