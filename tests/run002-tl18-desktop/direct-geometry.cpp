// SPDX-License-Identifier: MIT
#include "N150DirectGeometry.h"
#include <cassert>
#include <stdio.h>
#include <initializer_list>

using n150_direct::Geometry;
int main()
{
    Geometry g;
    assert(!g.accepts(1920,1080,0,0,0,0,8));
    assert(!g.begin(15,1080) && !g.begin(1920,1081));
    assert(!g.begin(4098,1080) && !g.begin(0,0));
    assert(g.begin(1920,1080));
    assert(!g.begin(1280,720));
    // Decode may already trim the AVFrame, or leave 8 coded bottom rows.
    for (unsigned depth : {8u,10u}) {
        assert(g.accepts(1920,1080,0,0,0,0,depth));
        assert(g.accepts(1920,1088,0,0,0,8,depth));
    }
    assert(g.accepts(1936,1096,9,7,7,9,10));
    assert(!g.accepts(1920,1088,0,0,0,0,8));
    assert(!g.accepts(1920,1088,0,0,0,7,8));
    assert(!g.accepts(1920,1088,0,0,0,9,8));
    assert(!g.accepts(1280,720,0,0,0,0,8));
    assert(!g.accepts(-1,1080,0,0,0,0,8));
    assert(!g.accepts(1920,-1,0,0,0,0,8));
    assert(!g.accepts(1921,1088,0,0,1,8,8));
    assert(!g.accepts(1920,1080,SIZE_MAX,0,0,0,8));
    assert(!g.accepts(1920,1080,0,SIZE_MAX,0,0,8));
    assert(!g.accepts(1920,1080,0,0,SIZE_MAX,0,8));
    assert(!g.accepts(1920,1080,0,0,0,SIZE_MAX,8));
    assert(!g.accepts(1920,1080,1,1,1919,1079,8));
    assert(!g.accepts(1920,1080,0,0,0,0,0));
    assert(!g.accepts(1920,1080,0,0,0,0,12));
    unsigned calls=0;
    auto imported=[&] { ++calls; return true; };
    auto refused=[&] { ++calls; return false; };
    // Worker uses this exact callback gate: reject malformed crop before
    // importing a surface, and never pin on a failed importer callback.
    assert(!g.offer(1920,1088,0,0,0,7,10,imported) && !calls);
    assert(!g.offer(1920,1088,0,0,0,8,8,refused) && calls==1);
    assert(g.offer(1920,1088,0,0,0,8,10,imported) && calls==2);
    assert(!g.offer(1920,1080,0,0,0,0,8,imported) && calls==2);
    assert(g.offer(1920,1080,0,0,0,0,10,imported) && calls==3);
    assert(g.width()==1920 && g.height()==1080);
    Geometry other;
    assert(other.begin(128,80) && other.offer(128,80,0,0,0,0,8,imported));
    assert(!other.offer(128,80,0,0,0,0,10,imported) && calls==4);
    assert(other.offer(128,96,0,0,0,16,8,imported) && calls==5);
    puts("DIRECT_VISIBLE_GEOMETRY=PASS crop=validated bitdepth=pinned resize=requires_reopen GPU=NOT_RUN");
}
