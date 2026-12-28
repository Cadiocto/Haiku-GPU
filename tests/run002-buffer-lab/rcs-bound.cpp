// SPDX-License-Identifier: MIT
// Both real implementation units run together. Only OS and owner services,
// the completion evidence and the GPU's output are simulated.
#include <KernelExport.h>
#include "PinnedRcsMemory.h"
#include "RcsExeclist.h"
#include "kernel/NativeRcsGgtt.h"
#include "BufferLabVertex.h"
#include "RcsRenderVertex.h"
#include "kernel/NativeRenderService.h"
#include <sys/wait.h>
#include <initializer_list>

// Dispatch the larger 33-page kernel allocation separately from the BOs.
#define create_area createBoArea
#define delete_area deleteBoArea
#include "reference-fixture.h"
#undef create_area
#undef delete_area

using namespace n150_copy;
using namespace reference_test;

extern "C" device_hooks* render_find_device(const char*);
status_t get_module(const char* name,module_info** out)
{
	assert(!strcmp(name,RENKU_N150_RENDER_SERVICE));
	static n150_render_service_info service{{RENKU_N150_RENDER_SERVICE,0,nullptr},
		[](uint64_t,const n150_render_blt*,const void*,void*)->status_t { return B_BUSY; },
		[](uint32_t*,int32_t*)->status_t { return B_NOT_SUPPORTED; }};
	*out=&service.info;
	return B_OK;
}
status_t put_module(const char*) { return B_OK; }


