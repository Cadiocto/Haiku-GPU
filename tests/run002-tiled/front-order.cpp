// SPDX-License-Identifier: MIT
// Count real front stores and their publication fence on the SSE2 host.
#include "N150TiledRenderer.h"
#include "Run002StageTile.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
using Queue=n150_render::DesktopQueue;
unsigned pending=0,ordered=0,fences=0,direct=0;
uintptr_t streamBase=0;
unsigned streamCols=0,streamRows=0;
bool seen[16][300];
uintptr_t frontBase=0,clipBase=0;
unsigned frontCols=0,ordinary=0;
bool seenOrdinary[16][300];

// The same intrinsic also writes the scratch tile for non-pixel alignment.
// Only count direct front stores. Check the first and last byte of each,
// even when the starting address is not aligned to a 16-byte vector.
void ordinaryStore(__m128i* address,__m128i value)
{
	const uintptr_t p=uintptr_t(address);
	if (frontBase && p>=frontBase && p-frontBase<4800*1920) {
		assert(p-frontBase+16<=4800*1920);
		if (clipBase) {
			assert(p>=clipBase && !(p&3));
			const auto row=(p-clipBase)/4800,offset=(p-clipBase)%4800;
			assert(row<streamRows && offset+16<=4*frontCols);
			const auto prefix=streamBase-clipBase;
			if (streamCols && offset>=prefix)
				assert(!(p&15) && offset>=prefix+4*streamCols);
			else
				assert(offset%16==0 && (!streamCols || offset+16<=prefix));
			const auto word=offset/16;
			assert(!seenOrdinary[row][word]);
			seenOrdinary[row][word]=true;
		}
		ordinary+=4;
		pending+=4;
	}
	_mm_storeu_si128(address,value);
}

void stream(__m128i* address,__m128i value)
{
	const uintptr_t p=uintptr_t(address);
	assert(streamBase && !(streamBase&63) && !(p&15) && p>=streamBase);
	const auto row=(p-streamBase)/4800,word=(p-streamBase)%4800/16;
	assert(row<streamRows && word<streamCols/4 && !seen[row][word]);
	seen[row][word]=true;
	direct+=4;
	pending+=4;
	_mm_stream_si128(address,value);
}
const Queue::Receipt* receipt=nullptr;

bool storeRow(uint8_t* dst,const uint32_t* src,unsigned columns)
{
	pending+=columns;
	return Run002StoreFrontRow(dst,src,columns);
}

void finishRows(bool needed)
{
	assert(needed && pending && (!receipt || receipt->generation==0));
	Run002FinishFrontTile(needed);
	ordered+=pending;
	pending=0;
	++fences;
}
}

// Only direct stores in N150ScreenDamage.cpp are interposed here.
// The row helper above was already compiled from the unmodified header.
#define _mm_storeu_si128 ordinaryStore
#define _mm_stream_si128 stream
#define Run002StoreFrontRow storeRow
#define Run002FinishFrontTile finishRows
#include "N150ScreenDamage.cpp"
#undef _mm_storeu_si128
#undef _mm_stream_si128
#undef Run002StoreFrontRow
#undef Run002FinishFrontTile

