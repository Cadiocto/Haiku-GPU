// SPDX-License-Identifier: MIT
// Compare the real result predicates against independently painted host
// images. This fixture has no command decoder, lease or dispatch.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cinttypes>
#include <initializer_list>
#include "../../experiments/run002/rcs/RcsContext.cpp"

namespace {
using namespace n150_copy;
using namespace n150_copy::rcs_file;
alignas(4096) uint32_t tile[16384],pack[16384],descriptors[16384],scratch[1024];
alignas(4096) uint64_t counter[2][512];
unsigned refused,checked,frames,second,changed;

// Match the GL client's half-plane test, not the kernel's integer bounds.
uint32_t reference(unsigned serial,bool texture,unsigned x,unsigned y)
{
	if (!texture) {
		constexpr int points[][2]={{17,16},{113,16},{113,112},{17,112}};
		for (unsigned j=0;j<3;++j) {
			const auto& p=points[(serial+j)&3];
			const auto& q=points[(serial+(j+1)%3)&3];
			if ((q[0]-p[0])*(4*int(y)+2-p[1])<=(q[1]-p[1])*(4*int(x)+2-p[0]))
				return 0xffff0000u;
		}
		return 0xff0000ffu|(serial<<8);
	}
	const unsigned i=x>>2,j=y>>2;
	const unsigned uv[][2]={{i,j},{j,31-i},{31-i,31-j},{31-j,i}};
	const unsigned u=uv[serial&3][0],v=uv[serial&3][1];
	const uint8_t back[]={uint8_t(7*serial+3*(x/2)),uint8_t(13*(y/2)+5*serial),
		uint8_t(11*(x/2)+17*(y/2)+19*serial)};
	const uint8_t front[]={uint8_t(7*serial+3*u+51),uint8_t(13*v+5*serial+73),
		uint8_t(11*u+17*v+19*serial+97)};
	const unsigned opacity=(u+v+serial)%4;
	uint32_t pixel=0xff000000u;
	for (unsigned c=0;c<3;++c)
		pixel|=((back[c]*(3-opacity)+front[c]*opacity+1)/3)<<(c*8);
	return pixel;
}

// Intel Y0, byte columns of width 16 and tiles of 128 bytes x 32 rows.
unsigned index(unsigned x,unsigned y,unsigned w,bool linear)
{
	if (linear) return y*w+x;
	const unsigned bytes=x*4;
	const unsigned page=y/32*((w*4+127)/128)+bytes/128;
	return (page*4096+(bytes%128)/16*512+y%32*16+bytes%16)/4;
}

void paint(uint32_t* dst,unsigned w,unsigned h,bool linear,unsigned serial,bool texture)
{
	for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x)
		dst[index(x,y,w,linear)]=reference(serial,texture,x,y);
}

void descriptor(unsigned at,unsigned w,unsigned h,uint64_t va,bool linear)
{
	auto* row=descriptors+at/4;
	row[0]=linear ? 0x831d4000:0x231df000;
	row[1]=linear ? 0x04000000:0xe0000000+h/4;
	row[2]=linear ? (((w*h-1)>>7)<<16)+127:((h-1)<<16)+w-1;
	row[3]=linear ? 3:128*((w+31)/32)-1;
	row[5]=linear ? 0:256;
	row[7]=0x09770000;
	row[8]=va;
	row[9]=va>>32;
}

// Only role metadata and read-only state records enter from CPU traces.
// Never ingest batch contents or any image from a recording.
void readTrace(Binding* list,unsigned serial,unsigned sequence,unsigned& image,unsigned& state,
	unsigned& output,unsigned& fence)
{
	unsigned q=0,s=0,rows=0;
	assert(scanf("%u%u%u%u%u%u%u",&s,&q,&image,&state,&output,&fence,&rows)==7);
	assert(serial==s && sequence==q && rows<=1024 && image<12 && output<12 && state<12 && fence<12);
	for (unsigned k=0;k<12;++k) {
		unsigned flags=0;
		auto& b=list[k];
		assert(scanf("%u%u%" SCNu64 "%u",&b.handle,&b.bytes,&b.gpuVa,&flags)==4);
		b.writable=(flags&4)!=0;
	}
	for (unsigned k=0;k<rows;++k) {
		unsigned offset=0;
		assert(scanf("%u",&offset)==1 && !(offset%64) && offset<sizeof(descriptors));
		for (unsigned x=0;x<16;++x) assert(scanf("%u",&descriptors[offset/4+x])==1);
	}
}

