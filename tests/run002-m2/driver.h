// SPDX-License-Identifier: MIT
#pragma once
#include <Drivers.h>
enum { B_FILE_ERROR=-50 };
inline int32 atomic_add(int32* p,int32 n) { return __atomic_fetch_add(p,n,__ATOMIC_SEQ_CST); }
