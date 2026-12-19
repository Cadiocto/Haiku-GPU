#pragma once
#include <stdint.h>
enum { PAGE_STATE_UNUSED=0 };
struct vm_page { int State() const { return 1; } };
const vm_page* vm_lookup_page(uint64_t);
