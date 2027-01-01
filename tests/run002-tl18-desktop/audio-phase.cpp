// SPDX-License-Identifier: MIT
// Pull actual staged Adapter -> Resampler blocks through the private
// player's outer VolumeConverter and playback-speed resampler.
#include "AudioAdapter.h"
#include "AudioResampler.h"
#include "AudioVolumeConverter.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>
#include <limits>
#include <type_traits>
#include <vector>

using Raw = media_raw_audio_format;

static media_format
format(unsigned rate, unsigned type, unsigned channels = 2)
{
    media_format output{};
    output.type = B_MEDIA_RAW_AUDIO;
    output.u.raw_audio = {float(rate), channels, type, B_MEDIA_LITTLE_ENDIAN, 4096};
    return output;
}

template<class T>
static T
sample(int64 n, unsigned c)
{
    // Bounded, exactly representable and sensitive to individual frame slips.
    const int v = int((uint64(n) * 157 + c * 83) % 211) - 105;
    if constexpr (std::is_floating_point_v<T>) return T(v / 128.0);
    if constexpr (std::is_unsigned_v<T>) return T(v + 128);
    if constexpr (sizeof(T) == 1) return T(v);
    if constexpr (sizeof(T) == 2) return T(v * 311);
    return T(v * 20452225);
}

template<class T>
struct Source : AudioReader {
    unsigned reads = 0;
    int64 start = -1, count = -1;
    status_t status = B_OK;
    explicit Source(const media_format& f) : AudioReader(f) {}
    bigtime_t InitialLatency() const override { return 0; }
    status_t Read(void* dst, int64 first, int64 frames) override {
        assert(dst && first >= 0 && frames > 0 && frames < 100000);
        ++reads;
        start = first;
        count = frames;
        if (status != B_OK) return status;
        T* out = static_cast<T*>(dst);
        for (int64 n = 0; n < frames; ++n)
            for (unsigned c = 0; c < fFormat.u.raw_audio.channel_count; ++c)
                *out++ = sample<T>(first + n, c);
        return B_OK;
    }
};

// The oracle uses a wide absolute product and independent rounding. It has
// no incremental phase or local block cursor in common with the converter.
struct Point {
    int64 left;
    uint64 fraction, rate;
    Point(int64 output, uint64 from, uint64 to, int64 offset = 0) : rate(to)
    {
        const __int128 absolute = __int128(output) * from;
        left = int64(absolute / to) + offset;
        fraction = uint64(absolute % to);
    }
    template<class T> T value(unsigned c) const {
        const double a = sample<T>(left, c);
        const double b = sample<T>(left + 1, c);
        const double expected = (a * (rate - fraction) + b * fraction) / rate;
        if constexpr (std::is_floating_point_v<T>) return T(expected);
        return T(std::round(expected));
    }
};

struct Totals {
    uint64 blocks = 0, samples = 0, mismatches = 0, spans = 0, seeks = 0;
    bool ok() const { return !mismatches && !spans; }
    void report(unsigned from, unsigned to) const {
        std::printf("HOST_PCM_RATE %u->%u blocks=%llu samples=%llu wrong=%llu "
            "span_mismatch=%llu seeks=%llu mixer=MOCK speaker=UNMEASURED\n",
            from, to, (unsigned long long)blocks, (unsigned long long)samples,
            (unsigned long long)mismatches, (unsigned long long)spans,
            (unsigned long long)seeks);
    }
};

