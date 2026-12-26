// SPDX-License-Identifier: MIT
#pragma once
#include <KernelExport.h>
#include <sys/types.h>
using int32=int32_t;
using uint32=uint32_t;
enum { B_CUR_DRIVER_API_VERSION=1, B_FILE_ERROR=-50, B_ENTRY_NOT_FOUND=-51 };
struct device_hooks {
	status_t (*open)(const char*,uint32,void**);
	status_t (*close)(void*);
	status_t (*free)(void*);
	status_t (*control)(void*,uint32,void*,size_t);
	status_t (*read)(void*,off_t,void*,size_t*);
	status_t (*write)(void*,off_t,const void*,size_t*);
	void *select,*deselect,*readv,*writev;
};
extern "C" device_hooks* find_device(const char*);
status_t user_memcpy(void*,const void*,size_t);
inline int32 atomic_add(int32* p,int32 n) { return __atomic_fetch_add(p,n,__ATOMIC_SEQ_CST); }
