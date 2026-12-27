// SPDX-License-Identifier: MIT
// Count real front stores and their publication fence on the SSE2 host.
#include "N150TiledRenderer.h"
#include "Run002StageTile.h"
#include <cassert>
#include <cstdio>
#include <vector>

namespace {
using Queue=n150_render::DesktopQueue;
unsigned pending=0,ordered=0,fences=0;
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

#define Run002StoreFrontRow storeRow
#define Run002FinishFrontTile finishRows
#include "N150ScreenDamage.cpp"
#undef Run002StoreFrontRow
#undef Run002FinishFrontTile

int main()
{
	using namespace n150_render;
	std::vector<uint8_t> logical(1920*1200*4,0x33),front(logical.size());
	const Surface src{logical.data(),logical.size(),1920,1200,7680};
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