template<class T>
static void
timeline(Totals& total, unsigned from, unsigned to, unsigned type, unsigned channels,
    unsigned seconds)
{
    Source<T> track(format(from, type, channels));
    AudioAdapter adapter(&track, format(to, type, channels));
    AudioVolumeConverter volume(&adapter, 1.0f);
    AudioResampler speed(&volume, to);
    assert(adapter.InitCheck() == B_OK && speed.InitCheck() == B_OK);

    constexpr int sizes[] = {1, 2, 31, 127, 383, 480, 441, 1024, 159, 160, 147, 7};
    std::vector<T> output(1024 * channels + 2);
    auto block = [&](int64 position, int frames) {
        const auto before = track.reads;
        std::fill(output.begin(), output.end(), T(77));
        speed.SetInOffset(position);
        assert(speed.Read(output.data()+1, 0, frames) == B_OK);
        assert(output[0] == T(77) && output[1 + frames*channels] == T(77));
        const Point start(position, from, to), end(position+frames-1, from, to);
        if (track.reads != before + 1 || track.start != start.left ||
            track.count != end.left - start.left + 1 + (end.fraction != 0))
            ++total.spans;
        for (int i = 0; i < frames; ++i) {
            const Point point(position+i, from, to);
            for (unsigned c = 0; c < channels; ++c) {
                ++total.samples;
                total.mismatches += output[1 + i*channels + c] != point.value<T>(c);
            }
        }
        ++total.blocks;
    };
    int64 cursor = 0;
    const int64 limit = int64(to) * seconds;
    for (unsigned i = 0; cursor < limit; ++i) {
        const int n = int(std::min<int64>(sizes[i % std::size(sizes)], limit-cursor));
        block(cursor, n);
        cursor += n;
    }
    // Probe every hour of a full day, jump across 32-bit and double
    // integer boundaries and return to the beginning in the same instance.
    for (int hour = 24; hour >= 1; --hour) {
        block(int64(hour) * 3600 * to - 19, 47);
        ++total.seeks;
    }
    for (const int64 x : {INT64_C(2147483653), (INT64_C(1)<<53)+37, INT64_C(0)}) {
        for (int i = 0; i < 160; ++i) block(x+i, 1);
        ++total.seeks;
    }
}

// GCC x86_64 host only. Count nothrow array allocations by the real
// converter. Refuse one growth without affecting the PCM source model.
static unsigned allocations;
static bool refuse;
extern "C" void* __real__ZnamRKSt9nothrow_t(size_t, const std::nothrow_t&) noexcept;
extern "C" void*
__wrap__ZnamRKSt9nothrow_t(size_t bytes, const std::nothrow_t& tag) noexcept
{
    ++allocations;
    return refuse ? nullptr : __real__ZnamRKSt9nothrow_t(bytes, tag);
}

static void
scratch()
{
    Source<float> track(format(44100, Raw::B_AUDIO_FLOAT));
    AudioResampler rate(&track, 48000);
    float samples[2048]{};
    const auto at = allocations;
    assert(rate.Read(samples, 0, 512) == B_OK && allocations == at + 1);
    refuse = true;
    assert(rate.Read(samples, 512, 1024) == B_NO_MEMORY && track.reads == 1);
    // Already allocated capacity survives a failed growth and later seeks.
    for (unsigned i = 0; i < 4096; ++i) {
        const int64 pos = int64(i) * 377;
        assert(rate.Read(samples, pos, 377) == B_OK);
        const Point start(pos, 44100, 48000);
        const Point end(pos+376, 44100, 48000);
        assert(samples[0] == start.value<float>(0));
        assert(samples[753] == end.value<float>(1));
    }
    assert(allocations == at + 2);
    refuse = false;
    assert(rate.Read(samples, 0, 1024) == B_OK && allocations == at + 3);
}

