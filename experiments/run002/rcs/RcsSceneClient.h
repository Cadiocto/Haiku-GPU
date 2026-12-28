// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_RCS_SCENE_CLIENT_H
#define RENKU_RUN002_RCS_SCENE_CLIENT_H
#include "IrisReceipts.h"
#include "RcsDrawGenerated.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace n150_gl {
namespace scene_wire {
// Native x86_64 Haiku libdrm 9f0c5d5f. Keep the desktop client free of
// both kernel headers and any Linux device library. The ABI test checks
// each layout and operation against that pinned i915 UAPI.
enum : uint32_t {
	GetI915=0xc0106446,Create=0xc010645b,Read=0x4020645c,Write=0x4020645d,
	ContextCreate=0xc008646d,ContextDestroy=0x4008646e,SetParam=0xc0186475,
	GetParam=0xc0186474,Exec=0x40406469,SyncCreate=0xc00864bf,SyncDestroy=0xc00864c0,
	Wait=0xc02864c3,Close=0x40086409,Query=0x803064f9
};
struct Get { int32_t key; uint32_t pad; uint64_t value; };
struct Gem { uint64_t size; uint32_t handle,pad; };
struct Transfer { uint32_t handle,pad; uint64_t offset,size,data; };
struct Pair { uint32_t id,flags; };
struct Param { uint32_t id,size; uint64_t param,value; };
struct Object { uint32_t handle,relocs; uint64_t ptr,alignment,va,flags,reserved[2]; };
struct ExecBuffer {
	uint64_t buffers;
	uint32_t count,start,bytes,dr1,dr4,fences;
	uint64_t fencePtr,flags,context,reserved;
};
struct SyncWait { uint64_t ids; int64_t until; uint32_t count,flags,first,pad; uint64_t hint; };
static_assert(sizeof(Object)==56 && sizeof(ExecBuffer)==64 && sizeof(SyncWait)==40);

constexpr uint32_t poison=0x19537bad,color=0xffff4000;
inline void page(unsigned n,uint32_t (&words)[1024])
{
	using namespace NativeGpu::RcsDrawData;
	static_assert(sizeof(Batch)==323*4 && sizeof(Dynamic)<=4096
		&& sizeof(Surface)<=4096 && sizeof(Vs)<=4096 && sizeof(Fs)<=4096);
	for (auto& word:words) word=n==6 ? poison:0u;
	constexpr uint32_t vertices[]{
		0xbf400000,0xbf400000,0x3f000000,0x3f800000,
		0x3f400000,0xbf400000,0x3f000000,0x3f800000,
		0x3f400000,0x3f400000,0x3f000000,0x3f800000};
	switch (n) {
		case 0: memcpy(words,Batch,sizeof(Batch)); break;
		case 1: memcpy(words,Dynamic,sizeof(Dynamic)); break;
		case 2: memcpy(words,Surface,sizeof(Surface)); break;
		case 3: memcpy(words,vertices,sizeof(vertices)); break;
		case 4: memcpy(words,Vs,sizeof(Vs)); break;
		case 5: memcpy(words,Fs,sizeof(Fs)); break;
	}
}

inline bool check(const uint32_t (&pixels)[1024])
{
	const auto edge=pixels[132];
	if (edge!=color && edge!=poison) return false;
	for (unsigned i=0;i<1024;++i) {
		const auto x=i%32,y=i/32;
		uint32_t want=poison;
		if (x>=4 && x<28 && y>=4 && y<28) {
			if (x>y) want=color;
			if (x==y) want=edge;
		}
		if (pixels[i]!=want) return false;
	}
	return true;
}
template<class Call> bool run(int fd,uint64_t serial,RcsReceipt& out,Call call)
{
	out={};
	if (fd<0 || !serial || serial>UINT32_MAX) return false;
	const auto io=[&](uint32_t op,auto& req) { return call(fd,op,&req,sizeof(req))==0; };
	RcsReceipt receipt{};
	if (!io(Query,receipt) || !receipt.valid() || receipt.openGeneration!=serial
		|| receipt.submitted || receipt.completed) return false;
	// Never submit this boot-only batch to a general Mesa device.
	int32_t isolation=-1;
	Get feature{50,0,uintptr_t(&isolation)};
	if (!io(GetI915,feature) || isolation!=0) return false;
	Pair context{},sync{};
	Object objects[8]{};
	uint32_t words[1024]{};
	const auto draw=[&]() {
		Param global{0,0,9,0};
		if (!io(GetParam,global) || global.value!=1 || !io(ContextCreate,context)
			|| !context.id || context.flags) return false;
		Param vm{context.id,0,9,global.value};
		if (!io(SetParam,vm) || !io(SyncCreate,sync) || !sync.id || sync.flags) return false;
		for (unsigned i=0;i<8;++i) {
			Gem g{4096,0,0};
			if (!io(Create,g) || !g.handle) return false;
			objects[i]={g.handle,0,0,0,0x400000u+i*4096u,i<6 ? 0x58u:0x5cu,{}};
			if (g.size!=4096 || g.pad) return false;
			page(i,words);
			Transfer t{g.handle,0,0,4096,uintptr_t(words)};
			if (!io(Write,t)) return false;
		}
		Pair fence{sync.id,2};
		ExecBuffer exec{uintptr_t(objects),8,0,1296,0,0,1,uintptr_t(&fence),0xc1801u,context.id,0};
		if (!io(Exec,exec)) return false;
		// The restricted owner synchronously retires, detaches and
		// restores before Exec returns. A nonblocking wait must succeed.
		SyncWait wait{uintptr_t(&sync.id),0,1,1,0,0,0};
		if (!io(Wait,wait) || wait.first || !io(Query,receipt) || !receipt.valid()
			|| receipt.openGeneration!=serial || receipt.submitted!=1 || receipt.completed!=1)
			return false;
		Transfer t{objects[6].handle,0,0,4096,uintptr_t(words)};
		if (!io(Read,t) || !check(words)) return false;
		// A user-controlled marker cannot serve as execution evidence.
		// The two hardware post-sync stores use private kernel memory.
		t.handle=objects[7].handle;
		if (!io(Read,t)) return false;
		for (auto word:words) if (word) return false;
		RcsReceipt again{};
		return io(Query,again) && memcmp(&again,&receipt,sizeof(again))==0;
	};
	bool ok=draw();
	for (auto& obj:objects) if (obj.handle) {
		Pair close{obj.handle,0};
		if (!io(Close,close)) ok=false;
	}
	if (sync.id && !io(SyncDestroy,sync)) ok=false;
	if (context.id && !io(ContextDestroy,context)) ok=false;
	if (ok) out=receipt;
	return ok;
}
}
inline bool runRcsScene(int fd,uint64_t serial,RcsReceipt& out)
{
	return scene_wire::run(fd,serial,out,[](int f,uint32_t op,void* req,size_t size) {
		return ioctl(f,op,req,size);
	});
}
}
#endif
