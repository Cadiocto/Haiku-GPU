// SPDX-License-Identifier: MIT
// Optional process-local check. Never installed into PATH, Media Kit or
// a boot script. No display, device open, engine or decoding.
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define VA_ROOT "/boot/system/data/n150-va/"
#define VA_WORKER VA_ROOT "n150-va-worker.so"
#define VA_DRIVER "/boot/system/add-ons/va/renku_iHD_drv_video.so"

static void* checked(void* handle, const char* symbol, const char* expected)
{
    void* address = dlsym(handle, symbol);
    Dl_info info = {};
    struct stat wanted, actual;
    if (!address || !dladdr(address, &info) || !info.dli_fname
        || stat(expected, &wanted) != 0 || stat(info.dli_fname, &actual) != 0
        || actual.st_dev != wanted.st_dev || actual.st_ino != wanted.st_ino) {
        fprintf(stderr, "wrong or missing VA dependency %s (%s)\n", symbol, expected);
        return NULL;
    }
    printf("%s %s\n", symbol, info.dli_fname);
    return address;
}

int main()
{
    if (getuid() != geteuid() || getgid() != getegid())
        return 1;
    void* worker = dlopen(VA_WORKER, RTLD_NOW | RTLD_LOCAL);
    if (!worker) {
        fprintf(stderr, "VA worker unavailable (%s)\n", dlerror());
        return 1;
    }
    typedef int (*Stage)(void*, size_t, const void*, size_t, int);
    Stage stage = reinterpret_cast<Stage>(checked(worker, "n150_va_stage_bitmap_v1", VA_WORKER));
    bool ok = stage && checked(worker, "vaGetDisplayRenkuN150", VA_ROOT "libva.so.2")
        && checked(worker, "avcodec_is_open", VA_ROOT "libavcodec.so.60")
        && checked(worker, "av_rescale", VA_ROOT "libavutil.so.58");
    const unsigned char src[] = {7, 42, 70, 255};
    unsigned char dst[sizeof(src)] = {};
    if (ok) {
        ok = stage(dst, sizeof(dst), src, sizeof(src), 0) == 1
            && memcmp(dst, src, sizeof(src)) == 0
            && stage(dst, sizeof(dst), src, sizeof(src)-1, 0) == 0;
    }
    void* driver = ok ? dlopen(VA_DRIVER, RTLD_NOW | RTLD_LOCAL) : NULL;
    ok = ok && driver && checked(driver, "__vaDriverInit_1_22", VA_DRIVER);
    if (driver && dlclose(driver) != 0)
        ok = false;
    if (dlclose(worker) != 0)
        ok = false;
    printf("N150_VA_LINK=%s GPU=NOT_RUN\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}
