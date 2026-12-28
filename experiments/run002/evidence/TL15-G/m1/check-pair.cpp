// SPDX-License-Identifier: MIT
// CPU-only host fixture. No allocator, platform, engine or boot entry point.
#include "PinnedCopyMemory.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace n150_copy;

int main()
{
    static_assert(kBacking == 8192 && kGpuPage == 4096);
    static_assert(kGuard == 32 && kFillOffset == 2112 && kPairedBytes == 1984);
    alignas(4096) static uint8_t bytes[kGpuPage * kPageCount]{};
    PinnedCopyMemory memory;
    memory.cpu = bytes;
    memory.root = 4096; // non-zero fixture sentinel, never used for translation
    memory.mapped = kPageCount;
    constexpr uint32_t nonce = 0xffc01732u;
    constexpr Completion done{19, 19, nonce, ~nonce, true, true};
    assert(stagePinnedCopy(memory, nonce, {false, 0x71a4d639u, true, true}));
    auto* src = bytes + kSourcePage * kGpuPage;
    auto* dst = bytes + kDestinationPage * kGpuPage;
    auto* scratch = bytes + kCopyScratchPage * kGpuPage;
    const auto results = [&](Result copy, Result fill) {
        const auto c = checkPinnedCopy(memory, done);
        assert(c.result == copy && c.fillResult == fill);
        return c;
    };
    constexpr auto pass = Result::Passed, wrong = Result::WrongDestination;
    assert(stagedCopyIntact(memory));
    assert(results(wrong, wrong).mismatches == 3968);
    // Reference Copy uses staged bytes. Fill uses an explicit LE pattern.
    // Avoid the verifier's indexing, byte selection and expectedByte functions.
    std::memcpy(dst + 32, src + 32, 1984);
    assert(results(pass, wrong).mismatches == 1984);
    constexpr uint8_t pixel[] = {0x39, 0xd6, 0xa4, 0x71};
    for (size_t i = 2112; i < 4096; i += 4)
        std::memcpy(dst + i, pixel, 4);
    assert(results(pass, pass).mismatches == 0);
    assert(!stagedCopyIntact(memory));
    // Mutate one bit per byte, including both second pages and inactive gaps.
    for (size_t i = 0; i < 8192; ++i) {
        const bool copy = i >= 32 && i < 2016;
        const bool fill = i >= 2112 && i < 4096;
        src[i] ^= 0x80;
        const auto error = copy ? Result::SourceChanged : Result::GuardChanged;
        assert(results(error, error).firstMismatch == i);
        src[i] ^= 0x80;
        dst[i] ^= 0x80;
        const auto c = copy ? results(wrong, pass) : fill ? results(pass, wrong)
            : results(Result::GuardChanged, Result::GuardChanged);
        assert(c.firstMismatch == i && c.mismatches == size_t(copy || fill));
        dst[i] ^= 0x80;
    }
    for (size_t i = 0; i < 4096; ++i) {
        scratch[i] ^= 0x80;
        assert(results(Result::GuardChanged, Result::GuardChanged).firstMismatch == 8192);
        scratch[i] ^= 0x80;
    }
    for (unsigned i = 0; i < 6; ++i) {
        auto stale = done;
        switch (i) {
            case 0: stale.expectedSequence = 0; break;
            case 1: ++stale.sequence; break;
            case 2: ++stale.nonce; break;
            case 3: ++stale.complement; break;
            case 4: stale.retired = false; break;
            case 5: stale.cpuVisible = false; break;
        }
        const auto c = checkPinnedCopy(memory, stale);
        assert(c.result == (i == 5 ? Result::NotVisible : Result::NoCompletion));
        assert(c.fillResult != pass);
    }
    assert(results(pass, pass).mismatches == 0);
    puts("PASS CPU-only paired verifier, 8192 source + 8192 destination + 4096 scratch byte faults, 6 completion faults");
}
