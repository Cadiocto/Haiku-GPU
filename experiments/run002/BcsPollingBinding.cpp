// SPDX-License-Identifier: MIT
#include "BcsPollingBinding.h"
namespace n150_copy {
namespace {
constexpr uint32_t kRctl=0x2203c,kMi=0x2209c,kHws=0x22080,kCsb=0x223a0;
constexpr uint32_t kMask=0xffff;
}
bool BcsPollingBinding::read(uint32_t reg,uint32_t& v)
{
	return fIo.safeIdle && fIo.read && fIo.safeIdle(fIo.cookie)
		&& fIo.read(fIo.cookie,reg,v) && v!=UINT32_MAX && fIo.safeIdle(fIo.cookie);
}
bool BcsPollingBinding::writeAndCheck(uint32_t reg,uint32_t v,uint32_t mask,uint32_t expect)
{
	uint32_t actual;
	return fIo.write && fIo.safeIdle(fIo.cookie) && fIo.write(fIo.cookie,reg,v)
		&& read(reg,actual) && (actual&mask)==expect;
}
bool BcsPollingBinding::bind(uint64_t hwsp,uint32_t seed,uint32_t entry)
{
	if (retained() || fInstalled || !fIo.write || !hwsp || (hwsp&4095)
		|| hwsp>(UINT64_C(1)<<32)-4096) return false;
	uint32_t ctl=0,mode=0,hws=0,csb=0;
	if (!read(kRctl,ctl) || (ctl&1) || !read(kMi,mode) || !(mode&0x200)
		|| !read(kHws,hws) || (hws&4095) || hws==hwsp || !read(kCsb,csb)) return false;
	fResident=seed!=UINT32_MAX;
	if (fResident ? (csb&kMask)!=seed || !CsbCursor::seeded(seed,entry)
		: !CsbCursor::matched(csb&kMask)) return false;
	fOldHws=hws; fOldCursor=csb&kMask;
	fHwsAttempted=true;
	if (!writeAndCheck(kHws,uint32_t(hwsp),UINT32_MAX,uint32_t(hwsp))) return false;
	fCursorAttempted=true;
	if (!writeAndCheck(kCsb,CsbCursor::command,kMask,fResident ? seed:CsbCursor::reset)) return false;
	fInstalled=true;
	return true;
}
bool BcsPollingBinding::restore()
{
	// Move the hardware reference away first. If any step is uncertain,
	// caller must not release the pinned mapping or render/wake lease.
	fInstalled=false;
	if (fHwsAttempted) {
		if (!writeAndCheck(kHws,fOldHws,UINT32_MAX,fOldHws)) return false;
	}
	if (fCursorAttempted) {
		if (!writeAndCheck(kCsb,fResident ? CsbCursor::command:0xffff0000U|fOldCursor,kMask,fOldCursor)) return false;
	}
	fHwsAttempted=fCursorAttempted=false;
	return true;
}
}
