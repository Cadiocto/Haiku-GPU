#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe the first resize on the pinned Linux no-op fixture only."""
from hashlib import sha256
from pathlib import Path
import runpy
import sys

here = Path(__file__).resolve().parent
reader = runpy.run_path(str(here/'draw-reference.py'))
require = reader['require']


def generate(source, path):
    # Keep the original single-frame test. Try the client's real waits
    # and reclaim. Never fake a completion or inspect pixels.
    text = source.read_text()
    marker = '// Flush the final marker explicitly, without a CPU wait or PBO map.\n    glFlush();'
    require(text.count(marker) == 1, 'reader source drift')
    text = text.replace(marker, '''const auto arrived=glClientWaitSync(ready,GL_SYNC_FLUSH_COMMANDS_BIT,1000000000ULL);
    if (arrived!=GL_ALREADY_SIGNALED && arrived!=GL_CONDITION_SATISFIED) {
        std::fprintf(stderr,"SERIES_UNAVAILABLE stage=client_wait value=%u GPU=NOT_RUN\\n",unsigned(arrived));
        std::_Exit(77);
    }
    glDeleteSync(ready);''')
    for dims, space in [('128, 128', ' '*12), ('width, height', ' '*8)]:
        end = f'submitReader(exchange, t, {dims});\n{space}}}\n{space}return glGetError()==GL_NO_ERROR;'
        require(text.count(end) == 1, 'client loop drift')
        text = text.replace(end, f'''submitReader(exchange, t, {dims});
                use(writer);
                if (!exchange.reclaim(t)) {{
                    std::fprintf(stderr,"SERIES_UNAVAILABLE stage=reclaim GPU=NOT_RUN\\n");
                    std::_Exit(77);
                }}
                check(glGetError()==GL_NO_ERROR,"series GL");
                std::fprintf(stderr,"SERIES_FRAME seq=%u GPU=NOT_RUN\\n",seq);
                if(seq==first+4) return true;
            }} else return false;''')
    text = text.replace('CLIENT_SOURCE workload=%s first=%u fence=issued wait=0 gpu=NOT_RUN',
                        'SERIES_SOURCE workload=%s first=%u frames=5 wait=shim gpu=NOT_RUN')
    path.write_text(text)


def observe(trace, folder, server):
    lines = trace.read_text().splitlines()
    jobs = list(reader['reader']['paired'](lines))
    require(5 <= len(jobs) <= 16, 'job count')
    require([j[1] for j in jobs[:2]] == [448, 360] and jobs[3][1] == 360, 'setup drift')
    frame = 'SERVER_ENQUEUED ' if server else 'SERIES_FRAME '
    seqs = [int(s.split()[1].split('=')[1]) for s in lines if s.startswith(frame)]
    require(len(seqs) == 5 and seqs[0] in (1,17) and seqs == list(range(seqs[0],seqs[0]+5)), 'frame identity')
    for index,(info,length,fence) in enumerate(jobs):
        data = (folder/f'triangle{index}').read_bytes()
        require(len(data)==length and data==(folder/'state'/f'{index}-0').read_bytes()[:length], 'primary')
        print('CONTEXT', info[1], info[0], length, info[2], 'fine', *fence)
        print('PRIMARY', index, sha256(data).hexdigest())
        reader['constants'](folder, lines, jobs, index)
    result = 'SERVER_METADATA enqueued=5' if server else 'SERIES_METADATA frames=5'
    print(result+' jobs='+str(len(jobs))+' GPU=NOT_RUN scanout=UNMEASURED')


if __name__ == '__main__':
    device = Path('/dev/dri')
    require(not device.exists() and not device.is_symlink(), 'CPU-only fixture required')
    if sys.argv[1] == 'generate':
        generate(Path(sys.argv[2]), Path(sys.argv[3]))
    elif sys.argv[1] in ('observe','server'):
        observe(Path(sys.argv[2]), Path(sys.argv[3]),sys.argv[1]=='server')
    else:
        raise ValueError('unknown mode')
