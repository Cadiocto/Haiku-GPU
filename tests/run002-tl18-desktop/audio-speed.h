// SPDX-License-Identifier: MIT
// Called by the host-only audio-phase test. Ratios are exact for the
// float actually passed to SetTimeScale, including the 1.1f case.
#include <numeric>

static bool
speedCases(unsigned from, unsigned to)
{
    Source<float> source(format(from, Raw::B_AUDIO_FLOAT));
    AudioResampler reader(&source,to);
    reader.SetOutOffset(7);
    constexpr int64 anchor = INT64_C(1)<<40;
    reader.SetInOffset(anchor);
    Totals totals;
    unsigned pauses = 0, scales = 0;
    for (const auto& rate : {std::pair<int,int>{1,2}, {5,4}, {3,2}, {2,1},
                              {0,1}, {9227469,8388608}, {13421773,134217728}, {1,1},
                              {-1,2}, {-5,4}, {-3,2}, {-2,1}, {-13421773,134217728}}) {
        // Fail before requesting reverse playback on a broken forward
        // interpolator. The old implementation reused a negative stride.
        if (rate.first < 0 && !totals.ok()) break;
        ++scales;
        const float factor = float(rate.first)/rate.second;
        if (rate.first == 9227469) assert(factor == 1.1f);
        if (rate.first == 13421773) assert(factor == 0.1f);
        reader.SetTimeScale(factor);
        const uint64 a = uint64(from)*std::abs(rate.first), b = uint64(to)*rate.second;
        const uint64 divisor = std::gcd(a,b);
        const auto point = [&](int64 position) {
            const bool backwards = rate.first < 0;
            Point p(position+7+backwards,a/divisor,b/divisor);
            if (backwards) {
                p.left = -p.left - (p.fraction != 0);
                if (p.fraction) p.fraction = p.rate - p.fraction;
            }
            p.left += anchor;
            return p;
        };
        for (const int64 first : {INT64_C(0),INT64_C(48001),INT64_C(2147483659),INT64_C(19)}) {
            ++totals.seeks;
            int64 pos = first;
            for (int j = 0; j < 20; ++j) {
                for (int count : {1,2,7,160,441,512,1023}) {
                    float buffer[2048]{};
                    buffer[0] = buffer[2*count+1] = 77;
                    const unsigned reads = source.reads;
                    assert(reader.Read(buffer+1,pos,count) == B_OK);
                    assert(buffer[0] == 77 && buffer[2*count+1] == 77);
                    if (rate.first == 0) {
                        ++pauses;
                        assert(reads == source.reads);
                    } else {
                        const auto x = point(rate.first > 0 ? pos : pos+count-1);
                        const auto y = point(rate.first > 0 ? pos+count-1 : pos);
                        const auto span = y.left+1+(y.fraction != 0)-x.left;
                        totals.spans += source.reads != reads+1 || source.start != x.left
                            || source.count != span;
                    }
                    for (int i = 0; i < count; ++i) {
                        const auto p = point(pos+i);
                        for (int c = 0; c < 2; ++c) {
                            ++totals.samples;
                            const float expected = rate.first ? p.value<float>(c) : 0;
                            totals.mismatches += buffer[1+i*2+c] != expected;
                        }
                    }
                    ++totals.blocks;
                    pos += count;
                }
            }
        }
    }
    std::printf("HOST_PCM_SPEED scales=%u paused_blocks=%u caller=AudioResampler ",scales,pauses);
    totals.report(from,to);
    return totals.ok() && scales == 13 && pauses == 560;
}

static void
speedFaults()
{
    Source<float> source(format(44100, Raw::B_AUDIO_FLOAT));
    AudioResampler reader(&source,48000);
    float samples[16];
    for (int i = 0; i < 16; ++i) samples[i] = i;
    for (float speed : {std::numeric_limits<float>::max(),std::numeric_limits<float>::min(),
                         std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN()}) {
        reader.SetTimeScale(speed);
        assert(reader.Read(samples,0,8) == B_BAD_VALUE);
    }
    reader.SetTimeScale(-1.5f);
    assert(reader.Read(samples,0,8) == B_BAD_VALUE && source.reads == 0);
    reader.SetInOffset(48000);
    source.status = B_ERROR;
    assert(reader.Read(samples,0,8) == B_ERROR && source.reads == 1);
    for (int i = 0; i < 16; ++i) assert(samples[i] == i);
    source.status = B_OK;
    reader.SetTimeScale(0);
    assert(reader.Read(samples,0,8) == B_OK && source.reads == 1);
    for (float value : samples) assert(value == 0);

    // Non-integer rates and an exact binary ratio wider than 32 bits.
    auto fmt = format(44100, Raw::B_AUDIO_INT);
    fmt.u.raw_audio.frame_rate += 0.5f;
    Source<int32> track(fmt);
    AudioResampler fractional(&track,48000,0.1f);
    int32 block[64];
    assert(fractional.Read(block,48001,32) == B_OK);
    for (int i = 0; i < 32; ++i) {
        const Point p(48001+i,UINT64_C(88201)*13421773,UINT64_C(96000)*134217728);
        for (int c = 0; c < 2; ++c) {
            const long double a = sample<int32>(p.left,c);
            const long double b = sample<int32>(p.left+1,c);
            const auto v = a + (b-a)*p.fraction/p.rate;
            assert(block[2*i+c] == std::round(v));
        }
    }
    puts("HOST_PCM_SPEED_ERRORS=PASS invalid=4 negative_start=1 reverse_error=1 pause=1 wide_S32=1");
}
