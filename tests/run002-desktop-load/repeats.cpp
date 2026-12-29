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

// A same-coordinate COPY still has to verify both its own returned
// bytes and the trailing untouched guard before committing any pixels.
void identityFault(unsigned angle,bool gap)
{
	model={};
	model.gap=gap;
	model.drop=!gap;
	std::vector<uint32_t> input(64*64,0xdeadbeef),output(pitch*H,0x40404040);
	std::vector<uint32_t> panel(H*W,0xaabbccdd);
	const Surface logical{reinterpret_cast<uint8_t*>(output.data()),4*output.size(),W,H,4*pitch};
	const Surface front{reinterpret_cast<uint8_t*>(panel.data()),4*panel.size(),H,W,4*H};
	DesktopQueue queue;
	FrameClient client;
	const n150_frame_rect box{x,y,64,64,x,y,0,N150_FRAME_COPY};
	const LayerSource source{reinterpret_cast<const uint8_t*>(input.data()),64*4};
	assert(!client.submit(queue,logical,front,angle,1,&box,1,1,&source));
	assert(model.sequence==1 && !model.open && model.closes==1);
	const auto& t=client.traffic();
	assert(t.failed==1 && !t.verified && !t.committed && !t.keptFrames);
	assert(std::all_of(output.begin(),output.end(),[](auto p){return p==0x40404040;}));
	assert(std::all_of(panel.begin(),panel.end(),[](auto p){return p==0xaabbccdd;}));
}

// Edges alone cannot prove equality. Exercise every row of a short
// pitched COPY and a solid FILL, including the one- and two-row cases.
void interiorChanges(unsigned angle)
{
	model={};
	std::vector<uint32_t> input(67*7,0xdeadbeef),output(pitch*H,0x40404040);
	std::vector<uint32_t> panel(H*W,0xaabbccdd);
	const Surface logical{reinterpret_cast<uint8_t*>(output.data()),4*output.size(),W,H,4*pitch};
	const Surface front{reinterpret_cast<uint8_t*>(panel.data()),4*panel.size(),H,W,4*H};
	DesktopQueue queue;
	FrameClient client;
	for (unsigned rows:{1u,2u,3u,7u}) {
		const n150_frame_rect box[]={{x,y,64,rows,x,y,0,N150_FRAME_COPY},
			{x+65,y,64,rows,0,0,0xff223344,N150_FRAME_FILL}};
		const LayerSource source[]={{reinterpret_cast<const uint8_t*>(input.data()),67*4},{}};
		const auto send=[&](bool keep) {
			const auto before=client.traffic();
			assert(client.submit(queue,logical,front,angle,1,box,2,1,source));
			assert(client.traffic().verified==before.verified+!keep);
			assert(client.traffic().keptFrames==before.keptFrames+keep);
		};
		send(false);
		for (unsigned j=0;j<rows;++j) {
			send(true);
			input[67*j+33]^=0x100u;
			send(false);
			assert(output[(y+j)*pitch+x+33]==input[67*j+33]);
			output[(y+j)*pitch+x+65+31]^=0x10000u;
			send(false);
			assert(output[(y+j)*pitch+x+65+31]==0xff223344u);
		}
	}
	assert(std::all_of(panel.begin(),panel.end(),[](auto p){return p==0xaabbccdd;}));
}

// Prime the sparse cache, then use an unaligned pitched, non-vector-width
// source. Check wire input and inverted bytes, including every gap, before
// simulating a dropped download or a stray scratch write.
void bandFault(unsigned angle,int byte)
{
	model={};
	model.audit=true;
	constexpr unsigned rows=13,width=63,inPitch=width*4+5;
	std::vector<uint8_t> raw(2*inPitch*rows+3,0x24);
	std::vector<uint32_t> back(pitch*H,0x45454545),panel(H*W,0xaabbccdd);
	const Surface logical{reinterpret_cast<uint8_t*>(back.data()),4*back.size(),W,H,4*pitch};
	const Surface front{reinterpret_cast<uint8_t*>(panel.data()),4*panel.size(),H,W,4*H};
	DesktopQueue queue;
	FrameClient client;
	n150_frame_rect box[]={{x+66,y,width,rows,x+66,y,0,N150_FRAME_COPY},
		{x,y,width,rows,x,y,0,N150_FRAME_COPY}};
	const LayerSource source[]={{raw.data()+3,inPitch},{raw.data()+3+inPitch*rows,inPitch}};
	const auto send=[&] { return client.submit(queue,logical,front,angle,1,box,2,1,source); };
	assert(send());
	for (int pass=0;pass<2;++pass) {
		const auto previous=client.traffic();
		raw[3+(rows+6)*inPitch+17]^=0x40;
		raw[3+11*inPitch+4*width-1]^=0x01;
		assert(send());
		const auto& t=client.traffic();
		// The first changed row is in the second source. The last is
		// in the first source. Both spans retain rows 6 through 11.
		assert(t.uploaded==previous.uploaded+6*2*width*4);
		assert(t.downloaded==previous.downloaded+6*2*width*4);
		for (unsigned n=0;n<2;++n)
			for (unsigned j=0;j<rows;++j)
				assert(!memcmp(back.data()+(y+j)*pitch+box[n].x,source[n].pixels+j*inPitch,4*width));
		assert(send());
	}
	const auto copy=back;
	const auto before=client.traffic();
	assert(before.guardFrames==2 && before.keptFrames==2 && before.verified==3);
	raw[3+3*inPitch+11]^=0x80;
	model.gap=byte>=0;
	if (model.gap) model.gapFromEnd=W*H*4-1-byte;
	model.drop=!model.gap;
	assert(!send());
	const auto& t=client.traffic();
	assert(model.sequence==4 && !model.open && model.closes==1);
	assert(t.failed==1 && t.verified==before.verified && t.committed==before.committed);
	assert(t.uploaded==before.uploaded+2*width*4 && t.downloaded==before.downloaded+2*width*4);
	assert(back==copy && std::all_of(panel.begin(),panel.end(),[](auto p){return p==0xaabbccdd;}));
}

