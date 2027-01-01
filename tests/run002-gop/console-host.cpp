// SPDX-License-Identifier: MIT
#include "services.h"
#include "../../experiments/run002/ScanoutGgtt.h"

// Every scenario gets its own fresh synthetic boot.
constexpr uint64_t page=4096, backingA=64*1024*1024, backingB=96*1024*1024;
static n150_gate_backing inventory;
static void collect()
{
    using namespace n150_copy;
    static_assert(kScanoutRuns==58 && kScanoutPages==2250);
    uint64_t entries[kScanoutPages];
    for (unsigned i=0;i<kScanoutPages;++i)
        entries[i]=(i<1000 ? backingA+i*page : backingB+(i-1000)*page)|1;
    ScanoutInventory actual{};
    assert(collectScanout(entries,kScanoutPages,actual)==ScanoutRead::Observed);
    assert(actual.pages==2250 && actual.runs==2);
    inventory.aperture={kBase,kLength};
    inventory.count=actual.runs;
    for (unsigned i=0;i<actual.runs;++i)
        inventory.ranges[i]={actual.physical[i].start,actual.physical[i].bytes};
    entries[kScanoutPages-1]=entries[0];
    assert(collectScanout(entries,kScanoutPages,actual)==ScanoutRead::Alias);
}
static int panel;
static int gop;
static uint64_t token;
static int mapPanel(uint64_t pa=kBase,size_t length=kLength,uint32 prot=16,uint32 spec=kSpec)
{
    void* va=nullptr;
    return map_physical_memory("N150 firmware scanout",pa,length,spec,prot,&va);
}
static int clonePanel(int id,bool kernel=true)
{
    void* va=nullptr;
    return vm_clone_area(B_CURRENT_TEAM,"clone",&va,0,3,0,id,kernel);
}
static int take() { return service->acquire(10,11,kBase,kLength,gop,panel,&inventory,&token); }
static void hold()
{
    assert(take()==0 && token && service->check(token,true)==0);
    assert(service->check(token,false)==N150_GATE_LOST);
    assert(service->enter(token,false)==N150_GATE_LOST);
    assert(service->enter(token,true)==N150_GATE_LOST);
    assert(service->confirm(token,&inventory)==0 && service->check(token,false)==0);
}
static void initialize()
{
    collect();
    assert(n150_gate::init(kBase,kLength));
    kernel_args args={{true,{kBase,kLength+4096},1200,1920,32,4800},0,0,nullptr,nullptr};
    assert(frame_buffer_console_init(&args)==B_NO_INIT);
    assert(frame_buffer_console_init_post_vm(&args)==(failInstall?B_ERROR:0));
    assert(frame_buffer_console_init_post_modules(&args)==0);
#if !OLD
    assert(typeChanges==1);
    args.frame_buffer.physical_buffer.start+=page;
    assert(frame_buffer_console_init_post_modules(&args)==B_NOT_ALLOWED && typeChanges==1);
#endif
    assert(fbRecord==&sBootInfo);
    gop=sBootInfo.area;
    if (failInstall) { assert(!service); return; }
    panel=mapPanel();
    assert(panel>0 && gop>0 && gop!=panel);
#if OLD
    // The pinned console has no gate. Supply the *same* external interval
    // to both versions and inspect actual bytes, never a success flag.
    assert(!service);
    assert(n150_gate::mapped(true,gop) && n150_gate::mapped(false,panel));
    service=&n150_gate::sService;
#else
#ifdef N150_DESKTOP_SESSION
    assert(service==&n150_gate::sService && service->version==4);
#else
    assert(service==&n150_gate::sService && service->version==3);
#endif
    assert(areas[gop].protection==0x30 && areas[panel].protection==0x10);
    assert(areas[gop].type==B_WRITE_COMBINING_MEMORY && areas[panel].type==areas[gop].type);
    assert(VMAddressSpace::Kernel()->map.pages==2*2250);
#endif
    boot_splash_init(glyphs);
}

