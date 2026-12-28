// SPDX-License-Identifier: MIT
// No device. Feed BCS + RCS and display maps into the real VCS preseal
// builder, then build *one* real detached VT-d image for the merged plan.
#include "NativeVcsDesktop.h"
#include "N150AvcIdrProbe.h"
#include "NativeVtdImage.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace n150_copy;
using namespace n150_media;
namespace {
using L=AvcLayout;
struct Area { uint8_t* cpu; size_t bytes; };
Area areas[L::Count+1]{};
enum Fault { Good, MissingArea, Prior, Boot, Forbidden, Zero, Short, Fragment,
	Alias, Overlap, Late, WrongPin, Disallow, RefuseDelete };
Fault fault;
unsigned n=0,failAt=0,del=0,rounds=0;
constexpr uint64_t epoch=UINT64_C(0x100000077);
constexpr DmaRange boot{kVaLimit-(2u<<20),2u<<20};
constexpr DmaRange reserved[]={{0x100000,4096},{0x200000,4096}};
bool active=false,dropped=false,evicted=false;
VtdPredecessor prior{};
VtdMapPlan maps{},start{};
NativeVcsBacking storage;
bool preparing(void*,uint64_t e) { return e==epoch && !active && !dropped && (fault!=Late || n<8); }
bool online(void*,uint64_t e) { return e==epoch && active && !dropped; }
bool ready(void*,uint64_t e) { return e==epoch && !active && dropped; }
bool retired(void*,uint64_t e) { return e==epoch && evicted; }
unsigned references=0;
status_t query(uint32_t* state,int32_t* status)
{
	*state=N150_RENDER_BACKEND_READY;
	*status=B_OK;
	return B_OK;
}
void integration(NativeVcsBacking& b)
{
	NativeVcsDesktop desktop;
	assert(gN150VideoEngine.info.ops(B_MODULE_INIT)==B_OK);
	VcsQueueLease lease{&storage,epoch,online,retired,
		[](void* p,uint64_t e,const VideoTag&,uint64_t serial,uint64_t root,
			uint32_t batchVa,uint32_t bytes)->status_t {
			assert(p==&storage && e==epoch && evicted && active);
			const auto* words=reinterpret_cast<uint32_t*>(areas[L::Batch].cpu);
			assert(batchVa && root && bytes==(AvcBatch::slices+18+6)*4);
			assert(serial==(uint64_t(words[bytes/4-2])<<32|words[bytes/4-3]));
			evicted=false;
			return B_OK;
		},
		[](void*,uint64_t e,const VideoTag& tag,uint64_t serial,uint64_t ns,
			VcsRetirement& r)->status_t {
			assert(e==epoch && active && !evicted && ns==250000000);
			memcpy(areas[L::Stamp].cpu,&serial,sizeof(serial));
			r={tag,serial,0,true,true,true};
			return B_OK;
		},
		[](void*,uint64_t e)->status_t {
			assert(e==epoch && active);
			evicted=true;
			return B_OK;
		}};
	evicted=false;
	assert(desktop.attach(b,lease)==B_NOT_ALLOWED && !references);
	evicted=true;
	assert(desktop.attach(b,lease)==B_OK && references==1);
	MediaSession* session=nullptr;
	AvcIdrProbe probe;
	const auto result=probe.run([&](renku_vld_control& q) {
		const auto rc=MediaSession::control(session,&gN150RenderService,7,&q,sizeof(q));
		if (q.in.op==RENKU_VLD_SUBMIT)
			assert(!b.releasable() && desktop.detach()==B_BUSY);
		return rc==B_OK;
	});
	// Completion and zero MFX status on a queue model cannot satisfy
	// physical acceptance. A blank image must fail every sample.
	assert(result==AvcIdrProbe::Pixels && probe.errorsY==6912 && probe.errorsUv==3456);
	assert(b.releasable() && references==2 && evicted);
	assert(MediaSession::release(session)==B_OK && !session && references==1);
	assert(desktop.detach()==B_OK && !references && desktop.detach()==B_OK);
	assert(gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
	puts("PASS VCS queue fixture blank=REJECTED Y_errors=6912 UV_errors=3456 VCS=NOT_RUN");
}
void trial(VtdAw aw,Fault test,unsigned failed=0)
{
	++rounds;
	fault=test;
	failAt=failed;
	active=dropped=evicted=false;
	n=0;
	for (auto& a:areas) assert(!a.cpu);
	prior.count=1;
	prior.pages[0].physical=0x500000;
	maps.count=0;
	assert(preserveIdentity(maps,{0x100000,4096}));
	assert(appendVtdPrivate(maps,boot.start,0x600000));
	assert(appendVtdPrivate(maps,boot.start+4096,0x601000,VtdAccess::Read));
	// Preexisting BCS frame allocation and 34 RCS pages.
	maps.maps[maps.count++]={kVaLimit-(18u<<20),0x800000,VtdAccess::ReadWrite,2250};
	auto m=maps.maps[3];
	maps.maps[3]=maps.maps[2];
	maps.maps[2]=maps.maps[1];
	maps.maps[1]=m;
	for (unsigned i=0;i<34;++i)
		assert(appendVtdPrivate(maps,boot.start+(i+2)*4096,0x1800000+i*4096));
	start=maps;
	AddressRestrictions a{reserved,2,kVaLimit};
	NativeVcsBacking::Domain d{&storage,epoch,0x400000,aw,{a,a},&prior,boot,preparing,online,ready};
	if (fault==Disallow) d.preparing=nullptr;
	auto* s=new NativeVcsBacking;
	AvcMemory image{};
	L l{};
	assert(l.configure(144,48));
	assert(s->borrow(epoch,l,image)!=B_OK);
	const auto rc=s->extend(d,maps,2);
	if (fault!=Good && fault!=WrongPin && fault!=RefuseDelete) {
		assert(rc!=B_OK && !memcmp(&maps,&start,sizeof(maps)));
	} else {
		assert(rc==B_OK && maps.count==start.count+L::Count && n==L::Count);
		assert(s->extend(d,maps,2)==B_BUSY);
		assert(s->borrow(epoch,l,image)!=B_OK && s->discard()==B_BUSY);
		NativeVtdImage vtd;
		assert(vtd.prepare(maps.maps,maps.count,39,2,d.root,&prior,aw,reserved,2)==B_OK);
		active=true;
		if (test==Good && aw==VtdAw::Three) integration(*s);
		evicted=false;
		assert(s->borrow(epoch+1,l,image)!=B_OK);
		if (test==WrongPin) assert(s->borrow(epoch,l,image)==B_BAD_DATA);
		else {
			assert(s->borrow(epoch,l,image)==B_OK && image.valid(l));
			assert(s->held(epoch,&image) && !s->held(epoch+1,&image));
			auto duplicate=image;
			duplicate.object[L::Output].writable=false;
			assert(!s->held(epoch,&duplicate) && !s->releasable());
			assert(s->borrow(epoch,l,duplicate)==B_BUSY && s->discard()==B_BUSY);
			assert(image.initialize(l));
			assert(s->giveBack(epoch,retired)==B_BUSY && !s->releasable());
			evicted=true;
			assert(s->giveBack(epoch,retired)==B_OK && s->releasable());
			assert(!s->held(epoch,&image));
			assert(l.configure(AvcMfx::maxWidth,AvcMfx::maxHeight));
			assert(s->borrow(epoch,l,image)==B_OK && image.valid(l) && image.initialize(l));
			active=false;
			assert(!s->held(epoch,&image));
			assert(s->giveBack(epoch,retired)==B_OK);
		}
		active=false;
		assert(vtd.discard()==B_OK && s->discard()==B_BUSY);
	}
	dropped=true;
	if (fault==RefuseDelete) {
		del=5;
		assert(s->discard()==B_BUSY && areas[4].cpu);
	}
	assert(s->discard()==B_OK && s->discard()==B_OK);
	delete s;
	for (auto& area:areas) assert(!area.cpu);
}
}
n150_render_service_info gN150RenderService{{RENKU_N150_RENDER_SERVICE,0,nullptr},nullptr,query};
status_t user_memcpy(void* p,const void* q,size_t n)
{
	memcpy(p,q,n);
	return B_OK;
}
status_t get_module(const char* name,module_info** out)
{
	assert(!strcmp(name,RENKU_N150_VCS_IDR));
	*out=&gN150VideoEngine.info;
	++references;
	return B_OK;
}
status_t put_module(const char* name)
{
	assert(references && !strcmp(name,RENKU_N150_VCS_IDR));
	--references;
	return B_OK;
}
area_id create_area(const char*,void** cpu,unsigned how,size_t bytes,unsigned lock,unsigned flags)
{
	assert(how==B_ANY_KERNEL_ADDRESS && lock==B_FULL_LOCK && bytes && !(bytes&4095));
	assert(flags==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA) && n<L::Count+1);
	if (++n==failAt) return B_NO_MEMORY;
	auto* base=static_cast<uint8_t*>(std::aligned_alloc(4096,bytes));
	assert(base);
	areas[n-1]={base,bytes};
	*cpu=base;
	return n;
}
status_t delete_area(area_id id)
{
	assert(id>0 && unsigned(id)<=n && areas[id-1].cpu);
	if (unsigned(id)==del) { del=0; return B_BUSY; }
	free(areas[id-1].cpu);
	areas[id-1]={};
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t bytes,physical_entry* out,int32_t count)
{
	assert(bytes==4096 && count==1);
	for (unsigned i=0;i<n;++i) {
		const auto& a=areas[i];
		const auto offset=uintptr_t(ptr)-uintptr_t(a.cpu);
		if (!a.cpu || offset>=a.bytes) continue;
		uint64_t pa=0x20000000+i*0x2000000+offset;
		*out={pa,4096};
		if (i!=L::Output) return B_OK;
		switch (fault) {
			case Prior: out->address=prior.pages[0].physical; break;
			case Boot: out->address=boot.start; break;
			case Forbidden: out->address=reserved[1].start; break;
			case Zero: out->address=0; break;
			case Short: --out->size; break;
			case Fragment: out->address+=offset; break;
			case Alias: out->address=0x20000000; break;
			case Overlap: out->address=0x800000; break;
			case WrongPin: if (active) out->address+=4096; break;
			default: break;
		}
		return B_OK;
	}
	return B_BAD_DATA;
}
int main()
{
	const VtdAw walks[]={VtdAw::Three,VtdAw::Four};
	const Fault failures[]={Good,Prior,Boot,Forbidden,Zero,Short,Fragment,Alias,Overlap,Late,
		WrongPin,Disallow,RefuseDelete};
	for (auto aw:walks) {
		for (auto fault:failures) trial(aw,fault);
		for (unsigned n=1;n<=L::Count;++n) trial(aw,MissingArea,n);
	}
	printf("PASS private VCS backing scenarios=%u walks=3,4 union=BCS+RCS+VCS activations=0 VCS=NOT_RUN\n",rounds);
}
