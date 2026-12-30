# SPDX-License-Identifier: MIT
"""Negative and independent warm/cold checks, without a DRM device."""
from pathlib import Path
import runpy

m = runpy.run_path(str(Path(__file__).with_name('series-state.py')))
fields = ('PIPELINE_SELECT', 'STATE_BASE_ADDRESS', '3DSTATE_BINDING_TABLE_POOL_ALLOC',
          '3DSTATE_DRAWING_RECTANGLE', 'MI_SEMAPHORE_WAIT')
jobs = [set(fields) for _ in range(35)]
m['cold_states'](jobs)
rejected = 0
for index in range(4, 35):
    for name in fields:
        jobs[index].remove(name)
        try:
            m['cold_states'](jobs)
        except (ValueError, AssertionError, RuntimeError) as e:
            if 'cold state missing' not in str(e):
                raise
            rejected += 1
        else:
            raise AssertionError((index, name))
        jobs[index].add(name)
print('COLD_POLICY rejected_missing='+str(rejected), 'GPU=NOT_RUN')

# Reproduce the interleaving from #37 on the downloaded, unchanged trace.
# Replace ONLY the prefix label for the local regression, without
# treating it as a new artifact or supplying missing object snapshots.
import sys
if len(sys.argv) == 2:
    lines = (Path(sys.argv[1])/'server16-cold-draw-1.txt').read_text().splitlines()
    reader = m['reader']
    try:
        reader['validate'](lines, 'draw', 1, 16)
    except ValueError as exc:
        if str(exc) != 'interleaved observations':
            raise
    else:
        raise AssertionError('missing failure #37')
    updated = [s.replace('N150_COLD_PREFIX ', 'SERVER_COLD_PREFIX ') for s in lines]
    reader['check_prefixes'](updated, True)
    jobs, _, _ = reader['validate'](updated, 'draw', 1, 16)
    for i, s in enumerate(updated):
        if not s.startswith('SERVER_COLD_PREFIX '):
            continue
        tests = [[], [s, s], [s.replace('396', '392')], ['unexpected', s]]
        for damaged in tests:
            try:
                reader['check_prefixes'](updated[:i]+damaged+updated[i+1:], True)
            except ValueError:
                continue
            raise AssertionError('changed marker accepted')
    print('REPLAY37 interleaving=REPRODUCED metadata_jobs='+str(len(jobs)),
          'prefixes=33 negative=132 snapshot=NOT_CHECKED GPU=NOT_RUN')
