// SPDX-License-Identifier: MIT
#include <Drivers.h>
#include <team.h>
#include <cassert>
#include <initializer_list>
#include <cstdarg>
#include "NativeRenderService.h"
#include "probe.h"
#include "timing.h"
static Timing timing;
static bool dropSeriesReply=false;
void betweenJobs();
#include <unistd.h>
#include <sys/wait.h>
#include <thread>
#include <atomic>
static int windowWait(unsigned);
#define usleep windowWait
#define main stockRenderClient
#include "n150-render-client.cpp"
#undef main
#undef usleep
extern "C" device_hooks* find_device(const char*);
static uint8_t* areas[32]{};
static void* sessions[8]{};
static constexpr int kFd=51;
static status_t lastStatus,freeResult;
static team_id team=53;
static device_hooks* hooks;
area_id create_surface_area(const char*,void** p,unsigned,size_t n,unsigned,unsigned)
{
	assert(n==N150_RENDER_SURFACE_BYTES);
	for (int i=0;i<32;++i) {
		if (areas[i]) continue;
		*p=areas[i]=new uint8_t[n]; return i;
	}
	return B_BUSY;
}
status_t delete_surface_area(area_id id)
{
	assert(id>=0 && id<32 && areas[id]);
	delete[] areas[id]; areas[id]=nullptr; return B_OK;
}
team_id team_get_current_team_id() { return team; }
extern "C" int __wrap_open(const char* name,int flags,...)
{
	assert(!strcmp(name,RENKU_N150_RENDER_DEVICE) && flags==O_RDWR);
	hooks=find_device(name+5);
	for (int i=0;i<8;++i) if (!sessions[i]) {
		lastStatus=hooks->open(name+5,flags,&sessions[i]);
		return lastStatus==B_OK?kFd+i:-1;
	}
	return -1;
}
extern "C" int __wrap_close(int fd)
{
	assert(fd>=kFd && fd<kFd+8);
	auto& p=sessions[fd-kFd];
	assert(p && hooks->close(p)==B_OK);
	freeResult=hooks->free(p);
	p=nullptr; return freeResult==B_OK?0:-1;
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd>=kFd && fd<kFd+8 && sessions[fd-kFd] && op==N150_RENDER_CONTROL);
	va_list args;
	va_start(args,op);
	auto* c=va_arg(args,n150_render_command*);
	const size_t size=va_arg(args,size_t);
	va_end(args);
	++timing.calls;
	const bool blt=c->operation==N150_RENDER_FILL || c->operation==N150_RENDER_COPY
		|| c->operation==N150_RENDER_BATCH;
	const auto began=blt ? timing.now():0;
	lastStatus=hooks->control(sessions[fd-kFd],op,c,size);
	if (dropSeriesReply && lastStatus==B_OK && c->operation==N150_RENDER_BATCH) {
		dropSeriesReply=false;
		++timing.failed;
		return -1;
	}
#ifdef M2_PACKED
	extern bool tl17LoseReply;
	if (tl17LoseReply && lastStatus==B_OK && blt) {
		++timing.failed;
		tl17LoseReply=false;
		return -1;
	}
#endif
	if (blt) {
		if (lastStatus!=B_OK) ++timing.failed;
		else {
			assert(timing.blts<sizeof(timing.samples)/sizeof(timing.samples[0]));
			timing.samples[timing.blts++]=timing.now()-began;
		}
	}
	if (lastStatus==B_OK && c->operation==N150_RENDER_READ) timing.reads+=c->size;
	if (lastStatus==B_OK && c->operation==N150_RENDER_WRITE) timing.writes+=c->size;
	return lastStatus==B_OK ? 0:-1;
}

static uint32_t queryState(int fd)
{
	n150_render_command query{};
	query.version=N150_RENDER_VERSION;
	query.operation=N150_RENDER_QUERY;
	assert(control(fd,query));
	return query.backendState;
}

static int peer=-1;
static unsigned ticks=0;
static int windowWait(unsigned us)
{
	assert(us==100000 && ++ticks<=40);
	if (scenario16==Case16::Interrupted) return -1;
	if (scenario16==Case16::Handoff && ticks==10) {
		peer=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
		assert(peer>=0 && queryState(peer)==N150_RENDER_BACKEND_READY);
	}
	return 0;
}

