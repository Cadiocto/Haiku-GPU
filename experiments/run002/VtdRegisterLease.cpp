// SPDX-License-Identifier: MIT
#include "VtdRegisterLease.h"
namespace n150_copy {
namespace {
constexpr uint32_t kVer=0,kCap=8,kEcap=16,kGcmd=24,kGsts=28,
	kRtaddr=32,kCcmd=40,kFsts=52;
}

template<class F> bool VtdRegisterLease::wait(const F& ready)
{
	const auto started=fIo.nowUs(fIo.cookie);
	auto last=started;
	for (unsigned i=0;i<2048;++i) {
		const auto now=fIo.nowUs(fIo.cookie);
		if (now<last || now-started>=20000 || !parked() || fIo.read32(fIo.cookie,kFsts))
			return false;
		last=now;
		if (ready()) return true;
		fIo.pause(fIo.cookie);
	}
	return false;
}
bool VtdRegisterLease::quiet(uint32_t status,uint64_t rt)
{
	return held() && fIo.read32(fIo.cookie,kGsts)==status
		&& fIo.read64(fIo.cookie,kRtaddr)==rt && !fIo.read32(fIo.cookie,kFsts)
		&& !(fIo.read64(fIo.cookie,kCcmd)&kBusy)
		&& !(fIo.read64(fIo.cookie,fIotlb)&kBusy)
		&& fIo.read32(fIo.cookie,kGsts)==status && fIo.read64(fIo.cookie,kRtaddr)==rt && held();
}
bool VtdRegisterLease::arm(uint64_t epoch,unsigned bits,uint16_t domain)
{
	if (!epoch || fState!=Detached || bits<39 || bits>52 || domain<2 || !fIo.held
		|| !fIo.parked || !fIo.read32 || !fIo.read64 || !fIo.write32 || !fIo.write64
		|| !fIo.nowUs || !fIo.pause) return false;
	fEpoch=epoch; fLimit=UINT64_C(1)<<bits;
	if (!held()) return false;
	const auto version=fIo.read32(fIo.cookie,kVer);
	fCap=fIo.read64(fIo.cookie,kCap);
	fEcap=fIo.read64(fIo.cookie,kEcap);
	fIotlb=uint32_t((fEcap>>8)&0x3ff)*16+8;
	fOldRoot=fIo.read64(fIo.cookie,kRtaddr);
	// Narrow cold handoff: pristine legacy register invalidation, existing
	// firmware root latched with TES off; no queued/scalable/IR takeover.
	// Refuse owners without a write/read drain implementation.
	if (!(version&0xf0) || version>0xff || !fCap || fCap==UINT64_MAX
		|| fEcap==UINT64_MAX || fIotlb<0xf8 || fIotlb>0xff8
		|| !(fCap&(UINT64_C(1)<<9)) || ((fCap>>16)&63)<38
		|| ((fCap>>54)&3)!=3 || domain>=(1u<<(4+2*(fCap&7)))
		|| !fOldRoot || fOldRoot>=fLimit || (fOldRoot&4095)
		|| !quiet(kRtps,fOldRoot)) return false;
	fState=Armed;
	return true;
}
bool VtdRegisterLease::check(uint64_t epoch)
{
	if (epoch!=fEpoch || (fState!=Armed && fState!=Active && fState!=Restored)) return false;
	if (!held() || fIo.read64(fIo.cookie,kCap)!=fCap || fIo.read64(fIo.cookie,kEcap)!=fEcap
		|| !quiet(fState==Active ? kRtps|kTes : kRtps,fState==Active ? fRoot : fOldRoot))
		return refuse();
	return true;
}
bool VtdRegisterLease::set32(uint32_t reg,uint32_t v)
{
	return parked() && fIo.write32(fIo.cookie,reg,v) && parked();
}
bool VtdRegisterLease::set64(uint32_t reg,uint64_t v)
{
	return parked() && fIo.write64(fIo.cookie,reg,v) && parked();
}
bool VtdRegisterLease::synchronize()
{
	// These are global *within this dedicated unit only*. Reserved entries
	// for other PCI functions are never installed in this root.
	constexpr uint64_t globalContext=UINT64_C(1)<<61;
	constexpr uint64_t globalIotlb=UINT64_C(1)<<60;
	constexpr uint64_t drains=UINT64_C(3)<<48;
	if (!wait([&]{return !(fIo.read64(fIo.cookie,kCcmd)&kBusy)
			&& !(fIo.read64(fIo.cookie,fIotlb)&kBusy);})
		|| !set64(kCcmd,kBusy|globalContext)
		|| !wait([&]{return !(fIo.read64(fIo.cookie,kCcmd)&kBusy);})
		|| ((fIo.read64(fIo.cookie,kCcmd)>>59)&3)!=1
		|| !set64(fIotlb,kBusy|globalIotlb|drains)
		|| !wait([&]{return !(fIo.read64(fIo.cookie,fIotlb)&kBusy);}))
		return false;
	return ((fIo.read64(fIo.cookie,fIotlb)>>57)&3)==1;
}
bool VtdRegisterLease::root(uint64_t pa)
{
	if (fCap&(UINT64_C(1)<<4)) {
		if (!set32(kGcmd,kWb) || !wait([&]{return !(fIo.read32(fIo.cookie,kGsts)&kWb);}))
			return false;
	}
	return set64(kRtaddr,pa) && fIo.read64(fIo.cookie,kRtaddr)==pa
		&& set32(kGcmd,kRtps)
		&& wait([&]{return fIo.read32(fIo.cookie,kGsts)==kRtps;});
}
bool VtdRegisterLease::translation(bool on)
{
	return set32(kGcmd,on?kTes:0)
		&& wait([&]{return fIo.read32(fIo.cookie,kGsts)==(on?(kRtps|kTes):kRtps);});
}
bool VtdRegisterLease::activate(uint64_t pa)
{
	if (fState!=Armed || !pa || pa>=fLimit || (pa&4095) || pa==fOldRoot
		|| !check(fEpoch) || !parked()) return false;
	// Root and backing must be pinned and flushed before entry. After any
	// ambiguous transaction, keep *all* dependencies pinned until restart.
	fRoot=pa;
	if (!root(pa) || !synchronize() || !translation(true) || !quiet(kRtps|kTes,pa))
		return refuse();
	fState=Active;
	return true;
}
bool VtdRegisterLease::restore()
{
	if (fState==Detached) return true;
	if (fState==Quarantine || !check(fEpoch)) return false;
	if (fState==Active && (!parked() || !synchronize() || !translation(false)
		|| !root(fOldRoot) || !synchronize() || !quiet(kRtps,fOldRoot)))
		return refuse();
	fState=Restored;
	return true;
}
bool VtdRegisterLease::release()
{
	if (fState==Detached) return true;
	if (fState==Active || fState==Quarantine || !check(fEpoch)) return false;
	fState=Detached; fEpoch=0; fRoot=0; fOldRoot=0;
	return true;
}
}
