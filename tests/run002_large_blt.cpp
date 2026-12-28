// SPDX-License-Identifier: MIT
// Decode the generated packets independently and walk every page.
// This test does not perform hardware submissions.
#include "../experiments/run002/LargeBlt.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <vector>
#include <algorithm>
using namespace n150_copy;

namespace {
constexpr unsigned n=kFrameBytes/4,guard=1024;
struct alignas(4096) Buffer {
	uint32_t before[guard],pixels[n],after[guard];
};
Buffer a,b;
alignas(4096) uint64_t pt[kFrameTables][512];
const DmaRange panel{0x18000000,kFrameBytes};
const FramePool pool{{pt[0],{0x10000000,sizeof pt}},
	{reinterpret_cast<uint64_t*>(a.pixels),{0x20000000,kFrameBytes}},
	{reinterpret_cast<uint64_t*>(b.pixels),{0x30000000,kFrameBytes}}};
uint64_t walk(uint64_t va)
{
	unsigned i=0;
	for (unsigned shift:{39,30,21}) {
		uint64_t entry=pt[i][(va>>shift)&511];
		assert((entry&4095)==3);
		uint64_t off=(entry-3)-pool.tables.device.start;
		assert(off<sizeof pt);
		i=unsigned(off>>12);
	}
	return pt[i][(va>>12)&511];
}
void testTables()
{
	memset(pt,0xa5,sizeof pt);
	auto unchanged=[](){
		for (auto& row:pt) for (auto v:row) assert(v==0xa5a5a5a5a5a5a5a5ULL);
	};
	for (unsigned i=0;i<12;++i) {
		FramePool s=pool;
		switch (i) {
			case 0: s.tables.device.bytes--; break;
			case 1: s.tables.device.start=s.source.device.start; break;
			case 2: s.source.device.start=s.destination.device.start-kFrameBytes+4096; break;
			case 3: s.destination.device.start=panel.start+panel.bytes-4096; break;
			case 4: s.source.device.start=kVaLimit-4096; break;
			case 5: s.source.cpu=nullptr; break;
			case 6: ++s.tables.cpu; break;
			case 7: s.destination.cpu=s.source.cpu+512; break;
			case 8: s.tables.cpu=s.destination.cpu; break;
			case 9: s.source.device.start=0; break;
			case 10: s.source.device.start++; break;
			case 11: s.source.device.bytes+=4096; break;
		}
		assert(!frameAddressSpace(s,0,&panel,1)); unchanged();
	}
	assert(!frameAddressSpace(pool,4,&panel,1));
	assert(!frameAddressSpace(pool,0,nullptr,1));
	assert(!frameAddressSpace(pool,0,&panel,0)); unchanged();
	for (unsigned pat=0;pat<=3;++pat) {
		assert(frameAddressSpace(pool,pat,&panel,1));
		uint64_t bits=1|((pat&1)<<3)|((pat&2)<<3);
		for (unsigned i=0;i<kFramePages;++i) {
			assert(walk(0x02000000+i*4096)==(0x20000000+i*4096+bits));
			assert(walk(0x03000000+i*4096)==(0x30000000+i*4096+bits+2));
		}
		for (auto base:{0x02000000u,0x03000000u}) {
			assert(walk(base-4096)==0x10006000+bits);
			assert(walk(base+kFrameBytes)==0x10006000+bits);
		}
		assert(walk(0)==0x10006000+bits && walk(kVaLimit-1)==0x10006000+bits);
	}
	printf("PASS private frame PPGTT tables=17 leaves=4500 PAT=4 scratch=RO excluded=panel 15 invalid pools unchanged\n");
}
void emulate(const FramePackets& packets,unsigned pitch)
{
	for (unsigned i=0;i<packets.count;++i) {
		const auto p=packets.data[i];
		const bool copy=p[0]==0x50800008u;
		assert(copy || p[0]==0x54300005u);
		assert(p[1]==((copy ? 0x03000000u:0x03f00000u)|pitch));
		assert(p[4]==0x03000000 && !p[5]);
		if (copy) assert(p[7]==pitch && p[8]==0x02000000 && !p[9]);
		else assert(!p[7] && !p[8] && !p[9]);
		unsigned left=p[2]&0xffff,top=p[2]>>16,right=p[3]&0xffff,bottom=p[3]>>16;
		assert(left<right && top<bottom && right<=pitch/4 && bottom<=kFrameBytes/pitch);
		for (unsigned y=top;y<bottom;++y) {
			unsigned d=y*pitch/4+left;
			unsigned s=copy ? (y-top+(p[6]>>16))*pitch/4+(p[6]&65535):0;
			const auto len=right-left;
			assert(d+len<=n && s+len<=n);
			if (copy) std::copy_n(a.pixels+s,len,b.pixels+d);
			else std::fill_n(b.pixels+d,len,p[6]);
		}
	}
}
void scene(const char* label,FrameList list)
{
	std::vector<uint32_t> expected(b.pixels,b.pixels+n);
	for (unsigned i=0;i<list.count;++i) {
		auto r=list.rect[i];
		for (unsigned y=0;y<r.h;++y) for (unsigned x=0;x<r.w;++x)
			expected[(y+r.y)*list.width+x+r.x]=r.op==BltOperation::Fill
				? r.color:a.pixels[(y+r.fromY)*list.width+x+r.fromX];
	}
	FramePackets packets{};
	auto start=std::chrono::steady_clock::now();
	assert(packFrame(list,packets) && packets.count==list.count);
	const auto built=std::chrono::steady_clock::now();
	emulate(packets,list.width*4);
	const auto end=std::chrono::steady_clock::now();
	assert(!memcmp(expected.data(),b.pixels,kFrameBytes));
	for (unsigned i=0;i<n;++i) assert(a.pixels[i]==(i*0x9e3779b1u));
	for (unsigned i=0;i<guard;++i)
		assert(a.before[i]==0x33333333 && a.after[i]==0x33333333
			&& b.before[i]==0x55555555 && b.after[i]==0x55555555);
	using namespace std::chrono;
	printf("PASS %s %ux%u BLT=%u packet_bytes=%u prepare_ns=%lld emulator_us=%lld frame_bytes=9216000 guards=16384 hardware_LOAD=0\n",
		label,list.width,list.height,list.count,list.count*40,
		(long long)duration_cast<nanoseconds>(built-start).count(),
		(long long)duration_cast<microseconds>(end-built).count());
}
void testFrames(unsigned w,unsigned h)
{
	memset(&a,0x33,sizeof a); memset(&b,0x55,sizeof b);
	for (unsigned i=0;i<n;++i) a.pixels[i]=i*0x9e3779b1u;
	const auto fill=BltOperation::Fill,copy=BltOperation::Copy;
	FrameList list{1,w,h,1,{{0,0,w,h,0,0,0xff759482,fill}}};
	scene("fill",list);
	list.rect[0]={0,0,w,h,0,0,0,copy}; scene("unique",list);
	list.rect[0]={1,1,w-1,h-1,0,0,0,copy}; scene("scroll-down",list);
	list.rect[0]={0,0,w-1,h-1,1,1,0,copy}; scene("scroll-up",list);
	list.count=16;
	for (unsigned i=0;i<list.count;++i)
		list.rect[i]={i*3,i*4,3,7,i%2 ? w-3:0,i%2 ? h-7:0,i%2 ? 0:0xff000000+i,i%2 ? copy:fill};
	scene("mixed",list);
	for (unsigned i=0;i<16;++i) {
		FrameList bad=list;
		const auto type=static_cast<BltOperation>(99);
		auto& tail=bad.rect[15];
		switch (i) {
			case 0: bad.version=2; break;
			case 1: bad.width=UINT32_MAX; break;
			case 2: bad.height=0; break;
			case 3: bad.count=0; break;
			case 4: bad.count=17; break;
			case 5: tail.x=UINT32_MAX; break;
			case 6: tail.w=UINT32_MAX; break;
			case 7: tail.y=h-1; break;
			case 8: tail.fromY=h-1; break;
			case 9: ++tail.fromX; break;
			case 10: tail.x-=1; break;
			case 11: tail.h=0; break;
			case 12: tail.color=1; break;
			case 13: bad.rect[14].fromX=1; break;
			case 14: tail.op=type; break;
			case 15: tail=bad.rect[0]; break;
		}
		FramePackets out,old;
		memset(&out,0xf5,sizeof out); memcpy(&old,&out,sizeof out);
		assert(!packFrame(bad,out) && !memcmp(&out,&old,sizeof out));
	}
}
}
int main()
{
	testTables();
	testFrames(1920,1200); testFrames(1200,1920);
	puts("PASS 10 full comparisons, 32 rejected lists, no partial packet publication. Linux CPU only");
}
