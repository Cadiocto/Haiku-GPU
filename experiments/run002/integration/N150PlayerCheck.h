// SPDX-License-Identifier: MIT
// Called only by the explicit loader check, before any application, playlist,
// decoder or worker is constructed. Never asks a decoder to open a stream.
#ifndef N150_PLAYER_CHECK_H
#define N150_PLAYER_CHECK_H

#include <dlfcn.h>
#include <image.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static bool
n150PlayerImage(const void* symbol, const char* expected)
{
	Dl_info owner = {};
	struct stat actual, wanted;
	return symbol != NULL && dladdr(symbol, &owner) != 0 && owner.dli_fname != NULL
		&& stat(expected, &wanted) == 0 && S_ISREG(wanted.st_mode)
		&& stat(owner.dli_fname, &actual) == 0
		&& wanted.st_dev == actual.st_dev && wanted.st_ino == actual.st_ino;
}


static int
n150CheckPlayer()
{
	const char* kit = "/boot/system/data/n150-direct/lib/libmedia.so";
	const char* plugin = "/boot/system/data/n150-direct/ffmpeg";
	const char* player = "/boot/system/data/n150-direct/N150Player";
	void* claim = dlsym(RTLD_DEFAULT, "n150_player_claim_v2");
	void* route = dlsym(RTLD_DEFAULT, "n150_direct_plugin_path_v1");
	void* load = dlsym(RTLD_DEFAULT, "n150_direct_probe_plugin_v1");
	if (!n150PlayerImage(claim, player) || !n150PlayerImage(route, kit)
		|| !n150PlayerImage(load, kit))
		return 1;

	// An idle player must refuse the claim. Use direct (never auto-direct)
	// in this short-lived process, so a missing plugin cannot fall back.
	typedef int (*Claim)(void*, int64_t*);
	typedef const char* (*Path)();
	typedef image_id (*Load)();
	int64_t delay = 0;
	const char* path = reinterpret_cast<Path>(route)();
	if (path == NULL || strcmp(path, plugin) != 0
		|| reinterpret_cast<Claim>(claim)(NULL, &delay) != 0 || delay != 0
		|| setenv("RENKU_N150_PRIVATE_VA", "direct", 1) != 0)
		return 1;

	image_id image = reinterpret_cast<Load>(load)();
	if (image < B_OK)
		return 1;
	void* factory = NULL;
	const bool ok = get_image_symbol(image, "instantiate_plugin", B_SYMBOL_TYPE_TEXT,
		&factory) == B_OK && n150PlayerImage(factory, plugin);
	if (unload_add_on(image) != B_OK || !ok)
		return 1;
	puts("N150_PLAYER_LINK=PASS claim=idle kit=private ffmpeg=private factory=resolved "
		"unloaded=1 decoder=NOT_RUN GPU=NOT_RUN");
	return 0;
}
#endif