namespace {
constexpr unsigned total=kRcsVmPages+kRcsGlobalPages;
alignas(4096) uint64_t image[total][512];
constexpr area_id imageId=1000;
constexpr uint64_t physical=0x1000000,device=0x1800000;
unsigned holds,maps,syncs;
bool pinned,held,installed,denyDrop,denySeal,revoked;
bool writeAccess[total];

// Attempt to re-enter with the same ticket while the producer, DMA owner,
// GGTT or cache sync provider has control of the pinned image.
PinnedRcsMemory* holder;
RcsEngineOwner* running;
RcsExeclist* execlist;
RcsBoTicket activeKey;
unsigned nested;
void reenter()
{
	++nested;
	if (execlist) {
		uint32_t out[1024]={1};
		assert(!execlist->close());
		assert(execlist->poll(out)==RcsEngineOwner::Result::Busy && out[0]==1);
		return;
	}
	if (running) {
		uint32_t out[1024]={1};
		assert(!running->close());
		assert(running->poll(out)==RcsEngineOwner::Result::Busy && out[0]==1);
		return;
	}
	assert(holder->clear()==B_BUSY && !holder->staged());
	assert(holder->stage({},{},0,0,1,1)==B_BUSY);
	assert(holder->stageBound({},{},0,0,{},activeKey)==B_BUSY);
	const auto noSync=[](const DmaPage*,size_t) { assert(false); return false; };
	assert(!holder->stageContext({},{},{},{},noSync));
	RcsNativeView view{1,1,1};
	assert(!holder->armBound(activeKey,view,noSync) && !view.root && !view.batchVa && !view.contextGgtt);
	view={1,1,1};
	assert(!holder->arm(view,noSync) && !view.root && !view.batchVa && !view.contextGgtt);
	assert(holder->retireBound(activeKey,true,true,noSync)==RcsCheck::BadInput);
	assert(holder->retire(true,true,noSync)==RcsCheck::BadInput);
	uint32_t out[1024]={1};
	assert(!holder->readBound(activeKey,out) && out[0]==1);
}

bool acquire(void*)
{
	reenter();
	assert(!held && !pinned);
	++holds;
	maps=0;
	return held=true;
}
bool map(void*,uint64_t,uint64_t&) { assert(false); return false; }
bool mapAccess(void*,uint64_t address,uint64_t& dma,bool writable)
{
	reenter();
	assert(pinned && held && maps<total && address==physical+maps*kGpuPage);
	writeAccess[maps]=writable;
	dma=device+maps++*kGpuPage;
	return true;
}
bool seal(void*) { return maps==total && !denySeal; }
unsigned leaseChecks,interruptAt,change;
bool live(void*)
{
	if (++leaseChecks==interruptAt) {
		switch (change) {
			case 0: revoked=true; break;
			case 1: image[kRcsTargetPage][511]^=1; break;
			case 2: image[kRcsReceiptPage][0]^=1; break;
			case 3: image[kRcsReceiptPage][1]^=1; break;
			case 4: image[kRcsReceiptPage][511]^=1; break;
			case 5: image[3][3]^=2; break;
			case 6: image[kRcsVmPages][0]^=1; break;
		}
	}
	return held && !revoked;
}
bool drop(void*)
{
	reenter();
	assert(held && !installed);
	if (denyDrop) return false;
	held=false;
	return true;
}
// Actual 17-entry GGTT transaction with an emulated 32-slot aperture.
uint64_t entries[32];
bool corruptAtRingSync,failRingSync;
unsigned flushes;
bool locked(void*) { return held && pinned; }
unsigned slot(uint64_t at)
{
	assert(at>=0x10000 && at<0x30000 && !(at&4095));
	unsigned i=unsigned((at-0x10000)/4096);
	assert(!i || i>=16);
	return i;
}
bool readPte(void*,uint64_t at,uint64_t& word)
{
	word=entries[slot(at)];
	return true;
}
bool writePte(void*,uint64_t at,uint64_t word)
{
	const unsigned i=slot(at);
	const uint64_t expected=(device+(kRcsVmPages+(i ? i-15:0))*kGpuPage)|1;
	assert((!word && entries[i]==expected) || (word==expected && !entries[i]));
	reenter();
	entries[i]=word;
	return true;
}
bool invalidate(void*)
{
	for (unsigned i=0;i<32;++i)
		assert(bool(entries[i])==(!installed && (i==0 || i>=16)));
	installed=!installed;
	++flushes;
	return true;
}
bool syncPages(const DmaPage*,size_t count)
{
	assert(held && pinned);
	reenter();
	++syncs;
	if (count==1 && corruptAtRingSync) image[3][3]|=2;
	return count!=1 || !failRingSync;
}
template<class Test> void isolate(Test test)
{
	const auto child=fork();
	assert(child>=0);
	if (!child) { test(); _exit(0); }
	int status=0;
	assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==0);
}
void simulateFrame(unsigned variant,RcsBoTicket key)
{
	auto* pixels=reinterpret_cast<uint32_t*>(image[kRcsTargetPage]);
	for (unsigned y=4;y<28;++y) for (unsigned x=y+1;x<28;++x) {
		unsigned u=x,v=y;
		for (unsigned r=0;r<variant;++r) {
			const auto old=u;
			u=31-v;
			v=old;
		}
		pixels[v*32+u]=kRcsColor;
	}
	const uint32_t receipt[]{key.sequence,~key.sequence,key.nonce,~key.nonce};
	memcpy(image[kRcsReceiptPage],receipt,sizeof(receipt));
}

#include "rcs-execlist.inc"

