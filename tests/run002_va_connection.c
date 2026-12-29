// SPDX-License-Identifier: MIT
// Use the pinned FFmpeg dispatcher, with no user device opened.
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <libavutil/hwcontext.h>
#include <va/va_renku.h>

static int opened = -1;
static int route;
static const char node[] = "/dev/misc/n150_render";

int __wrap_avpriv_open(const char* path, int flags, ...)
{
    assert(opened < 0 && !strcmp(path, node) && flags == O_RDWR);
    opened = open("/dev/null", O_RDWR);
    assert(opened >= 0);
    return opened;
}
VADisplay __wrap_vaGetDisplayRenkuN150(int fd)
{
    assert(!route && fd == opened && fcntl(fd, F_GETFD) >= 0);
    route = 1;
    return NULL;
}
VADisplay __wrap_vaGetDisplayRenkuN150IP(int fd)
{
    assert(!route && fd == opened && fcntl(fd, F_GETFD) >= 0);
    route = 2;
    return NULL;
}

VADisplay __wrap_vaGetDisplayRenkuN150HCP(int fd)
{
    assert(!route && fd == opened && fcntl(fd, F_GETFD) >= 0);
    route = 3;
    return NULL;
}

static void check(const char* name, const char* path, int driver, int expected)
{
    AVBufferRef* device = NULL;
    AVDictionary* options = NULL;
    opened = -1;
    route = 0;
    if (name)
        assert(!av_dict_set(&options, "connection_type", name, 0));
    if (driver)
        assert(!av_dict_set(&options, "driver", "iHD", 0));
    int result = av_hwdevice_ctx_create(&device, AV_HWDEVICE_TYPE_VAAPI, path, options, 0);
    av_dict_free(&options);
    assert(!device && route == expected);
    if (expected) {
        assert(result == AVERROR(ENODEV) && opened >= 0);
        assert(fcntl(opened, F_GETFD) == -1 && errno == EBADF);
    } else {
        assert(result == AVERROR(EINVAL) && opened < 0);
    }
}

int main(void)
{
    check(NULL, node, 0, 1);
    check("renku", node, 0, 1);
    check("renku-ip", node, 0, 2);
    check("renku-hcp", node, 0, 3);
    const char* routes[] = {"renku", "renku-ip", "renku-hcp"};
    for (int i = 0; i < 3; ++i) {
        const char* name = routes[i];
        check(name, NULL, 0, 0);
        check(name, "/dev/null", 0, 0);
        check(name, node, 1, 0);
    }
    puts("PASS pinned FFmpeg VA connection regular=2 ip=1 hcp=1 refused=9 closed=4 VCS=NOT_RUN");
    return 0;
}
