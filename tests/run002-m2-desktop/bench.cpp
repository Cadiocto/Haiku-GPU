// SPDX-License-Identifier: MIT
#include "N150TiledRenderer.h"
#include "meter.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <thread>
#include <vector>

using namespace n150_render;
using namespace m2meter;
namespace {
constexpr int W=1920,H=1200,stride=W+16,guard=16;
using Image=std::vector<uint32_t>;
struct Frame {
	Image back=Image(stride*H+guard*2,0xf3921adc);
	Image source=back,reference=back;
	Image front=Image(W*H+guard*2,0x35fe87bc),expected=front;
	Surface surface{reinterpret_cast<uint8_t*>(&back[guard]),stride*H*4,W,H,stride*4};
	Surface layer{reinterpret_cast<uint8_t*>(&source[guard]),stride*H*4,W,H,stride*4};
	Surface panel{reinterpret_cast<uint8_t*>(&front[guard]),W*H*4,H,W,H*4};
	static int pos(int x,int y) { return guard+y*stride+x; }
	static int rotated(int x,int y) { return guard+(W-1-x)*H+y; }
	Frame() {
		for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
			const auto i=pos(x,y);
			back[i]=reference[i]=expected[rotated(x,y)]=0xff000000u|(i*9719u&0xffffff);
			// A repeated UI backdrop, four 64-pixel tiles per band.
			source[i]=0xff000000u|uint32_t(x/256*187+y*77);
		}
	}
};
struct Op {
	enum Kind { Fill, Scroll, Background, Blend } kind;
	Rect from;
	int x,y;
	uint32_t color=0;
	void draw(DesktopQueue& q,DesktopQueue::Ticket ticket,Frame& f) const {
		if (kind==Fill) assert(q.fill(ticket,from,color));
		else assert(q.copy(ticket,x,y,kind==Scroll ? f.surface:f.layer,from,kind==Blend ? 159:255));
	}
	void compare(Frame& f) const {
		// Freeze only the oracle's source before an overlapping scroll.
		const Image pre=kind==Scroll ? f.reference:Image{};
		for (int j=0;j<int(from.height);++j) for (int i=0;i<int(from.width);++i) {
			const auto p=Frame::pos(x+i,y+j),s=Frame::pos(from.x+i,from.y+j);
			auto& value=f.reference[p];
			if (kind==Fill) value=color;
			else if (kind==Scroll) value=pre[s];
			else if (kind==Background) value=f.source[s];
			else {
				uint32_t rgb=0xff000000;
				for (int bit=0;bit<24;bit+=8) {
					const auto a=(f.source[s]>>bit)&255,b=(value>>bit)&255;
					rgb|=((159*a+96*b+127)/255)<<bit;
				}
				value=rgb;
			}
			f.expected[Frame::rotated(x+i,y+j)]=value;
		}
	}
};

