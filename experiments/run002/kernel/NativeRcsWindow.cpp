// SPDX-License-Identifier: MIT
#include "NativeRcsWindow.h"
#include "NativeCache.h"

namespace n150_copy {
namespace {
bool limits(GgttSpan window,GgttSpan screen,const GgttSpan* denied,size_t n)
{
	// Same aperture guards as the cold owner. A dedicated issuer must
	// independently narrow this to its BAR2 and GOP inventory.
	if (!ggttSpan(window) || window.bytes!=kLeaseWindow || window.offset%kLeaseWindow
		|| window.offset<8*kLeaseWindow || window.offset>=511*kLeaseWindow
		|| !ggttSpan(screen) || overlaps(window,screen) || (!denied && n) || n>64) return false;
	for (size_t i=0;i<n;++i) if (!ggttSpan(denied[i])) return false;
	return true;
}

bool permitted(GgttSpan window,GgttSpan span,unsigned pages,const GgttSpan* denied,size_t n)
{
	if (!ggttSpan(span) || span.offset%kGpuPage || span.bytes!=pages*kGpuPage
		|| span.offset<window.offset
		|| span.offset+span.bytes>window.offset+kLeaseWindow-kGpuPage) return false;
	for (size_t i=0;i<n;++i) if (overlaps(span,denied[i])) return false;
	return true;
}
}

bool planRcsWindow(GgttSpan window,GgttSpan screen,const GgttSpan* denied,size_t n,
	const uint64_t (&snapshot)[512],const bool (&eligible)[512],RcsWindowLayout& out)
{
	out={};
	if (!limits(window,screen,denied,n)) return false;
	for (auto word:snapshot) if (word==UINT64_MAX) return false;
	GgttSpan chosen[3]{};
	for (unsigned j=0;j<3;++j) {
		const unsigned length=j ? 1:kRcsContextPages;
		for (unsigned i=0;i+length<=511;++i) {
			const GgttSpan span{window.offset+i*kGpuPage,length*kGpuPage};
			if (!permitted(window,span,length,denied,n)) continue;
			bool ok=true;
			for (unsigned k=0;k<j;++k) ok&=!overlaps(span,chosen[k]);
			for (unsigned k=0;k<length;++k) ok&=eligible[i+k] && !snapshot[i+k];
			if (ok) { chosen[j]=span; break; }
		}
		if (!chosen[j].bytes) return false;
	}
	out={chosen[1],chosen[2],chosen[0]};
	return true;
}

NativeRcsWindow::NativeRcsWindow(RcsWindowTicket ticket,RcsWindowAuthority authority,
	GgttIo io,const RcsDmaPlan& dma,GgttSpan screen,const GgttSpan* denied,size_t n)
	: fTicket(ticket),fAuthority(authority),fIo(io),fDma(dma),
	fPrimary({this,
		[](void* p){return static_cast<NativeRcsWindow*>(p)->owned();},
		[](void* p,uint64_t at,uint64_t& v){return static_cast<NativeRcsWindow*>(p)->read(at,v);},
		[](void* p,uint64_t at,uint64_t v){return static_cast<NativeRcsWindow*>(p)->store(at,v);},
		[](void* p){return static_cast<NativeRcsWindow*>(p)->invalidate();}},
		ticket.window,screen,denied,n)
{
	const auto& x=ticket.layout;
	fValid=ticket.epoch && ticket.serial && authority.cookie && authority.owns && authority.unbound
		&& io.held && io.read && io.write && io.invalidate && dma.image.stillUsable
		&& dma.hwsp && !(uintptr_t(dma.hwsp)%kGpuPage) && validDmaPage(dma.statusDma)
		&& limits(ticket.window,screen,denied,n)
		&& permitted(ticket.window,x.context,kRcsContextPages,denied,n)
		&& permitted(ticket.window,x.ring,1,denied,n) && permitted(ticket.window,x.hwsp,1,denied,n)
		&& !overlaps(x.ring,x.context) && !overlaps(x.hwsp,x.context) && !overlaps(x.ring,x.hwsp);
}

RcsGgttLease NativeRcsWindow::callbacks()
{
	return {this,[](void* p,GgttSpan ring,GgttSpan ctx,
		const DmaPage (&pages)[kRcsGlobalPages],uint64_t& serial) {
			return static_cast<NativeRcsWindow*>(p)->install(ring,ctx,pages,serial);
		},[](void* p,uint64_t s){return static_cast<NativeRcsWindow*>(p)->live(s);},
		[](void* p,uint64_t s){return static_cast<NativeRcsWindow*>(p)->restore(s);}};
}

bool NativeRcsWindow::owned() const
{
	return fValid && fAuthority.owns(fAuthority.cookie,fTicket,fDma,fRecovery) && fIo.held(fIo.cookie);
}

bool NativeRcsWindow::quiet() const
{
	return owned() && fAuthority.unbound(fAuthority.cookie,fTicket) && owned();
}

unsigned NativeRcsWindow::slot(uint64_t at) const
{
	const auto& x=fTicket.layout;
	if (at==x.hwsp.offset) return kStatus;
	if (at==x.ring.offset) return 0;
	if (at>=x.context.offset && at-x.context.offset<x.context.bytes && !(at%kGpuPage))
		return 1+(at-x.context.offset)/kGpuPage;
	return kPages;
}

bool NativeRcsWindow::read(uint64_t at,uint64_t& v) const
{
	return at>=fTicket.window.offset && at-fTicket.window.offset<kLeaseWindow
		&& !(at%kGpuPage) && owned() && fIo.read(fIo.cookie,at,v) && v!=UINT64_MAX && owned();
}

bool NativeRcsWindow::store(uint64_t at,uint64_t v)
{
	const unsigned i=slot(at);
	uint64_t current=0;
	if (i>=kPages || (fRecovery ? v || !fAttempted[i] : v!=fEntries[i] || fAttempted[i])
		|| !quiet() || !read(at,current) || current!=(fRecovery ? fEntries[i] : 0)
		|| !quiet()) return false;
	if (fRecovery) fClearing[i]=true;
	else fAttempted[i]=true; // even a failed store may have reached the table
	if (!fIo.write(fIo.cookie,at,v) || !read(at,current) || current!=v || !quiet()) return false;
	if (!fRecovery) fPosted[i]=true;
	return true;
}

bool NativeRcsWindow::invalidate() const
{
	return quiet() && fIo.invalidate(fIo.cookie) && quiet();
}

// In recovery tolerate either original or staged after an unacknowledged
// store. Refuse foreign words, including changes to neighbours and guard.
bool NativeRcsWindow::compare(bool original) const
{
	for (unsigned j=0;j<512;++j) {
		const auto at=fTicket.window.offset+j*kGpuPage;
		uint64_t word=0;
		if (!read(at,word)) return false;
		const unsigned i=slot(at);
		if (original || i==kPages || !fAttempted[i]) {
			if (word!=fOriginal[j]) return false;
		} else if (word!=fEntries[i] && (word || (fPosted[i] && !fClearing[i]))) return false;
	}
	return true;
}

bool NativeRcsWindow::install(GgttSpan ring,GgttSpan ctx,
	const DmaPage (&pages)[kRcsGlobalPages],uint64_t& serial)
{
	serial=0;
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fStarted || !fValid || !sameSpan(ring,fTicket.layout.ring)
		|| !sameSpan(ctx,fTicket.layout.context) || !quiet()
		|| !fDma.image.stillUsable(fDma.image.cookie)) return false;
	for (unsigned i=0;i<kRcsGlobalPages;++i) {
		if (!validDmaPage(pages[i].dma) || pages[i].dma==fDma.statusDma
			|| !pages[i].cpu || uintptr_t(pages[i].cpu)%kGpuPage || pages[i].cpu==fDma.hwsp)
			return false;
		for (unsigned j=0;j<i;++j)
			if (pages[i].cpu==pages[j].cpu || pages[i].dma==pages[j].dma) return false;
		fEntries[i]=pages[i].dma|1;
	}
	fEntries[kStatus]=fDma.statusDma|1;
	for (unsigned j=0;j<512;++j) {
		const uint64_t at=fTicket.window.offset+j*kGpuPage;
		if (!read(at,fOriginal[j]) || (slot(at)<kPages && fOriginal[j])) return false;
	}
	if (!compare(true) || !quiet()) return false;
	const auto primary=fPrimary.callbacks();
	const bool ok=primary.install(primary.cookie,ring,ctx,pages,fPrimaryGeneration);
	if (!fPrimaryGeneration) return false;
	// PinnedRcsMemory owns recovery from the first primary write onwards.
	fStarted=true;
	serial=fTicket.serial;
	if (!ok || !compare(false) || !store(fTicket.layout.hwsp.offset,fEntries[kStatus])
		|| !invalidate() || !fDma.image.stillUsable(fDma.image.cookie)
		|| !compare(false) || !quiet()) return false;
	fComplete=true;
	return true;
}

