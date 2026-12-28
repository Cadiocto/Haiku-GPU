// SPDX-License-Identifier: MIT
// Compile the actual staged EGL open path with a duplicate and an unrelated
// same-device open. A foreign file must never be treated as this client.
#include "IrisNode.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fcntl.h>

namespace {
enum Mode { Ready, OpenFailed, NoId, Lost, NoVersion, NoName, WrongName,
	FailedCreate, MissingGetter, Replaced, Other, Cases } mode;
unsigned opens,closes,lookups,releases,creates,destroys,firstQueries;
struct Version { const char* name; } version;
using drmVersionPtr=Version*;
struct pipe_screen { int (*get_screen_fd)(pipe_screen*); void (*destroy)(pipe_screen*); };
int mock_open(const char* path,int flags) {
	assert(!strcmp(path,"/dev/misc/n150_render") && flags==(O_CLOEXEC|O_RDWR));
	assert(!opens++);
	return mode==OpenFailed ? -1:17;
}
int mock_close(int fd) { assert(fd==17 && !closes++); return 0; }
drmVersionPtr drmGetVersion(int fd) {
	assert(fd==17 && !lookups++);
	version.name=mode==NoName ? nullptr:mode==WrongName ? "xe":"i915";
	return mode==NoVersion ? nullptr:&version;
}
void drmFreeVersion(drmVersionPtr v) { assert(v==&version && !releases++); }
int screenFd(pipe_screen*) { return 18; }
void destroy(pipe_screen*) { assert(!destroys++); }
pipe_screen* iris_haiku_screen_create(int fd) {
	assert(fd==17 && !creates++);
	static pipe_screen s;
	s={mode==MissingGetter ? nullptr:screenFd,destroy};
	return mode==FailedCreate ? nullptr:&s;
}
#define open mock_open
#define close mock_close
#include "open.inc"
#undef open
#undef close
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...) {
	assert((fd==17 || fd==18) && op==DRM_HAIKU_IOCTL_DEVICE_INFO && !closes);
	va_list args;
	va_start(args,op);
	auto* p=va_arg(args,drm_haiku_device_info*);
	assert(va_arg(args,size_t)==sizeof(*p));
	va_end(args);
	if (mode==NoId) return -1;
	if (fd==17) ++firstQueries;
	const bool foreign=(mode==Other && fd==18) || (mode==Replaced && firstQueries==2);
	*p={128,2,0,0,2,0,0,0x8086,0x46d4,0x1e50,0x8039,0x030000,
		{uint32_t(foreign ? 72:71),1},{uint32_t(mode==Lost),0}};
	return 0;
}

int main() {
	for (unsigned i=0;i<Cases;++i) {
		mode=Mode(i);
		opens=closes=lookups=releases=creates=destroys=firstQueries=0;
		bool present=true,iris=true;
		auto* s=haiku_drm_screen_create(&present,&iris);
		assert(!present && iris==(mode==Ready) && bool(s)==iris);
		assert(opens==1 && closes==unsigned(mode!=OpenFailed));
		assert(lookups==unsigned(mode!=OpenFailed && mode!=NoId && mode!=Lost));
		assert(releases==unsigned(lookups && mode!=NoVersion));
		assert(creates==unsigned(mode==Ready || mode>=FailedCreate));
		assert(destroys==unsigned(mode>=MissingGetter));
	}
	puts("PASS private Haiku EGL single open, duplicated fd, 10 refusals and cleanup, GPU=NOT_RUN");
}
