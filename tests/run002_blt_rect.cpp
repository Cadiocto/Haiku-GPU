// SPDX-License-Identifier: MIT
#include "../experiments/run002/CopyPacket.h"
#include <cassert>
#include <cstdio>
using namespace n150_copy;

int main()
{
	const LinearRect s{{0x02000000,400u*4096},64,3200,320,480};
	const LinearRect d{{0x04000000,600u*4096},128,4800,320,480};
	uint32_t p[10]{};
	assert(packLinearCopy(s,d,p,10));
	assert(p[0]==0x50800008 && p[1]==(3u<<24|4800) && p[3]==(480u<<16|320)
		&& p[4]==0x04000080 && !p[5] && p[7]==3200 && p[8]==0x02000040 && !p[9]);
	assert(packLinearColor(d,0xfedcbafe,p,10) && p[0]==0x54300005 && p[6]==0xfedcbafe);
	auto invalid=d;
	invalid.width=1201; // 4804 bytes do not fit one 4800-byte row
	assert(!packLinearColor(invalid,0,p,10) && p[6]==0xfedcbafe);
	invalid=d; invalid.offset=invalid.bo.bytes-128;
	assert(!packLinearCopy(s,invalid,p,10));
	invalid=d; invalid.bo.va=s.bo.va+4096;
	assert(!packLinearCopy(s,invalid,p,10)); // alias even if starting pixels differ
	invalid=d; invalid.bo.va=kVaLimit-4096;
	assert(!packLinearColor(invalid,0,p,10));
	invalid=d; invalid.offset=UINT64_MAX;
	assert(!packLinearColor(invalid,0,p,10));
	invalid=d; invalid.height=0;
	assert(!packLinearColor(invalid,0,p,10));
	invalid=d; invalid.offset=4;
	assert(!packLinearCopy(s,invalid,p,10));
	invalid=d; invalid.width--;
	assert(!packLinearCopy(s,invalid,p,10));
	// Production BltRequest validator: independent source/destination strides,
	// bounded dimensions and offsets, exact backing sizes and fixed XRGB8888.
	const BltRequest copy{1,uint32_t(BltOperation::Copy),uint32_t(BltFormat::XRGB8888),
		3,2,32,48,32,64,uint32_t(kBacking),uint32_t(kBacking),0,0};
	const BltRequest fill{1,uint32_t(BltOperation::Fill),uint32_t(BltFormat::XRGB8888),
		2,3,0,32,0,96,0,uint32_t(kBacking),0xfedcbafe,0};
	assert(validBltRequest(copy) && validBltRequest(fill));
	auto badRequest=copy;
	badRequest.width=0; assert(!validBltRequest(badRequest));
	badRequest=copy; badRequest.height=0; assert(!validBltRequest(badRequest));
	badRequest=copy; badRequest.sourceOffset=UINT32_MAX; assert(!validBltRequest(badRequest));
	badRequest=copy; badRequest.destinationOffset=UINT32_MAX; assert(!validBltRequest(badRequest));
	badRequest=copy; badRequest.sourcePitch=0; assert(!validBltRequest(badRequest));
	badRequest=copy; badRequest.sourcePitch=32764; badRequest.width=1;
	badRequest.height=1; assert(!validBltRequest(badRequest));
	badRequest=copy; badRequest.destinationPitch=4; assert(!validBltRequest(badRequest));
	badRequest=copy; badRequest.sourceBytes=4096; assert(!validBltRequest(badRequest));
	badRequest=copy; badRequest.format=UINT32_MAX; assert(!validBltRequest(badRequest));
	badRequest=copy; badRequest.reserved=1; assert(!validBltRequest(badRequest));
	badRequest=fill; badRequest.sourceBytes=1; assert(!validBltRequest(badRequest));
	puts("PASS: packet offsets, unequal pitches, fixed fill/copy request validation, and no overlapping 2D copy");
}
