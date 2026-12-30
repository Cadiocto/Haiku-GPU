// SPDX-License-Identifier: MIT
#include <cassert>
#include <cstring>
#include <cstdlib>

typedef int image_id;
static const int B_OK = 0;
struct entry_ref {
	int id;
	bool operator==(const entry_ref& other) const { return id == other.id; }
};
static bool registered = true;
static int privateResult = 1;
static int privateCalls = 0;
static int originalCalls = 0;
static int
get_ref_for_path(const char* path, entry_ref* ref)
{
	assert(!strcmp(path, "/boot/system/add-ons/media/plugins/ffmpeg"));
	ref->id = 4;
	return registered ? B_OK : -1;
}

static image_id
load_add_on(const char* path)
{
	if (!strcmp(path, "/boot/system/data/n150-direct/ffmpeg")) {
		++privateCalls;
		return privateResult;
	}
	assert(!strcmp(path, "original"));
	++originalCalls;
	return 2;
}

#include "N150PrivatePlugin.h"

int
main()
{
	unsetenv("RENKU_N150_PRIVATE_VA");
	assert(n150LoadRegisteredPlugin({4}, "original") == 2);
	setenv("RENKU_N150_PRIVATE_VA", "1", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 2);
	setenv("RENKU_N150_PRIVATE_VA", "auto-direct", 1);
	assert(n150LoadRegisteredPlugin({5}, "original") == 2);
	registered = false;
	assert(n150LoadRegisteredPlugin({4}, "original") == 2);
	registered = true;
	assert(n150LoadRegisteredPlugin({4}, "original") == 1);
	setenv("RENKU_N150_PRIVATE_VA", "renku-ip", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 1);
	setenv("RENKU_N150_PRIVATE_VA", "renku-hcp", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 1);
	assert(n150LoadRegisteredPlugin({5}, "original") == 2);
	privateResult = -1;
	assert(n150LoadRegisteredPlugin({4}, "original") == 2);
	setenv("RENKU_N150_PRIVATE_VA", "renku-ip", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 2);
	setenv("RENKU_N150_PRIVATE_VA", "auto-direct", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 2);
	setenv("RENKU_N150_PRIVATE_VA", "direct", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == -1);
	assert(originalCalls == 8 && privateCalls == 7);
	setenv("RENKU_N150_PRIVATE_VA", "renku-ip-copy", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 2);
	privateResult = 1;
	setenv("RENKU_N150_PRIVATE_VA", "renku-hcp-copy", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 1);
	assert(originalCalls == 9 && privateCalls == 9);
	setenv("RENKU_N150_PRIVATE_VA", "renku-vp9-8-copy", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 1);
	setenv("RENKU_N150_PRIVATE_VA", "renku-vp9-10-copy", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 1);
	setenv("RENKU_N150_PRIVATE_VA", "renku-vp9-copy", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 2);
	assert(originalCalls == 10 && privateCalls == 11);
	setenv("RENKU_N150_PRIVATE_VA", "renku-ip-minute", 1);
	assert(n150LoadRegisteredPlugin({4}, "original") == 1);
	privateResult = -1;
	assert(n150LoadRegisteredPlugin({4}, "original") == -1);
	assert(originalCalls == 10 && privateCalls == 13);
}
