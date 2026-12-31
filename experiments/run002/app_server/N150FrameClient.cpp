// SPDX-License-Identifier: MIT
#include "N150FrameClient.h"
#include "RenderAbi.h"

#include <algorithm>
#if defined(__SSE2__)
#include <emmintrin.h>
#endif
#ifdef N150_DESKTOP_QUALIFY
#include "N150Qualification.h"
#endif
#ifdef __HAIKU__
#include <OS.h>
#else
#include <chrono>
#endif
#include <fcntl.h>
#include <new>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace n150_render {
namespace {
int64_t sampleTime()
{
#ifdef __HAIKU__
	return system_time();
#else
	using namespace std::chrono;
	return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
#endif
}

constexpr unsigned W=N150_FRAME_WIDTH,H=N150_FRAME_HEIGHT;
constexpr size_t P=N150_FRAME_PITCH,B=N150_FRAME_BYTES;

bool valid(const n150_frame_rect& a,const n150_frame_rect* earlier,unsigned count)
{
	if (!a.w || !a.h || a.w>W || a.h>H || a.x>W-a.w || a.y>H-a.h)
		return false;
	if (a.op==N150_FRAME_FILL) {
		if (a.fromX || a.fromY) return false;
	} else if (a.op!=N150_FRAME_COPY || a.color || a.fromX>W-a.w || a.fromY>H-a.h)
		return false;
	for (unsigned i=0;i<count;++i) {
		const auto& b=earlier[i];
		if (a.x<b.x+b.w && b.x<a.x+a.w && a.y<b.y+b.h && b.y<a.y+a.h)
			return false;
	}
	return true;
}

void transfer(uint8_t* to,size_t toPitch,const uint8_t* from,size_t fromPitch,
	unsigned w,unsigned h)
{
	const size_t bytes=w*4;
	if (toPitch==bytes && fromPitch==bytes) {
		memcpy(to,from,bytes*h);
		return;
	}
	for (unsigned i=0;i<h;++i)
		memcpy(to+i*toPitch,from+i*fromPitch,bytes);
}

bool validLayer(const n150_frame_rect& a,LayerSource layer)
{
	if (a.op==N150_FRAME_FILL) return !layer.pixels && !layer.pitch;
	const uint64_t bytes=uint64_t(a.h-1)*layer.pitch+a.w*4;
	return a.fromX==a.x && a.fromY==a.y && layer.pixels && layer.pitch>=a.w*4
		&& bytes<=PTRDIFF_MAX && uintptr_t(layer.pixels)<=UINTPTR_MAX-bytes;
}

// x86_64 libroot compares byte-by-byte if either address is not word
// aligned. A one-pixel scroll makes that common in every row. Compare
// complete vectors only, without aligning down into unowned pixels.
// A zero gap still needs every byte checked, including the final one.
template<bool zero>
bool equalBytes(const uint8_t* a,const uint8_t* b,size_t length)
{
#if defined(__SSE2__)
	const auto difference=[&](size_t offset) {
		const auto v=_mm_loadu_si128(reinterpret_cast<const __m128i*>(a+offset));
		if constexpr (zero) return v;
		else return _mm_xor_si128(v,_mm_loadu_si128(reinterpret_cast<const __m128i*>(b+offset)));
	};
	const auto empty=[](__m128i v) {
		return _mm_movemask_epi8(_mm_cmpeq_epi8(v,_mm_setzero_si128()))==0xffff;
	};
	size_t i=0;
	for (;length-i>=64;i+=64) {
		const auto lo=_mm_or_si128(difference(i),difference(i+16));
		const auto hi=_mm_or_si128(difference(i+32),difference(i+48));
		if (!empty(_mm_or_si128(lo,hi))) return false;
	}
	for (;length-i>=16;i+=16)
		if (!empty(difference(i))) return false;
	for (;i<length;++i)
		if (a[i]!=(zero ? 0:b[i])) return false;
	return true;
#else
	if constexpr (!zero) return !memcmp(a,b,length);
	static constexpr uint8_t zeroes[16384]={};
	while (length) {
		const size_t bytes=std::min(length,sizeof(zeroes));
		if (memcmp(a,zeroes,bytes)) return false;
		a+=bytes;
		length-=bytes;
	}
	return true;
#endif
}

bool zeroGuard(const uint8_t* pointer,size_t length)
{
	return equalBytes<true>(pointer,nullptr,length);
}

// Only after normal validation, acquisition and owner polling. Matching
// geometry merely permits this comparison. It is never proof of contents.
bool sameLayers(Surface logical,const n150_frame_rect* rects,const LayerSource* layers,unsigned count)
{
	const auto sameRow=[&](unsigned i,unsigned y) {
		const auto& r=rects[i];
		const auto* row=logical.pixels+size_t(r.y+y)*logical.pitch+4*r.x;
		if (r.op==N150_FRAME_COPY)
			return equalBytes<false>(row,layers[i].pixels+size_t(y)*layers[i].pitch,4*r.w);
		for (unsigned x=0;x<r.w;++x)
			if (memcmp(row+4*x,&r.color,4)) return false;
		return true;
	};
	// Check both edges of every clip before walking its interior. A
	// change confined to a scrolling edge or a later window can then
	// reject early. A keep still requires every byte in every active row.
	for (unsigned i=0;i<count;++i) {
		const auto height=rects[i].h;
		if (!sameRow(i,0) || (height>1 && !sameRow(i,height-1))) return false;
	}
	for (unsigned i=0;i<count;++i)
		for (unsigned y=1;y+1<rects[i].h;++y)
			if (!sameRow(i,y)) return false;
	return true;
}

// A retained opaque band can change in only a few rows. Compare all
// selected spans on every row removed from either edge. A difference
// anywhere in a row retains that entire row in every clip. The middle
// is checked separately if more than one sparse band fits the wire ABI.
bool trimBand(Surface logical,n150_frame_rect* rects,const LayerSource* layers,
	unsigned count,unsigned& first,size_t& bytes)
{
	const auto sameRow=[&](unsigned y) {
		const auto* line=logical.pixels+size_t(rects[0].y+y)*logical.pitch;
		for (unsigned i=0;i<count;++i) {
			const auto* source=layers[i].pixels+size_t(y)*layers[i].pitch;
			if (!equalBytes<false>(line+4*rects[i].x,source,4*rects[i].w)) return false;
		}
		return true;
	};
	const unsigned height=rects[0].h;
	while (first<height && sameRow(first)) ++first;
	if (first==height) return true;
	unsigned end=height;
	while (end>first+1 && sameRow(end-1)) --end;
	if (!first && end==height) return false;
	for (unsigned i=0;i<count;++i) {
		rects[i].y+=first;
		rects[i].fromY=rects[i].y;
		rects[i].h=end-first;
	}
	bytes=bytes/height*(end-first);
	return false;
}

// Matching opaque windows can have two distant edits with a long unchanged
// interior. Omit only complete rows that were compared against the locked
// logical surface. Choose the largest gaps that fit the existing frame ABI;
// preserve the original order of clips in each resulting band. No new GPU
// operations, ownership, or proof rules are introduced by this projection.
bool splitBand(Surface logical,n150_frame_rect* rects,const LayerSource* layers,
	unsigned& count,unsigned& first,size_t& bytes,LayerSource* projected)
{
	const unsigned budget=N150_FRAME_MAX/count-1;
	const unsigned height=rects[0].h;
	constexpr unsigned minGap=4;
	if (!budget || height<minGap+2) return false;
	const auto sameRow=[&](unsigned y) {
		const auto* line=logical.pixels+size_t(rects[0].y+y)*logical.pitch;
		for (unsigned i=0;i<count;++i) {
			const auto* source=layers[i].pixels+size_t(first+y)*layers[i].pitch;
			if (!equalBytes<false>(line+4*rects[i].x,source,4*rects[i].w)) return false;
		}
		return true;
	};
	struct Gap { unsigned start,end; };
	Gap gaps[N150_FRAME_MAX];
	unsigned used=0;
	// trimBand left a changed row at both ends. The interior alone can
	// be split. Ignore very short gaps to bound extra rectangle setup.
	for (unsigned y=1;y+1<height;) {
		if (!sameRow(y)) { ++y; continue; }
		const auto start=y++;
		while (y+1<height && sameRow(y)) ++y;
		const Gap gap{start,y};
		if (gap.end-gap.start<minGap) continue;
		if (used<budget) gaps[used++]=gap;
		else {
			unsigned worst=0;
			for (unsigned i=1;i<used;++i) {
				const auto a=gaps[i],b=gaps[worst];
				if (a.end-a.start<b.end-b.start
					|| (a.end-a.start==b.end-b.start && a.start>b.start)) worst=i;
			}
			if (gap.end-gap.start>gaps[worst].end-gaps[worst].start) gaps[worst]=gap;
		}
	}
	if (!used) return false;
	unsigned kept=height;
	for (unsigned i=0;i<used;++i) kept-=gaps[i].end-gaps[i].start;
	const auto projectedBytes=bytes/height*kept;
	// Do not multiply GPU commands when the resulting image still takes
	// the dense transport path. The ordinary band remains valid.
	if (projectedBytes>B/3) return false;
	std::sort(gaps,gaps+used,[](Gap a,Gap b) { return a.start<b.start; });
	n150_frame_rect original[N150_FRAME_MAX];
	memcpy(original,rects,count*sizeof(*rects));
	unsigned next=0,start=0;
	for (unsigned band=0;band<=used;++band) {
		const auto end=band==used ? height:gaps[band].start;
		for (unsigned i=0;i<count;++i) {
			auto r=original[i];
			r.y+=start;
			r.fromY=r.y;
			r.h=end-start;
			projected[next]={layers[i].pixels+size_t(first+start)*layers[i].pitch,layers[i].pitch};
			rects[next++]=r;
		}
		if (band!=used) start=gaps[band].end;
	}
	count=next;
	first=0;
	bytes=projectedBytes;
	return true;
}

// Outside the destination, output must match the immutable input.
// In a clean image only source minus destination needs seeding. Its
// complement is either a zero gap or overwritten by poison. Clear the
// very same spans after verification, even for disjoint translations.
template<bool clear>
void sourceGuards(const uint8_t* in,uint8_t* out,const n150_frame_rect& r)
{
	const unsigned dx=r.fromX<r.x ? r.x-r.fromX:r.fromX-r.x;
	const size_t bytes=4*r.w,side=4*std::min(dx,r.w);
	for (unsigned y=r.fromY;y<r.fromY+r.h;++y) {
		const bool outside=y<r.y || y>=r.y+r.h;
		const size_t n=outside ? bytes:side;
		if (!n) continue;
		const size_t pos=y*P+4*r.fromX+(r.fromX<r.x ? 0:bytes-n);
		if constexpr (clear) memset(out+pos,0,n);
		else memcpy(out+pos,in+pos,n);
	}
}

// Restore only the spans prepared in a sparse image. For fragmented
// moves the wire coordinates already describe the gathered projection.
// A shifted COPY also seeded the exposed source in the output guards.
void clearProjection(uint8_t* in,uint8_t* out,const n150_frame_command& cmd)
{
	const auto offset=[](unsigned x,unsigned y) { return y*P+4*x; };
	for (unsigned i=0;i<cmd.count;++i) {
		const auto& r=cmd.rect[i];
		if (r.op==N150_FRAME_COPY && (r.fromX!=r.x || r.fromY!=r.y))
			sourceGuards<true>(in,out,r);
		for (unsigned y=0;y<r.h;++y) {
			const auto dst=offset(r.x,r.y+y);
			if (r.op==N150_FRAME_COPY) {
				const auto src=offset(r.fromX,r.fromY+y);
				memset(in+src,0,4*r.w);
			}
			memset(out+dst,0,4*r.w);
		}
	}
}

// Clear the old footprint minus a rectangle the next request overwrites.
// When both images have the same coverage, walk each exposed span once.
void clearExposed(uint8_t* a,uint8_t* b,const n150_frame_rect& old,const n150_frame_rect& next)
{
	const unsigned right=old.x+old.w;
	const unsigned left=std::max(old.x,next.x);
	const unsigned end=std::min(right,next.x+next.w);
	if (left==old.x && end==right && old.y>=next.y && old.y+old.h<=next.y+next.h) return;
	for (unsigned y=old.y;y<old.y+old.h;++y) {
		const auto clear=[&](unsigned x,unsigned width) {
			memset(a+y*P+4*x,0,4*width);
			if (b) memset(b+y*P+4*x,0,4*width);
		};
		if (y<next.y || y>=next.y+next.h || left>=end) clear(old.x,old.w);
		else {
			if (old.x<left) clear(old.x,left-old.x);
			if (end<right) clear(end,right-end);
		}
	}
}

// A verified COPY left input data in S and output data in S union D.
// prepareCopy replaces all of the new S in both images (sourceGuards
// covers S minus D in output) and poisons all of the new D. A FILL has
// no input data and only poisons D. Never infer contents from geometry.
void clearPrevious(uint8_t* in,uint8_t* out,const n150_frame_rect& old,const n150_frame_rect& next)
{
	const auto source=[](n150_frame_rect r) {
		r.x=r.fromX;
		r.y=r.fromY;
		return r;
	};
	if (old.op==N150_FRAME_COPY) {
		if (next.op==N150_FRAME_COPY)
			clearExposed(in,out,source(old),source(next));
		else {
			clearExposed(in,nullptr,source(old),{});
			clearExposed(out,nullptr,source(old),next);
		}
		if (old.x==old.fromX && old.y==old.fromY) return;
	}
	clearExposed(out,nullptr,old,next);
}

// A single COPY has exactly one source and destination span per row.
// Read each borrowed pixel once and write the snapshot and poison together.
// With dirty scratch, zero only their complements. For a shifted scroll,
// seed the exposed source guards from the snapshot after gap initialization.
void prepareCopy(LayerSource source,uint8_t* in,uint8_t* out,const n150_frame_rect& r,bool alreadyClear)
{
	const size_t bytes=r.w*4;
	size_t src=r.fromY*P+4*r.fromX,dst=r.y*P+4*r.x;
	if (!alreadyClear) {
		memset(in,0,src);
		memset(out,0,dst);
	}
	for (unsigned y=0;y<r.h;++y) {
		const auto* pixels=source.pixels+size_t(y)*source.pitch;
		size_t k=0;
#if defined(__SSE2__)
		for (;k+16<=bytes;k+=16) {
			const auto pixel=_mm_loadu_si128(reinterpret_cast<const __m128i*>(pixels+k));
			_mm_storeu_si128(reinterpret_cast<__m128i*>(in+src+k),pixel);
			_mm_storeu_si128(reinterpret_cast<__m128i*>(out+dst+k),_mm_xor_si128(pixel,_mm_set1_epi32(-1)));
		}
#endif
		for (;k<bytes;k+=4) {
			uint32_t pixel;
			memcpy(&pixel,pixels+k,4);
			memcpy(in+src+k,&pixel,4);
			pixel=~pixel;
			memcpy(out+dst+k,&pixel,4);
		}
		if (!alreadyClear && bytes<P && y+1<r.h) {
			memset(in+src+bytes,0,P-bytes);
			memset(out+dst+bytes,0,P-bytes);
		}
		src+=P;
		dst+=P;
	}
	if (!alreadyClear) {
		src-=P-bytes;
		dst-=P-bytes;
		memset(in+src,0,B-src);
		memset(out+dst,0,B-dst);
	}
	// Seeding after gap initialization also handles both directions
	// of diagonal overlap. All guard values come from the snapshot.
	if (r.fromX!=r.x || r.fromY!=r.y) sourceGuards<false>(in,out,r);
}

// All sources in an opaque COPY band map to their destination coordinates.
// clean guarantees that the two scratch images, including gaps, are zero.
// Touch neighboring clips on the same scanline while they are still hot.
// The commit pass runs only after the full command and readback checks.
template<bool commit>
void copyBand(Surface logical,uint8_t* in,uint8_t* out,const n150_frame_rect* rects,
	const LayerSource* layers,unsigned count,unsigned first=0)
{
	for (unsigned y=0;y<rects[0].h;++y) {
		const auto row=rects[0].y+y;
		for (unsigned n=0;n<count;++n) {
			const auto x=4*rects[n].x,bytes=4*rects[n].w;
			auto* const a=in+row*P+x;
			auto* const b=out+row*P+x;
			auto* const target=logical.pixels+size_t(row)*logical.pitch+x;
			const auto* const source=commit ? nullptr:
				layers[n].pixels+size_t(first+y)*layers[n].pitch;
			unsigned k=0;
#if defined(__SSE2__)
			for (;k+16<=bytes;k+=16) {
				if constexpr (commit) {
					const auto pixel=_mm_loadu_si128(reinterpret_cast<const __m128i*>(b+k));
					_mm_storeu_si128(reinterpret_cast<__m128i*>(target+k),pixel);
					_mm_storeu_si128(reinterpret_cast<__m128i*>(a+k),_mm_setzero_si128());
					_mm_storeu_si128(reinterpret_cast<__m128i*>(b+k),_mm_setzero_si128());
				} else {
					const auto pixel=_mm_loadu_si128(reinterpret_cast<const __m128i*>(source+k));
					_mm_storeu_si128(reinterpret_cast<__m128i*>(a+k),pixel);
					_mm_storeu_si128(reinterpret_cast<__m128i*>(b+k),_mm_xor_si128(pixel,_mm_set1_epi32(-1)));
				}
			}
#endif
			for (;k<bytes;k+=4) {
				uint32_t pixel;
				if constexpr (commit) {
					memcpy(target+k,b+k,4);
					memset(a+k,0,4);
					memset(b+k,0,4);
				} else {
					memcpy(&pixel,source+k,4);
					memcpy(a+k,&pixel,4);
					pixel=~pixel;
					memcpy(b+k,&pixel,4);
				}
			}
		}
	}
}

// The compositor's largest visible fragments may have unrelated row
// ranges. Keep each contiguous band in command order. Never extend a
// borrowed window source over gaps, or trim separate bands together.
template<bool commit>
void copyClips(Surface logical,uint8_t* in,uint8_t* out,const n150_frame_rect* rects,
	const LayerSource* layers,unsigned count,unsigned first=0)
{
	unsigned begin=0;
	while (begin<count) {
		unsigned end=begin+1;
		while (end<count && rects[end].y==rects[begin].y && rects[end].h==rects[begin].h)
			++end;
		copyBand<commit>(logical,in,out,rects+begin,layers+begin,end-begin,first);
		begin=end;
	}
}

bool verifyClips(const uint8_t* in,const uint8_t* out,const n150_frame_command& command)
{
	// Only the active clips can contain data. Sweep their vertical
	// edges (at most twice the clip count). For each strip, compare the
	// full span between its outer clips, including all interior holes.
	// Compare every remaining output byte against immutable zeroes.
	size_t at=0;
	for (unsigned y=0;y<H;) {
		unsigned next=H,left=W,right=0;
		for (unsigned i=0;i<command.count;++i) {
			const auto& r=command.rect[i];
			if (y<r.y) {
				next=std::min(next,r.y);
			} else if (y<r.y+r.h) {
				next=std::min(next,r.y+r.h);
				left=std::min(left,r.x);
				right=std::max(right,r.x+r.w);
			}
		}
		if (!right) {
			y=next;
			continue;
		}
		const size_t width=4*(right-left);
		for (;y<next;++y) {
			const size_t start=size_t(y)*P+4*left;
			if (!zeroGuard(out+at,start-at) || !equalBytes<false>(in+start,out+start,width))
				return false;
			at=start+width;
		}
	}
	return zeroGuard(out+at,B-at);
}

// A constant poison can equal a perfectly valid flat fill. Before EXEC
// invert expected writes and preserve gap guards. After EXEC independently
// compare all returned bytes before allowing any logical surface store.
template<bool poison>
bool readback(const uint8_t* in,uint8_t* out,const n150_frame_command& c,bool clean=false)
{
	size_t first=B,last=0;
	if constexpr (!poison) {
		// In-place copies and fills leave every gap zero. Only shifted
		// sources can extend outside the destination mask. Compare the
		// entire envelope of those sources against the snapshot.
		bool identity=true;
		for (unsigned i=0;i<c.count;++i) {
			const auto& r=c.rect[i];
			if (r.op==N150_FRAME_FILL) identity=false;
			else if (r.fromX!=r.x || r.fromY!=r.y) {
				identity=false;
				const size_t at=r.fromY*P+4*r.fromX;
				first=std::min(first,at);
				last=std::max(last,at+(r.h-1)*P+4*r.w);
			}
		}
		if (identity) return equalBytes<false>(in,out,B);
	}
	const auto span=[](const uint8_t* src,uint8_t* dst,size_t bytes) {
		if constexpr (!poison) return equalBytes<false>(src,dst,bytes);
		size_t i=0;
		for (;i+8<=bytes;i+=8) {
			uint64_t word;
			memcpy(&word,src+i,8);
			word=~word;
			memcpy(dst+i,&word,8);
		}
		for (;i<bytes;++i) dst[i]=uint8_t(~src[i]);
		return true;
	};
	const auto guard=[&](size_t at,size_t bytes) {
		if constexpr (!poison) {
			if (at<first) {
				const auto n=std::min(bytes,first-at);
				if (!zeroGuard(out+at,n)) return false;
				at+=n;
				bytes-=n;
			}
			if (at<last) {
				const auto n=std::min(bytes,last-at);
				if (!equalBytes<false>(in+at,out+at,n)) return false;
				at+=n;
				bytes-=n;
			}
			return zeroGuard(out+at,bytes);
		}
		if (bytes && !clean) memcpy(out+at,in+at,bytes);
		return true;
	};
	const n150_frame_rect* order[N150_FRAME_MAX];
	for (unsigned n=0;n<c.count;++n) order[n]=&c.rect[n];
	std::sort(order,order+c.count,[](const n150_frame_rect* a,const n150_frame_rect* b) {
		return a->x<b->x;
	});
	size_t pos=0;
	for (unsigned y=0;y<H;++y) {
		for (unsigned n=0;n<c.count;++n) {
			const auto& r=*order[n];
			if (y<r.y || y>=r.y+r.h) continue;
			const size_t start=y*P+4*r.x;
			if (!guard(pos,start-pos)) return false;
			if (r.op==N150_FRAME_COPY) {
				const size_t src=(r.fromY+y-r.y)*P+4*r.fromX;
				if (!span(in+src,out+start,4*r.w)) return false;
			} else {
				const uint32_t invalid=~r.color;
				size_t x=0;
#if defined(__SSE2__)
				const auto color=_mm_set1_epi32(int32_t(poison ? invalid:r.color));
				for (;x+4<=r.w;x+=4) {
					auto* p=reinterpret_cast<__m128i*>(out+start+4*x);
					if constexpr (poison) _mm_storeu_si128(p,color);
					else if (_mm_movemask_epi8(_mm_cmpeq_epi8(_mm_loadu_si128(p),color))!=0xffff)
						return false;
				}
#endif
				for (;x<r.w;++x) {
					if constexpr (poison) memcpy(out+start+4*x,&invalid,4);
					else if (memcmp(&r.color,out+start+4*x,4)) return false;
				}
			}
			pos=start+4*r.w;
		}
	}
	return guard(pos,B-pos);
}
}

