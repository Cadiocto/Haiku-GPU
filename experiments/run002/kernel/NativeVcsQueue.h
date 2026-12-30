// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_QUEUE_H
#define RENKU_RUN002_NATIVE_VCS_QUEUE_H
#include "NativeVcsDesktop.h"
#include "NativeVcsParkLease.h"
#include "NativeVcsGrant.h"
#include "NativeCache.h"

namespace n150_tiles { class NativeTileFile; }

namespace n150_media {

// Exact completion sampled by the queue on both sides of STOP. An empty
// receipt means that no LOAD was ever attempted, never an unknown result.
struct VcsEviction {
	uint64_t serial;
	uint32_t id,cursor,status,error,conceal;
	bool loaded;
	uint32_t series=0;
	uint32_t stamp() const { return series ? uint32_t(serial):id; }
	bool sequential() const { return VcsTag::matches(serial,id,series); }
};

// Only a service-owned, noncopyable chain may move a fully retired VD0
// queue to a new file under the same retained display and DMA epoch.
// A terminal receipt from any other session cannot be imported. The
// previous ring is re-checked before attaching and before every LOAD.
class VcsContinuation {
public:
	VcsContinuation()=default;
	VcsContinuation(const VcsContinuation&)=delete;
	VcsContinuation& operator=(const VcsContinuation&)=delete;
	bool ready(uint64_t e) const { return state==Ready && proof.valid(e) && proof.sequential()
		&& proof.serial==visibleSerial && proof.serial<VcsTag::lastSerial; }
	bool returned(const VcsParkReturn& receipt) {
		if (state!=Stopped || !proof.same(receipt)) return false;
		state=Ready;
		return true;
	}
	uint64_t last() const { return proof.serial; }
	// A forced drain in UNBIND may evict very real work. It must not be
	// mistaken for an acknowledged WAIT with synchronized output.
	bool expects(uint64_t serial) const {
		return state==Active && serial && serial<=VcsTag::lastSerial && serial==visibleSerial+1;
	}
	const VcsEviction* visible(uint64_t serial) {
		if (hcp || !accepts(serial)) return nullptr;
		visibleSerial=serial;
		return &observed;
	}
	// Only the independently authorized HCP owner may acknowledge a
	// synchronized result. AVC and HCP never interpret one another's status.
	const VcsEviction* visibleHcp(void* cookie,uint64_t epoch,uint64_t serial);
private:
	friend class n150_tiles::NativeTileFile;
	const VcsEviction* visibleAvp(void* cookie,uint64_t epoch,uint64_t serial);
	const VcsEviction* visibleCodec(void* cookie,uint64_t epoch,uint64_t serial,bool isAvp);
	bool clean(const VcsEviction& e) const {
		if (avp) return VcsContext::avpModel && hcp && !e.error && !e.conceal;
		return hcp ? !(e.error&VcsContext::cabacMask) && !(e.conceal>>18)
			: !(e.error&VcsContext::errorMask) && !(e.conceal&VcsContext::concealMask);
	}
	bool accepts(uint64_t serial) const {
		return expects(serial) && observed.loaded && observed.serial==serial
			&& observed.sequential() && clean(observed);
	}
	friend class NativeHevcProbe;
	template<bool> friend class NativeTileProbe;
	friend class NativeVcsPlatform;
	friend class NativeVcsPark;
	friend class NativeVcsQueue;
	enum { Cold, Active, Stopped, Ready, Failed } state=Cold;
	NativeVcsBacking* backing=nullptr;
	VcsParkReturn proof{};
	VcsEviction eviction{},observed{};
	bool hcp=false,avp=false;
	uint64_t visibleSerial=0;
	n150_vcs_grant gate{};
	uint64_t iova=0,ticket=0;
};

// Kernel-only. The parent owns a UC page at BAR0+0x1c0000 on 8086:46D4
// revision 0, VCS0 forcewake, GT reset/fault interlocks, MOCS3, the verified
// non-flat CCS XCS profile, and exclusion of every other engine. No warm
// takeover. bind installs just the six granted PTEs, seeds the idle HWSP and
// admits VCS0; unbind restores those bindings after STOP, even on partial
// pre-LOAD failure. Neither callback may run the command. No default lease.
struct VcsPlatformLease {
	void* cookie;
	uint64_t epoch;
	volatile uint32_t* regs;
	uint32_t base;
	bool (*exclusive)(void*,uint64_t);
	bool (*evicted)(void*,uint64_t);
	bool (*bind)(void*,uint64_t,const VcsGlobals&);
	bool (*bound)(void*,uint64_t,const VcsGlobals&);
	bool (*enter)(void*,uint64_t);
	bool (*leave)(void*,uint64_t);
	bool (*stop)(void*,uint64_t);
	bool (*unbind)(void*,uint64_t,const VcsGlobals&,const VcsEviction&);
	int64_t (*clockUs)(void*);
	void (*pauseUs)(void*,unsigned);
	// A wrapped platform still carries the original retained DMA cookie.
	// Dynamic grants are taken only for an actual frame, never at discovery.
	void* domain=nullptr;
	uint32_t (*claim)(void*,uint64_t)=nullptr;
	// Verify the last exact disabled ring before building another private
	// context. A fresh HWSP does not imply zero HEAD, TAIL and START.
	bool (*renew)(void*,uint64_t,uint64_t,uint64_t,VcsParkReturn&)=nullptr;
	// Explicit platform approval for HCP power, WA and register policy.
	// The ordinary desktop AVC lease leaves this disabled.
	bool hcp=false;
	VcsContinuation* continuation=nullptr;
};

// Serialized by NativeVcsEngine. A queue remains resident while attached
// including quarantine. Never retry LOAD or free an uncertain binding.
class NativeVcsQueue {
	using C=VcsContext;
public:
	NativeVcsQueue()=default;
	NativeVcsQueue(const NativeVcsQueue&)=delete;
	NativeVcsQueue& operator=(const NativeVcsQueue&)=delete;
	VcsQueueLease prepare(NativeVcsBacking& b,const VcsPlatformLease& l)
	{
		void* domain=l.domain ? l.domain:l.cookie;
		if (fBacking || !l.epoch || !l.cookie || !l.regs || uintptr_t(l.regs)%4096
			|| (l.renew && (!l.claim || !b.hasPredictionPool()))
			|| (l.hcp && (!l.renew || !b.hasHcpPool()))
			|| (bool(l.base)==bool(l.claim)) || l.base%4096 || !l.exclusive || !l.evicted || !l.bind || !l.bound
			|| !l.enter || !l.leave || !l.stop || !l.unbind || !l.clockUs || !l.pauseUs
			|| !b.domain(domain,l.epoch) || !b.releasable() || !b.held(l.epoch,nullptr)
			|| !l.exclusive(l.cookie,l.epoch) || !l.evicted(l.cookie,l.epoch)) return {};
		fBacking=&b;
		f=l;
		if (auto* c=l.continuation) {
			if (!l.renew || ((l.hcp || c->proof.epoch) && !c->ready(l.epoch))) return {};
			if (c->proof.epoch) {
				f.base=c->proof.start;
				fId=c->proof.id;
				fSeries=c->proof.series;
				fSerial=c->proof.serial;
				fStatus=c->proof.status;
			}
		}
		return {this,l.epoch,held,absent,enqueue,poll,park,domain,
			l.renew ? readyForRoot:nullptr,l.renew && !l.hcp,l.hcp,l.continuation};
	}
	// Only the already evicted turn can cross a BCS interval. Preserve
	// sequence, CSB and prior ring evidence but clear the UC pointer.
	bool remap(const VcsParkReturn& proof,volatile uint32_t* page)
	{
		if (!fBacking || !f.renew || f.hcp || !proof.valid(f.epoch)
			|| proof.serial!=fSerial || proof.id!=fId || proof.series!=fSeries || fStatus!=proof.status
			|| proof.start!=f.base || fLost || fClaimed || fArmed || fPending
			|| fLoaded || fStopped || g.cpu || !fBacking->releasable()
			|| bool(page)==bool(f.regs) || uintptr_t(page)%4096) return false;
		f.regs=page;
		return true;
	}
private:
	static NativeVcsQueue& self(void* p) { return *static_cast<NativeVcsQueue*>(p); }
	static bool held(void* p,uint64_t e)
	{
		auto& q=self(p);
		return e && e==q.f.epoch && !q.fLost && q.f.exclusive(q.f.cookie,e)
			&& (!q.fArmed || q.f.bound(q.f.cookie,e,q.g));
	}
	static bool absent(void* p,uint64_t e)
	{
		auto& q=self(p);
		return e && e==q.f.epoch && !q.fClaimed && q.f.evicted(q.f.cookie,e);
	}
	// Only the acknowledged immediately preceding eviction permits a
	// new tag series. renew() independently checks the disabled ring
	// twice and returns its exact prior receipt before any re-use.
	bool canIssue(uint64_t serial) const
	{
		if (!f.continuation) return !fSeries && fId<VcsTag::limit;
		const auto& c=*f.continuation;
		if (!c.expects(serial) || fSerial+1!=serial) return false;
		if (!fSerial) return !fId && !fSeries && !c.observed.loaded;
		const auto& previous=c.observed;
		return previous.loaded && previous.serial==fSerial && previous.id==fId
			&& previous.series==fSeries && previous.status==fStatus && previous.sequential();
	}
	uint32_t stamp() const { return fSeries ? uint32_t(fSerial):fId; }
	static bool readyForRoot(void* p,uint64_t e,uint64_t root,uint64_t serial)
	{
		auto& q=self(p);
		VcsParkReturn prior{};
		if ((q.f.continuation && (!q.f.continuation->expects(serial)
				|| q.f.continuation->hcp!=q.f.hcp
				|| q.f.continuation->avp!=q.fBacking->avp()
				|| (q.fBacking->avp() && !VcsContext::avpModel)))
			|| !q.f.renew || !held(p,e) || !absent(p,e) || q.fPending || !q.canIssue(serial)
			|| serial<=q.fSerial || !q.fBacking->acceptsRoot(e,root)
			|| !q.f.renew(q.f.cookie,e,root,serial,prior)
			|| !held(p,e) || !absent(p,e) || !q.fBacking->acceptsRoot(e,root)) return false;
		if (q.fSerial ? (!prior.valid(e) || prior.start!=q.f.base || prior.status!=q.fStatus
				|| prior.serial!=q.fSerial || prior.id!=q.fId || prior.series!=q.fSeries)
			:(prior.epoch || prior.start || prior.tail || prior.status || prior.serial || prior.id || prior.series)) return false;
		q.fPrior=prior;
		q.fPending=serial;
		q.fRoot=root;
		return true;
	}
	status_t fail() { fLost=true; return B_BAD_DATA; }
	bool live() { return held(this,f.epoch) && fBacking->held(f.epoch,nullptr); }
	template<class Action> bool pin(Action action)
	{
		if (!live() || !f.enter(f.cookie,f.epoch)) return false;
		const bool ok=live() && action();
		return f.leave(f.cookie,f.epoch) && ok && live();
	}
	bool basic() const
	{
		auto* r=f.regs;
		const uint32_t mode=r[0x29c/4];
		return mode!=UINT32_MAX && (mode&8) && r[0x80/4]==g.hwsp()
			&& !r[0xb0/4] && !r[0xb8/4] && !(r[0xd0/4]&5);
	}
	bool idle(bool complete,bool stopped) const
	{
		auto* r=f.regs;
		const uint32_t mi=r[0x9c/4],status=r[0x234/4];
		constexpr uint32_t busy=(1u<<30)|(1u<<7)|(15u<<1)|(15u<<17);
		if (mi==UINT32_MAX || (mi&0x300u)!=(stopped ? 0x300u:0x200u) || status&busy
			|| ((status&(3u<<14)) && ((!complete && !fPrior.epoch) || (status&(3u<<12)) || !(status&(1u<<15)))))
			return false;
		if (complete) return (status&1) && r[0x38/4]==g.base && r[0x34/4]==C::tail
			&& r[0x30/4]==C::tail && r[0x3c/4]<=1;
		if (fPrior.epoch) return status==fPrior.status && r[0x38/4]==fPrior.start
			&& r[0x34/4]==fPrior.tail && r[0x30/4]==fPrior.tail && !r[0x3c/4];
		return !r[0x38/4] && !r[0x34/4] && !r[0x30/4] && !r[0x3c/4];
	}
	uint32_t low() const { return g.lrca()|0x11d; }
	uint32_t high() const { return 0x20000000|(fId<<5); } // video decode class 1, instance 0
	bool queue(unsigned n) const
	{
		auto* sq=f.regs+0x510/4;
		for (unsigned i=0;i<16;++i)
			if (sq[i]!=(i==0 && n>=3 ? low():i==1 && n>=4 ? high():0)) return false;
		return true;
	}
	bool ready(unsigned n) const
	{
		const auto* s=reinterpret_cast<const volatile uint32_t*>(g.status());
		if (!basic() || !idle(false,false) || !queue(n)
			|| s[0xbc/4] || (f.regs[0x3a0/4]&0xffff) || s[0xc8/4]
			|| s[C::pre/4]!=C::poison || s[C::done/4]!=C::poison
			|| s[C::errors/4]!=C::poison || s[C::conceal/4]!=C::poison) return false;
		for (unsigned i=0;i<24;++i)
			if (s[0x40/4+i]!=UINT32_MAX) return false;
		return !s[0xbc/4];
	}
	static status_t enqueue(void* p,uint64_t e,const VideoTag& t,uint64_t serial,
		uint64_t root,uint32_t va,uint32_t bytes)
	{
		auto& q=self(p);
		if (!held(p,e) || !t.owner || !t.context || !t.sequence || !t.target
			|| serial<=q.fSerial || !q.canIssue(serial) || va!=0x201000
			|| (q.f.renew && (q.fPending!=serial || q.fRoot!=root))
			|| q.f.hcp!=q.fBacking->hcp()
			|| (q.f.hcp ? !q.fBacking->verifyHcp(e,root,serial,bytes):!AvcBatch::validBytes(bytes,false)
				&& (!q.fBacking->predicting() || (!AvcBatch::validBytes(bytes,true)
					&& !AvcBatch::validBytes(bytes,true,true)))))
			return B_NOT_ALLOWED;
		q.fPending=q.fRoot=0;
		q.fJobRoot=root;
		q.fBytes=bytes;
		if (q.fLoaded && q.fStopped && q.release()!=B_OK) return B_BUSY;
		return absent(p,e) ? q.issue(t,serial,root,va):B_BUSY;
	}
	status_t issue(const VideoTag& tag,uint64_t serial,uint64_t root,uint32_t va)
	{
		if (f.claim) {
			f.base=f.claim(f.cookie,f.epoch);
			if (!f.base) return B_BUSY;
			fClaimed=true;
			g={nullptr,0,f.base};
		}
		if (!fBacking->globals(f.epoch,root,f.base,g)
			|| uintptr_t(f.regs)-uintptr_t(g.cpu)<g.pages*4096
			|| !live() || !f.evicted(f.cookie,f.epoch)) return B_NOT_ALLOWED;
		const int64_t start=f.clockUs(f.cookie);
		if (start<=0 || start>INT64_MAX-90000) return B_BAD_DATA;
		fLast=start;
		fSerial=serial;
		fTag=tag;
		fWritten=fConsumed=fSeen=0;
		if (f.continuation) {
			fId=VcsTag::id(serial);
			fSeries=VcsTag::series(serial);
		} else ++fId;
		if (!VcsContext::build(g,root,va,fId,f.hcp,fBacking->avp(),stamp())
			|| !n150_copy::syncPinnedVtdTables(g.cpu,g.pages) || !live()
			|| !f.evicted(f.cookie,f.epoch)) return B_BAD_DATA;
		fClaimed=true; // bind itself can have a partial effect
		if (!f.bind(f.cookie,f.epoch,g)) return B_NOT_ALLOWED;
		fArmed=true;
		const unsigned port[]={0x518,0x51c,0x510,0x514,0x550};
		const uint32_t value[]={0,0,low(),high(),1};
		for (unsigned i=0;i<5;++i) {
			if (!pin([&] {
				if (!n150_copy::syncPinnedVtdTables(g.status(),1) || !advance(start+90000)
					|| !live() || !ready(i)) return false;
				// No callback between final local proof, UC store and posting read.
				if (i==4) {
					if (f.hcp && (!fBacking->verifyHcp(f.epoch,root,serial,fBytes)
						|| !advance(start+90000) || !live() || !ready(i)
						|| !C::hcpImage(g,root,stamp(),fBacking->avp()))) return false;
					fLoaded=true;
				}
				fWritten=i+1;
				f.regs[port[i]/4]=value[i];
				const auto posted=f.regs[0x9c/4];
				return posted!=UINT32_MAX && basic() && queue(i+1);
			})) return fLoaded ? fail():B_NOT_ALLOWED;
		}
		return B_OK;
	}
	bool advance(int64_t deadline)
	{
		const auto now=f.clockUs(f.cookie);
		if (now<fLast || now>deadline) return false;
		fLast=now;
		return true;
	}

