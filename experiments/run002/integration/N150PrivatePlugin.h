// SPDX-License-Identifier: MIT
// Included only in the experimental player's application-local Media Kit.
// Preserve the system registry order and identity. Replace only the registered
// system ffmpeg image, never an unrelated reader, codec or user add-on.
#ifndef N150_PRIVATE_PLUGIN_H
#define N150_PRIVATE_PLUGIN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" __attribute__((visibility("default"))) const char*
n150_direct_plugin_path_v1()
{
	return "/boot/system/data/n150-direct/ffmpeg";
}

static image_id
n150LoadRegisteredPlugin(const entry_ref& ref, const char* original, bool probe = false)
{
	const char* mode = getenv("RENKU_N150_PRIVATE_VA");
	const bool automatic = mode != NULL && (strcmp(mode, "auto-direct") == 0
		|| strcmp(mode, "renku-ip") == 0 || strcmp(mode, "renku-hcp") == 0
		|| strcmp(mode, "renku-vp9-8-copy") == 0 || strcmp(mode, "renku-vp9-10-copy") == 0
		|| strcmp(mode, "renku-ip-copy") == 0 || strcmp(mode, "renku-hcp-copy") == 0);
	entry_ref ffmpeg;
	if ((automatic || (mode != NULL && (strcmp(mode, "direct") == 0
		|| strcmp(mode, "renku-ip-minute") == 0)))
		&& get_ref_for_path("/boot/system/add-ons/media/plugins/ffmpeg",
			&ffmpeg) == B_OK && ref == ffmpeg) {
		image_id image = load_add_on(n150_direct_plugin_path_v1());
		if (image >= B_OK || !automatic || probe)
			return image;
		// The requested image never loaded, so no codec has run yet.
		// A user-selected external VA device remains a separate route.
		image_id system = load_add_on(original);
		const char* fallback = system < B_OK ? "failed"
			: (getenv("RENKU_N150_VAAPI_DEVICE") ? "external" : "software");
		fprintf(stderr, "N150Player private_ffmpeg=%ld fallback=%s system_image=%ld\n",
			(long)image, fallback, (long)system);
		return system;
	}
	return probe ? -1 : load_add_on(original);
}

// The loader probe uses exactly the registered system entry and the
// production route. It returns an image owned by its caller or a refusal.
extern "C" __attribute__((visibility("default"))) image_id
n150_direct_probe_plugin_v1()
{
	const char* registered = "/boot/system/add-ons/media/plugins/ffmpeg";
	entry_ref ref;
	if (get_ref_for_path(registered, &ref) != B_OK)
		return -1;
	return n150LoadRegisteredPlugin(ref, registered, true);
}
#endif
