# SPDX-License-Identifier: MIT
"""Use the real desktop service with a kernel-side RAM publisher fixture."""
from pathlib import Path
import sys
w=Path(sys.argv[1])
t=Path(__file__).parent
console=(w/'staged/console.inc').read_text()
start='#if defined(N150_DESKTOP_SESSION) && !defined(_BOOT_MODE)\nnamespace n150_gate {\nstruct PassiveCursor'
assert console.count(start)==1
(w/'ram-console.inc').write_text(console[console.index(start):])
panel=(w/'panel.cpp').read_text()
def replace(a,b):
    global panel
    assert panel.count(a)==1,a
    panel=panel.replace(a,b)
hook='const void* get_boot_item(const char* item,size_t* n) {'
replace(hook,hook+'''
    if (!strcmp(item,RENKU_CPU_DISPLAY_ITEM)) {
        extern const n150_cpu_display* ramTable(size_t*);
        return ramTable(n);
    }
''')
lookup='status_t get_area_info(area_id id,area_info* out)\n{'
replace(lookup,lookup+'''
    if (id==81 || id==82) {
        extern status_t ramInfo(int32_t,area_info*);
        return ramInfo(id,out);
    }
''')
if sys.argv[2:] == ['1']:
    (w/'panel.cpp').write_text(panel)
    sys.exit(0)
# Only the host's provider lookup, bind and stop shims are adapted.
replace('*out=&provider->info;', '''extern module_info* ramStartup();
        *out=ramStartup();''')
start=panel.index('BRIDGE void handoffDesktop() {')
end=panel.index('BRIDGE int panelOpen(',start)
vm=(t/'ram-owner.inc').read_text().split('static uint64_t table[512];',1)[0]
bridge=vm+r'''
static n150_cpu_update publication{};
module_info* ramStartup()
{
    static auto delegate=*provider;
    delegate.start=[](uint64_t publisher)->status_t {
        assert(publisher==sPublisher && !held && !clones);
        ramTeam=53;
        sConsole={9,1200,1920,32,4,4800,uintptr_t(gop)};
        publication={{publisher,31,17,ramTeam},1,1,{{0,0,1200,1920}}};
        int32_t staging=-1;
        assert(owner->ram_open(publication.binding,&staging)==B_OK && staging==81);
        memcpy(image[0],gop,bytes);
        ++image[0][0];
        assert(owner->ram_publish(publication)==B_OK && spans==1920 && !memcmp(gop,image[0],bytes));
        assert(owner->ram_pause(publication.binding)==B_OK && !held);
        const auto rc=provider->start(publisher);
        assert(rc==B_OK && held && !clones && !n150_gate::canClone(17));
        return rc;
    };
    return &delegate.info;
}
BRIDGE void handoffDesktop() {
    assert(held && !clones && !n150_gate::canClone(17) && !n150_gate::canClone(9));
    assert(provider->cloned(sPublisher)==B_OK);
    // Early shutdown children share the synthetic panel memfd. Snapshot
    // their last image before checking the untouched portion of a dirty update.
    memcpy(image[0],gop,bytes);
    publication.sequence=2;
    publication.rect[0]={1199,1919,1,1};
    ++image[0][words-1];
    assert(owner->ram_publish(publication)==B_OK && spans==1921 && !memcmp(gop,image[0],bytes));
}
BRIDGE int stopDisplay() {
    assert(provider->stop(sPublisher)==B_OK && !held && !clones && panelReturned());
    auto& b=publication.binding;
    assert(owner->ram_resume(b,32)==B_OK);
    b.generation=32;
    publication.sequence=1;
    publication.rect[0]={0,0,1200,1920};
    for (unsigned i=0;i<words;++i) image[0][i]=0x1234abcd+i;
    assert(owner->ram_publish(publication)==B_OK && !memcmp(gop,image[0],bytes));
    publication.sequence=2;
    publication.rect[0]={1199,1919,1,1};
    ++image[0][words-1];
    assert(owner->ram_publish(publication)==B_OK && !memcmp(gop,image[0],bytes));
    assert(!owner->clone_ready(sPublisher) && owner->ram_close(b)==B_OK && freed==2);
    printf("RAM_SERVICE model_before=2304000 live_spans=%u returned=2304000 dirty=1 physical_clones=%u GPU=NOT_RUN\n",spans-3841,clones);
    return device_free(published);
}
'''
(w/'panel.cpp').write_text(panel[:start]+bridge+panel[end:])