static int handoff()
{
	using C=Case16;
	char name[]="n150-render-client",window[]="--desktop-window",bad[]="--unknown";
	char* args[]={name,bad,nullptr};
	assert(stockRenderClient(2,args)==64 && !hooks);
	args[1]=window;
	const int rc=stockRenderClient(scenario16==C::Client?1:2,args);
	assert(rc==(scenario16==C::Interrupted?9:0));
	assert(ticks==(scenario16==C::Interrupted?1u:scenario16==C::Client?0u:40u));
	if (scenario16==C::Handoff) {
		// The starter already closed. Only the independent peer remains.
		assert(peer>=0 && queryState(peer)==N150_RENDER_BACKEND_READY);
		uint64_t h=0;
		constexpr unsigned n=N150_RENDER_SURFACE_BYTES;
		assert(surface(peer,64,32,h));
		uint8_t bytes[n]{},result[n]{};
		assert(transfer(peer,N150_RENDER_WRITE,h,bytes));
		const n150_render_blt fill{1,1,1,1,1,0,256,0,0,0,n,0xff445566u,0};
		assert(draw(peer,N150_RENDER_FILL,0,h,fill));
		memcpy(bytes,&fill.color,4);
		assert(transfer(peer,N150_RENDER_READ,h,result) && same(bytes,result,n));
		assert(release(peer,h) && close(peer)==0);
	}
	assert(stockRenderClient(1,args)==77);
	for (auto* p:areas) assert(!p);
	return 0;
}

// Keep both real surface owners alive while six peers race through the
// native hooks. Bypass the test wrapper's shared fd allocator and status
// variable, neither of which is part of the production driver.
static void concurrentOpens()
{
	void* cookies[6]{};
	std::thread peers[6];
	const auto phase=[&](bool opening) {
		std::atomic<unsigned> ready{0};
		for (unsigned i=0;i<6;++i) peers[i]=std::thread([&,i] {
			++ready;
			while (ready.load()!=6) std::this_thread::yield();
			if (opening) {
				assert(hooks->open(RENKU_N150_RENDER_DEVICE+5,O_RDWR,&cookies[i])==B_OK);
				assert(cookies[i]);
			} else {
				assert(hooks->close(cookies[i])==B_OK);
				assert(hooks->free(cookies[i])==B_OK);
			}
		});
		for (auto& peer:peers) peer.join();
	};
	phase(true);
	void* overflow=nullptr;
	assert(hooks->open(RENKU_N150_RENDER_DEVICE+5,O_RDWR,&overflow)==B_BUSY && !overflow);
	assert(gN150RenderService.info.ops(B_MODULE_UNINIT)==B_BUSY);
	phase(false);
	assert(gN150RenderService.info.ops(B_MODULE_UNINIT)==B_BUSY);
	assertHeld(1);
	printf("PASS concurrent opens=6 retained=2 ninth=busy unload=busy\n");
}

#include "batch-series.inc"

