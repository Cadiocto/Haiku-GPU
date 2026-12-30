#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check Mesa and shim requests on CPU. No command execution."""
from hashlib import sha256
from pathlib import Path
import runpy
import sys

here = Path(__file__).resolve().parent
reader = runpy.run_path(str(here.parents[3]/'tests/run002-iris/check-trace.py'))
require = reader['require']


def routes(trace, distinct):
    rows = trace.read_text().splitlines()
    declared = [int(x.split()[1]) for x in rows if x.startswith('XCONTEXT ')]
    if distinct:
        require(len(declared) >= 2 and len(declared) == len(set(declared)), 'context creation')
    jobs, _ = reader['check'](rows)
    raw = [s.split() for s in rows if s.startswith('XREQ ')]
    reported = [s.split() for s in rows if s.startswith('N150_REQ ')]
    require(len(jobs) == len(raw) == len(reported), 'request counts')
    for seq, (job, obs, req) in enumerate(zip(jobs, raw, reported), 1):
        engine, ctx, count, fences, pages, wa, wa_span, _ = job
        require(not distinct or ctx in declared, 'context absent')
        require(obs[1:] == req[2:-1], 'mismatched no-op request')
        slot = int(obs[4], 0) & 0x3f
        require((engine, slot) in (('render', 0), ('compute', 1)), 'engine map')
        print(trace.name, 'seq='+str(seq), 'context='+str(ctx), engine,
              'slot='+str(slot), 'flags='+obs[4], 'bytes='+obs[3],
              'objects='+str(count), 'pages='+str(pages), 'fences='+str(fences),
              'workaround_bo='+str(wa), 'wa_base='+hex(wa_span[1]))
    print('TRACE_SHA256', trace.name, sha256(trace.read_bytes()).hexdigest())


if __name__ == '__main__':
    out = Path(sys.argv[1])
    for name in ('compute', 'draw', 'texture', 'repeat', 'triangle', 'blend', 'depth'):
        for first in ((1,) if name == 'repeat' else (1, 17)):
            routes(out/f'client-{name}-{first}.txt', name in ('draw', 'texture'))
    print('CLIENT_ROUTES=PASS RECEIPTS=0 GPU=NOT_RUN')
