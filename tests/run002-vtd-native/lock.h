// SPDX-License-Identifier: MIT
#pragma once
#include <mutex>
using mutex=std::mutex;
inline void mutex_init(mutex*,const char*) {}
inline void mutex_destroy(mutex*) {}
using MutexLocker=std::lock_guard<mutex>;
