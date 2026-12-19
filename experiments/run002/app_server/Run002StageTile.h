// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_STAGE_TILE_H
#define RENKU_RUN002_STAGE_TILE_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#if defined(__SSE2__)
#include <emmintrin.h>
#endif

// The app_server provides an already clipped tile and source origin computed
// by unrotate_point(). Only quarter-turns use this helper; 180° is unchanged.
// Read adjacent pixels across source rows, then let app_server write complete
// linear rows to the same write-combined front buffer as before.
inline void
Run002StageQuarterTurn(const uint8_t* source, ptrdiff_t columnStep,
	ptrdiff_t rowStep, unsigned columns, unsigned rows,
	uint32_t* tile, unsigned tileStride)
{
	for (unsigned block = 0; block < rows; block += 4) {
		const unsigned end = rows - block < 4 ? rows : block + 4;
		unsigned column = 0;
#if defined(__SSE2__)
		if (end - block == 4 && (rowStep == 4 || rowStep == -4)) {
			for (; columns - column >= 4; column += 4) {
				__m128i pixels[4];
				for (unsigned c = 0; c < 4; c++) {
					const auto* line = source + ptrdiff_t(column + c) * columnStep
						+ ptrdiff_t(rowStep > 0 ? block : block + 3) * rowStep;
					pixels[c] = _mm_loadu_si128(reinterpret_cast<const __m128i*>(line));
					if (rowStep < 0)
						pixels[c] = _mm_shuffle_epi32(pixels[c], _MM_SHUFFLE(0, 1, 2, 3));
				}
				const auto l0 = _mm_unpacklo_epi32(pixels[0], pixels[1]);
				const auto h0 = _mm_unpackhi_epi32(pixels[0], pixels[1]);
				const auto l1 = _mm_unpacklo_epi32(pixels[2], pixels[3]);
				const auto h1 = _mm_unpackhi_epi32(pixels[2], pixels[3]);
				const __m128i output[] = {_mm_unpacklo_epi64(l0, l1),
					_mm_unpackhi_epi64(l0, l1), _mm_unpacklo_epi64(h0, h1),
					_mm_unpackhi_epi64(h0, h1)};
				for (unsigned row = 0; row < 4; row++)
					_mm_storeu_si128(reinterpret_cast<__m128i*>(
						tile + (block + row) * tileStride + column), output[row]);
			}
		}
#endif
		for (; column < columns; column++) {
			const auto* line = source + ptrdiff_t(column) * columnStep;
			for (unsigned row = block; row < end; row++) {
				uint32_t pixel;
				memcpy(&pixel, line + ptrdiff_t(row) * rowStep, sizeof(pixel));
				tile[row * tileStride + column] = pixel;
			}
		}
	}
}
// Stream only whole aligned cache lines from the already rotated tile.
// Partial dirty edges stay on memcpy; adjacent pixels must not be touched.
inline bool
Run002StoreFrontRow(uint8_t* dst,const uint32_t* src,unsigned columns)
{
	const size_t bytes=size_t(columns)*4;
#if defined(__SSE2__)
	if (bytes>=512) {
		const size_t prefix=(64-(reinterpret_cast<uintptr_t>(dst)&63))&63;
		const size_t complete=(bytes-prefix)&~size_t(63);
		const auto* pixels=reinterpret_cast<const uint8_t*>(src);
		memcpy(dst,pixels,prefix);
		for (size_t i=prefix;i<prefix+complete;i+=64) {
			auto* out=reinterpret_cast<__m128i*>(dst+i);
			const auto* in=reinterpret_cast<const __m128i*>(pixels+i);
			for (unsigned j=0;j<4;++j)
				_mm_stream_si128(out+j,_mm_loadu_si128(in+j));
		}
		memcpy(dst+prefix+complete,pixels+prefix+complete,bytes-prefix-complete);
		return true;
	}
#endif
	memcpy(dst,src,bytes);
	return false;
}

inline void
Run002FinishFrontTile(bool streamed)
{
#if defined(__SSE2__)
	if (streamed) _mm_sfence();
#else
	(void)streamed;
#endif
}
#endif
