// SPDX-License-Identifier: MIT
// VM, team, panel memory and PCI are simulated. The GPU and render service
// are absent. An explicit kernel-side caller supplies the authenticated team.
static int ramTeam=47;
static int team_get_current_team_id() { return ramTeam; }
static bool gKernelStartup=false;
static bool are_interrupts_enabled() { return true; }
static bool IS_USER_ADDRESS(uintptr_t) { return false; }
static const auto& sBootInfo=fb;
static struct { int area,width,height,depth,bytes_per_pixel,bytes_per_row; uintptr_t frame_buffer; } sConsole;
alignas(4096) static uint32_t image[2][words];
static unsigned allocations,freed,spans;
status_t ramInfo(int32_t id,area_info* out)
{
    assert(!freed && (id==81 || id==82));
    *out={image[id-81],bytes,id,B_SYSTEM_TEAM,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA,B_FULL_LOCK};
    return B_OK;
}
namespace n150_gate {
struct StoreSpan { ~StoreSpan() { ++spans; } };
namespace ram_display {
static int32_t create_area(const char*,void** p,uint32_t spec,size_t n,uint32_t lock,uint32_t flags)
{
    assert(allocations<2 && spec==B_ANY_KERNEL_ADDRESS && n==bytes && lock==B_FULL_LOCK);
    assert(flags==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
    *p=image[allocations];
    return 81+allocations++;
}
static status_t get_memory_map(void* at,size_t size,physical_entry* entry,int count)
{
    const auto offset=uintptr_t(at)-uintptr_t(image);
    assert(offset<sizeof(image) && !(offset&4095) && size==4096 && count==1);
    *entry={0x20000000+offset,4096};
    return B_OK;
}
static int32_t delete_area(int32_t id)
{
    assert(id==82-int(freed));
    ++freed;
    return B_OK;
}
} // namespace ram_display
} // namespace n150_gate
#include "ram-console.inc"
const n150_cpu_display* ramTable(size_t* n)
{
    static auto t=n150_gate::cpuService();
    *n=sizeof(t);
    t=n150_gate::cpuService();
    if (injection("short-table")) --*n;
    if (injection("old-table")) --t.version;
    if (injection("missing-activate")) t.activate=nullptr;
    if (injection("gop-id") || injection("panel-id")) {
        t.open=[](const n150_cpu_binding&,int32_t* out)->int32_t {
            *out=injection("gop-id") ? 9:17;
            return B_OK;
        };
        t.close=[](const n150_cpu_binding&)->int32_t { return B_OK; };
    }
    return injection("missing-table") ? nullptr:&t;
}

static uint64_t table[512];
static unsigned opens;
static n150_va_ticket ticket{};
static void claim(uint64_t e)
{
    using namespace n150_gate;
    hostGgttPage=[](uint64_t pa,void** out)->int32_t {
        assert(pa==0x90808000 && !canRemoveVa() && !observePhysical(pa,4096));
        *out=table;
        return ++opens+40;
    };
    hostClock=[]()->uint64_t {return 100;};
    hostDrop=[](int32_t id)->int32_t {
        assert(canRemoveVa());
        removedGgttArea(id);
        return 0;
    };
    assert(!owner->screen(e,N150_SCREEN_ENTER,false));
    assert(takeoverGgtt(e,mmio,192,{0xa0000000,256u<<20},
        {0x7c000000,64u<<20},{0x200000,bytes},23));
    table[511]=1;
    assert(allocateGgtt(e,200,&ticket) && ticket.index==8);
    void* cpu=nullptr;
    assert(attachGgtt(&ticket,&cpu)==42 && opens==2 && cpu==table);
    assert(controlGgtt(&ticket,N150_VA_CLAIM));
    assert(!owner->screen(e,N150_SCREEN_LEAVE,false));
}
static void unclaim(uint64_t e)
{
    assert(!owner->screen(e,N150_SCREEN_ENTER,true));
    assert(!n150_gate::detachGgtt(&ticket,42));
    assert(!owner->screen(e,N150_SCREEN_LEAVE,true));
    assert(n150_gate::controlGgtt(&ticket,N150_VA_RETURN));
}

int main(int argc,char** argv)
{
    assert(argc==2);
    const char* mode=argv[1];
    const auto is=[&](const char* s){return !strcmp(mode,s);};
    handoff=1;
    setup();
    n150_gate::inheritGop(phys,bytes);
    sConsole={9,1200,1920,32,4,4800,uintptr_t(gop)};
    // Isolate this kernel-owner test from the legacy auto-start path.
    fault="sid-missing";
    void* file=nullptr;
    assert(device_open(name,0,&file)==B_OK && reserved && panelLive && !held);
    assert(!desktopGets && !desktopStarts && !desktopClones && !desktopStops);
    n150_cpu_update q{{sPublisher,31,17,ramTeam},1,1,{{0,0,1200,1920}}};
    auto& b=q.binding;
    int32_t id=-1;
    uint64_t e=0;
    auto open=[&](){return owner->ram_open(b,&id);};
    auto publish=[&](){return owner->ram_publish(q);};
    auto pause=[&](){return owner->ram_pause(b);};
    auto resume=[&](){return owner->ram_resume(b,32);};
    auto close=[&](){return owner->ram_close(b);};
    auto noClone=[&](){
        assert(!owner->clone_ready(sPublisher) && !n150_gate::canClone(17) && !clones);
        assert(!(n150_gate::sample()&(n150_gate::Shared|n150_gate::MayClone)));
    };
    for (auto f:{"short-table","old-table","missing-activate","missing-table"}) {
        fault=f;
        assert(open()==B_NOT_SUPPORTED && !allocations && id==-1);
    }
    for (auto f:{"gop-id","panel-id"}) {
        fault=f;
        assert(open()==B_BAD_DATA && !allocations && id==-1);
    }
    fault="";
    ++b.publisher; assert(open()!=B_OK); --b.publisher;
    ++b.panel; assert(open()!=B_OK); --b.panel;
    ++b.team; assert(open()!=B_OK); --b.team;
    assert(!allocations && open()==B_OK && id==81 && allocations==2 && open()!=B_OK);
    noClone();
    if (is("detach")) {
        assert(owner->detach(sPublisher)==B_BUSY && !freed && panelLive && sPanel->retained);
        assert(publish()!=B_OK && close()!=B_OK && owner->info.ops(B_MODULE_UNINIT)==B_BUSY);
        puts("RAM_OWNER detach=retained no_clone=1 GPU=NOT_RUN");
        return 0;
    }
    assert(pause()!=B_OK && resume()!=B_OK && owner->hold_display(&e)==B_BUSY && !held);
    for (unsigned i=0;i<words;++i) image[0][i]=0x1234abcd+i;
    assert(publish()==B_OK && spans==1920 && !memcmp(gop,image[0],bytes));
    ++b.publisher; assert(pause()!=B_OK); --b.publisher;
    ++b.team; assert(pause()!=B_OK); --b.team;
    ++b.panel; assert(pause()!=B_OK); --b.panel;
    ++b.generation; assert(pause()!=B_OK); --b.generation;
    std::atomic<unsigned> winners{0};
    auto click=[&](){ if (pause()==B_OK) ++winners; };
    std::thread a(click),other(click);
    a.join();
    other.join();
    assert(winners==1 && pause()!=B_OK && close()!=B_OK);
    q.sequence=2;
    q.rect[0]={1199,1919,1,1};
    ++image[0][words-1];
    assert(publish()!=B_OK && spans==1920);
    if (!is("cancel")) {
        assert(owner->hold_display(&e)==B_OK && e && held && resume()!=B_OK);
        if (!is("pre-take")) {
            assert(!owner->screen(e,N150_SCREEN_TAKE,false) && resume()!=B_OK);
            assert(!owner->present(sPublisher,e) && !owner->mutablePanel(e));
            noClone();
            if (!is("early")) {
                assert(!owner->screen(e,N150_SCREEN_CONFIRM,false));
                assert(!owner->present(sPublisher,e));
                assert(owner->picture(e,pixels.data()+1,false)==B_OK);
                assert(!owner->present(sPublisher,e)); // no GGTT claim
                if (is("active") || is("revoked") || is("zero-frames")) {
                    assert(!owner->screen(e,N150_SCREEN_KEEP_PCI,false));
                    claim(e);
                    assert(!owner->present(sPublisher+1,e) && !owner->present(sPublisher,e+1));
                    ++ramTeam; assert(!owner->present(sPublisher,e)); --ramTeam;
                    assert(owner->present(sPublisher,e) && !owner->present(sPublisher,e));
                    assert(owner->mutablePanel(e) && !owner->mutablePanel(e+1));
                    noClone();
                    if (!is("zero-frames")) {
                        assert(publish()==B_OK && spans==1921 && !memcmp(gop,image[0],bytes));
                        ++q.sequence;
                    } else assert(spans==1920);
                    assert(owner->screen(e,N150_SCREEN_FINISH,true)==N150_GATE_BUSY);
                    assert(resume()!=B_OK);
                    if (is("revoked")) n150_gate::emergency();
                    unclaim(e);
                }
            }
            const auto rc=owner->screen(e,N150_SCREEN_FINISH,true);
            assert(rc==(is("revoked") ? N150_GATE_RETURNED_REVOKED:N150_GATE_OK));
            assert(!owner->mutablePanel(e) && !owner->present(sPublisher,e));
            assert(owner->screen(e,N150_SCREEN_TAKE,false)==N150_GATE_BUSY);
            assert(resume()!=B_OK && publish()!=B_OK);
        }
        if (is("lost")) {
            fault="lease";
            assert(!owner->check_display(e));
            fault="";
        }
        if (is("put-pci")) { pciPuts=1; fault="put-pci"; }
        const bool ok=!is("lost") && !is("not-retired") && !is("put-pci");
        assert((owner->release_display(e,!is("not-retired"))==B_OK)==ok);
        if (!ok || is("revoked")) {
            assert(resume()!=B_OK && publish()!=B_OK && close()!=B_OK && !freed);
            noClone();
            printf("RAM_OWNER %s resume=REFUSED no_clone=1 GPU=NOT_RUN\n",mode);
            return 0;
        }
    }
    noClone();
    assert(owner->ram_resume(b,b.generation)!=B_OK);
    ++b.team; assert(resume()!=B_OK); --b.team;
    assert(resume()==B_OK && resume()!=B_OK && publish()!=B_OK && close()!=B_OK);
    b.generation=32;
    q.sequence=1;
    const auto before=spans;
    assert(publish()!=B_OK && spans==before);
    for (unsigned i=0;i<words;++i) image[0][i]=0x57ae4539-i;
    q.rect[0]={0,0,1200,1920};
    assert(publish()==B_OK && spans==before+1920 && !memcmp(gop,image[0],bytes));
    q.sequence=2;
    q.rect[0]={1199,1919,1,1};
    ++image[0][words-1];
    assert(publish()==B_OK && spans==before+1921 && !memcmp(gop,image[0],bytes));
    noClone();
    assert(close()==B_OK && close()!=B_OK && freed==2 && publish()!=B_OK);
    assert(device_free(file)==B_OK && !held && !panelLive && !refs && !clones);
    printf("RAM_OWNER %s full_before=%zu active_spans=%u returned_full=%zu dirty=1 physical_clones=0 GPU=NOT_RUN\n",
        mode,words,before-1920,words);
}
