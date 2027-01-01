// SPDX-License-Identifier: MIT
// RAM-only extension of drawSetupPair. The mock engine produces expected
// surface bytes independently, retaining the actual shared BO across jobs.
#include "rcs/RcsSharedData.h"
namespace {
namespace shared_test {
alignas(4096) static uint8_t input[8<<20],surface[262144],signal[4096];
static bool useSeparate=false;
static unsigned tile(unsigned w,unsigned x,unsigned y)
{
	const unsigned row=(y&31)*16;
	const unsigned column=((4*x)&127)/16;
	return ((y/32)*(w/32)+x/32)*1024+(column*512+row)/4+x%4;
}
static uint32_t source(unsigned seq,unsigned k,unsigned x,unsigned y)
{
	const uint8_t p[]={uint8_t(7*seq+3*x+51*k),uint8_t(5*seq+13*y+73*k),
		uint8_t(11*x+17*y+19*seq+97*k),uint8_t(k ? ((x+y+seq)&3)*85:255)};
	uint32_t pixel;
	memcpy(&pixel,p,sizeof(p));
	return pixel;
}
static uint32_t expected(unsigned seed,bool texture,unsigned x,unsigned y)
{
	if (!texture)
		return (x<28 && y<28 && x+y>=32) ? 0xff0000ffu|(seed<<8):0xffff0000u;
	auto bg=source(seed,0,x>>1,y>>1),fg=source(seed,1,y>>2,31-(x>>2));
	const unsigned opacity=(fg>>24)/85;
	uint32_t rgba=0xff000000u;
	for (unsigned i=0;i<3;++i) {
		rgba|=(((bg&255)*(3-opacity)+(fg&255)*opacity+1)/3)<<(i*8);
		bg>>=8;
		fg>>=8;
	}
	return rgba;
}
static void scene(bool texture,unsigned seed,Binding* setup)
{
	using namespace shared_ref;
	const auto width=texture ? 128u:32u;
	memset(surface,0,sizeof(surface));
	memset(signal,0,sizeof(signal));
	signal[0]=1;
	static Binding writerView[12]{};
	for (unsigned seq:{3u,5u}) {
		const bool reader=seq==5;
		const auto* table=reader ? (texture ? textureReader:drawReader)
			:(texture ? textureWriter:drawWriter);
		unsigned cursor=0;
		Binding list[12]{};
		memset(input,0,sizeof(input));
		const unsigned target=reader || !texture ? 7:5;
		for (unsigned i=0;i<12;++i) {
			const auto& b=table[i];
			assert(b.size<=sizeof(input)-cursor);
			auto* data=input+cursor;
			unsigned handle=40+i;
			if (i==1) handle=3;
			if (i==10) handle=1;
			if ((reader && i==5) || (!reader && i==target)) { data=surface; handle=24; }
			if (i==11) { handle=reader ? 15:7; if (reader) data=signal; }
			list[i]={handle,b.size,b.va,b.write,data};
			for (unsigned j=0;j<b.count;++j) {
				const auto& line=lines[b.first+j];
				assert(line.offset<=b.size-64);
				memcpy(data+line.offset,line.words,64);
			}
			if (i==1) identifier(data);
			if (!reader && !texture && i==3) data[0]=seed;
			if (texture && !reader && (i==7 || i==8)) {
				const unsigned w=i==7 ? 64:32;
				for (unsigned y=0;y<w;++y) for (unsigned x=0;x<w;++x)
					reinterpret_cast<uint32_t*>(data)[tile(w,x,y)]=source(seed,i-7,x,y);
			}
			cursor+=b.size;
		}
		// Independent fixture from Iris #42 storage-renew, first pair.
		// Only the role-specific BO and its actual descriptor fields change.
		auto relocate=[&](unsigned i,unsigned desc,unsigned offset,uint64_t va,unsigned size) {
			auto& b=list[i];
			b.gpuVa=va;
			b.bytes=size;
			assert(offset+8<=list[desc].bytes);
			auto* data=static_cast<uint8_t*>(const_cast<void*>(list[desc].storage));
			memcpy(data+offset,&va,8);
		};
		const auto readLayout=[&](bool separate) {
			if (!separate) relocate(5,6,224,table[5].va,table[5].size);
			else if (texture) relocate(5,6,224,0x7effcd7000ULL,65536);
			else relocate(5,6,224,0x7effcf4000ULL,4096);
		};
		if (useSeparate) {
			if (reader) readLayout(true);
			else if (texture) {
				relocate(5,6,160,0x7effcd7000ULL,65536);
				relocate(7,6,224,0x7effcd3000ULL,16384);
				relocate(8,6,288,0x7effcd2000ULL,4096);
			} else {
				relocate(7,5,160,0x7effcf4000ULL,4096);
				relocate(7,5,224,0x7effcf4000ULL,4096);
			}
		}
		if (reader) {
			memmove(input,input+420,1284);
			memset(input+1284,0,420);
		}
		Job job{9,seq,reader ? 1u:2u,1,0,reader ? 1288u:texture ? 1624u:2464u,12,list,0};
		if (reader) job.previousCookie=74;
		const Ticket ticket{9,seq,70+seq};
		const auto send=[&](bool want=true) {
			const char* stage=nullptr;
			const auto rc=win::desktop.submitIris(win::globals,owner,win::gate,win::platform,
				win::quiet,win::screen,nullptr,0,profile,job,ticket,{},100,&stage);
			if (want && rc!=Event::Queued) fprintf(stderr,"shared seq=%u stage=%s\n",seq,stage);
			return rc;
		};
		const auto refuse=[&] {
			assert(send(false)==Event::Refused && win::desktop.close() && owner.releasable());
			assert(!win::held && !win::bound && !win::regs[0x550/4]);
			assert(win::desktop.retiredIris(epoch,{9,seq-1,69+seq}));
		};
		input[0]^=1;
		refuse();
		input[0]^=1;
		list[1].writable=!list[1].writable;
		refuse();
		list[1].writable=!list[1].writable;
		job.previousCookie++;
		refuse();
		job.previousCookie--;
		if (reader) {
			// A valid reader for the other profile must not consume
			// this writer, even with identical pixels and handle.
			readLayout(!useSeparate);
			refuse();
			readLayout(useSeparate);
			list[5].handle=95;
			refuse();
			list[5].handle=24;
			surface[17]^=0x40;
			refuse();
			surface[17]^=0x40;
			signal[0]=0;
			refuse();
			signal[0]=1;
		} else {
			auto* data=static_cast<uint8_t*>(const_cast<void*>(list[texture ? 7:3].storage));
			data[0]^=0x40;
			refuse();
			data[0]^=0x40;
		}
		assert(send()==Event::Queued);
		assert(win::regs[0x514/4]==seq<<5 && win::desktop.pollIris(ticket)==Event::Pending);
		// The WA is first in the RW pool. The output follows it, then the fence.
		auto* pixels=reinterpret_cast<uint32_t*>(result[1]);
		for (unsigned y=0;y<width;++y) for (unsigned x=0;x<width;++x)
			pixels[reader ? y*width+x:tile(width,x,y)]=expected(seed,texture,x,y);
		const auto prior=result[1][0];
		win::complete(0,seq);
		result[1][0]=prior;
		result[1+list[target].bytes/4096][0]=reader ? 2:1;
		assert(win::desktop.pollIris(ticket)==Event::Completed);
		assert(win::desktop.retiredIris(epoch,ticket) && win::desktop.close() && owner.releasable());
		if (reader) {
			assert(signal[0]==2);
			const auto* linear=static_cast<const uint32_t*>(list[7].storage);
			for (unsigned y=0;y<width;++y) for (unsigned x=0;x<width;++x)
				assert(linear[y*width+x]==expected(seed,texture,x,y));
			// Compare only immutable role metadata after the reader was
			// returned. No command, storage pointer or lease is provided.
			Job hint{9,6,2,1,0,0,12,writerView,0,ticket.cookie};
			auto& image=writerView[texture ? 5:7];
			const RcsIrisLane priorLane{writerView[11].gpuVa,writerView[11].handle,1};
			const auto same=[&] { return owner.matchesSecondWriter(hint,ticket,1,priorLane); };
			assert(same());
			const auto reject=[&](auto& member,auto wrong) {
				const auto saved=member;
				member=wrong;
				assert(!same());
				member=saved;
				assert(same() && owner.releasable());
			};
			reject(image.handle,95u);
			reject(image.bytes,image.bytes+4096);
			reject(image.gpuVa,image.gpuVa+4096);
			reject(image.writable,false);
			reject(writerView[2].handle,image.handle);
			reject(writerView[2].gpuVa,image.gpuVa);
			reject(hint.count,11u);
			reject(hint.objects,nullptr);
		} else {
			memcpy(writerView,list,sizeof(writerView));
			for (auto& b:writerView) b.storage=nullptr;
			setup[0].handle=10;
			setup[0].gpuVa=0x7effdbb000;
			setup[3].handle=9;
			setup[3].gpuVa=0x7effddb000;
			auto* batch=static_cast<uint32_t*>(const_cast<void*>(setup[0].storage));
			batch[332/4+2]=uint32_t(setup[3].gpuVa);
			memset(const_cast<void*>(setup[3].storage),0,4096);
			win::frame({9,4,2,1,0,360,4,setup,1},{9,4,74},{},4,true);
			assert(setup[3].storage && owner.releasable());
		}
	}
}
}
}
