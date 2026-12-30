// SPDX-License-Identifier: MIT
// RAM-only fixture. Feed the Mesa capture to the real parser and simulate
// device writes into private copies, never the application's storage.
#include "rcs/RcsTriangleData.h"
namespace {
static __attribute__((noinline)) void testTriangles()
{
	namespace tr=triangle_ref;
	alignas(4096) static uint8_t input[8<<20],ro[8<<20];
	static NativeRcsIrisVm tri;
	auto mem=pool;
	mem.inputs={reinterpret_cast<uint64_t*>(ro),{root+0x200000,sizeof(ro)}};
	mem.outputs.device.start=root+0xc00000;
	for (unsigned color:{1u,17u}) {
		memset(input,0,sizeof(input));
		Binding list[tr::count]{};
		unsigned cursor=0;
		for (unsigned i=0;i<tr::count;++i) {
			const auto& b=tr::objects[i];
			assert(b.size<=sizeof(input)-cursor);
			list[i]={i+1,b.size,b.va,b.write,input+cursor};
			for (unsigned j=0;j<b.count;++j) {
				const auto& line=tr::lines[b.first+j];
				assert(line.offset<=b.size-64);
				memcpy(input+cursor+line.offset,line.words,64);
			}
			cursor+=b.size;
		}
		identifier(const_cast<void*>(list[1].storage));
		*static_cast<uint8_t*>(const_cast<void*>(list[3].storage))=color;
		const Ticket ticket{color,1,71};
		Job job{color,1,1,1,0,tr::bytes,tr::count,list,0};
		RcsIrisContext image;
		assert(tri.snapshot(job,mem));
		assert(image.stage(profile,ring,ctx,pages,tri,ticket));
		const auto at=[](unsigned i) {
			return static_cast<uint8_t*>(const_cast<void*>(tri.image()->objects[i].storage));
		};
		RcsIrisStep step{};
		assert(image.controlStep(tri,ticket,{},{},step) && step.seed==color);
		for (unsigned i=0;i<tr::count;++i) {
			const unsigned last=list[i].bytes-1;
			for (unsigned pos:{0u,last}) {
				if (i==1 && pos) continue;
				at(i)[pos]^=1;
				assert(!image.intact(tri,ticket));
				at(i)[pos]^=1;
			}
		}
		assert(image.intact(tri,ticket) && tri.bind(ticket));
		at(13)[0]=1;
		assert(!image.fineVisible(tri,ticket));
		at(7)[0]=255;
		assert(!image.fineVisible(tri,ticket));
		constexpr int v[][2]={{113,16},{113,112},{17,112}};
		for (int y=0;y<32;++y) for (int x=0;x<32;++x) {
			bool hit=true;
			for (unsigned edge=0;edge<3;++edge) {
				const auto& a=v[edge];
				const auto& z=v[(edge+1)%3];
				hit &= (z[0]-a[0])*(4*y+2-a[1])>(z[1]-a[1])*(4*x+2-a[0]);
			}
			auto* pixel=at(10)+4*(32*y+x);
			pixel[0]=hit?255:0;
			pixel[1]=hit?color:0;
			pixel[2]=hit?0:255;
			pixel[3]=255;
		}
		assert(image.fineVisible(tri,ticket));
		for (unsigned i:{0u,4u*(21*32+21)+1,4095u}) {
			at(10)[i]^=16;
			assert(!image.fineVisible(tri,ticket));
			at(10)[i]^=16;
		}
		assert(!*static_cast<const uint8_t*>(list[13].storage));
		assert(tri.restore(ticket) && *static_cast<const uint8_t*>(list[13].storage)==1);
		assert(static_cast<const uint8_t*>(list[10].storage)[4*(21*32+21)+1]==color);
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
		Binding init[]={{21,131072,0x7effdbb000,false,input},list[1],list[12],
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
		at(3)[0]=1;
		assert(setupImage.fineVisible(tri,second) && tri.restore(second));
		assert(signal[0]==1 && tri.releaseGeneration(second));
	}
	puts("PASS Iris 3032+360-byte triangle and setup, 14+4 BOs, independent 2x1024 pixel oracle, stale and mutated output refused, RAM only GPU=NOT_RUN");
}
}
