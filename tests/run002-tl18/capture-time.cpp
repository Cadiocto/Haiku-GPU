// SPDX-License-Identifier: MIT
// Linux RAM timing for the return copy in CopyJob, not a simulator of
// BCS0 latency. Both sides execute the same full pre/post checks.
#include "DesktopFrames.h"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <vector>

using namespace n150_copy;

namespace {
constexpr unsigned width=1920,height=1200,samples=128;
struct Times {
	uint64_t wall[samples]{},cpu[samples]{};
	size_t bytes=0;
};
uint64_t now(clockid_t type)
{
	timespec t{};
	assert(clock_gettime(type,&t)==0);
	return uint64_t(t.tv_sec)*1000000000+t.tv_nsec;
}

__attribute__((noinline)) size_t collect(const DesktopFrames& images,bool full)
{
	if (!full) return images.capture(images.spare());
	memcpy(images.spare(),images.pool.destination.cpu,kFrameBytes);
	if (memcmp(images.spare(),images.shadow+kFrameBytes,kFrameBytes)) return 0;
	return kFrameBytes;
}

void measure(const char* label,FrameList list,DesktopFrames& images)
{
	FramePackets valid{};
	assert(packFrame(list,valid));
	for (size_t i=0;i<kFrameBytes/8;++i) {
		const auto v=uint64_t(i)*0xd6e8feb86659fd93ULL;
		memcpy(images.spare()+8*i,&v,8);
	}
	assert(images.stage(list,images.spare()) && images.match(true));
	auto* target=reinterpret_cast<uint32_t*>(images.pool.destination.cpu);
	const auto* source=reinterpret_cast<const uint32_t*>(images.pool.source.cpu);
	for (unsigned i=0;i<list.count;++i) {
		const auto& r=list.rect[i];
		for (unsigned y=0;y<r.h;++y) for (unsigned x=0;x<r.w;++x)
			target[(r.y+y)*width+r.x+x]=r.op==BltOperation::Fill
				? r.color:source[(r.fromY+y)*width+r.fromX+x];
	}
	Times times[2]{};
	for (unsigned i=0;i<samples+8;++i) for (unsigned pass=0;pass<2;++pass) {
		const unsigned which=pass^(i%2);
		// Invert just the active span starts to catch a skipped return.
		for (unsigned j=0;j<list.count;++j) {
			const auto& r=list.rect[j];
			const auto at=4*(r.y*width+r.x);
			images.spare()[at]=~images.shadow[kFrameBytes+at];
		}
		assert(images.match(false));
		const auto cpu=now(CLOCK_THREAD_CPUTIME_ID),wall=now(CLOCK_MONOTONIC);
		auto& t=times[which];
		t.bytes=collect(images,which==0);
		const auto elapsed=now(CLOCK_MONOTONIC)-wall;
		const auto used=now(CLOCK_THREAD_CPUTIME_ID)-cpu;
		assert(t.bytes && images.match(false));
		assert(!memcmp(images.spare(),images.shadow+kFrameBytes,kFrameBytes));
		if (i>=8) {
			t.wall[i-8]=elapsed;
			t.cpu[i-8]=used;
		}
	}
	for (unsigned i=0;i<2;++i) {
		auto& t=times[i];
		std::sort(t.wall,t.wall+samples);
		std::sort(t.cpu,t.cpu+samples);
		const auto print=[](const uint64_t* ns) {
			for (unsigned p:{50u,95u,99u})
				printf("%s%.1f",p==50 ? "":"/",ns[(p*samples+99)/100-1]/1000.);
		};
		printf("case=%s path=%s n=%u bytes=%zu wall_us=",label,i?"capture":"full",samples,t.bytes);
		print(t.wall);
		printf(" cpu_us=");
		print(t.cpu);
		puts("");
	}
}
}

int main()
{
	std::vector<uint64_t> src(kFrameBytes/8),dst(kFrameBytes/8),pt(kFrameTables*512);
	std::vector<uint8_t> shadow(DesktopFrames::storage);
	DesktopFrames images{{{pt.data(),{}},{src.data(),{}},{dst.data(),{}}},shadow.data()};
	FrameList list{1,width,height,1,{},true};
	puts("Linux RAM, return copy plus CPU verification, p50/p95/p99, GPU=NOT_RUN");
	list.rect[0]={11,8,183,85,0,0,0x87214365,BltOperation::Fill};
	measure("fill",list,images);
	list.count=16;
	for (unsigned i=0;i<16;++i)
		list.rect[i]={72,48+i*46,960,25,72,48+i*46,0,BltOperation::Copy};
	measure("layers",list,images);
	for (unsigned i=0;i<16;++i)
		list.rect[i]={i*91,0,1,height,0,0,0xff884400u,BltOperation::Fill};
	measure("thin",list,images);
	list.count=1;
	list.rect[0]={0,8,width,height/3,0,1,0,BltOperation::Copy};
	measure("third",list,images);
	list.rect[0]={0,8,width,height/2,0,1,0,BltOperation::Copy};
	measure("half",list,images);
	list.rect[0]={1,1,width-1,height-1,0,0,0,BltOperation::Copy};
	measure("dense",list,images);
}