// Even a logical edit outside the prior submitted band must be found.
// Change one byte of every row in two pitched layers at different times,
// restore that row, then exercise the complete interval and exact keeps.
void checkBandRows(unsigned angle)
{
	model={};
	constexpr unsigned rows=17,a=41,b=92;
	std::vector<uint32_t> one((a+2)*rows,0x42abcdef),two((b+7)*rows,0x120077ff);
	std::vector<uint32_t> output(pitch*H,0x40404040),panel(H*W,0xaabbccdd);
	const Surface logical{reinterpret_cast<uint8_t*>(output.data()),4*output.size(),W,H,4*pitch};
	const Surface front{reinterpret_cast<uint8_t*>(panel.data()),4*panel.size(),H,W,4*H};
	DesktopQueue queue;
	FrameClient client;
	n150_frame_rect box[]={{x,y,a,rows,x,y,0,N150_FRAME_COPY},
		{x+52,y,b,rows,x+52,y,0,N150_FRAME_COPY}};
	const LayerSource source[]={{reinterpret_cast<const uint8_t*>(one.data()),4*(a+2)},
		{reinterpret_cast<const uint8_t*>(two.data()),4*(b+7)}};
	auto expected=output;
	const auto& traffic=client.traffic();
	const auto send=[&](unsigned height) {
		const auto previous=traffic;
		auto prior=model;
		assert(client.submit(queue,logical,front,angle,1,box,2,1,source));
		const size_t bytes=height*(a+b)*4;
		assert(traffic.verified==previous.verified+bool(height));
		assert(traffic.keptFrames==previous.keptFrames+!height);
		assert(traffic.uploaded==previous.uploaded+bytes && traffic.downloaded==previous.downloaded+bytes);
		assert(traffic.committed==previous.committed+bytes && model.transfers==prior.transfers+4*height);
		for (unsigned n=0;n<2;++n)
			for (unsigned j=0;j<rows;++j)
				memcpy(expected.data()+(y+j)*pitch+box[n].x,source[n].pixels+j*source[n].pitch,4*box[n].w);
		assert(output==expected);
	};
	send(rows);
	for (unsigned j=0;j<rows;++j) {
		send(0);
		one[j*(a+2)+a-1]^=1;
		send(1);
		output[(y+rows-1-j)*pitch+x+52]^=0x100;
		send(1);
	}
	two[0]^=1;
	one[(rows-1)*(a+2)]^=1;
	send(rows);
	send(0);
	assert(std::all_of(panel.begin(),panel.end(),[](auto p){return p==0xaabbccdd;}));
}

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
			const auto rows=reuse && i && batch.count==1 ? 1u:h;
			assert(output==expected && t.committed==before.committed+!keep*w*rows*4 && !t.failed);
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
		if (!baseline) {
			interiorChanges(angle);
			checkBandRows(angle);
			bandFault(angle,-1);
			for (unsigned at:{0u,y*W*4-1,y*W*4,((y+3)*W+x+63)*4,
					((y+3)*W+x)*4-1,((y+3)*W+x)*4,((y+3)*W+x+129)*4-1,
					((y+3)*W+x+129)*4,(y+3)*W*4-1,(y+3)*W*4,(y+4)*W*4-1,(y+4)*W*4,
					(y+13)*W*4-1,(y+13)*W*4,W*H*4-1})
				bandFault(angle,int(at));
		}
		identityFault(angle,false);
		identityFault(angle,true);
		run(angle,!baseline);
		assert(!model.open && model.opens==1 && model.closes==1);
	}
}
