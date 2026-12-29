// SPDX-License-Identifier: MIT
// Compare partial window rotation in ordinary host RAM, not WC scanout.
#include "N150TiledRenderer.h"
#undef RENKU_N150_TILED_RENDERER_H
#define n150_render before
#include "N150TiledRenderer.h"
#undef n150_render
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <vector>

namespace {
constexpr unsigned W=1920,H=1200,N=512,B=W*H*4;
struct Image {
	std::vector<uint8_t> v=std::vector<uint8_t>(B+64,0x71);
	uint8_t* data=v.data()+((64-(uintptr_t(v.data())&63))&63);
};
long long now(clockid_t clock)
{
	timespec t{};
	assert(clock_gettime(clock,&t)==0);
	return t.tv_sec*1000000000LL+t.tv_nsec;
}
struct Timing {
	long long cpu[N],wall[N];
	void report(const char* label) {
		std::sort(cpu,cpu+N);
		std::sort(wall,wall+N);
		printf("%s cpu_ns=%lld/%lld/%lld wall_ns=%lld/%lld/%lld\n",
			label,cpu[255],cpu[486],cpu[506],wall[255],wall[486],wall[506]);
	}
};
template<class Q,class S,class R>
void run(Q& q,S src,S dst,unsigned angle,R region,Timing& times,unsigned i)
{
	typename Q::Receipt out{};
	const auto wall=now(CLOCK_MONOTONIC),cpu=now(CLOCK_THREAD_CPUTIME_ID);
	auto state=q.presentCompleted(src,dst,angle,1,{1,true},&region,1,out);
	times.cpu[i]=now(CLOCK_THREAD_CPUTIME_ID)-cpu;
	times.wall[i]=now(CLOCK_MONOTONIC)-wall;
	assert(state==Q::Transfer::Published && out.pixels==uint64_t(region.width)*region.height);
}
void compare(unsigned angle)
{
	Image input,a,b;
	before::DesktopQueue old;
	n150_render::DesktopQueue current;
	before::Surface src0{input.data,B,W,H,W*4},dst0{a.data,B,H,W,H*4};
	n150_render::Surface src1{input.data,B,W,H,W*4},dst1{b.data,B,H,W,H*4};
	for (unsigned i=0;i<B;++i) input.data[i]=uint8_t(i*17+(i>>10)+(i>>17));
	Timing first{},second{};
	uint64_t bytes=0;
	unsigned wins=0;
	for (unsigned i=0;i<N;++i) {
		const int x=(29*i)%960,y=(43*i)%944;
		const unsigned w=960,h=128+((i*73)%128);
		input.data[(y*W+x)*4]^=0x75;
		const auto baseline=[&]{run(old,src0,dst0,angle,before::Rect{x,y,w,h},first,i);};
		if (i%2) baseline();
		run(current,src1,dst1,angle,n150_render::Rect{x,y,w,h},second,i);
		if (!(i%2)) baseline();
		wins+=second.cpu[i]<first.cpu[i];
		const unsigned dx=angle==90 ? H-y-h:y;
		bytes+=4*w*((dx+h)/16-(dx+15)/16)*16;
		if (i%32==31) assert(!memcmp(a.data,b.data,B));
	}
	printf("angle=%u n=%u projected_tile_write_bytes_avoided=%llu cpu_faster=%u GPU=NOT_RUN\n",
		angle,N,(unsigned long long)bytes,wins);
	first.report("baseline");
	second.report("current");
}
}
int main()
{
	compare(90);
	compare(270);
}