static void
faults()
{
    Source<float> track(format(44100, Raw::B_AUDIO_FLOAT));
    AudioResampler rate(&track, 48000);
    float block[16];
    std::fill(std::begin(block), std::end(block), 77);
    rate.SetOutOffset(23);
    rate.SetInOffset(37);
    track.status = B_ERROR;
    assert(rate.Read(block, 17, 8) == B_ERROR);
    for (float val : block) assert(val == 77);
    track.status = B_OK;
    assert(rate.Read(block, 17, 8) == B_OK);
    for (int i = 0; i < 8; ++i) {
        const Point expected(17+23+i, 44100, 48000, 37);
        for (unsigned c = 0; c < 2; ++c)
            assert(block[2*i+c] == expected.value<float>(c));
    }
    const auto reads = track.reads;
    assert(rate.Read(nullptr, 0, 0) == B_OK);
    assert(rate.Read(nullptr, 0, 1) == B_BAD_VALUE);
    assert(rate.Read(block, -24, 1) == B_BAD_VALUE);
    assert(rate.Read(block, 0, -1) == B_BAD_VALUE);
    assert(rate.Read(block, 0, INT64_MAX) == B_BAD_VALUE);
    assert(rate.Read(block, INT64_MAX, 1) == B_BAD_VALUE);
    rate.SetInOffset(INT64_MAX);
    assert(rate.Read(block, 0, 1) == B_BAD_VALUE);
    rate.SetInOffset(0);
    rate.SetFrameRate(0);
    assert(rate.Read(block, 0, 1) == B_BAD_VALUE);
    rate.SetFrameRate(22050);
    assert(rate.Read(block, INT64_MAX / 2 + 5, 1) == B_BAD_VALUE);
    track.SetFormat(format(44100, Raw::B_AUDIO_FLOAT, 6));
    assert(rate.Read(block, 0, 1) == B_BAD_VALUE);
    media_format wrong = format(44100, Raw::B_AUDIO_FLOAT);
    wrong.u.raw_audio.byte_order = B_MEDIA_BIG_ENDIAN;
    track.SetFormat(wrong);
    assert(rate.Read(block, 0, 1) == B_BAD_VALUE);
    track.SetFormat(format(44100, 0x7f));
    rate.SetSource(&track);
    assert(rate.Read(block, 0, 1) == B_BAD_VALUE);
    assert(track.reads == reads);
}

template<class T>
static void
peaks(unsigned type)
{
    struct Limits : Source<T> {
        explicit Limits(const media_format& f) : Source<T>(f) {}
        status_t Read(void* dst, int64, int64 frames) override {
            T* out = static_cast<T*>(dst);
            for (int i = 0; i < frames; ++i) {
                *out++ = std::numeric_limits<T>::min();
                *out++ = std::numeric_limits<T>::max();
            }
            return B_OK;
        }
    };
    Limits track(format(48000, type));
    AudioVolumeConverter volume(&track, 1.0f);
    T out[6]{};
    volume.SetVolume(2.0f);
    assert(volume.Read(out, 0, 3) == B_OK);
    for (unsigned i = 0; i < 3; ++i) {
        assert(out[2*i] == std::numeric_limits<T>::min());
        assert(out[2*i+1] == std::numeric_limits<T>::max());
    }
    assert(volume.Read(out, 3, 1) == B_OK);
    assert(out[0] == std::numeric_limits<T>::min());
    assert(out[1] == std::numeric_limits<T>::max());
    volume.SetVolume(0.0f);
    assert(volume.Read(out, 4, 1) == B_OK);
    const int center = std::is_unsigned_v<T> ? 128 : 0;
    assert(out[0] == center && out[1] == center);
}

static void
sourceConversion()
{
    // Real tracks often have a different sample format from the mixer.
    // Do not turn a failed S16 read into a successful float buffer.
    Source<int16> track(format(44100, Raw::B_AUDIO_SHORT));
    AudioAdapter adapter(&track, format(48000, Raw::B_AUDIO_FLOAT));
    AudioVolumeConverter volume(&adapter, 0.5f);
    AudioResampler speed(&volume, 48000);
    speed.SetInOffset(127);
    float samples[74];
    std::fill(std::begin(samples), std::end(samples), 77);
    track.status = B_ERROR;
    assert(speed.Read(samples, 0, 37) == B_ERROR);
    for (float val : samples) assert(val == 77);
    track.status = B_OK;
    assert(speed.Read(samples, 0, 37) == B_OK);
    for (int i = 0; i < 37; ++i) {
        const Point p(i+127, 44100, 48000);
        for (unsigned c = 0; c < 2; ++c) {
            const double a = sample<int16>(p.left, c);
            const double b = sample<int16>(p.left+1, c);
            const double expected = (a*(p.rate-p.fraction) + b*p.fraction) / p.rate / 65534;
            assert(std::abs(samples[i*2+c] - expected) < 1e-7);
        }
    }
}