uint64_t threadNs()
{
	timespec t{};
	assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);
	return uint64_t(t.tv_sec)*1000000000+t.tv_nsec;
}
uint64_t rank(std::vector<uint64_t> values,unsigned percent)
{
	if (values.empty()) return 0;
	std::sort(values.begin(),values.end());
	return values[(values.size()*percent+99)/100-1];
}
}
void m2Bench(const char* mode,const char* scene)
{
	const bool device=strcmp(mode,"cpu"),reuse=!strcmp(mode,"reuse");
	assert(!device || reuse || !strcmp(mode,"simple"));
	DesktopQueue q(reuse ? TiledRenderer::Upload::Reuse:TiledRenderer::Upload::Full);
	Frame f;
	if (device) assert(q.open());
	const bool small=!strcmp(scene,"small"),scroll=!strcmp(scene,"scroll");
	const bool damage=!strcmp(scene,"damage"),mixed=!strcmp(scene,"mixed");
	const bool full=!strcmp(scene,"full");
	assert(small || scroll || damage || mixed || full);
	const int frames=full ? 1:128;
	int64_t period=16667;
	if (const auto* opt=getenv("TL16_INTERVAL_US")) {
		period=std::strtoll(opt,nullptr,10);
		assert(period>0 && period<=1000000);
	}
	DesktopQueue::Ticket t{};
	DesktopQueue::Receipt out{};
	assert(q.begin(f.surface,1,t) && q.submit(t));
	assert(q.present(f.panel,1,270,0,period)==Present::Published && q.reclaim(t,out));
	assert(f.front==f.expected);
	const auto previous=q.traffic();
	assert(previous.controls==(device ? 3u:0u));
	total={};
	std::vector<uint64_t> latency,interval;
	uint64_t commands=0,presented=0,drawNs=0,presentNs=0,wall=0,over=0,cpuNs=0;
	uint64_t gaps=0,sleepNs=0;
	Clock::time_point last{};
	for (int k=0;k<frames;++k) {
		const int x=100+3*k,y=200+k;
		std::vector<Op> draw;
		if (small) draw.push_back({Op::Fill,{x,y,11,7},x,y,0xff000099u+unsigned(k)});
		if (scroll) draw.push_back({Op::Scroll,{120,120,192,96},
			120+(k&1 ? -5:5),120+(k&2 ? -7:7)});
		if (damage) for (int n=0;n<10;++n)
			draw.push_back({Op::Fill,{x+n*7,y+n*4,19,11},x+n*7,y+n*4,0xff456780u+unsigned(n)});
		if (full) draw.push_back({Op::Background,{0,0,W,H},0,0});
		if (mixed) {
			// Move/resize, overlapping scroll and a synthetic changing video
			// layer composited over the window. No decoder or display clock.
			const uint32_t w=68+k%35,h=26+k%12;
			draw.push_back({Op::Fill,{x-3,y-1,104,38},x-3,y-1,0xff325167});
			draw.push_back({Op::Fill,{x,y,w,h},x,y,0xffa09900u+unsigned(k)});
			draw.push_back({Op::Scroll,{x,y,63,22},x+3,y+1});
			draw.push_back({Op::Blend,{k*4,k*2,80,30},x+12,y+4});
		}
		if (mixed && k) {
			const auto before=Clock::now();
			std::this_thread::sleep_until(last+std::chrono::microseconds(period)
				-std::chrono::nanoseconds(latency.back()));
			sleepNs+=nanos(Clock::now()-before);
		}
		const auto begin=Clock::now();
		const auto cpu=threadNs();
		const auto start=Clock::now();
		assert(q.begin(f.surface,1,t));
		for (const auto& op:draw) op.draw(q,t,f);
		assert(q.submit(t));
		const auto submitted=Clock::now();
		assert(q.present(f.panel,1,270,(k+1)*period,period)==Present::Published);
		assert(q.reclaim(t,out));
		const auto end=Clock::now();
		cpuNs+=threadNs()-cpu;
		wall+=nanos(Clock::now()-begin);
		const auto ns=nanos(end-start);
		latency.push_back(ns);
		if (k) {
			const auto dt=nanos(end-last);
			interval.push_back(dt);
			gaps+=dt>uint64_t(period)*1500;
		}
		last=end;
		over+=ns>uint64_t(period)*1000;
		drawNs+=nanos(submitted-start);
		presentNs+=nanos(end-submitted);
		presented+=out.pixels;
		commands+=out.commands;
		for (const auto& op:draw) op.compare(f);
		assert(f.reference==f.back && f.expected==f.front && out.commands==draw.size());
	}
	const auto counts=q.counts();
	const auto traffic=q.traffic();
	assert(q.active()==device && !counts.backendFailures && counts.verifiedTiles==total.blits);
	assert(total.controls==traffic.controls-previous.controls && total.upload==traffic.upload
		&& total.download==traffic.download && total.blits==traffic.blits);
	assert(total.upload+traffic.reused==total.download && (reuse || !traffic.reused));
	assert((total.upload+total.download)/4096+total.blits==total.controls);
	assert(drawNs>=total.ioctlNs && total.ioctlNs>=total.blitNs);
	if (device) {
		assert(traffic.reused || !reuse || scroll);
		assert(full ? total.blits==1140:total.blits>0);
		assert(!counts.cpuPixels || mixed);
	} else assert(!total.controls && !counts.verifiedPixels);
	const auto measured=total;
	assert(q.close() && total.controls-measured.controls==(device ? 2u:0u));
	using U=unsigned long long;
	printf("BENCH %s %s frames=%d ops=%llu ioctls=%llu blt_load_poll=%llu "
		"upload_B=%llu read_B=%llu reused_B=%llu front_B=%llu "
		"verified_px=%llu cpu_px=%llu cpu_pct=%.2f layout_us=%llu "
		"ioctl_us=%llu blt_us=%llu present_us=%llu cold_ns=%llu "
		"p50_ns=%llu p95_ns=%llu p99_ns=%llu max_ns=%llu budget_us=%lld over=%llu "
		"interval95_ns=%llu gaps=%llu sleep_us=%llu\n",
		mode,scene,frames,U(commands),U(measured.controls),U(measured.blits),
		U(measured.upload),U(measured.download),U(traffic.reused),U(presented*4),
		U(counts.verifiedPixels),U(counts.cpuPixels),100.0*cpuNs/wall,U((drawNs-measured.ioctlNs)/1000),
		U(measured.ioctlNs/1000),U(measured.blitNs/1000),U(presentNs/1000),U(latency[0]),
		U(rank(latency,50)),U(rank(latency,95)),U(rank(latency,99)),U(rank(latency,100)),
		(long long)period,U(over),U(rank(interval,95)),U(gaps),U(sleepNs/1000));
}