bool NativeRcsWindow::live(uint64_t serial)
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || !fComplete || serial!=fTicket.serial) return false;
	const auto primary=fPrimary.callbacks();
	if (fDma.image.stillUsable(fDma.image.cookie) && primary.live(primary.cookie,fPrimaryGeneration)
		&& compare(false)) return true;
	fComplete=false;
	return false;
}

bool NativeRcsWindow::restore(uint64_t serial)
{
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || !fStarted || fDone || serial!=fTicket.serial) return false;
	fComplete=false;
	fRecovery=true;
	if (!quiet() || !compare(false)) return false;
	if (fAttempted[kStatus]) {
		const auto at=fTicket.layout.hwsp.offset;
		uint64_t word=0;
		if (!read(at,word) || (word && (word!=fEntries[kStatus] || !store(at,0)))
			|| !invalidate() || !read(at,word) || word) return false;
		fAttempted[kStatus]=false;
	}
	if (fPrimaryGeneration) {
		const auto primary=fPrimary.callbacks();
		if (!primary.revoke(primary.cookie,fPrimaryGeneration)) return false;
		fPrimaryGeneration=0;
	}
	if (!compare(true) || !quiet()) return false;
	fDone=true;
	return true;
}

bool NativeRcsWindow::detached(uint64_t epoch)
{
	rcs_detail::Transaction lock(fBusy);
	return lock.acquired && epoch==fTicket.epoch && fDone && quiet() && compare(true);
}

