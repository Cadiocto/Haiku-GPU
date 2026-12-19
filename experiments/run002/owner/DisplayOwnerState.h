// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_DISPLAY_OWNER_STATE_H
#define RENKU_N150_DISPLAY_OWNER_STATE_H
#include <stdint.h>

namespace n150_copy {
// Serialized by the resident module's kernel mutex. The display publisher
// owns the fixed boot scanout. Taking this *software* lease prevents a second
// cooperating publisher from binding; it does not freeze ACPI, VT-d or power.
class DisplayOwnerState {
public:
	bool attach(uint64_t identity,uint64_t& serial)
	{
		if (!identity || fDisplay || fRender || fLost || fNext==UINT64_MAX) return false;
		fDisplay=++fNext;
		fIdentity=identity;
		serial=fDisplay;
		return true;
	}
	bool detach(uint64_t serial)
	{
		if (!serial || serial!=fDisplay) return false;
		fDisplay=0;
		fIdentity=0;
		// In the event of display teardown while a renderer is bound the
		// old thread may still be polling. Do not allow any new producer.
		if (fRender) fLost=true;
		return true;
	}
	bool take(uint64_t serial,uint64_t& lease)
	{
		if (!serial || serial!=fDisplay || fRender || fLost || fNext==UINT64_MAX)
			return false;
		lease=fRender=++fNext;
		return true;
	}
	bool held(uint64_t lease) const
	{
		return lease && lease==fRender && fDisplay && !fLost;
	}
	bool drop(uint64_t lease,bool knownUnpublishedOrRetired)
	{
		if (!lease || lease!=fRender) return false;
		if (!knownUnpublishedOrRetired) { fLost=true; return false; }
		fRender=0;
		return true;
	}
	uint64_t display() const { return fDisplay; }
	uint64_t identity() const { return fIdentity; }
	bool renderBound() const { return fRender!=0; }
	bool lost() const { return fLost; }
private:
	uint64_t fNext=0,fDisplay=0,fRender=0,fIdentity=0;
	bool fLost=false;
};
}
#endif
