// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_PARK_LEASE_H
#define RENKU_RUN002_NATIVE_RCS_PARK_LEASE_H
#include "BcsDeviceState.h"

namespace n150_copy {
// EL_STATUS retains the last switch reason after a retired RCS LOAD.
// STOP can change when NativeEnginePark releases/reacquires a peer.
// Nothing else may change. The ring is disabled and zero, and no HWSP or
// queue word may remain after the final unbind. This record never signals
// a fence. Only the retained epoch can present a record to its park owner.
struct RcsParkReturn {
	uint64_t epoch;
	uint32_t status,graphics,mi,mask,irq;
	// Peer v3 carries the actual descriptor tag (not the encoded SQ word)
	// and GGTT grant serial observed at the same successful retirement.
	uint32_t tag;
	uint64_t serial;
	bool newer(const RcsParkReturn& before) const {
		return valid(before.epoch) && before.valid(epoch)
			&& before.tag<tag && before.serial<serial
			&& graphics==before.graphics && mi==before.mi
			&& mask==before.mask && irq==before.irq;
	}
	bool valid(uint64_t e) const {
		const BcsDeviceState state{status,graphics,mi&~0x100u,0,0,0};
		return e && e==epoch && tag && tag<=2046 && serial && mi!=UINT32_MAX && (mi&0x100u)
			&& !(irq&0x83u) && state.execlistsIdle(true);
	}
	template<class Read> bool matches(uint64_t e,Read read) const {
		if (!valid(e) || read(0x2234)!=status || read(0x229c)!=graphics
			|| (read(0x209c)|0x100u)!=mi || read(0x2098)!=mask || read(0x2218)!=irq
			|| read(0x20b0) || read(0x20b8) || (read(0x20d0)&5u)
			|| read(0x2080) || (read(0x23a0)&0xffff)
			|| read(0x2030) || read(0x2034) || read(0x2038) || read(0x203c)) return false;
		for (unsigned i=0;i<16;++i) if (read(0x2510+i*4)) return false;
		return true;
	}
};
static_assert(sizeof(RcsParkReturn)==40);
}
#endif
