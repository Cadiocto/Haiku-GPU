// SPDX-License-Identifier: MIT
// Compare cold and consecutive staging on full RAM images. Check every
// pixel including previous, current, overlapping and untouched spans.
#include "DesktopFrames.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <ctime>
#include <vector>

using namespace n150_copy;

namespace {
constexpr unsigned n=128;
constexpr size_t pixels=kFrameBytes/4,words=kFrameBytes/8;
uint64_t clockNs()
{
	timespec t{};
	assert(clock_gettime(CLOCK_MONOTONIC,&t)==0);
	return uint64_t(t.tv_sec)*1000000000+t.tv_nsec;
}
struct Store {
	std::vector<uint64_t> src,dst,tables;
	std::vector<uint8_t> shadow;
	DesktopFrames images;
	Store():src(words),dst(words),tables(kFrameTables*512),shadow(DesktopFrames::storage),
		images{{{tables.data(),{}},{src.data(),{}},{dst.data(),{}}},shadow.data()} {}
};

void run(bool measure)
{
	Store stores[2];
	std::vector<uint32_t> input(pixels),before(pixels),after(pixels);
	uint64_t times[2][n]{};
	unsigned cases=0;
	for (unsigned i=0;i<(measure ? n+4:32);++i) {
		const unsigned w=measure || !(i%2) ? 1920:1200,h=pixels/w;
		FrameList list{1,w,h,1,{},true};
		const unsigned phase=measure ? 0:i%16;
		list.count=measure ? 16:i%4+1;
		for (unsigned j=0;j<list.count;++j) {
			const auto x=(11*j+13*i)%16*(w/16)+(i%4);
			const auto y=(j*31+29*i)%(h-260);
			const auto rw=w/20,rh=measure ? 230u:41u;
			list.rect[j]=(i+j)%3 ? FrameRect{x,y,rw,rh,x,y,0,BltOperation::Copy}
				:FrameRect{x,y,rw,rh,0,0,0xff123456+i+j,BltOperation::Fill};
		}
		if (phase==2 || phase==3 || phase==7) {
			const auto rows=h/4+(phase==3);
			list.count=1;
			list.rect[0]={0,h-rows,w,rows,0,h-rows,0,BltOperation::Copy};
		}
		if (phase==5) {
			list.count=1;
			list.rect[0]={2,3,200,401,1,4,0,BltOperation::Copy};
		}
		if (phase==9) list.regionOutput=false;
		if (phase==13) {
			list.count=1;
			list.rect[0]={w-1,h-1,1,1,0,0,0xdeadbeef,BltOperation::Fill};
		}
		FramePackets valid{};
		assert(packFrame(list,valid));
		std::fill(input.begin(),input.end(),list.regionOutput ? 0:0xcafef00d);
		for (unsigned j=0;j<list.count;++j) {
			const auto& r=list.rect[j];
			if (r.op==BltOperation::Fill) continue;
			for (unsigned y=0;y<r.h;++y) for (unsigned x=0;x<r.w;++x) {
				const auto at=(r.fromY+y)*w+r.fromX+x;
				input[at]=at*0x846ca68bu+i;
			}
		}
		before=after=input;
		for (unsigned j=0;j<list.count;++j) {
			const auto& r=list.rect[j];
			for (unsigned y=0;y<r.h;++y) for (unsigned x=0;x<r.w;++x) {
				const auto at=(r.y+y)*w+r.x+x;
				after[at]=r.op==BltOperation::Fill ? r.color:input[(r.fromY+y)*w+r.fromX+x];
				before[at]=~after[at];
			}
		}
		for (unsigned pass=0;pass<2;++pass) {
			const auto mode=pass^(i%2);
			auto& images=stores[mode].images;
			const bool previous=i && phase!=12;
			if (previous) assert(images.match(false));
			else memset(images.pool.destination.cpu,0x33,kFrameBytes);
			memcpy(images.spare(),input.data(),kFrameBytes);
			const auto start=clockNs();
			assert(images.stage(list,images.spare(),mode && previous));
			const auto dt=clockNs()-start;
			if (measure && i>=4) times[mode][i-4]=dt;
			assert(images.match(true));
			if (!measure) {
				// First and last cache lines also cover holes during a
				// sparse job. Both images still need a full preflight.
				for (auto* p:{images.pool.source.cpu,images.pool.destination.cpu}) {
					for (size_t edge:{size_t(0),words-1}) {
						p[edge]^=1;
						assert(!images.match(true));
						p[edge]^=1;
					}
				}
			}
			assert(!memcmp(images.pool.source.cpu,input.data(),kFrameBytes));
			assert(!memcmp(images.pool.destination.cpu,before.data(),kFrameBytes));
			memcpy(images.pool.destination.cpu,after.data(),kFrameBytes);
			assert(images.match(false));
			assert(!memcmp(images.shadow+kFrameBytes,after.data(),kFrameBytes));
			assert(images.capture(images.spare()));
			assert(images.match(false));
			++cases;
		}
	}
	printf("PASS paired stage surfaces=%u complete source, poison, result and STOP, GPU=NOT_RUN\n",cases);
	if (measure) for (unsigned mode=0;mode<2;++mode) {
		auto* t=times[mode];
		std::sort(t,t+n);
		printf("path=%s n=%u wall_us_p50_p95_p99=",mode ? "consecutive":"cold",n);
		for (unsigned p:{50u,95u,99u})
			printf("%s%.1f",p==50 ? "":"/",t[(p*n+99)/100-1]/1000.);
		puts("");
	}
}
}
int main(int argc,char** argv)
{
	run(argc==2 && !strcmp(argv[1],"--measure"));
}
