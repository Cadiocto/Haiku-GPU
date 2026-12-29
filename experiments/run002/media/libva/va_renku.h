// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_LIBVA_FRONTEND_H
#define RENKU_RUN002_NATIVE_LIBVA_FRONTEND_H
#include <va/va.h>
#include "RenderMediaAbi.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Non-DRM display type. Loaded iHD port must handle this native transport;
 * stock Linux iHD must not be used with this context. */
#define VA_DISPLAY_RENKU_N150 0x90
struct renku_va_transport {
	int fd; /* owned by VADisplay lifetime; do not close in backend */
	struct renku_n150_media_caps caps;
};
/* Duplicates fd only after protected native media capability validation.
 * Does not perform decoding or transfer ownership of the supplied fd. */
VADisplay vaGetDisplayRenkuN150(int fd);
/* Separate transport for the one-reference H.264 High I/P subset only.
 * The ordinary display constructor rejects this transport. */
VADisplay vaGetDisplayRenkuN150IP(int fd);
/* Explicit Main/Main10 IDR+P transport with latest-picture readback. */
VADisplay vaGetDisplayRenkuN150HCP(int fd);
#ifdef __cplusplus
}
#endif
#endif
