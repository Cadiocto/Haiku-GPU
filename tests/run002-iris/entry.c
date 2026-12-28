// SPDX-License-Identifier: MIT
#include <stdint.h>
#include <string.h>

typedef void (*_EGLProc)(void);
#define RETURN_EGL_SUCCESS(display, value) return (value)
_EGLProc testLookup(const char* procname)
{
#include "entry.inc"
	return NULL;
}
