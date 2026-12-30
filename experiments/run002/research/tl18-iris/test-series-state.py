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
