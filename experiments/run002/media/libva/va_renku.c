// SPDX-License-Identifier: MIT
// Context lifetimes follow Intel libva 2.22.0 va/drm/va_drm.c (MIT).
// The native fd transport below does not perform Linux DRM authentication.
#include <fcntl.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "sysdeps.h"
#include <va/va_backend.h>
#include "va_internal.h"
#include "va_renku.h"

static int renkuMediaCaps(int fd,struct renku_n150_media_caps* caps,uint32_t subset)
{
	memset(caps,0,sizeof(*caps));
	caps->version=RENKU_N150_MEDIA_VERSION;
	caps->size=sizeof(*caps);
	const uint32_t required=RENKU_N150_MEDIA_CONTEXTS|RENKU_N150_MEDIA_GPU_VM
		|RENKU_N150_MEDIA_RETIREMENT|RENKU_N150_MEDIA_DECODE;
	const uint32_t codecs=RENKU_N150_CODEC_H264|RENKU_N150_CODEC_HEVC
		|RENKU_N150_CODEC_VP9|RENKU_N150_CODEC_AV1;
	const int rc=ioctl(fd,RENKU_N150_MEDIA_QUERY,caps,sizeof(*caps));
	const int saved=errno;
	const int valid=rc==0
		&& caps->version==RENKU_N150_MEDIA_VERSION && caps->size==sizeof(*caps)
		&& caps->pci_identity==0x46d48086 && caps->pci_subsystem==0x80391e50
		&& caps->capabilities==required
		&& (subset ? caps->codecs==subset
			: (caps->codecs&codecs) && !(caps->codecs&~codecs))
		&& !caps->revision && !caps->reserved;
	if (!valid) {
		fprintf(stderr,"N150_VA_NEGOTIATION reason=%s rc=%d errno=%d requested=%u offered=%u\n",
			rc ? "ioctl":"capability",rc,rc ? saved:0,(unsigned)subset,(unsigned)caps->codecs);
		errno=saved;
	}
	return valid;
}

static void destroyRenku(VADisplayContextP display)
{
	VADriverContextP driver=display->pDriverContext;
	struct renku_va_transport* state=driver->native_dpy;
	close(state->fd);
	free(state);
	free(driver);
	free(display);
}

static VAStatus renkuDriverNames(VADisplayContextP display,char** names,unsigned* count)
{
	if (!names || !count || !*count) return VA_STATUS_ERROR_INVALID_PARAMETER;
	const struct renku_va_transport* state=display->pDriverContext->native_dpy;
	struct renku_n150_media_caps caps;
	if (!state || !renkuMediaCaps(state->fd,&caps,state->caps.codecs
		& (RENKU_N150_CODEC_AVC_IP_ONLY|RENKU_N150_CODEC_HCP_IP_ONLY))
		|| memcmp(&caps,&state->caps,sizeof(caps)))
		return VA_STATUS_ERROR_INVALID_DISPLAY;
	// Never select the unported Linux iHD implementation for this ABI.
	names[0]=strdup("renku_iHD");
	if (!names[0]) return VA_STATUS_ERROR_ALLOCATION_FAILED;
	*count=1;
	return VA_STATUS_SUCCESS;
}

static VADisplay getDisplay(int fd,uint32_t subset)
{
	if (fd<0) return NULL;
	const int copy=fcntl(fd,F_DUPFD_CLOEXEC,0);
	if (copy<0) return NULL;
	struct renku_n150_media_caps caps;
	if (!renkuMediaCaps(copy,&caps,subset)) { close(copy); return NULL; }
	struct renku_va_transport* state=calloc(1,sizeof(*state));
	if (!state) { close(copy); return NULL; }
	VADisplayContextP display=va_newDisplayContext();
	if (!display) { close(copy); free(state); return NULL; }
	VADriverContextP driver=va_newDriverContext(display);
	if (!driver) { close(copy); free(display); free(state); return NULL; }
	state->fd=copy; state->caps=caps;
	driver->native_dpy=state;
	driver->display_type=VA_DISPLAY_RENKU_N150;
	display->vaDestroy=destroyRenku;
	display->vaGetDriverNames=renkuDriverNames;
	return display;
}

VADisplay vaGetDisplayRenkuN150(int fd) { return getDisplay(fd,0); }
VADisplay vaGetDisplayRenkuN150IP(int fd) { return getDisplay(fd,RENKU_N150_CODEC_AVC_IP_ONLY); }
VADisplay vaGetDisplayRenkuN150HCP(int fd) { return getDisplay(fd,RENKU_N150_CODEC_HCP_IP_ONLY); }
