// SPDX-License-Identifier: MIT
// Use the pinned decoder's actual static callbacks. The instrumented
// translation unit sees the 63-element VA arrays, including their bounds.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define ff_av1_vaapi_hwaccel test_av1_callbacks
#include "libavcodec/vaapi_av1.c"
#include "libavcodec/decode.h"
#include "libavcodec/refstruct.h"
#undef NDEBUG
#include <assert.h>

static AVCodecContext av;
static AVCodecInternal priv;
static VAAPIAV1DecContext hw;
static AVVAAPIDeviceContext device;
static AV1DecContext codec;
static AV1RawFrameHeader header;
static AV1RawSequenceHeader sequence;
static VAAPIDecodePicture picture;
static AVFrame frame;
static TileGroupInfo info[128];
static unsigned live[512], issued, freed, groups, tiles, bytes;
static int fail_growth, fail_create;
static VADecPictureParameterBufferAV1 parameters;
static uint8_t input[128];

void *__real_av_realloc_array(void *old, size_t n, size_t size);
void *__wrap_av_realloc_array(void *old, size_t n, size_t size)
{
    if (fail_growth && old == picture.slice_buffers && n == 128) {
        fail_growth = 0;
        return NULL;
    }
    return __real_av_realloc_array(old, n, size);
}

VAStatus __wrap_vaCreateBuffer(VADisplay d, VAContextID ctx, VABufferType type,
                               unsigned size, unsigned n, void *data, VABufferID *id)
{
    assert(d == device.display && ctx == hw.base.va_context && issued + 1 < 512);
    if (fail_create && --fail_create == 0)
        return VA_STATUS_ERROR_ALLOCATION_FAILED;
    if (type == VAPictureParameterBufferType) {
        assert(size == sizeof(parameters) && n == 1);
        memmove(&parameters, data, size);
    } else if (type == VASliceParameterBufferType) {
        const VASliceParameterBufferAV1 *t = data;
        assert(size == sizeof(*t) && n > 0 && n <= codec.tile_num);
        for (unsigned i = 0; i < n; ++i) {
            assert(t[i].tile_column == tiles && t[i].tile_row == 0);
            assert(t[i].slice_data_offset == info[tiles].tile_offset);
            assert(t[i].slice_data_size == 1 && t[i].slice_data_flag == VA_SLICE_DATA_FLAG_ALL);
            ++tiles;
        }
    } else {
        assert(type == VASliceDataBufferType && n == 1 && data == input);
        ++groups;
        bytes += size;
    }
    *id = ++issued;
    live[*id] = 1;
    return VA_STATUS_SUCCESS;
}

VAStatus __wrap_vaDestroyBuffer(VADisplay d, VABufferID id)
{
    assert(d == device.display && id <= issued && live[id]);
    live[id] = 0;
    ++freed;
    return VA_STATUS_SUCCESS;
}

static void axes(void)
{
    for (unsigned rows = 0; rows <= 1; ++rows) {
        header.tile_cols = rows ? 1 : 64;
        header.tile_rows = rows ? 64 : 1;
        for (int i = 0; i < 64; ++i) {
            header.width_in_sbs_minus_1[i] = rows ? 0 : 1;
            header.height_in_sbs_minus_1[i] = rows ? 1 : 0;
        }
        header.frame_width_minus_1 = rows ? 63 : 8191;
        header.frame_height_minus_1 = rows ? 8191 : 63;
        assert(!vaapi_av1_start_frame(&av, NULL, 0));
        for (int i = 0; i < 63; ++i) {
            assert(parameters.width_in_sbs_minus_1[i] == !rows);
            assert(parameters.height_in_sbs_minus_1[i] == rows);
        }
        assert(!parameters.tile_count_minus_1);
        assert(!ff_vaapi_decode_cancel(&av, &picture) && issued == freed);
    }
    header.tile_rows = 65;
    assert(vaapi_av1_start_frame(&av, NULL, 0) == AVERROR_INVALIDDATA);
    header.tile_rows = 0;
    assert(vaapi_av1_start_frame(&av, NULL, 0) == AVERROR_INVALIDDATA);
    puts("PASS AV1 64x1 + 1x64 explicit spans=63, invalid axes 0/65 refused");
}

static int group(unsigned first, unsigned end)
{
    codec.tg_start = first;
    codec.tg_end = end;
    for (unsigned i = first; i <= end; ++i)
        info[i] = (TileGroupInfo){ i - first, 1, 0, i };
    return vaapi_av1_decode_slice(&av, input, end - first + 1);
}

static void samples(void)
{
    for (unsigned n = 1; n <= 64; n *= 2) {
        groups = tiles = bytes = 0;
        codec.tile_num = 64;
        for (unsigned i = 0; i < 64; i += n)
            assert(!group(i, i + n - 1));
        printf("AV1 64 tiles/group_size=%u VA data buffers=%u bytes=%u\n", n, groups, bytes);
        assert(tiles == 64 && groups == 64 / n && bytes == 64);
        assert(!ff_vaapi_decode_cancel(&av, &picture) && issued == freed);
    }
    // Multiple nonuniform groups. Each group has its own offset origin.
    groups = tiles = bytes = 0;
    codec.tile_num = 12;
    assert(!group(0, 0) && !group(1, 7) && !group(8, 11));
    assert(groups == 3 && tiles == 12 && bytes == 12);
    assert(group(12, 12) == AVERROR_INVALIDDATA && issued == freed);
    codec.tile_num = 128;
    assert(group(0, 127) == AVERROR_INVALIDDATA && issued == freed);
    puts("PASS AV1 grouped and split buffers, out-of-frame and over-budget rejected");
}