void FrameLatency::add(uint64_t elapsed)
{
	us[count++ % capacity]=elapsed;
	totalUs+=elapsed;
}

FrameLatency::Report FrameLatency::summarize()
{
	const unsigned n=count<capacity ? unsigned(count):capacity;
	if (!n) return {};
	std::sort(us,us+n);
	const auto percentile=[&](unsigned p) { return us[(n*p+99)/100-1]; };
	return {n,percentile(50),percentile(95),percentile(99),us[n-1]};
}

bool FrameClient::qualify(uint32_t op)
{
	// Both VCS tests consume the same exclusive pause.
	const unsigned bit=(op==N150_FRAME_VCS_IDR || op==N150_FRAME_VCS_IP) ? 1:
		op==N150_FRAME_RCS_DRAW ? 2:op==N150_FRAME_FINISH ? 4:
		op==N150_FRAME_HEVC_MAIN ? 8:op==N150_FRAME_HEVC_MAIN10 ? 16:
		op==N150_FRAME_VP9_0 ? 32:op==N150_FRAME_VP9_2 ? 64:0;
	auto& t=fTraffic;
	if (!bit || (fQualified&bit) || fStopped || fFd<0 || !t.generation || !t.client
		|| !t.source || !t.destination || t.source==t.destination
		|| fAwaitPeerFrame || !fCompletedDesktop || fCompletedDesktop!=fDesktop
		|| !t.completed || t.completed==UINT64_MAX
		|| t.completed!=t.submitted) return false;
	n150_frame_command cmd{};
	cmd.version=N150_FRAME_VERSION;
	cmd.operation=op;
	cmd.generation=t.generation;
	cmd.client=t.client;
	cmd.source=t.source;
	cmd.destination=t.destination;
	cmd.completed=t.completed;
	auto expected=cmd;
	expected.verified=1;
	fQualified|=bit;
	fAwaitPeerFrame=true;
	++t.controls;
	if (::ioctl(fFd,N150_FRAME_CONTROL,&cmd,sizeof(cmd))!=0) return fail();
	if (cmd.operation==N150_FRAME_NOT_STARTED) {
		if (op==N150_FRAME_FINISH) return fail();
		expected.operation=N150_FRAME_NOT_STARTED;
		expected.verified=0;
		if (memcmp(&cmd,&expected,sizeof(cmd))) return fail();
		return false;
	}
	if (memcmp(&cmd,&expected,sizeof(cmd))) return fail();
	if (op==N150_FRAME_FINISH) {
		fStopped=true;
		const int fd=fFd;
		fFd=-1;
		return ::close(fd)==0;
	}
	return true;
}

