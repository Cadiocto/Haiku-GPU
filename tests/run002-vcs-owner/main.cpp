// SPDX-License-Identifier: MIT
// No device. Feed BCS + RCS and display maps into the real VCS preseal
// builder, then build *one* real detached VT-d image for the merged plan.
#include "NativeVcsPark.h"
#include "NativeVcsPicture.h"
#include "NativeVcsPrediction.h"
#include "RenderMediaSession.h"
#include "N150AvcIdrProbe.h"
#include "NativeVtdImage.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <initializer_list>
#include "N150VcsGateCore.h"
#include "N150RcsGateCore.h"

#ifdef N150_VCS_PEER_TEST
static void runVcsPeer(bool);
static void runVcsChain(unsigned);
#endif
using namespace n150_copy;
using namespace n150_media;
namespace {
using L=AvcLayout;
struct Area { uint8_t* cpu; size_t bytes; };
Area areas[L::Count+2]{};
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
size_t bootBytes=0;
status_t query(uint32_t* state,int32_t* status)
{
	*state=N150_RENDER_BACKEND_READY;
	*status=B_OK;
	return B_OK;
}
#include "queue.inc"
void (*fillVideo)()=nullptr;
#include "platform.inc"
#include "park.inc"
unsigned closeCase;
#include "picture.inc"
#include "pool.inc"
#include "sequence.inc"
void checkClose(NativeVcsBacking& b)
{
	// Fresh process and immutable module epoch for every no-LOAD trial.
	// An uncertain stop must never result in a release certificate.
	assert(gN150VideoEngine.info.ops(B_MODULE_INIT)==B_OK);
	NativeVcsPark park;
	bootBytes=sizeof(n150_vcs_grant);
	model={};
	auto ctl=cold();
	ctl.enter=[](void*,uint64_t e){
		assert(e==epoch && !model.pinned);
		if (closeCase==7 && model.enters==1 && !model.blocked) {
			model.blocked=true;
			return false;
		}
		model.pinned=true;
		++model.enters;
		return true;
	};
	ctl.leave=[](void*,uint64_t e){
		assert(e==epoch && model.pinned);
		model.pinned=false;
		return ++model.leaves!=2 || closeCase!=6;
	};
	VcsParkReturn proof{};
	if (closeCase==8) {
		regs[0x234/4]=0x8001;
		assert(park.start(b,ctl)==B_NOT_ALLOWED && park.stop()==B_OK && !references);
	} else {
		assert(park.start(b,ctl)==B_OK && references==1 && !park.receipt(proof));
		if (closeCase==2) regs[0x9c/4]^=0x100;
		if (closeCase==3) regs[0x510/4+15]=1;
		if (closeCase==4) regs[0x3c/4]=1;
		if (closeCase==5) dropped=true;
		const auto rc=park.stop();
		assert(rc==(closeCase==1 ? B_OK:B_BUSY));
		dropped=false;
		assert(!references && model.enters==model.leaves);
		assert(!regs[0x550/4] && !regs[0x80/4]);
		if (closeCase==1) {
			// Cold registers and no LOAD do not authorize a second
			// attachment to an already consumed module generation.
			NativeVcsPark next;
			const auto enters=model.enters;
			assert(next.start(b,ctl)==B_NOT_ALLOWED && next.stop()==B_OK);
			assert(model.enters==enters+1 && model.leaves==model.enters);
			assert(!references && b.releasable() && !next.receipt(proof));
			assert(!gN150VideoEngine.generation(&gN150RenderService)
				&& !regs[0x550/4] && !regs[0x80/4]);
		}
		// Revocation, lost pin and observed drift must stay latched.
		// A refused pin with an intact epoch can be acquired on retry.
		cold();
		assert(park.stop()==(closeCase==1 || closeCase==7 ? B_OK:B_BUSY));
	}
	assert(!park.receipt(proof) && !proof.epoch && !model.pinned);
	assert(gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
}
void integration(NativeVcsBacking& b)
{
	if (closeCase>=picture::Good) { picture::test(b); return; }
	if (closeCase) { checkClose(b); return; }
	NativeVcsPark desktop;
	VcsParkReturn receipt{epoch,0x2200000,176,1};
	assert(!desktop.receipt(receipt) && !receipt.epoch);
	assert(gN150VideoEngine.info.ops(B_MODULE_INIT)==B_OK);
	model={};
	initGate();
	auto ctl=cold();
	auto bad=ctl;
	bad.domain=&model;
	assert(desktop.start(b,bad)==B_NOT_ALLOWED);
	bad=ctl;
	bad.leave=nullptr;
	assert(desktop.start(b,bad)==B_NOT_ALLOWED);
	NativeVcsPark missing,shortItem,stale;
	assert(missing.start(b,ctl)==B_NOT_SUPPORTED && !references && missing.stop()==B_OK);
	bootBytes=sizeof(n150_vcs_grant)-1;
	assert(shortItem.start(b,ctl)==B_NOT_SUPPORTED && !references && shortItem.stop()==B_OK);
	bootBytes=sizeof(n150_vcs_grant);
	regs[0x80/4]=0x12345000;
	assert(stale.start(b,ctl)==B_NOT_ALLOWED && regs[0x80/4]==0x12345000 && stale.stop()==B_OK);
	assert(model.leaves==1 && model.enters==1 && !gates::vcs::grant.ticket.serial);
	model={};
	ctl=cold();
	assert(desktop.start(b,ctl)==B_OK && references==1);
	assert(!desktop.receipt(receipt) && desktop.start(b,ctl)==B_BUSY);
	// A cold GGTT lease is still single-shot. A pool request must be
	// rejected before borrowing, so the real probe can still run.
	const AvcIdrQueue::Binding pool{7ull<<32,(7ull<<32)|1,0,144,48,2,{1,2}};
	assert(gN150VideoEngine.bind(epoch,pool)==B_NOT_SUPPORTED && b.releasable());
	// A delegated client must pass both the display lease and the actual
	// VCS generation. In particular it cannot use app_server's query path.
	MediaSession* session=nullptr;
	auto limits=[](MediaSession*& file,uint32_t serial,uint64_t lease) {
		renku_vld_control q{};
		q.in.abi=RENKU_VLD_ABI;
		q.in.size=sizeof(q);
		q.in.op=RENKU_VLD_LIMITS;
		auto rc=MediaSession::control(file,&gN150RenderService,serial,&q,sizeof(q),lease);
		if (rc==B_OK) assert(q.out.profiles==RENKU_AVC_HIGH_IDR && q.out.owner==(9ull<<32));
		else assert(!q.out.profiles && !q.out.owner);
		return rc;
	};
	auto allow=[](uint32_t serial,bool video)->uint64_t { return video && serial==9 ? epoch:0; };
	gN150RenderService.clientAccess=allow;
	assert(limits(session,9,epoch+1)==B_NOT_ALLOWED && session);
	assert(MediaSession::release(session)==B_OK && !session && references==1);
	assert(limits(session,9,epoch)==B_OK && references==2);
	assert(limits(session,9,0)==B_NOT_ALLOWED && limits(session,8,epoch)==B_NOT_ALLOWED);
	gN150RenderService.clientAccess=nullptr;
	assert(limits(session,9,epoch)==B_NOT_ALLOWED);
	gN150RenderService.clientAccess=allow;
	assert(limits(session,9,epoch)==B_FILE_ERROR);
	assert(MediaSession::release(session)==B_OK && !session && references==1);
	gN150RenderService.clientAccess=nullptr;
	puts("PASS delegated VA requires current VCS epoch, role and serial, no stale restart");
	AvcIdrProbe probe;
	const auto result=probe.run([&](renku_vld_control& q) {
		const auto rc=MediaSession::control(session,&gN150RenderService,7,&q,sizeof(q));
		if (q.in.op==RENKU_VLD_SUBMIT)
			assert(!b.releasable() && desktop.stop()==B_BUSY && !b.stamped(epoch,1));
		if (q.in.op==RENKU_VLD_WAIT) {
			assert(rc==B_OK && q.out.result==RENKU_VLD_VISIBLE && b.stamped(epoch,1));
			assert(!b.stamped(epoch+1,1) && !b.stamped(epoch,0) && !b.stamped(epoch,2));
			AvcIdrQueue::Frame another{};
			AvcMfx commands{};
			assert(gN150VideoEngine.submit(epoch,another,commands,nullptr)==B_BUSY);
			assert(b.stamped(epoch,1));
		}
		return rc==B_OK;
	});
	// Completion and zero MFX status on a queue model cannot satisfy
	// physical acceptance. A blank image must fail every sample.
	assert(result==AvcIdrProbe::Pixels && probe.errorsY==6912 && probe.errorsUv==3456);
	assert(b.releasable() && references==2 && !model.attached && model.unbinds==1);
	assert(!b.stamped(epoch,1));
	assert(!gN150VideoEngine.generation(&gN150RenderService));
	assert(MediaSession::release(session)==B_OK && !session && references==1);
	assert(!desktop.receipt(receipt));
	assert(desktop.stop()==B_OK && !references && desktop.stop()==B_OK);
	assert(desktop.receipt(receipt) && receipt.valid(epoch) && !receipt.valid(epoch+1));
	assert(receipt.start==model.g.base && receipt.tail==176 && receipt.status==1);
	assert(desktop.start(b,ctl)==B_BUSY);
	assert(gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
	assert(model.enters==model.leaves && !regs[0x80/4] && !(regs[0x3a0/4]&0xffff));
	finishGate();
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
		assert(rc==B_OK && maps.count==start.count+L::Count+2 && n==L::Count+1);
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
			VcsGlobals globals{};
			const auto root=image.object[L::Tables].iova;
			assert(!s->globals(epoch,root,0,globals));
			assert(!s->globals(epoch,root+4096,0x2000000,globals));
			assert(!s->globals(epoch,root,0x21ff000,globals));
			assert(s->globals(epoch,root,0x2000000,globals));
			assert(!VcsContext::build(globals,root,0x201000,2047));
			assert(!VcsContext::build(globals,root,0x221000,1));
			assert(VcsContext::build(globals,root,0x201000,1));
			assert(s->held(epoch,&image) && !s->held(epoch+1,&image));
			auto duplicate=image;
			duplicate.object[L::Output].writable=false;
			assert(!s->held(epoch,&duplicate) && !s->releasable());
			assert(s->borrow(epoch,l,duplicate)==B_BUSY && s->discard()==B_BUSY);
			assert(image.initialize(l));
			if (test==Good && aw==VtdAw::Four) exerciseQueue(*s,image);
			evicted=false;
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
const void* get_boot_item(const char* item,size_t* bytes)
{
	assert(!strcmp(item,RENKU_VCS_GRANT_ITEM));
	*bytes=bootBytes;
	return bootBytes ? &gates::sVcsGrant:nullptr;
}
n150_render_service_info gN150RenderService{{RENKU_N150_RENDER_SERVICE,0,nullptr},nullptr,query,
	nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr};
#ifdef N150_DESKTOP_MEDIA_FILE
#include "../run002-media-file/transport.inc"
#endif
status_t user_memcpy(void* p,const void* q,size_t n)
{
#ifdef N150_DESKTOP_MEDIA_FILE
	assert(!transport::locked);
	if (p==transport::denyCopy) return B_BAD_DATA;
	if (q==transport::revokeOnCopy) transport::granted=false;
#endif
	assert(!closeCase);
	memcpy(p,q,n);
	return B_OK;
}
status_t get_module(const char* name,module_info** out)
{
#ifdef N150_DESKTOP_MEDIA_FILE
	if (!strcmp(name,RENKU_N150_RENDER_SERVICE)) {
		*out=&gN150RenderService.info;
		++transport::services;
		return B_OK;
	}
#endif
	assert(!strcmp(name,RENKU_N150_VCS_IDR));
	*out=&gN150VideoEngine.info;
	++references;
	return B_OK;
}
status_t put_module(const char* name)
{
#ifdef N150_DESKTOP_MEDIA_FILE
	if (!strcmp(name,RENKU_N150_RENDER_SERVICE)) {
		assert(transport::services);
		--transport::services;
		return B_OK;
	}
#endif
	assert(references && !strcmp(name,RENKU_N150_VCS_IDR));
	--references;
	return B_OK;
}
area_id create_area(const char*,void** cpu,unsigned how,size_t bytes,unsigned lock,unsigned flags)
{
	assert(how==B_ANY_KERNEL_ADDRESS && lock==B_FULL_LOCK && bytes && !(bytes&4095));
	assert(flags==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA) && n<L::Count+2);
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
	assert(bytes && !(bytes%4096) && bytes<=128*4096 && count==1);
	for (unsigned i=0;i<n;++i) {
		const auto& a=areas[i];
		const auto offset=uintptr_t(ptr)-uintptr_t(a.cpu);
		if (!a.cpu || offset>=a.bytes) continue;
		assert(bytes<=a.bytes-offset);
		const auto translate=[&](size_t off) {
			uint64_t pa=0x20000000+i*(pool::enabled ? 0x10000000ull:0x2000000ull)+off;
			if (pool::changed==a.cpu+off) pa+=4096;
			if (pool::split && i==L::Output) {
				if (off>=5*4096) pa+=8192;
				if (off>=161*4096) pa+=4096;
			}
			return pa;
		};
		const auto pa=translate(offset);
		++pool::queries;
		pool::leaves+=bytes/4096;
		// Match RenkuOS get_memory_map_etc + __get_memory_map_haiku
		// for one entry. A break inside a run fails even if the first
		// and last page are exactly where the owner expected them.
		for (size_t x=4096;x<bytes;x+=4096)
			if (translate(offset+x)!=pa+x) {
				*out={pa,x};
				++pool::breaks;
				return B_BAD_DATA;
			}
		*out={pa,bytes};
		if (bytes>4096 && pool::shortRun) out->size-=4096;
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
#ifdef N150_VCS_PEER_TEST
#include "peer.inc"
#endif
#if defined(N150_DESKTOP_MEDIA_FILE) && defined(N150_VCS_HCP_TEST)
#include "../run002-media-file/capture.inc"
int runVcsOwnerTests(int argc,char** argv)
#elif defined(N150_VCS_HCP_TEST)
#include "hcp.inc"
int runVcsOwnerTests(int argc,char** argv)
#elif defined(N150_VCS_IP_TEST)
#include "ip.inc"
int runVcsOwnerTests(int argc,char** argv)
#else
int main(int argc,char** argv)
#endif
{
	if (argc==3 && !strcmp(argv[1],"sequence")) {
		const auto n=std::atoi(argv[2]);
		assert(n>=0 && n<sequence::Count);
		sequence::test(n);
		return 0;
	}
	if (argc==2) {
		if (!strcmp(argv[1],"pool3") || !strcmp(argv[1],"pool4") || !strcmp(argv[1],"pool-cold")) {
			pool::test(argv[1][4]=='4' ? VtdAw::Four:VtdAw::Three,argv[1][4]=='-');
			return 0;
		}
		closeCase=std::atoi(argv[1]);
		assert(closeCase>=1 && closeCase<picture::Count);
		trial(VtdAw::Three,Good);
		return 0;
	}
	assert(argc==1);
	parked::test();
	const VtdAw walks[]={VtdAw::Three,VtdAw::Four};
	const Fault failures[]={Good,Prior,Boot,Forbidden,Zero,Short,Fragment,Alias,Overlap,Late,
		WrongPin,Disallow,RefuseDelete};
	for (auto aw:walks) {
		for (auto fault:failures) trial(aw,fault);
		for (unsigned n=1;n<=L::Count+1;++n) trial(aw,MissingArea,n);
	}
	printf("PASS private VCS backing scenarios=%u walks=3,4 union=BCS+RCS+VCS activations=0 VCS=NOT_RUN\n",rounds);
	return 0;
}