static void checkDirect()
{
	using namespace n150_render;
	// Use a non-pixel source address and pitch, with unique values.
	constexpr unsigned pitch=4*1920+7;
	std::vector<uint8_t> input(1200*pitch+3,0xbc);
	const Surface src{input.data()+3,1200*pitch,1920,1200,pitch};
	for (unsigned j=0;j<1200;++j) for (unsigned i=0;i<1920;++i) {
		uint32_t pixel=j*1920+i;
		memcpy(src.pixels+j*pitch+i*4,&pixel,4);
	}
	std::vector<uint8_t> bytes(4*1920*1200+128);
	auto* aligned=bytes.data()+((64-(uintptr_t(bytes.data())&63))&63);
	Queue q;
	Queue::Receipt out{};
	receipt=&out;
	uint64_t generation=0;
	for (unsigned angle:{90,270}) for (unsigned phase=0;phase<64;++phase)
	for (unsigned width:{1,2,3,4,5,7,8,9,12,15,16,17})
	for (unsigned height:{1,2,3,4,5,6,7,8,15,16,17,31,32,63,64,96,124,125,126,
		127,128,129,143,144,191,192,193,254,255,256,257,511,1199,1200}) {
		auto* base=aligned+phase;
		const Surface dst{base,4*1920*1200,1200,1920,4800};
		// Exercise both ends of the first and last logical rows.
		// Leave a full front row on either side for the guard checks.
		const int left=height>=127 ? 64:(phase&4 ? 1:1919-int(width));
		const int top=height>=127 || (phase&8) ? 0:1200-int(height);
		const Rect damage{left,top,width,height};
		const unsigned y=angle==90 ? left:1920-left-width;
		const unsigned x=angle==90 ? 1200-top-height:top;
		auto* start=base+y*4800;
		memset(start-64,0xcd,width*4800+128);
		const auto first=uintptr_t(start)+x*4;
		frontBase=uintptr_t(base);
		clipBase=first;
		frontCols=height;
		memset(seenOrdinary,0,sizeof(seenOrdinary));
		streamBase=(first+63)&~uintptr_t(63);
		const auto end=(first+height*4)&~uintptr_t(63);
		streamCols=height>=128 && !(phase&3) ? (end-streamBase)/4:0;
		streamRows=width&~3u;
		memset(seen,0,sizeof(seen));
		out={};
		ordered=fences=direct=ordinary=0;
		++generation;
		assert(q.presentCompleted(src,dst,angle,generation,{generation,false},&damage,1,out)
			==Queue::Transfer::Held);
		assert(!pending && !fences && !direct && !ordinary);
		assert(q.presentCompleted(src,dst,angle,generation,{generation,true},&damage,1,out)
			==Queue::Transfer::Published);
		assert(!pending && fences==1 && ordered==width*height && out.pixels==ordered);
		const unsigned lead=streamCols ? (streamBase-first)/4:0;
		const unsigned tail=height-lead-streamCols;
		const unsigned ordinaryCols=phase&3 ? 0:(lead&~3u)+(tail&~3u);
		assert(direct==streamRows*streamCols && ordinary==streamRows*ordinaryCols);
		for (unsigned row=0;row<width;++row) for (unsigned i=0;i<1200;++i) {
			uint32_t pixel;
			memcpy(&pixel,start+row*4800+i*4,4);
			const auto sx=angle==90 ? y+row:1919-y-row;
			const auto sy=angle==90 ? 1199-i:i;
			assert(pixel==(i>=x && i<x+height ? sy*1920+sx:0xcdcdcdcdu));
		}
		for (int i=0;i<64;++i)
			assert(start[i-64]==0xcd && start[width*4800+i]==0xcd);
	}
	receipt=nullptr;
	streamBase=frontBase=clipBase=0;
	assert(q.close());
	puts("PASS aligned front stores and short/four-row transpose, 52224 clips, all 64 phases, 90/270, exactly one fence, guards");
}

int main()
{
	using namespace n150_render;
	std::vector<uint8_t> logical(1920*1200*4,0x33),front(logical.size());
	const Surface src{logical.data(),logical.size(),1920,1200,7680};
	checkDirect();
	frontBase=uintptr_t(front.data());
	const Surface dst{front.data(),front.size(),1200,1920,4800};
	for (unsigned angle:{90,270}) {
		Queue q;
		Queue::Receipt out{};
		receipt=&out;
		const Rect damage[]={{5,8,1,1},{5,10,1,1},{11,12,2,300},{19,3,7,5},{5,8,1,1}};
		for (unsigned count:{0,1,2,4,5}) {
			out={};
			ordered=fences=0;
			assert(q.presentCompleted(src,dst,angle,1,{1,false},damage,count,out)
				==Queue::Transfer::Held);
			assert(!pending && !fences && !out.generation);
			assert(q.presentCompleted(src,dst,angle,1,{1,true},damage,count,out)
				==Queue::Transfer::Published);
			assert(!pending && fences==bool(count) && ordered==(count<4 ? count:637));
			assert(out.generation==1 && out.pixels==ordered);
		}
		// One fence and exact union coverage on both sides of the
		// 16-piece snapshot boundary, including a duplicate final clip.
		for (unsigned count:{5,16,17}) for (bool overlap:{false,true}) {
			Rect spans[17]{};
			for (unsigned i=0;i<count;++i) spans[i]={int(23*i),int(11*i),11,9};
			if (overlap) spans[count-1]=spans[0];
			out={};
			ordered=fences=0;
			assert(q.presentCompleted(src,dst,angle,1,{1,true},spans,count,out)
				==Queue::Transfer::Published);
			assert(!pending && fences==1 && ordered==(count-overlap)*99 && out.pixels==ordered);
			spans[count-1].width=0;
			out={};
			ordered=fences=0;
			assert(q.presentCompleted(src,dst,angle,1,{1,true},spans,count,out)
				==Queue::Transfer::Held);
			assert(!pending && !ordered && !fences && !out.generation);
		}
		receipt=nullptr;
		ScreenDamage dirty;
		ordered=fences=0;
		assert(dirty.add(damage[0]) && dirty.add(damage[1]));
		assert(dirty.present(src,dst,angle,0,10,damage)==Present::Published);
		assert(!pending && fences==1 && ordered==1);
		assert(dirty.present(src,dst,angle,1,10)==Present::Deferred);
		assert(!pending && fences==1);
		assert(dirty.present(src,dst,angle,10,10)==Present::Published);
		assert(!pending && fences==2 && ordered==2);
	}
	puts("PASS TL14 host front order 90/270, one fence per nonempty disjoint or union batch,"
		" small rows, streaming stores, retained cursor and deferral");
}
