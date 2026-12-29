// SPDX-License-Identifier: MIT
// A single opaque window is split into 1..16 disjoint pieces. Alternate
// exact redraws with one changed byte at the end of the last pitched row.
#include "model.h"
#include "N150FrameClient.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace n150_render;
namespace {
constexpr unsigned W=1920,H=1200,w=960,h=540,srcPitch=w+25,pitch=W+9,x=347,y=178;
constexpr unsigned samples=128;

void run(unsigned angle,bool reuse)
{
	model={};
	std::vector<uint32_t> input(srcPitch*h,0xdeadbeef),output(pitch*H,0x40404040);
	std::vector<uint32_t> panel(H*W,0xaabbccdd);
	for (unsigned j=0;j<h;++j) for (unsigned i=0;i<w;++i)
		input[j*srcPitch+i]=0xff523100+j*w+i;
	const Surface logical{reinterpret_cast<uint8_t*>(output.data()),4*output.size(),W,H,4*pitch};
	const Surface front{reinterpret_cast<uint8_t*>(panel.data()),4*panel.size(),H,W,4*H};
	DesktopQueue queue;
	FrameClient client;
	const auto& t=client.traffic();
	uint64_t times[2][samples]{};
	auto expected=output;
	for (unsigned i=0;i<samples;++i) {
		LayerBatch batch{};
		batch.count=i/8+1;
		for (unsigned n=0;n<batch.count;++n) {
			const auto row=n*h/batch.count;
			const auto rows=(n+1)*h/batch.count-row;
			batch.rect[n]={x,y+row,w,rows,x,y+row,0,N150_FRAME_COPY};
			batch.source[n]={reinterpret_cast<const uint8_t*>(input.data()+row*srcPitch),4*srcPitch};
		}
		input[(h-1)*srcPitch+w-1]^=0x80000000u;
		for (unsigned j=0;j<h;++j)
			memcpy(expected.data()+(y+j)*pitch+x,input.data()+j*srcPitch,w*4);
		for (unsigned again=0;again<2;++again) {
			const auto before=t;
			const auto start=Timer::now();
			assert(client.submit(queue,logical,front,angle,1,batch.rect,batch.count,1,batch.source));
			client.recordRemainder(batch);
			times[again][i]=elapsed(start);
			const bool keep=reuse && again;
			assert(t.verified==before.verified+!keep && t.verified==model.sequence);
			assert(t.keptFrames==before.keptFrames+keep && t.keptPixels==before.keptPixels+keep*w*h);
			assert(t.controls==t.verified+1 && t.layerFrames==t.verified && !t.splitFrames);
			assert(output==expected && t.committed==t.verified*w*h*4 && !t.failed);
		}
	}
	assert(std::all_of(panel.begin(),panel.end(),[](auto p){return p==0xaabbccdd;}));
	for (unsigned again=0;again<2;++again) {
		auto* a=times[again];
		std::sort(a,a+samples);
		printf("angle=%u reuse=%d case=%s n=%u wall_us_p50_p95_p99=",angle,int(reuse),
			again ? "repeat":"edited",samples);
		for (unsigned p:{50u,95u,99u})
			printf("%s%.1f",p==50 ? "":"/",a[(p*samples+99)/100-1]/1000.);
		puts("");
	}
	printf("angle=%u accepted=%u keeps=%u regions=%u upload_B=%lld return_B=%lld GPU=NOT_RUN\n",
		angle,model.sequence,unsigned(t.keptFrames),model.blits,
		(long long)model.upload,(long long)model.download);
}
}
int main(int argc,char** argv)
{
	const bool baseline=argc==2 && !strcmp(argv[1],"--baseline");
	assert(argc==1 || baseline);
	for (unsigned angle:{90u,270u}) {
		run(angle,!baseline);
		assert(!model.open && model.opens==1 && model.closes==1);
	}
}
