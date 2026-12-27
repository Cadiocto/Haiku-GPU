// SPDX-License-Identifier: MIT
// Native user-mode component exercise. No device opens, display mappings,
// hardware submissions, decoder libraries or kernel hooks are needed.
#include "N150TiledRenderer.h"
#include "Run002SurfaceQueue.h"
#include "rcs/RcsContext.h"
#include <stdio.h>
#include <string.h>

namespace {
bool checkImages()
{
	using namespace n150_copy;
	// These are ordinary process pages and synthetic addresses only.
	alignas(4096) static uint64_t data[kRcsVmPages+kRcsGlobalPages][512];
	DmaPage vm[kRcsVmPages],global[kRcsGlobalPages];
	for (unsigned i=0;i<kRcsVmPages;++i) vm[i]={data[i],0x100000+8192*i};
	for (unsigned i=0;i<kRcsGlobalPages;++i)
		global[i]={data[kRcsVmPages+i],0x200000+8192*i};
	const RcsContextProfile profile{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
	const GgttSpan ring{0x10000,4096},context{0x20000,65536};
	const DmaRange excluded{0x300000,4096};
	for (unsigned v=0;v<4;++v) {
		if (!stageRcsProof(vm,v,v,&excluded,1,1+v,42)
			|| !buildRcsContext(profile,ring,context,kRcsBase,global,vm)
			|| !validateRcsContext(profile,ring,context,global,vm)
			|| !validateRcsProofImage(vm,v,v,1+v,42)) return false;
		if (!validateRcsRing(global[0])) return false;
		global[0].cpu[1]^=1;
		if (validateRcsRing(global[0])) return false;
		global[0].cpu[1]^=1;
		vm[kRcsTargetPage].cpu[0]^=1;
		if (!validateRcsFixedImage(vm,v,v,1+v,42)
			|| validateRcsProofImage(vm,v,v,1+v,42)) return false;
		vm[3].cpu[0]^=2;
		if (validateRcsFixedImage(vm,v,v,1+v,42)) return false;
	}
	return true;
}

constexpr unsigned width=67,height=35,cw=(width+1)/2,ch=(height+1)/2;
constexpr unsigned luma=width*height,left=61,top=23;
static uint32_t logical[1200][1920],front[1920][1200];

bool checkSurface(bool p010,unsigned rotation)
{
	using namespace n150_media;
	using namespace n150_render;
	using Queue=SurfaceQueue<1>;
	const unsigned bytes=p010 ? 2 : 1,pitch=2*cw*bytes;
	const LinearSurface layout{pitch*(height+ch),0,pitch*height,width,height,pitch,pitch,p010};
	uint8_t backing[4*cw*(height+ch)],reference[2*(luma+2*cw*ch)];
	const LinearStorage pool[]{{backing,sizeof(backing),layout}};
	Queue queue;
	Queue::Ticket ticket;
	LinearStorage slot{};
	struct Writer {
		const Queue::Ticket* expected;
		const uint8_t* base;
		bool complete;
	} writer{&ticket,backing,false};
	const Queue::Producer producer{&writer,[](void* cookie,Queue::Ticket key,
		const LinearStorage& storage) {
		const auto& state=*static_cast<Writer*>(cookie);
		return state.complete && key.serial==state.expected->serial
			&& key.owner==state.expected->owner && storage.base==state.base
			? Queue::Status::CpuVisible : Queue::Status::Pending;
	}};
	if (!queue.configure(pool) || !queue.beginFenced(1000,producer,ticket,slot)
		|| queue.completeFenced(ticket,nullptr,0)!=Queue::Completion::Pending
		|| queue.cancel(ticket)) return false;
	memset(slot.base,0xdd,slot.mapped);
	const auto sample=[&](unsigned i) { return (73*i+i/31+1)&(p010 ? 1023u : 255u); };
	// Tight planar reference, padded semiplanar output, odd chroma edges.
	for (unsigned i=0;i<luma+2*cw*ch;++i) {
		const unsigned v=sample(i);
		reference[i*bytes]=uint8_t(v);
		if (p010) reference[i*bytes+1]=uint8_t(v>>8);
		const unsigned col=i<luma ? i%width : 2*((i-luma)%cw)+(i>=luma+cw*ch);
		const unsigned row=i<luma ? i/width : height+((i-luma)/cw)%ch;
		uint8_t* dst=slot.base+row*pitch+col*bytes;
		dst[0]=uint8_t(p010 ? v<<6 : v);
		if (p010) dst[1]=uint8_t(v>>2);
	}
	writer.complete=true;
	if (queue.completeFenced(ticket,reference,(luma+2*cw*ch)*bytes)!=Queue::Completion::Ready)
		return false;
	Queue::Frame frame{};
	int64_t wait=0;
	if (queue.poll(999,500,false,wait,frame)!=Queue::Event::Wait || wait!=1
		|| queue.poll(1000,500,false,wait,frame)!=Queue::Event::Display) return false;

	const bool hd=rotation==270;
	const auto matrix=hd ? SdrMatrix::Limited709 : SdrMatrix::Limited601;
	uint32_t preview[height][width];
	auto* pixels=reinterpret_cast<uint8_t*>(preview);
	if (!queue.copyBgra(frame.ticket,matrix,pixels,sizeof(preview),width*4)) return false;
	uint32_t portrait[width][height];
	if (!queue.copyBgra(frame.ticket,matrix,reinterpret_cast<uint8_t*>(portrait),
		sizeof(portrait),height*4,hd ? VideoRotation::Left : VideoRotation::Right)) return false;
	queue.seek();
	if (queue.copyBgra(frame.ticket,matrix,pixels,sizeof(preview),width*4)
		|| queue.close() || !queue.release(frame.ticket) || !queue.close()) return false;
	memset(front,0,sizeof(front));
	Surface src{reinterpret_cast<uint8_t*>(preview),sizeof(preview),width,height,width*4};
	Surface screen{reinterpret_cast<uint8_t*>(logical),sizeof(logical),1920,1200,7680};
	Surface output{reinterpret_cast<uint8_t*>(front),sizeof(front),1200,1920,4800};
	TiledRenderer renderer;
	ScreenDamage damage;
	if (!renderer.fill(screen,{left,top,width,height},0x12345678,&damage)
		|| !renderer.copy(screen,left,top,src,{0,0,width,height},&damage)
		|| !renderer.close() || renderer.counts().verifiedPixels
		|| renderer.counts().cpuPixels!=2*luma
		|| damage.present(screen,output,rotation,1000,100)!=Present::Published
		|| damage.publishedPixels()!=luma) return false;
	for (unsigned y=0;y<1920;++y) for (unsigned x=0;x<1200;++x) {
		const unsigned u=(rotation==90 ? y : 1919-y)-left;
		const unsigned v=(rotation==90 ? 1199-x : x)-top;
		const uint32_t actual=front[y][x];
		if (u>=width || v>=height) {
			if (actual) return false;
			continue;
		}
		// Independent planar oracle at this inverse-rotated coordinate.
		const auto direct=hd ? portrait[width-1-u][v] : portrait[u][height-1-v];
		if (actual!=direct) return false;
		const double scale=p010 ? 4 : 1,kr=hd ? .2126 : .299,kb=hd ? .0722 : .114;
		const unsigned pair=luma+(v/2)*cw+u/2;
		const double level=(sample(v*width+u)/scale-16)*255/219;
		const double blue=level+2*(1-kb)*(sample(pair)/scale-128)*255/224;
		const double red=level+2*(1-kr)*(sample(pair+cw*ch)/scale-128)*255/224;
		const double green=(level-kr*red-kb*blue)/(1-kr-kb);
		const double bgr[]={blue,green,red};
		for (unsigned i=0;i<3;++i) {
			const auto ref=bgr[i]<0 ? 0 : bgr[i]>255 ? 255 : int(bgr[i]+0.5);
			const int channel=(actual>>(8*i))&255;
			if (channel<ref-1 || channel>ref+1) return false;
		}
		if ((actual>>24)!=255) return false;
	}
	DesktopQueue desktop;
	DesktopQueue::Ticket key{};
	DesktopQueue::Receipt done{};
	if (!desktop.begin(screen,1,key) || !desktop.copy(key,left,top,src,{0,0,width,height})
		|| !desktop.submit(key) || desktop.reclaim(key,done)
		|| desktop.present(output,1,rotation,1000,100)!=Present::Published
		|| !desktop.reclaim(key,done) || done.pixels!=1920*1200
		|| desktop.reclaim(key,done) || !desktop.close()) return false;
	return true;
}
}

int main()
{
	if (!checkImages()) { fputs("RCS image check failed\n",stderr); return 1; }
	for (unsigned i=0;i<4;++i) {
		if (!checkSurface(i>=2,(i&1) ? 270 : 90)) {
			fprintf(stderr,"surface case %u failed\n",i);
			return 2;
		}
	}
	puts("PASS CPU only: synthetic RCS images, NV12/P010 queue, producer fence, BT.601/709 color, tiled copy, 90/270 damage");
	return 0;
}
