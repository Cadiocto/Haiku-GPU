// SPDX-License-Identifier: MIT
// Linux-only boundary for the linked helper, libva frontend and VLD DSO.
// All GPU operations except the two discovery requests abort this test.
#include <va/va.h>
extern "C" {
#include <libavcodec/codec.h>
}
#include "RenderMediaAbi.h"
#include "RenderMediaVld.h"
#include <cassert>
#include <cstddef>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <fcntl.h>
#include <dlfcn.h>
#include <unistd.h>

#define main queryMain
#include "query.cpp"
#undef main

using namespace discovery;
static_assert(mediaQuery == RENKU_N150_MEDIA_QUERY && RENKU_N150_MEDIA_VERSION == 1);
static_assert(sizeof(Caps) == sizeof(renku_n150_media_caps)
    && offsetof(Caps, features) == offsetof(renku_n150_media_caps, capabilities)
    && offsetof(Caps, codecs) == offsetof(renku_n150_media_caps, codecs)
    && offsetof(Caps, identity) == offsetof(renku_n150_media_caps, pci_identity)
    && offsetof(Caps, subsystem) == offsetof(renku_n150_media_caps, pci_subsystem));
static_assert((RENKU_N150_MEDIA_CONTEXTS|RENKU_N150_MEDIA_GPU_VM|RENKU_N150_MEDIA_RETIREMENT
    |RENKU_N150_MEDIA_DECODE) == 15);
static_assert(sizeof(Hardware) == sizeof(AVCodecHWConfig)
    && offsetof(Hardware, pixel) == offsetof(AVCodecHWConfig, pix_fmt)
    && offsetof(Hardware, methods) == offsetof(AVCodecHWConfig, methods)
    && offsetof(Hardware, device) == offsetof(AVCodecHWConfig, device_type)
    && AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX == 1);
static_assert(sizeof(Config) == sizeof(VAConfigAttrib)
    && offsetof(Config, value) == offsetof(VAConfigAttrib, value)
    && sizeof(Surface) == sizeof(VASurfaceAttrib)
    && offsetof(Surface, flags) == offsetof(VASurfaceAttrib, flags)
    && offsetof(Surface, value.type) == offsetof(VASurfaceAttrib, value.type)
    && offsetof(Surface, value.data.number) == offsetof(VASurfaceAttrib, value.value.i));
static_assert(vld == VAEntrypointVLD && VAConfigAttribRTFormat == 0
    && VA_RT_FORMAT_YUV420 == 1 && VA_RT_FORMAT_YUV420_10 == 256
    && VAGenericValueTypeInteger == 1 && VA_SURFACE_ATTRIB_GETTABLE == 1
    && VA_SURFACE_ATTRIB_SETTABLE == 2 && VA_SURFACE_ATTRIB_MEM_TYPE_VA == 1
    && VASurfaceAttribPixelFormat == 1 && VASurfaceAttribMinWidth == 2
    && VASurfaceAttribMaxWidth == 3 && VASurfaceAttribMinHeight == 4
    && VASurfaceAttribMaxHeight == 5 && VASurfaceAttribMemoryType == 6
    && VA_FOURCC_NV12 == nv12 && VA_FOURCC_P010 == p010);
static_assert(formats[0].profile == VAProfileH264High && formats[0].codec == RENKU_N150_CODEC_H264
    && formats[1].profile == VAProfileHEVCMain && formats[1].codec == RENKU_N150_CODEC_HEVC
    && formats[2].profile == VAProfileVP9Profile0 && formats[2].codec == RENKU_N150_CODEC_VP9
    && formats[3].profile == VAProfileAV1Profile0 && formats[3].codec == RENKU_N150_CODEC_AV1
    && formats[4].profile == VAProfileHEVCMain10 && formats[4].codec == RENKU_N150_CODEC_HEVC
    && formats[5].profile == VAProfileVP9Profile2 && formats[5].codec == RENKU_N150_CODEC_VP9
    && formats[6].profile == VAProfileAV1Profile0 && formats[6].codec == RENKU_N150_CODEC_AV1);

namespace {
unsigned queries, limitsCalls, loads, opens;
bool test(const char* name) { return !strcmp(getenv("QUERY_CASE"), name); }
}

