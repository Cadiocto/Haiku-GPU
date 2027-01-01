// SPDX-License-Identifier: MIT
// Synthetic VM back end. VM decisions, argument conversion and mapping loops
// come from the pinned vm.cpp. No actual page tables or device accesses.
#include <atomic>
#include <climits>
#include <cassert>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <unistd.h>
using uint8=uint8_t;
using uint16=uint16_t;
using uint32=uint32_t;
using int32=int32_t;
using addr_t=uintptr_t;
using area_id=int32;
using status_t=int32;
using team_id=int32;
using phys_addr_t=uint64_t;
using phys_size_t=uint64_t;
using cpu_status=int;
constexpr int B_OK=0,B_ERROR=-1,B_BUSY=-2,B_BAD_VALUE=-3,B_NOT_ALLOWED=-4,
    B_NO_INIT=-5,B_BAD_ADDRESS=-6,B_BAD_TEAM_ID=-7,B_NOT_SUPPORTED=-8;
constexpr uint32 B_WRITE_COMBINING_MEMORY=2u<<28,B_MEMORY_TYPE_MASK=0xf0000000,
    B_UNCACHED_MEMORY=1u<<28,B_ANY_KERNEL_ADDRESS=4,B_READ_AREA=1,B_WRITE_AREA=2,
    B_KERNEL_READ_AREA=16,B_KERNEL_WRITE_AREA=32,B_KERNEL_EXECUTE_AREA=64,
    B_KERNEL_PROTECTION=0xf0,B_USER_PROTECTION=15,B_SHARED_AREA=8192,
    B_KERNEL_AREA=16384,B_CLONEABLE_AREA=256,B_PAGE_SIZE=4096,
    B_FULL_LOCK=2,B_CONTIGUOUS=3,CACHE_TYPE_DEVICE=1,CACHE_TYPE_NULL=2,
    CREATE_AREA_DONT_COMMIT_MEMORY=1,VM_PRIORITY_SYSTEM=1,VM_PRIORITY_USER=2,
    REGION_NO_PRIVATE_MAP=0,REGION_PRIVATE_MAP=1;
