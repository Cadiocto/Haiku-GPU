#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare equal transfers and exact frame pairs, never gate on time."""
import csv
import json
from pathlib import Path
import sys

fields = ['rotation', 'count', 'index', 'batch', 'requests', 'bytes_one_way',
          'wall_ns', 'cpu_ns', 'client_ns', 'total_lock_ns', 'max_lock_ns']
assert len(sys.argv) == 2 or sys.argv[2:] == ['--compare-moves']
projected = len(sys.argv) == 3
rows = {}
with Path(sys.argv[1]).open(newline='') as fp:
    reader = csv.DictReader(fp)
    assert reader.fieldnames == fields
    for row in reader:
        assert len(row) == len(fields)
        r = {k: int(v) for k, v in row.items()}
        key = (r['count'], r['rotation'], r['index'], r['batch'])
        assert key not in rows
        assert r['requests'] == (1 if projected or r['batch'] else r['count'])
        assert 0 < r['client_ns'] <= r['cpu_ns']
        assert 0 < r['max_lock_ns'] <= r['total_lock_ns'] <= r['wall_ns']
        rows[key] = r


def percentiles(ns):
    ns.sort()
    return [ns[(p*len(ns)+99)//100-1]/1000 for p in (50, 95, 99)]


n = max(key[2] for key in rows)
assert 1 <= n <= 1000 and len(rows) == n*16
result = {'units': 'us [p50,p95,p99]', 'pairs_per_count': 2*n, 'GPU': 'NOT_RUN'}
if projected:
    result['comparison'] = 'batched shifted vs batched projected'
for count, size in ((2, 394*270), (8, 208*92), (16, 141*81), (4, 576*100)):
    pairs = [(rows[count, angle, step, 0], rows[count, angle, step, 1])
             for angle in (90, 270) for step in range(1, n+1)]
    amount = 4*count*size
    assert all(a['bytes_one_way'] == b['bytes_one_way'] == amount for a, b in pairs)
    stats = {'bytes_one_way': amount}
    for metric in fields[6:]:
        stats[metric[:-3]] = {
            'before': percentiles([a[metric] for a, _ in pairs]),
            'batch': percentiles([b[metric] for _, b in pairs]),
            'wins': sum(b[metric] < a[metric] for a, b in pairs)}
    result[str(count)] = stats
print(json.dumps(result, indent=2))
