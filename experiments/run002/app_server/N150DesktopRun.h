// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace n150_run {
// Identical commands for the BView route and the CPU bitmap comparison.
// Dimensions refer to the unrotated logical desktop or the moving window.
struct Area {
	unsigned x,y,w,h;
	uint64_t pixels() const { return uint64_t(w)*h; }
};
struct Step {
	enum Kind { Fill,Copy,Batch } kind;
	unsigned count;
	Area dst[3];
	unsigned x,y;
	uint32_t color;
	const char* name() const { return kind==Fill ? "fill":kind==Copy ? "copy":"batch"; }
	uint64_t pixels() const {
		uint64_t sum=0;
		for (unsigned i=0;i<count;++i) sum+=dst[i].pixels();
		return sum;
	}
};
struct Scene {
	unsigned w,h;
	explicit Scene(bool window):w(window ? 960:1920),h(window ? 640:1200) {}
	void seed(uint32_t* words) const {
		for (unsigned i=0;i<w*h;++i) words[i]=0xff000000u|i;
	}
	Step step(unsigned i) const {
		Step op{};
		op.color=0xff000000u|((0x195387u+i*0x3d3f43u)&0xffffff);
		if (i%2==0) {
			// A 1919 x 1199 scroll on the very first unique image, then
			// reverse and both opposing diagonals.
			const unsigned dx=(i&2) ? 0:1,dy=(i&4) ? 1-dx:dx;
			op.kind=Step::Copy;
			op.count=1;
			op.dst[0]={dx,dy,w-1,h-1};
			op.x=1-dx;
			op.y=1-dy;
		} else if (i%4==1) {
			op.kind=Step::Fill;
			op.count=1;
			op.dst[0]={i*37%(w-256),i*13%(h-128),256,128};
		} else {
			op.kind=Step::Batch;
			op.count=3;
			op.dst[0]={4,4,125,32};
			op.dst[1]={w-259,4,254,32};
			op.dst[2]={17,h-57,w-37,48};
		}
		return op;
	}
	void cpu(uint32_t* words,const Step& op) const {
		for (unsigned i=0;i<op.count;++i) {
			const auto& a=op.dst[i];
			for (unsigned line=0;line<a.h;++line) {
				const unsigned y=op.kind==Step::Copy && a.y>op.y ? a.h-1-line:line;
				auto* dst=words+(a.y+y)*w+a.x;
				if (op.kind==Step::Copy)
					memmove(dst,words+(op.y+y)*w+op.x,a.w*4);
				else
					for (unsigned x=0;x<a.w;++x) dst[x]=op.color;
			}
		}
	}
	uint64_t mismatches(const uint32_t* wanted,const uint32_t* got) const {
		uint64_t bad=0;
		for (unsigned i=0;i<w*h;++i) bad+=((wanted[i]^got[i])&0xffffff)!=0;
		return bad;
	}
};

struct Sample { int64_t start,end; };
struct Usage { int64_t app,server; };
inline int64_t used(int64_t before,int64_t after) {
	return before>=0 && after>=before ? after-before:-1;
}

inline void report(const Scene& scene,bool cpu,unsigned count,uint64_t interval,
	const Sample* stamps,Usage before,Usage after,uint64_t bad,unsigned moves)
{
	// Print only after the measured interval. BView::Sync is a reply from
	// app_server. These are command return times, never scanout timestamps.
	printf("TL18_RUN route=%s w=%u h=%u count=%u period_us=%llu\n",
		cpu ? "cpu_bitmap":"view",scene.w,scene.h,count,(unsigned long long)interval);
	for (unsigned i=0;i<count;++i) {
		const auto op=scene.step(i);
		printf("TL18_STEP n=%u op=%s pixels=%llu start_us=%lld end_us=%lld\n",
			i,op.name(),(unsigned long long)op.pixels(),
			(long long)stamps[i].start,(long long)stamps[i].end);
	}
	printf("TL18_DONE app_cpu_us=%lld server_cpu_us=%lld bad_rgb=%llu moves=%u scanout=UNMEASURED\n",
		(long long)used(before.app,after.app),(long long)used(before.server,after.server),
		(unsigned long long)bad,moves);
}
}
