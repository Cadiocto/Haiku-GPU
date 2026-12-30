// SPDX-License-Identifier: MIT
#include <boot_item.h>
#include <module.h>
#include "NativeEarlyStop.h"

// Called before shutdown changes the display/VM admission rules and
// before reboot tears down service teams. Do not retry commands or
// let CPU shutdown race recovery on an unconfirmed release.
static status_t
n150_before_shutdown(bool reboot)
{
	size_t size=0;
	auto* gate=static_cast<n150_early_stop*>(get_boot_item(RENKU_EARLY_STOP_ITEM,&size));
	if (!gate) return B_OK;
	if (size!=sizeof(*gate) || !gate->valid()) return B_BAD_DATA;
	if (!gate->seal()) return gate->safe() ? B_OK:B_BUSY;
	module_info* info=nullptr;
	status_t result=get_module(RENKU_EARLY_SERVICE,&info);
	if (result!=B_OK) return gate->safe() ? B_OK:result;
	if (!info || !info->std_ops || !(info->flags&B_KEEP_LOADED)) result=B_BAD_DATA;
	else {
		// Give pending VFS closes time to finish. Only a client still
		// draining is retryable. Never retry an uncertain STOP.
		for (unsigned i=0;i<101;++i) {
			result=info->std_ops(reboot ? N150_REBOOT:N150_POWEROFF);
			if (result!=B_WOULD_BLOCK || i==100) break;
			snooze(10000);
		}
	}
	const status_t put=put_module(RENKU_EARLY_SERVICE);
	if (result==B_OK && (put!=B_OK || !gate->safe())) result=B_BUSY;
	dprintf("N150_BEFORE_SHUTDOWN reboot=%u status=%ld safe=%u\n",
		unsigned(reboot),long(result),unsigned(gate->safe()));
	return result;
}