static void concurrent(bool cursor,bool timeout,bool reset=false)
{
    console_move_cursor(0,0);
    const int before=enables.load();
    std::thread writing([&]{
        stopAtSpan=true;
        if (cursor) console_move_cursor(1,1);
        else console_fill_glyph(1,2,4,3,'A',0x10);
        assert(irq==0 && accessDepth==0);
    });
    {
        std::unique_lock<std::mutex> l(eventLock);
        changed.wait(l,[]{return blocked;});
        assert(enables==before+1 && disables==enables);
        drainAllowed=!timeout;
    }
    int result=-1;
    std::thread taking([&]{ result=take(); });
    if (timeout) {
        taking.join();
        assert(result==N150_GATE_WRITER && waits==100 && !token);
    } else {
        std::unique_lock<std::mutex> l(eventLock);
        changed.wait(l,[]{return draining;});
        assert(n150_gate::sample()&n150_gate::Closing);
        assert(!n150_gate::Writer().active());
        assert(clonePanel(panel)==B_NOT_ALLOWED);
        assert(take()==N150_GATE_BUSY);
        if (reset) {
            assert(frame_buffer_update(0,0,0,0,0)==B_BUSY);
            assert(n150_gate::sample()&n150_gate::Revoked);
        }
    }
    {
        std::lock_guard<std::mutex> l(eventLock); released=true; changed.notify_all();
    }
    writing.join();
    assert(enables==before+(cursor?2:12) && enables==disables);
    if (cursor) assert(sConsole.cursor_x==1 && sConsole.cursor_y==1);
    if (!timeout) {
        { std::lock_guard<std::mutex> l(eventLock); drainAllowed=false; changed.notify_all(); }
        taking.join();
        if (reset) {
            assert(result==N150_GATE_LOST && !token && take()==N150_GATE_LOST);
            assert(frame_buffer_update(0,0,0,0,0)==B_OK && sConsole.frame_buffer==addr_t(pixels));
            return;
        }
        assert(result==0);
    } else hold();
    assert(service->finish(token)==0);
}

// Exercise the real map path with the half-open examples on both the
// aperture and the second discontiguous run. All requests are writable.
static void rangesAt(uint64_t lo,uint64_t size)
{
    const uint64_t hi=lo+size;
    const struct { uint64_t start,length; bool allowed; } examples[]={
        {lo-page,page,true},{hi,page,true},{lo-page,page+1,false},
        {hi-1,page,false},{lo,page,false},{hi-page,page,false},
        {lo+page,page,false},{lo-page,size+page*2,false},{lo,size,false},
        {hi,0,false},{UINT64_MAX-page+1,page,false},{lo,UINT64_MAX,false}
    };
    for (auto r:examples) {
        const int area=mapPanel(r.start,r.length,48);
        assert(r.allowed ? area>0 : area==B_NOT_ALLOWED);
    }
}
static void raceBacking(bool after)
{
    stopAtMark=int(after);
    int area=-1;
    std::thread mapping([&]{ area=mapPanel(backingB+page,4096,48); });
    {
        std::unique_lock<std::mutex> l(eventLock);
        changed.wait(l,[]{return blocked;});
    }
    assert(take()==0);
    assert(service->confirm(token,&inventory)==(after ? N150_GATE_ALIAS : 0));
    {
        std::lock_guard<std::mutex> l(eventLock); released=true; changed.notify_all();
    }
    mapping.join();
    assert(area==B_NOT_ALLOWED);
    assert(service->finish(token)==(after ? N150_GATE_RETURNED_REVOKED : 0));
}

