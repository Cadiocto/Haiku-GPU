// SPDX-License-Identifier: MIT
// Optional process-local check. Never installed into PATH, Media Kit or
// a boot script. Link and query remain discovery-only. A separate
// explicitly selected --decode process hosts the Media Kit worker.
#include <stddef.h> // NULL is used by the inline C++ ioctl wrapper in unistd.h.
#include <fcntl.h>
#include <stdint.h>
#include <sys/ioctl.h>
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

static int linkCheck()
{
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

namespace discovery {
// This single-file Jam application has no FFmpeg or libva development
// package in its include path. Narrow x86_64 C ABI views are checked
// against the native wire, VA 1.22 and FFmpeg headers by the host test.
struct Caps {
    uint32_t version, size, identity, subsystem, features, codecs, revision, reserved;
};
struct Config { int type; uint32_t value; };
struct Surface {
    int type;
    uint32_t flags;
    struct { int type; union { int32_t number; void* pointer; } data; } value;
};
struct Hardware { int pixel, methods, device; };
static_assert(sizeof(Caps)==32 && sizeof(Config)==8 && sizeof(Surface)==24
    && sizeof(Hardware)==12, "invalid x86_64 discovery ABI");

constexpr uint32_t mediaQuery = 0x4e150020;
constexpr unsigned nv12 = 0x3231564e, p010 = 0x30313050;
constexpr int vld = 1;
struct Format {
    const char* decoder;
    const char* label;
    unsigned codec;
    int profile;
    unsigned target;
};
constexpr Format formats[] = {
    {"h264", "High",      1,  7, 1},
    {"hevc", "Main",      2, 17, 1},
    {"vp9",  "Profile0",  4, 19, 1},
    {"av1",  "Main",      8, 32, 1},
    {"hevc", "Main10",    2, 18, 256},
    {"vp9",  "Profile2",  4, 21, 256},
    {"av1",  "Main",      8, 32, 256}
};
constexpr unsigned count = sizeof(formats)/sizeof(formats[0]);
struct Row { const char* result; unsigned width, height; };
struct Report {
    Row rows[count];
    unsigned advertised;
    const char* error;
};

struct Api {
    unsigned (*codecVersion)();
    unsigned (*utilVersion)();
    const void* (*find)(const char*);
    const Hardware* (*hardware)(const void*, int);
    int (*device)(const char*);
    int (*pixel)(const char*);
    void* (*display)(int);
    int (*initialize)(void*, int*, int*);
    int (*terminate)(void*);
    const char* (*vendor)(void*);
    int (*maxProfiles)(void*);
    int (*maxEntries)(void*);
    int (*profiles)(void*, int*, int*);
    int (*entries)(void*, int, int*, int*);
    int (*attributes)(void*, int, int, Config*, int);
    int (*create)(void*, int, int, Config*, int, unsigned*);
    int (*surfaces)(void*, unsigned, Surface*, unsigned*);
    int (*destroy)(void*, unsigned);

    bool load(void* worker)
    {
#define RESOLVE(field, name, file) \
        field = reinterpret_cast<decltype(field)>(checked(worker, name, VA_ROOT file)); \
        if (!field) return false
        RESOLVE(codecVersion, "avcodec_version", "libavcodec.so.60");
        RESOLVE(utilVersion, "avutil_version", "libavutil.so.58");
        RESOLVE(find, "avcodec_find_decoder_by_name", "libavcodec.so.60");
        RESOLVE(hardware, "avcodec_get_hw_config", "libavcodec.so.60");
        RESOLVE(device, "av_hwdevice_find_type_by_name", "libavutil.so.58");
        RESOLVE(pixel, "av_get_pix_fmt", "libavutil.so.58");
        RESOLVE(display, "vaGetDisplayRenkuN150", "libva.so.2");
        RESOLVE(initialize, "vaInitialize", "libva.so.2");
        RESOLVE(terminate, "vaTerminate", "libva.so.2");
        RESOLVE(vendor, "vaQueryVendorString", "libva.so.2");
        RESOLVE(maxProfiles, "vaMaxNumProfiles", "libva.so.2");
        RESOLVE(maxEntries, "vaMaxNumEntrypoints", "libva.so.2");
        RESOLVE(profiles, "vaQueryConfigProfiles", "libva.so.2");
        RESOLVE(entries, "vaQueryConfigEntrypoints", "libva.so.2");
        RESOLVE(attributes, "vaGetConfigAttributes", "libva.so.2");
        RESOLVE(create, "vaCreateConfig", "libva.so.2");
        RESOLVE(surfaces, "vaQuerySurfaceAttributes", "libva.so.2");
        RESOLVE(destroy, "vaDestroyConfig", "libva.so.2");
#undef RESOLVE
        return true;
    }
};

static bool readCaps(int fd, Caps& out)
{
    out = {};
    out.version = 1;
    out.size = sizeof(out);
    return ioctl(fd, mediaQuery, &out, sizeof(out)) == 0;
}

static const char* gate(const Caps& caps)
{
    if (caps.version != 1 || caps.size != sizeof(Caps) || caps.revision || caps.reserved
        || (caps.features & ~15u) || (caps.codecs & ~15u))
        return "BAD_ABI";
    // A BCS-only owner returns a zero-filled payload after the two header words.
    if (!caps.identity && !caps.subsystem && !caps.features && !caps.codecs)
        return "NO_CODECS";
    if (caps.identity != 0x46d48086 || caps.subsystem != 0x80391e50)
        return "WRONG_DEVICE";
    if (!caps.codecs) return "NO_CODECS";
    return caps.features == 15 ? NULL : "NO_MEDIA_OWNER";
}

static bool codecReady(const Api& api, const Format& f, int device, int pixel)
{
    const void* decoder = api.find(f.decoder);
    if (!decoder) return false;
    for (int i=0; i<32; ++i) {
        const auto* raw = api.hardware(decoder, i);
        if (!raw) break;
        Hardware value;
        memcpy(&value, raw, sizeof(value));
        if (value.device == device && value.pixel == pixel && (value.methods & 1))
            return true;
    }
    return false;
}

// Only the pinned driver's six VLD surface attributes. Never fall back
// to creating a surface/context if a bound or the FOURCC is missing.
static bool limits(const Surface* a, unsigned n, unsigned format, Row& row)
{
    unsigned values[7] = {};
    if (n != 6) return false;
    for (unsigned i=0; i<n; ++i) {
        const int type = a[i].type;
        if (type < 1 || type > 6 || values[type] || a[i].value.type != 1
            || a[i].value.data.number <= 0
            || a[i].flags != ((type == 1 || type == 6) ? 3u : 1u))
            return false;
        values[type] = unsigned(a[i].value.data.number);
    }
    if (values[1] != format || values[6] != 1 || values[2] != 16 || values[4] != 16
        || values[3] < 16 || values[5] < 16 || values[3] > 8192 || values[5] > 8192)
        return false;
    row.width = values[3];
    row.height = values[5];
    return true;
}

static const char* scan(const Api& api, void* display, unsigned mask, Report& result)
{
    const char* vendor = api.vendor(display);
    if (!vendor || strcmp(vendor, "RenkuOS N150 native VLD")) return "WRONG_VENDOR";
    const int device = api.device("vaapi");
    const int pixel = api.pixel("vaapi");
    if (device <= 0 || pixel < 0) return "NO_FFMPEG_VA";
    int profiles[8] = {}, n = 0;
    if (api.maxProfiles(display) != 8 || api.maxEntries(display) != 1
        || api.profiles(display, profiles, &n) || n <= 0 || n > 8)
        return "BAD_PROFILE_LIST";
    unsigned seen = 0;
    for (int i=0; i<n; ++i) {
        const int p = profiles[i];
        for (int j=0; j<i; ++j) if (p == profiles[j]) return "DUPLICATE_PROFILE";
        unsigned codec = (p == 6 || p == 13) ? 1u : 0u; // H.264 Main and constrained baseline
        for (const auto& f : formats) if (f.profile == p) codec = f.codec;
        if (!codec) return "UNKNOWN_PROFILE";
        seen |= codec;
    }
    if (seen != mask) return "STALE_CODECS";
    for (unsigned i=0; i<count; ++i) {
        const auto& f = formats[i];
        auto& row = result.rows[i];
        row.result = "NO_CODEC";
        if (!(mask & f.codec)) continue;
        row.result = "NO_PROFILE";
        bool listed = false;
        for (int j=0; j<n; ++j) listed |= profiles[j] == f.profile;
        if (!listed) continue;
        row.result = "NO_FFMPEG_CONFIG";
        if (!codecReady(api, f, device, pixel)) continue;
        int entry = 0, entries = 0;
        if (api.entries(display, f.profile, &entry, &entries) || entries != 1 || entry != vld)
            return "BAD_ENTRYPOINT";
        Config attr = {0, 0xffffffffu};
        if (api.attributes(display, f.profile, vld, &attr, 1) || attr.type || !attr.value
            || (attr.value & ~257u)) return "BAD_RT_FORMAT";
        row.result = "NO_RT_FORMAT";
        if (!(attr.value & f.target)) continue;
        attr.value = f.target;
        unsigned config = 0xffffffffu;
        if (api.create(display, f.profile, vld, &attr, 1, &config)
            || config == 0xffffffffu) return "CONFIG_FAILED";
        Surface attributes[8] = {};
        unsigned size = 8;
        const bool valid = !api.surfaces(display, config, attributes, &size)
            && limits(attributes, size, f.target == 1 ? nv12 : p010, row);
        if (api.destroy(display, config)) return "DESTROY_FAILED";
        if (!valid) return "BAD_SURFACE_LIMITS";
        row.result = "ADVERTISED";
        ++result.advertised;
    }
    return NULL;
}

static const char* query(int fd, const Caps& caps, const Api& api, Report& report)
{
    if (const char* reason = gate(caps)) return reason;
    if ((api.codecVersion() >> 16) != 60 || (api.utilVersion() >> 16) != 58)
        return "WRONG_FFMPEG";
    void* display = api.display(fd);
    if (!display) return "DISPLAY_FAILED";
    int major = 0, minor = 0;
    const char* error = "INIT_FAILED";
    if (api.initialize(display, &major, &minor) == 0) {
        error = major == 1 && minor == 22 ? scan(api, display, caps.codecs, report)
                                         : "WRONG_VA_ABI";
    }
    if (api.terminate(display)) return "TERMINATE_FAILED";
    Caps after;
    if (!readCaps(fd, after) || memcmp(&caps, &after, sizeof(after))) return "STALE_DEVICE";
    return error;
}

static int printReport(const Report& report)
{
    const unsigned found = report.error ? 0 : report.advertised;
    for (unsigned i=0; i<count; ++i) {
        const auto& f = formats[i];
        const auto& row = report.rows[i];
        printf("N150_VA_PROFILE codec=%s profile=%s depth=%u format=%s status=%s max=%ux%u\n",
            f.decoder, f.label, f.target == 1 ? 8u : 10u, f.target == 1 ? "NV12" : "P010",
            report.error ? report.error : row.result,
            report.error ? 0 : row.width, report.error ? 0 : row.height);
    }
    printf("N150_VA_QUERY=%s advertised=%u/7 SUBMITTED=0 VCS=NOT_RUN\n",
        report.error ? report.error : found == count ? "ADVERTISED" : "PARTIAL", found);
    if (report.error && strcmp(report.error, "NO_CODECS") && strcmp(report.error, "NO_MEDIA_OWNER"))
        return 1;
    return found == count ? 0 : 2;
}

static int run()
{
    Report result = {};
    const int fd = open("/dev/misc/n150_render", O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        result.error = "OPEN_FAILED";
        return printReport(result);
    }
    Caps caps;
    result.error = readCaps(fd, caps) ? gate(caps) : "QUERY_FAILED";
    if (!result.error) {
        void* worker = dlopen(VA_WORKER, RTLD_NOW | RTLD_LOCAL);
        Api api = {};
        result.error = worker && api.load(worker) ? query(fd, caps, api, result) : "LOAD_FAILED";
        if (worker && dlclose(worker)) result.error = "UNLOAD_FAILED";
    }
    if (close(fd)) result.error = "CLOSE_FAILED";
    return printReport(result);
}
}

// May consume a compressed stream only through the private process mode.
// Resolve dependency identities before entering the worker. Never load a
// private FFmpeg library into MediaPlayer or a Media Kit service.
static int decodeStream()
{
    void* worker = dlopen(VA_WORKER, RTLD_NOW | RTLD_LOCAL);
    if (!worker) return 1;
    discovery::Api api = {};
    typedef int (*Serve)();
    auto serve = reinterpret_cast<Serve>(checked(worker, "n150_va_decode_stream_v1", VA_WORKER));
    int status = 1;
    if (serve && api.load(worker) && (api.codecVersion() >> 16) == 60
        && (api.utilVersion() >> 16) == 58)
        status = serve();
    return dlclose(worker) == 0 ? status : 1;
}

int main(int argc, char** argv)
{
    if (getuid() != geteuid() || getgid() != getegid()) return 1;
    if (argc == 1) return linkCheck();
    if (argc == 2 && !strcmp(argv[1], "--query")) return discovery::run();
    if (argc == 2 && !strcmp(argv[1], "--decode")) return decodeStream();
    fputs("usage: n150-va-link-check [--query|--decode]\n", stderr);
    return 64;
}
