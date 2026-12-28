// SPDX-License-Identifier: MIT
// This interpreter gets just the words read through GGTT and LRC. It
// follows both translation layers for every crossing of a page boundary.
static void executeFrame(Pair& job,uint64_t root,const uint32_t* b)
{
	const uint32_t* p=b+12;
	const bool copy=p[0]==0x50800008;
	assert(b[0]==0x10400002 && b[4]==0x10400002 && b[7]==~b[3]);
	assert(b[9]==0x11000001 && b[10]==0x22204 && b[11]==0x606);
	assert(b[22]==0x13000002 && b[26]==0x13004002 && b[31]==0x04000001);
	assert(copy || p[0]==0x54300005);
	assert((p[1]>>16)==(copy?0x300u:0x3f0u) && (p[1]&65535)==7680);
	assert(p[4]==0x03000000 && !p[5]);
	const unsigned x=p[2]&65535,y=p[2]>>16,right=p[3]&65535,bottom=p[3]>>16;
	assert(x<right && right<=1920 && y<bottom && bottom<=1200);
	const unsigned sx=p[6]&65535,sy=p[6]>>16;
	if (copy) {
		assert(sx+right-x<=1920 && sy+bottom-y<=1200);
		assert(p[7]==7680 && p[8]==0x02000000 && !p[9]);
	} else assert(!p[7] && !p[8] && !p[9]);
	for (unsigned row=0;row<bottom-y;++row) {
		uint64_t d=p[4]+(row+y)*7680+x*4;
		uint64_t s=p[8]+(row+sy)*7680+sx*4;
		for (unsigned left=(right-x)*4;left;) {
			unsigned n=4096-(d&4095);
			if (copy && n>4096-(s&4095)) n=4096-(s&4095);
			if (n>left) n=left;
			auto* dst=job.privateRange(root,d,n,true);
			assert(dst && n && !(n&3));
			if (copy) {
				auto* src=job.privateRange(root,s,n,false);
				assert(src && !job.privateRange(root,s,n,true));
				memcpy(dst,src,n);
			} else for (unsigned j=0;j<n;j+=4) memcpy(dst+j,p+6,4);
			left-=n;
			d+=n;
			s+=n;
		}
	}
	if (copy) ++copies;
	else ++fills;
}
