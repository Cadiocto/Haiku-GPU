// SPDX-License-Identifier: MIT
#pragma once
#include "mock.h"
#include <sys/types.h>
using uint32=uint32_t;
using uint64=uint64_t;
enum { B_CUR_DRIVER_API_VERSION=2 };
inline status_t user_memcpy(void* p,const void* from,size_t n) {
#ifdef N150_TEST_USER_COPY
	extern int tl18CopyFault;
	if (tl18CopyFault && !--tl18CopyFault) {
		memcpy(p,from,n/2);
		return B_BAD_VALUE;
	}
#endif
	memcpy(p,from,n); return B_OK;
}
struct device_hooks {
	status_t (*open)(const char*,uint32,void**);
	status_t (*close)(void*);
	status_t (*free)(void*);
	status_t (*control)(void*,uint32,void*,size_t);
	status_t (*read)(void*,off_t,void*,size_t*);
	status_t (*write)(void*,off_t,const void*,size_t*);
	void *select,*deselect,*readv,*writev;
};
