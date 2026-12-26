// SPDX-License-Identifier: MIT
#ifndef RENKU_CP37D_GATE_CORE_H
#define RENKU_CP37D_GATE_CORE_H
#include "ScanoutGate.h"

// Only the candidate x86_64 kernel and the synthetic host compile this file.
// No constructors, sleeping lock, allocation or output on any writer/KDL path.
namespace n150_gate {
enum : uint64_t {
    Writing=1, Closing=2, Held=4, Revoked=8, Unknown=16, Shared=32, Changing=64,
    Confirmed=1u<<7, Checking=1u<<8, Revoking=1u<<9, MayClone=1u<<10,
    Work=1u<<11, Restore=1u<<21, Generation=UINT64_C(1)<<32,
    Pins=Generation-Work, Closed=Closing|Held
};
// Exact sparse page bitmap for independent physical access before the
// inventory has been qualified. Exhaustion blocks confirmation, never
// silently evicts evidence. The N150 DMAR profile admits only 39-bit HPAs.
constexpr uint64_t kHostLimit=UINT64_C(1)<<39;
constexpr unsigned kSlots=8192;
struct Region { uint64_t key, mask[8]; }; // 512 pages per 2 MiB region
// Single-boot, append-only. A failed or returned lease never reopens a
// sealed physical page to generic aliases. Screen and GGTT services have
// the same resident state and one gate generation.
constexpr unsigned kGgttSlots=8;
struct Ggtt {
    n150_gate_range table;
    uint64_t pages[kGgttSlots],token;
    uint32_t count,granted,consumed,opening,areas[kGgttSlots];
    uintptr_t opener;
    bool bound;
};
struct State {
    Ggtt ggtt;
    uint64_t physical,bytes,word;
    int32_t gop,panel;
    uintptr_t writer;
    uint64_t publisher,epoch;
    n150_gate_backing trial,backing;
    bool bound,overflow;
    Region history[kSlots];
};
static_assert(__atomic_always_lock_free(8,0),"requires native x86-64 CAS");

// One zero-initialized object in main.cpp in production. The stand-alone
// host adapter uses a single translation unit.
#if defined(N150_GATE_KERNEL)
extern State state;
#else
static State state={};
#endif

template<class T> inline T get(const T& v) { return __atomic_load_n(&v,__ATOMIC_ACQUIRE); }
template<class T> inline void set(T& dst,T v) { __atomic_store_n(&dst,v,__ATOMIC_RELEASE); }
inline bool replace(uint64_t old,uint64_t next)
{
    return __atomic_compare_exchange_n(&state.word,&old,next,false,
        __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
inline void clear(uint64_t bits) { __atomic_fetch_and(&state.word,~bits,__ATOMIC_RELEASE); }
inline void emergency() { __atomic_fetch_or(&state.word,Revoked,__ATOMIC_ACQ_REL); }
inline void alias() { __atomic_fetch_or(&state.word,Revoked|Unknown,__ATOMIC_ACQ_REL); }
inline uint64_t sample()
{
#ifdef N150_GATE_KERNEL
    if (__atomic_load_n(&gKernelShutdown,__ATOMIC_ACQUIRE)) emergency();
#endif
    return get(state.word);
}
inline bool enabled() { return state.physical!=0; }
inline bool exact(uint64_t address,uint64_t bytes)
{
    return enabled() && address==state.physical && bytes==state.bytes;
}
// x86-64 strips non-address bits when creating the PTE. Reject
// overflowing and non-physical arguments before normalization.
inline bool representable(uint64_t address,uint64_t bytes)
{
    const uint64_t limit=UINT64_C(1)<<52;
    return address<limit && bytes<=limit-address;
}
inline bool overlaps(uint64_t address,uint64_t bytes)
{
    if (!enabled() || !bytes) return false;
    return !representable(address,bytes) || (address<state.physical+state.bytes
        && (address>=state.physical || bytes>state.physical-address));
}
inline bool intersects(const n150_gate_range& r,uint64_t pa,uint64_t bytes)
{
    return pa<r.start+r.bytes && r.start<pa+bytes;
}
inline bool valid(const n150_gate_backing* b)
{
    if (!b || !b->count || b->count>58) return false;
    const auto& a=b->aperture;
    if (!a.start || ((a.start|a.bytes)&4095) || a.start>=kHostLimit
        || a.bytes>kHostLimit-a.start || a.bytes>(UINT64_C(1)<<32)
        || state.physical<a.start || state.bytes>a.bytes
        || state.physical-a.start>a.bytes-state.bytes) return false;
    uint64_t left=state.bytes;
    for (unsigned i=0;i<b->count;++i) {
        const auto& r=b->ranges[i];
        if (!r.start || !r.bytes || ((r.start|r.bytes)&4095) || r.bytes>left
            || r.start>=kHostLimit || r.bytes>kHostLimit-r.start) return false;
        for (unsigned j=0;j<i;++j)
            if (intersects(b->ranges[j],r.start,r.bytes)) return false;
        left-=r.bytes;
    }
    return left==0;
}
inline bool same(const n150_gate_backing& a,const n150_gate_backing& b)
{
    if (a.count!=b.count || a.aperture.start!=b.aperture.start
        || a.aperture.bytes!=b.aperture.bytes) return false;
    for (unsigned i=0;i<a.count;++i)
        if (a.ranges[i].start!=b.ranges[i].start || a.ranges[i].bytes!=b.ranges[i].bytes)
            return false;
    return true;
}
inline Region* region(uint64_t index,bool create)
{
    uint64_t key=index+1;
    unsigned slot=(index*4051)&(kSlots-1);
    for (unsigned i=0;i<64;++i) {
        Region& r=state.history[(slot+i)&(kSlots-1)];
        uint64_t old=__atomic_load_n(&r.key,__ATOMIC_SEQ_CST);
        if (!old) {
            if (!create) return nullptr;
            if (__atomic_compare_exchange_n(&r.key,&old,key,false,
                    __ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST)) return &r;
        }
        if (old==key) return &r;
    }
    if (create) __atomic_store_n(&state.overflow,true,__ATOMIC_SEQ_CST);
    return nullptr;
}
// Either mark the touched pages before handing out a pointer, or check
// whether a preceding request could have handed out one. Never erase marks
// on unmap: another clone or a transfer might have survived the original.
inline bool history(uint64_t start,uint64_t bytes,bool mark)
{
    if (start>=kHostLimit) return false;
    uint64_t first=start>>12;
    uint64_t last=(start+bytes-1)>>12;
    if (last>=(kHostLimit>>12)) last=(kHostLimit>>12)-1;
    while (first<=last) {
        Region* r=region(first>>9,mark);
        if (!r && mark) return true;
        if (r) {
            uint64_t mask=UINT64_MAX<<(first&63);
            if ((first>>6)==(last>>6)) mask&=UINT64_MAX>>(63-(last&63));
            uint64_t& word=r->mask[(first>>6)&7];
            if (mark) __atomic_fetch_or(&word,mask,__ATOMIC_SEQ_CST);
            else if (__atomic_load_n(&word,__ATOMIC_SEQ_CST)&mask) return true;
        }
        first=(first|63)+1;
    }
    return false;
}
inline bool observePhysical(uint64_t pa,uint64_t bytes)
{
    if (!enabled()) return true;
    if (!bytes || !representable(pa,bytes) || overlaps(pa,bytes)) return false;
    const auto& g=state.ggtt;
    if (!__atomic_load_n(&state.bound,__ATOMIC_SEQ_CST)
        || !__atomic_load_n(&g.bound,__ATOMIC_SEQ_CST)
        || intersects(g.table,pa,bytes)) {
#ifdef N150_GATE_HOST_MARK
        N150_GATE_HOST_MARK(false);
#endif
        if (!__atomic_load_n(&state.overflow,__ATOMIC_SEQ_CST)) history(pa,bytes,true);
#ifdef N150_GATE_HOST_MARK
        N150_GATE_HOST_MARK(true);
#endif
        // The publish/scan in confirm() either observes our full mark or
        // this second load observes its immutable backing inventory.
        if (!__atomic_load_n(&state.bound,__ATOMIC_SEQ_CST)) return true;
    }
    const unsigned slots=__atomic_load_n(&g.count,__ATOMIC_SEQ_CST);
    for (unsigned i=0;i<slots;++i)
        if (intersects({g.pages[i],4096},pa,bytes)) return false;
    if (intersects(state.backing.aperture,pa,bytes)) return false;
    for (unsigned i=0;i<state.backing.count;++i)
        if (intersects(state.backing.ranges[i],pa,bytes)) return false;
    return true;
}
// Boot CPU only, before platform and VM startup. A second registration
// cannot reset a consumed capability or legitimize an earlier mapping.
inline bool init(uint64_t physical,uint64_t bytes)
{
    if (enabled()) { alias(); return false; }
    if (!physical || (physical&4095) || bytes!=4800*1920
        || !representable(physical,bytes)) return false;
    state.gop=state.panel=-1;
    state.bytes=bytes;
    state.physical=physical;
    return true;
}
inline unsigned ggttSlot(int32_t id)
{
    const auto& g=state.ggtt;
    if (id>=0) {
        const unsigned count=get(g.count);
        for (unsigned i=0;i<count;++i)
            if (get(g.areas[i])==uint32_t(id)+1) return i;
    }
    return kGgttSlots;
}
inline bool known(int32_t id)
{
    return enabled() && id>=0 && (get(state.gop)==id || get(state.panel)==id
        || ggttSlot(id)<kGgttSlots);
}
inline bool canClone(int32_t id)
{
    if (!enabled() || id<0) return true;
    if (get(state.gop)==id || ggttSlot(id)<kGgttSlots) return false;
    return get(state.panel)!=id || (sample()&(MayClone|Revoking))==MayClone;
}
// Under the source area cache lock, before detaching its clones. Keep
// admission closed through deletion, including an already queued cloner.
inline void closeClones(int32_t id)
{
    if (enabled() && id>=0 && get(state.panel)==id)
        __atomic_fetch_or(&state.word,Revoking,__ATOMIC_ACQ_REL);
}
// Called with the kernel address space write-locked. Changing excludes a
// concurrent acquire/finish/share. A close racing an acquire loses or the
// acquire rechecks the IDs after reserving Closing.
inline bool beginChange(bool deleting=false)
{
    uint64_t w=sample();
    if (deleting && (w&MayClone) && !(w&Revoking)) return false;
    return !(w&(Closed|Changing)) && replace(w,w|Changing);
}
inline bool mapped(bool console,int32_t id)
{
    if (!enabled() || id<0 || known(id) || get(console?state.gop:state.panel)>=0) {
        alias();
        return false;
    }
    set(console?state.gop:state.panel,id);
    return true;
}
inline bool unmapped(int32_t id)
{
    if (!known(id) || id!=get(state.panel) || (sample()&Closed)) {
        alias();
        return false;
    }
    clear(MayClone|Revoking);
    set(state.panel,int32_t(-1));
    return true;
}

inline uintptr_t thread()
{
#ifdef N150_GATE_KERNEL
    return gKernelStartup ? 0 : (uintptr_t)thread_get_current_thread();
#else
    static thread_local int marker;
    return (uintptr_t)&marker;
#endif
}
class Writer {
    bool fLive;
    Writer(const Writer&)=delete;
    Writer& operator=(const Writer&)=delete;
public:
    Writer(): fLive(true)
    {
        if (!enabled()) return;
        uint64_t w=sample();
        fLive=!(w&(Closed|Writing)) && replace(w,w|Writing);
        if (fLive) set(state.writer,thread());
    }
    bool active() const { return fLive; }
    ~Writer()
    {
        if (!fLive || !enabled()) return;
        // Individual WC store spans are also fenced before CPU migration.
        asm volatile("sfence" ::: "memory");
        set(state.writer,uintptr_t(0));
        clear(Writing);
    }
};

inline int32_t acquire(uint64_t publisher,uint64_t epoch,uint64_t pa,uint64_t bytes,
    int32_t gop,int32_t panel,const n150_gate_backing* backing,uint64_t* token)
{
    if (!publisher || !epoch || !token || !exact(pa,bytes))
        return N150_GATE_UNAVAILABLE;
    if (!valid(backing)) return N150_GATE_ALIAS;
#ifdef N150_GATE_KERNEL
    if (gKernelStartup || !are_interrupts_enabled()) return N150_GATE_BUSY;
#endif
    uint64_t w=sample();
    if (w&(Shared|Unknown)) return N150_GATE_ALIAS;
    if (w&Revoked) return N150_GATE_LOST;
    if (w&(Closed|Changing) || (w>>32)==UINT32_MAX || !replace(w,w|Closing))
        return N150_GATE_BUSY;
    int32_t error=N150_GATE_WRITER;
    // At most 100 bounded sleeps in the opening thread, never the console
    // or a debugger context. No lock is required of a draining writer.
    for (unsigned i=0;;++i) {
        w=sample();
        if (gop<0 || panel<0 || gop==panel || get(state.gop)!=gop
            || get(state.panel)!=panel || (w&Unknown)) { error=N150_GATE_ALIAS; break; }
        if (w&Revoked) { error=N150_GATE_LOST; break; }
        if (!(w&Writing)) {
            uint64_t next=((w&~Closing)|Held)+Generation;
            state.publisher=publisher;
            state.epoch=epoch;
            state.trial=*backing; // still device addresses, no PA comparison
            if (replace(w,next)) {
                *token=next>>32;
                return N150_GATE_OK;
            }
            continue;
        }
        if (i>=100 || get(state.writer)==thread()) break;
#ifdef N150_GATE_KERNEL
        snooze(100);
#elif defined(N150_GATE_HOST_WAIT)
        N150_GATE_HOST_WAIT();
#else
        asm volatile("pause" ::: "memory");
#endif
    }
    clear(Closing);
    return error;
}

// Called only by the N150 owner after TES=0 and re-reading GGTT under
// the same platform lease. An unconfirmed holder may give the aperture
// back but may not enter any work or recovery operation.
inline int32_t confirm(uint64_t token,const n150_gate_backing* b)
{
    uint64_t w=sample();
    if (!token || (w>>32)!=token || !(w&Held) || (w&Revoked)) return N150_GATE_LOST;
    if ((w&(Checking|Confirmed)) || !replace(w,w|Checking)) return N150_GATE_BUSY;
    bool ok=valid(b) && same(state.trial,*b);
    if (ok && __atomic_load_n(&state.bound,__ATOMIC_SEQ_CST))
        ok=same(state.backing,state.trial);
    if (ok) {
        for (unsigned i=0;i<state.trial.count;++i) {
            const auto& r=state.trial.ranges[i];
            if (intersects(state.trial.aperture,r.start,r.bytes)) ok=false;
        }
    }
    if (ok && !__atomic_load_n(&state.bound,__ATOMIC_SEQ_CST)) {
        state.backing=state.trial;
        __atomic_store_n(&state.bound,true,__ATOMIC_SEQ_CST);
        const auto& a=state.backing.aperture;
        if (history(a.start,a.bytes,false)) ok=false;
        for (unsigned i=0;i<state.backing.count;++i) {
            const auto& r=state.backing.ranges[i];
            if (history(r.start,r.bytes,false)) ok=false;
        }
        if (__atomic_load_n(&state.overflow,__ATOMIC_SEQ_CST)) ok=false;
    }
    for (;;) {
        w=sample();
        const int32_t result=!ok || (w&Unknown) ? N150_GATE_ALIAS
            : (w&Revoked) ? N150_GATE_LOST : N150_GATE_OK;
        if (replace(w,(w&~Checking)|(result==N150_GATE_OK ? Confirmed : Revoked)))
            return result;
    }
}
inline int32_t validate(uint64_t w,uint64_t token,bool recovery)
{
    if (!token || (w>>32)!=token || !(w&Held)) return N150_GATE_LOST;
    if (w&Unknown) return N150_GATE_ALIAS;
    return !recovery && ((w&Revoked) || !(w&Confirmed)) ? N150_GATE_LOST : N150_GATE_OK;
}
inline int32_t check(uint64_t token,bool recovery) { return validate(sample(),token,recovery); }
inline int32_t enter(uint64_t token,bool recovery)
{
    uint64_t unit=recovery?Restore:Work;
    for (;;) {
        uint64_t w=sample();
        int32_t r=validate(w,token,recovery);
        if (r) return r;
        if (!(w&Confirmed)) return N150_GATE_LOST;
        if ((w/unit&1023)==1023) return N150_GATE_BUSY;
        if (replace(w,w+unit)) return N150_GATE_OK;
    }
}
inline int32_t leave(uint64_t token,bool recovery)
{
    uint64_t unit=recovery?Restore:Work;
    for (;;) {
        uint64_t w=sample();
        if (!token || (w>>32)!=token || !(w&Held) || !(w/unit&1023))
            return N150_GATE_LOST;
        if (replace(w,w-unit)) return validate(w,token,recovery);
    }
}
// The same Checking lock also excludes finish(), and uses the *current*
// screen token, not just an epoch supplied by a caller. No I/O while
// acquiring the lock. A contender fails instead of spinning.
class GgttLock {
    bool fHeld;
public:
    explicit GgttLock(uint64_t e):fHeld(false) {
        uint64_t w=sample();
        if (!e || validate(w,w>>32,false)!=N150_GATE_OK || (w&Checking)
            || !replace(w,w|Checking)) return;
        fHeld=true;
        if (state.epoch!=e) { clear(Checking); fHeld=false; }
    }
    bool live() const {
        return fHeld && validate(sample(),get(state.ggtt.token),false)==N150_GATE_OK;
    }
    bool working() const {
        const uint64_t pins=sample()&Pins;
        return pins && pins<Restore && live();
    }
    bool held() const { return fHeld; }
    ~GgttLock() { if (fHeld) clear(Checking); }
    GgttLock(const GgttLock&)=delete;
    GgttLock& operator=(const GgttLock&)=delete;
};
inline bool bindGgtt(uint64_t e,uint64_t bar,uint32_t ggc)
{
    GgttLock lock(e);
    const uint64_t barSize=UINT64_C(16)<<20;
    const unsigned ggms=(ggc>>6)&3;
    if (!lock.held() || !bar || (bar&(barSize-1)) || bar>kHostLimit-barSize
        || !ggms || ggc>=0xffff || intersects(state.backing.aperture,bar,barSize))
        return false;
    for (unsigned i=0;i<state.backing.count;++i)
        if (intersects(state.backing.ranges[i],bar,barSize)) return false;
    auto& g=state.ggtt;
    const n150_gate_range r={bar+barSize/2,UINT64_C(1)<<(20+ggms)};
    if (!__atomic_load_n(&g.bound,__ATOMIC_SEQ_CST)) {
        g.table=r;
        __atomic_store_n(&g.bound,true,__ATOMIC_SEQ_CST);
    }
    if (r.start!=g.table.start || r.bytes!=g.table.bytes || get(g.count)) return false;
    set(g.token,sample()>>32);
    return lock.live();
}
inline bool permitGgtt(uint64_t e,uint64_t pa)
{
    GgttLock lock(e);
    auto& g=state.ggtt;
    if (!lock.working() || !get(g.bound) || (pa&4095) || pa<g.table.start
        || pa-g.table.start>=g.table.bytes) return false;
    // A single PTE page corresponds to 512 4K translations. Independently
    // constrain the owner's request to BAR2, outside the lower 16 MiB,
    // the boot surface and a full adjacent 2 MiB guard on both sides.
    // The owner additionally enforces its ordered list and PCI lease.
    constexpr uint64_t window=UINT64_C(2)<<20;
    const uint64_t first=(pa-g.table.start)*512;
    const auto& a=state.backing.aperture;
    const uint64_t active=state.physical-a.start;
    if (first<8*window || first+window>a.bytes || first+window>(UINT64_C(1)<<30)
        || (first<active+state.bytes+window && active<first+2*window))
        return false;
    const unsigned slot=get(g.count);
    if (slot>=kGgttSlots || g.consumed) return false;
    for (unsigned i=0;i<slot;++i) if (g.pages[i]==pa) return false;
    // Publish before inspecting the monotonic alias history. Either a
    // concurrent mapper marked the page first, or its post-mark check
    // sees the seal. Denied slots confer no rights and cannot be retried.
    g.pages[slot]=pa;
    __atomic_store_n(&g.count,slot+1,__ATOMIC_SEQ_CST);
    if (history(pa,4096,false) || __atomic_load_n(&state.overflow,__ATOMIC_SEQ_CST)
        || !lock.working()) return false;
    g.granted|=1u<<slot;
    return true;
}
inline bool activeGgttSlot(unsigned slot,uint64_t pa)
{
    const auto& g=state.ggtt;
    return slot<get(g.count) && get(g.opening)==slot+1 && get(g.opener)==thread()
        && g.pages[slot]==pa
        && (g.granted&g.consumed&(1u<<slot)) && !get(g.areas[slot])
        && (sample()&Checking) && check(get(g.token),false)==N150_GATE_OK;
}
inline bool publishGgttArea(unsigned slot,int32_t id)
{
    if (slot>=kGgttSlots || id<0 || known(id) || get(state.ggtt.areas[slot])) return false;
    set(state.ggtt.areas[slot],uint32_t(id)+1);
    return true;
}
inline void removedGgttArea(int32_t id)
{
    const unsigned slot=ggttSlot(id);
    if (slot<kGgttSlots) set(state.ggtt.areas[slot],0u);
}
#ifdef N150_GATE_KERNEL
// Defined only inside vm.cpp. Ordinary physical maps have no slot.
int32_t mapGgttPage(unsigned slot,uint64_t pa,void** cpu);
#else
static int32_t (*hostGgttPage)(uint64_t,void**)=nullptr;
inline int32_t mapGgttPage(unsigned slot,uint64_t pa,void** cpu)
{
    if (!hostGgttPage || !activeGgttSlot(slot,pa)) return -1;
    const auto id=hostGgttPage(pa,cpu);
    if (id>=0 && !publishGgttArea(slot,id)) alias();
    return id;
}
#endif
inline int32_t mapGgtt(uint64_t e,uint64_t pa,void** cpu)
{
    if (!cpu) return -1;
    *cpu=nullptr;
    GgttLock lock(e);
    if (!lock.working()) return -1;
    auto& g=state.ggtt;
    // Hand out at most one live PTE page, even to the same epoch.
    for (unsigned i=0;i<get(g.count);++i) if (get(g.areas[i])) return -1;
    for (unsigned i=0;i<get(g.count);++i) {
        const auto bit=1u<<i;
        if (g.pages[i]!=pa || !(g.granted&bit) || (g.consumed&bit)) continue;
        g.consumed|=bit; // one attempt. On failure no second writable alias.
        // Return a created ID even on late revocation, for cleanup.
        set(g.opener,thread());
        set(g.opening,i+1);
        const auto id=mapGgttPage(i,pa,cpu);
        set(g.opening,0u);
        set(g.opener,uintptr_t(0));
        if (id<0) *cpu=nullptr;
        return id;
    }
    return -1;
}
inline int32_t finish(uint64_t token)
{
    for (;;) {
        uint64_t w=sample();
        int32_t r=validate(w,token,true);
        if (r) return r;
        if (w&(Pins|Checking)) return N150_GATE_BUSY;
        // Acquire Checking before inspecting IDs. A complete map+publish
        // cycle can otherwise leave the same word between load and CAS.
        if (!replace(w,w|Checking)) continue;
        for (unsigned i=0;i<get(state.ggtt.count);++i) {
            if (get(state.ggtt.areas[i])) { clear(Checking); return N150_GATE_BUSY; }
        }
        w=sample();
        if (!(w&(Pins|Unknown)) && replace(w,w&~(Held|Confirmed|Checking)))
            return (w&Revoked) ? N150_GATE_RETURNED_REVOKED : N150_GATE_OK;
        clear(Checking);
    }
}
inline int32_t share(int32_t id)
{
    if (id<0 || !enabled()) return N150_GATE_UNAVAILABLE;
    for (;;) {
        uint64_t w=sample();
        if (w&(Closed|Changing|Revoking)) return N150_GATE_BUSY;
        if (get(state.panel)!=id) return N150_GATE_ALIAS;
        // The first user grant permanently consumes admission, even if the
        // clone fails, is removed, or the panel is later opened again.
        if (replace(w,w|Shared|MayClone)) return N150_GATE_OK;
    }
}
#if defined(N150_GATE_KERNEL) && !defined(N150_GATE_DEFINE)
extern n150_scanout_gate sService;
extern n150_ggtt_gate sGgttService;
#else
#ifdef N150_GATE_DEFINE
State state={};
#else
static
#endif
n150_scanout_gate sService __attribute__((unused))={
    3,sizeof(n150_scanout_gate),acquire,confirm,check,enter,leave,finish,share
};
#ifndef N150_GATE_DEFINE
static
#endif
n150_ggtt_gate sGgttService __attribute__((unused))={
    1,sizeof(n150_ggtt_gate),permitGgtt,mapGgtt,bindGgtt
};
#endif
} // namespace n150_gate
#endif
