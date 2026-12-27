// SPDX-License-Identifier: MIT
// RAM aliases and synthetic PCI/MMIO only. The hooks, owner and scanout are production code.
#include <KernelExport.h>
#include <PCI.h>
#include <boot_item.h>
#include <frame_buffer_console.h>
#include <lock.h>
#include <vm/vm.h>
#include <vm/vm_page.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <thread>
#include <atomic>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>
#include "NativeDisplayOwner.h"
#include "NativePciLease.h"
#include "N150GateCore.h"
#include "app_server/Run002StageTile.h"
#include "CandidateBootExercise.h"
extern "C" { extern module_info* modules[]; }
enum { INTEL_DISPLAY_OFFSET=4096,B_DEVICE_OP_CODES_END=50,
    INTEL_GET_DEVICE_NAME=5,B_GET_ACCELERANT_SIGNATURE=6 };
constexpr size_t bytes=4800*1920, words=bytes/4;
constexpr uint64_t phys=0xa0200000, mmio=0x90000000;
struct intel_info {
    pci_info* pci;
    area_id panel_area=-1;
    uint32 panel_stride=0;
    int32 open_count=0,init_status=B_NO_INIT;
};
static unsigned handoff;
pci_info card{};
intel_info device{&card};
char name[]="graphics/test";
char* gDeviceNames[]={name,nullptr};
intel_info* gDeviceInfo[]={&device};
mutex gLock;
frame_buffer_boot_info fb{};
n150_display_owner_info* owner;
n150_pci_lease_info pciLease{};
n150_candidate_boot_exercise exercise{};
uint32 plane[4096]{};
uint64 gtt[2560]{};
bool reserved,held,panelLive,cloneLive,tempLive,legacy;
unsigned refs,starts,clones,checks,revokes,exerciseGets,exercisePuts;
std::atomic<bool> inSample{false},closing{false},finished{false};
bool armed=false;
uint32 *primary,*client,*gop;
int fd;
area_info panel{},app{};
const char* fault="";
bool injection(const char* x) { return !strcmp(fault,x); }
struct Bus {
    status_t reserve_device(unsigned,unsigned,unsigned,const char*,void* o) {
        assert(!reserved && o==owner);
        reserved=true; return B_OK;
    }
    status_t unreserve_device(unsigned,unsigned,unsigned,const char*,void* o) {
        assert(reserved && o==owner);
        if (legacy) {
            printf("legacy unreserve panel=%u clone=%u temporary=%u\n",
                unsigned(panelLive),unsigned(cloneLive),unsigned(tempLive));
            assert(panelLive && cloneLive);
        } else assert(!cloneLive && !panelLive && !tempLive);
        if (injection("unreserve")) return B_BUSY;
        reserved=false; return B_OK;
    }
} bus;
Bus* gPCI=&bus;
void intel_extreme_uninit(intel_info&) { std::abort(); }
void dprintf(const char*,...) {}
status_t get_module(const char* n,module_info** out)
{
    if (!strcmp(n,RENKU_N150_DISPLAY_OWNER)) *out=&owner->info;
    else if (!strcmp(n,RENKU_N150_PCI_LEASE)) *out=&pciLease.info;
    else if (!strcmp(n,RENKU_N150_BOOT_EXERCISE)) { ++exerciseGets; *out=&exercise.info; }
#ifdef RENKU_N150_BOOT_TRACE
    else if (!strcmp(n,RENKU_N150_BOOT_TRACE)) {
        assert(gLock.try_lock()); gLock.unlock();
        static n150_candidate_boot_trace trace{{},[] { assert(gLock.try_lock()); gLock.unlock(); }};
        *out=&trace.info;
    }
#endif
    else std::abort();
    ++refs; return B_OK;
}
static unsigned pciPuts=0;
status_t put_module(const char* n)
{
    assert(refs);
    if (!strcmp(n,RENKU_N150_BOOT_EXERCISE)) ++exercisePuts;
    if (injection("put-pci") && !strcmp(n,RENKU_N150_PCI_LEASE) && ++pciPuts==2)
        return B_BUSY;
    --refs;
    return B_OK;
}
const void* get_boot_item(const char* item,size_t* n) {
    if (!strcmp(item,RENKU_N150_SESSION_ITEM)) {
        static const uint8_t bytes[]={1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};
        static const uint8_t other[]={16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1};
        static const uint8_t zero[16]={};
        *n=sizeof(bytes);
        if (injection("sid-missing")) { *n=0; return nullptr; }
        if (injection("sid-zero")) return zero;
        if (injection("sid-short")) --*n;
        if (injection("sid-change") && exerciseGets) return other;
        return bytes;
    }
    if (!strcmp(item,RENKU_GGTT_GATE_ITEM)) {
        *n=sizeof(n150_ggtt_gate);
        return &n150_gate::sGgttService;
    }
    if (!strcmp(item,RENKU_SCANOUT_GATE_ITEM)) {
        *n=sizeof(n150_scanout_gate);
        if (injection("stock")) return nullptr;
        static auto invalid=n150_gate::sService;
        invalid.version=1;
        return injection("old") ? &invalid : &n150_gate::sService;
    }
    assert(!strcmp(item,FRAME_BUFFER_BOOT_INFO));
    *n=sizeof fb; return &fb;
}
const vm_page* vm_lookup_page(uint64_t) { return nullptr; }
uint32 fixed(uint32 p) {
    // Pin vm.cpp fix_protection. PTE_USER depends on the surviving low nibble.
    return p & B_KERNEL_PROTECTION ? p : p|((p&3)<<4);
}
void* alias(int prot) {
    void* a=mmap(nullptr,bytes,prot,MAP_SHARED,fd,0);
    assert(a!=MAP_FAILED); return a;
}
uint32 memoryType;
area_id map_physical_memory(const char*,uint64 at,size_t n,unsigned spec,unsigned mode,void** out)
{
    assert(reserved);
    if (at==mmio+0x70000) {
        assert(n==sizeof plane && !tempLive); tempLive=true;
        *out=injection("temp-null") ? nullptr : plane; return 2;
    }
    if (at==mmio+0x801000) {
        assert(n==sizeof gtt && !tempLive); tempLive=true;
        *out=injection("gtt-null") ? nullptr : gtt; return 3;
    }
    assert(at==phys && n==bytes && !panelLive && !cloneLive);
    assert((!clones && (!starts || injection("reopen")))
        || (starts==1 && clones==1 && revokes==1 && reserved && owner->panel->nativeBcs));
    if (spec==0x20000004 && mode==0x10 && !starts)
        printf("PRIMARY_MAP spec=%#x protection=%#x fixed=%#x user=0 clones=0 starts=0 before_read=1\n",spec,mode,fixed(mode));
    if (spec!=0x20000004 || mode!=0x10) {
        printf("PRIMARY_MAP spec=%#x protection=%#x fixed=%#x user=%u clones=%u starts=%u before_read=1\n",
            spec,mode,fixed(mode),unsigned(!!(fixed(mode)&15)),clones,starts);
        if (!legacy) { fflush(stdout); _exit(92); }
    }
    memoryType=spec&0xf0000000;
#ifdef RENKU_N150_PANEL_CUSTODY_VERSION
    if (injection("type")) owner->panel->spec=B_ANY_KERNEL_ADDRESS|B_UNCACHED_MEMORY;
#endif
    if (injection("map") || injection("wc-conflict")) return B_BUSY;
    assert(n150_gate::mapped(false,17));
    panelLive=true;
    primary=static_cast<uint32*>(alias(PROT_READ));
    *out=injection("panel-null") ? nullptr : primary;
    panel={primary,n,17,1,fixed(mode),2};
    return 17;
}
status_t get_area_info(area_id id,area_info* out)
{
    if (id==9) *out={gop,bytes,9,1,48,2};
    else if (id==17 && panelLive) {
        *out=panel;
        if (injection("attach") || injection("short")) out->size=4096;
        if (injection("user")) out->protection|=B_READ_AREA;
        if (injection("exec")) out->protection|=B_EXECUTE_AREA;
        if (injection("writable")) out->protection|=B_KERNEL_WRITE_AREA;
        if (injection("team")) out->team=42;
        if (injection("id")) out->area=19;
        if (injection("lock")) out->lock=0;
        if (injection("offset")) out->address=primary+1;
        if (injection("other")) out->address=gop;
    } else if (id==30 && cloneLive) *out=app;
    else return B_BAD_VALUE;
    return B_OK;
}
status_t get_memory_map(const void* ptr,size_t n,physical_entry* out,int32 count)
{
    assert((ptr==primary || ptr==gop || ptr==client) && n==bytes && count==1);
    *out={phys+((injection("backing") && ptr==primary)?4096:0),n};
    return B_OK;
}
area_id vm_clone_area(int team,const char*,void** p,int spec,uint32 mode,int mapping,int src,bool kernel)
{
    assert(!team && !spec && !mapping && src==17 && kernel && mode==3);
    assert(panelLive && !cloneLive && memoryType==0x20000000);
    assert(n150_gate::canClone(src));
    ++clones;
    panel.protection|=B_SHARED_AREA;
    if (injection("clone")) return B_NO_MEMORY;
    client=static_cast<uint32*>(alias(PROT_READ|PROT_WRITE));
    *p=injection("clone-null") ? nullptr : client;
    app={client,bytes,30,42,fixed(mode)|B_SHARED_AREA,2};
    cloneLive=true;
    return 30;
}
status_t vm_change_clones_to_null_areas(int id) {
    assert(id==17 && panelLive);
    ++revokes;
    if (injection("revoke")) return B_BUSY;
    if (cloneLive) { assert(!mprotect(client,bytes,PROT_NONE)); cloneLive=false; }
    return B_OK;
}
status_t delete_area(area_id id) {
    if (id==17) {
        if (!legacy) assert(revokes>0);
        assert(panelLive && !held && !cloneLive);
        if (injection("panel-delete")) return B_BUSY;
        assert(n150_gate::unmapped(17));
        assert(!munmap(primary,bytes)); panelLive=false;
    } else if (id==30) {
        assert(cloneLive);
        if (injection("clone-delete")) return B_BUSY;
        assert(!munmap(client,bytes)); cloneLive=false;
    } else {
        assert((id==2 || id==3) && tempLive);
        if (injection("temp-delete") || (id==3 && injection("gtt-delete"))) return B_BUSY;
        tempLive=false;
    }
    return B_OK;
}
status_t user_memcpy(void* p,const void* from,size_t n) {
    if (injection("copyout") || injection("clone-delete")) return B_BAD_ADDRESS;
    memcpy(p,from,n); return B_OK;
}
int user_strlcpy(char*,const char*,size_t) { std::abort(); }
#define ERROR(...) do {} while(0)
#define CALLED(...) do {} while(0)
#include "N150Panel.inc"
#include "DisplayPublisher.inc"
#include "hooks.inc"

