// SPDX-License-Identifier: MIT
// Differential check of #144's AVP prologue and the actual bounded job writer.
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include "Gen12TileJob.h"
using namespace n150_tiles;
using W=Gen12Av1Wa;
using R=W::R;
using Job=Gen12TileJob;
using Words=std::array<uint32_t,W::words>;

static Words reference(const R& plan)
{
	const auto* wa=plan.spans+plan.entropy-5;
	Words out={0x0e800000,0x03000100,0x0e800000,0x03000100,0x13000082,0,0,0};
	std::copy_n(W::section1,16,out.begin()+8);
	for (unsigned i=0;i<188;++i) {
		uint32_t value=0;
		switch (i) {
			case 18: value=wa[2].va; break;
			case 27: value=wa[0].va; break;
			case 30: value=wa[4].va; break;
			case 56: value=wa[3].va; break;
			case 20: case 29: case 32: case 58: value=6; break;
			default: if (!i || i>=62) value=plan.pipe[i]; break;
		}
		out[24+i]=value;
	}
	out[212]=0x71830004;
	out[213]=wa[1].va;
	out[215]=6;
	out[216]=wa[1].va+R::page;
	std::copy_n(W::section2,99,out.begin()+218);
	return out;
}

int main()
{
	static_assert(W::words==317);
	R r{};
	r.words=188;
	r.pipe[0]=0x718200ba;
	static Gen12TilePackets p{};
	p.state.pictureWords=51;
	p.state.segmentCount=1;
	p.tiles.used=9;
	p.tiles.filter.used=15;
	p.modeWords=8;
	p.mode[1]=0x71800004;
	p.mode[2]=64;
	p.surfaces=1;
	p.indirectWords=6;
	Job::Projection proj{};
	proj.words[0]=0x7192000d;
	std::array<uint32_t,1024> buffer{};
	const auto write=[&](unsigned capacity,bool verify=false) {
		return Job::image(p,r,proj,1,false,buffer.data()+1,capacity,verify);
	};
	uint32_t seed=144;
	auto next=[&](){ return seed=1664525u*seed+1013904223u; };
	constexpr uint32_t sentinel=0xdeadc0de;
	unsigned size=0;
	for (unsigned k=0;k<4096;++k) {
		r.entropy=10+k%(R::maxSpans-12);
		r.count=r.entropy+3;
		for (unsigned i=1;i<188;++i) r.pipe[i]=next();
		for (unsigned i=0;i<5;++i) {
			const auto bytes=i==3 ? R::page:(i==1 || i==2) ? 2*R::page:R::round(sizeof(Av1Table));
			r.spans[r.entropy-5+i]={0x400000u+(next()%4096u)*4096u+i*0x2000000u,
				i<2 ? W::L::DummyMv:W::L::Output,0,bytes,i>=2};
		}
		assert(W::valid(r));
		buffer.fill(sentinel);
		const auto expected=reference(r);
		size=write(size ? size:buffer.size()-2);
		assert(size>W::words && size<=buffer.size()-2 && write(size,true)==size);
		assert(buffer.front()==sentinel && buffer.back()==sentinel);
		assert(!k || buffer[size+1]==sentinel);
		assert(std::equal(expected.begin(),expected.end(),buffer.begin()+1));
		buffer[1+k%W::words]^=1;
		assert(!write(size,true));
	}
	buffer.fill(sentinel);
	for (unsigned cap=0;cap<size;++cap) {
		assert(!write(cap) && !write(cap,true));
		assert(std::all_of(buffer.begin(),buffer.end(),[](uint32_t x){return x==sentinel;}));
	}
	printf("PASS AV1 prologue 4096 x 317 DWORD, 4096 corruptions, %u short capacities, GPU=NOT_RUN\n",size);
}
