
#if defined(N150_DESKTOP_SESSION) && !defined(_BOOT_MODE)
// SPDX-License-Identifier: MIT
// Kernel-only. The display owner is the sole caller. It must authenticate
// the application before giving it the RAM staging clone, and quiesce the
// application while requesting publication. Never clone the snapshot.
namespace n150_gate {
namespace ram_display {
constexpr unsigned kBytes=4800*1920, kPages=kBytes/4096;
constexpr uint32_t kProtection=B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA;
struct Storage {
    int32_t id;
    uint8_t* address;
};
struct Session {
    n150_cpu_binding owner;
    uint64_t panelSerial, liveToken, liveEpoch;
    Storage source, snapshot;
    PassiveCursor first;
    ReturnedCursor returned;
    bool active, paused, retained;
    uint64_t page[2*kPages];
};
static Session session={};
static uint32_t busy=0;

class Guard {
    bool live;
public:
    Guard():live(!gKernelStartup && are_interrupts_enabled() && enabled()
        && !__atomic_exchange_n(&busy,1u,__ATOMIC_ACQUIRE)) {}
    ~Guard() { if (live) __atomic_store_n(&busy,0u,__ATOMIC_RELEASE); }
    bool held() const { return live; }
};

static bool bound(const n150_cpu_binding& q)
{
    const auto& b=session.owner;
    return session.active && !session.retained && b.publisher==q.publisher
        && b.team==q.team && b.panel==q.panel && b.generation==q.generation
        && get(state.ramPublisher)==q.publisher && get(state.panel)==q.panel
        && get(state.panelSerial)==session.panelSerial;
}

static bool storage(const Storage& s, bool staging)
{
    area_info info{};
    return s.id>=0 && get_area_info(s.id,&info)==B_OK && info.area==s.id
        && info.team==B_SYSTEM_TEAM && info.lock==B_FULL_LOCK
        && info.address==s.address && info.size==kBytes
        && (info.protection&~uint32_t(staging ? B_SHARED_AREA:0))==kProtection;
}

// Check all pages once, while both fresh anonymous allocations are wired
// and private. No page addresses supplied by the client. A page may occur
// exactly once across the two areas. Record it for later gate confirmation.
static bool allocate(Storage& s, unsigned offset)
{
    void* cpu=nullptr;
    s.id=create_area(offset ? "N150 CPU snapshot":"N150 CPU staging",
        &cpu,B_ANY_KERNEL_ADDRESS,kBytes,B_FULL_LOCK,kProtection);
    if (s.id<0) return false;
    s.address=static_cast<uint8_t*>(cpu);
    const auto start=reinterpret_cast<uintptr_t>(cpu);
    if (!cpu || (start&4095) || start>UINTPTR_MAX-kBytes || IS_USER_ADDRESS(start)
        || IS_USER_ADDRESS(start+kBytes-1) || !storage(s,false)) return false;
    for (unsigned i=0;i<kPages;++i) {
        physical_entry entry{};
        if (get_memory_map(s.address+4096*i,4096,&entry,1)!=B_OK
            || !entry.address || (entry.address&4095) || entry.size!=4096
            || entry.address>=kHostLimit || !observePhysical(entry.address,4096)
            || get(state.overflow)) return false;
        for (unsigned j=0;j<offset+i;++j)
            if (session.page[j]==entry.address) return false;
        session.page[offset+i]=entry.address;
    }
    return true;
}

static bool release()
{
    bool ok=true;
    for (unsigned i=0;i<2;++i) {
        auto& a=i ? session.source:session.snapshot;
        if (a.id>=0 && delete_area(a.id)!=B_OK) ok=false;
        else a={-1,nullptr};
    }
    __builtin_memset(session.page,0,sizeof(session.page));
    if (!ok) session.retained=true;
    return ok;
}

static int32_t openRam(const n150_cpu_binding& b,int32_t* area)
{
    Guard g;
    if (!g.held() || session.active || session.retained) return B_BUSY;
    if (!area || b.panel<0 || b.team<=0 || b.team==B_SYSTEM_TEAM
        || b.team!=team_get_current_team_id() || !b.publisher
        || b.generation<=session.owner.generation || !get(state.panelSerial)
        || b.panel!=get(state.panel) || sample()!=0) return B_NOT_ALLOWED;
    const auto serial=get(state.panelSerial);
    session.source=session.snapshot={-1,nullptr};
    if (!allocate(session.source,0) || !allocate(session.snapshot,kPages)) {
        release();
        return B_NOT_ALLOWED;
    }
    const auto a=reinterpret_cast<uintptr_t>(session.source.address);
    const auto v=reinterpret_cast<uintptr_t>(session.snapshot.address);
    if ((a<v+kBytes && v<a+kBytes) || session.source.id==session.snapshot.id
        || !replace(0,Changing)) {
        release();
        return B_BUSY;
    }
    if (serial!=get(state.panelSerial) || get(state.panel)!=b.panel || get(state.ramPublisher)) {
        clear(Changing);
        release();
        return B_NOT_ALLOWED;
    }
    session.first={b.publisher,b.generation,0,b.panel};
    session.returned={};
    session.owner=b;
    session.panelSerial=serial;
    session.liveToken=session.liveEpoch=0;
    session.paused=false;
    session.active=true;
    set(state.ramPanel,serial);
    set(state.ramPaused,false);
    set(state.ramPublisher,b.publisher);
    *area=session.source.id;
    clear(Changing);
    return B_OK;
}

// Same screen and GGTT constraints as the desktop present grant, with
// no Shared or MayClone bits. Checking excludes FINISH and GGTT changes.
// Changing excludes both kinds of pin for the entire WC store.
// No sleeping, allocation or calls into another driver under either bit.
class LiveCopy {
    GgttLock lock;
    uint64_t word;
public:
    LiveCopy(const n150_cpu_binding& b,uint64_t token,uint64_t epoch)
        :lock(epoch),word(0)
    {
        const auto w=sample();
        auto& table=state.ggtt;
        if (!lock.live() || !token || token>UINT32_MAX
            || w!=(token*Generation|Held|Confirmed|Checking)
            || !bound(b) || !session.paused || !get(state.ramPaused)
            || !session.first.completed || session.returned.token
            || state.publisher!=b.publisher || state.holderSerial!=session.panelSerial
            || table.phase!=Ggtt::Claimed || table.ownerToken!=token
            || table.ownerEpoch!=epoch || !get(table.areas[1])
            || !replace(w,w|Changing)) return;
        // Check the neighbours after excluding all new work, including
        // recovery. The seven selected PTEs are owned by the renderer.
        if (!pageMatches(table,true) || sample()!=(w|Changing)) {
            clear(Changing);
            return;
        }
        word=w|Changing;
    }
    uint64_t held() const { return word; }
    ~LiveCopy()
    {
        if (word) {
            asm volatile("sfence" ::: "memory");
            clear(Changing);
        }
    }
};

static int32_t activateRam(const n150_cpu_binding& b,uint64_t token,uint64_t epoch)
{
    Guard g;
    if (!g.held()) return B_BUSY;
    if (session.liveToken || b.team!=team_get_current_team_id()) return B_NOT_ALLOWED;
    LiveCopy lock(b,token,epoch);
    if (!lock.held()) return B_NOT_ALLOWED;
    session.liveToken=token;
    session.liveEpoch=epoch;
    return B_OK;
}

static int32_t publishRam(const n150_cpu_update& request)
{
    Guard g;
    if (!g.held()) return B_BUSY;
    const auto q=request;
    if (!bound(q.binding) || q.binding.team!=team_get_current_team_id()
        || (session.paused && !session.liveToken) || !q.sequence || !q.count || q.count>4
        || !storage(session.source,true) || !storage(session.snapshot,false))
        return B_NOT_ALLOWED;
    const auto& cursor=session.returned.token ? session.returned.cursor:session.first;
    if (q.sequence!=cursor.completed+1 || (!cursor.completed && (q.count!=1
        || q.rect[0].width!=1200 || q.rect[0].height!=1920))) return B_NOT_ALLOWED;
    PassiveFrame frame{q.binding.publisher,q.binding.generation,q.sequence,q.count,{}};
    for (unsigned i=0;i<q.count;++i) {
        const auto r=q.rect[i];
        if (!r.width || !r.height || r.x>=1200 || r.y>=1920
            || r.width>1200-r.x || r.height>1920-r.y) return B_BAD_VALUE;
        frame.rect[i]={r.x,r.y,r.width,r.height};
    }
    // Complete every copy before the first console store. Neither mutable
    // request data nor the RAM clone is consulted during presentation.
    for (unsigned i=0;i<frame.count;++i) {
        const auto r=frame.rect[i];
        for (unsigned y=r.y;y<r.y+r.height;++y) {
            const unsigned pos=y*4800+r.x*4;
            __builtin_memcpy(session.snapshot.address+pos,session.source.address+pos,4*r.width);
        }
    }
    if (session.liveToken) {
        LiveCopy lock(q.binding,session.liveToken,session.liveEpoch);
        if (!lock.held()) return B_BUSY;
        return storeSnapshot(session.first,frame,session.snapshot.address,kBytes,lock.held());
    }
    return session.returned.token
        ? session.returned.publish(frame,session.snapshot.address,kBytes)
        : publishPassiveFrame(session.first,frame,session.snapshot.address,kBytes);
}

static int32_t pauseRam(const n150_cpu_binding& b)
{
    // Never block a console writer while waiting for an application.
    // The owner stops its producer before requesting this drain. BUSY
    // means the in-flight frame must complete before retrying.
    Guard g;
    if (!g.held()) return B_BUSY;
    if (!bound(b) || session.paused || session.returned.token || !session.first.completed
        || !replace(0,Changing)) return B_NOT_ALLOWED;
    session.paused=true;
    set(state.ramPaused,true);
    clear(Changing);
    return B_OK;
}

static int32_t resumeRam(const n150_cpu_binding& b,uint64_t generation,uint64_t token,uint64_t epoch)
{
    Guard g;
    if (!g.held()) return B_BUSY;
    if (!bound(b) || !session.paused || !get(state.ramPaused)
        || generation<=b.generation || token>UINT32_MAX || bool(token)!=bool(epoch))
        return B_NOT_ALLOWED;
    if (session.liveToken && (session.liveToken!=token || session.liveEpoch!=epoch))
        return B_NOT_ALLOWED;
    if (token) {
        if (!session.returned.arm(session.first,generation,token,epoch)) return B_NOT_ALLOWED;
    } else {
        // Start failed before TAKE. A generation with no GPU token is
        // permitted only on a still untouched display.
        if (!replace(0,Changing)) return B_BUSY;
        session.first={b.publisher,generation,0,b.panel};
        set(state.ramPaused,false);
        clear(Changing);
    }
    session.liveToken=session.liveEpoch=0;
    session.owner.generation=generation;
    session.paused=false;
    return B_OK;
}

static int32_t closeRam(const n150_cpu_binding& b)
{
    Guard g;
    if (!g.held()) return B_BUSY;
    if (!bound(b)) return B_NOT_ALLOWED;
    if (sample()&(Closed|Checking|Changing|Shared|Unknown)) return B_BUSY;
    // Do not reopen admission on failure. No pointer to a failed area
    // is reused. The caller has stopped and withdrawn its staging clone.
    if (!replace(session.returned.token*Generation,
            session.returned.token*Generation|Changing)) return B_BUSY;
    set(state.ramPaused,false);
    if (!release()) {
        clear(Changing);
        return B_BUSY;
    }
    session.active=false;
    set(state.ramPublisher,uint64_t(0));
    clear(Changing);
    return B_OK;
}
} // namespace ram_display

static n150_cpu_display& cpuService()
{
    using namespace ram_display;
    static n150_cpu_display table={2,sizeof(n150_cpu_display),openRam,publishRam,
        pauseRam,resumeRam,closeRam,activateRam};
    return table;
}
} // namespace n150_gate
#endif
