// SPDX-License-Identifier: MIT
// Build against pinned drm_haiku.h and the staged export itself. Only
// the driver's private structures, EGL current context and ioctl are mocks.
#include "IrisNode.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>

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
static n150_gl::RcsReceipt stats;
static bool refused=false,swapFile=false;
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd==17);
	if (op==n150_gl::kQueryRcs) {
		va_list args;
		va_start(args,op);
		auto* out=va_arg(args,n150_gl::RcsReceipt*);
		assert(va_arg(args,size_t)==sizeof(*out));
		va_end(args);
		if (refused) return -1;
		*out=stats;
		if (swapFile) ++v.file_id[0];
		return 0;
	}
	assert(op==DRM_HAIKU_IOCTL_DEVICE_INFO);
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
	using namespace n150_gl;
	static_assert(kQueryRcs==0x803064f9u);
	auto receipt=reinterpret_cast<uint32_t (*)(void*,uint32_t)>(
		testLookup("eglRenkuIrisRcsReceiptV1"));
	assert(receipt==renku_iris_rcs_receipt_v1);
	v.file_id[0]=77;
	v.file_id[1]=0;
	stats={1,sizeof(stats),77,31,31,0,0};
	RcsReceipt out{};
	assert(!receipt(nullptr,sizeof(out)) && !receipt(&out,sizeof(out)-1));
	assert(receipt(&out,sizeof(out))==1 && out.openGeneration==77 && out.completed==31);
	refused=true;
	assert(!receipt(&out,sizeof(out)));
	refused=false;
	swapFile=true;
	assert(!receipt(&out,sizeof(out)));
	swapFile=false;
	assert(!receipt(&out,sizeof(out)));
	v.file_id[0]=77;
	for (unsigned i=0;i<6;++i) {
		auto invalid=stats;
		switch (i) {
			case 0: invalid.version=2; break;
			case 1: --invalid.bytes; break;
			case 2: invalid.openGeneration=0; break;
			case 3: invalid.faults=1; break;
			case 4: ++invalid.completed; break;
			case 5: invalid.resets=1; break;
		}
		const auto saved=stats;
		stats=invalid;
		assert(!receipt(&out,sizeof(out)));
		stats=saved;
	}
	st.screen=&foreign;
	assert(!receipt(&out,sizeof(out)));
	st.screen=&screen;
	RcsFrames tracker;
	for (unsigned i=0;i<2;++i) {
		if (i) { assert(!tracker.begin(stats)); ++stats.openGeneration; ++v.file_id[0]; }
		assert(tracker.begin(stats) && !tracker.begin(stats));
		for (unsigned f=0;f<16;++f) {
			stats.submitted+=2;
			stats.completed+=2;
			assert(receipt(&out,sizeof(out)) && tracker.accept(out));
		}
		assert(tracker.end() && !tracker.end());
	}
	assert(tracker.frames()==32);
	for (unsigned i=0;i<5;++i) {
		RcsFrames t;
		stats.submitted=stats.completed+2;
		assert(t.begin(stats));
		auto stale=stats;
		switch (i) {
			case 0: break;
			case 1: ++stale.submitted; break;
			case 2: ++stale.submitted; stale.completed+=2; break;
			case 3: ++stale.openGeneration; ++stale.submitted; stale.completed+=3; break;
			case 4: ++stale.resets; ++stale.submitted; stale.completed+=3; break;
		}
		assert(!t.accept(stale) && !t.end() && !t.frames());
	}
	puts("PASS RCS counter ABI 48 bytes, per-open query test, 32 modeled frames, 5 stale, 6 bad counters, GPU=NOT_RUN");
	puts("PASS DEVICE_INFO 44 bytes, current screen only, 16 bad records, missing context/driver/fd, mock ioctls, hardware=0");
}
