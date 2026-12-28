// SPDX-License-Identifier: MIT
// Host fixture, no RCS publication, no synthesized GPU events or pixels.
#include "fixture.inc"
#include "NativeRcsWindow.h"
#include <type_traits>
static_assert(!std::is_convertible_v<GgttOffer,RcsWindowTicket>);
static_assert(!std::is_convertible_v<n150_va_ticket,RcsWindowTicket>);

namespace rcs_window {
constexpr GgttSpan window{126*kLeaseWindow,kLeaseWindow};
constexpr GgttSpan page(unsigned i) { return {window.offset+i*kGpuPage,kGpuPage}; }
constexpr GgttSpan forbidden=page(0);
enum Mode { NormalWindow, Refuse, WrongTicket, StalePlan, Alias, Foreign, Neighbour,
	Guard, NoUnbind, LostEpoch, OccupiedStatus, ShortWrite, LostPost, LostRestore, MidLease, LostFlush };

struct Window {
	RcsWindowTicket issued{};
	RcsDmaPlan plan{};
	Mode fault;
	unsigned target;
	uint64_t current[512]{},initial[512]{};
	unsigned attempts=0,sets=0,clears=0,flush=0,nesting=0;
	bool active=true,canUnbind=true,recoverOnly=false,detachedSeen=false;
	NativeRcsWindow* lease=nullptr;