std::vector<uint32> pixels(words+2,0xdeadbeef);
uint64_t token;
static void (*progress)(bool)=nullptr;
void setup()
{
    assert(n150_gate::init(phys,bytes) && n150_gate::mapped(true,9));
    fd=memfd_create("ordinary-test-frame",0);
    assert(fd>=0 && !ftruncate(fd,bytes));
    gop=static_cast<uint32*>(alias(PROT_READ|PROT_WRITE));
    for (unsigned i=0;i<words;++i) gop[i]=0x163785u*i+23;
    card.vendor_id=0x8086; card.device_id=0x46d4; card.device=2; card.class_base=PCI_display;
    auto& h=card.u.h0;
    h.subsystem_vendor_id=0x1e50; h.subsystem_id=0x8039;
    h.base_register_flags[0]=h.base_register_flags[2]=4;
    h.base_registers[0]=mmio; h.base_register_sizes[0]=16<<20;
    h.base_registers[2]=0xa0000000; h.base_register_sizes[2]=256<<20;
    fb.area=9; fb.frame_buffer=uintptr_t(gop); fb.physical_frame_buffer=phys;
    fb.width=1200; fb.height=1920; fb.bytes_per_row=4800; fb.depth=32;
    auto* p=plane+0x180/4;
    p[0]=0x84000000; p[2]=75; p[4]=1919U<<16|1199U; p[7]=p[11]=0x200000;
    for (unsigned i=0;i<2250;++i) gtt[i]=0x7c000001ull+i*4096+(i>=1024?0x400000:0);
    owner=reinterpret_cast<n150_display_owner_info*>(modules[0]);
    assert(owner->info.ops(B_MODULE_INIT)==B_OK);
    pciLease.acquire=[](uint64_t* e)->status_t{ assert(!held); held=true; if (progress) progress(true); *e=55; return B_OK; };
    pciLease.release=[](uint64_t e)->status_t{ assert(held && e==55); held=false; if (progress) progress(false); return B_OK; };
    pciLease.check=[](uint64_t e){
        ++checks;
        if (progress) progress(held);
        if (armed && injection("post") && pixels[words]==gop[words-1]) return false;
        return held && e==55 && !injection("lease");
    };
    pciLease.stolen=[](uint64_t,uint64_t* b,uint64_t* n,uint32* gg,uint64_t* ec)->status_t{
        if (injection("parallel") && !inSample.exchange(true)) {
            while (!closing.load()) std::this_thread::yield();
            assert(panelLive && !finished.load());
        }
        *b=0x7c000000; *n=64<<20; *gg=handoff ? 192:64; *ec=0xc0010000; return B_OK; };
    exercise.start_once=[]()->status_t {
        if (starts) return B_NOT_ALLOWED; // B_KEEP_LOADED one-shot exercise service
        ++starts;
        assert(!clones && panelLive && reserved);
        if (injection("gtt-null") || injection("gtt-delete")) {
            assert(owner->hold_display(&token)!=B_OK);
            return B_BUSY;
        }
        assert(owner->hold_display(&token)==B_OK && token);
        assert(!owner->exclusive(token));
        assert(owner->picture(token,pixels.data()+1,false)!=B_OK);
        if (injection("alias") || injection("stock") || injection("old")) {
            auto* rogue=static_cast<uint32*>(alias(PROT_READ|PROT_WRITE));
            if (injection("alias")) n150_gate::alias();
            assert(!mprotect(primary,bytes,PROT_NONE));
            const int rc=owner->screen(token,N150_SCREEN_TAKE,false);
            assert(rc==(injection("alias") ? N150_GATE_ALIAS:N150_GATE_UNAVAILABLE));
            const bool before=owner->exclusive(token);
            rogue[1024]^=1;
            assert(gop[1024]==rogue[1024]);
            rogue[1024]^=1;
            assert(owner->picture(token,pixels.data()+1,false)!=B_OK);
            assert(!before && !owner->exclusive(token));
            if (injection("alias"))
                printf("TL-ALIAS exclusive_before=%d exclusive_after=%d transient_seen=1 reads=0\n",
                    before,owner->exclusive(token));
            assert(!munmap(rogue,bytes) && owner->release_display(token,true)==B_OK);
            return B_NOT_ALLOWED;
        }
        assert(owner->screen(token,N150_SCREEN_TAKE,false)==0);
        assert(owner->picture(token,pixels.data()+1,false)!=B_OK);
        assert(owner->screen(token,N150_SCREEN_CONFIRM,false)==0);
        assert(owner->exclusive(token) && !n150_gate::canClone(9) && !n150_gate::canClone(17));
        assert(!owner->clone_ready(sPublisher) && !n150_gate::Writer().active());
        assert(owner->picture(token,pixels.data()+1,false)==B_OK);
        assert(owner->picture(token,pixels.data()+1,true)==B_OK);
        if (!*fault) {
            // Device-side corruption injected through the RAM fixture.
            for (size_t i:{size_t(0),size_t(1023),size_t(1024),size_t(1199),size_t(1200),words-1}) {
                gop[i]^=0x80200010;
                assert(owner->picture(token,pixels.data()+1,true)==B_BAD_DATA);
                gop[i]^=0x80200010;
                assert(owner->picture(token,pixels.data()+1,true)==B_OK);
            }
        }
        assert(owner->screen(token,N150_SCREEN_FINISH,true)==0);
        assert(owner->release_display(token,true)==B_OK);
        return B_OK;
    };
}
void normal()
{
    void* c=nullptr;
    assert(device_open(name,0,&c)==B_OK && starts==1 && !clones);
    n150_mapping desc{};
    assert(device_ioctl(c,N150_CLONE_PANEL,&desc,sizeof desc)==B_OK);
    assert(desc.area==30 && desc.stride==4800 && client!=primary && clones==1);
    assert((app.protection&15)==3 && !(app.protection&4));
    for (unsigned i=0;i<words;++i) assert(client[i]==0x163785u*i+23 && pixels[i+1]==client[i]);
    assert(pixels.front()==0xdeadbeef && pixels.back()==0xdeadbeef);
    printf("open -> attach -> hold -> picture(false,true) before clone; shared WC RW clone, pages=2250 words=%zu\n",words);
    for (size_t page=0;page<2250;++page) {
        const auto i=page*1024;
        assert(client[i]==primary[i] && primary[i]==gop[i] && memoryType==B_WRITE_COMBINING_MEMORY);
    }
    const auto stale=token;
    assert(owner->hold_display(&token)==B_OK && token!=stale);
    assert(owner->picture(stale,pixels.data()+1,true)!=B_OK);
    for (const size_t index:{size_t(0),size_t(1023),size_t(1024),size_t(1199),size_t(1200),words-1}) {
        assert(owner->screen(token,N150_SCREEN_TAKE,false)==N150_GATE_ALIAS);
        client[index]^=0x80200010;
        assert(owner->picture(token,pixels.data()+1,true)==B_NOT_ALLOWED);
        client[index]^=0x80200010;
        assert(owner->picture(token,pixels.data()+1,true)==B_NOT_ALLOWED);
        printf("clone mutation index=%zu observation denied even after restore\n",index);
    }
    assert(owner->release_display(token,true)==B_OK);
    void* other=nullptr;
    assert(device_open(name,0,&other)==B_OK && other==c && starts==1);
    assert(device_free(other)==B_OK && reserved && cloneLive);
    assert(device_close(c)==B_OK && device_free(c)==B_OK);
    assert(!reserved && !refs && !panelLive && !cloneLive && !held);
}
#ifdef RENKU_N150_PANEL_CUSTODY_VERSION
void negative(const char* type)
{
    setup();
    void* c=nullptr;
    if (!strncmp(type,"sid-",4)) {
        fault=type;
        assert(device_open(name,0,&c)==B_OK && !starts && !clones && !held);
        assert(panelLive && reserved && exerciseGets==1 && exercisePuts==1);
        // An unavailable or changed ID does not withhold the RC2 surface.
        n150_mapping d{};
        assert(device_ioctl(c,N150_CLONE_PANEL,&d,sizeof d)==B_OK && d.stride==4800);
        assert(d.area==30 && client!=primary && client[words-1]==gop[words-1]);
        assert(device_free(c)==B_OK && !refs && !reserved && !cloneLive && !panelLive);
        return;
    }
    const bool initial=!strcmp(type,"map") || !strcmp(type,"panel-null")
        || !strcmp(type,"attach") || !strcmp(type,"type") || !strcmp(type,"temp-null")
        || !strcmp(type,"temp-delete") || !strcmp(type,"wc-conflict")
        || !strcmp(type,"gtt-delete") || !strcmp(type,"gtt-null");
    if (!strcmp(type,"vendor")) {
        card.vendor_id=0x1002;
        assert(device_open(name,0,&c)!=B_OK && !panelLive && !reserved && !refs && !starts);
        return;
    }
    const bool blocked=!strcmp(type,"stock") || !strcmp(type,"old") || !strcmp(type,"alias");
    if (initial || blocked) fault=type;
    const auto opened=device_open(name,0,&c);
    fault=type;
    auto& record=*owner->panel;
    if (initial && !injection("gtt-delete") && !injection("gtt-null")) {
        assert(opened!=B_OK && !starts && !clones && !panelLive);
        if (injection("temp-delete")) {
            assert(tempLive && record.temporary==2 && reserved && record.retained && refs==1);
            assert(device_open(name,0,&c)!=B_OK);
        } else assert(!reserved && !tempLive && !refs);
        return;
    }
    assert(opened==B_OK && starts==1);
    n150_mapping d{};
    if (blocked) {
        assert(!held && device_free(c)==B_OK && !refs && !clones);
        return;
    }
    if (injection("gtt-delete")) {
        assert(held && tempLive && panelLive && device_free(c)==B_BUSY);
        assert(record.retained && reserved && refs==2);
        return;
    }
    if (injection("gtt-null")) {
        assert(!held && !tempLive && device_free(c)==B_OK && !refs);
        return;
    }
    if (injection("reopen")) {
        auto stale=token;
        assert(device_free(c)==B_OK && !refs && !reserved);
        assert(device_free(c)==B_BAD_VALUE && device.open_count==0);
        assert(device_ioctl(c,N150_CLONE_PANEL,&d,sizeof d)!=B_OK && !clones);
        assert(device_open(name,0,&c)==B_OK && starts==1 && exerciseGets==1 && exercisePuts==1);
        assert(owner->hold_display(&token)==B_OK && token!=stale);
        assert(owner->picture(stale,pixels.data()+1,true)!=B_OK);
        assert(owner->release_display(token,true)==B_OK && device_free(c)==B_OK);
        return;
    }
    if (injection("clone") || injection("clone-null") || injection("copyout")
        || injection("clone-delete") || injection("length")) {
        const auto rc=device_ioctl(c,N150_CLONE_PANEL,&d,injection("length")?1:sizeof d);
        assert(rc!=B_OK && !d.area);
        if (injection("clone-delete")) {
            assert(cloneLive && record.orphan==30 && record.retained);
            assert(device_ioctl(c,N150_CLONE_PANEL,&d,sizeof d)!=B_OK && clones==1);
            assert(device_free(c)==B_BUSY && !cloneLive && panelLive && refs==1 && reserved);
        } else assert(!cloneLive && device_free(c)==B_OK && !refs && !reserved);
        return;
    }
    if (injection("unreserve") || injection("revoke") || injection("panel-delete")) {
        assert(device_ioctl(c,N150_CLONE_PANEL,&d,sizeof d)==B_OK);
        assert(device_free(c)==B_BUSY && record.retained && refs==1 && reserved);
        assert(cloneLive==injection("revoke") && panelLive==!injection("unreserve"));
        assert(record.area==(panelLive?17:-1));
        assert(device_free(c)==B_BAD_VALUE && device_open(name,0,&c)!=B_OK && starts==1);
        return;
    }
    fault="";
    assert(owner->hold_display(&token)==B_OK);
    assert(owner->screen(token,N150_SCREEN_TAKE,false)==0);
    assert(owner->screen(token,N150_SCREEN_CONFIRM,false)==0);
    assert(owner->picture(token,pixels.data()+1,false)==B_OK);
    fault=type;
    if (injection("parallel")) {
        std::thread reader([] {
            assert(owner->picture(token,pixels.data()+1,true)==B_OK);
        });
        while (!inSample.load()) std::this_thread::yield();
        closing=true;
        assert(device_free(c)==B_BUSY);
        finished=true; reader.join();
        assert(reserved && panelLive && refs==2 && record.retained);
        assert(owner->picture(token,pixels.data()+1,true)!=B_OK);
        return;
    }
    if (injection("pitch")) fb.bytes_per_row=4864;
    if (injection("flip")) plane[0x1ac/4]^=4096;
    if (injection("sprite")) plane[0x3580/4]=0x80000000;
    if (injection("cursor")) plane[0x1080/4]=0x22;
    if (injection("ggtt")) gtt[0]=0x31000001;
    if (injection("post")) {
        pixels[words]=0;
        armed=true;
        assert(owner->picture(token,pixels.data()+1,false)==B_NOT_ALLOWED);
        assert(pixels[words]==gop[words-1]);
        armed=false;
        assert(!owner->check_display(token) && owner->release_display(token,true)==B_BUSY);
        assert(device_free(c)==B_BUSY && record.retained && panelLive && reserved && held);
        return;
    }
    // Both possible source addresses are inaccessible: a single erroneous
    // load terminates this child and fails the parent test.
    assert(!mprotect(primary,bytes,PROT_NONE) && !mprotect(gop,bytes,PROT_NONE));
    auto lease=token+unsigned(injection("generation"));
    assert(owner->picture(lease,pixels.data()+1,false)!=B_OK);
    assert(owner->picture(lease,pixels.data()+1,true)!=B_OK);
    if (!injection("generation")) {
        fault="";
        assert(!owner->check_display(token));
        assert(owner->picture(token,pixels.data()+1,false)!=B_OK);
    } else assert(owner->check_display(token));
    assert(!clones && starts==1);
    printf("PROT_NONE: no source access (%s)\n",type);
}
#endif
int main(int argc,char** argv)
{
    assert(argc==2);
    setvbuf(stdout,nullptr,_IONBF,0);
    legacy=!strcmp(argv[1],"legacy");
    if (!strcmp(argv[1],"guard")) { setup(); normal(); return 0; }

#ifdef RENKU_N150_PANEL_CUSTODY_VERSION
    for (const char* type:{"sid-missing","sid-short","sid-zero","sid-change",
        "stock","old","alias","user","exec","writable","team","lock","id","short","offset","other",
        "pitch","flip","sprite","cursor","ggtt","backing","generation","lease","post","parallel","reopen","wc-conflict",
        "map","panel-null","attach","type","temp-null","temp-delete","gtt-null","gtt-delete","vendor",
        "length","clone","clone-null","copyout","clone-delete","revoke","panel-delete","unreserve"}) {
        const pid_t child=fork();
        assert(child>=0);
        if (!child) {
            // Inherit only a cleanly closed panel and a live resident module.
            starts=clones=revokes=0; negative(type); _exit(0);
        }
        int status=0;
        assert(waitpid(child,&status,0)==child);
        printf("case=%s child_status=%d\n",type,status);
        assert(WIFEXITED(status) && WEXITSTATUS(status)==0);
    }
#endif
    setup(); normal();
    puts("PASS panel host");
}