void testOwner(const RcsResources& resources,bool render)
{
	using Result=RcsEngineOwner::Result;
	struct MockTimeline {
		uint64_t epoch=0;
		int64_t now=50;
		bool exclusive=false,bcs=false,refuseRelease=false,loseAck=false;
		unsigned submits=0;
		RcsPoll event=RcsPoll::Pending;
		RcsObservation obs{};
	};
	MockTimeline bus;
	const RcsTransport link{&bus,
		[](void* p)->uint64_t {
			auto& b=*static_cast<MockTimeline*>(p);
			reenter();
			if (b.exclusive || b.bcs) return 0;
			b.exclusive=true;
			return ++b.epoch;
		},
		[](void* p,uint64_t epoch) {
			auto& b=*static_cast<MockTimeline*>(p);
			return b.exclusive && b.epoch==epoch && !b.bcs;
		},
		[](void* p,const RcsDispatch& packet) {
			reenter();
			auto& b=*static_cast<MockTimeline*>(p);
			assert(b.exclusive && !b.bcs && b.epoch==packet.epoch);
			assert(pinned && held && installed && packet.view.root==device
				&& packet.view.contextGgtt==0x20000 && packet.view.batchVa==kRcsBase);
			b.obs={packet,false,false};
			b.event=RcsPoll::Pending;
			++b.submits;
			return !b.loseAck;
		},
		[](void* p,RcsObservation& record) {
			reenter();
			auto& b=*static_cast<MockTimeline*>(p);
			record=b.obs;
			return b.event;
		},
		[](void* p,uint64_t epoch) {
			auto& b=*static_cast<MockTimeline*>(p);
			reenter();
			assert(!pinned && !held && !installed && b.exclusive && b.epoch==epoch);
			if (b.refuseRelease) return false;
			b.exclusive=false;
			return true;
		},
		[](void* p) { return static_cast<MockTimeline*>(p)->now; }};
	RcsEngineOwner engine;
	running=&engine;
	for (unsigned variant=0;variant<4;++variant) {
		uint32_t out[1024];
		for (auto& pixel:out) pixel=0x5ca7a7c5;
		RcsBoTicket key{};
		{
			Lab producer;
			const auto bo=producer.allocate();
			assert(producer.write(bo,variant)==B_OK);
			n150_buffer_cpu_lease token{{N150_LAB_MAP_VERSION,0,bo,0,0,0,0,0},0};
			assert(producer.hooks->control(producer.session,N150_LAB_CPU_MAP,
				&token.view,sizeof(token.view))==B_OK);
			assert(producer.hooks->control(producer.session,N150_LAB_CPU_PUBLISH,
				&token,sizeof(token))==B_OK);
			key={bo,token.serial,offset,variant+1,0x33b10007+variant};
			RcsVertexSource source{producer.session,n150_lab_copy_vertex};
			auto* hooks=render_find_device("misc/n150_render");
			void* session=nullptr;
			uint32_t snapshot[12]{};
			if (render) {
				assert(hooks && hooks->open("misc/n150_render",O_RDWR,&session)==B_OK);
				const auto control=[&](n150_render_command& cmd) {
					return hooks->control(session,N150_RENDER_CONTROL,&cmd,sizeof(cmd));
				};
				n150_render_command alloc{};
				alloc.version=N150_RENDER_VERSION;
				alloc.operation=N150_RENDER_ALLOC;
				alloc.size=N150_RENDER_SURFACE_BYTES;
				auto& d=alloc.blt;
				d.version=N150_RENDER_VERSION;
				d.width=64;
				d.height=32;
				d.destinationPitch=256;
				d.destinationBytes=alloc.size;
				d.format=N150_RENDER_FORMAT_XRGB8888;
				assert(control(alloc)==B_OK && alloc.destination);
				const auto handle=alloc.destination;
				assert(!n150_render_vertex_serial(session,handle));
				assert(source.capture(source.cookie,bo,token.serial,offset,snapshot));
				n150_render_command write{};
				write.version=N150_RENDER_VERSION;
				write.operation=N150_RENDER_WRITE;
				write.destination=handle;
				write.offset=offset;
				write.size=sizeof(snapshot);
				memcpy(write.data,snapshot,sizeof(snapshot));
				assert(control(write)==B_OK);
				const auto old=n150_render_vertex_serial(session,handle);
				assert(old && control(write)==B_OK);
				assert(!n150_render_copy_vertex(session,handle,old,offset,snapshot));
				key.handle=handle;
				key.serial=n150_render_vertex_serial(session,handle);
				assert(key.serial>old);
				source={session,n150_render_copy_vertex};
				assert(!source.capture(session,handle,key.serial,UINT32_MAX-3,snapshot));
				assert(!source.capture(session,handle,key.serial,offset+1,snapshot));
				++team;
				assert(!n150_render_vertex_serial(session,handle));
				assert(!source.capture(session,handle,key.serial,offset,snapshot));
				--team;
			}
			auto start=[&] { return engine.start(link,resources,source,key,variant,100); };
			bus.bcs=true;
			assert(start()==Result::Busy && !bus.exclusive && !pinned);
			bus.bcs=false;
			assert(engine.start({},resources,source,key,variant,100)==Result::Rejected);
			assert(engine.start(link,resources,source,key,variant,50)==Result::Rejected);
			isolate([&] {
				auto invalid=resources;
				invalid.profile.rcs0Primary=false;
				assert(engine.start(link,invalid,source,key,variant,100)==Result::Rejected);
				assert(engine.close() && !bus.exclusive && !pinned && !held && !installed);
			});
			isolate([&] {
				bus.loseAck=true;
				assert(start()==Result::Quarantine && !engine.close());
				assert(bus.exclusive && pinned && held && installed);
			});
			if (variant) isolate([&] {
				--bus.epoch;
				assert(start()==Result::Quarantine && !engine.close() && !pinned);
			});
			assert(start()==Result::Waiting && start()==Result::Busy && !engine.close());
			if (render) {
				assert(hooks->close(session)==B_OK);
				assert(!source.capture(session,key.handle,key.serial,offset,snapshot));
				assert(hooks->free(session)==B_OK);
			}
			assert(producer.hooks->control(producer.session,N150_LAB_CPU_RELEASE,
				&token,sizeof(token))==B_OK);
			assert(producer.drop(bo)==B_OK);
		}
		assert(!views && !active && bus.submits==variant+1 && bus.exclusive);
		simulateFrame(variant,key);
		assert(engine.poll(out)==Result::Waiting);
		bus.event=RcsPoll::Completed;
		assert(engine.poll(out)==Result::Waiting);
		bus.obs.switchedAwayAndIdle=true;
		assert(engine.poll(out)==Result::Waiting);
		bus.obs.orderedWriteback=true;
		auto& packet=bus.obs.completed;
		for (unsigned fault=0;fault<17;++fault) isolate([&] {
			switch (fault) {
				case 0: ++packet.ticket.handle; break;
				case 1: ++packet.ticket.serial; break;
				case 2: packet.ticket.offset-=4; break;
				case 3: --packet.ticket.sequence; break;
				case 4: ++packet.ticket.nonce; break;
				case 5: --packet.epoch; break;
				case 6: packet.variant^=1; break;
				case 7: packet.view.root^=kGpuPage; break;
				case 8: packet.view.batchVa^=kGpuPage; break;
				case 9: packet.view.contextGgtt^=kGpuPage; break;
				case 10: bus.event=RcsPoll::Lost; break;
				case 11: bus.now=100; break;
				case 12: bus.now=49; break;
				case 13: bus.bcs=true; break;
				case 14: failRingSync=true; break;
				case 15: image[11][0]^=1; break;
				case 16:
					image[kRcsReceiptPage][1]^=1;
					assert(engine.poll(out)==Result::Waiting);
					bus.now=101;
					break;
			}
			assert(engine.poll(out)==Result::Quarantine && !engine.close());
			for (auto pixel:out) assert(pixel==0x5ca7a7c5);
			assert(bus.exclusive && held && pinned && installed);
		});
		isolate([&] {
			image[kRcsTargetPage][0]^=1;
			assert(engine.poll(out)==Result::Mismatch);
			for (auto pixel:out) assert(pixel==0x5ca7a7c5);
			assert(engine.close() && !bus.exclusive);
		});
		assert(engine.poll(out)==Result::Verified);
		assert(!memcmp(out,image[kRcsTargetPage],sizeof(out)));
		printf("MODEL RCS source=%s variant=%u seq=%u nonce=%08x epoch=%llu matched=1024 hw=0\n",
			render ? "Render":"BufferLab",variant,key.sequence,key.nonce,(unsigned long long)bus.epoch);
		assert(engine.poll(out)==Result::Rejected);
		denyDrop=true;
		assert(!engine.close() && bus.exclusive && pinned && held && !installed);
		denyDrop=false;
		bus.refuseRelease=true;
		assert(!engine.close() && bus.exclusive && !pinned && !held);
		bus.refuseRelease=false;
		assert(engine.close() && engine.close() && !bus.exclusive);
	}
	running=nullptr;
	puts("PASS TL17 RCS owner model: 4 BO submissions, 68 quarantines, 4 lost acknowledgments, "
		"4 pixel mismatches, BCS exclusion, retry gate after DMA, no GPU");
}

}

