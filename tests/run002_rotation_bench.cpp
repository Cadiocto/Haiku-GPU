// SPDX-License-Identifier: MIT
#include "../experiments/run002/app_server/Run002StageTile.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <stdio.h>
#include <vector>

constexpr unsigned W = 1200, H = 1920;
constexpr unsigned TileW = 256, TileH = 16;
static volatile uint32_t sink;

static void frame(const std::vector<uint32_t>& src, std::vector<uint32_t>& dst, bool staged)
{
	uint32_t tile[TileW * TileH];
	const auto* data = reinterpret_cast<const uint8_t*>(src.data());
	for (unsigned y = 0; y < H; y += TileH) {
		for (unsigned x = 0; x < W; x += TileW) {
			const auto cols = std::min(TileW, W - x);
			const auto rows = std::min(TileH, H - y);
			const auto* base = data + ((W - 1 - x) * H + y) * 4;
			if (staged) {
				Run002StageQuarterTurn(base, -ptrdiff_t(H * 4), 4, cols, rows, tile, TileW);
			} else {
				for (unsigned row = 0; row < rows; row++)
					for (unsigned col = 0; col < cols; col++)
						memcpy(&tile[row * TileW + col],
							base + (ptrdiff_t(row) - ptrdiff_t(col) * H) * 4, 4);
			}
			for (unsigned row = 0; row < rows; row++)
				memcpy(dst.data() + (y + row) * W + x, tile + row * TileW, cols * 4);
		}
	}
}

int main()
{
	std::vector<uint32_t> src(W * H), original(W * H), staged(W * H);
	for (size_t i = 0; i < src.size(); i++)
		src[i] = uint32_t(i) * 0x7feb352d;
	frame(src, original, false);
	frame(src, staged, true);
	if (original != staged)
		return 1;
	auto measure = [&](bool useStaged) {
		using Clock = std::chrono::steady_clock;
		auto t = Clock::now();
		for (unsigned i = 0; i < 16; i++) {
			frame(src, staged, useStaged);
			sink = staged[591337 + i];
		}
		return std::chrono::duration<double, std::milli>(Clock::now() - t).count() / 16;
	};
	std::array<double, 9> scalar{}, tiled{};
	for (unsigned i = 0; i < scalar.size(); i++) {
		if (i & 1) { tiled[i] = measure(true); scalar[i] = measure(false); }
		else { scalar[i] = measure(false); tiled[i] = measure(true); }
	}
	std::sort(scalar.begin(), scalar.end());
	std::sort(tiled.begin(), tiled.end());
	printf("Linux, RAM only, 1920x1200 @90°: %.3f ms/frame baseline, %.3f ms/frame staged (median of 9 batches of 16)\n",
		scalar[4], tiled[4]);
}