static void growth(void)
{
    const unsigned start = issued;
    groups = tiles = bytes = 0;
    codec.tile_num = 65;
    assert(!ff_vaapi_decode_make_param_buffer(&av, &picture,
            VAPictureParameterBufferType, &parameters, sizeof(parameters)));
    for (unsigned i = 0; i < 64; ++i)
        assert(!group(i, i));
    fail_growth = 1;
    assert(group(64, 64) == AVERROR(ENOMEM));
    assert(!fail_growth && issued == start + 129 && freed == issued);
    assert(!picture.slice_buffers && !picture.nb_slices && !picture.slices_allocated);
    assert(!picture.nb_param_buffers);
    tiles = 0;
    assert(!group(0, 0) && !ff_vaapi_decode_cancel(&av, &picture) && freed == issued);
    puts("PASS allocation failure at group 65, 129 handles freed exactly once, retry clean");
}

// Release a partial picture like av1_frame_unref() after a parser error.
// No further decode_slice/end_frame callback is guaranteed in this case.
static void abandon(void)
{
    AVHWDeviceContext owner = { .hwctx = &device };
    void **priv = &codec.cur_frame.hwaccel_picture_private;
    const unsigned start = issued;
    av.hwaccel = &test_av1_callbacks.p;
    av.hw_frames_ctx = av_buffer_allocz(sizeof(AVHWFramesContext));
    assert(av.hw_frames_ctx);
    ((AVHWFramesContext *)av.hw_frames_ctx->data)->device_ctx = &owner;
    *priv = NULL;
    header.tile_cols = codec.tile_num = 2;
    header.tile_rows = 1;
    header.frame_width_minus_1 = 127;
    header.frame_height_minus_1 = 63;
    for (unsigned scenario = 0; scenario < 3; ++scenario) {
        void *retained;
        tiles = groups = bytes = 0;
        assert(!ff_hwaccel_frame_priv_alloc(&av, priv) && *priv);
        assert(!vaapi_av1_start_frame(&av, NULL, 0));
        if (scenario)
            assert(!group(0, 0));
        if (scenario == 2) {
            assert(!group(1, 1));
            assert(!ff_vaapi_decode_cancel(&av, *priv));
        }
        retained = ff_refstruct_ref(*priv);
        ff_refstruct_unref(priv);
        assert(!*priv && issued - freed == (scenario == 2 ? 0 : 1 + 2 * scenario));
        ff_refstruct_unref(&retained);
        printf("AV1 partial groups=%u explicitly_cancelled=%u issued=%u freed=%u\n",
               scenario, scenario == 2, issued - start, freed - start);
        assert(issued == freed);
    }
    av_buffer_unref(&av.hw_frames_ctx);
    av.hwaccel = NULL;
    *priv = &picture;
    puts("PASS AV1 last reference cleanup before/after tile group and explicit cancellation");
}

static void create_faults(void)
{
    const unsigned start = issued;
    codec.tile_num = header.tile_cols = 2;
    header.tile_rows = 1;
    header.frame_width_minus_1 = 127;
    header.frame_height_minus_1 = 63;
    av_log_set_level(AV_LOG_QUIET);
    // Fail picture, slice parameter and data creation, also after a full
    // group. Data failure must retire the just-created parameter once.
    for (int fault = 1; fault <= 5; ++fault) {
        int rc;
        fail_create = fault;
        tiles = groups = bytes = 0;
        rc = vaapi_av1_start_frame(&av, NULL, 0);
        if (!rc) rc = group(0, 0);
        if (!rc) rc = group(1, 1);
        assert(rc == AVERROR(EIO) && !fail_create && issued == freed);
        assert(!picture.slice_buffers && !picture.nb_slices && !picture.slices_allocated);
        assert(!picture.nb_param_buffers);
        tiles = groups = bytes = 0;
        assert(!vaapi_av1_start_frame(&av, NULL, 0) && !group(0, 1));
        assert(!ff_vaapi_decode_cancel(&av, &picture) && issued == freed);
    }
    av_log_set_level(AV_LOG_INFO);
    assert(issued == start + 25);
    puts("PASS AV1 all 5 VA creation faults, 5 clean retries and 25 handles released");
}

int main(int argc, char **argv)
{
    setbuf(stdout, NULL);
    av.internal = &priv;
    av.priv_data = &codec;
    priv.hwaccel_priv_data = &hw;
    hw.base.hwctx = &device;
    device.display = &device;
    hw.base.va_context = 17;
    codec.cur_frame.f = &frame;
    codec.cur_frame.hwaccel_picture_private = &picture;
    codec.raw_seq = &sequence;
    codec.raw_frame_header = &header;
    codec.tile_group_info = info;
    header.show_frame = 1;
    header.primary_ref_frame = 7;
    sequence.color_config.subsampling_x = sequence.color_config.subsampling_y = 1;
    if (argc == 1 || !strcmp(argv[1], "axes")) axes();
    if (argc == 1 || !strcmp(argv[1], "groups")) samples();
    if (argc == 1 || !strcmp(argv[1], "growth")) growth();
    if (argc == 1 || !strcmp(argv[1], "create")) create_faults();
    if (argc == 1 || !strcmp(argv[1], "abandon")) abandon();
    assert(issued && issued == freed);
    printf("PASS FFmpeg synthetic VA buffers issued=%u freed=%u VCS=NOT_RUN\n", issued, freed);
    return 0;
}