FrameClient::~FrameClient()
{
	if (fFd>=0) ::close(fFd);
	delete[] fScratch;
}

bool FrameClient::fail()
{
	fStopped=true;
	++fTraffic.failed;
	if (fFd>=0) ::close(fFd);
	fFd=-1;
	return false;
}

bool FrameClient::acquire(int64_t now)
{
	if (fFd>=0) return true;
	if (fStopped || now<fRetry || now>INT64_MAX-1000000) return false;
	fRetry=now+1000000;
	fFd=::open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	if (fFd<0) return false;
	n150_frame_command cmd{};
	cmd.version=N150_FRAME_VERSION;
	cmd.operation=N150_FRAME_ACQUIRE;
	auto expected=cmd;
	++fTraffic.controls;
	if (::ioctl(fFd,N150_FRAME_CONTROL,&cmd,sizeof(cmd))!=0) {
		// No EXEC was sent. The service may not be ready yet.
		if (::close(fFd)!=0) {
			fFd=-1;
			return fail();
		}
		fFd=-1;
		return false;
	}
	expected.generation=cmd.generation;
	expected.client=cmd.client;
	expected.source=cmd.source;
	expected.destination=cmd.destination;
	if (!cmd.generation || !cmd.client || !cmd.source || !cmd.destination
		|| cmd.source==cmd.destination || memcmp(&cmd,&expected,sizeof(cmd)))
		return fail();
	fScratch=new(std::nothrow) uint8_t[2*B];
	if (!fScratch) return fail();
	fTraffic.generation=cmd.generation;
	fTraffic.client=cmd.client;
	fTraffic.source=cmd.source;
	fTraffic.destination=cmd.destination;
	return true;
}