static void ggttScenario(const char* which)
{
    constexpr uint64_t bar=0x90000000, table=bar+0x800000, first=table+127*page;
    constexpr uint64_t second=first-page;
    assert(reservation==&n150_gate::sGgttService && reservation->version==4);
    auto& gate=*reservation;
    inventory.aperture={kBase,256u<<20};
    void* cpu=nullptr;
    assert(!gate.bind(11,bar,64) && !gate.permit(11,first) && gate.map(11,first,&cpu)<0);
    if (!strcmp(which,"ggtt-history")) assert(mapPanel(first,page,48)>0);
    assert(take()==0 && !gate.bind(11,bar,64) && !gate.permit(11,first));
    assert(service->confirm(token,&inventory)==0);
    assert(!gate.bind(10,bar,64) && !gate.bind(11,bar+page,64));
    assert(!gate.bind(11,bar,0) && !gate.bind(11,kBase,64));
    if (!strcmp(which,"ggtt-before-bind")) assert(mapPanel(first,page,48)>0);
    assert(gate.bind(11,bar,64) && !gate.bind(11,bar,128));
    assert(!gate.permit(11,first) && service->enter(token,true)==0);
    assert(!gate.permit(11,first) && service->leave(token,true)==0);
    assert(service->enter(token,false)==0);
    assert(!gate.permit(10,first) && !gate.permit(11,first+1));
    assert(!gate.permit(11,table) && !gate.permit(11,table+page));
    assert(!gate.permit(11,table-page) && !gate.permit(11,first+page));
    assert(!gate.permit(11,table+(2u<<20)) && !gate.permit(11,UINT64_MAX-page+1));
    assert(gate.map(11,first,&cpu)<0);
    if (!strcmp(which,"ggtt-mark-first") || !strcmp(which,"ggtt-mark-last")) {
        const bool after=!strcmp(which,"ggtt-mark-first");
        stopAtMark=int(after);
        int id=-1;
        std::thread racing([&]{ id=mapPanel(first,page,48); });
        {
            std::unique_lock<std::mutex> l(eventLock);
            changed.wait(l,[]{return blocked;});
        }
        assert(gate.permit(11,first)==!after);
        {
            std::lock_guard<std::mutex> l(eventLock); released=true; changed.notify_all();
        }
        racing.join();
        assert(id==B_NOT_ALLOWED && service->leave(token,false)==0 && service->finish(token)==0);
        return;
    }
    const bool prior=!strcmp(which,"ggtt-history") || !strcmp(which,"ggtt-before-bind")
        || !strcmp(which,"ggtt-before-permit");
    if (!strcmp(which,"ggtt-before-permit")) {
        const int id=mapPanel(first,page,48);
        assert(id>0 && vm_delete_area(1,id,true)==0);
    }
    assert(gate.permit(11,first)==!prior);
    assert(!gate.permit(11,first) && !gate.bind(11,bar,64));
    assert(gate.permit(11,second));
    assert(!gate.permit(11,second) && gate.map(12,second,&cpu)<0);
    if (prior) assert(gate.map(11,first,&cpu)<0);
    if (!strcmp(which,"ggtt-cap")) {
        for (unsigned i=2;i<n150_gate::kGgttSlots;++i) assert(gate.permit(11,first-i*page));
        assert(!gate.permit(11,first-n150_gate::kGgttSlots*page));
    }
    if (!strcmp(which,"ggtt-revoke")) {
        n150_gate::emergency();
        assert(gate.map(11,second,&cpu)<0 && !gate.permit(11,second-page));
        assert(service->leave(token,false)==N150_GATE_LOST);
        assert(service->finish(token)==N150_GATE_RETURNED_REVOKED);
        return;
    }
    if (!strcmp(which,"ggtt-managed")) {
        managedPfn=second/page;
        assert(gate.map(11,second,&cpu)<0 && !cpu);
        managedPfn=0;
        assert(gate.map(11,second,&cpu)<0 && !cpu);
        assert(service->leave(token,false)==0 && service->finish(token)==0);
        return;
    }
    if (!strcmp(which,"ggtt-failure")) {
        failMapAfter=0;
        assert(gate.map(11,second,&cpu)<0 && !cpu && !reservations && areas[areaCount].id==-1);
        assert(gate.map(11,second,&cpu)<0 && service->leave(token,false)==0 && service->finish(token)==0);
        return;
    }
    assert(service->leave(token,false)==0 && gate.map(11,second,&cpu)<0);
    assert(service->enter(token,false)==0);
    const int id=gate.map(11,second,&cpu);
    assert(id>0 && cpu && areas[id].size==page && areas[id].type==B_UNCACHED_MEMORY);
    assert(areas[id].protection==48 && areas[id].cache->base==second);
    assert(gate.map(11,first,&cpu)<0 && service->leave(token,false)==0);
    assert(gate.map(11,second,&cpu)<0 && !cpu && !gate.permit(11,second-page));
    assert(service->finish(token)==N150_GATE_BUSY);
    assert(vm_set_area_memory_type(id,second,B_WRITE_COMBINING_MEMORY)==B_NOT_ALLOWED);
    assert(vm_change_clones_to_null_areas(id)==B_NOT_ALLOWED && clonePanel(id)==B_NOT_ALLOWED);
    // Generic mapping, including exact kernel UC and vector aliases, must
    // be rejected independently of name, access flags or alignment.
    assert(map_physical_memory("n150 leased GGTT UC",second,page,
        B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY,48,&cpu)==B_NOT_ALLOWED);
    assert(mapPanel(second-1,2,48)==B_NOT_ALLOWED && mapPanel(second+page-1,2,48)==B_NOT_ALLOWED);
    generic_io_vec vec[2]={{second-page,page},{second,page}};
    assert(vm_map_physical_memory_vecs(1,"vec",&cpu,4,nullptr,3,vec,2)==B_NOT_ALLOWED);
    assert(vm_memset_physical(second,0,1)==B_NOT_ALLOWED);
    assert(vm_memcpy_to_physical(second,pixels,page,false)==B_NOT_ALLOWED);
    assert(vm_delete_area(1,id,false)!=B_OK && service->finish(token)==N150_GATE_BUSY);
    assert(vm_delete_area(1,id,true)==0 && service->finish(token)==0);
    assert(gate.map(11,second,&cpu)<0 && mapPanel(second,page,48)==B_NOT_ALLOWED);
    // Even reusing the display epoch cannot replay a consumed grant.
    hold();
    assert(!gate.bind(11,bar,64) && !gate.permit(11,second-page));
    assert(gate.map(11,first,&cpu)<0 && service->finish(token)==0);
}