constexpr int B_CURRENT_TEAM=-1;
constexpr uint64_t kBase=0x50000000,kLength=9216000;
constexpr uint32 kSpec=B_WRITE_COMBINING_MEMORY|B_ANY_KERNEL_ADDRESS;
alignas(4096) static uint8 pixels[kLength];
bool gKernelStartup=false,gKernelShutdown=false;
static thread_local int irq=0,accessDepth=0,threadMarker;
static std::atomic<int> enables,disables,ranges,waits;
static std::mutex eventLock;
static std::condition_variable changed;
static bool blocked=false,released=false,draining=false,drainAllowed=false;
static thread_local bool stopAtSpan=false;
static int* thread_get_current_thread() { return &threadMarker; }
static bool are_interrupts_enabled() { return irq==0; }
static int disable_interrupts() { return irq++; }
static void restore_interrupts(int previous)
{
    assert(irq==previous+1);
    irq=previous;
    ++ranges;
    if (stopAtSpan) {
        stopAtSpan=false;
        std::unique_lock<std::mutex> l(eventLock);
        blocked=true;
        changed.notify_all();
        changed.wait(l,[]{return released;});
    }
}
static void snooze(int us)
{
    assert(irq==0 && us==100);
    ++waits;
    std::unique_lock<std::mutex> l(eventLock);
    if (!drainAllowed) return;
    draining=true;
    changed.notify_all();
    changed.wait(l,[]{return !drainAllowed;});
}
static void arch_cpu_enable_user_access() { assert(!accessDepth++); ++enables; }
static void arch_cpu_disable_user_access() { assert(!--accessDepth); ++disables; }
static int stopAtMark=-1;
static void pauseMark(bool after)
{
    if (stopAtMark!=int(after)) return;
    std::unique_lock<std::mutex> l(eventLock);
    blocked=true;
    changed.notify_all();
    changed.wait(l,[]{return released;});
}
static uint64_t system_time() { return 1; }
#ifdef N150_DESKTOP_SESSION
#include "ram-storage.inc"
#else
static int32_t delete_area(int32_t) { return -1; }
#endif
#define N150_GATE_HOST_MARK pauseMark
#define N150_GATE_DEFINE
#if BAD_HISTORY
#define N150_GATE_KERNEL
#include "bad-core.h"
#endif
#include <N150GateKernel.h>
#define PAGE_ALIGN(n) (((n)+4095)&~addr_t(4095))
#define TRACE(x)
#define ASSERT_ALWAYS(x) assert(x)
#define ASSERT(x) assert(x)
constexpr uint32 PAGE_PRESENT=0x10000;
#define DEBUG_PAGE_ACCESS_START(x)
#define DEBUG_PAGE_ACCESS_END(x)
#define PAGE_SHIFT 12
struct generic_io_vec { uint64_t base,length; };
struct vm_page_reservation {};
enum { PAGE_STATE_UNUSED=0 };
struct vm_page { bool busy; uint64_t cache_offset; int State() const { return 1; } };
static uint64_t managedPfn;
static inline vm_page* vm_lookup_page(uint64_t pfn)
{
    static vm_page page{};
    return pfn && managedPfn==pfn ? &page:nullptr;
}
struct VMCachePagesTree {
    struct Iterator { vm_page* Next() { return nullptr; } };
    Iterator GetIterator() { return {}; }
};
struct VMArea;
struct AreaList {
    VMArea* list[32]{};
    int count=0;
    VMArea* First() { return count ? list[0] : nullptr; }
    VMArea* GetNext(VMArea* a) {
        for (int i=0;i+1<count;++i) if (list[i]==a) return list[i+1];
        return nullptr;
    }
    void Remove(VMArea* a) {
        for (int i=0;i<count;++i) if (list[i]==a) { list[i]=list[--count]; return; }
        std::abort();
    }
};
struct VMCache {
    AreaList areas;
    uint32 type=CACHE_TYPE_DEVICE, temporary=0;
    void ReleaseStoreRef() {} void ReleaseRef() {} void ReleaseRefAndUnlock() {}
    void InsertAreaLocked(VMArea* a) { assert(areas.count<32); areas.list[areas.count++]=a; }
    uint64_t base=0,virtual_end=0;
    VMCachePagesTree pages;
    void Lock() {} void Unlock() {} void ReleaseRefLocked() {} void AcquireRefLocked() {}
};
static generic_io_vec* changeVector;
static VMCache caches[32];
static int cacheCount=0;
struct VMCacheFactory {
    static int CreateNullCache(int,VMCache*& c) {
        c=&caches[++cacheCount]; c->type=CACHE_TYPE_NULL; return B_OK;
    }
    static int CreateDeviceCache(VMCache*& c,uint64_t pa) {
        if (changeVector) { changeVector->base=kBase; changeVector=nullptr; }
        c=&caches[++cacheCount]; c->base=pa; return B_OK;
    }
};
struct VMArea;
static int failMapAfter=-1, reservations=0;
static uint64_t queryResult=kBase;
struct VMTranslationMap {
    int pages=0;
    void Lock() {} void Unlock() {}
    void ProtectArea(VMArea*,uint32) {}
    int Query(uint64_t,uint64_t* physical,uint32* p) {
        *physical=queryResult; *p=16|PAGE_PRESENT; return B_OK;
    }
    size_t MaxPagesNeededToMap(addr_t,addr_t) { return 1; }
    int Map(addr_t,uint64_t,uint32,uint32,vm_page_reservation*) {
        if (failMapAfter>=0 && !failMapAfter--) return B_BUSY;
        ++pages; return B_OK;
    }
};
struct VMAddressSpace {
    VMTranslationMap map;
    VMTranslationMap* TranslationMap() { return &map; }
    static int KernelID() { return 1; }
    static int CurrentID() { return 2; }
    static VMAddressSpace* Kernel() { static VMAddressSpace k; return &k; }
};
static VMAddressSpace app;
struct VMArea {
    bool IsWired() { return false; }
    area_id id;
    uint32 protection,protection_max,wiring,cache_type,type;
    uint64_t cache_offset,size;
    VMAddressSpace* address_space;
    VMCache* cache;
    uint32 MemoryType() { return type; }
    void SetMemoryType(uint32 t) { type=t; }
    addr_t Base() { return (addr_t)pixels; }
    addr_t Size() { return size; }
};
static VMArea areas[32];
static int areaCount;
static VMArea* lookup_area(VMAddressSpace*,int id)
{ return id>0 && id<=areaCount && areas[id].id==id ? &areas[id] : nullptr; }
struct AddressSpaceWriteLocker {
    AddressSpaceWriteLocker(int=1) {}
    bool IsLocked() { return true; }
    VMAddressSpace* AddressSpace() { return VMAddressSpace::Kernel(); }
    int SetFromArea(int id,VMArea*& a) { a=lookup_area(AddressSpace(),id); return a?0:-1; }
    int SetFromArea(int,int id,VMArea*& a) { return SetFromArea(id,a); }
};
struct AddressSpaceReadLocker: AddressSpaceWriteLocker { void Unlock() {} };
static VMCache* vm_area_get_locked_cache(VMArea* a) { return a->cache; }
struct VMCacheChainLocker {
    VMCacheChainLocker(VMCache*) {}
    void LockAllSourceCaches() {} void Unlock(VMCache*) {}
};
static int sAreaCacheLock;
static void rw_lock_write_lock(int* lock) { assert(!(*lock)++); }
static void rw_lock_write_unlock(int* lock) { assert(!(--*lock)); }
static void unmap_pages(VMArea*,addr_t,size_t) {}
static int vm_change_clones_to_null_areas(area_id);
static bool revokeOnCache=false;
struct MultiAddressSpaceLocker {
    int AddArea(int, bool,VMAddressSpace** a) { *a=VMAddressSpace::Kernel(); return 0; }
    int AddTeam(int, bool,VMAddressSpace** a) { *a=&app; return 0; }
    int Lock() { return 0; }
};
struct AreaCacheLocker {
    VMCache* cache;
    AreaCacheLocker(VMArea* a=nullptr):cache(a?a->cache:nullptr) {
        if (revokeOnCache && a) {
            revokeOnCache=false;
            assert(vm_change_clones_to_null_areas(a->id)==0);
        }
    }
    void SetTo(VMArea* a) { cache=a->cache; }
    VMCache* Get() { return cache; }
    void Unlock() {}
};
struct virtual_address_restrictions { void* address; uint32 address_specification; };
static int vm_map_cache(VMAddressSpace* space,VMCache* cache,uint64_t,const char*,size_t len,
    uint32 lock,uint32 prot,uint32,uint32,uint32,virtual_address_restrictions*,bool,
    VMArea** a,void** va)
{
    int id=++areaCount;
    assert(id<32);
    *a=&areas[id];
    **a={id,prot,0,lock,cache->type,0,0,len,space,cache};
    cache->InsertAreaLocked(*a);
    *va=pixels;
    return B_OK;
}
static int directCalls=0, typeChanges=0;
struct PhysicalPageMapper {
    status_t GetPage(phys_addr_t,addr_t*,void**) { ++directCalls; return B_OK; }
    status_t GetPageCurrentCPU(phys_addr_t,addr_t*,void**) { ++directCalls; return B_OK; }
    status_t GetPageDebug(phys_addr_t,addr_t*,void**) { ++directCalls; return B_OK; }
    status_t MemsetPhysical(phys_addr_t,int,phys_size_t) { ++directCalls; return B_OK; }
    status_t MemcpyToPhysical(phys_addr_t,const void*,size_t,bool) { ++directCalls; return B_OK; }
    void MemcpyPhysicalPage(phys_addr_t,phys_addr_t) { ++directCalls; }
};
static PhysicalPageMapper backend;
static PhysicalPageMapper* sPhysicalPageMapper=&backend;
static bool failWC=false;
static int arch_vm_set_memory_type(VMArea*,uint64_t,uint32,uint32*) { ++typeChanges; return failWC?B_BUSY:B_OK; }
static void delete_area(VMAddressSpace*,VMArea* a,bool) { a->cache->areas.Remove(a); a->id=-1; }
static void vm_page_reserve_pages(vm_page_reservation*,size_t,int) { ++reservations; }
static void vm_page_unreserve_pages(vm_page_reservation*) { assert(reservations>0); --reservations; }
static bool arch_vm_supports_protection(int,uint32) { return true; }
static void panic(const char*) { std::abort(); }
static void map_page(VMArea*,vm_page*,uint64_t,uint32,vm_page_reservation*) {}
static bool wait_if_area_is_wired(VMArea*,AddressSpaceWriteLocker*,AreaCacheLocker*) { return false; }
#if OLD
#include "old-vm.inc"
int32_t n150_gate::mapGgttPage(unsigned,uint64_t,void**) { return B_NOT_ALLOWED; }
#elif BAD_MAP
#include "bad-map.inc"
#elif BAD_REVOKE
#include "bad-revoke.inc"
#elif BAD_SCALAR
#include "bad-scalar.inc"
#elif BAD_CLONE
#include "bad-clone.inc"
#elif BAD_VECTOR
#include "bad-vector.inc"
#else
#include "vm.inc"
#endif
#undef TRACE
static int map_physical_memory(const char* name,phys_addr_t start,size_t length,
    uint32 spec,uint32 protection,void** address)
{ return vm_map_physical_memory(1,name,address,spec,length,protection,start,false); }
using mutex=int;
static void mutex_init(mutex* m,const char*) { *m=0; }
static void mutex_lock(mutex* m) { assert((*m)++==0); }
static void mutex_unlock(mutex* m) { assert(--(*m)==0); }
struct FramebufferFont { int glyphHeight,glyphWidth; uint8* data; };
static uint8 glyphs[4096];
static FramebufferFont smallFont={16,8,glyphs},bigFont={16,8,glyphs};
struct frame_buffer_boot_info {
    int area; addr_t physical_frame_buffer,frame_buffer; int width,height,depth,bytes_per_row;
    uint8 vesa_capabilities;
};
struct vesa_mode {};
struct edid1_info {};
struct kernel_args {
    struct {
        bool enabled;
        struct { uint64_t start,size; } physical_buffer;
        int width,height,depth,bytes_per_row;
    } frame_buffer;
    uint8 vesa_capabilities;
    size_t vesa_modes_size;
    void* vesa_modes;
    edid1_info* edid_info;
};
constexpr int B_MODULE_INIT=1,B_MODULE_UNINIT=2,B_SAFEMODE_DISABLE_BIOS_CALLS=3;
#define FRAME_BUFFER_CONSOLE_MODULE_NAME "console/frame_buffer/v1"
#define FRAME_BUFFER_BOOT_INFO "frame_buffer/v1"
#define VESA_MODES_BOOT_INFO "vesa"
#define VESA_EDID_BOOT_INFO "edid"
#define IS_USER_ADDRESS(x) ((x)<4096)
#define KERNEL_PMAP_BASE 0
static bool get_safemode_boolean_early(kernel_args*,int,bool) { return true; }
static bool team_current_is_jailed() { return false; }
static void debug_stop_screen_debug_output() {}
static bool debug_screen_output_enabled() { return false; }

