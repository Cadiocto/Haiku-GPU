#include <cassert>
#include <initializer_list>
#include "../headers/private/graphics/intel_extreme/N150Layout.h"
int main()
{
	const unsigned bar = 0x40000000, bytes = 4800 * 1920;
	assert(n150_board(0x46d4,0x1e50,0x8039));
	assert(!n150_board(0x46d1,0x1e50,0x8039));
	assert(!n150_board(0x46d4,0x1e50,0x8038));
	assert(n150_layout(1200,1920,32,4800,bar,bytes,bar));
	assert(n150_layout(1200,1920,32,5120,bar,5120*1920+4096,bar+4096));
	assert(!n150_layout(1024,768,32,4800,bar,bytes,bar));
	assert(!n150_layout(1920,1200,32,7680,bar,bytes,bar));
	assert(!n150_layout(1200,1920,24,4800,bar,bytes,bar));
	assert(!n150_layout(1200,1920,32,4800,bar,bytes-1,bar));
	assert(!n150_layout(1200,1920,32,4800,bar,bytes,bar+4096));
	assert(!n150_layout(1200,1920,32,4800,bar,~0ULL,bar));
	for (int pitch : { -1, 0, 4096, 4801, 65536 })
		assert(!n150_layout(1200,1920,32,pitch,bar,2*bytes,bar));
	unsigned dim = 1919*65536 + 1199, ctl = 0x84000000;
	assert(n150_plane(ctl,75,0,dim,0,0,0,4800));
	for (unsigned bit : {31u, 24u, 20u, 15u, 12u, 10u, 8u, 4u, 0u})
		assert(!n150_plane(ctl^(1u<<bit),75,0,dim,0,0,0,4800));
	assert(!n150_plane(ctl,64,0,dim,0,0,0,4800));
	assert(!n150_plane(ctl,75,0,dim,4096,0,0,4800));
	assert(!n150_plane(ctl,75,0,dim,0,1,0,4800));
	assert(!n150_plane(ctl,75,0,dim-1,0,0,0,4800));
}