area_id create_area(const char* name,void** out,unsigned where,size_t size,unsigned lock,unsigned flags)
{
	if (strcmp(name,"N150 RCS private image")!=0)
		return createBoArea(name,out,where,size,lock,flags);
	assert(!pinned && held && where==B_ANY_KERNEL_ADDRESS && size==sizeof(image)
		&& lock==B_FULL_LOCK && flags==(B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA));
	*out=image;
	pinned=true;
	return imageId;
}
status_t delete_area(area_id id)
{
	if (id!=imageId) return deleteBoArea(id);
	reenter();
	assert(!held && pinned && !installed);
	pinned=false;
	return B_OK;
}
int32_t get_memory_map(const void* ptr,size_t n,physical_entry* out,int32_t count)
{
	assert(pinned && held && count==1 && n==kGpuPage);
	const auto delta=uintptr_t(ptr)-uintptr_t(image);
	assert(delta<sizeof(image) && delta%kGpuPage==0);
	*out={physical+delta,kGpuPage};
	return B_OK;
}

int main()
{
	const DmaRange denied{0x800000,4096};
	const CopyMemoryPolicy policy{{&denied,1,kVaLimit},{&denied,1,kVaLimit}};
	const DmaOwner owner{nullptr,acquire,map,drop,live,seal,mapAccess};
	NativeRcsGgtt ggtt({nullptr,locked,readPte,writePte,invalidate},
		{0x10000,32*kGpuPage},{0x90000,kGpuPage},nullptr,0);
	const auto lease=ggtt.callbacks();
	const RcsContextProfile profile{0x46d4,0x1e50,0x8039,0,true,true,true,true,true,0x80000000};
	PinnedRcsMemory memory;
	holder=&memory;
	for (unsigned variant=0;variant<4;++variant) {
		RcsBoTicket key{};
		n150_buffer_cpu_vertex expected{};
		{
			Lab a,b;
			const auto bo=a.allocate();
			assert(a.write(bo,variant)==B_OK);
			const auto request=[](Lab& lab,uint32_t op,auto& arg) {
				return lab.hooks->control(lab.session,op,&arg,sizeof(arg));
			};
			n150_buffer_cpu_lease token{{N150_LAB_MAP_VERSION,0,bo,0,0,0,0,0},0};
			assert(request(a,N150_LAB_CPU_MAP,token.view)==B_OK);
			assert(request(a,N150_LAB_CPU_PUBLISH,token)==B_OK);
			expected={N150_LAB_VERTEX_VERSION,offset,bo,token.serial,{}};
			assert(request(a,N150_LAB_CPU_VERTEX,expected)==B_OK && matchesRcsVertices(expected.words,variant));
			auto invalid=expected;
			invalid.version++;
			assert(request(a,N150_LAB_CPU_VERTEX,invalid)==B_BAD_VALUE);
			assert(a.hooks->control(a.session,N150_LAB_CPU_VERTEX,&expected,sizeof(expected)-1)==B_BAD_VALUE);
			assert(request(b,N150_LAB_CPU_VERTEX,expected)==B_ENTRY_NOT_FOUND);
			key={bo,token.serial,offset,variant+7,0xa5df0001+variant};
			activeKey=key;
			const RcsVertexSource source{a.session,[](void* session,uint64_t bo,uint64_t serial,
				uint32_t at,uint32_t (&words)[12]) {
				reenter();
				return n150_lab_copy_vertex(session,bo,serial,at,words);
			}};
			auto bind=[&](RcsBoTicket ticket) { return memory.stageBound(owner,policy,3,variant,source,ticket); };
			const unsigned before=holds;
			assert(memory.stageBound(owner,policy,3,variant,{b.session,n150_lab_copy_vertex},key)==B_BAD_DATA);
			++team;
			assert(request(a,N150_LAB_CPU_VERTEX,expected)==B_NOT_ALLOWED && bind(key)==B_BAD_DATA);
			--team;
			auto bad=key;
			bad.offset=offset+1;
			assert(bind(bad)==B_BAD_VALUE);
			bad.offset=offset+4;
			assert(bind(bad)==B_BAD_DATA);
			bad.offset=UINT32_MAX-3;
			assert(bind(bad)==B_BAD_DATA);
			bad=key;
			++bad.serial;
			assert(bind(bad)==B_BAD_DATA);
			bad=key;
			--bad.sequence;
			if (variant) assert(bind(bad)==B_BAD_VALUE);
			auto incomplete=owner;
			incomplete.mapPinnedPageAccess=nullptr;
			assert(memory.stageBound(incomplete,policy,3,variant,source,key)==B_BAD_VALUE);
			incomplete=owner;
			incomplete.seal=nullptr;
			assert(memory.stageBound(incomplete,policy,3,variant,source,key)==B_BAD_VALUE);
			assert(memory.stageBound(owner,policy,3,variant^1,source,key)==B_BAD_DATA);
			auto& readOnly=pool[0].info.protection;
			readOnly|=B_WRITE_AREA;
			assert(bind(key)==B_BAD_DATA && request(a,N150_LAB_CPU_VERTEX,expected)==B_BAD_DATA);
			readOnly&=~B_WRITE_AREA;
			assert(holds==before && !held && !pinned);
			denySeal=true;
			assert(bind(key)==B_BAD_DATA && !held && !pinned);
			denySeal=false;
			assert(bind(key)==B_OK && bind(key)==B_BUSY && maps==total && held && pinned);
			for (unsigned i=0;i<total;++i)
				assert(writeAccess[i]==(i==14 || i==15 || i>=17));
			assert(image[3][3]==leafEntry(device+11*kGpuPage,3,false));
			assert(!memcmp(image[11],expected.words,sizeof(expected.words)));
			// Producer close, overwrite and reuse cannot change the shadow.
			assert(request(a,N150_LAB_CPU_RELEASE,token)==B_OK);
			assert(request(a,N150_LAB_CPU_VERTEX,expected)==B_BAD_VALUE);
			assert(a.write(bo,variant+1)==B_OK && a.drop(bo)==B_OK);
		}
		assert(!views && !active && pinned && held && !memcmp(image[11],expected.words,sizeof(expected.words)));
		assert(memory.stageContext(profile,{0x10000,4096},{0x20000,65536},lease,syncPages));
		uint32_t bgra[1024]{};
		assert(!memory.readBound(key,bgra));
		RcsNativeView view{1,1,1};
		assert(!memory.arm(view,syncPages) && !view.root && !view.batchVa && !view.contextGgtt);
		RcsBoTicket stale[]{key,key,key,key,key};
		++stale[0].handle;
		++stale[1].serial;
		stale[2].offset-=4;
		--stale[3].sequence;
		++stale[4].nonce;
		for (auto bad:stale) {
			view={1,1,1};
			assert(!memory.armBound(bad,view,syncPages) && !view.root && !view.batchVa && !view.contextGgtt);
		}
		// Expose one last change from the final owner callback.
		for (unsigned i=1;i<=6;++i) isolate([&] {
			leaseChecks=0;
			interruptAt=3;
			change=i;
			assert(!memory.armBound(key,view,syncPages) && leaseChecks==3);
			assert(!view.root && !view.batchVa && !view.contextGgtt);
			assert(memory.clear()==B_OK && !pinned && !held && !installed);
		});
		assert(memory.armBound(key,view,syncPages) && view.root==device && view.batchVa==kRcsBase);
		assert(!memory.armBound(key,view,syncPages) && !view.root && !view.batchVa && !view.contextGgtt);
		auto before=syncs;
		assert(memory.retire(true,true,syncPages)==RcsCheck::BadInput);
		for (auto bad:stale)
			assert(memory.retireBound(bad,true,true,syncPages)==RcsCheck::BadInput);
		assert(memory.retireBound(key,false,true,syncPages)==RcsCheck::Pending);
		assert(memory.retireBound(key,true,false,syncPages)==RcsCheck::Pending && syncs==before);
		assert(memory.clear()==B_BUSY && installed && held && pinned);
		simulateFrame(variant,stale[3]);
		assert(memory.retireBound(key,true,true,syncPages)==RcsCheck::Pending && memory.clear()==B_BUSY);
		simulateFrame(variant,key);
		assert(!memory.readBound(key,bgra)); // valid pixels and receipt alone
		for (unsigned i=0;i<5;++i) isolate([&] {
			if (i==0) image[3][3]|=2;
			if (i==1) image[11][0]^=1;
			if (i==2) revoked=true;
			if (i==3) corruptAtRingSync=true;
			if (i==4) failRingSync=true;
			assert(memory.retireBound(key,true,true,syncPages)==RcsCheck::BadInput);
			assert(memory.clear()==B_BUSY && installed && held && pinned);
		});
		isolate([&] {
			image[kRcsTargetPage][0]^=1;
			assert(memory.retireBound(key,true,true,syncPages)==RcsCheck::PixelMismatch);
			assert(!memory.readBound(key,bgra) && memory.clear()==B_OK);
		});
		assert(memory.retireBound(key,true,true,syncPages)==RcsCheck::PixelMatch);
		before=syncs;
		for (auto bad:stale) assert(!memory.readBound(bad,bgra));
		for (unsigned page=0;page<total;++page) {
			void* alias=image[page];
			assert(!memory.readBound(key,*static_cast<uint32_t (*)[1024]>(alias)));
		}
		leaseChecks=0;
		assert(syncs==before && memory.readBound(key,bgra) && syncs==before+2);
		assert(!memcmp(bgra,image[kRcsTargetPage],sizeof(bgra)));
		// Owner checks at entry, after VM and ring sync, at the end of
		// refresh, and after the pixel snapshot. Interrupt every lease.
		assert(leaseChecks==5);
		for (unsigned at=1;at<=leaseChecks;++at)
			for (unsigned fault=0;fault<=(at>=4 ? 6u : 0u);++fault) isolate([&] {
				uint32_t dest[1024];
				for (auto& pixel:dest) pixel=0x5ca7a7c5;
				leaseChecks=0;
				interruptAt=at;
				change=fault;
				assert(!memory.readBound(key,dest) && leaseChecks>=at);
				for (auto pixel:dest) assert(pixel==0x5ca7a7c5);
				assert(memory.clear()==B_BUSY && installed && held && pinned);
				assert(!memory.readBound(key,dest));
			});
		for (unsigned i=0;i<9;++i) for (bool read:{false,true}) isolate([&] {
			if (i==0) image[11][0]^=1;
			if (i==1) image[kRcsTargetPage][0]^=1;
			if (i==2) image[kRcsReceiptPage][1]^=1;
			if (i==3) image[kRcsReceiptPage][511]^=1;
			if (i==4) image[kRcsVmPages][0]^=1;
			if (i==5) revoked=true;
			if (i==6) entries[31]=0;
			if (i==7) corruptAtRingSync=true;
			if (i==8) failRingSync=true;
			if (read) assert(!memory.readBound(key,bgra));
			assert(memory.clear()==B_BUSY && installed && held && pinned);
			assert(!memory.readBound(key,bgra));
		});
		denyDrop=true;
		assert(memory.clear()==B_BUSY && !installed && held && pinned);
		assert(!memory.readBound(key,bgra));
		denyDrop=false;
		assert(memory.clear()==B_OK && !pinned && !held && !memory.readBound(key,bgra));
		assert(flushes==(variant+1)*2);
	}
	assert(nested>4*(2*total+2*kRcsGlobalPages));
	printf("PASS TL13 RCS: %u nested client callbacks rejected from capture through unpin\n",nested);
	puts("PASS TL16 RCS: 20 lease losses and 32 late pixel/receipt changes, "
		"16 late PPGTT/ring changes, 68 unchanged destinations, all 68 retained");
	puts("PASS bound RCS host model: 4 BO snapshots across 4K, 33 page permissions, producer close, "
		"40 stale arm/retire tickets, 17 native GGTT slots, 4 BGRA readbacks, 20 stale read tickets, "
		"132 output aliases, 92 quarantine cases, no hardware submission");
	testExeclist({owner,policy,3,profile,{0x10000,4096},{0x20000,65536},lease,syncPages});
	for (bool render:{false,true})
		testOwner({owner,policy,3,profile,{0x10000,4096},{0x20000,65536},lease,syncPages},render);
}