extern "C" int __real_open(const char*, int, ...);
extern "C" int __wrap_open(const char* path, int flags, ...)
{
    assert(!strcmp(path, "/dev/misc/n150_render") && flags == (O_RDWR|O_CLOEXEC));
    ++opens;
    return test("absent") ? -1 : __real_open("/dev/null", flags);
}
extern "C" void* __real_dlopen(const char*, int);
extern "C" void* __wrap_dlopen(const char* path, int flags)
{
    assert(!strcmp(path, VA_WORKER) || !strcmp(path, VA_DRIVER));
    ++loads;
    return __real_dlopen(path, flags);
}
extern "C" int __wrap_ioctl(int fd, unsigned long op, ...)
{
    assert(fd >= 0);
    va_list ap;
    va_start(ap, op);
    auto* out = va_arg(ap, void*);
    const size_t size = va_arg(ap, size_t);
    va_end(ap);
    if (op == RENKU_N150_MEDIA_QUERY) {
        ++queries;
        const Caps request = {1, sizeof(Caps), 0, 0, 0, 0, 0, 0};
        assert(size == sizeof(Caps) && !memcmp(out, &request, size));
        if (test("denied")) return -1;
        if (test("zero")) return 0;
        Caps caps{1, 32, 0x46d48086, 0x80391e50, 15, 15, 0, 0};
        if (test("features")) caps.features = 7;
        if (test("wrong-card")) caps.identity = 0x12348086;
        if (test("unknown")) caps.codecs = 16;
        if (test("reserved")) caps.reserved = 1;
        if (test("av18") || test("av110")) caps.codecs = 8;
        if (test("hevc10")) caps.codecs = 2;
        if (test("vp98")) caps.codecs = 4;
        if (test("h264") || test("baseline")) caps.codecs = 1;
        if (test("lost") && limitsCalls) caps.codecs = 0;
        memcpy(out, &caps, size);
        return 0;
    }
    assert(op == RENKU_N150_MEDIA_VLD && size == sizeof(renku_vld_control));
    auto& q = *static_cast<renku_vld_control*>(out);
    assert(q.in.op == RENKU_VLD_LIMITS && q.in.abi == RENKU_VLD_ABI
        && q.in.size == sizeof(q) && !q.in.owner && !q.in.context && !q.in.count && !q.in.bytes);
    ++limitsCalls;
    q.out.owner = 17;
    q.out.result = RENKU_VLD_OK;
    q.out.max_width = 4096;
    q.out.max_height = 2304;
    q.out.profiles = RENKU_AVC_HIGH | RENKU_HEVC_MAIN | RENKU_HEVC_MAIN10
        | RENKU_VP9_0 | RENKU_VP9_2 | RENKU_AV1_MAIN | RENKU_AV1_MAIN10;
    if (test("av18")) q.out.profiles = RENKU_AV1_MAIN;
    if (test("av110")) q.out.profiles = RENKU_AV1_MAIN10;
    if (test("hevc10")) q.out.profiles = RENKU_HEVC_MAIN10;
    if (test("vp98")) q.out.profiles = RENKU_VP9_0;
    if (test("h264")) q.out.profiles = RENKU_AVC_HIGH;
    if (test("baseline")) q.out.profiles = RENKU_AVC_BASE;
    if (test("subset-idr")) q.out.profiles = RENKU_AVC_HIGH_IDR;
    return 0;
}

int main(int argc, char** argv)
{
    assert(getenv("QUERY_CASE"));
    int rc = queryMain(argc, argv);
    printf("HOST queries=%u limits=%u opens=%u loads=%u\n", queries, limitsCalls, opens, loads);
    if (test("zero") || test("features") || test("wrong-card") || test("unknown")
        || test("reserved") || test("denied"))
        assert(!loads && queries == 1 && !limitsCalls);
    if (test("absent")) assert(!loads && !queries && !limitsCalls);
    if (test("link")) assert(loads == 2 && !opens && !queries && !limitsCalls);
    if (test("strict")) assert(!limitsCalls && queries == 1);
    if (test("usage")) assert(!loads && !opens);
    assert(limitsCalls <= 1);
    return rc;
}
