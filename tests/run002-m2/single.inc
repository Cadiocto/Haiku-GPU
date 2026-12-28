// SPDX-License-Identifier: MIT
// Execute only the 38-dword single-BLT ring through the driver's own tables.
struct Packet16 {
	bool copy;
	uint32_t width,height,dPitch;
	uint64_t d,s;
};
// This parser takes only mapped ring words, independent of BltRequest,
// CopyPacket, the driver metadata and the userspace pixel comparison.
static bool decodeSingle(const uint32_t* b,uint32_t tail,Packet16& out)
{
	if (!b || tail!=152 || b[0]!=0x10400002 || b[4]!=0x10400002 || !b[1]
		|| (b[1]&4095) || b[2] || b[6] || b[5]!=b[1]+4 || b[7]!=~b[3] || !b[3]
		|| b[8] || b[9]!=0x11000001 || b[10]!=0x22204 || b[11]!=0x606
		|| b[22]!=0x13000002 || b[23] || b[24] || b[25] || b[26]!=0x13004002
		|| (b[27]&4095)!=0x104 || b[28] || !b[29] || b[30] || b[31]!=0x04000001
		|| b[32]!=0x02800000 || b[33]!=0x0e40c003 || b[34] || b[36] || b[37]
		|| b[35]!=(b[27]&0xfffff000u)+0xc8) return false;
	const auto* p=b+12;
	const bool copy=p[0]==0x50800008;
	if ((!copy && p[0]!=0x54300005) || p[2]) return false;
	const uint32_t w=p[3]&65535,h=p[3]>>16,dPitch=p[1]&65535;
	if ((p[1]>>16)!=(copy?0x300u:0x3f0u) || !w || !h || h>32 || w>64) return false;
	const auto address=[](const uint32_t* words) { return uint64_t(words[0])|(uint64_t(words[1])<<32); };
	const uint64_t d=address(p+4),s=address(p+8);
	const auto fits=[&](uint64_t a,uint64_t bo,uint32_t pitch) {
		return a>=bo && a-bo<8192 && !(a&31) && pitch && !(pitch&3) && pitch<=256
			&& (a-bo)%pitch+w*4<=pitch && a-bo+uint64_t(h-1)*pitch+w*4<=8192;
	};
	if (!fits(d,kCopyDestination.va,dPitch)
		|| (copy ? (p[6] || !fits(s,kCopySource.va,p[7])) : (p[7] || s))) return false;
	out={copy,w,h,dPitch,d,s};
	return true;
}

static void rejectMalformed(const uint32_t* b)
{
	Packet16 bad{};
	assert(!decodeSingle(b,208,bad) && !decodeSingle(b,144,bad));
	for (unsigned i:{0u,2u,7u,9u,10u,12u,13u,14u,16u,17u,19u,20u,21u,22u,26u,27u,35u}) {
		uint32_t words[38];
		memcpy(words,b,sizeof(words));
		words[i]^=1;
		assert(!decodeSingle(words,152,bad));
	}
	uint32_t words[38];
	memcpy(words,b,sizeof(words));
	words[15]=0;
	assert(!decodeSingle(words,152,bad));
	words[15]=(33u<<16)|1u;
	assert(!decodeSingle(words,152,bad));
	words[15]=b[15];
	words[16]=kCopyDestination.va+kBacking;
	assert(!decodeSingle(words,152,bad));
}

static void single(Pair& job)
{
	assert(f.gpuVisible && job.stores==5 && job.tag && job.tag<=2046);
	assert(job.tag==publications && (reg(0x223a0)&0xffff)==0);
	const auto* lrc=job.globalPage(uint64_t(job.contextAddress)+4096,false);
	assert(lrc && lrc[7]==152 && lrc[0x30]==0x22274 && lrc[0x32]==0x22270);
	const uint64_t root=(uint64_t(lrc[0x31])<<32)|lrc[0x33];
	const auto* b=job.globalPage(lrc[9],false);
	assert(b && b==job.ring);
	Packet16 parsed{};
	assert(decodeSingle(b,lrc[7],parsed));
	if (publications<=2) rejectMalformed(b);
	const auto [copy,w,h,dPitch,d,s]=parsed;
	auto* receipt=job.globalPage(b[1],true);
	auto* status=job.globalPage(b[27]&0xfffff000u,true);
	assert(receipt && receipt==job.evidence && status && status==job.hwsp && b[29]==publications);
	const auto* p=b+12;
	for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x) {
		auto* dst=job.privateRange(root,d+y*dPitch+x*4,4,true);
		assert(dst);
		if (copy) {
			const auto at=s+y*p[7]+x*4;
			const auto* src=job.privateRange(root,at,4,false);
			assert(src && !job.privateRange(root,at,4,true));
			memcpy(dst,src,4);
		} else memcpy(dst,p+6,4);
	}
	if (copy) ++copies;
	else ++fills;
	status[0x100/4]=b[29]; receipt[0]=b[3]; receipt[1]=b[7];
	auto* csb=reinterpret_cast<uint64_t*>(status)+kCsbRingOffset/8;
	csb[1]=1ULL|(3ULL<<3)|(uint64_t(job.tag)<<15)|(0x7ffULL<<47);
	csb[2]=(3ULL<<3)|(0x7ffULL<<15)|(uint64_t(job.tag)<<47);
	status[kCsbTailOffset/4]=2;
	reg(0x223a0)=ringTest::trial==ringTest::LegacyCleared ? 0x2002u:2u;
	job.retired=true;
}