#ifndef N150_DESKTOP_RCS
bool NativeRcsLaunch::exclusive(uint64_t e) const
{
	return e==fWindow.fTicket.epoch && fEngine.exclusive(fEngine.cookie,e);
}

bool NativeRcsLaunch::bind(uint64_t e,GgttSpan status)
{
	const auto& t=fWindow.fTicket;
	return exclusive(e) && sameSpan(status,t.layout.hwsp) && fWindow.live(t.serial)
		&& fWindow.quiet() && fDma.refreshStatus(e) && exclusive(e)
		&& fEngine.bind(fEngine.cookie,e,status) && exclusive(e)
		&& fWindow.live(t.serial) && fDma.refreshStatus(e);
}

RcsExeclist::Result NativeRcsLaunch::submit(RcsExeclist& queue,const RcsContextProfile& profile,
	unsigned pat,RcsVertexSource source,RcsBoTicket bo,unsigned variant,int64_t deadline)
{
	using Result=RcsExeclist::Result;
	rcs_detail::Transaction lock(fBusy);
	if (!lock.acquired || fClaimed) return Result::Busy;
	const auto& e=fEngine;
	const auto& t=fWindow.fTicket;
	const auto& p=fWindow.fDma;
	const auto& a=fWindow.fAuthority;
	if (!e.cookie || !e.regs || !e.exclusive || !e.enter || !e.leave || !e.clock
		|| !e.park || !e.bind || !e.unbind || !fWindow.fValid || !exclusive(t.epoch)
		|| !fDma.prepared(t.epoch,p) || !a.owns(a.cookie,t,p,false)
		|| !a.unbound(a.cookie,t) || !exclusive(t.epoch)) return Result::Rejected;

	const RcsResources resources{p.image,p.policy,pat,profile,t.layout.ring,t.layout.context,
		fWindow.callbacks(),syncPinnedCpuPages};
	const RcsKernelBinding binding{this,e.regs,p.hwsp,t.layout.hwsp,p.statusDma,
		[](void* p)->uint64_t {
			auto& l=self(p);
			const auto& w=l.fWindow;
			const auto& t=w.fTicket;
			const auto& a=w.fAuthority;
			if (!l.exclusive(t.epoch) || !l.fDma.prepared(t.epoch,w.fDma)
				|| !a.owns(a.cookie,t,w.fDma,false) || !a.unbound(a.cookie,t)
				|| !l.exclusive(t.epoch)) return 0;
			l.fClaimed=true;
			return t.epoch;
		},
		[](void* p,uint64_t e) { return self(p).exclusive(e); },
		[](void* p,uint64_t e) { const auto& a=self(p).fEngine; return a.enter(a.cookie,e); },
		[](void* p,uint64_t e) { const auto& a=self(p).fEngine; return a.leave(a.cookie,e); },
		[](void* p,uint64_t e) { return self(p).fDma.refreshStatus(e); },
		[](void* p,uint64_t e) { const auto& a=self(p).fEngine; return a.park(a.cookie,e); },
		[](void* p,uint64_t e) {
			auto& l=self(p);
			const auto& a=l.fWindow.fAuthority;
			return l.exclusive(e) && l.fEngine.unbind(l.fEngine.cookie,e)
				&& a.unbound(a.cookie,l.fWindow.fTicket) && l.exclusive(e);
		},
		[](void* p,uint64_t e) {
			// A bad vertex capture rejects before stageBound can claim
			// the DMA backing. Cancel that remaining HWSP hold as well.
			auto& l=self(p);
			return l.exclusive(e) && l.fDma.cancel() && l.exclusive(e);
		},
		[](void* p) { const auto& a=self(p).fEngine; return a.clock(a.cookie); },
		[](void* p,uint64_t e,GgttSpan status) { return self(p).bind(e,status); }};
	return queue.submit(binding,resources,source,bo,variant,deadline);
}
#endif
}