	// Idle -> VCS0(tag) -> idle. Exactly two context switches from a
	// cold slot-zero cursor. Retain both events across the STOP transition.
	enum class Sample { Pending, Complete, Invalid };
	Sample events()
	{
		const auto csbReadBarrier=[]() {
#if defined(__x86_64__)
			__asm__ volatile("lfence" ::: "memory");
#else
			__atomic_thread_fence(__ATOMIC_SEQ_CST);
#endif
		};
		const volatile uint64_t* page=g.status();
		const auto* cursor=reinterpret_cast<const volatile uint32_t*>(page)+0xbc/4;
		const unsigned n=*cursor;
		if (n<fSeen || n>2) return Sample::Invalid;
		csbReadBarrier();
		for (unsigned i=0;i<12;++i)
			if (i!=1 && i!=2 && page[0x40/8+i]!=UINT64_MAX) return Sample::Invalid;
		const auto* pair=page+0x40/8+1;
		uint64_t words[2]{};
		for (unsigned i=0;i<n;++i) words[i]=pair[i];
		csbReadBarrier();
		const unsigned after=*cursor;
		if (after<n || after>2) return Sample::Invalid;
		fSeen=after;
		csbReadBarrier();
		for (unsigned i=0;i<n;++i) {
			if (i<fConsumed && words[i]!=fEvents[i]) return Sample::Invalid;
			if (words[i]!=pair[i]) return i<fConsumed ? Sample::Invalid:Sample::Pending;
		}
		if (after!=n) return Sample::Pending;
		const uint64_t expected[]={
			(UINT64_C(0x7ff)<<47)|(uint64_t(fId)<<15)|(1u<<3)|1,
			(uint64_t(fId)<<47)|(UINT64_C(0x7ff)<<15)|(1u<<3)};
		for (unsigned i=fConsumed;i<n;++i) {
			if (uint32_t(words[i])==UINT32_MAX || (words[i]>>32)==UINT32_MAX)
				return Sample::Pending;
			if (words[i]!=expected[i]) return Sample::Invalid;
			fEvents[i]=words[i];
			++fConsumed;
		}
		return fConsumed==2 ? Sample::Complete:Sample::Pending;
	}
	Sample sample()
	{
		Sample result=Sample::Invalid;
		if (!pin([&] {
			if (!n150_copy::syncPinnedVtdTables(g.status(),1) || !live() || !basic() || !queue(4))
				return false;
			result=events();
			if (result!=Sample::Complete) return !fStopped && result==Sample::Pending;
			const auto cursor=f.regs[0x3a0/4]&0xffff;
			if ((cursor!=2 && cursor!=0x2002) || !idle(true,fStopped)) {
				result=Sample::Pending;
				return !fStopped;
			}
			// Read the saved root and immutable status commands only
			// after both CSB events, then once more under STOP.
			if (f.hcp && (!n150_copy::syncPinnedVtdTables(g.cpu,4) || !live()
				|| !C::hcpImage(g,fJobRoot,stamp(),fBacking->avp()))) return false;
			const auto* s=reinterpret_cast<const volatile uint32_t*>(g.status());
			const auto err=s[C::errors/4],mb=s[C::conceal/4];
			const auto before=s[C::pre/4],after=s[C::done/4];
			if (before!=stamp() || after!=stamp() || err==C::poison
				|| mb==C::poison || s[0xc8/4]) return false;
			const auto status=f.regs[0x234/4];
			if (fStopped) return fCursor==cursor && status==fStatus && err==fError && mb==fMbs
				&& before==fBefore && after==fAfter;
			fBefore=before;
			fAfter=after;
			fCursor=cursor;
			fStatus=status;
			fError=err;
			fMbs=mb;
			return true;
		})) return Sample::Invalid;
		return result;
	}
	static status_t poll(void* p,uint64_t e,const VideoTag& t,uint64_t serial,
		uint64_t timeout,VcsRetirement& out)
	{
		auto& q=self(p);
		if (!q.fLoaded || !held(p,e) || !t.equals(q.fTag) || serial!=q.fSerial
			|| timeout>250000000) return B_NOT_ALLOWED;
		out={t,serial,0,false,false,false};
		return q.drain(timeout,out);
	}
	status_t drain(uint64_t ns,VcsRetirement& out)
	{
		if (!advance(INT64_MAX-250001)) return fail();
		const int64_t deadline=fLast+(ns+999)/1000;
		for (unsigned i=0;i<50001;++i) {
			const auto result=sample();
			if (result==Sample::Invalid || !advance(INT64_MAX)) return fail();
			if (result==Sample::Complete) {
				if (ns && fLast>deadline) return B_OK;
				if (!fStopped) {
					if (!f.stop(f.cookie,f.epoch)) return fail();
					fStopped=true;
					if (sample()!=Sample::Complete || !advance(INT64_MAX)) return fail();
					if (ns && fLast>deadline) return B_OK;
				}
				if (f.hcp && fBacking->avp()) {
					// Keep the sampled words distinct across STOP and eviction.
					// The first reports pipe activity and errors, the second
					// inverted unit-done bits. MBZ violations reject either.
					out.avpRoot=fJobRoot;
					out.avpStatus=fError;
					out.avpUnitDone=fMbs;
					if (!fStopped || fConsumed!=2 || fSeen!=2) return fail();
					out.avpEvidence={f.epoch,fSerial,fEvents[0],fEvents[1],fBefore,fAfter,fSeries};
					if (!out.avpEvidence.paired(f.epoch,fSerial)) return fail();
				} else if (f.hcp) {
					out.hcpRoot=fJobRoot;
					out.hcpErrors=fError&C::cabacMask;
					out.hcpConcealed=fMbs>>18;
				} else out.mfxErrors=(fError&C::errorMask)|((fMbs&C::concealMask)<<16);
				out.complete=out.idle=out.statusRead=true;
				return B_OK;
			}
			if (fLast>=deadline) break;
			f.pauseUs(f.cookie,5);
		}
		return B_OK; // pending, no permission to reuse or unpin
	}
	static status_t park(void* p,uint64_t e)
	{
		auto& q=self(p);
		if (!e || e!=q.f.epoch || q.fLost) return B_BUSY;
		if (!q.fClaimed) return absent(p,e) ? B_OK:B_BUSY;
		return q.release();
	}
	status_t release()
	{
		if (fLoaded) {
			VcsRetirement end{};
			if (drain(250000000,end)!=B_OK || !end.complete) return B_BUSY;
			if (!pin([&] {
				if (!basic() || !idle(true,true) || !queue(4) || events()!=Sample::Complete)
					return false;
				for (unsigned n=4;n>2;--n) {
					f.regs[0x510/4+n-3]=0;
					if (!basic() || !idle(true,true) || !queue(n-1)) return false;
				}
				return true;
			})) return fail();
		}
		// Pre-LOAD withdrawal is possible only when the exact partial
		// descriptor and the cold ring survive STOP. Never clear a foreign word.
		if (!fLoaded && fArmed && fWritten>=3) {
			if (!pin([&] { return ready(fWritten); }) || !f.stop(f.cookie,f.epoch)
				|| !pin([&] {
					if (!basic() || !idle(false,true) || !queue(fWritten)) return false;
					for (unsigned n=fWritten;n>2;--n) {
						f.regs[0x510/4+n-3]=0;
						if (!basic() || !idle(false,true) || !queue(n-1)) return false;
					}
					return true;
				})) return fail();
		}
		const auto proof=fLoaded ? VcsEviction{fSerial,fId,fCursor,fStatus,fError,fMbs,true,fSeries}
			:VcsEviction{};
		if (!f.unbind(f.cookie,f.epoch,g,proof) || !f.evicted(f.cookie,f.epoch)) return fail();
		if (f.continuation && proof.loaded) f.continuation->observed=proof;
		fClaimed=fArmed=fLoaded=fStopped=false;
		g={};
		return B_OK;
	}
	NativeVcsBacking* fBacking=nullptr;
	VcsPlatformLease f{};
	VcsGlobals g{};
	VcsParkReturn fPrior{};
	uint64_t fPending=0,fRoot=0,fJobRoot=0;
	unsigned fBytes=0;
	VideoTag fTag{};
	uint64_t fSerial=0,fEvents[2]{};
	int64_t fLast=0;
	unsigned fId=0,fSeries=0,fConsumed=0,fSeen=0,fWritten=0;
	uint32_t fCursor=0,fStatus=0,fError=0,fMbs=0,fBefore=0,fAfter=0;
	bool fClaimed=false,fArmed=false,fLoaded=false,fStopped=false,fLost=false;
};

// The display owner keeps this object beside its resident backing. Attach
// after the sole VT-d seal and detach before beginning display teardown.
class NativeVcsProvider {
public:
	status_t attach(NativeVcsBacking& b,const VcsPlatformLease& platform,VcsHcpLease* hcp=nullptr)
	{
		if (platform.hcp!=bool(hcp)) return B_NOT_ALLOWED;
		auto lease=fQueue.prepare(b,platform);
		if (!lease.cookie) return B_NOT_ALLOWED;
		if (hcp) hcp->queue=lease;
		const auto rc=fDesktop.attach(b,lease,hcp ? &hcp->owner:nullptr);
		if (rc!=B_OK && hcp) hcp->queue={};
		return rc;
	}
#ifdef N150_DESKTOP_SESSION
	bool suspend(const VcsParkReturn& proof)
	{
		return fDesktop.suspend(proof.epoch,proof.serial,true) && fQueue.remap(proof,nullptr);
	}
	bool resume(const VcsParkReturn& proof,volatile uint32_t* page)
	{
		return page && fQueue.remap(proof,page) && fDesktop.suspend(proof.epoch,proof.serial,false);
	}
#endif
	status_t detach() { return fDesktop.detach(); }
private:
	NativeVcsQueue fQueue;
	NativeVcsDesktop fDesktop;
};
}
#endif