#ifdef N150_DESKTOP_SESSION
#include "return.inc"
#include "ram-publish.inc"
static void passiveRows(const char* mode)
{
    using namespace n150_gate;
    alignas(4096) static uint8_t image[kLength],expected[kLength];
    static_assert(kLength==1200*1920*4);
    for (unsigned i=0;i<kLength;i++) image[i]=uint8_t(i*19u+i/4800u+17u);
    PassiveCursor cursor{11,41,0,panel};
    PassiveFrame q{11,41,1,1,{{0,0,1200,1920}}};
    const int initial=ranges;
    const auto publish=[&]() { return publishPassiveFrame(cursor,q,image,kLength); };
    assert(!sample() && !canClone(gop) && !canClone(panel));
    if (!strcmp(mode,"passive-share")) {
        assert(service->share(panel)==N150_GATE_OK);
        const uint64_t prior=sample();
        assert((prior&Shared) && publish()==B_BUSY && !cursor.completed);
        assert(prior==sample() && !memcmp(expected,pixels,kLength) && ranges==initial);
        assert(take()==N150_GATE_ALIAS);
        puts("PASS shared panel lifetime unchanged, no passive copy, no TAKE");
        return;
    }
    if (!strcmp(mode,"passive-revoke")) {
        status_t rc=B_OK;
        std::thread writing([&]{
            stopAtSpan=true;
            rc=publish();
            assert(!irq && !accessDepth);
        });
        {
            std::unique_lock<std::mutex> l(eventLock);
            changed.wait(l,[]{return blocked;});
            assert(sample()==(Writing|Changing) && ranges==initial+1);
            assert(!Writer().active() && !beginChange() && take()==N150_GATE_BUSY);
            assert(service->share(panel)==N150_GATE_BUSY && !canClone(panel));
            emergency();
            released=true;
            changed.notify_all();
        }
        writing.join();
        assert(rc!=B_OK && !cursor.completed && sample()==Revoked && ranges==initial+1);
        memcpy(expected,image,4800);
        assert(!memcmp(expected,pixels,kLength) && publish()!=B_OK && !cursor.completed);
        puts("PASS revoke after first row, no receipt, nested writer/share/remap/TAKE blocked");
        return;
    }
    assert(publishPassiveFrame(cursor,q,nullptr,kLength)==B_BAD_VALUE);
    assert(publishPassiveFrame(cursor,q,image,kLength-1)==B_BAD_VALUE);
    assert(publishPassiveFrame(cursor,q,image+4,kLength)==B_BAD_VALUE);
    assert(publishPassiveFrame(cursor,q,pixels,kLength)==B_NOT_ALLOWED);
    assert(publishPassiveFrame(cursor,q,pixels+4096,kLength)==B_NOT_ALLOWED);
    q.rect[0].width=1199; assert(publish()==B_BAD_VALUE);
    q.rect[0].width=1200;
    cursor.panel++; assert(publish()==B_NOT_ALLOWED); cursor.panel--;
    q.publisher--; assert(publish()==B_NOT_ALLOWED); q.publisher++;
    q.generation++; assert(publish()==B_NOT_ALLOWED); q.generation--;
    q.sequence=0; assert(publish()==B_NOT_ALLOWED);
    q.sequence=2; assert(publish()==B_NOT_ALLOWED); q.sequence=1;
    q.count=5; assert(publish()==B_BAD_VALUE); q.count=1;
    { Writer busy; assert(busy.active() && publish()==B_BUSY); }
    sConsole.bytes_per_row=4796; assert(publish()==B_NOT_ALLOWED); sConsole.bytes_per_row=4800;
    assert(!cursor.completed && ranges==initial && !sample() && !memcmp(expected,pixels,kLength));
    assert(publish()==B_OK && cursor.completed==1 && ranges==initial+1920);
    assert(!memcmp(image,pixels,kLength) && publish()==B_NOT_ALLOWED);
    memcpy(expected,image,kLength);
    memset(image,0x93,kLength);
    q.sequence=2; q.count=4;
    q.rect[0]={0,0,1,1}; q.rect[1]={1199,1919,1,1};
    q.rect[2]={61,5,1,1910}; q.rect[3]={30,97,413,1};
    for (unsigned i=0;i<4;i++) {
        const auto saved=q.rect[i];
        q.rect[i].x=UINT32_MAX; assert(publish()==B_BAD_VALUE); q.rect[i]=saved;
        q.rect[i].height=UINT32_MAX; assert(publish()==B_BAD_VALUE); q.rect[i]=saved;
        q.rect[i].width=0; assert(publish()==B_BAD_VALUE); q.rect[i]=saved;
        assert(cursor.completed==1 && ranges==initial+1920 && !memcmp(expected,pixels,kLength));
    }
    for (auto r:q.rect) for (unsigned y=r.y;y<r.y+r.height;y++) {
        const unsigned pos=y*4800+4*r.x;
        memcpy(expected+pos,image+pos,r.width*4);
    }
    assert(publish()==B_OK && cursor.completed==2 && !memcmp(expected,pixels,kLength));
    assert(ranges==initial+1920+1913 && !irq && !accessDepth && !sample());
    q.sequence=3;
    assert(!canClone(panel) && !canClone(gop) && VMAddressSpace::Kernel()->map.pages==2*2250);
    hold();
    assert(publish()==B_BUSY && cursor.completed==2);
    assert(service->finish(token)==N150_GATE_OK);
    assert(publish()==B_BUSY && cursor.completed==2 && !memcmp(expected,pixels,kLength));
    puts("PASS 2304000 pixels + four rectangles, 3833 spans, unchanged ABI, TAKE/CONFIRM/FINISH");
}
#endif

