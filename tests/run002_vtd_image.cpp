// SPDX-License-Identifier: MIT
#include "../experiments/run002/kernel/NativeVtdImage.h"
#include <assert.h>
#include <stdio.h>
using namespace n150_copy;

alignas(4096) static uint64_t words[512*5];
static unsigned used=0,alloc=0,drop=0;
static int denied=-1;
static bool cannotDelete=false,alias=false;
constexpr uint64_t pa=0x500000;
area_id create_area(const char*,void** cpu,unsigned,size_t len,unsigned lock,unsigned)
{
	assert(lock==B_FULL_LOCK && len==sizeof(words));
	*cpu=words; used=0;++alloc;
	return 9;
}
status_t delete_area(area_id area)
{
	assert(area==9);
	++drop;
	return cannotDelete ? B_BUSY : B_OK;
}
int32_t get_memory_map(const void* ptr,size_t bytes,physical_entry* out,int32_t count)
{
	assert(bytes==4096 && count==1);
	assert(ptr==words+used*512);
	const auto i=used++;
	if (int(i)==denied) return B_BAD_DATA;
	*out={pa+(alias ? 0 : i*4096),bytes};
	return B_OK;
}

int main()
{
	const VtdSlMap maps[]={{0x1000,0x600000,VtdAccess::ReadWrite}};
	NativeVtdImage image;
	assert(image.prepare(maps,1,39,2)==B_OK && used==5 && alloc==1);
	assert(words[512*3]==((pa+4096*4)|1));
	assert(words[512*4+32]==(pa|1) && words[512*4+33]==0x201);
	for (unsigned i=1;i<512;++i) assert(!words[512*3+i]);
	for (unsigned i=0;i<512;++i)
		if (i!=32&&i!=33) assert(!words[512*4+i]);
	assert(image.prepare(maps,1,39,2)==B_BUSY);
	assert(image.discard()==B_OK && drop==1);
	for (denied=0;denied<5;++denied)
		assert(image.prepare(maps,1,39,2)==B_BAD_DATA && drop==unsigned(2+denied));
	denied=-1;alias=true;cannotDelete=true;
	assert(image.prepare(maps,1,39,2)==B_BUSY);
	assert(image.prepare(maps,1,39,2)==B_BUSY);
	cannotDelete=false; assert(image.discard()==B_OK);
	alias=false;
	assert(image.prepare(maps,1,39,2,pa+4096*2)==B_BAD_DATA);
	const VtdSlMap exposed[]={{0x1000,pa+4096*3,VtdAccess::Read}};
	assert(image.prepare(exposed,1,39,2)==B_BAD_DATA);
	puts("PASS: native VM adapter for detached legacy VT-d root/context/SLPT; map failures retain on failed discard");
}