static void
signedByteSpeed()
{
    // The negative values of signed PCM must never convert via unsigned char.
    Source<int8> track(format(48000, Raw::B_AUDIO_CHAR));
    AudioResampler speed(&track, 48000, 1.5f);
    int8 out[32]{};
    assert(speed.Read(out, 0, 16) == B_OK);
    for (unsigned n = 0; n < 16; ++n) {
        const Point point(n, 3, 2);
        for (unsigned c = 0; c < 2; ++c)
            assert(out[2*n + c] == point.value<int8>(c));
    }
    track.status = B_ERROR;
    assert(speed.Read(out, 16, 16) == B_ERROR);
}

static void
gain()
{
    Source<float> track(format(48000, Raw::B_AUDIO_FLOAT));
    AudioVolumeConverter volume(&track, 1.0f);
    float out[10]{};
    volume.SetVolume(3.0f);
    assert(volume.Read(out, 0, 5) == B_BAD_VALUE && track.reads == 0);
    volume.SetVolume(0.5f);
    assert(volume.Read(out, 0, 5) == B_OK);
    for (int i = 0; i < 5; ++i)
        for (unsigned c = 0; c < 2; ++c)
            assert(out[2*i+c] == sample<float>(i, c) * (1.0f - i/8.f));
    volume.SetVolume(0.25f);
    track.status = B_ERROR;
    assert(volume.Read(out, 17, 1) == B_ERROR);
    track.status = B_OK;
    assert(volume.Read(out, 17, 1) == B_OK);
    for (unsigned c = 0; c < 2; ++c)
        assert(out[c] == sample<float>(17, c) * 0.25f);
    assert(volume.Read(out, 0, INT64_MAX) == B_BAD_VALUE);
}

#include "schedule.inc"
#include "audio-speed.h"

int main()
{
    bool valid = true;
    for (unsigned from : {44100u, 48000u}) {
        const unsigned to = from == 44100 ? 48000 : 44100;
        Totals t;
        timeline<float>(t, from, to, Raw::B_AUDIO_FLOAT, 2, 70);
        timeline<int32>(t, from, to, Raw::B_AUDIO_INT, 1, 1);
        timeline<int16>(t, from, to, Raw::B_AUDIO_SHORT, 6, 1);
        timeline<int8>(t, from, to, Raw::B_AUDIO_CHAR, 1, 1);
        timeline<uint8>(t, from, to, Raw::B_AUDIO_UCHAR, 2, 1);
        t.report(from, to);
        valid &= t.ok();
    }
    for (int fps : {24,30,60}) valid &= intervals::check(fps);
    valid &= speedCases(44100,48000);
    valid &= speedCases(48000,44100);
    if (!valid) return 1;
    Totals unity;
    timeline<float>(unity, 48000, 48000, Raw::B_AUDIO_FLOAT, 2, 1);
    assert(unity.ok());
    scratch();
    faults();
    sourceConversion();
    signedByteSpeed();
    speedFaults();
    intervals::duration();
    gain();
    peaks<int32>(Raw::B_AUDIO_INT);
    peaks<int16>(Raw::B_AUDIO_SHORT);
    peaks<int8>(Raw::B_AUDIO_CHAR);
    peaks<uint8>(Raw::B_AUDIO_UCHAR);
    puts("HOST_PCM_PHASE=PASS seconds_per_direction=70 formats=5 "
        "seek_24h=sampled stable_reuse=4096 gain=PASS S16_FLOAT=PASS errors=PASS devices=NONE");
}
