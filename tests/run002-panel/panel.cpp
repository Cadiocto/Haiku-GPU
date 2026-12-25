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
#include "CandidateBootExercise.h"
extern "C" { extern module_info* modules[]; }
enum { INTEL_DISPLAY_OFFSET=4096,B_DEVICE_OP_CODES_END=50,
    INTEL_GET_DEVICE_NAME=5,B_GET_ACCELERANT_SIGNATURE=6 };
constexpr size_t bytes=4800*1920, words=bytes/4;
constexpr uint64_t phys=0x80200000, mmio=0x40000000;
struct intel_info {
    pci_info* pci;
    area_id panel_area=-1;
    uint32 panel_stride=0;
    int32 open_count=0,init_status=B_NO_INIT;
};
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
unsigned refs,starts,clones,checks,revokes;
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
    else if (!strcmp(n,RENKU_N150_BOOT_EXERCISE)) *out=&exercise.info;
    else std::abort();
    ++refs; return B_OK;
}
status_t put_module(const char*) { assert(refs); --refs; return B_OK; }
const void* get_boot_item(const char*,size_t* n) { *n=sizeof fb; return &fb; }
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
    assert(at==phys && n==bytes && !panelLive && !clones && (!starts || injection("reopen")));
    if (spec==0x20000004 && mode==0x10)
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
    panelLive=true;
    primary=static_cast<uint32*>(alias(PROT_READ));
    *out=injection("panel-null") ? nullptr : primary;
    panel={primary,n,17,1,fixed(mode),2};
    return 17;
}
status_t get_area_info(area_id id,area_info* out)
{
    if (id==9) *out={gop,bytes,9,1,48|B_CLONEABLE_AREA,2};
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
void setup()
{
    fd=memfd_create("ordinary-test-frame",0);
    assert(fd>=0 && !ftruncate(fd,bytes));
    gop=static_cast<uint32*>(alias(PROT_READ|PROT_WRITE));
    for (unsigned i=0;i<words;++i) gop[i]=0x163785u*i+23;
    card.vendor_id=0x8086; card.device_id=0x46d4; card.device=2; card.class_base=PCI_display;
    auto& h=card.u.h0;
    h.subsystem_vendor_id=0x1e50; h.subsystem_id=0x8039;
    h.base_register_flags[0]=h.base_register_flags[2]=4;
    h.base_registers[0]=mmio; h.base_register_sizes[0]=16<<20;
    h.base_registers[2]=0x80000000; h.base_register_sizes[2]=256<<20;
    fb.area=9; fb.frame_buffer=uintptr_t(gop); fb.physical_frame_buffer=phys;
    fb.width=1200; fb.height=1920; fb.bytes_per_row=4800; fb.depth=32;
    auto* p=plane+0x180/4;
    p[0]=0x84000000; p[2]=75; p[4]=1919U<<16|1199U; p[7]=0x200000;
    for (unsigned i=0;i<2250;++i) gtt[i]=0x30000001ull+i*4096;
    owner=reinterpret_cast<n150_display_owner_info*>(modules[0]);
    assert(owner->info.ops(B_MODULE_INIT)==B_OK);
    pciLease.acquire=[](uint64_t* e)->status_t{ assert(!held); held=true; *e=55; return B_OK; };
    pciLease.release=[](uint64_t e)->status_t{ assert(held && e==55); held=false; return B_OK; };
    pciLease.check=[](uint64_t e){
        ++checks;
        if (armed && injection("post") && pixels[words]==gop[words-1]) return false;
        return held && e==55 && !injection("lease");
    };
    pciLease.stolen=[](uint64_t,uint64_t* b,uint64_t* n,uint32* gg,uint64_t* ec)->status_t{
        if (injection("parallel") && !inSample.exchange(true)) {
            while (!closing.load()) std::this_thread::yield();
            assert(panelLive && !finished.load());
        }
        *b=0x30000000; *n=32<<20; *gg=64; *ec=0xc0010000; return B_OK; };
    exercise.start_once=[]()->status_t {
        if (starts) return B_NOT_ALLOWED; // B_KEEP_LOADED one-shot exercise service
        ++starts;
        assert(!clones && panelLive && reserved);
        if (injection("gtt-null") || injection("gtt-delete")) {
            assert(owner->hold_display(&token)!=B_OK);
            return B_BUSY;
        }
        assert(owner->hold_display(&token)==B_OK && token);
        assert(owner->picture(token,pixels.data()+1,false)==B_OK);
        assert(owner->picture(token,pixels.data()+1,true)==B_OK);
#ifdef RENKU_N150_PANEL_CUSTODY_VERSION
        assert(!owner->exclusive(token)); // current pinned GOP is writable and cloneable
#endif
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
        client[index]^=0x80200010;
        assert(owner->picture(token,pixels.data()+1,true)==B_BAD_DATA);
        client[index]^=0x80200010;
        assert(owner->picture(token,pixels.data()+1,true)==B_OK);
        printf("clone mutation index=%zu B_BAD_DATA then restored match\n",index);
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
    const bool initial=!strcmp(type,"map") || !strcmp(type,"panel-null")
        || !strcmp(type,"attach") || !strcmp(type,"type") || !strcmp(type,"temp-null")
        || !strcmp(type,"temp-delete") || !strcmp(type,"wc-conflict")
        || !strcmp(type,"gtt-delete") || !strcmp(type,"gtt-null");
    if (!strcmp(type,"vendor")) {
        card.vendor_id=0x1002;
        assert(device_open(name,0,&c)!=B_OK && !panelLive && !reserved && !refs && !starts);
        return;
    }
    if (initial) fault=type;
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
        assert(device_open(name,0,&c)==B_OK && starts==1);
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
    setup();
    normal();
#ifdef RENKU_N150_PANEL_CUSTODY_VERSION
    for (const char* type:{"user","exec","writable","team","lock","id","short","offset","other",
        "pitch","ggtt","backing","generation","lease","post","parallel","reopen","wc-conflict",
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
    puts("PASS panel host");
}
