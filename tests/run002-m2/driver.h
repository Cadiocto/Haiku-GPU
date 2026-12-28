// SPDX-License-Identifier: MIT
#pragma once
#include <Drivers.h>
enum { B_FILE_ERROR=-50 };
inline int32 atomic_add(int32* p,int32 n) { return __atomic_fetch_add(p,n,__ATOMIC_SEQ_CST); }

// Linux fixture only. Observe contention on the real session lock and then
// take that same lock. No driver status or ownership decision is replaced.
#include <lock.h>
void observeSeriesLock(mutex*);
#define mutex_lock observeSeriesLock
