// SPDX-License-Identifier: MIT
// Fixed Intel scanout. RenkuOS app_server owns logical rotation.
#include <Accelerant.h>
#include <Drivers.h>
#include <OS.h>
#include <compute_display_timing.h>
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "intel_extreme.h"
#include "N150Panel.h"

static int sFD = -1;
static bool sClone;
static area_id sArea = -1;
static display_mode sMode;
static frame_buffer_config sConfig;

static status_t
panel_init(int fd)
{
	if (sArea >= 0)
		return B_BUSY;
	display_mode mode = {};
	mode.virtual_width = 1200;
	mode.virtual_height = 1920;
	mode.space = B_RGB32;
	// Nominal metadata for app_server only. Never sent to a PLL or the panel.
	if (compute_display_timing(1200, 1920, 60, false, &mode.timing) != B_OK)
		return B_ERROR;
	n150_mapping map = {};
	if (ioctl(fd, N150_CLONE_PANEL, &map, sizeof(map)) != 0)
		return B_ERROR;
	area_info info;
	if (get_area_info(map.area, &info) != B_OK || info.address == NULL
		|| map.stride < 4800 || map.stride > 32768 || (map.stride & 63)
		|| info.size < (size_t)map.stride * 1920) {
		delete_area(map.area);
		return B_BAD_DATA;
	}
	sFD = fd;
	sArea = map.area;
	sConfig.frame_buffer = info.address;
	sConfig.frame_buffer_dma = NULL;
	sConfig.bytes_per_row = map.stride;
	sMode = mode;
	return B_OK;
}

static void
panel_uninit()
{
	if (sArea >= 0)
		delete_area(sArea);
	if (sClone && sFD >= 0)
		close(sFD);
	sClone = false;
	sArea = -1;
	sFD = -1;
	memset(&sConfig, 0, sizeof(sConfig));
}

static ssize_t panel_clone_size() { return B_PATH_NAME_LENGTH; }
static void
panel_clone_info(void* name)
{
	memset(name, 0, B_PATH_NAME_LENGTH);
	ioctl(sFD, INTEL_GET_DEVICE_NAME, name, B_PATH_NAME_LENGTH);
}

static status_t
panel_clone(void* name)
{
	char path[B_PATH_NAME_LENGTH] = "/dev/";
	if (!name || strncmp((const char*)name, "graphics/intel_extreme_", 23)
		|| !memchr(name, 0, B_PATH_NAME_LENGTH) || strstr((const char*)name, "..")
		|| strlcat(path, (const char*)name, sizeof(path)) >= sizeof(path))
		return B_BAD_VALUE;
	int fd = open(path, O_RDWR);
	if (fd < 0)
		return B_ERROR;
	status_t result = panel_init(fd);
	if (result != B_OK)
		close(fd);
	else
		sClone = true;
	return result;
}

static status_t
panel_info(accelerant_device_info* info)
{
	if (!info)
		return B_BAD_VALUE;
	memset(info, 0, sizeof(*info));
	info->version = B_ACCELERANT_VERSION;
	strcpy(info->name, "Intel");
	strcpy(info->chipset, "Alder Lake-N GOP");
	info->memory = sConfig.bytes_per_row * 1920;
	return B_OK;
}

static sem_id panel_retrace() { return -1; }
static uint32 panel_count() { return sArea >= 0 ? 1 : 0; }

static status_t
panel_mode(display_mode* mode)
{
	if (!mode || sArea < 0)
		return B_BAD_VALUE;
	*mode = sMode;
	return B_OK;
}

static status_t
panel_set(display_mode* mode)
{
	if (!mode || mode->space != B_RGB32 || mode->virtual_width != 1200
		|| mode->virtual_height != 1920 || mode->h_display_start || mode->v_display_start
		|| mode->timing.h_display != 1200 || mode->timing.v_display != 1920
		|| mode->timing.pixel_clock != sMode.timing.pixel_clock)
		return B_BAD_VALUE;
	return panel_mode(mode);
}

static status_t
panel_config(frame_buffer_config* config)
{
	if (!config || sArea < 0)
		return B_BAD_VALUE;
	*config = sConfig;
	return B_OK;
}

static status_t
panel_clock(display_mode* mode, uint32* low, uint32* high)
{
	if (!mode || sArea < 0)
		return B_BAD_VALUE;
	if (low)
		*low = sMode.timing.pixel_clock;
	if (high)
		*high = sMode.timing.pixel_clock;
	return B_OK;
}

extern "C" void*
get_accelerant_hook(uint32 feature, void*)
{
	switch (feature) {
		case B_INIT_ACCELERANT: return (void*)panel_init;
		case B_UNINIT_ACCELERANT: return (void*)panel_uninit;
		case B_CLONE_ACCELERANT: return (void*)panel_clone;
		case B_ACCELERANT_CLONE_INFO_SIZE: return (void*)panel_clone_size;
		case B_GET_ACCELERANT_CLONE_INFO: return (void*)panel_clone_info;
		case B_GET_ACCELERANT_DEVICE_INFO: return (void*)panel_info;
		case B_ACCELERANT_RETRACE_SEMAPHORE: return (void*)panel_retrace;
		case B_ACCELERANT_MODE_COUNT: return (void*)panel_count;
		case B_GET_PREFERRED_DISPLAY_MODE:
		case B_GET_DISPLAY_MODE:
		case B_GET_MODE_LIST: return (void*)panel_mode;
		case B_SET_DISPLAY_MODE: return (void*)panel_set;
		case B_GET_FRAME_BUFFER_CONFIG: return (void*)panel_config;
		case B_GET_PIXEL_CLOCK_LIMITS: return (void*)panel_clock;
		default: return NULL;
	}
}
