// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_YUV_DISPLAY_H
#define RENKU_RUN002_YUV_DISPLAY_H

#include "gmmlib/LinearSurface.h"
#include <stddef.h>
#if defined(__SSE2__)
#include <emmintrin.h>
#include <string.h>
#endif

namespace n150_media {

// The decoder supplies the matrix and range. Unsupported colorimetry must
// be handed to the application's converter. No HDR transfer or tone mapping.
enum class SdrMatrix { Limited601, Limited709 };

// Clockwise orientation of the output bitmap, independent of desktop
// rotation. Leave this at None when the compositor already applies the turn.
enum class VideoRotation { None=0, Right=90, Half=180, Left=270 };

namespace detail {
// Called with already validated, disjoint mapped planes and B_RGB32 rows.
// Fixed-point coefficients derive from Kr/Kb = .299/.114 or .2126/.0722,
// 219 luma and 224 chroma code intervals. Keep ten bits through rounding.
template<VideoRotation Rotation>
inline void writeBgraScalar(const uint8_t* src,const LinearSurface& layout,
	SdrMatrix matrix,uint8_t* dst,uint32_t pitch)
{
	const bool hd=matrix==SdrMatrix::Limited709;
	const int rv=hd ? 117489 : 104597, bu=hd ? 138438 : 132201;
	const int gu=hd ? 13975 : 25675, gv=hd ? 34925 : 53279;
	const int scale=layout.p010 ? 4 : 1;
	const unsigned stride=layout.p010 ? 2 : 1;
	const auto sample=[&](const uint8_t* p) {
		return layout.p010 ? ((int(p[1])<<2)|(p[0]>>6)) : int(*p);
	};
	const auto channel=[&](int v) {
		const int divisor=65536*scale;
		if (v<=0) return uint8_t(0);
		const int rounded=(v+divisor/2)/divisor;
		return uint8_t(rounded>255 ? 255 : rounded);
	};
	// Write directly into the target. For quarter turns, work on a small
	// band of output rows at a time instead of striding over a whole frame.
	constexpr bool quarter=Rotation==VideoRotation::Right || Rotation==VideoRotation::Left;
	const unsigned band=quarter ? 32 : layout.width;
	for (unsigned left=0;left<layout.width;left+=band) {
		const unsigned end=left+band<layout.width ? left+band : layout.width;
		for (unsigned y=0;y<layout.height;++y) {
			const auto* luma=src+layout.yOffset+size_t(y)*layout.yPitch;
			const auto* uv=src+layout.uvOffset+size_t(y/2)*layout.uvPitch;
			const unsigned v=Rotation==VideoRotation::Right || Rotation==VideoRotation::Half
				? layout.height-1-y : y;
			for (unsigned x=left;x<end;x+=2) {
				const auto* pair=uv+x*stride;
				const int cb=sample(pair)-128*scale, cr=sample(pair+stride)-128*scale;
				const int red=rv*cr, blue=bu*cb, green=-gu*cb-gv*cr;
				for (unsigned i=x;i<x+2 && i<end;++i) {
					const int level=76309*(sample(luma+i*stride)-16*scale);
					const unsigned u=Rotation==VideoRotation::Left || Rotation==VideoRotation::Half
						? layout.width-1-i : i;
					auto* pixel=dst+size_t(quarter ? u : v)*pitch+4*(quarter ? v : u);
					pixel[0]=channel(level+blue);
					pixel[1]=channel(level+green);
					pixel[2]=channel(level+red);
					pixel[3]=255;
				}
			}
		}
	}
}
#if defined(__SSE2__)
// Same 16.16 SDR coefficients as DesktopVideo's integer shader. In
// full-range P010 both luma and chroma scale by 4*255/1023 before the
// final division by four. Keep neutral chroma at 512, not 511.5.
struct BgraCoefficients { int y,rv,gu,gv,bu; };
template<bool Ten,bool Full>
inline BgraCoefficients coefficients(SdrMatrix matrix)
{
	const bool hd=matrix==SdrMatrix::Limited709;
	if (!Full) return hd ? BgraCoefficients{76309,117489,13975,34925,138438}
		: BgraCoefficients{76309,104597,25675,53279,132201};
	if (Ten) return hd ? BgraCoefficients{65344,102903,12240,30589,121252}
		: BgraCoefficients{65344,91612,22487,46664,115789};
	return hd ? BgraCoefficients{65536,103206,12276,30679,121609}
		: BgraCoefficients{65536,91881,22553,46802,116130};
}

// Four 4:2:0 pixels per vector. Split the exact 16.16 coefficients at
// multiples of 2^16 so signed pmaddwd can retain all low bits. The largest
// intermediate for a 10-bit component fits a signed 32-bit lane.
// Use independent pointers and pitches for FFmpeg's separately referenced
// planes. Ten-bit planar samples use bits 9:0, P010 uses bits 15:6.
template<VideoRotation Rotation,bool Ten,bool Planar,bool Full=false>
inline void writeBgraPlanes(const uint8_t* yPlane,const uint8_t* uPlane,
	const uint8_t* vPlane,unsigned width,unsigned height,unsigned yPitch,
	unsigned uPitch,unsigned vPitch,SdrMatrix matrix,uint8_t* dst,uint32_t pitch)
{
	constexpr bool quarter=Rotation==VideoRotation::Right || Rotation==VideoRotation::Left;
	constexpr unsigned step=Ten ? 2 : 1, scale=Ten ? 4 : 1;
	const auto k=coefficients<Ten,Full>(matrix);
	const auto zero=_mm_setzero_si128();
	// pmaddwd takes two signed 16-bit multipliers. Keep the spare lane
	// zero even when bu-131072 or y-65536 is negative. At full range
	// the high part of R/V changes for 601 and that of G/V for 709.
	const auto rCoeff=_mm_set1_epi32(k.rv&65535);
	const auto bCoeff=_mm_set1_epi32(k.bu&65535);
	const auto gCoeff=_mm_set1_epi32(((65536u-k.gv)<<16)|((-k.gu)&65535));
	const auto yCoeff=_mm_set1_epi32(k.y&65535);
	const auto read=[](const uint8_t* p) {
		if (Ten) {
			const auto words=_mm_loadl_epi64(reinterpret_cast<const __m128i*>(p));
			return Planar ? words : _mm_srli_epi16(words,6);
		} else {
			int bytes;
			memcpy(&bytes,p,sizeof(bytes));
			return _mm_unpacklo_epi8(_mm_cvtsi32_si128(bytes),_mm_setzero_si128());
		}
	};
	const unsigned span=quarter ? 32 : width;
	for (unsigned left=0;left<width;left+=span) {
		const unsigned end=left+span<width ? left+span : width;
		for (unsigned y=0;y<height;y+=4) for (unsigned x=left;x<end;x+=4) {
			__m128i rows[4];
			for (unsigned pair=0;pair<4;pair+=2) {
				const size_t rowIndex=(y+pair)/2;
				const auto* uvRow=uPlane+rowIndex*uPitch;
				__m128i chroma;
				if (Planar) {
					// Read exactly two samples per component at the right edge.
					unsigned u=0,v=0;
					memcpy(&u,uvRow+(x/2)*step,2*step);
					memcpy(&v,vPlane+rowIndex*vPitch+(x/2)*step,2*step);
					const auto a=_mm_cvtsi32_si128(u), b=_mm_cvtsi32_si128(v);
					chroma=Ten ? _mm_unpacklo_epi16(a,b)
						: _mm_unpacklo_epi8(_mm_unpacklo_epi8(a,b),zero);
				} else chroma=read(uvRow+x*step);
				const auto c=_mm_sub_epi16(chroma,_mm_set1_epi16(128*scale));
				const auto uv=_mm_unpacklo_epi32(c,c);
				const auto v=_mm_srli_epi32(uv,16);
				const auto b=_mm_add_epi32(_mm_slli_epi32(uv,17),_mm_madd_epi16(uv,bCoeff));
				const auto redBase=Full && k.rv<98304 ? _mm_slli_epi32(v,16):_mm_slli_epi32(v,17);
				const auto greenBase=Full && k.gv<=32768 ? zero:_mm_slli_epi32(v,16);
				const auto r=_mm_add_epi32(redBase,_mm_madd_epi16(v,rCoeff));
				const auto g=_mm_sub_epi32(_mm_madd_epi16(uv,gCoeff),greenBase);
				for (unsigned line=pair;line<pair+2;++line) {
					const auto* row=yPlane+size_t(y+line)*yPitch;
					const auto l=_mm_sub_epi16(read(row+x*step),_mm_set1_epi16(Full ? 0:16*scale));
					const auto ll=_mm_unpacklo_epi16(l,zero);
					const auto level=_mm_add_epi32(_mm_slli_epi32(ll,16),_mm_add_epi32(
						_mm_madd_epi16(ll,yCoeff),_mm_set1_epi32(32768*scale)));
					const auto channel=[&](__m128i delta) {
						return _mm_srai_epi32(_mm_add_epi32(level,delta),Ten ? 18 : 16);
					};
					const auto br=_mm_packs_epi32(channel(b),channel(r));
					const auto ga=_mm_packs_epi32(channel(g),_mm_set1_epi32(255));
					const auto packed=_mm_packus_epi16(_mm_unpacklo_epi16(br,ga),_mm_unpackhi_epi16(br,ga));
					const auto pixels=_mm_unpacklo_epi16(packed,_mm_srli_si128(packed,8));
					rows[Rotation==VideoRotation::Right ? 3-line : line]=pixels;
				}
			}
			if (quarter) {
				const auto a=_mm_unpacklo_epi32(rows[0],rows[1]);
				const auto b=_mm_unpackhi_epi32(rows[0],rows[1]);
				const auto c=_mm_unpacklo_epi32(rows[2],rows[3]);
				const auto d=_mm_unpackhi_epi32(rows[2],rows[3]);
				rows[0]=_mm_unpacklo_epi64(a,c);
				rows[1]=_mm_unpackhi_epi64(a,c);
				rows[2]=_mm_unpacklo_epi64(b,d);
				rows[3]=_mm_unpackhi_epi64(b,d);
			}
			for (unsigned i=0;i<4;++i) {
				const unsigned u=Rotation==VideoRotation::Left ? width-1-x-i : x+i;
				const unsigned v=Rotation==VideoRotation::Half ? height-1-y-i : y+i;
				const unsigned col=quarter ? (Rotation==VideoRotation::Right ? height-y-4 : y)
					: (Rotation==VideoRotation::Half ? width-x-4 : x);
				auto* p=dst+size_t(quarter ? u : v)*pitch+col*4;
				const auto pixels=Rotation==VideoRotation::Half
					? _mm_shuffle_epi32(rows[i],_MM_SHUFFLE(0,1,2,3)) : rows[i];
				_mm_storeu_si128(reinterpret_cast<__m128i*>(p),pixels);
			}
		}
	}
}

template<VideoRotation Rotation,bool Ten>
inline void writeBgraBlocks(const uint8_t* src,const LinearSurface& layout,
	SdrMatrix matrix,uint8_t* dst,uint32_t pitch)
{
	writeBgraPlanes<Rotation,Ten,false>(src+layout.yOffset,src+layout.uvOffset,
		nullptr,layout.width,layout.height,layout.yPitch,layout.uvPitch,0,matrix,dst,pitch);
}
#endif

template<VideoRotation Rotation>
inline void writeBgra(const uint8_t* src,const LinearSurface& layout,
	SdrMatrix matrix,uint8_t* dst,uint32_t pitch)
{
#if defined(__SSE2__)
	if (!(layout.width%4) && !(layout.height%4)) {
		if (layout.p010) writeBgraBlocks<Rotation,true>(src,layout,matrix,dst,pitch);
		else writeBgraBlocks<Rotation,false>(src,layout,matrix,dst,pitch);
		return;
	}
#endif
	writeBgraScalar<Rotation>(src,layout,matrix,dst,pitch);
}
}
}
#endif
