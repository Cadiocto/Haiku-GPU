// SPDX-License-Identifier: MIT
// Host shape of RenkuOS headers/os/drivers/dpc.h at 1bc93cc8.
#pragma once
#include <module.h>
#define B_DPC_MODULE_NAME "generic/dpc/v1"
constexpr int32 B_NORMAL_PRIORITY=10;
struct dpc_module_info {
	module_info info;
	status_t (*new_dpc_queue)(void**,const char*,int32);
	status_t (*delete_dpc_queue)(void*);
	status_t (*queue_dpc)(void*,void (*)(void*),void*);
};