#ifdef N150_DESKTOP_SESSION
static n150_cpu_display* ramService=nullptr;
#endif
static bool failInstall;
static void* fbRecord=nullptr;
static n150_scanout_gate* service=nullptr;
static n150_ggtt_gate* reservation=nullptr;
static int add_boot_item(const char* name,void* p,size_t bytes)
{
#ifdef N150_DESKTOP_SESSION
    if (!strcmp(name,RENKU_CPU_DISPLAY_ITEM)) {
        assert(!ramService && bytes==sizeof(n150_cpu_display));
        ramService=static_cast<n150_cpu_display*>(p);
    }
#endif
    if (!strcmp(name,FRAME_BUFFER_BOOT_INFO)) fbRecord=p;
    if (!strcmp(name,RENKU_GGTT_GATE_ITEM)) {
        assert(bytes==sizeof(*reservation)); reservation=(n150_ggtt_gate*)p;
    }
    if (!strcmp(name,RENKU_SCANOUT_GATE_ITEM)) {
        if (failInstall) return B_ERROR;
        assert(bytes==sizeof(*service)); service=(n150_scanout_gate*)p;
    }
    return B_OK;
}
static void* get_boot_item(const char*,size_t*) { return fbRecord; }
struct console_module_info {
    struct { const char* name; int flags; int (*ops)(int,...); } info;
    int (*size)(int*,int*); void (*cursor)(int,int); void (*put)(int,int,uint8,uint8);
    void (*fill)(int,int,int,int,uint8,uint8); void (*blit)(int,int,int,int,int,int);
    void (*clear)(uint8);
};
bool frame_buffer_console_available();
#if OLD
#include "old-console.inc"
#elif BAD_GLYPH
#include "bad-glyph.inc"
#else
#include "console.inc"
#endif
#undef TRACE
struct BlitParameters {
    uint8 *from,*to;
    int fromWidth,fromLeft,fromTop,fromRight,fromBottom,toBytesPerRow,toLeft,toTop;
};
constexpr int BOOT_SPLASH_STAGE_MAX=8,kSplashIconsWidth=80;
static void compute_splash_icons_placement(int,int,int& w,int& h,int& x,int& y)
{ w=80; h=16; x=y=0; }
static void blit(BlitParameters params,int)
{ assert(irq>0 || !n150_gate::enabled()); params.to[0]^=1; }
#if OLD
#include "old-splash.inc"
#else
#include "splash.inc"
#endif
static bool sHandOverKDL;
static int sDebuggerOnCPU=-1,sHandOverKDLToCPU=-1;
static void enter_kernel_debugger(int,int&) {}
static void kernel_debugger_loop(const char*,const char*,va_list,int) {}
static void exit_kernel_debugger() {}
static void hand_over_kernel_debugger() {}
static void debug_trap_cpu_in_kdl(int,bool) {}
#if OLD
#include "old-kdl.inc"
#elif BAD_KDL
#include "bad-kdl.inc"
#else
#include "kdl.inc"
#endif
static void kdl(const char* msg,...)
{
    va_list args;
    va_start(args,msg);
    kernel_debugger_internal("",msg,args,0);
    va_end(args);
}
static struct { bool ignore_output,boot_debug_output; int x,y; } sScreen;
static bool in_command_invocation() { return false; }
static void hide_cursor() { console_move_cursor(-1,-1); }
static void update_cursor(int x,int y) { console_move_cursor(x,y); }
static void parse_character(char c) { console_put_glyph(0,0,c,0x70); }
#if OLD
#include "old-blue.inc"
#else
#include "blue.inc"
#endif
