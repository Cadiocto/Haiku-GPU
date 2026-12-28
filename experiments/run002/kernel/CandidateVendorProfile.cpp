// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <kernel.h>
#include <lock.h>
#include "CandidateBootProfile.h"
#include "GgttGate.h"
#include "CandidatePlatformContract.h"
#include "CandidateContractGate.h"

using namespace n150_copy;
namespace {
mutex sLock;
n150_platform_contract_info* sContract=nullptr;
Qualified46d4 sProfile{};
uint64_t sEpoch=0;
bool sRevoked=false;
// Only dropFirmware after MMIO close and VT-d cleanup may return a claim.
struct WindowOwner {
	GgttSpan active{},current{};
	uint32_t ggc=0,next=0;
	GgttOffer grant{};
	n150_va_ticket ticket{};
	const n150_ggtt_gate* issuer=nullptr;
	GgttPlan plan{};
	bool claimed=false;
};
WindowOwner sWindows{};

bool own(uint64_t e)
{
	return e && e==sEpoch && sContract && !sRevoked && !gKernelShutdown;
}
bool holdFirmware(void*,uint64_t e,const DmarLayout& d,const NativeScanoutInfo& scan)
{
	mutex_lock(&sLock);
	const bool ok=e && !sEpoch && !sRevoked && !gKernelShutdown && sContract
		&& actual46d4(sProfile,d,scan) && sContract->retain(e,&sProfile)==B_OK;
	if (ok) {
		sEpoch=e;
		sWindows.active=scan.active;
		sWindows.ggc=scan.ggc;
	}
	mutex_unlock(&sLock);
	return ok;
}
bool stillHeld(void*,uint64_t e)
{
	mutex_lock(&sLock);
	const bool ok=own(e) && sContract->check(e);
	if (sEpoch && e==sEpoch && !ok) sRevoked=true;
	mutex_unlock(&sLock);
	return ok;
}
bool ticketControl(n150_va_op op)
{
	const auto* g=sWindows.issuer;
	return g && g==ggttGate() && g->control && g->control(&sWindows.ticket,op);
}
bool dropFirmware(void*,uint64_t e)
{
	mutex_lock(&sLock);
	// A refused or revoked contract is never silently released/reused.
	const bool ok=own(e) && sContract->check(e)
		&& (!sWindows.ticket.serial || ticketControl(N150_VA_RETURN))
		&& sContract->release(e)==B_OK;
	if (ok) { sEpoch=0; sWindows=WindowOwner{}; }
	else if (e && e==sEpoch) sRevoked=true;
	mutex_unlock(&sLock);
	return ok;
}
bool power(void* c,uint64_t e,DmaRange regs)
{
	return sameRange(regs,sProfile.bar0) && stillHeld(c,e);
}
// One OS-issued exact placement. No driver-chosen VA or legacy fallback.
bool offerWindows(uint64_t e,uint64_t bar,uint32_t ggc,GgttSpan ceiling,
	GgttSpan active,GgttOffer& out)
{
	mutex_lock(&sLock);
	auto& o=sWindows.grant;
	const unsigned ggms=(ggc>>6)&3;
	const auto issue=[&] {
		if (!own(e) || o.epoch || !sContract->check(e) || bar!=sProfile.bar0.start
			|| ggc!=sWindows.ggc || !ggms || ggc>=0xffff
			|| !sameSpan(ceiling,sProfile.ggttAllowed) || ceiling.bytes!=kLeaseWindow
			|| ceiling.offset%kLeaseWindow || ceiling.offset>=(UINT64_C(1)<<30)
			|| !sameSpan(active,sWindows.active) || !ggttSpan(active)) return false;
		o.epoch=e;
		const auto* gate=ggttGate();
		if (!gate || !gate->allocate || !gate->control || !gate->attach || !gate->detach) return false;
		sWindows.issuer=gate;
		auto& t=sWindows.ticket;
		o.until=out.until;
		const bool ok=gate->allocate(e,o.until,&t);
		static const char* const names[]={"none","no_owner","reserved","unavailable",
			"unstable","no_context","no_aux","budget","lost","issued"};
		o.allocation=t.status<=N150_VA_ISSUED ? names[t.status]:"lost";
		o.inventory=t.inventory;
		o.eligible=t.eligible;
        o.scan=t.scan;
        for (unsigned i=0;i<7;++i) o.original[i]=t.original[i];
		o.serial=t.serial;
		o.remainingUs=t.remainingUs;
		out=o;
		if (!ok || t.status!=N150_VA_ISSUED || !t.serial || t.epoch!=e) return false;
		o.count=1;
		o.index[0]=t.index;
		for (unsigned i=0;i<7;++i) o.slots[i]=t.slots[i];
		out=o;
		if (!validOffer(o,e,ceiling,active)
			|| (o.index[0]+1u)*4096u>(1u<<(20+ggms)) || !sContract->check(e)) return false;
		return true;
	}();
	mutex_unlock(&sLock);
	return issue;
}
int32_t mapWindow(uint64_t e,GgttSpan w,uint64_t pa,void** cpu)
{
	mutex_lock(&sLock);
	auto& s=sWindows;
	int32_t r=B_NOT_ALLOWED;
	if (cpu && own(e) && s.grant.epoch==e && s.next<s.grant.count && !s.claimed
		&& w.bytes==kLeaseWindow && w.offset==s.grant.index[s.next]*kLeaseWindow
		&& pa==sProfile.bar0.start+kGen12GttOffset+w.offset/512 && sContract->check(e)
		&& s.issuer && s.issuer==ggttGate()) {
		++s.next;
		s.current={};
		r=s.issuer->attach(&s.ticket,cpu);
		if (r>=0 && *cpu) s.current=w;
	}
	mutex_unlock(&sLock);
	return r;
}
bool claimWindow(uint64_t e,GgttSpan w,GgttSpan active,const GgttPlan& plan)
{
	mutex_lock(&sLock);
	auto& s=sWindows;
	const auto commit=[&] {
		if (!own(e) || s.claimed || s.grant.epoch!=e || !s.next
			|| !sameSpan(w,s.current) || w.bytes!=kLeaseWindow
			|| !sameSpan(active,s.active) || overlaps(w,active) || !sContract->check(e))
			return false;
		const GgttSpan uses[]={plan.context,plan.hwsp,plan.ring,plan.evidence};
		for (unsigned i=0;i<4;++i) {
			const auto x=uses[i];
			if (!ggttSpan(x) || x.bytes!=(i ? 1:4)*kGpuPage || x.offset%kGpuPage
				|| x.offset<w.offset || x.offset+x.bytes>w.offset+w.bytes-kGpuPage) return false;
			for (unsigned j=0;j<i;++j) if (overlaps(x,uses[j])) return false;
		}
		for (unsigned i=0;i<7;++i) {
			const auto at=i==0 ? plan.ring.offset:i==1 ? plan.hwsp.offset:i==2
				? plan.evidence.offset:plan.context.offset+(i-3)*kGpuPage;
			if (at!=w.offset+s.ticket.slots[i]*kGpuPage) return false;
		}
		if (!ticketControl(N150_VA_CLAIM)) return false;
		s.plan=plan;
		s.claimed=true;
		return true;
	}();
	mutex_unlock(&sLock);
	return commit;
}
bool holdsWindow(uint64_t e,GgttSpan w,const GgttPlan& plan)
{
	mutex_lock(&sLock);
	const bool ok=own(e) && sWindows.grant.epoch==e && sWindows.claimed
		&& sameSpan(w,sWindows.current) && sameGgttPlan(plan,sWindows.plan)
		&& ticketControl(N150_VA_HOLDS);
	mutex_unlock(&sLock);
	return ok;
}
int32_t detachWindow(uint64_t e,int32_t id)
{
	mutex_lock(&sLock);
	const auto& s=sWindows;
	const int32_t rc=own(e) && s.ticket.epoch==e && s.issuer && s.issuer==ggttGate()
		? s.issuer->detach(&s.ticket,id):B_NOT_ALLOWED;
	mutex_unlock(&sLock);
	return rc;
}
bool attest(const PrepareDiagnostic& d,unsigned loads=1)
{
	const auto& o=sWindows.grant;
	const auto& t=sWindows.ticket;
	if (!own(o.epoch) || !sWindows.claimed || sWindows.next!=1
		|| !d.matchesGrant(o,unsigned(sProfile.ggttAllowed.offset/kLeaseWindow),loads)
		|| !validOffer(o,sEpoch,sProfile.ggttAllowed,sWindows.active)
		|| !sameSpan(sWindows.current,{o.index[0]*kLeaseWindow,kLeaseWindow})
		|| t.epoch!=o.epoch || t.serial!=o.serial || t.status!=N150_VA_ISSUED
		|| t.index!=o.index[0] || t.inventory!=o.inventory || t.eligible!=o.eligible
		|| t.remainingUs!=o.remainingUs) return false;
	for (unsigned i=0;i<7;++i)
		if (t.slots[i]!=o.slots[i] || t.original[i]!=o.original[i]) return false;
    if (__builtin_memcmp(&t.scan,&o.scan,sizeof o.scan)) return false;
	return ticketControl(N150_VA_HOLDS);
}
bool neighbours(uint64_t e)
{
    mutex_lock(&sLock);
    const bool ok=own(e) && sWindows.claimed && sWindows.ticket.epoch==e
        && ticketControl(N150_VA_NEIGHBOURS);
    mutex_unlock(&sLock);
    return ok;
}
const GgttProvider kWindows={offerWindows,mapWindow,claimWindow,holdsWindow,detachWindow,neighbours};
Preflight inspectQualified(void*,JobProof& p)
{
	mutex_lock(&sLock);
	const bool ok=own(sEpoch) && sContract->check(sEpoch);
	if (ok) {
		p={};
		p.lease={0x8086,sProfile.device,sProfile.subsystemVendor,sProfile.subsystemDevice,
			sProfile.revision,sEpoch};
		p.profile={0,UINT64_C(0x600000000000011d),0x22510,0x22514,0x22518,0x2251c,0x22550};
		p.allowed=sProfile.ggttAllowed;
		p.nativeColorFill=sProfile.layout==EngineLayout::AdlNGen12Lp;
	}
	mutex_unlock(&sLock);
	return ok ? Preflight::Ready : Preflight::NoOwner;
}
status_t qualified(CandidateBootProfile& out)
{
	out={};
	mutex_lock(&sLock);
	const auto check=[&]() -> status_t {
		if (sContract || gKernelShutdown) {
			if (sContract && sContract->latchFailure)
				sContract->latchFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,
					N150_FAIL_ROUTE_LEASE_LOST,B_BUSY);
			return B_BUSY;
		}
		n150_platform_contract_info* contract=nullptr;
		const status_t opened=get_module(RENKU_N150_PLATFORM_CONTRACT,
			reinterpret_cast<module_info**>(&contract));
		if (opened!=B_OK) return opened; // No provider exists to publish a v2 cause.
		if (!contract || !contract->latchFailure) {
			put_module(RENKU_N150_PLATFORM_CONTRACT);
			return B_NOT_SUPPORTED;
		}
		const auto fail=[&](status_t native,uint32_t code) {
			contract->latchFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,code,native);
			put_module(RENKU_N150_PLATFORM_CONTRACT);
			return native;
		};
		Qualified46d4 p{};
		NativeTranslatedHandoff translated{};
		if (!n150_candidate_contract_callbacks_complete(
				contract->describe!=nullptr,contract->retain!=nullptr,
				contract->check!=nullptr,contract->release!=nullptr,
				contract->translation!=nullptr,contract->diagnostics!=nullptr,
				contract->diagnosticsV2!=nullptr,contract->latchFailure!=nullptr))
			return fail(B_NOT_SUPPORTED,N150_FAIL_HANDOFF_INCOMPLETE);
		const status_t described=contract->describe(&p);
		if (described!=B_OK) return fail(described,N150_FAIL_PROFILE_MISMATCH);
		if (!valid46d4(p)) return fail(B_BAD_DATA,N150_FAIL_PROFILE_MISMATCH);
		const status_t translatedStatus=contract->translation(&translated);
		if (translatedStatus!=B_OK) return fail(translatedStatus,N150_FAIL_HANDOFF_INCOMPLETE);
		if (!translated.complete()) return fail(B_NOT_SUPPORTED,N150_FAIL_HANDOFF_INCOMPLETE);
		sContract=contract;
		sProfile=p;
		out.vtd={nullptr,holdFirmware,stillHeld,dropFirmware};
		out.translated=translated;
		out.power={translated.cookie,power};
		out.hardware={nullptr,stillHeld,stillHeld};
		// Select the Gen12LP encoders. Hardware access still requires
		// the retained owner, actual ACKs, cache policy and parked GT.
		const bool gen12=p.layout==EngineLayout::AdlNGen12Lp;
		out.context={p.device,p.revision,gen12,gen12,gen12,gen12,gen12};
		out.authority={&sWindows,inspectQualified,nullptr};
		out.registers=p.bar0;
		out.allowed=p.ggttAllowed;
		out.wake={p.device,p.revision,gen12};
		return B_OK;
	}();
	mutex_unlock(&sLock);
	return check;
}
status_t ops(int32 op,...)
{
	if (op==B_MODULE_INIT) { mutex_init(&sLock,"n150 46d4 profile"); return B_OK; }
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	if (sEpoch || sRevoked) return B_BUSY;
	if (sContract) put_module(RENKU_N150_PLATFORM_CONTRACT);
	sContract=nullptr; sProfile={};
	mutex_destroy(&sLock);
	return B_OK;
}
}
bool n150_copy::confirmBootGrant(const PrepareDiagnostic& d)
{
	mutex_lock(&sLock);
	const bool ok=attest(d);
	mutex_unlock(&sLock);
	return ok;
}
bool n150_copy::confirmSeriesGrant(const PrepareDiagnostic& d)
{
	mutex_lock(&sLock);
#ifdef N150_TL17_LIVE
	const bool ok=attest(d,4);
#else
	const bool ok=attest(d,3);
#endif
	mutex_unlock(&sLock);
	return ok;
}
// Local linkage between the two parts of the same packaged ELF. A
// replacement profile with an unrelated token cannot supply a grant.
const GgttProvider* n150_copy::windowProvider(const NativeCopyAuthority& a)
{
	return a.cookie==&sWindows && a.inspect==inspectQualified ? &kWindows : nullptr;
}
n150_candidate_boot_profile gN150VendorProfile={{RENKU_N150_BOOT_PROFILE,0,ops},qualified};
