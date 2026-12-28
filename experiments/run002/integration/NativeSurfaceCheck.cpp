// SPDX-License-Identifier: MIT
// Native user-mode component exercise. No device opens, display mappings,
// hardware submissions, decoder libraries or kernel hooks are needed.
#include "N150TiledRenderer.h"
#include "Run002SurfaceQueue.h"
#include "rcs/RcsContext.h"
#include <stdio.h>
#include <string.h>

namespace {
static uint32_t logical[1200][1920],front[1920][1200];

// Use a CPU oracle for the four triangles, with independent stale
// receipt and visibility controls, then pass the same pixels through
// the desktop queue. This test never submits the prepared RCS batch.
bool checkReadback(const n150_copy::DmaPage (&vm)[n150_copy::kRcsVmPages],unsigned v)
{
	using namespace n150_copy;
	using namespace n150_render;
	auto* target=reinterpret_cast<uint32_t*>(vm[kRcsTargetPage].cpu);
	auto* proof=reinterpret_cast<uint32_t*>(vm[kRcsReceiptPage].cpu);
	const uint32_t seq=1+v;
	const auto checked=[&](bool retired,bool visible) {
		return checkRcsProof(target,proof,v,seq,42,retired,visible);
	};
	uint32_t expected[1024];
	for (auto& pixel:expected) pixel=kRcsPoison;
	for (unsigned y=4;y<28;++y) for (unsigned x=4;x<28;++x) {
		// Reflect around the center of the square in each axis.
		const unsigned a=(v==2 || v==3) ? 31-x:x;
		const unsigned b=(v==1 || v==2) ? 31-y:y;
		if (a>b) expected[y*32+x]=kRcsColor;
	}
	memcpy(target,expected,sizeof expected);
	proof[0]=seq; proof[1]=~seq; proof[2]=42; proof[3]=~42u;
	if (checked(false,true)!=RcsCheck::Pending || checked(true,false)!=RcsCheck::Pending)
		return false;
	for (unsigned word=0;word<4;++word) {
		proof[word]^=1;
		if (checked(true,true)!=RcsCheck::Pending) return false;
		proof[word]^=1;
	}
	target[0]^=1;
	if (checked(true,true)!=RcsCheck::PixelMismatch) return false;
	target[0]^=1;
	if (checked(true,true)!=RcsCheck::PixelMatch
		|| !validateRcsFixedImage(vm,v,v,seq,42) || validateRcsProofImage(vm,v,v,seq,42)) return false;
	// Use the panel geometry required by the actual desktop producer.
	Surface from{reinterpret_cast<uint8_t*>(target),4096,32,32,128};
	Surface screen{reinterpret_cast<uint8_t*>(logical),sizeof(logical),1920,1200,7680};
	Surface rotated{reinterpret_cast<uint8_t*>(front),sizeof(front),1200,1920,4800};
	for (unsigned angle=90;angle<=270;angle+=180) {
		memset(logical,0,sizeof(logical));
		memset(front,0xcc,sizeof(front));
		DesktopQueue queue;
		DesktopQueue::Ticket key{};
		DesktopQueue::Receipt receipt{};
		if (queue.begin(from,seq,key) || !queue.begin(screen,seq,key) || !queue.copy(key,7,3,from,{0,0,32,32})
			|| !queue.submit(key) || queue.reclaim(key,receipt)
			|| queue.present(rotated,seq,angle,1000,100)!=Present::Published
			|| !queue.reclaim(key,receipt) || receipt.pixels!=1920*1200
			|| receipt.ticket.owner!=&queue || receipt.ticket.serial!=key.serial
			|| receipt.generation!=seq || receipt.commands!=1 || receipt.result!=Present::Published
			|| queue.reclaim(key,receipt) || !queue.close() || queue.traffic().controls
			|| memcmp(target,expected,sizeof expected)) return false;
		for (unsigned y=0;y<1920;++y) for (unsigned x=0;x<1200;++x) {
			const auto u=(angle==90 ? y : 1919-y)-7;
			const auto w=(angle==90 ? 1199-x : x)-3;
			const auto ref=u<32 && w<32 ? expected[32*w+u] : 0;
			if (front[y][x]!=ref) return false;
		}
	}
	return true;
}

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
		if (!checkReadback(vm,v)) return false;
		if (!validateRcsFixedImage(vm,v,v,1+v,42)
			|| validateRcsProofImage(vm,v,v,1+v,42)) return false;
		vm[3].cpu[0]^=2;
		if (validateRcsFixedImage(vm,v,v,1+v,42)) return false;
	}
	return true;
}

constexpr unsigned width=67,height=35,cw=(width+1)/2,ch=(height+1)/2;
constexpr unsigned luma=width*height,left=61,top=23;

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
		Queue* queue;
		bool complete,inside,denied;
	} writer{&ticket,backing,&queue,false,false,false};
	const Queue::Producer producer{&writer,[](void* cookie,Queue::Ticket key,
		const LinearStorage& storage) {
		auto& state=*static_cast<Writer*>(cookie);
		if (!state.inside) {
			state.inside=true;
			state.denied=state.queue->completeFenced(key,nullptr,0)==Queue::Completion::Invalid;
			state.inside=false;
		}
		return state.complete && key.serial==state.expected->serial
			&& key.owner==state.expected->owner && storage.base==state.base
			? Queue::Status::CpuVisible : Queue::Status::Pending;
	}};
	if (!queue.configure(pool) || !queue.beginFenced(1000,producer,ticket,slot)
		|| queue.completeFenced(ticket,nullptr,0)!=Queue::Completion::Pending
		|| !writer.denied || queue.cancel(ticket)) return false;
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
	writer.denied=false;
	if (queue.completeFenced(ticket,reference,(luma+2*cw*ch)*bytes)!=Queue::Completion::Ready || !writer.denied)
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
		|| !renderer.close() || renderer.traffic().controls || renderer.counts().verifiedPixels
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
		|| desktop.reclaim(key,done) || !desktop.close() || desktop.traffic().controls) return false;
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
	puts("CPU RCS readback, dual rotation and nested producer checks passed");
	puts("N150_SURFACE_CONTROLS=0");
	puts("PASS CPU only: synthetic RCS images, NV12/P010 queue, producer fence, BT.601/709 color, tiled copy, 90/270 damage");
	return 0;
}