bool FrameClient::submit(const DesktopQueue& queue,Surface logical,Surface front,
	unsigned rotation,uint64_t generation,const n150_frame_rect* rects,
	unsigned count,int64_t nowUs,const LayerSource* layers,const Surface* window)
{
	const auto start=sampleTime();
	auto& t=fTraffic;
	const unsigned geometryCount=count;
	const bool previousLayers=fLayerCount==count && fDesktop==generation;
	// A successful WindowBuffer write cannot touch the logical desktop.
	// Retain only the layer geometry across that write, never its borrowed
	// pointers or data. trimBand/sameLayers must still compare live pixels.
	const unsigned savedLayers=window && fDesktop==generation ? fLayerCount:0;
	fLayerCount=0;
	fKept=false;
	++t.attempted;
	if (layers) ++t.layerAttempts;
	++t.rejected;
	if (!rects || !count || count>N150_FRAME_MAX || nowUs<0 || !generation
		|| generation==UINT64_MAX || generation<fDesktop || t.completed==UINT64_MAX
		|| (rotation!=90 && rotation!=270) || logical.width!=W || logical.height!=H
		|| front.pitch!=H*4 || front.width!=H || front.height!=W
		|| !queue.canReadCompleted(logical,front,rotation,generation,{generation,true})
		|| (generation==fDesktop && (fLogical!=uintptr_t(logical.pixels)
			|| fFront!=uintptr_t(front.pixels) || fPitch!=logical.pitch || fRotation!=rotation))) {
		++t.invalid;
		return false;
	}
	// The screen and orientation are still the identity of the fd.
	// Window coordinates are relative to the real top-left allocation,
	// never to WindowBuffer::Bits(), which may precede the allocation.
	const auto disjoint=[](Surface a,Surface b) {
		const uintptr_t x=uintptr_t(a.pixels),y=uintptr_t(b.pixels);
		return x<=y ? a.bytes<=y-x:b.bytes<=x-y;
	};
	if (window && (layers || !window->valid() || window->width>W || window->height>H
		|| (window->pitch&3) || (uintptr_t(window->pixels)&3)
		|| !disjoint(*window,logical) || !disjoint(*window,front))) {
		++t.invalid;
		return false;
	}
	n150_frame_command cmd{};
	for (unsigned i=0;i<count;++i) {
		cmd.rect[i]=rects[i];
		const auto& box=cmd.rect[i];
		if (window && (box.w>window->width || box.h>window->height
			|| box.x>window->width-box.w || box.y>window->height-box.h
			|| box.op!=cmd.rect[0].op
			|| (box.op==N150_FRAME_COPY && (box.fromX>window->width-box.w
				|| box.fromY>window->height-box.h)))) {
			++t.invalid;
			return false;
		}
		if (!valid(cmd.rect[i],cmd.rect,i)
			|| (layers && !validLayer(cmd.rect[i],layers[i]))) {
			++t.invalid;
			return false;
		}
	}
	const auto failures=t.failed;
	if (!acquire(nowUs)) {
		if (t.failed==failures) ++t.unavailable;
		return false;
	}
#ifdef N150_DESKTOP_QUALIFY
	// Only the selected experimental image polls the owner's explicit
	// request. No new fd or independent role, never wait on an IPC port.
	// A rotation/remap may enter with the previous frame receipt. Do not
	// consume a peer or FINISH request until the new geometry has itself
	// completed, even after a pre-transfer DEFERRED reply updated fDesktop.
	if (!fAwaitPeerFrame && t.completed && fCompletedDesktop==generation
		&& nowUs>=fNextCheck && nowUs<INT64_MAX-100000) {
		fNextCheck=nowUs+100000;
		n150_qualification::service(*this);
		if (fStopped) return false;
	}
#endif
	size_t upload=0,download=0;
	bool fills=true,copies=true;
	for (unsigned i=0;i<count;++i) {
		download+=4*cmd.rect[i].w*cmd.rect[i].h;
		fills&=cmd.rect[i].op==N150_FRAME_FILL;
		copies&=cmd.rect[i].op==N150_FRAME_COPY;
	}
	// Eligibility for row comparison is independent of scratch reuse.
	// In particular, a changed stripe on a large window can become a
	// sparse submission even when its previous frame was dense.
	const bool band=layers && copies && std::all_of(cmd.rect,cmd.rect+count,[&](const n150_frame_rect& r) {
		return r.y==cmd.rect[0].y && r.h==cmd.rect[0].h;
	});
	// Even an unchanged opaque layer must submit after the peer turn.
	const bool matching=!fAwaitPeerFrame && previousLayers && layers
		&& !memcmp(fLayerRects,cmd.rect,count*sizeof(*rects));
	unsigned first=0;
	if (matching && (band ? trimBand(logical,cmd.rect,layers,count,first,download)
		: sameLayers(logical,cmd.rect,layers,count))) {
		// The selected opaque base already exists in the locked logical
		// buffer. Leave the regular remaining bands and presentation intact.
		// A keep is neither a failed request nor a verified BLT.
		--t.attempted;
		--t.layerAttempts;
		--t.rejected;
		fKept=true;
		fLayerCount=count;
		++t.keptFrames;
		for (unsigned i=0;i<count;++i)
			t.keptPixels+=cmd.rect[i].w*cmd.rect[i].h;
		return true;
	}
	LayerSource projected[N150_FRAME_MAX];
	if (matching && band && splitBand(logical,cmd.rect,layers,count,first,download,projected))
		layers=projected;
	// Layer sources coincide with their destinations. A direct BView
	// fill has no input. A direct scroll can restore both scratch images
	// by clearing every source AND destination after the last commit.
	// A fragmented window scroll and its unclipped counterpart share
	// the same bound. Projected fragments have disjoint destinations.
	const bool sparse=(layers || fills || window)
		? download<=B/3 : copies && download<=B/6;
	const bool sparseClean=sparse && fScratchClear;
	// A sparse CopyRegion has disjoint destinations but may have
	// intersecting sources. Gather from the validated original spans
	// into their final locations in the private input. This keeps both
	// DMA images eligible for consecutive sparse staging. BLTs still
	// copy between distinct surfaces and every byte is verified before
	// any write to the logical image. Never treat a move as a layer.
	const bool move=!layers && sparse && copies && count>1;
	LayerSource sources[N150_FRAME_MAX];
	if (move) for (unsigned i=0;i<count;++i) {
		auto& r=cmd.rect[i];
		const Surface& src=window ? *window:logical;
		sources[i]={src.pixels+size_t(r.fromY)*src.pitch+4*r.fromX,src.pitch};
		r.fromX=r.x;
		r.fromY=r.y;
	}
	const bool clips=move || (layers && sparseClean && copies);
	fLogical=uintptr_t(logical.pixels);
	fFront=uintptr_t(front.pixels);
	fDesktop=generation;
	fRotation=rotation;
	fPitch=logical.pitch;
	// Never retain a window pointer. Window batches are either disjoint
	// constant fills or overlap-safe copies. Gather once and commit
	// only after the same kernel echo, completion and pixel checks.
	if (window) logical=*window;
	auto* const in=fScratch;
	auto* const out=in+B;
	// Parallel drawing can own unrelated windows. Project the live source
	// and destination spans onto one immutable 1920x1200 snapshot. Unowned
	// bytes are deterministic zero, never sampled from another window.
	const auto at=[&](unsigned x,unsigned y) {
		return logical.pixels+size_t(y)*logical.pitch+4*x;
	};
	const auto offset=[](unsigned x,unsigned y) { return y*P+4*x; };
	const auto& single=cmd.rect[0];
	bool fused=count==1 && copies && !clips && (layers || (window && !sparseClean));
#if defined(N150_OVERLAP_SCROLL) && N150_OVERLAP_SCROLL
	if (!window && !layers && copies && count==1 && !sparse) {
		const unsigned dx=single.fromX<single.x ? single.x-single.fromX:single.fromX-single.x;
		const unsigned dy=single.fromY<single.y ? single.y-single.fromY:single.fromY-single.y;
		fused=dx<single.w && dy<single.h && (single.w-dx)*(single.h-dy)>=W*H/2;
	}
#endif
	const bool singleProjection=fused || (count==1 && fills);
	const bool reuse=singleProjection && fDenseRect.w;
	if (reuse) clearPrevious(in,out,fDenseRect,single);
	const bool clean=sparseClean || reuse || (singleProjection && fScratchClear);
	if (!fused && !clean && (count!=1 || single.op!=N150_FRAME_COPY
		|| single.w!=W || single.h!=H)) memset(in,0,B);
	if (fused) {
		const LayerSource source=layers
			? LayerSource{layers[0].pixels+size_t(first)*layers[0].pitch,layers[0].pitch}
			: LayerSource{at(single.fromX,single.fromY),logical.pitch};
		prepareCopy(source,in,out,single,clean);
		upload=download;
		if (layers) t.layerInput+=upload;
	} else if (clips) {
		if (!clean) memset(out,0,B);
		copyClips<false>(logical,in,out,cmd.rect,move ? sources:layers,count,first);
		upload=download;
		if (layers) t.layerInput+=upload;
	} else for (unsigned i=0;i<count;++i) {
		const auto& r=cmd.rect[i];
		const size_t bytes=4*r.w*r.h;
		if (r.op==N150_FRAME_FILL) continue;
		upload+=bytes;
		const auto* pixels=layers ? layers[i].pixels+size_t(first)*layers[i].pitch:at(r.fromX,r.fromY);
		const auto pitch=layers ? layers[i].pitch:logical.pitch;
		const auto src=offset(r.fromX,r.fromY);
		transfer(in+src,P,pixels,pitch,r.w,r.h);
		if (clean && (r.fromX!=r.x || r.fromY!=r.y))
			sourceGuards<false>(in,out,r);
		if (layers) t.layerInput+=bytes;
	}
	cmd.version=N150_FRAME_VERSION;
	cmd.operation=N150_FRAME_REGIONS;
	cmd.count=count;
	fScratchClear=false;
	fDenseRect.w=0;
	if (!clips && !fused) readback<true>(in,out,cmd,clean);
#ifdef N150_LAYER_ADMISSION_US
	// Optional admission limit, never a GPU timeout. Before assigning a
	// sequence number, a late fragmented layer batch may still leave all
	// drawing to the original CPU bands. Once REGIONS enters ioctl all
	// existing terminal failure rules apply, including for a lost reply.
	static_assert(N150_LAYER_ADMISSION_US>0,"positive layer preparation limit");
	if (layers && sparse && count>1 && t.layerFrames) {
		const int64_t ready=sampleTime();
		if (start<0 || ready<start || ready-start>=N150_LAYER_ADMISSION_US) {
			// No command has reached the service. Layer COPY coordinates
			// coincide, FILL has no source, and gaps are zero. Restore just
			// the prepared spans. Never keep a skipped layer's geometry.
			clearProjection(in,out,cmd);
			fScratchClear=true;
			return false;
		}
	}
#endif
	cmd.generation=t.generation;
	cmd.client=t.client;
	cmd.source=t.source;
	cmd.destination=t.destination;
	t.submitted=cmd.submitted=t.completed+1;
	cmd.completed=t.completed;
	cmd.input=uintptr_t(in);
	cmd.output=uintptr_t(out);
	auto expected=cmd;
	expected.completed=cmd.submitted;
	expected.verified=1;
	++t.controls;
	++t.issued;
	if (::ioctl(fFd,N150_FRAME_CONTROL,&cmd,sizeof(cmd))!=0)
		return fail();
	if (cmd.operation==N150_FRAME_DEFERRED) {
		expected.operation=N150_FRAME_DEFERRED;
		expected.submitted=0;
		expected.completed=t.completed;
		expected.verified=0;
		if (memcmp(&cmd,&expected,sizeof(cmd))) return fail();
		// The exact refusal is returned before the first transfer. Clear
		// our prepared bytes, including poison and exposed source guards.
		// A refused clip batch never reaches copyClips<true> below.
		// Never retain geometry or reuse pixels after the CPU paints.
		if (sparse) {
			clearProjection(in,out,expected);
			fScratchClear=true;
			++t.deferredSparse;
		}
		++t.deferred;
		t.deferredPixels+=download/4;
		const auto end=sampleTime();
		if (start>=0 && end>=start) {
			const auto duration=uint64_t(end-start);
			t.deferredUs+=duration;
			t.deferredMaxUs=std::max(t.deferredMaxUs,duration);
		}
		--t.issued;
		t.submitted=t.completed;
		++t.unavailable;
		return false;
	}
	t.uploaded+=upload;
	t.downloaded+=download;
	if (memcmp(&cmd,&expected,sizeof(cmd)) || (clips ? !verifyClips(in,out,expected)
		: !readback<false>(in,out,expected)))
		return fail();

	if (clips) {
		copyClips<true>(logical,in,out,expected.rect,move ? sources:layers,count);
		if (layers) t.layerPixels+=download/4;
		t.pixels+=download/4;
		t.committed+=download;
	} else for (unsigned i=0;i<count;++i) {
		const auto& r=expected.rect[i];
		transfer(at(r.x,r.y),logical.pitch,out+offset(r.x,r.y),P,r.w,r.h);
		if (layers) t.layerPixels+=r.w*r.h;
		t.pixels+=r.w*r.h;
		t.committed+=4*r.w*r.h;
	}
	// A source fragment can intersect another destination. Clearing in
	// command order before committing the last target would destroy data.
	if (sparse && !clips) clearProjection(in,out,expected);
	fScratchClear=sparse;
	if (!sparse && singleProjection) fDenseRect=expected.rect[0];
	if (sparse && layers) {
		t.clearedBytes+=upload+download;
		if (sparseClean) {
			++t.guardFrames;
			t.guardBytes+=2*B-upload-download;
		}
	}
	if (layers) {
		// Commit only after the exact echo and pixel checks. Retain no
		// pointers into the borrowed windows or their CPU remainder.
		// A trimmed wire request does not replace the original geometry.
		if (!matching) memcpy(fLayerRects,expected.rect,geometryCount*sizeof(*rects));
		fLayerCount=geometryCount;
		++t.layerFrames;
	}
	if (count>1) {
		++t.batches;
		if (!window && !layers && copies) {
			++t.moveBatches;
			t.moveRects+=count;
			t.movePixels+=download/4;
		}
	} else if (cmd.rect[0].op==N150_FRAME_FILL) ++t.fills;
	else ++t.copies;
	if (window) fLayerCount=savedLayers;
	if (window && count>1 && copies) {
		// Isolate fragmented moves from the single-copy and multi-fill
		// counters used by the fixed BView workload.
		++t.windowMoves;
		t.windowMoveRects+=count;
		t.windowMovePixels+=download/4;
	} else if (window) {
		if (count>1) ++t.windowBatches;
		else if (fills) ++t.windowFills;
		else ++t.windowCopies;
		t.windowPixels+=download/4;
	}
	t.completed=cmd.completed;
	fCompletedDesktop=generation;
	++t.verified;
	fAwaitPeerFrame=false;
	--t.rejected;
	const auto end=sampleTime();
	if (start>=0 && end>=start) fLatency.add(end-start);
	return true;
}
} // namespace n150_render
