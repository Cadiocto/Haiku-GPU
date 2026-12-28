#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Same seven clip scene, with llvmpipe color, triangle and presentation."""
import os
from pathlib import Path
import tempfile
import sys
assert __debug__
here=Path(__file__).resolve().parent
repo=here.parents[3]
os.chdir(repo)
source=repo/'tests/run002-tl17/media-scene.cpp'
runner=source.with_suffix('.py')
code=source.read_text()
def replace(a,b):
    global code
    assert code.count(a)==1,a
    code=code.replace(a,b)
replace('#include <vector>','#include <vector>\n#include "Composite.h"')
replace('TiledRenderer& blit,unsigned id','TiledRenderer& blit,tl17::Composite& gl,unsigned id')
replace('        assert(q.release(frame.ticket) && q.idle());','''        Pixels actual(w*h);
        gl.convert(storage.base,step,actual.data());
        assert(actual==rgb);
        rgb.swap(actual);
        assert(q.release(frame.ticket) && q.idle());''')
replace('static bool triangle(unsigned v,int x,int y)','static int triangle(unsigned v,int x,int y)')
replace('    for (unsigned i=0;i<3;i++) {','    bool boundary=false;\n    for (unsigned i=0;i<3;i++) {')
replace('        if ((b[0]-a[0])*(2*y+1-a[1]) <= (b[1]-a[1])*(2*x+1-a[0])) return false;', '''        const int c=(b[0]-a[0])*(2*y+1-a[1])-(b[1]-a[1])*(2*x+1-a[0]);
        if (c<0) return 0;
        if (!c) boundary=true;''')
replace('    return true;', '    return boundary ? 2 : 1;')
start=code.index('uint32_t pixels[1024]')
end=code.index('        // An exact',start)
code=code[:start]+'''uint32_t pixels[1024],seq=1+id*16+i;
        gl.overlay(v,pixels);
        unsigned ties=0;
        for (unsigned j=0;j<1024;++j) {
            const int where=triangle(v,j%32,j/32);
            if (where==2) {
                ++ties;
                assert(pixels[j]==kRcsColor || pixels[j]==kRcsPoison);
            } else assert(pixels[j]==(where ? kRcsColor:kRcsPoison));
        }
        assert(ties==24);
'''+code[end:]
replace('            assert(scan==gold && r.pixels==W*H);',
        '            assert(scan==gold && r.pixels==W*H);\n            gl.present(image.data(),scan.data()+guard,angle);')
replace('    for (unsigned id=0;id<7;++id) clip(f,blit,id);',
        '''    tl17::Composite gl(getenv("TL17_XVFB")!=nullptr);
    for (unsigned id=0;id<7;++id) clip(f,blit,gl,id);
    gl.close();''')
replace('112 synthetic RCS overlays','112 GL overlays')
assert 'checkRcsProof' not in code and 'receipt[]' not in code
with tempfile.TemporaryDirectory() as scratch:
    generated=Path(scratch)/'scene.cpp'
    generated.write_text(code)
    code=runner.read_text()
    replace('tests/run002-tl17/media-scene.cpp "$base/rcs/RcsStage.cpp"',
            '"$TL17_SRC" -I"$TL17_HEADERS" "$base/rcs/RcsStage.cpp" -l:libEGL.so.1 -l:libGL.so.1 -l:libX11.so.6')
    replace('raise SystemExit(result.stdout[-1900:])','raise SystemExit(result.stdout[-6000:])')
    replace('    rows=[list(map', '''    x11=bool(os.getenv("TL17_XVFB"))
    assert f'COMPOSITE PASS frames=112 swaps=224 X11={int(x11)} visible_rgb={516096000 if x11 else 0} model_only=1' in result.stdout
    print(*[s for s in result.stdout.splitlines() if s.startswith('COMPOSITE ')],sep='\\n')
    rows=[list(map''')
    replace('112 synthetic RCS overlays','112 GL overlays')
    replace('No VCS, GPU, actual retrace or audio.', 'YUV includes GL comparison. No VCS, physical GPU, actual retrace or audio.')
    os.environ['TL17_SRC']=str(generated)
    os.environ['TL17_HEADERS']=str(here)
    exec(compile(code,str(runner),'exec'),{'__file__':str(runner),'__name__':'__main__'})