	void init(Mode mode,unsigned n) {
		fault=mode;
		target=n;
		bool eligible[512]{};
		for (unsigned i=0;i<512;++i) {
			eligible[i]=i==1 || i==214 || i>=495;
			current[i]=initial[i]=eligible[i] ? 0 : (uint64_t(i+16)<<12)|1;
		}
		issued.epoch=71;
		issued.serial=0x456789abcdef;
		assert(planRcsWindow(window,screen,&forbidden,1,current,eligible,issued.layout));
		issued.window=window;
		assert(issued.layout.ring.offset==page(1).offset && issued.layout.hwsp.offset==page(214).offset
			&& issued.layout.context.offset==page(495).offset);
	}
	static Window& get(void* p) { return *static_cast<Window*>(p); }
	bool same(const RcsWindowTicket& t) const {
		return issued.epoch==t.epoch && issued.serial==t.serial && sameSpan(t.window,issued.window)
			&& sameSpan(t.layout.ring,issued.layout.ring) && sameSpan(t.layout.hwsp,issued.layout.hwsp)
			&& sameSpan(t.layout.context,issued.layout.context);
	}
	RcsWindowAuthority authority() {
		return {this,[](void* p,const RcsWindowTicket& t,const RcsDmaPlan& plan,bool recovery) {
			auto& w=get(p);
			return w.active && w.same(t) && (recovery || !w.recoverOnly)
				&& plan.hwsp==w.plan.hwsp && plan.statusDma==w.plan.statusDma
				&& plan.image.cookie==w.plan.image.cookie && f.active && f.slLive;
		},[](void* p,const RcsWindowTicket& t) { return get(p).same(t) && get(p).canUnbind; }};
	}
	unsigned index(uint64_t at) const {
		assert(at>=window.offset && at-window.offset<kLeaseWindow && !(at%kGpuPage));
		return (at-window.offset)/kGpuPage;
	}
	bool write(uint64_t at,uint64_t value) {
		assert(lease && active && canUnbind && f.active && hwspLive && vmLive);
		const auto callback=lease->callbacks();
		assert(!callback.live(callback.cookie,issued.serial) && !callback.revoke(callback.cookie,issued.serial));
		++nesting;
		const unsigned i=index(at);
		assert(i==1 || i==214 || (i>=495 && i<511));
		const uint64_t expected=i==214 ? va|1 : i==1 ? (va+17*4096)|1 : (va+(18+i-495)*4096)|1;
		if (value) {
			assert(!current[i] && !clears && value==expected);
			assert(i!=214 || sets==17);
			if (++attempts==target && fault==ShortWrite) return false;
			++sets;
		} else {
			assert(current[i]==expected && (i==214 || !current[214]));
			++clears;
		}
		current[i]=value;
		f.ptesHeld=sets!=clears;
		if (value && fault==MidLease && sets==target) active=false;
		return !(value ? fault==LostPost && sets==target : fault==LostRestore && clears==target);
	}
	GgttIo table() {
		return {this,[](void* p) {return get(p).active && f.active && hwspLive && vmLive;},
			[](void* p,uint64_t at,uint64_t& v) {
				auto& w=get(p);
				v=w.current[w.index(at)];
				return true;
			},[](void* p,uint64_t at,uint64_t v) {return get(p).write(at,v);},
			[](void* p) {auto& w=get(p); return ++w.flush!=w.target || w.fault!=LostFlush;}};
	}
};

void one(Mode mode,unsigned target)
{
	scenario=Clean;
	boot=Other;
	va=kVaLimit-kLeaseWindow;
	f.init(Normal,FourOnly);
	auto ops=handoff;
	ops.grant=[](void*,uint64_t e,const DmarLayout&,const NativeScanoutInfo&,
		DmaRange& aperture,unsigned& bits,uint16_t& domain) {
		aperture={va,kLeaseWindow}; bits=39; domain=2;
		return e==71 && f.power && f.display;
	};
	NativeIdentityBackend scope(retention);
	NativeTranslatedDma native(scope,ops);
	Window w;
	w.init(mode,target);
	NativeRcsDma dma(native,{&w,held,[](void* p,uint64_t e) {
		auto& w=Window::get(p);
		if (!absent(p,e)) return false;
		if (!w.lease || !w.attempts) return true;
		assert(!w.lease->detached(e+1));
		return w.detachedSeen=w.lease->detached(e);
	}});
	adapter=&dma;
	assert(native.acquire()==DmaLeaseResult::Ready);
	assert(dma.prepare(71,w.plan)==B_OK);
	auto copy=w.plan;
	if (mode==StalePlan) copy.statusDma+=4096;
	auto ticket=w.issued;
	if (mode==WrongTicket) ++ticket.serial;
	if (mode==Alias) ticket.layout.hwsp=ticket.layout.ring;
	NativeRcsWindow ggtt(ticket,w.authority(),w.table(),copy,screen,&forbidden,1);
	w.lease=&ggtt;
	PinnedRcsMemory vm;
	assert(vm.stageBound(w.plan.image,w.plan.policy,3,2,{&f,vertex},{17,33,0,1,0x32543628})==B_OK);
	assert(f.active && hwspLive && vmLive && w.plan.statusDma==va);
	for (unsigned i=0;i<nPages;++i)
		assert(f.leaf(va+4096*i)==((payload+4096*i)|((i==0 || i==15 || i==16 || i>=18)?3u:1u)));
	const RcsContextProfile ctx{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
	const auto cb=ggtt.callbacks();
	if (mode==Refuse) w.active=false;
	if (mode==OccupiedStatus) w.current[214]=w.initial[214]=0x1000;
	const bool ok=vm.stageContext(ctx,ticket.layout.ring,ticket.layout.context,cb,syncPinnedCpuPages);
	assert(!cb.revoke(cb.cookie,ticket.serial+1) && !cb.live(cb.cookie,ticket.serial+1));
	const bool noWrites=mode==Refuse || mode==WrongTicket || mode==StalePlan
		|| mode==Alias || mode==OccupiedStatus;
	if (noWrites) {
		assert(!ok && !w.attempts && !f.ptesHeld);
	} else if (mode==MidLease) {
		assert(!ok && !w.active && w.sets==target && !w.clears);
		assert(vm.clear()==B_BUSY && !dma.cancel() && f.active && hwspLive && vmLive);
		assert(!w.clears && !cb.live(cb.cookie,ticket.serial));
		w.active=w.recoverOnly=true;
	} else if (mode==ShortWrite || mode==LostPost || (mode==LostFlush && target<=2)) {
		assert(!ok && !cb.live(cb.cookie,ticket.serial) && w.attempts);
	} else {
		assert(ok && w.sets==18 && w.flush==2 && cb.live(cb.cookie,ticket.serial));
		assert(w.current[214]==(va|1) && w.current[1]==((va+17*4096)|1));
		assert(w.current[495]==((va+18*4096)|1) && !w.current[511]);
		if (mode==LostEpoch) w.active=false;
		if (mode==NoUnbind) w.canUnbind=false;
		const unsigned change=mode==Foreign ? 214 : mode==Guard ? 511 : 101;
		const bool changedWord=mode==Foreign || mode==Neighbour || mode==Guard;
		if (changedWord) {
			w.current[change]^=0x4000;
			assert(!cb.live(cb.cookie,ticket.serial));
		}
		if (changedWord || mode==LostEpoch || mode==NoUnbind || mode==LostRestore || mode==LostFlush) {
			assert(vm.clear()==B_BUSY && !dma.cancel() && f.active && hwspLive && vmLive);
			if (changedWord || mode==LostEpoch || mode==NoUnbind) assert(!w.clears);
			if (changedWord) w.current[change]^=0x4000;
			w.canUnbind=w.active=true;
			w.recoverOnly=true;
		}
	}
	assert(vm.clear()==B_OK && w.sets==w.clears && w.nesting==w.attempts+w.clears);
	assert(!memcmp(w.initial,w.current,sizeof(w.current)) && w.detachedSeen==!noWrites);
	assert(!cb.revoke(cb.cookie,ticket.serial) && !cb.live(cb.cookie,ticket.serial));
	assert(!hwspLive && !vmLive && !f.active && !f.ptesHeld && !loads && !publications);
	assert(f.commands==10 && f.get<uint64_t>(32)==fw && native.release() && f.released);
}

void planner()
{
	RcsWindowLayout out{};
	uint64_t words[512]{};
	bool eligible[512]{};
	for (unsigned i=0;i<7;++i) eligible[i]=true;
	assert(!planRcsWindow(window,screen,nullptr,0,words,eligible,out));
	for (unsigned i=0;i<512;++i) eligible[i]=i%16!=15;
	assert(!planRcsWindow(window,screen,nullptr,0,words,eligible,out));
	for (unsigned i=0;i<512;++i) eligible[i]=i>=494;
	assert(!planRcsWindow(window,screen,nullptr,0,words,eligible,out)); // guard
	eligible[0]=true;
	assert(!planRcsWindow(window,screen,&forbidden,1,words,eligible,out));
	assert(planRcsWindow(window,screen,nullptr,0,words,eligible,out));
	words[0]=0x1000; // invalid but occupied
	assert(!planRcsWindow(window,screen,nullptr,0,words,eligible,out));
	words[0]=0;
	words[42]=UINT64_MAX;
	assert(!planRcsWindow(window,screen,nullptr,0,words,eligible,out));
	words[42]=0;
	assert(!planRcsWindow(window,window,nullptr,0,words,eligible,out));
	assert(!planRcsWindow({0,kLeaseWindow},screen,nullptr,0,words,eligible,out));
	assert(!planRcsWindow({511*kLeaseWindow,kLeaseWindow},screen,nullptr,0,words,eligible,out));
	assert(!planRcsWindow(page(1),screen,nullptr,0,words,eligible,out));
	assert(!out.ring.bytes && !out.context.bytes && !out.hwsp.bytes);
}
}

int main()
{
	assert(dma_fixture_main()==0);
	using namespace rcs_window;
	planner();
	unsigned total=0;
	for (unsigned m=NormalWindow;m<=LostFlush;++m) {
		const unsigned count=m==LostFlush ? 4 : m>=ShortWrite ? 18 : 1;
		for (unsigned n=1;n<=count;++n) {
			const auto child=fork();
			assert(child>=0);
			if (!child) { one(rcs_window::Mode(m),n); _exit(0); }
			int status=0;
			assert(waitpid(child,&status,0)==child);
			if (!WIFEXITED(status) || WEXITSTATUS(status)) {
				fprintf(stderr,"FAIL RCS window mode=%u index=%u status=%d\n",m,n,status);
				return 1;
			}
			++total;
		}
	}
	printf("PASS RCS GGTT: %u Linux host trials, 18 issued slots including separate HWSP, "
		"54 lost/refused stores, 18 mid-write lease losses, 4 invalidation failures, "
		"512-word return, gpu_submit=0\n",total);
}
