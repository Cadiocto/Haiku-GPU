// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_CPU_SCENE_H
#define RENKU_RUN002_CANDIDATE_CPU_SCENE_H
#include "Run002YuvDisplay.h"
#include "Run002StageTile.h"

// User-mode RAM test, after a clean BCS0 return. No device handle, mappings
// or video/3D submissions. Compare the app_server tile path with direct
// media conversion, independently checking the color and destination index.
inline bool n150_cpu_scene()
{
	using namespace n150_media;
	constexpr unsigned w=64,h=32;
	static uint8_t input[w*h*3];
	static uint32_t logical[w*h],tile[w*h+2],direct[w*h+2];
	constexpr uint8_t yuv[][3]={{16,128,128},{65,97,195},{166,165,89},{235,128,128}};
	// Independent limited-range BT.601 and BT.709 values rounded to nearest.
	constexpr uint8_t bgr[2][4][3]={
		{{0,0,0},{0,15,164},{249,192,112},{255,255,255}},
		{{0,0,0},{0,28,177},{253,188,105},{255,255,255}}};
	const auto index=[](unsigned x,unsigned y) { return (x/6+3*(y/10))%4; };
	for (unsigned depth=0;depth<2;++depth) {
		const unsigned step=1+depth,uv=w*h*step,len=uv*3/2;
		const LinearSurface surface{len,0,uv,w,h,w*step,w*step,depth!=0};
		if (!validLinearSurface(surface)) return false;
		for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x) {
			const auto* s=yuv[index(x,y)];
			input[(y*w+x)*step+depth]=s[0];
			if (depth) input[(y*w+x)*step]=37; // ignored P010 low bits
			if (y%2==0) {
				const unsigned p=uv+(y/2*w+x)*step;
				input[p+depth]=s[1+x%2];
				if (depth) input[p]=19;
			}
		}
		for (unsigned hd=0;hd<2;++hd) {
			const auto matrix=hd ? SdrMatrix::Limited709:SdrMatrix::Limited601;
			auto* data=reinterpret_cast<uint8_t*>(logical);
			detail::writeBgra<VideoRotation::None>(input,surface,matrix,data,w*4);
			for (unsigned right=0;right<2;++right) {
				constexpr uint32_t sentinel=0x70ba3472;
				tile[0]=tile[w*h+1]=direct[0]=direct[w*h+1]=sentinel;
				memset(tile+1,0,w*h*4);
				memset(direct+1,0x55,w*h*4);
				auto* out=reinterpret_cast<uint8_t*>(direct+1);
				if (right)
					detail::writeBgra<VideoRotation::Right>(input,surface,matrix,out,h*4);
				else
					detail::writeBgra<VideoRotation::Left>(input,surface,matrix,out,h*4);
				const auto* begin=data+4*(right ? (h-1)*w:w-1);
				Run002StageQuarterTurn(begin,right ? -ptrdiff_t(w*4):ptrdiff_t(w*4),
					right ? 4:-4,h,w,tile+1,h);
				if (memcmp(tile,direct,sizeof(tile)) || tile[0]!=sentinel || tile[w*h+1]!=sentinel)
					return false;
				for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x) {
					const auto* pixel=out+4*(right ? x*h+h-1-y:(w-1-x)*h+y);
					if (pixel[3]!=255) return false;
					for (unsigned c=0;c<3;++c) {
						const int diff=int(pixel[c])-bgr[hd][index(x,y)][c];
						if (diff < -1 || diff > 1) return false;
					}
				}
			}
		}
	}
	return true;
}
#endif