int m2Client()
{
	using C=Case16;
	const auto test=scenario16;
	if (test==C::PackedClient) {
		char name[]="n150-render-client",option[]="--batch";
		char* args[]={name,option,nullptr};
		assert(stockRenderClient(2,args)==0);
		for (auto* p:areas) assert(!p);
		return 0;
	}
	if (test==C::Client || test==C::Handoff || test==C::NoPeer || test==C::Interrupted)
		return handoff();
	const int fd=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	if (test==C::NoService) {
		assert(fd<0 && lastStatus==B_ENTRY_NOT_FOUND);
		return 0;
	}
	assert(fd>=0 && queryState(fd)==N150_RENDER_BACKEND_NOT_STARTED);
	uint64_t a=0,b=0,c=0;
	assert(surface(fd,64,32,a) && surface(fd,64,32,b) && a!=b);
	constexpr unsigned n=N150_RENDER_SURFACE_BYTES;
	uint8_t pa[n],pb[n],pc[n],actual[n];
	for (unsigned i=0;i<n;++i) {
		pa[i]=uint8_t(i*7+1); pb[i]=uint8_t(i*19+3); pc[i]=uint8_t(i*53+7);
	}
	assert(transfer(fd,N150_RENDER_WRITE,a,pa) && transfer(fd,N150_RENDER_WRITE,b,pb));
	const int other=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
	assert(other>=0 && surface(other,64,32,c) && c!=a && c!=b);
	assert(transfer(other,N150_RENDER_WRITE,c,pc));
	assert(!transfer(fd,N150_RENDER_READ,c,actual) && lastStatus==B_ENTRY_NOT_FOUND);
	++team;
	assert(!transfer(fd,N150_RENDER_READ,a,actual) && lastStatus==B_NOT_ALLOWED);
	--team;
	const auto check=[&] {
		assert(transfer(fd,N150_RENDER_READ,a,actual) && same(actual,pa,n));
		assert(transfer(fd,N150_RENDER_READ,b,actual) && same(actual,pb,n));
		assert(transfer(other,N150_RENDER_READ,c,actual) && same(actual,pc,n));
	};
	const unsigned limit=test==C::Long ? 6138:test==C::BatchSeries ? 6141:3;
	bool rejected=false;
	unsigned verified=0;
	for (unsigned i=0;i<limit;++i) {
		if (test==C::BatchSeries) {
			batchSeries(i,fd,other,a,b,pa,pb,check);
			++verified;
			continue;
		}
		const bool copy=i%3==1;
		const unsigned pitch=256,offset=288,target=608,w=32,h=22;
		const uint32_t color=i==0?0xff932414u:0xff03a8e1u+i-2;
		const n150_render_blt req{1,copy?2u:1u,1,w,h,copy?pitch:0,pitch,copy?offset:0,
			copy?target:offset,copy?n:0,n,copy?0:color,0};
		if (i==1) betweenJobs();
		if (test==C::Long && i && i%2046==0) {
			// Fork the actual retired owner, never forge a ticket to reach
			// the boundary. Children must retain all uncertain mappings.
			for (auto fault:{C::StaleTable,C::LateReceipt,C::LateCsb,C::LateSq,C::NoCursor,
				C::DuringRearm,C::ReplaySequence,C::ReplayNonce,C::ReplaySequenceNonce,
				C::ReplayComplement,C::ReplaySequenceComplement,C::ReplayNonceComplement,C::ReplayReceipt}) {
				const pid_t pid=fork();
				assert(pid>=0);
				if (!pid) {
					scenario16=fault;
					const bool after=replayMask(fault)!=0;
					printf("M2 boundary=%u fault=%u after=%d\n",i+1,unsigned(fault),after);
					betweenJobs();
					assert(gN150RenderService.info.ops(B_MODULE_UNINIT)==B_BUSY);
					for (unsigned attempt=0;attempt<2;++attempt) {
						assert(!draw(fd,N150_RENDER_FILL,0,a,req) && lastStatus==B_BUSY);
						assert(queryState(fd)==N150_RENDER_BACKEND_QUARANTINED);
						check();
						assertHeld(i+unsigned(after));
					}
					assert(close(other)==0 && close(fd)<0 && freeResult==B_BUSY);
					assert(gN150RenderService.info.ops(B_MODULE_UNINIT)==B_BUSY);
					assertHeld(i+unsigned(after));
					_exit(0);
				}
				int status=0;
				assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
			}
			printf("PASS boundary=%u pre=6 post=7 retry=blocked cleanup=held\n",i+1);
		}
		const bool ok=draw(fd,copy?N150_RENDER_COPY:N150_RENDER_FILL,copy?a:0,copy?b:a,req);
		uint32_t state;
		int32_t status;
		assert(gN150RenderService.query(&state,&status)==B_OK);
		if (i<3 || (i+2)%2046<3)
			printf("M2 op=%u ok=%d ioctl=%d backend=%u service=%d\n",i+1,ok,lastStatus,state,status);
		if (!ok) {
			rejected=true;
			const bool quarantine=test!=C::Shutdown && quarantineCase(test);
			const int want=quarantine?B_BUSY:test==C::NoProfile?int(B_ENTRY_NOT_FOUND):
				test==C::BadPixels?B_BAD_DATA:B_NOT_ALLOWED;
			assert(i==(test==C::NoProfile?0u:1u));
			assert(lastStatus==want && status==want);
			assert(state==(quarantine?N150_RENDER_BACKEND_QUARANTINED:N150_RENDER_BACKEND_BLOCKED));
			check();
			if (test!=C::Before && test!=C::Long) {
				const n150_render_blt again{1,1,1,1,1,0,pitch,0,0,0,n,0xffeeeeeeu,0};
				assert(!draw(fd,N150_RENDER_FILL,0,a,again) && lastStatus==want);
				uint32_t next;
				int32_t last;
				assert(gN150RenderService.query(&next,&last)==B_OK && next==state && last==status);
				check();
			}
			break;
		}
		assert(!status && state==N150_RENDER_BACKEND_READY);
		for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x) {
			const unsigned j=y*pitch+x*4;
			if (copy) memcpy(pb+target+j,pa+offset+j,4);
			else memcpy(pa+offset+j,&color,4);
		}
		check();
		++verified;
		if (test==C::Normal && !i) concurrentOpens();
	}
	if (test==C::Batch) {
		for (unsigned count : {4u,16u,2u}) {
			n150_render_batch batch{};
			batch.count=count;
			for (unsigned i=0;i<count;++i) {
				const bool copy=count!=2 && i%2;
				const unsigned h=count==4 ? 6:1,off=(count==4 ? 1+i*8:i*2)*256+32;
				const unsigned color=0xffcc4400+i;
				batch.jobs[i]={1,copy?2u:1u,1,32,h,copy?256u:0u,256,copy?off:0,
					off,copy?n:0,n,copy?0:color,0};
			}
			auto bad=batch;
			bad.jobs[count-1].destinationOffset=batch.jobs[0].destinationOffset;
			assert(!drawBatch(fd,count==2 ? 0:a,b,bad) && lastStatus==B_BAD_VALUE);
			bad=batch;
			bad.jobs[count-1].reserved=1;
			assert(!drawBatch(fd,count==2 ? 0:a,b,bad) && lastStatus==B_BAD_VALUE);
			bad=batch;
			bad.count=17;
			assert(!drawBatch(fd,a,b,bad) && lastStatus==B_BAD_VALUE);
			assert(!drawBatch(fd,c,b,batch) && lastStatus==B_ENTRY_NOT_FOUND);
			assert(!drawBatch(fd,b,b,batch) && lastStatus==B_BAD_VALUE);
			check();
			assert(drawBatch(fd,count==2 ? 0:a,b,batch));
			for (unsigned i=0;i<count;++i) {
				const auto& r=batch.jobs[i];
				for (unsigned y=0;y<r.height;++y) for (unsigned x=0;x<r.width;++x) {
					const auto at=r.destinationOffset+y*256+x*4;
					if (r.operation==2) memcpy(pb+at,pa+at,4);
					else memcpy(pb+at,&r.color,4);
				}
			}
			check();
		}
		const n150_render_blt fill{1,1,1,1,1,0,256,0,0,0,n,0xff121212,0};
		assert(draw(fd,N150_RENDER_FILL,0,b,fill));
		memcpy(pb,&fill.color,4);
		check();
	}
	assert(rejected==(test!=C::BatchSeries && test!=C::Batch && test!=C::Long && test!=C::Normal && test!=C::Desktop && test!=C::Restore));
	printf("M2 compared A+B+other, bytes=%u verified=%u\n",3*n,verified);
