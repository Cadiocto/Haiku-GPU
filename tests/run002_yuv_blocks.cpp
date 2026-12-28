// SPDX-License-Identifier: MIT
#include "Run002SurfaceQueue.h"
#include <cassert>
#include <chrono>
#include <cstring>
#include <cstdio>
#include <random>
#include <vector>
using namespace n150_media;
using R=VideoRotation;
using Timer=std::chrono::steady_clock;

template<R angle>
void exact(unsigned w,unsigned h,bool ten,bool hd,unsigned repeats)
{
	constexpr bool quarter=angle==R::Right || angle==R::Left;
	const unsigned pitch=(quarter?h:w)*4+13;
	const unsigned step=ten?2:1,yp=w*step+6,uvp=((w+1)&~1)*step+8;
	const unsigned off=(yp*h+7)&~3;
	const unsigned size=off+uvp*((h+1)/2)+9;
	LinearSurface layout{size,2,off,w,h,yp,uvp,ten};
	assert(validLinearSurface(layout));
	std::vector<uint8_t> in(size+1),ref(pitch*(quarter?w:h)+17,0xac),out(ref);
	std::mt19937 rng(173);
	const auto matrix=hd ? SdrMatrix::Limited709 : SdrMatrix::Limited601;
	long long a=0,b=0;
	for (unsigned i=0;i<repeats;++i) {
		for (auto& v:in) v=rng();
		auto start=Timer::now();
		detail::writeBgraScalar<angle>(in.data()+1,layout,matrix,ref.data()+1,pitch);
		auto mid=Timer::now();
		detail::writeBgra<angle>(in.data()+1,layout,matrix,out.data()+1,pitch);
		auto stop=Timer::now();
		a+=std::chrono::duration_cast<std::chrono::microseconds>(mid-start).count();
		b+=std::chrono::duration_cast<std::chrono::microseconds>(stop-mid).count();
		assert(out==ref);
	}
	if (w>=1920) printf("%ux%u angle=%u ten=%u hd=%u frames=%u scalar_us=%lld actual_us=%lld\n",w,h,unsigned(angle),ten,hd,repeats,a,b);
}
int main()
{
	for (bool hd:{false,true}) for (bool ten:{false,true}) for (unsigned w:{4u,31u,32u,36u,96u,1920u}) {
		auto h=w==1920 ? 1080u : (w&~3u);
		auto n=w==1920 ? 3u : 20u;
		exact<R::None>(w,h,ten,hd,n);
		exact<R::Right>(w,h,ten,hd,n);
		exact<R::Half>(w,h,ten,hd,n);
		exact<R::Left>(w,h,ten,hd,n);
	}
	puts("PASS scalar/selected, unaligned rows + guards, odd fallback, NV12 P010, BT.601/709, 4 rotations");
}
