// SPDX-License-Identifier: MIT
// Host declarations omitted from GCC freestanding stdlib.h.
#include <stddef.h>
extern "C" {
void* malloc(size_t);
void* calloc(size_t,size_t);
void free(void*);
}
