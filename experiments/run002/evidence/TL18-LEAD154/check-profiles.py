#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the media profile predicate in each of the two build configurations."""
import subprocess as sp
from pathlib import Path
import tempfile,sys
run=Path(sys.argv[1]).resolve()/'experiments/run002'
authority=(run/'kernel/NativeMediaAuthority.h').read_text()
offer=(run/'render/RenderMediaFile.h').read_text()
vp9=next(s for s in offer.splitlines() if 'static constexpr unsigned vp9=' in s)
predicate=authority[authority.index('struct MediaReference {'):authority.index('struct MediaPermission {')]
cpp=r'''
#include "RenderMediaVld.h"
#include <cassert>
#include <cstdio>
struct MediaOffer {
#ifdef N150_DESKTOP_TILE_FILE
''' + vp9 + r'''
#endif
};
''' + predicate + r'''
int main(){
#ifdef N150_DESKTOP_TILE_FILE
    constexpr bool tiles=true;
#else
    constexpr bool tiles=false;
#endif
    constexpr unsigned avc=RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP;
    constexpr unsigned hevc=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
    constexpr unsigned vp=RENKU_VP9_0|RENKU_VP9_2;
    constexpr unsigned av=RENKU_AV1_MAIN|RENKU_AV1_MAIN10;
    unsigned allowed=0;
    for(unsigned mask=0;mask<2048;++mask) {
        MediaReference item{1,mask,0};
        const bool ok=mask && !(mask&~(avc|hevc|(tiles?vp:0))) && (!(mask&avc)||(mask&avc)==avc);
        assert(item.valid(1)==ok && !item.valid(2));
        if(item.valid(1)) ++allowed;
        if(mask&av) assert(!item.valid(1));
    }
    auto accepts=[](unsigned mask){return MediaReference{1,mask,0}.valid(1);};
    assert(accepts(avc) && accepts(hevc) && accepts(vp)==tiles && !accepts(av));
    printf("PROFILE_PREDICATE tiles=%d masks=2048 accepted=%u AVC=%d HEVC=%d VP9=%d AV1=%d GPU=NOT_RUN\n",
           tiles,allowed,accepts(avc),accepts(hevc),accepts(vp),accepts(av));
}
'''
with tempfile.TemporaryDirectory() as work:
    app=Path(work)/'probe'
    for flags in ([],['-DN150_DESKTOP_TILE_FILE=1']):
        sp.run(['g++','-std=c++17','-Wall','-Werror','-O2','-fsanitize=undefined','-fno-sanitize-recover=all',
                *flags,'-I'+str(run/'render'),'-x','c++','-o',app,'-'],input=cpp,text=True,check=True)
        sp.run([app],check=True)
