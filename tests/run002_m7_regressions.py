#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
import sys
if not __debug__: raise SystemExit('enable assertions')
from pathlib import Path
import tempfile,subprocess
root=Path(sys.argv[1])
src=Path('experiments/run002/media/check-playback-hd.py')
with tempfile.TemporaryDirectory() as td:
    dest=Path(td)
    log=(root/'control.log').read_text()
    frames=(root/'frames.csv').read_text().splitlines()
    def check(name,x,y):
        (dest/'control.log').write_text(y)
        (dest/'frames.csv').write_text('\n'.join(x)+'\n')
        p=subprocess.run(['python3','-B',src,dest/'frames.csv'],text=True,capture_output=True)
        assert p.returncode and 'ValueError' in p.stderr,p
        print('REJECT',name,p.stderr.splitlines()[-1])
    check('truncate',frames[:-1],log)
    check('missing-corruption',frames,log.replace('CORRUPT hevc_10','MISSING'))
    check('matrix',frames,log.replace('channel_max=0','channel_max=115',1))
    for label,i,j in [('duplicate-PTS',11,3),('discard-pause',46,12),('damaged-sample',391,13),('false-drop',391,14),('forced-stall',286,16)]:
        rows=frames[:]
        fields=rows[i].split(',')
        fields[j]=str(int(fields[j])+1)
        rows[i]=','.join(fields)
        check(label,rows,log)
