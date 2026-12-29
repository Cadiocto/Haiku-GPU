# SPDX-License-Identifier: MIT
"""Join the staged Mesa metadata with the independent no-op driver's observations."""
from pathlib import Path
import runpy
import sys

here = Path(__file__).resolve().parent
reader = runpy.run_path(str(here.parents[3]/'tests/run002-iris/check-trace.py'))
require = reader['require']


def check(rows):
    jobs, pairs = reader['check'](rows)
    blocks = []
    calls = []
    active = None
    for line in rows:
        words = line.split()
        if not words:
            continue
        tag = words.pop(0)
        if tag in ('XREQ', 'N150_REQ'):
            require(active is None, 'interleaved records')
            active = (tag, [words], [], [], [], [])
        elif tag in ('XFENCE', 'N150_SYNC', 'XBO', 'N150_BO', 'XPIPE', 'N150_FINE', 'N150_SCRATCH'):
            require(active is not None, 'missing start')
            at = {'XFENCE': 2, 'N150_SYNC': 2, 'XBO': 3, 'N150_BO': 3,
                  'XPIPE': 4, 'N150_FINE': 4, 'N150_SCRATCH': 5}[tag]
            active[at].append(tuple(int(x, 0) for x in words))
        elif tag in ('XEND', 'N150_END'):
            require(active and (active[0] == 'XREQ') == (tag == 'XEND'), 'unmatched end')
            (blocks if tag == 'XEND' else calls).append(active)
            active = None
    require(not active and len(jobs) == len(blocks) == len(calls), 'missing submit')
    for (_, [a], sync, objects, pipes, _), (_, [b], actual, bos, fine, scratch) in zip(blocks, calls):
        require(a == b[1:-1] and sync == actual, 'context, batch or fence drift')
        require(len(objects) == len(bos), 'number of objects')
        for i, ((index, handle, size, va, flags, *other), bo) in enumerate(zip(objects, bos)):
            require(i == index and (handle, va, flags) == bo and size and
                    not any(other) and va+size <= 1 << 39, 'invalid object')
        [(fid, dest, seq)], [(wid, wa)] = fine, scratch
        require(fid != wid and pipes, 'no independent fence')
        length = int(a[2])
        wa_count = 0
        for offset, mode, target, control, lo, hi in pipes:
            require(mode == 1 and (control & ~0x74123ebf) == 0x4000 and target % 8 == 0 and
                    offset % 4 == 0 and offset + 24 <= length, 'unknown post-sync')
            if target == wa:
                require(lo == hi == 0, 'workaround payload')
                wa_count += 1
            else:
                require((target, lo, hi) == (dest, seq, 0) and length-offset in (28, 32),
                        'unexpected post-sync address or fence')
        require(wa_count and len(pipes) == wa_count + 1 and pipes[-1][2] == dest,
                'missing final write')
        print(f'{b[0]} ctx={a[0]} bytes={length} BOs={len(bos)} WA={wa_count} fine={seq} sync={len(sync)}')
    print(f'PASS pairs={pairs} VOLATILE_STORAGE=NOOP GPU=NOT_RUN')


if __name__ == '__main__':
    check(Path(sys.argv[1]).read_text().splitlines())
