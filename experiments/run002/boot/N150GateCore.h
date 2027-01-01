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
    uintptr_t opener,closer;
    bool bound;
    // Successor namespace of the boot GOP. Protected by Checking after boot.
    uint64_t inherited;
    n150_gate_range seal;
    bool sealed, admitted, attempted;
    n150_va_ticket issued;
    // Successor VA reservations outlive STOP but never the device lease.
    n150_gate_range stolen,owned;
    uint64_t ownerToken,ownerEpoch,baseline[512];
    const volatile uint64_t* writable;
    enum Phase : uint32_t { Idle, Reserved, Claimed, Returning, Returned, RcsOwned };
    Phase phase;
};
struct State {
    Ggtt ggtt;
    uint64_t physical,bytes,word;
    int32_t gop,panel;
    uintptr_t writer;
    uint64_t publisher,epoch;
#ifdef N150_DESKTOP_SESSION
    // Panel numbers may be recycled. An old FINISH must never authorize a
    // replacement mapping, even if the new area has the same numeric id.
    uint64_t panelSerial,holderSerial,returnedToken;
    uint64_t ramPublisher,ramPanel;
    bool ramPaused;
#endif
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
    if (__atomic_load_n(&g.sealed,__ATOMIC_SEQ_CST)
        && intersects(g.seal,pa,bytes)) return false;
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
// Only the boot CPU, on successful import of the post-ExitBootServices
// message. A second producer or a mismatch invalidates the transition.
inline void inheritGop(uint64_t physical,uint64_t length)
{
    auto& g=state.ggtt;
    if (!enabled() || g.inherited || physical!=state.physical
        || length<state.bytes || !representable(physical,length) || get(g.bound)) {
        g.inherited=UINT64_MAX;
        return;
    }
    g.inherited=length;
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
#ifdef N150_DESKTOP_SESSION
    if (!console) {
        const auto n=get(state.panelSerial);
        if (n==UINT64_MAX) { alias(); return false; }
        set(state.panelSerial,n+1);
    }
#endif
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
#ifdef N150_DESKTOP_SESSION
        // RAM mode has no physical clone. Only its publisher can take
        // the display, after the last accepted CPU frame has drained.
        if (get(state.ramPublisher) && (!get(state.ramPaused)
                || get(state.ramPublisher)!=publisher
                || get(state.ramPanel)!=get(state.panelSerial))) {
            error=N150_GATE_BUSY;
            break;
        }
#endif
        if (!(w&Writing)) {
            uint64_t next=((w&~Closing)|Held)+Generation;
#ifdef N150_DESKTOP_SESSION
            state.holderSerial=get(state.panelSerial);
#endif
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
#ifdef N150_DESKTOP_SESSION
    if (!recovery && (w&Revoking)) return N150_GATE_LOST;
#endif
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
#ifdef N150_DESKTOP_SESSION
        // Changing under Held is the exclusive console copy.
        if (w&Changing) return N150_GATE_BUSY;
#endif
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
    explicit GgttLock(uint64_t e,bool recovery=false):fHeld(false) {
        uint64_t w=sample();
        if (!e || validate(w,w>>32,recovery)!=N150_GATE_OK || (w&Checking)
            || !replace(w,w|Checking)) return;
        fHeld=true;
        if (state.epoch!=e) { clear(Checking); fHeld=false; }
    }
    bool live(bool recovery=false) const {
        return fHeld && validate(sample(),get(state.ggtt.token),recovery)==N150_GATE_OK;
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
inline bool sealNamespace(Ggtt&);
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
    // A picture-only generation may have come and gone. Never reopen
    // a namespace once a VA request has consumed it (even on refusal).
    if (g.attempted || g.phase!=Ggtt::Idle) return false;
    if (g.inherited && !get(g.token)) g.admitted=sealNamespace(g);
    set(g.token,sample()>>32);
    return lock.live();
}
#if !defined(N150_GATE_KERNEL) || defined(N150_GATE_HOST_MARK)
// Historical host-only page-lease regression. Absent in the Live kernel.
inline bool permitGgtt(uint64_t e,uint64_t pa)
{
    GgttLock lock(e);
    auto& g=state.ggtt;
    if (g.inherited || !lock.working() || !get(g.bound) || (pa&4095) || pa<g.table.start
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
#endif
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
inline bool exactGrant(const n150_va_ticket* t)
{
    const auto& g=state.ggtt;
    if (!t || !t->serial || t->status!=N150_VA_ISSUED || t->epoch!=g.issued.epoch
        || !t->remainingUs || t->remainingUs!=g.issued.remainingUs
        || t->serial!=g.issued.serial || t->index!=g.issued.index || get(g.areas[0])
        || t->inventory!=g.issued.inventory || t->eligible!=g.issued.eligible) return false;
    if (g.ownerEpoch!=t->epoch || g.ownerToken!=get(g.token)
        || t->serial!=((g.ownerToken<<32)|1)
        || __builtin_memcmp(&t->scan,&g.issued.scan,sizeof t->scan)) return false;
    for (unsigned i=0;i<7;++i)
        if (t->slots[i]!=g.issued.slots[i] || t->original[i]!=g.issued.original[i]) return false;
    return true;
}
inline int32_t mapTicket(uint64_t e,uint64_t pa,void** cpu,const n150_va_ticket* t)
{
    if (!cpu) return -1;
    *cpu=nullptr;
    GgttLock lock(e);
    if (!lock.working()) return -1;
    auto& g=state.ggtt;
    if (t) {
        if (!exactGrant(t) || g.phase!=Ggtt::Reserved || g.consumed!=1) return -1;
        pa=g.table.start+uint64_t(t->index)*4096;
    } else if (g.attempted || get(g.sealed)) return -1;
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
        if (t && *cpu && !(uintptr_t(*cpu)&7))
            g.writable=static_cast<const volatile uint64_t*>(*cpu);
        return id;
    }
    return -1;
}
inline int32_t mapGgtt(uint64_t e,uint64_t pa,void** cpu)
{
    return mapTicket(e,pa,cpu,nullptr);
}
inline int32_t attachGgtt(const n150_va_ticket* t,void** cpu)
{
    return t ? mapTicket(t->epoch,0,cpu,t):-1;
}
// Admitted OS VA interval, in whole page-table pages. Only the single
// cold BCS0 route binds these limits. The framebuffer length comes from
// the successful boot handoff, not from a driver's choice of search mask.
// Permanently seal even on failure. There is no legacy GART fallback.
inline bool sealNamespace(Ggtt& g)
{
    const auto& a=state.backing.aperture;
    constexpr uint64_t window=UINT64_C(2)<<20, cap=UINT64_C(1)<<30;
    if (!g.inherited || state.physical<a.start || g.inherited>a.bytes
        || state.physical-a.start>a.bytes-g.inherited || a.bytes%window
        || g.table.bytes!=(UINT64_C(8)<<20) || get(g.sealed)) return false;
    // Keep low firmware/WOPCM space, the entire boot surface plus a
    // window, and the top window out. Never use above-aperture addresses.
    uint64_t bottom=(state.physical-a.start+g.inherited+window-1)/window+1;
    if (bottom<8) bottom=8;
    const uint64_t end=(a.bytes<cap ? a.bytes:cap)/window;
    if (end<=bottom+1 || end>g.table.bytes/4096) return false;
    g.seal={g.table.start+bottom*4096,(end-1-bottom)*4096};
    __atomic_store_n(&g.sealed,true,__ATOMIC_SEQ_CST);
    return !history(g.seal.start,g.seal.bytes,false)
        && !__atomic_load_n(&state.overflow,__ATOMIC_SEQ_CST);
}

// VM exclusion was published at CONFIRM. Commit the successor VA namespace
// under the same pin at the first successful all-engine STOP. No range is
// supplied by a client. Firmware/stolen RAM is never allocated here.
inline bool takeoverGgtt(uint64_t e,uint64_t bar,uint32_t ggc,n150_gate_range aperture,
    n150_gate_range stolen,n150_gate_range primary,uint32_t engines)
{
    GgttLock lock(e);
    auto& g=state.ggtt;
    const auto& a=state.backing.aperture;
    if (!lock.working() || !g.admitted || !get(g.sealed) || g.ownerToken
        || g.attempted || get(g.count) || g.phase!=Ggtt::Idle
        || (engines&7)!=7 || (engines&~31u) || ggc>=0xffff || ((ggc>>6)&3)!=3
        || bar!=g.table.start-(8u<<20) || !get(g.bound)
        || a.start!=aperture.start || a.bytes!=aperture.bytes
        || a.bytes<(128u<<20) || (a.bytes&(a.bytes-1)) || (a.start&(a.bytes-1))
        || primary.start!=state.physical-a.start || primary.bytes!=state.bytes
        || !stolen.start || !stolen.bytes || stolen.bytes>(512u<<20)
        || ((stolen.start|stolen.bytes)&4095) || stolen.start>kHostLimit-stolen.bytes
        || intersects(stolen,bar,16u<<20) || intersects(stolen,a.start,a.bytes)
        || get(state.overflow)) return false;
    for (unsigned i=0;i<state.backing.count;++i) {
        const auto& run=state.backing.ranges[i];
        if (run.start<stolen.start || run.bytes>stolen.bytes
            || run.start-stolen.start>stolen.bytes-run.bytes) return false;
    }
    const uint64_t lo=(g.seal.start-g.table.start)*512, bytes=g.seal.bytes*512;
    if (lo<(16u<<20) || lo<primary.start+g.inherited+(2u<<20)
        || !bytes || lo+bytes+(2u<<20)>a.bytes || !lock.working()) return false;
    g.owned={lo,bytes};
    g.stolen=stolen;
    g.ownerToken=get(g.token);
    g.ownerEpoch=e;
    return true;
}

inline bool inventorySlot(unsigned slot)
{
    return !slot && get(state.ggtt.sealed);
}
#if defined(N150_GATE_KERNEL)
inline uint64_t vaTime() { return uint64_t(system_time()); }
inline int32_t removeVa(int32_t id) { return delete_area(id); }
#else
static uint64_t (*hostClock)()=nullptr;
static int32_t (*hostDrop)(int32_t)=nullptr;
inline uint64_t vaTime() { return hostClock ? hostClock():0; }
inline int32_t removeVa(int32_t id) { return hostDrop ? hostDrop(id):-1; }
#endif

inline bool canRemoveVa()
{
    const auto& g=state.ggtt;
    return !get(g.sealed) || ((sample()&Checking) && get(g.closer)
        && get(g.closer)==thread());
}
inline int32_t closeVa(int32_t id)
{
    auto& g=state.ggtt;
    set(g.closer,thread());
    const int32_t status=removeVa(id);
    set(g.closer,uintptr_t(0));
    return status;
}
inline bool pageMatches(const Ggtt& g,bool skipSelected=false)
{
    if (!g.writable || !get(g.areas[1])) return false;
    for (unsigned j=0;j<512;++j) {
        if (g.writable[j]==g.baseline[j]) continue;
        if (!skipSelected) return false;
        unsigned i=0;
        while (i<7 && j!=g.issued.slots[i]) ++i;
        if (i==7) return false;
    }
    return true;
}
inline int32_t detachGgtt(const n150_va_ticket* t,int32_t id)
{
    if (!t || id<0) return -1;
    GgttLock lock(t->epoch,true);
    auto& g=state.ggtt;
    if (!lock.live(true) || !exactGrant(t) || (sample()&Pins)!=Restore
        || get(g.areas[1])!=uint32_t(id)+1
        || (g.phase!=Ggtt::Reserved && g.phase!=Ggtt::Claimed)) return -1;
    if (g.phase==Ggtt::Claimed && !pageMatches(g)) return -1;
    const auto r=closeVa(id);
    if (!r) g.writable=nullptr;
    return !r && get(g.areas[1]) ? -1:r;
}
// Same v4 eligibility for all engines. This predicate does not confer
// custody. The caller must own the complete sealed page, check the
// stable 64-bit original and exclude any currently borrowed range.
inline bool inactiveEntry(const Ggtt& g,unsigned i,uint64_t word)
{
    const uint64_t target=word&((kHostLimit-1)&~UINT64_C(4095));
    return i<511 && !(word&3) && !intersects(g.stolen,target,4096);
}

// First fit in the admitted extent. Build one 512-bit free map at a
// time. A PTE page is the atomic unit of VM custody and slot 511 is a
// guard, so merging across that boundary cannot be legal in this ABI.
inline n150_va_status firstFit(const GgttLock& lock,const volatile uint64_t* cpu,
    uint64_t& last,uint64_t until,n150_va_ticket& t)
{
    auto& g=state.ggtt;
    if (g.ownerEpoch!=t.epoch || g.ownerToken!=get(g.token)
        || g.owned.start!=(g.seal.start-g.table.start)*512 || g.owned.bytes!=g.seal.bytes*512)
        return N150_VA_NO_OWNER;
    auto& scan=t.scan;
    uint64_t previous=0;
    unsigned repeat=0;
    const unsigned start=unsigned((g.seal.start-g.table.start)/4096);
    bool context=false;
    for (unsigned page=0;page<g.seal.bytes/4096;++page) {
        uint64_t available[8]={};
        unsigned span=0, head=512, count=0;
        scan.finalFree=scan.finalSpan=scan.finalZero=scan.guardZero=0;
        for (unsigned i=0;i<512;++i) {
            if (!(i&31)) {
                if (!lock.working() || !get(g.areas[0])) return N150_VA_LOST;
                const uint64_t now=vaTime();
                if (now<last || now>=until) return N150_VA_BUDGET;
                last=now;
            }
            const unsigned at=page*512+i;
            const uint64_t a=cpu[at];
            const uint64_t b=cpu[at];
            ++t.inventory;
            if (i==511) ++scan.guard;
            if (a==UINT64_MAX || b==UINT64_MAX) { ++scan.unavailable; return N150_VA_UNAVAILABLE; }
            if (a!=b) { ++scan.unstable; return N150_VA_UNSTABLE; }
            g.baseline[i]=a;
            if (!a) { ++scan.zero; ++scan.finalZero; scan.guardZero=i==511; }
            else if (a&1) ++scan.present;
            else ++scan.invalid;
            if (repeat && a==previous) { ++scan.repeated; ++repeat; }
            else repeat=1;
            previous=a;
            if (repeat>scan.maxRepeat) scan.maxRepeat=repeat;
            // Under independent VA custody only. Veto every present word,
            // LM encoding, guard and even an inert payload naming stolen
            // memory (including any alias of a primary backing page).
            if (!inactiveEntry(g,i,a)) {
                if (i!=511) ++scan.excluded;
                span=0;
                continue;
            }
            ++t.eligible;
            scan.finalFree=++count;
            available[i/64]|=UINT64_C(1)<<(i%64);
            if (++span>scan.finalSpan) scan.finalSpan=span;
            if (span==4 && head==512) head=i-3;
        }
        if (head==512) continue;
        context=true;
        if (count<7) continue;
        for (unsigned i=0;i<4;++i) t.slots[i+3]=uint16_t(head+i);
        unsigned extra=0;
        for (unsigned i=0;i<511 && extra<3;++i)
            if ((i<head || i>=head+4) && (available[i/64]&(UINT64_C(1)<<(i%64))))
                t.slots[extra++]=uint16_t(i);
        if (extra!=3) return N150_VA_LOST;
        t.index=uint16_t(start+page);
        for (unsigned i=0;i<7;++i) {
            const unsigned j=t.slots[i];
            t.original[i]=g.baseline[j];
            if (t.original[i]) ++scan.replaced;
            if (cpu[page*512+j]!=t.original[i]) return N150_VA_LOST;
        }
        return N150_VA_ISSUED;
    }
    return context ? N150_VA_NO_AUX:N150_VA_NO_CONTEXT;
}

inline bool allocateGgtt(uint64_t e,uint64_t until,n150_va_ticket* result)
{
    if (!result) return false;
    auto& t=*result;
    t={};
    t.status=N150_VA_NO_OWNER;
    GgttLock lock(e);
    auto& g=state.ggtt;
    if (!lock.working() || !get(g.bound) || !g.inherited || g.attempted
        || get(g.count) || g.phase!=Ggtt::Idle) return false;
    g.attempted=true;
    t.epoch=e;
    t.status=N150_VA_RESERVED;
    if (!g.admitted) return false;
    t.status=N150_VA_NO_OWNER;
    if (g.ownerEpoch!=e || !g.ownerToken || g.ownerToken!=get(g.token)) return false;
    t.status=N150_VA_BUDGET;
    uint64_t last=vaTime();
    if (!last || until<=last || until-last>400000 || until>INT64_MAX) return false;

    // Slot 0 can never become writable. Publish immutable bounds before
    // the VM call, then prove teardown before issuing the writable view.
    g.pages[0]=g.seal.start;
    g.consumed=g.granted=1;
    set(g.count,1u);
    set(g.opener,thread());
    set(g.opening,1u);
    void* cpu=nullptr;
    const int32_t id=mapGgttPage(0,g.pages[0],&cpu);
    set(g.opening,0u);
    set(g.opener,uintptr_t(0));
    t.status=N150_VA_UNAVAILABLE;
    if (id<0) return false;
    if (cpu && !(uintptr_t(cpu)&7) && get(g.areas[0])==uint32_t(id)+1)
        t.status=firstFit(lock,static_cast<const volatile uint64_t*>(cpu),last,until,t);
    if (closeVa(id)!=0 || get(g.areas[0])) {
        alias();
        t.status=N150_VA_LOST;
        return false;
    }
    const uint64_t now=vaTime();
    if (!lock.working()) t.status=N150_VA_LOST;
    else if (now<last || now>=until) t.status=N150_VA_BUDGET;
    if (t.status!=N150_VA_ISSUED) return false;
    // One allocation per generation. The sequence cannot wrap or be reused.
    // Carry the final observation across the kernel/driver boundary.
    // 0 < until-now <= until-first <= 400000, independent of uptime.
    t.remainingUs=uint32_t(until-now);
    t.serial=(get(g.token)<<32)|1;
    g.issued=t;
    g.phase=Ggtt::Reserved;
    g.pages[1]=g.table.start+uint64_t(t.index)*4096;
    g.granted|=2;
    set(g.count,2u);
    return true;
}

inline bool controlGgtt(const n150_va_ticket* t,n150_va_op op)
{
    if (!t || !t->serial || t->status!=N150_VA_ISSUED) return false;
    const bool recovery=op==N150_VA_RETURN
        || ((op==N150_VA_HOLDS || op==N150_VA_NEIGHBOURS) && (sample()&Pins)>=Restore);
    GgttLock lock(t->epoch,recovery);
    auto& g=state.ggtt;
    if (!lock.live(recovery) || !exactGrant(t)) return false;
    if (op==N150_VA_RETURN) {
        // Called only after MMIO close, PTE rollback and DMA retirement.
        // VM deletion alone is never permission to recycle the addresses.
        if (get(g.areas[1]) || (sample()&Pins)
            || (g.phase!=Ggtt::Reserved && g.phase!=Ggtt::Claimed)) return false;
        g.phase=Ggtt::Returning;
        return true;
    }
    if (!get(g.areas[1])) return false;
    if (op==N150_VA_NEIGHBOURS)
        return g.phase==Ggtt::Claimed && (recovery ? (sample()&Pins)>=Restore:lock.working())
            && pageMatches(g,true) && (recovery ? lock.live(true):lock.working());
    if (op==N150_VA_HOLDS)
        return g.phase==Ggtt::Claimed && (lock.live() || (sample()&Pins)>=Restore);
    if (op!=N150_VA_CLAIM || g.phase!=Ggtt::Reserved || !lock.working()) return false;
    if (!pageMatches(g) || !lock.working()) return false;
    g.phase=Ggtt::Claimed;
    return true;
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
        auto& g=state.ggtt;
        if (g.phase!=Ggtt::Idle && g.phase!=Ggtt::Returning) {
            clear(Checking);
            return N150_GATE_BUSY;
        }
        w=sample();
        if (!(w&(Pins|Unknown)) && replace(w,w&~(Held|Confirmed))) {
            if (g.phase==Ggtt::Returning) g.phase=Ggtt::Returned;
#ifdef N150_DESKTOP_SESSION
            // Still under Checking. A clean kernel handback is required
            // even for an acquisition abandoned before CONFIRM. Sharing
            // is irreversible and cannot produce a RAM return receipt.
            if (!(w&(Revoked|Unknown|Shared|MayClone|Revoking)))
                set(state.returnedToken,token);
#endif
            clear(Checking);
            return (w&Revoked) ? N150_GATE_RETURNED_REVOKED : N150_GATE_OK;
        }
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
#ifdef N150_DESKTOP_SESSION
        // Serialize the decision with registering the RAM owner. Testing
        // a separate owner field before a CAS on w alone would allow ABA.
        if (!replace(w,w|Changing)) continue;
        if (get(state.ramPublisher) || get(state.panel)!=id) {
            clear(Changing);
            return N150_GATE_BUSY;
        }
        const bool ok=replace(w|Changing,w|Shared|MayClone);
        if (!ok) clear(Changing);
        return ok ? N150_GATE_OK:N150_GATE_BUSY;
#else
        if (replace(w,w|Shared|MayClone)) return N150_GATE_OK;
#endif
    }
}
#ifdef N150_DESKTOP_SESSION
// A fresh desktop owner qualified BEFORE any clone. No transition back
// to exclusive admission, including after final return or clone failure.
inline int32_t present(uint64_t publisher,uint64_t epoch,uint64_t token,int32_t id)
{
    GgttLock lock(epoch);
    uint64_t w=sample();
    auto& g=state.ggtt;
    if (!lock.live() || validate(w,token,false)!=N150_GATE_OK || !publisher || get(state.ramPublisher)
        || publisher!=state.publisher || id<0 || id!=get(state.panel)
        || w&(Pins|Revoking|Changing|Shared|MayClone) || g.phase!=Ggtt::Claimed
        || g.ownerEpoch!=epoch || g.ownerToken!=token || !get(g.areas[1])
        || !pageMatches(g,true)) return N150_GATE_LOST;
    return replace(w,w|Shared|MayClone) ? N150_GATE_OK:N150_GATE_BUSY;
}
#endif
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
    kN150ScanoutVersion,sizeof(n150_scanout_gate),acquire,confirm,check,enter,leave,finish,share
#ifdef N150_DESKTOP_SESSION
    ,present
#endif
};
#ifndef N150_GATE_DEFINE
static
#endif
n150_ggtt_gate sGgttService __attribute__((unused))={
    4,sizeof(n150_ggtt_gate),
#if !defined(N150_GATE_KERNEL) || defined(N150_GATE_HOST_MARK)
    permitGgtt,
#else
    nullptr,
#endif
    mapGgtt,bindGgtt,allocateGgtt,controlGgtt,attachGgtt,detachGgtt,takeoverGgtt
};
#endif
} // namespace n150_gate
#endif
