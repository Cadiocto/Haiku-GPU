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
		vm[3].cpu[0]^=2;
		if (validateRcsProofImage(vm,v,v,1+v,42)) return false;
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
	if (!queue.configure(pool) || !queue.begin(1000,ticket,slot)) return false;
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
	if (queue.complete(ticket,reference,(luma+2*cw*ch)*bytes)!=Queue::Completion::Ready)
		return false;
	Queue::Frame frame{};
	int64_t wait=0;
	if (queue.poll(999,500,false,wait,frame)!=Queue::Event::Wait || wait!=1
		|| queue.poll(1000,500,false,wait,frame)!=Queue::Event::Display) return false;

	// Use a grayscale luma preview to check movement of samples and damage.
	// This is not a color converter or a physical presentation.
	uint32_t preview[height][width];
	for (unsigned y=0;y<height;++y) for (unsigned x=0;x<width;++x) {
		const auto gray=frame.base[y*pitch+x*bytes+bytes-1];
		preview[y][x]=0xff000000u|gray*0x010101u;
	}
	if (!queue.release(frame.ticket) || !queue.close()) return false;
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
		uint32_t expected=0;
		if (u<width && v<height) {
			const auto gray=sample(v*width+u)>>(p010 ? 2 : 0);
			expected=0xff000000u|gray*0x010101u;
		}
		if (front[y][x]!=expected) return false;
	}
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
	puts("PASS CPU only: synthetic RCS images, NV12/P010 queue, tiled copy, 90/270 damage");
	return 0;
}