#ifdef M2_SERVICE_DESKTOP
	if (test==C::Desktop) {
		extern void m2_run_desktop();
		m2_run_desktop();
		check();
	}
#endif
	assert(release(other,c) && close(other)==0);
	if (test==C::Normal) assert(queryState(fd)==N150_RENDER_BACKEND_READY);
	assert(release(fd,a) && release(fd,b));
	const auto closed=close(fd);
	printf("M2 close fd=%d free=%d\n",closed,freeResult);
	assert(quarantineCase(test) ? closed<0 && freeResult==B_BUSY:closed==0);
	for (auto* p:areas) assert(!p);
	if (test==C::Normal || test==C::BatchSeries) {
		const int reopened=open(RENKU_N150_RENDER_DEVICE,O_RDWR);
		assert(reopened>=0 && queryState(reopened)==N150_RENDER_BACKEND_BLOCKED);
		assert(!transfer(reopened,N150_RENDER_READ,a,actual) && lastStatus==B_ENTRY_NOT_FOUND);
		assert(surface(reopened,64,32,c) && c!=a && c!=b);
		const n150_render_blt fill{1,1,1,1,1,0,256,0,0,0,n,0xffeeeeeeu,0};
		assert(!draw(reopened,N150_RENDER_FILL,0,c,fill) && lastStatus==B_NOT_ALLOWED);
		assert(close(reopened)==0);
	}
	if (test==C::BatchSeries) {
		// Three overlapping batches and the blocked post-close draw.
		assert(verified==6141 && timing.blts==6141 && timing.failed==4);
		puts("PASS batch final close, stale handle denied, reopened session blocked, "
			"no second boot grant");
		checkSeriesCleanup(6141,false);
	}
	if (test==C::Long || test==C::Desktop || test==C::BatchSeries) timing.print();
	return 0;
}
// Unreachable M1 report path retained by the shared Linux fixture.
int runReport(int) { abort(); }
