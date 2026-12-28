// SPDX-License-Identifier: MIT
// Compare the scalar and SSE2 paths on exactly the same decoded CPU frames.
// No audio device, GPU or screen is used. Reads include decoder and pipe wait.
#include "Run002SurfaceQueue.h"
#include "run002_yuv_reference.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <vector>

using namespace n150_media;
using R=VideoRotation;
using Timer=std::chrono::steady_clock;
constexpr unsigned w=1920,h=1080,pitch=4800,margin=(1200-h)*2;
struct Sample { long long us,cpu; };

template<R angle>
static void compare(const uint8_t* src,const LinearSurface& layout,uint8_t* dst,bool scalar)
{
	if (scalar) detail::writeBgraScalar<angle>(src,layout,SdrMatrix::Limited709,dst,pitch);
	else detail::writeBgra<angle>(src,layout,SdrMatrix::Limited709,dst,pitch);
}

int main(int argc,char** argv)
{
	assert(argc==3 && (!strcmp(argv[1],"nv12") || !strcmp(argv[1],"p010le")));
	FILE* pts=fopen(argv[2],"r");
	assert(pts);
	const bool ten=!strcmp(argv[1],"p010le");
	const unsigned step=ten ? 2 : 1, bytes=w*h*step*3/2;
	const LinearSurface layout{bytes,0,w*h*step,w,h,w*step,w*step,ten};
	assert(validLinearSurface(layout));
	std::vector<uint8_t> in(bytes),out[2],planar(bytes);
	for (auto& pixels:out) pixels.assign(w*pitch,0xd3);
	puts("frame,pts_ms,angle,read_us,scalar_wall_us,simd_wall_us,scalar_cpu_us,simd_cpu_us");
	unsigned index=0;
	int stamp;
	while (fscanf(pts,"%d",&stamp)==1) {
		const auto start=Timer::now();
		const auto n=fread(in.data(),1,bytes,stdin);
		const auto wait=std::chrono::duration_cast<std::chrono::microseconds>(Timer::now()-start).count();
		assert(n==bytes && stamp==int((index*1000u+15)/30));
		const bool right=(index&2)!=0;
		const auto render=right ? compare<R::Right> : compare<R::Left>;
		Sample times[2]{};
		for (unsigned i=0;i<2;++i) {
			const auto j=i^(index&1);
			auto begin=Timer::now();
			auto cpu=std::clock();
			render(in.data(),layout,out[j].data()+margin,!j);
			auto done=std::clock();
			times[j]={std::chrono::duration_cast<std::chrono::microseconds>(Timer::now()-begin).count(),
				1000000LL*(done-cpu)/CLOCKS_PER_SEC};
		}
		assert(out[0]==out[1]);
		for (unsigned row=0;row<w;++row) for (unsigned x=0;x<margin;++x)
			assert(out[1][row*pitch+x]==0xd3 && out[1][(row+1)*pitch-1-x]==0xd3);
		// Check two frames per second against a separate floating-point oracle.
		if (index%30<2) {
			for (unsigned i=0;i<w*h*3/2;++i) {
				const auto j=i<w*h ? i : w*h+((i-w*h)/2)+(i&1)*(w*h/4);
				if (!ten) planar[j]=in[i];
				else {
					const int value=(in[2*i]|(in[2*i+1]<<8))>>6;
					planar[2*j]=value;
					planar[2*j+1]=value>>8;
				}
			}
			checkBgra(planar.data(),ten,true,w,h,out[1].data()+margin,pitch,right ? 90 : 270);
		}
		printf("%u,%d,%u,%lld,%lld,%lld,%lld,%lld\n",index,stamp,right ? 90 : 270,
			(long long)wait,times[0].us,times[1].us,times[0].cpu,times[1].cpu);
		++index;
	}
	assert(index && feof(pts) && !ferror(pts) && fgetc(stdin)==EOF && feof(stdin) && !ferror(stdin));
	fclose(pts);
}
