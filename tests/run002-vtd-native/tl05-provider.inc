// SPDX-License-Identifier: MIT
#ifndef __linux__
#error Host regression only
#endif
// SCREEN_CONFIRM covers BAR2 and the backing inventory. Seal the
// corresponding PTE pages separately using the kernel VM alias history.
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
		const unsigned n=unsigned(ceiling.offset/kLeaseWindow)+1;
		if (n<9 || n>(1u<<(8+ggms))) return false;
		// Prefer a nearby alternative but sample separate bands too.
		const unsigned ids[]={n-1,n-2,n-3,n-4,12*n/16,9*n/16,6*n/16,3*n/16};
		for (unsigned id:ids) {
			if (id<8 || (o.count && id>=o.index[o.count-1])) continue;
			const GgttSpan guarded{(id-1)*kLeaseWindow,3*kLeaseWindow};
			if (overlaps(guarded,active)) continue;
			const uint64_t pa=bar+kGen12GttOffset+id*kGpuPage;
			if (ggttPermit(e,pa)) o.index[o.count++]=uint16_t(id);
		}
		if (!sContract->check(e)) return false;
		out=o;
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
		&& pa==sProfile.bar0.start+kGen12GttOffset+w.offset/512 && sContract->check(e)) {
		++s.next;
		s.current={};
		r=ggttMap(e,pa,cpu);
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
		&& sameSpan(w,sWindows.current) && sameGgttPlan(plan,sWindows.plan);
	mutex_unlock(&sLock);
	return ok;
}
const GgttProvider kWindows={offerWindows,mapWindow,claimWindow,holdsWindow};
// Only for the historical provider compiled by check.sh in its own ELF.
// No v3 boot item or seven-slot ticket existed in that model.
bool attest(const PrepareDiagnostic& d,unsigned loads=1)
{
	return loads==1 && sWindows.claimed && d.windows.selected && d.receipt.index==d.windows.selected
		&& d.receipt.loads==1 && d.receipt.restored==7;
}