int main(int argc,char** argv)
{
    assert(argc==2);
    const char* which=argv[1];
    if (!strcmp(which,"partial-gop")) {
        assert(n150_gate::init(kBase,kLength));
        kernel_args args={{true,{kBase,kLength+4096},1200,1920,32,4800},0,0,nullptr,nullptr};
        assert(frame_buffer_console_init(&args)==B_NO_INIT);
        failMapAfter=1100;
        if (frame_buffer_console_init_post_vm(&args)!=B_BUSY) return 93;
        assert(!reservations && areas[areaCount].id==-1 && !service && !fbRecord);
        assert(n150_gate::get(n150_gate::state.gop)==-1 && !n150_gate::sample());
        std::puts("GOP partial-gop PASS no incomplete receipt");
        return 0;
    }
    failInstall=!strcmp(which,"no-service");
    initialize();
    if (failInstall) {
        assert(!n150_gate::canClone(gop));
        std::puts("GOP no-service PASS missing boot item, GOP still fenced");
        return 0;
    }
#ifdef N150_DESKTOP_SESSION
    if (!strncmp(which,"ram-",4)) { ramPublish(which); return 0; }
    if (!strncmp(which,"return-",7)) { returnedRows(which); return 0; }
    if (!strcmp(which,"passive") || !strcmp(which,"passive-revoke") || !strcmp(which,"passive-share")) {
        passiveRows(which);
        return 0;
    }
#endif
    if (!strncmp(which,"ggtt-",5)) {
        ggttScenario(which);
    } else if (!strcmp(which,"glyph")) {
        hold();
        uint8 before=pixels[0];
        console_put_glyph(0,0,'A',0x10);
        if (pixels[0]!=before) return 86;
        int w,h;
        assert(console_get_size(&w,&h)==B_BUSY);
        console_move_cursor(3,3);
        console_fill_glyph(0,0,2,2,'A',0x10);
        console_blit(0,0,1,1,2,2);
        console_clear(0x10);
        boot_splash_set_stage(1);
        blue_screen_puts("saved");
        blue_screen_putchar('!');
        assert(!memcmp(n150_gate::transcript.bytes,"saved!",6));
        assert(enables==0 && !pixels[0]);
        assert(service->finish(token)==0);
        console_put_glyph(0,0,'A',0x10);
        assert(pixels[0]!=before);
        console_blit(0,0,1,1,2,2);
        console_clear(0x30);
        int after=enables;
        console_put_glyph(3000,0,'A',0x10);
        console_fill_glyph(0,3000,2,2,'A',0x10);
        assert(enables==after);
        assert(console_get_size(&w,&h)==0 && w==150 && h==120);
        uint8 splash=pixels[0];
        boot_splash_set_stage(1);
        assert(pixels[0]!=splash);
        boot_splash_uninit();
        assert(ranges>=1920 && enables==disables && !irq && !accessDepth);
        assert(frame_buffer_update(0,0,0,0,0)==B_OK);
    } else if (!strcmp(which,"mirror") || !strcmp(which,"mirror-late")) {
        inventory.aperture={kBase-page,kLength+3*page};
        if (!strcmp(which,"mirror")) {
            assert(mapPanel(kBase+kLength+page,page,48)>0);
            assert(take()==0 && service->confirm(token,&inventory)==N150_GATE_ALIAS);
            assert(service->finish(token)==N150_GATE_RETURNED_REVOKED);
        } else {
            hold();
            assert(mapPanel(kBase+kLength+page,page,48)==B_NOT_ALLOWED);
            assert(mapPanel(kBase+kLength+2*page,page,48)>0);
            assert(service->finish(token)==0);
        }
    } else if (!strcmp(which,"history") || !strcmp(which,"late")) {
        const bool late=!strcmp(which,"late");
        if (late) assert(take()==0);
        const int other=mapPanel(backingB+2*page,page,48);
        assert(other>0);
        if (!late) {
            queryResult=backingB+2*page;
            assert(clonePanel(other)>0);
            assert(vm_delete_area(1,other,true)==0);
            assert(take()==0);
        }
        if (service->confirm(token,&inventory)!=N150_GATE_ALIAS) return 91;
        assert(service->enter(token,false)==N150_GATE_LOST);
        assert(!n150_gate::Writer().active());
        assert(service->finish(token)==N150_GATE_RETURNED_REVOKED);
        assert(n150_gate::Writer().active() && take()==N150_GATE_LOST);
    } else if (!strcmp(which,"revoke")) {
        hold();
        assert(service->finish(token)==0 && service->share(panel)==0);
        const int old=clonePanel(panel);
        assert(old>0);
        revokeOnCache=true;
        if (clonePanel(panel)>=0) return 92;
        assert(!revokeOnCache && areas[old].cache_type==CACHE_TYPE_NULL);
        assert(clonePanel(panel)==B_NOT_ALLOWED && service->share(panel)==N150_GATE_BUSY);
        assert(vm_delete_area(1,panel,true)==0);
    } else if (!strcmp(which,"partial")) {
        assert(vm_delete_area(1,panel,true)==0);
        failMapAfter=1000;
        assert(mapPanel()==B_BUSY && !reservations && areas[areaCount].id==-1);
        assert(n150_gate::get(n150_gate::state.panel)==-1 && !n150_gate::sample());
        panel=mapPanel();
        assert(panel>0);
        hold();
        assert(service->finish(token)==0 && service->share(panel)==0);
        failMapAfter=2000;
        assert(clonePanel(panel)==B_BUSY && !reservations && areas[areaCount].id==-1);
        failWC=true;
        assert(clonePanel(panel)==B_BUSY && !reservations && areas[areaCount].id==-1);
        failWC=false;
        queryResult=kBase+page;
        assert(clonePanel(panel)==B_NOT_ALLOWED && areas[areaCount].id==-1);
        queryResult=kBase;
        assert(clonePanel(panel)>0);
    } else if (!strcmp(which,"physical")) {
        hold();
        assert(vm_set_area_memory_type(gop,kBase,B_UNCACHED_MEMORY)==B_NOT_ALLOWED);
        assert(vm_set_area_memory_type(panel,kBase,B_UNCACHED_MEMORY)==B_NOT_ALLOWED);
        assert(typeChanges==2);
        addr_t ptr=0;
        void* handle=nullptr;
        assert(vm_get_physical_page(kBase,&ptr,&handle)==B_NOT_ALLOWED);
        assert(vm_get_physical_page_debug(backingB+page,&ptr,&handle)==B_NOT_ALLOWED);
        assert(vm_get_physical_page_current_cpu(backingA,&ptr,&handle)==B_NOT_ALLOWED);
        assert(vm_memset_physical(backingB-1,0,2)==B_NOT_ALLOWED);
        assert(vm_memcpy_to_physical(backingA,pixels,page,false)==B_NOT_ALLOWED);
        assert(directCalls==0 && service->check(token,false)==0);
        assert(vm_get_physical_page(backingA-page,&ptr,&handle)==0 && directCalls==1);
        vm_memcpy_physical_page(backingB,kBase);
        assert(directCalls==1 && service->check(token,true)==N150_GATE_ALIAS);
        assert(service->finish(token)==N150_GATE_ALIAS);
    } else if (!strcmp(which,"ranges")) {
        hold();
        rangesAt(kBase,kLength);
        rangesAt(backingB,1250*page);
        rangesAt(backingA,1000*page);
        void* va=nullptr;
        generic_io_vec vec[2]={{kBase-page,page},{backingB+2*page,page}};
        assert(vm_map_physical_memory_vecs(1,"vec",&va,4,nullptr,3,vec,2)==B_NOT_ALLOWED);
        vec[0].base=backingB-page;
        vec[1].base=backingA-page;
        const int id=vm_map_physical_memory_vecs(1,"vec",&va,4,nullptr,3,vec,2);
        assert(id>0);
        queryResult=vec[0].base;
        assert(clonePanel(id)==B_NOT_ALLOWED);
        assert(service->finish(token)==0);
        assert(mapPanel(backingB+2*page,page,48)==B_NOT_ALLOWED);
    } else if (!strcmp(which,"mark-first") || !strcmp(which,"mark-last")) {
        raceBacking(!strcmp(which,"mark-first"));
    } else if (!strcmp(which,"changed")) {
        auto wrong=inventory;
        wrong.ranges[1].start=backingA;
        assert(service->acquire(10,11,kBase,kLength,gop,panel,&wrong,&token)==N150_GATE_ALIAS);
        wrong.ranges[1].start=UINT64_MAX-page+1;
        assert(service->acquire(10,11,kBase,kLength,gop,panel,&wrong,&token)==N150_GATE_ALIAS);
        wrong=inventory;
        wrong.ranges[0].bytes=0;
        assert(service->acquire(10,11,kBase,kLength,gop,panel,&wrong,&token)==N150_GATE_ALIAS);
        wrong=inventory;
        wrong.count=59;
        assert(service->acquire(10,11,kBase,kLength,gop,panel,&wrong,&token)==N150_GATE_ALIAS);
        assert(take()==0);
        inventory.ranges[1].start+=page;
        assert(service->confirm(token,&inventory)==N150_GATE_ALIAS);
        assert(service->enter(token,true)==N150_GATE_LOST);
        assert(service->finish(token)==N150_GATE_RETURNED_REVOKED);
    } else if (!strcmp(which,"rebind")) {
        hold();
        assert(service->finish(token)==0);
        inventory.ranges[1].start+=page;
        assert(take()==0 && service->confirm(token,&inventory)==N150_GATE_ALIAS);
        assert(service->finish(token)==N150_GATE_RETURNED_REVOKED);
    } else if (!strcmp(which,"exhaust")) {
        // Lost history capacity must not let an unknown page through.
        assert(n150_gate::observePhysical(UINT64_C(1)<<35,UINT64_C(1)<<35));
        assert(take()==0 && service->confirm(token,&inventory)==N150_GATE_ALIAS);
        assert(service->finish(token)==N150_GATE_RETURNED_REVOKED);
    } else if (!strcmp(which,"closing")) {
        concurrent(true,false,true);
    } else if (!strcmp(which,"scalar")) {
        // Even before the first hold no mapping or clone may escape.
        if (mapPanel(kBase+4096,4096,48)>=0) return 90;
        assert(clonePanel(gop)==B_NOT_ALLOWED && clonePanel(panel)==B_NOT_ALLOWED);
        assert(vm_delete_area(1,gop,true)==B_NOT_ALLOWED);
        assert(mapPanel(kBase,kLength,3)==B_NOT_ALLOWED);
        assert(mapPanel(kBase,kLength,16,4)==B_NOT_ALLOWED);
        assert(mapPanel(kBase,kLength,16|B_CLONEABLE_AREA)==B_NOT_ALLOWED);
        assert(mapPanel()==B_NOT_ALLOWED);
        hold();
        assert(mapPanel(kBase,kLength,48)==B_NOT_ALLOWED);
        assert(service->finish(token)==0);
    } else if (!strcmp(which,"clone")) {
        hold();
        if (clonePanel(panel)>=0) return 87;
        assert(clonePanel(gop)==B_NOT_ALLOWED && clonePanel(panel,false)==B_NOT_ALLOWED);
        assert(!(areas[panel].protection&B_SHARED_AREA));
        assert(vm_delete_area(1,panel,true)==B_NOT_ALLOWED);
        assert(service->share(panel)==N150_GATE_BUSY);
        assert(service->finish(token)==0);
        assert(clonePanel(panel)==B_NOT_ALLOWED);
        assert(service->share(panel)==0);
        int id=clonePanel(panel);
        assert(id>0 && areas[id].protection==0x2033 && areas[id].type==B_WRITE_COMBINING_MEMORY);
        assert(clonePanel(gop)==B_NOT_ALLOWED && take()==N150_GATE_ALIAS);
        assert(vm_delete_area(1,panel,true)==B_NOT_ALLOWED);
        assert(vm_change_clones_to_null_areas(panel)==0);
        assert(areas[id].cache_type==CACHE_TYPE_NULL);
        assert(clonePanel(panel)==B_NOT_ALLOWED && clonePanel(id)==B_NOT_ALLOWED);
        assert(service->share(panel)==N150_GATE_BUSY);
        assert(vm_delete_area(1,panel,true)==0);
        int old=panel;
        panel=mapPanel();
        assert(panel>0 && panel!=old && take()==N150_GATE_ALIAS && service->share(panel)==0);
        assert(clonePanel(panel)>0);
    } else if (!strcmp(which,"vector")) {
        void* va=nullptr;
        generic_io_vec vec[2]={{kBase-8192,4096},{kBase+kLength-4096,8192}};
        if (vm_map_physical_memory_vecs(1,"vec",&va,4,nullptr,3,vec,2)>=0) return 88;
        hold();
        assert(mapPanel(kBase+1,0,48)==B_NOT_ALLOWED);
        assert(mapPanel((UINT64_C(1)<<56)|kBase,4096,48)==B_NOT_ALLOWED);
        assert(mapPanel(kBase-1,2,48)==B_NOT_ALLOWED);
        assert(mapPanel(kBase+kLength-1,2,48)==B_NOT_ALLOWED);
        assert(mapPanel(kBase,kLength,0x130)==B_NOT_ALLOWED);
        assert(mapPanel()==B_NOT_ALLOWED);
        assert(mapPanel(UINT64_MAX-512,4096,48)==B_NOT_ALLOWED);
        assert(mapPanel(kBase-4096,4096,48)>0);
        assert(mapPanel(kBase+kLength,4096,48)>0);
        vec[1].base=kBase+kLength;
        changeVector=&vec[1];
        assert(vm_map_physical_memory_vecs(1,"vec",&va,4,nullptr,3,vec,2)==B_NOT_ALLOWED);
        assert(vec[1].base==kBase && !changeVector);
        assert(service->finish(token)==0);
        assert(vm_delete_area(1,panel,true)==0);
        failWC=true;
        assert(mapPanel()==B_BUSY);
        failWC=false;
        panel=mapPanel();
        assert(panel>0);
        hold();
    } else if (!strcmp(which,"cursor") || !strcmp(which,"fill") || !strcmp(which,"timeout")) {
        concurrent(!strcmp(which,"cursor"),!strcmp(which,"timeout"));
    } else if (!strcmp(which,"stale")) {
        assert(service->acquire(1,2,kBase,kLength,gop,panel+1,&inventory,&token)==N150_GATE_ALIAS);
        { n150_gate::Writer writer; assert(writer.active() && take()==N150_GATE_WRITER && waits==0); }
        hold();
        uint64_t old=token;
        assert(service->finish(token)==0);
        hold();
        assert(token!=old && service->finish(old)==N150_GATE_LOST);
        assert(service->enter(old,false)==N150_GATE_LOST);
        assert(service->leave(token,true)==N150_GATE_LOST);
        assert(service->check(token,false)==0);
        n150_gate::alias();
        assert(service->enter(token,true)==N150_GATE_ALIAS);
        assert(service->finish(token)==N150_GATE_ALIAS);
        assert(!n150_gate::Writer().active() && service->share(panel)==N150_GATE_BUSY);
    } else {
        hold();
        assert(service->enter(token,false)==0);
        if (!strcmp(which,"mode")) {
            assert(frame_buffer_update(0,0,0,0,0)==B_BUSY);
            assert(frame_buffer_update(12345,1,1,1,1)==B_BUSY);
            assert(sConsole.frame_buffer==addr_t(pixels) && sConsole.width==1200);
        } else if (!strcmp(which,"shutdown")) gKernelShutdown=true;
        else { assert(!strcmp(which,"kdl")); kdl("panic"); }
        if (service->enter(token,false)!=N150_GATE_LOST) return 89;
        assert(service->finish(token)==N150_GATE_BUSY);
        assert(service->leave(token,false)==N150_GATE_LOST);
        assert(service->enter(token,true)==0);
        assert(service->finish(token)==N150_GATE_BUSY);
        assert(service->leave(token,true)==0);
        assert(!n150_gate::Writer().active() && !waits);
        assert(service->finish(token)==N150_GATE_RETURNED_REVOKED);
        assert(n150_gate::Writer().active() && take()==N150_GATE_LOST);
        assert(service->share(panel)==0 && clonePanel(panel)>0);
    }
    std::printf("GOP %s PASS writes=%d spans=%d waits=%d\n",which,int(enables),int(ranges),int(waits));
}