void exercise(unsigned first,bool texture,bool trace)
{
	memset(tile,0,sizeof(tile));
	memset(pack,0,sizeof(pack));
	memset(counter,0,sizeof(counter));
	counter[1][0]=1; // reader setup render, independent of compute
	unsigned imageHandle=0;
	uint64_t imageVa=0;
	for (unsigned n=0;n<16;++n) {
		const unsigned w=texture ? 128:(n/4==1 ? 40:32);
		const unsigned h=texture ? 128:(n/4==2 ? 36:32);
		const unsigned serial=first+n;
		const bool resize=!texture && n>0 && n%4==0;
		const unsigned size=texture ? 65536:((w>32 || h>32) ? 8192:4096);
		if (resize) memset(tile,0,sizeof(tile));
		for (bool reader:{false,true}) {
			const unsigned seq=reader ? 5+2*n:n ? 4+2*n:3;
			Binding list[12]{};
			memset(descriptors,0,sizeof(descriptors));
			unsigned i=reader ? 6:texture ? 5:7,k=reader ? 7:texture ? 6:5;
			unsigned out=reader ? 8:i,f=11;
			const unsigned offset=reader ? 192+256*n:texture ? 128:192+384*(n/4)+64*(n%4);
			if (trace) readTrace(list,serial,seq,i,k,out,f);
			else {
				const unsigned v=texture ? 0:n/4;
				list[i]={24+v,size,0x7effa00000ULL-v*0x20000,!reader,tile};
				list[k]={reader ? 14u:6u,65536,reader ? 0x1ff7df000ULL:0x1ff7ef000ULL,
					false,descriptors};
				list[1]={3,4096,0x7effdff000,true,scratch};
				list[f]={reader ? 15u:7u,4096,reader ? 0x7effd99000ULL:0x7effdfe000ULL,
					true,counter[reader]};
				descriptor(offset,w,h,list[i].gpuVa,false);
				if (reader) {
					list[out]={21,texture ? 65536u:8192u,
						texture ? 0x7effd27000ULL:0x7effd35000ULL,true,pack};
					descriptor(offset-128,w,h,list[out].gpuVa,true);
				}
			}
			list[1].storage=scratch;
			list[i].storage=tile;
			list[k].storage=descriptors;
			list[f].storage=counter[reader];
			if (reader) list[out].storage=pack;
			assert(list[i].bytes==size && list[k].bytes==65536 && list[f].bytes==4096);
			if (!reader && (!n || resize)) {
				assert(list[i].handle!=imageHandle && list[i].gpuVa!=imageVa);
				imageHandle=list[i].handle;
				imageVa=list[i].gpuVa;
				changed+=resize;
			}
			SharedVersion version{23,1,first|0x200u|(texture ? 0x100u:0u),serial,
				{imageVa,imageHandle,size}};
			Job j{23,seq,reader ? 2u:1u,1,0,0,12,list,0,seq>3 ? 100u+seq:0u};
			const auto verify=[&](bool done){ return sharedFrameResult(j,version,done); };
			assert(verify(false));
			assert(!verify(true)); ++refused;
			auto* data=reader ? pack:tile;
			data[0]^=1;
			assert(!verify(false)); ++refused;
			data[0]^=1;
			++counter[reader][0];
			// A new fence with the old pixels is insufficient.
			assert(!verify(true)); ++refused;
			paint(data,w,h,reader,serial,texture);
			assert(verify(true));
			checked+=w*h;
			++frames;
			second+=n==1;
			const auto bad=[&](auto& field) {
				const auto before=field;
				field^=1;
				assert(!verify(true));
				field=before;
				++refused;
			};
			bad(version.serial);
			bad(version.generation);
			bad(version.scene);
			bad(version.vm);
			bad(version.image.va);
			bad(version.image.bytes);
			bad(version.image.handle);
			bad(j.slot);
			bad(j.vm);
			bad(j.generation);
			bad(j.start);
			bad(j.count);
			const auto previous=j.previousCookie;
			j.previousCookie=previous ? 0:1;
			assert(!verify(true)); ++refused;
			j.previousCookie=previous;
			const auto unrelated=list[2];
			list[2].handle=imageHandle;
			assert(!verify(true)); ++refused;
			list[2]=unrelated;
			list[2].gpuVa=imageVa;
			assert(!verify(true)); ++refused;
			list[2]=unrelated;
			bad(list[i].handle);
			bad(list[i].gpuVa);
			bad(list[i].bytes);
			bad(list[k].bytes);
			bad(list[f].gpuVa);
			bad(counter[reader][0]);
			bad(counter[reader][511]);
			bad(descriptors[offset/4]);
			bad(descriptors[offset/4+2]);
			bad(descriptors[offset/4+3]);
			bad(descriptors[offset/4+8]);
			bad(data[index(w-1,h-1,w,reader)]);
			bad(data[index(23,16,w,reader)]);
			if (!texture && w>32 && !reader) bad(data[index(w,0,w,false)]);
			if (!texture && h>32 && !reader) bad(data[index(0,h,w,false)]);
			if (reader) {
				bad(tile[index(w-1,h-1,w,false)]);
				bad(descriptors[(offset-128)/4+2]);
				bad(descriptors[(offset-128)/4+3]);
				bad(list[out].gpuVa);
				if (!texture) {
					bad(pack[2047]);
					if (n>=8) bad(pack[1279]);
				}
			}
			const auto prior=version;
			version.serial=serial>first ? serial-1:first+16;
			assert(!verify(true)); ++refused;
			version=prior;
			list[2].writable=true;
			assert(!verify(true)); ++refused;
			list[2].writable=false;
			list[i].writable=reader;
			assert(!verify(true)); ++refused;
			list[i].writable=!reader;
			assert(verify(true));
			if (n && !resize) {
				paint(data,w,h,reader,serial-1,texture);
				assert(!verify(true)); ++refused;
				paint(data,w,h,reader,serial,texture);
			}
			if (n) {
				RcsIrisResources refs{};
				refs.shared=version.scene;
				uint32_t seed=first;
				// The production route still requires full independent
				// command admission; the pixel predicate cannot grant it.
				assert(!sharedResult(j,refs,seed,true)); ++refused;
			}
		}
	}
}
}
int main(int argc,char** argv)
{
	const bool trace=argc==2 && !strcmp(argv[1],"--trace");
	assert(argc==1 || trace);
	for (bool texture:{false,true}) for (unsigned first:{1u,17u}) exercise(first,texture,trace);
	if (trace) { unsigned extra; assert(scanf("%u",&extra)==EOF); }
	assert(frames==128 && second==8 && checked==1120256 && changed==6);
	printf("IRIS_SHARED_RESULT=PASS descriptors=%s views=%u second=%u matched_pixels=%u "
		"resizes=%u refused=%u images=HOST lease=NOT_RUN GPU=NOT_RUN\n",
		trace ? "MESA_TRACE":"MODEL",frames,second,checked,changed,refused);
}
