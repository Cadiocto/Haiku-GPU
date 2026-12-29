// SPDX-License-Identifier: MIT
// A CPU decoder supplies the data. Construct tiles in physical byte order,
// including extraneous columns, guarded rows and chroma alignment.
#include "HevcReadback.h"
#include <vector>
namespace readback {
using namespace n150_media;
static size_t bytes;
static std::vector<uint8_t> reference,tiles;
void test(const HevcStorage& shape,unsigned width,unsigned height,bool ten,bool synthetic=false)
{
	const unsigned row=width*(ten ? 2:1);
	const auto n=size_t(row)*height*3/2;
	reference.resize(n);
	tiles.assign(shape.surfaceBytes,0x55);
	if (synthetic) {
		for (size_t i=0;i<n;++i) reference[i]=uint8_t(i*37);
	} else {
		assert(fread(reference.data(),1,n,stdin)==n);
		bytes+=n;
	}
	const unsigned pitch=row+16;
	const unsigned y=16,uv=y+height*pitch+32;
	std::vector<uint8_t> dest(uv+height/2*pitch+16,0xac);
	LinearSurface out{dest.size(),y,uv,width,height,pitch,pitch,ten};
	auto* dst=tiles.data();
	for (unsigned p=0;p<2;++p)
		for (unsigned top=0;top<shape.uvRows/(p+1);top+=32)
			for (unsigned x=0;x<shape.pitch;x+=16)
				for (unsigned j=0;j<32;++j,dst+=16) {
					if (x>=row || top+j>=height/(p+1)) continue;
					const auto* src=reference.data()+(p*height+top+j)*row+x;
					memcpy(dst,src,x+16<=row ? 16:row-x);
				}
	assert(dst==tiles.data()+tiles.size());
	const auto copy=[&] {
		return hevcReadback(shape,tiles.data(),tiles.size(),out,dest.data(),dest.size());
	};
	assert(!hevcReadback(shape,tiles.data(),tiles.size()-1,out,dest.data(),dest.size()));
	assert(!hevcReadback(shape,tiles.data(),tiles.size(),out,dest.data(),dest.size()-1));
	assert(!hevcReadback(shape,tiles.data(),tiles.size(),out,tiles.data(),tiles.size()));
	out.yPitch=row-1;
	assert(!copy());
	out.yPitch=pitch;
	for (auto b:dest) assert(b==0xac);
	assert(copy());
	size_t at=0;
	for (unsigned p=0;p<2;++p) {
		for (unsigned i=0;i<height/(p+1);++i) {
			const size_t pos=(p ? uv:y)+i*pitch;
			for (;at<pos;++at) assert(dest[at]==0xac);
			assert(!memcmp(dest.data()+pos,reference.data()+(p*height+i)*row,row));
			at=pos+row;
		}
	}
	for (;at<dest.size();++at) assert(dest[at]==0xac);
}
}
