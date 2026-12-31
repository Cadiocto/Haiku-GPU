# SPDX-License-Identifier: MIT
"""Instrument only the RAM fixture, never the production publisher or gate."""
from pathlib import Path
import sys

src = Path(sys.argv[1]).read_text()

def replace(needle: str, replacement: str) -> None:
    global src
    if src.count(needle) != 1:
        raise ValueError(f'panel fixture anchor changed: {needle!r}')
    src = src.replace(needle, replacement)

replace('#include "NativeDisplayOwner.h"', '''#include "NativeDisplayOwner.h"
#include "NativeRenderService.h"
static n150_render_service_info desktopStub{};
static unsigned desktopGets, desktopStarts, desktopPuts, desktopClones, desktopStops;
''')
replace('    else std::abort();\n    ++refs;', '''    else if (!strcmp(n, RENKU_N150_RENDER_SERVICE)) {
        ++desktopGets;
        *out=&desktopStub.info;
    } else std::abort();
    ++refs;''')
replace('    if (!strcmp(n,RENKU_N150_BOOT_EXERCISE)) ++exercisePuts;', '''    if (!strcmp(n,RENKU_N150_BOOT_EXERCISE)) ++exercisePuts;
    if (!strcmp(n,RENKU_N150_RENDER_SERVICE)) ++desktopPuts;''')
replace('int main(int argc,char** argv)', 'int originalPanelMain(int argc,char** argv)')
replace('    puts("PASS panel host");\n}', '    puts("PASS panel host");\n    return 0;\n}')
# The production provider is deliberately never loaded: the attempted startup
# ends at the instrumented service boundary. No engine/hardware is exercised.
src += r'''
int main(int argc,char** argv)
{
    assert(argc==3);
    const bool expectPassive=!strcmp(argv[1],"passive");
    assert(expectPassive || !strcmp(argv[1],"known-limit"));
    fault=argv[2];
    const bool valid=!strcmp(fault,"valid");
    assert(valid || !strcmp(fault,"sid-missing") || !strcmp(fault,"sid-short") || !strcmp(fault,"sid-zero"));
    setup();
    desktopStub.start=[](uint64_t publisher)->status_t {
        assert(publisher && publisher==sPublisher && reserved && panelLive && !held && !clones);
        ++desktopStarts;
        return B_NOT_ALLOWED; // deliberate stop before actual service work
    };
    desktopStub.cloned=[](uint64_t)->status_t { ++desktopClones; return B_BAD_DATA; };
    desktopStub.stop=[](uint64_t)->status_t { ++desktopStops; return B_BAD_DATA; };
    void* a=nullptr;
    assert(device_open(name,0,&a)==B_OK && a && reserved && panelLive && !clones && !held);
    unsigned expected=valid && !expectPassive ? 1:0;
    assert(desktopGets==expected && desktopStarts==expected && desktopPuts==expected);
    assert(!desktopClones && !desktopStops && !exerciseGets && !starts);
    void* b=nullptr;
    assert(device_open(name,0,&b)==B_OK && b==a);
    assert(desktopStarts==expected && desktopGets==expected);
    // The CPU scanout is still usable via the genuine checked clone path.
    n150_mapping d{};
    assert(device_ioctl(a,N150_CLONE_PANEL,&d,sizeof d)==B_OK);
    assert(d.area==30 && d.stride==4800 && client!=primary && clones==1 && !held);
    for (unsigned i:{0u,1024u,1199u,1200u,unsigned(words-1)})
        assert(client[i]==gop[i] && gop[i]==0x163785u*i+23);
    uint32_t logical[4*1920]{},tile[16]{};
    for (unsigned y=0;y<4;++y) for (unsigned x=0;x<4;++x)
        logical[1920*y+x]=1+4*y+x;
    Run002StageQuarterTurn(reinterpret_cast<uint8_t*>(logical+3),1920*4,-4,4,4,tile,4);
    for (unsigned y=0;y<4;++y) {
        Run002StoreFrontRow(reinterpret_cast<uint8_t*>(client+(1916+y)*1200),tile+y*4,4);
        for (unsigned x=0;x<4;++x) assert(gop[(1916+y)*1200+x]==logical[x*1920+3-y]);
    }
    uint64_t lease=0;
    assert(owner->hold_display(&lease)==B_OK && lease);
    assert(owner->screen(lease,N150_SCREEN_TAKE,false)==N150_GATE_ALIAS);
    assert(owner->release_display(lease,true)==B_OK);
    assert(device_free(b)==B_OK && reserved && cloneLive);
    assert(device_close(a)==B_OK && device_free(a)==B_OK);
    assert(!reserved && !refs && !panelLive && !cloneLive && !held);
    // Prove the existing gate intentionally retains the historical Shared bit
    // after clone revoke, panel area deletion and first reopen.
    assert((n150_gate::sample()&n150_gate::Shared) && !(n150_gate::sample()&n150_gate::MayClone));
    clones=0;
    assert(device_open(name,0,&a)==B_OK && reserved && panelLive && !clones);
    assert(desktopStarts==expected && desktopGets==expected);
    lease=0;
    assert(owner->hold_display(&lease)==B_OK && lease);
    assert(owner->screen(lease,N150_SCREEN_TAKE,false)==N150_GATE_ALIAS);
    assert(owner->release_display(lease,true)==B_OK);
    // Display attach/reopen remains available; exclusive experimental
    // admission remains impossible even after old clones were revoked.
    d={};
    assert(device_ioctl(a,N150_CLONE_PANEL,&d,sizeof d)==B_OK && d.stride==4800);
    assert(device_free(a)==B_OK && !reserved && !refs && !panelLive && !cloneLive && !held);
    assert(desktopGets==expected && desktopStarts==expected && desktopPuts==expected
        && !desktopClones && !desktopStops && !exerciseGets && !starts);
    printf("DESKTOP_BOOT_FIXTURE=%s session=%s auto_gets=%u auto_starts=%u clone_rotation=OK reopen=OK post_share_take=REFUSED post_reopen_take=REFUSED SERVICE_WORK=0 GPU=NOT_RUN\n",
        expectPassive ? "PASSIVE" : "KNOWN_LIMIT",fault,desktopGets,desktopStarts);
}
'''
Path(sys.argv[2]).write_text(src)
