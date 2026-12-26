// SPDX-License-Identifier: MIT
#include "VtdRegisterLease.h"
namespace n150_copy {
namespace {
constexpr uint32_t kVer=0,kCap=8,kEcap=16,kGcmd=24,kGsts=28,
	kRtaddr=32,kCcmd=40,kFsts=52,kPmen=0x64;
enum class Poll { Refused, Pending, Ready };
Poll status(uint32_t value,uint32_t expected,uint32_t mask=UINT32_MAX)
{
	if (value==UINT32_MAX) return Poll::Refused;
	return (value&mask)==expected ? Poll::Ready:Poll::Pending;
}
Poll idle(uint64_t a,uint64_t b=0)
{
	if (a==UINT64_MAX || b==UINT64_MAX) return Poll::Refused;
	return ((a|b)>>63) ? Poll::Pending:Poll::Ready;
}
}

// Include the command store and final status read in one absolute
// interval. The next command must respect the last observation, including
// the last sample made by the engine park or a previous activation.
bool VtdRegisterLease::startWait()
{
	const auto start=fIo.nowUs(fIo.cookie);
	if (!fClock.observe(start) || start>uint64_t(INT64_MAX)-20000) return false;
	fDeadline=start+20000;
	return true;
}
bool VtdRegisterLease::inTime()
{
	const auto now=fIo.nowUs(fIo.cookie);
	return fClock.observe(now) && now<fDeadline;
}
template<class F> bool VtdRegisterLease::wait(const F& ready)
{
	for (unsigned i=0;i<2048;++i) {
		if (!inTime() || !parked() || fIo.read32(fIo.cookie,kFsts)) return false;
		// An unavailable register is not a slow acknowledgement.
		const auto result=ready();
		if (result==Poll::Refused) return false;
		if (result==Poll::Ready) return inTime();
		if (i+1<2048) fIo.pause(fIo.cookie);
	}
	return false;
}
bool VtdRegisterLease::quiet(uint32_t status,uint64_t rt)
{
	// Read PMEN only when the unit implements a protected memory region.
	// This narrow profile cannot qualify an enabled or changing PMR.
	// Never clear firmware's settings. VT-d rev 4.1, 11.4.8.1.
	return held() && fIo.read32(fIo.cookie,kVer)==fVersion
		&& fIo.read64(fIo.cookie,kCap)==fCap && fIo.read64(fIo.cookie,kEcap)==fEcap
		&& (!(fCap&(UINT64_C(3)<<5)) || !(fIo.read32(fIo.cookie,kPmen)&0x80000001u))
		&& fIo.read32(fIo.cookie,kGsts)==status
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
	fVersion=fIo.read32(fIo.cookie,kVer);
	fCap=fIo.read64(fIo.cookie,kCap);
	fEcap=fIo.read64(fIo.cookie,kEcap);
	fIotlb=uint32_t((fEcap>>8)&0x3ff)*16+8;
	fOldRoot=fIo.read64(fIo.cookie,kRtaddr);
	// Narrow cold handoff: pristine legacy register invalidation, existing
	// firmware root latched with TES off; no queued/scalable/IR takeover.
	// Refuse owners without a write/read drain implementation.
	// Register invalidation is limited to major versions 1 to 5.
	// CAP.ND=7 is reserved. See VT-d rev 4.1, 6.5 and CAP_REG.
	if (!(fVersion>>4) || (fVersion>>4)>5 || !fCap || fCap==UINT64_MAX || (fCap&7)==7
		|| fEcap==UINT64_MAX || fIotlb<0xf8 || fIotlb>0xff8
		|| !vtdWalks(fCap) || !vtdLargePageEncodingValid(fCap) || bits>vtdMgaWidth(fCap)
		|| ((fCap>>54)&3)!=3 || domain>=(1u<<(4+2*(fCap&7)))
		|| !fOldRoot || fOldRoot>=fLimit || (fOldRoot&4095)
		|| !quiet(kRtps,fOldRoot)) return false;
	fAttempted=false;
	fState=Armed;
	return true;
}
bool VtdRegisterLease::check(uint64_t epoch)
{
	if (epoch!=fEpoch || (fState!=Armed && fState!=Active && fState!=Restored)) return false;
	if (!quiet(fState==Active ? kRtps|kTes : kRtps,fState==Active ? fRoot : fOldRoot))
		return refuse();
	return true;
}
// A stable sample is a veto, never an ownership grant. The caller must
// already hold exclusive custody and the requester park across the switch.
// Stop before the NEXT store if a preceding command exposed a mismatch.
bool VtdRegisterLease::boundary(uint32_t status,uint64_t expectedRoot)
{
	return parked() && quiet(status,expectedRoot) && parked();
}
bool VtdRegisterLease::set32(uint32_t reg,uint32_t v,uint32_t status,uint64_t expectedRoot)
{
	if (!boundary(status,expectedRoot) || !startWait()) return false;
	fAttempted=true;
	return fIo.write32(fIo.cookie,reg,v) && parked() && inTime();
}
bool VtdRegisterLease::set64(uint32_t reg,uint64_t v,uint32_t status,uint64_t expectedRoot)
{
	if (!boundary(status,expectedRoot) || !startWait()) return false;
	fAttempted=true;
	return fIo.write64(fIo.cookie,reg,v) && parked() && inTime();
}
bool VtdRegisterLease::synchronize(uint32_t status,uint64_t expectedRoot)
{
	// These are global *within this dedicated unit only*. Reserved entries
	// for other PCI functions are never installed in this root.
	constexpr uint64_t globalContext=UINT64_C(1)<<61;
	constexpr uint64_t globalIotlb=UINT64_C(1)<<60;
	constexpr uint64_t drains=UINT64_C(3)<<48;
	if (!startWait() || !wait([&]{const auto context=fIo.read64(fIo.cookie,kCcmd);
			return idle(context,fIo.read64(fIo.cookie,fIotlb));})
		|| !set64(kCcmd,kBusy|globalContext,status,expectedRoot)
		|| !wait([&]{return idle(fIo.read64(fIo.cookie,kCcmd));})
		|| ((fIo.read64(fIo.cookie,kCcmd)>>59)&3)!=1
		|| !set64(fIotlb,kBusy|globalIotlb|drains,status,expectedRoot)
		|| !wait([&]{return idle(fIo.read64(fIo.cookie,fIotlb));}))
		return false;
	return ((fIo.read64(fIo.cookie,fIotlb)>>57)&3)==1;
}
bool VtdRegisterLease::root(uint64_t from,uint64_t pa)
{
	if (fCap&(UINT64_C(1)<<4)) {
		if (!set32(kGcmd,kWb,kRtps,from) || !wait([&]{return status(fIo.read32(fIo.cookie,kGsts),0,kWb);}))
			return false;
	}
	return set64(kRtaddr,pa,kRtps,from)
		&& set32(kGcmd,kRtps,kRtps,pa)
		&& wait([&]{return status(fIo.read32(fIo.cookie,kGsts),kRtps);});
}
bool VtdRegisterLease::translation(bool on)
{
	return set32(kGcmd,on?kTes:0,on?kRtps:(kRtps|kTes),fRoot)
		&& wait([&]{return status(fIo.read32(fIo.cookie,kGsts),on?(kRtps|kTes):kRtps);});
}
bool VtdRegisterLease::activate(uint64_t pa,VtdAw layout)
{
	if (fState!=Armed || !vtdSupports(supportedWalks(),layout)
		|| !pa || pa>=fLimit || (pa&4095) || pa==fOldRoot
		|| !check(fEpoch) || !parked()) return false;
	// Root and backing must be pinned and flushed before entry. After any
	// ambiguous transaction, keep *all* dependencies pinned until restart.
	fRoot=pa;
	if (!root(fOldRoot,pa) || !synchronize(kRtps,pa) || !translation(true)
		|| !boundary(kRtps|kTes,pa)) {
		// No command was even attempted if the initial clock or park
		// check refused admission. An ambiguous store always quarantines.
		if (!fAttempted) { fRoot=0; return false; }
		return refuse();
	}
	fState=Active;
	return true;
}
bool VtdRegisterLease::restore()
{
	if (fState==Detached) return true;
	if (fState==Quarantine || !check(fEpoch)) return false;
	if (fState==Active && (!parked() || !synchronize(kRtps|kTes,fRoot)
		|| !translation(false) || !root(fRoot,fOldRoot)
		|| !synchronize(kRtps,fOldRoot) || !boundary(kRtps,fOldRoot)))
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
