// SPDX-License-Identifier: MIT
// RAM-only fixture. Feed the Mesa capture to the real parser and simulate
// device writes into private copies, never the application's storage.
#include "rcs/RcsTriangleData.h"
#include "rcs/RcsBlendData.h"
#include "rcs/RcsDepthData.h"
namespace {
static __attribute__((noinline)) void finishDraw(NativeRcsIrisVm& tri,const RcsIrisPool& mem,
	RcsIrisStep& step,unsigned color,uint8_t* input,const Binding& wa,const Binding& auxiliary)
{
	// Independent compute initializer from the same capture. It may
	// touch the same WA, with a different signal and retained context.
	constexpr uint32_t setup[]={
		0x7a000204,0x100000,0x0,0x0,0x0,0x0,
		0x69041310,0x11000001,0xb134,0xb0000040,0x7a000004,0x103021,
		0x0,0x0,0x0,0x0,0x7a000004,0x104000,
		0xffdff080,0x7e,0x0,0x0,0x61010014,0x41,
		0x0,0x40000,0x41,0x1,0x41,0x2,
		0x41,0x0,0x41,0x0,0xfffff001,0xfffff001,
		0xfffff001,0xfffff001,0x40,0x0,0x0,0x40,
		0x0,0x0,0x7a000204,0x100404,0x0,0x0,
		0x0,0x0,0x7a000004,0x104000,0xffdff080,0x7e,
		0x0,0x0,0x11000001,0x7008,0x4000400,0x7a000204,
		0x100000,0x0,0x0,0x0,0x0,0x69041312,
		0x11000003,0x4200,0xffe00000,0x4204,0x7e,0x7a000004,
		0x100202,0x0,0x0,0x0,0x0,0x7a000004,
		0x100020,0x0,0x0,0x0,0x0,0x7a000004,
		0x104000,0xffddb000,0x7e,0x1,0x0,0x5000000,
	};
	memset(input,0,131072);
	memcpy(input,setup,sizeof(setup));
	alignas(4096) static uint64_t signal[512];
	memset(signal,0,sizeof(signal));
	Binding init[]={{21,131072,0x7effdbb000,false,input},wa,auxiliary,
		{22,4096,0x7effddb000,true,signal}};
	const Ticket second{color,2,72};
	RcsIrisContext setupImage;
	assert(tri.snapshot({color,2,1,1,0,360,4,init,1},mem));
	assert(setupImage.stage(profile,ring,ctx,pages,tri,second));
	RcsIrisStep next{};
	assert(!setupImage.controlStep(tri,second,{},{},next));
	step.seed^=16;
	assert(!setupImage.controlStep(tri,second,step,{},next));
	step.seed^=16;
	assert(setupImage.controlStep(tri,second,step,{},next));
	assert(tri.bind(second) && !setupImage.fineVisible(tri,second));
	auto* write=const_cast<void*>(tri.image()->objects[3].storage);
	*static_cast<uint8_t*>(write)=1;
	assert(setupImage.fineVisible(tri,second) && tri.restore(second));
	assert(signal[0]==1 && tri.releaseGeneration(second));
}

template<class Obj,class Row,size_t N>
static __attribute__((noinline)) void testDraws(const Obj (&objects)[N], const Row* rows,
	unsigned batchBytes,unsigned uniform,bool blend)
{
	constexpr bool depth=N==13;
	constexpr unsigned pack=N-4,aux=N-2,fine=N-1;
	alignas(4096) static uint8_t input[8<<20],ro[8<<20];
	static NativeRcsIrisVm tri;
	auto mem=pool;
	mem.inputs={reinterpret_cast<uint64_t*>(ro),{root+0x200000,sizeof(ro)}};
	mem.outputs.device.start=root+0xc00000;
	for (unsigned color:{1u,blend?3u:17u}) {
		memset(input,0,sizeof(input));
		Binding list[N]{};
		unsigned cursor=0;
		for (unsigned i=0;i<N;++i) {
			const auto& b=objects[i];
			assert(b.size<=sizeof(input)-cursor);
			list[i]={i+1,b.size,b.va,b.write,input+cursor};
			for (unsigned j=0;j<b.count;++j) {
				const auto& line=rows[b.first+j];
				assert(line.offset<=b.size-64);
				memcpy(input+cursor+line.offset,line.words,64);
			}
			cursor+=b.size;
		}
		identifier(const_cast<void*>(list[1].storage));
		*static_cast<uint8_t*>(const_cast<void*>(list[uniform].storage))=color;
		const Ticket ticket{color,1,71};
		Job job{color,1,1,1,0,batchBytes,N,list,0};
		RcsIrisContext image;
		assert(tri.snapshot(job,mem));
		assert(image.stage(profile,ring,ctx,pages,tri,ticket));
		const auto at=[](unsigned i) {
			return static_cast<uint8_t*>(const_cast<void*>(tri.image()->objects[i].storage));
		};
		RcsIrisStep step{};
		assert(image.controlStep(tri,ticket,{},{},step) && step.seed==color);
		for (unsigned i=0;i<N;++i) {
			const unsigned last=list[i].bytes-1;
			for (unsigned pos:{0u,last}) {
				if (i==1 && pos) continue;
				at(i)[pos]^=1;
				assert(!image.intact(tri,ticket));
				at(i)[pos]^=1;
			}
		}
		if (depth) {
			assert(step.state.depth==color && !step.state.blend && !step.state.triangle);
			// Depth format/geometry, base and state, post-sync address,
			// indirect table and VS changed after the first validation.
			for (unsigned pos:{1168u+7,1176u,1184u,2776u,2828u+6,2836u,2924u+8}) {
				at(0)[pos]^=1;
				assert(!image.intact(tri,ticket));
				at(0)[pos]^=1;
			}
			at(4)[256+32]^=1;
			assert(!image.intact(tri,ticket));
			at(4)[256+32]^=1;
			at(8)[8]^=1;
			assert(!image.intact(tri,ticket));
			at(8)[8]^=1;
		}
		assert(image.intact(tri,ticket) && tri.bind(ticket));
		at(fine)[0]=1;
		assert(!image.fineVisible(tri,ticket));
		at(depth?6:blend?5:7)[0]=255;
		assert(!image.fineVisible(tri,ticket));
		if (depth) {
			// Model two interpolated planes. Walk Y0 in physical order
			// independently of the validator's logical (x,y) walk.
			for (unsigned word=0;word<16384;++word) {
				const unsigned view=word/1024;
				const unsigned x=(word%4)+4*((word/128)%8),y=(word/4)%32;
				const unsigned id=color+view;
				const double plane=0.5+(x+0.5-(2+(7*id)%29))/128.0;
				const bool red=plane<0.5;
				const double z=red?plane:0.5;
				const uint32_t d24=uint32_t(z*16777215.0+0.5)|0xa5000000u;
				auto* tile=at(6)+4*word;
				memcpy(tile+65536,&d24,4);
				tile[0]=red?255:0; tile[1]=id; tile[2]=red?0:255; tile[3]=255;
				const unsigned gx=32*(view%4)+x,gy=32*(view/4)+y;
				memcpy(at(pack)+4*(128*gy+gx),tile,4);
			}
			assert(image.fineVisible(tri,ticket));
			for (unsigned pos:{0u,65535u,65536u,131070u,131072u,262143u}) {
				at(6)[pos]^=16;
				assert(!image.fineVisible(tri,ticket));
				at(6)[pos]^=16;
			}
			at(pack)[1]^=16;
			at(6)[1]^=16;
			assert(!image.fineVisible(tri,ticket));
			at(pack)[1]^=16;
			at(6)[1]^=16;
		} else if (blend) {
			for (unsigned y=0;y<128;++y) for (unsigned x=0;x<128;++x) {
				unsigned u=x/4,w=y/4;
				for (unsigned i=0;i<color;++i) {
					const auto next=31-u;
					u=w;
					w=next;
				}
				const auto a=((u+w+1)%4)*85;
				const unsigned top[]={255-4*u,255-5*w,191};
				const unsigned bottom[]={3*(x/2),2*(y/2),64};
				auto* pixel=at(pack)+4*(128*y+x);
				for (unsigned c=0;c<3;++c)
					pixel[c]=(top[c]*a+bottom[c]*(255-a)+127)/255;
				pixel[3]=255;
			}
		} else {
			constexpr int v[][2]={{113,16},{113,112},{17,112}};
			for (int y=0;y<32;++y) for (int x=0;x<32;++x) {
				bool hit=true;
				for (unsigned edge=0;edge<3;++edge) {
					const auto& a=v[edge];
					const auto& z=v[(edge+1)%3];
					hit &= (z[0]-a[0])*(4*y+2-a[1])>(z[1]-a[1])*(4*x+2-a[0]);
				}
				auto* pixel=at(pack)+4*(32*y+x);
				pixel[0]=hit?255:0;
				pixel[1]=hit?color:0;
				pixel[2]=hit?0:255;
				pixel[3]=255;
			}
		}
		assert(image.fineVisible(tri,ticket));
		for (unsigned i:{0u,4u*(21*32+21)+1,list[pack].bytes-1}) {
			at(pack)[i]^=16;
			assert(!image.fineVisible(tri,ticket));
			at(pack)[i]^=16;
		}
		assert(!*static_cast<const uint8_t*>(list[fine].storage));
		assert(tri.restore(ticket) && *static_cast<const uint8_t*>(list[fine].storage)==1);
		if (depth || blend) assert(static_cast<const uint8_t*>(list[pack].storage)[65535]==255);
		else assert(static_cast<const uint8_t*>(list[pack].storage)[4*(21*32+21)+1]==color);
		finishDraw(tri,mem,step,color,input,list[1],list[aux]);
	}
}
static void testTriangles()
{
	namespace tr=triangle_ref;
	namespace br=blend_ref;
	namespace dr=depth_ref;
	testDraws(tr::objects,tr::lines,tr::bytes,tr::uniformBo,false);
	testDraws(br::objects,br::lines,br::bytes,br::uniformBo,true);
	testDraws(dr::objects,dr::lines,dr::bytes,dr::uniformBo,false);
	puts("PASS Iris D24 3984+360 bytes, 13+4 BOs, Y0 color, depth and PBO 2x16384, mutations refused, RAM only GPU=NOT_RUN");
	puts("PASS Iris 2192+360-byte layers and setup, 14+4 BOs, independent 2x16384 pixel oracle, stale and mutated output refused, RAM only GPU=NOT_RUN");
	puts("PASS Iris 3032+360-byte triangle and setup, 14+4 BOs, independent 2x1024 pixel oracle, stale and mutated output refused, RAM only GPU=NOT_RUN");
}
}
