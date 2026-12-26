// SPDX-License-Identifier: MIT
#pragma once
#include <cassert>
struct mutex { bool locked; };
inline void mutex_init(mutex* p,const char*) { p->locked=false; }
inline void mutex_lock(mutex* p) { assert(!p->locked); p->locked=true; }
inline void mutex_unlock(mutex* p) { assert(p->locked); p->locked=false; }
inline void mutex_destroy(mutex* p) { assert(!p->locked); }
