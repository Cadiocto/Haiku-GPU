// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_PCI_LEASE_STATE_H
#define RENKU_RUN002_PCI_LEASE_STATE_H
#include <stdint.h>
namespace n150_copy {
struct PciConfig {
	uint32_t identity, subsystem, classRev, command, pmcsr, bar0, bar1, bar2, bar3, ggc, bdsmLo, bdsmHi;
	bool admitted() const
	{
		return identity==0x46d48086 && subsystem==0x80391e50 && (classRev>>24)==3
			&& (classRev&0xff)==0 && command<0xffff && (command&6)==6
			&& pmcsr<0xffff && !(pmcsr&3) && ggc<0xffff
			&& (bar0&7)==4 && (bar2&7)==4
			&& (bar0&~15u || bar1) && (bar2&~15u || bar3)
			&& bar1!=UINT32_MAX && bar3!=UINT32_MAX;
	}
	bool same(const PciConfig& a) const
	{
		return identity==a.identity && subsystem==a.subsystem && classRev==a.classRev
			&& command==a.command && pmcsr==a.pmcsr && bar0==a.bar0 && bar1==a.bar1
			&& bar2==a.bar2 && bar3==a.bar3 && ggc==a.ggc
			&& bdsmLo==a.bdsmLo && bdsmHi==a.bdsmHi;
	}
};
// Caller holds the config gate lock across validation AND hardware access.
class PciLeaseState {
public:
	bool acquire(PciConfig a,PciConfig b,uint64_t& serial)
	{
		if (fSerial || fNext==UINT64_MAX || !a.admitted() || !a.same(b)) return false;
		fBase=a; fSerial=serial=++fNext; fLost=false;
		return true;
	}
	bool check(uint64_t serial,PciConfig a,PciConfig b)
	{
		if (!serial || serial!=fSerial || fLost) return false;
		if (!a.same(b) || !a.same(fBase)) fLost=true;
		return !fLost;
	}
	bool release(uint64_t serial)
	{
		if (!serial || serial!=fSerial || fLost) return false;
		fSerial=0; fBase={};
		return true;
	}
	bool writeBlocked() const { return fSerial!=0; }
private:
	PciConfig fBase{};
	uint64_t fSerial=0,fNext=0;
	bool fLost=false;
};
}
#endif