#ifdef TL_PANEL_BRIDGE
// Private host services in a separate DSO. Only the production module
// interface and the model clock cross the boundary.
static void* published;
static status_t bootRc;
static status_t (*launchBoot)();
#define BRIDGE extern "C" __attribute__((visibility("default")))
BRIDGE void panelNamespace(unsigned mode,uint64_t (*clock)(),int32_t (*drop)(int32_t))
{
    handoff=mode;
    n150_gate::hostClock=clock;
    n150_gate::hostDrop=drop;
}
BRIDGE bool panelReturned()
{
    using namespace n150_gate;
    auto& g=state.ggtt;
    return g.phase==Ggtt::Returned && !get(g.areas[0]) && !get(g.areas[1])
        && !controlGgtt(&g.issued,N150_VA_RETURN);
}
BRIDGE const n150_ggtt_gate* panelGgtt(int32_t (*map)(uint64_t,void**))
{
    n150_gate::hostGgttPage=map;
    return &n150_gate::sGgttService;
}
BRIDGE void panelGgttGone(int32_t id)
{
    n150_gate::removedGgttArea(id);
}
BRIDGE int panelOpen(n150_display_owner_info** api,status_t (*start)(),
    void (*step)(bool),const char* scenario)
{
    setup();
    if (handoff && handoff!=2) {
        n150_gate::inheritGop(phys,handoff==4 ? 254u<<20 : bytes);
        if (handoff==3) assert(n150_gate::observePhysical(0x90830000,4096));
        if (handoff==5) n150_gate::inheritGop(phys,bytes);
    }
    *api=owner;
    launchBoot=start;
    progress=step;
    fault=scenario;
    if (injection("final-loss")) n150_gate::sService.finish=[](uint64_t t) {
        n150_gate::emergency(); return n150_gate::finish(t);
    };
    if (injection("mirror"))
        assert(n150_gate::observePhysical(0xaf000000,4096));
    if (injection("prior-alias"))
        assert(n150_gate::observePhysical(0x7c800000+4096,4096));
    if (injection("end-touch"))
        assert(n150_gate::observePhysical(0x7c800000+(2250-1024)*4096,4096));
    exercise.start_once=[]()->status_t {
        assert(panelLive && reserved && !starts++ && !clones);
        return bootRc=launchBoot();
    };
    assert(device_open(name,0,&published)==B_OK && starts==1 && !clones);
    return bootRc;
}
BRIDGE void panelRevoke(unsigned op)
{
    assert(held && panelLive && !clones && !n150_gate::canClone(17));
    assert(!n150_gate::Writer().active());
    if (op==1) n150_gate::emergency();
    if (op==2) n150_gate::alias();
    if (op==3) gop[words-1]^=1;
}
BRIDGE void panelClose(bool retained)
{
    n150_mapping d{};
    const auto rc=device_ioctl(published,N150_CLONE_PANEL,&d,sizeof d);
    if (retained) {
        if (injection("put-pci")) assert(!held && pciPuts==2 && refs==2);
        else assert(held);
        assert(rc!=B_OK && !clones && panelLive && reserved);
        assert(device_free(published)==B_BUSY && panelLive && reserved && refs>=2);
        return;
    }
    assert(rc==B_OK && d.area==30 && d.stride==4800 && client!=primary && !held);
    for (unsigned i=0;i<words;++i)
        assert(client[i]==(0x163785u*i+23) || (injection("late-pixel") && i==words-1));
    uint32_t logical[4*1920]{},tile[16]{};
    for (unsigned y=0;y<4;++y)
        for (unsigned x=0;x<4;++x) logical[1920*y+x]=1+4*y+x;
    Run002StageQuarterTurn(reinterpret_cast<uint8_t*>(logical+3),1920*4,-4,4,4,tile,4);
    for (unsigned y=0;y<4;++y) {
        Run002StoreFrontRow(reinterpret_cast<uint8_t*>(client+(1916+y)*1200),tile+y*4,4);
        for (unsigned x=0;x<4;++x)
            assert(gop[(1916+y)*1200+x]==logical[x*1920+3-y]);
    }
    const bool native=owner->panel->nativeBcs;
    assert(device_free(published)==B_OK && !panelLive && reserved==native && !cloneLive && !refs);
    if (native) {
        assert(owner->info.ops(B_MODULE_UNINIT)==B_BUSY);
        assert(device_open(name,0,&published)==B_OK && starts==1 && reserved);
        uint64_t lease=0;
        assert(owner->hold_display(&lease)==B_BUSY && !lease);
        assert(device_free(published)==B_OK && reserved && !panelLive && !refs);
        puts("TL13 PCI retained across display close and reopen without a second exercise");
    }
    puts("PANEL returned -> separate RW clone -> rotated tile -> revoke and release");
}
#endif
#ifdef TL_PANEL_BRIDGE
#include "NativeScanout.h"
BRIDGE bool panelSame(const n150_copy::NativeScanoutInfo* a,const n150_copy::NativeScanoutInfo* b)
{
    return n150_copy::sameNativeScanout(*a,*b);
}
#endif
#ifdef TL_PANEL_BRIDGE
BRIDGE bool panelPolling()
{
    return n150_gate::sample() & (n150_gate::Restore*1023);
}
#endif
