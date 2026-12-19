// SPDX-License-Identifier: MIT
#include "../experiments/run002/app_server/Run002StageTile.h"
#include <algorithm>
#include <array>
#include <assert.h>
#include <chrono>
#include <stdio.h>
#include <vector>

constexpr unsigned stride = 256;
using Tile = std::array<uint32_t, stride * 16>;

static void reference(const uint8_t* src, ptrdiff_t cstep, ptrdiff_t rstep,
	unsigned cols, unsigned rows, Tile& out)
{
	for (unsigned r = 0; r < rows; r++)
		for (unsigned c = 0; c < cols; c++)
			memcpy(&out[r * stride + c], src + ptrdiff_t(r) * rstep
				+ ptrdiff_t(c) * cstep, 4);
}

int main()
{
	const unsigned pitch = 73; // deliberately not aligned
	std::vector<uint8_t> buf(264 * pitch + 8);
	for (size_t i = 0; i < buf.size(); i++)
		buf[i] = uint8_t((i * 19) ^ (i >> 7));
	for (unsigned rows = 1; rows <= 16; rows++)
		for (unsigned cols = 1; cols <= 256; cols++)
			for (int direction : {-1, 1}) {
				const auto* src = buf.data() + 1
					+ (direction > 0 ? (cols - 1) * pitch : (rows - 1) * 4);
				Tile want, got;
				want.fill(0x10203040);
				got = want;
				reference(src, -direction * ptrdiff_t(pitch), 4 * direction, cols, rows, want);
				Run002StageQuarterTurn(src, -direction * ptrdiff_t(pitch),
					4 * direction, cols, rows, got.data(), stride);
				assert(want == got);
			}
	alignas(64) std::array<uint8_t,1216> dst{},want{};
	alignas(64) uint32_t data[256];
	for (unsigned j=0;j<256;++j) data[j]=0x12345600U^j;
	for (unsigned offset=0;offset<64;++offset) for (unsigned n=1;n<=256;++n) {
		dst.fill(0x43); want=dst;
		memcpy(want.data()+offset,data,n*4);
		const bool streamed=Run002StoreFrontRow(dst.data()+offset,data,n);
		Run002FinishFrontTile(streamed);
		assert(dst==want);
	}
	puts("PASS: rotated row publication (16384 aligned/unaligned windows, guard bytes unchanged)");
	puts("PASS: 8192 quarter-turn tiles, both angles, pitches, ragged edges and untouched padding");
}
