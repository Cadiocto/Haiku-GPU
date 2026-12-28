// SPDX-License-Identifier: MIT
// Linux CPU check for the staged app_server code. Restrict reads as well as
// checking the final frame: the display owner need not finish clean pixels.
#include "N150TiledRenderer.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

#ifdef NDEBUG
#error GuardedDesktopCheck requires assertions
#endif

using namespace n150_render;
namespace {
constexpr unsigned width=1920, height=1200, page=4096, pitch=3*page;
constexpr int top=313, bottom=889, hole=562, resume=579, span=page/4;
using Words=std::vector<uint32_t>;
using Ticket=DesktopQueue::Ticket;
using Receipt=DesktopQueue::Receipt;
using Transfer=DesktopQueue::Transfer;

// On each row a single readable page touches the left or right edge.
// The other pages, the cursor rows and all clean rows remain inaccessible.
void run(unsigned angle,int left)
{
	constexpr size_t bytes=pitch*height;
	auto* base=static_cast<uint8_t*>(mmap(nullptr,bytes,PROT_READ|PROT_WRITE,
		MAP_PRIVATE|MAP_ANONYMOUS,-1,0));
	assert(base!=MAP_FAILED);
	const size_t offset=left ? 2*page-4*width : 0;
	Surface src{base+offset,bytes-offset,width,height,pitch};
	Words front(width*height+32,0xc0ffee00);
	Surface dst{reinterpret_cast<uint8_t*>(front.data()+16),4*width*height,height,width,4800};
	Words panel=front, reference(bytes/4);
	for (size_t i=0;i<reference.size();++i)
		reference[i]=0xff000000u|((i*17093u+(i>>7))&0x00ffffffu);
	memcpy(base,reference.data(),bytes);
	const auto index=[&](int x,int y) { return (offset+y*pitch)/4+x; };
	const auto rotate=[&](int x,int y) {
		const int row=angle==90 ? x:int(width)-1-x;
		const int col=angle==90 ? int(height)-1-y:y;
		panel[16+row*height+col]=reference[index(x,y)];
	};
	const auto allow=[&](int start,int end) {
		for (int y=start;y<end;++y)
			assert(mprotect(base+4*index(left,y),page,PROT_READ)==0);
	};
	const auto restrictReads=[&](bool cursorOnly) {
		assert(mprotect(base,bytes,PROT_NONE)==0);
		if (cursorOnly) allow(hole,resume);
		else { allow(top,hole); allow(resume,bottom); }
	};

	DesktopQueue q;
	Ticket first{},edit{},retry{},restore{};
	Receipt done{};
	assert(q.begin(src,1,first) && q.submit(first));
	assert(q.present(dst,1,angle,100,10)==Present::Published && q.reclaim(first,done));
	assert(done.pixels==width*height && !q.reclaim(first,done));
	for (int y=0;y<int(height);++y)
		for (int x=0;x<int(width);++x) rotate(x,y);
	assert(front==panel);

	// Clip a fill at the panel edge, then use an overlapping diagonal
	// scroll and a translucent self-copy. Snapshot before each operation.
	assert(q.begin(src,1,edit));
	const int edge=left ? int(width)-13 : 0;
	constexpr uint32_t color=0xff34ef70;
	assert(q.fill(edit,{edge-(left ? 0:7),top,20,19},color));
	for (int y=top;y<top+19;++y)
		for (int x=edge;x<edge+13;++x) reference[index(x,y)]=color;
	for (unsigned alpha:{255u,137u}) {
		const int dx=(left ? -29:29), dy=alpha==255 ? -7:11;
		const Words before=reference;
		const Rect source{left+dx,top+dy,span,bottom-top};
		DesktopQueue::CommandReceipt command{};
		assert(q.copy(edit,left,top,src,source,alpha,&command));
		assert(command.work.cpuPixels==span*(bottom-top) && !command.work.verifiedPixels);
		for (int y=top;y<bottom;++y) for (int x=left;x<left+span;++x) {
			const auto a=before[index(x+dx,y+dy)], b=before[index(x,y)];
			uint32_t pixel=0xff000000;
			for (unsigned shift=0;shift<24;shift+=8) {
				const auto blend=alpha*((a>>shift)&255)+(255-alpha)*((b>>shift)&255);
				pixel|=((blend+127)/255)<<shift;
			}
			reference[index(x,y)]=pixel;
		}
	}
	assert(!memcmp(base,reference.data(),bytes));
	const Rect cursor{left,hole,span,resume-hole};
	constexpr size_t visible=span*(bottom-top-(resume-hole));
	assert(q.submit(edit));
	assert(mprotect(base,bytes,PROT_NONE)==0);
	assert(q.present(dst,1,angle,109,10,&cursor)==Present::Deferred);
	assert(!q.reclaim(edit,done) && q.cancel(edit) && !q.cancel(edit));
	assert(q.begin(src,1,retry) && q.submit(retry));
	assert(q.present(dst,1,360-angle,110,10,&cursor)==Present::Invalid);
	assert(!q.reclaim(retry,done) && !q.close() && front==panel);

	restrictReads(false);
	assert(q.present(dst,1,angle,110,10,&cursor)==Present::Published);
	assert(!q.reclaim(edit,done) && q.reclaim(retry,done) && !q.reclaim(retry,done));
	assert(done.ticket.serial==retry.serial && done.generation==1 && !done.commands);
	assert(done.pixels==visible);
	for (int y=top;y<bottom;++y) if (y<hole || y>=resume)
		for (int x=left;x<left+span;++x) rotate(x,y);
	assert(front==panel);

	// Release only the old cursor footprint on the next frame.
	restrictReads(true);
	assert(q.begin(src,1,restore) && q.submit(restore));
	assert(q.present(dst,1,angle,120,10)==Present::Published && q.reclaim(restore,done));
	assert(done.pixels==span*(resume-hole) && !q.reclaim(restore,done) && q.close());
	for (int y=hole;y<resume;++y) for (int x=left;x<left+span;++x) rotate(x,y);
	assert(front==panel);

	// AccelerantHWInterface uses the synchronous consumer. Cover both
	// direct disjoint pieces and the exact union with repeated descriptors.
	restrictReads(false);
	DesktopQueue display;
	const Rect parts[]={{left,top,span,hole-top},{left,resume,span,bottom-resume},
		{left+1,top,span-2,hole-top},{left,resume,span,1},{left,top,span,hole-top}};
	for (unsigned count:{2u,5u}) {
		std::fill(front.begin(),front.end(),0xc0ffee00);
		Words expected=front;
		for (int y=top;y<bottom;++y) if (y<hole || y>=resume)
			for (int x=left;x<left+span;++x) {
				const size_t at=16+(angle==90 ? x*height+height-1-y : (width-1-x)*height+y);
				expected[at]=reference[index(x,y)];
			}
		assert(display.presentCompleted(src,dst,angle,1,{1,true},parts,count,done)
			==Transfer::Published);
		assert(done.pixels==visible && front==expected);
	}
	assert(display.close());
	assert(mprotect(base,bytes,PROT_READ)==0);
	assert(!memcmp(base,reference.data(),bytes));
	assert(munmap(base,bytes)==0);
}
}

int main()
{
	assert(sysconf(_SC_PAGESIZE)==page);
	for (unsigned angle:{90u,270u}) for (int left:{0,int(width)-span}) run(angle,left);
	puts("PASS TL15 CPU desktop 4 guarded cases, 90/270, clipped fill, overlapping Copy/blend,"
		" cancel/retry, disjoint/union damage and cursor-only restoration");
}
