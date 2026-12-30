// SPDX-License-Identifier: MIT
#ifndef RENKU_NATIVE_EARLY_STOP_H
#define RENKU_NATIVE_EARLY_STOP_H
#include <stdint.h>

// Installed once alongside the kernel desktop grants. No callbacks
// into transient driver text. Only a claimed session needs a module.
#define RENKU_EARLY_STOP_ITEM "renku/n150/early-stop/v1"
#define RENKU_EARLY_SERVICE "generic/n150_offscreen_review/render_service/v7"
enum : int32_t { N150_POWEROFF=0x1507001, N150_REBOOT=0x1507002 };
struct n150_early_stop {
	enum : uint32_t { Claimed=1, Closing=2, Returned=4 };
	uint32_t version,bytes,state;
	bool valid() const { return version==1 && bytes==sizeof(n150_early_stop); }
	bool claim() {
		uint32_t cold=0;
		return valid() && __atomic_compare_exchange_n(&state,&cold,Claimed,false,
			__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
	}
	// A simultaneous first open either sees Closing or must finish its
	// start transaction under the service lock. No reset in this boot.
	bool seal() {
		const auto old=__atomic_fetch_or(&state,Closing,__ATOMIC_ACQ_REL);
		return (old&Claimed) && !(old&Returned);
	}
	bool closing() const { return __atomic_load_n(&state,__ATOMIC_ACQUIRE)&Closing; }
	bool complete() {
		uint32_t old=__atomic_load_n(&state,__ATOMIC_ACQUIRE);
		while (old==Claimed || old==(Claimed|Closing)) {
			if (__atomic_compare_exchange_n(&state,&old,old|Returned,false,
				__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) return true;
		}
		return false;
	}
	bool safe() const {
		const auto now=__atomic_load_n(&state,__ATOMIC_ACQUIRE);
		return now==Closing || now==(Claimed|Closing|Returned);
	}
};
#endif
