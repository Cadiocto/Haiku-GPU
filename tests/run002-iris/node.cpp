// SPDX-License-Identifier: MIT
// Build against pinned drm_haiku.h and the staged export itself. Only
// the driver's private structures, EGL current context and ioctl are mocks.
#include "IrisNode.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>

struct pipe_screen { int (*get_screen_fd)(pipe_screen*); };
struct State { pipe_screen* screen; };
struct Ctx { State* st; };
struct EGLDisplayData { State* fscreen; };
struct TestDisplay { bool iris; EGLDisplayData* disp; };
struct _EGLContext { struct { TestDisplay* Display; } Resource; Ctx* ctx; };
static _EGLContext* current;
static _EGLContext* _eglGetCurrentContext() { return current; }
static _EGLContext* haiku_egl_context(_EGLContext* c) { return c; }
static TestDisplay* haiku_egl_display(TestDisplay* d) { return d; }
static drm_haiku_device_info v;
static bool fail;
static int queries;
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd==17 && op==DRM_HAIKU_IOCTL_DEVICE_INFO);
	++queries;
	va_list args;
	va_start(args,op);
	auto* out=va_arg(args,drm_haiku_device_info*);
	assert(va_arg(args,size_t)==sizeof(*out));
	va_end(args);
	if (fail) return -1;
	*out=v;
	return 0;
}
#define GALLIUM_IRIS 1
#include "export.inc"
extern "C" void (*testLookup(const char*))(void);

int main()
{
	static_assert(sizeof(drm_haiku_device_info)==44);
	static_assert(DRM_HAIKU_IOCTL_DEVICE_INFO==0x802c64f2u);
	v.minor=128;
	v.node_type=2;
	v.dev=2;
	v.vendor_id=0x8086;
	v.device_id=0x46d4;
	v.subvendor_id=0x1e50;
	v.subdevice_id=0x8039;
	v.class_code=0x030000;
	v.file_id[1]=1;
	assert(!testLookup("eglRenkuIrisCurrentDeviceV2"));
	auto query=reinterpret_cast<uint32_t (*)()>(testLookup("eglRenkuIrisCurrentDeviceV1"));
	assert(query==renku_iris_current_device_v1);
	pipe_screen screen{[](pipe_screen*) { return 17; }},foreign=screen;
	State st{&screen},display{&screen};
	Ctx c{&st};
	EGLDisplayData hgl{&display};
	TestDisplay d{false,&hgl};
	_EGLContext egl{{&d},&c};
	assert(!query());
	current=&egl;
	assert(!query());
	d.iris=true;
	st.screen=&foreign;
	assert(!query());
	st.screen=&screen;
	auto original=screen.get_screen_fd;
	screen.get_screen_fd=nullptr;
	assert(!query());
	screen.get_screen_fd=[](pipe_screen*) { return -1; };
	assert(!query() && !queries);
	screen.get_screen_fd=original;
	assert(query()==0x808646d4u && queries==1);
	fail=true;
	assert(!query() && queries==2);
	fail=false;
	auto reject=[&](auto& field) {
		const auto saved=field;
		field^=1;
		assert(!query());
		field=saved;
	};
	v.minor=127;
	assert(!query());
	v.minor=256;
	assert(!query());
	v.minor=128;
	reject(v.node_type); reject(v.domain); reject(v.bus);
	reject(v.dev); reject(v.func); reject(v.revision_id);
	reject(v.vendor_id); reject(v.device_id); reject(v.subvendor_id); reject(v.subdevice_id);
	reject(v.class_code); reject(v.file_id[1]); reject(v.reserved[0]); reject(v.reserved[1]);
	assert(query()==0x808646d4u && queries==19);
	puts("PASS DEVICE_INFO 44 bytes, current screen only, 16 bad records, missing context/driver/fd, 19 mock ioctls, hardware=0");
}
