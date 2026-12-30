// SPDX-License-Identifier: MIT
// Full ioctl path on the RAM platform. Only these test doubles create
// GEM areas, advance time and deliver synthetic engine completions.
#include "NativeRcsIrisSession.h"
#include "NativeRcsIrisPort.h"
#include "NativeRcsFile.h"
team_id team_get_current_team_id() { return 19; }
area_id vm_clone_area(team_id,const char*,void**,unsigned,unsigned,unsigned,area_id,bool)
	{ assert(false); return -1; }
status_t get_area_info(area_id,area_info*) { assert(false); return -1; }
status_t vm_change_clones_to_null_areas(area_id) { assert(false); return -1; }
status_t vm_delete_area(team_id,area_id,bool) { assert(false); return -1; }

namespace {
namespace ctl {
// Reuse the production pair after an exact VFS return.
NativeRcsIrisSession session;
bool locked=false;
unsigned unlockedWaits=0;
struct DisplayGuard {
	DisplayGuard() { assert(!locked); locked=true; }
	~DisplayGuard() { assert(locked); locked=false; }
};
NativeRcsIrisPort<DisplayGuard> port;
unsigned completionTag=0;
void (*worker)(void*)=nullptr;
void* queued=nullptr;
bool postOk=true;
RcsIrisPollQueue dpc{&postOk,
	[](void* p,void (*call)(void*),void* data)->int32_t {
		assert(locked && p==&postOk && call && data && !worker);
		worker=call;
		queued=data;
		return postOk ? 0:-1;
	}};
void runWorker() {
	assert(!locked && worker);
	worker(queued);
	worker=nullptr;
	queued=nullptr;
}
NativeRcsIrisSession* active;
const RcsFileProvider* api;
NativeRcsFile* fd;
uint32_t serial;
Context ctx{};
Gem objects[20]{};
uint32_t prevSignal=0,renderSignal=0;
void* areas[16]{};
Ticket current{},retired{};
bool cleaning=false,refuseScrub=false,paused=false,deny=false,resume=true,valid=true;
unsigned rejected=0,ended=0,scrubbed=0;
area_id allocate(void** out,size_t bytes) {
	assert(attached && !paused);
	for (int i=0;i<16;++i) if (!areas[i]) {
		auto* page=aligned_alloc(4096,bytes);
		assert(page);
		*out=areas[i]=page;
		return 2000+i;
	}
	assert(false);
	return -1;
}
status_t drop(area_id id) {
	auto& a=areas[id-2000];
	assert(!paused && a);
	free(a);
	a=nullptr;
	return B_OK;
}
template<class T> status_t run(uint32_t op,T& arg) {
	return NativeRcsFile::control(fd,api,19,serial,op,&arg,0);
}
void openClient(uint32_t gen,RcsIrisProgram reference) {
	serial=gen;
	prevSignal=renderSignal=0;
	active=&session;
	RcsIrisSessionOwner parent{&win::globals,19,gen,epoch,
		{128,2,0,0,2,0,0,0x8086,0x46d4,0x1e50,0x8039,0x30000,{},{}},
		{19200000,6,{0xfff,0xfff},true},reference,
		[](void*,uint64_t e,uint32_t g){ return valid && attached && e==epoch && g==serial; },
		[](void*,uint64_t e,const Ticket& t,RcsIrisLease& l) {
			assert(locked && !paused && e==epoch && t.generation==serial && t.cookie);
			if (deny) return false;
			assert(t.cookie>retired.cookie);
			current=t;
			l={&win::globals,win::gate,win::platform,win::quiet,win::screen,nullptr,0,profile,&owner};
			return paused=true;
		},[](void*,uint64_t e,const Ticket& t,bool ok){
			assert(paused && e==epoch && t.generation==serial && t.cookie==current.cookie);
			assert(!win::held && !win::bound && !win::pinned && win::sets==win::clears);
			if (!resume) return false;
			paused=false;
			if (cleaning) {
				assert(!ok && owner.releasable());
				++scrubbed;
				cleaning=false;
			} else if (ok) {
				retired=t;
				++ended;
			} else ++rejected;
			return true;
		},[](void*,uint64_t e,const Ticket& t,NativeRcsIrisBacking& backing) {
			assert(locked && &backing==&owner && !paused && !win::held && !cleaning);
			assert(e==epoch && t.generation==serial && t.cookie==retired.cookie
				&& t.sequence==retired.sequence && t.generation==retired.generation);
			if (refuseScrub) return false;
			current=t;
			return paused=cleaning=true;
		},[](void*){ return win::nowUs; },
		[](void*,unsigned us){ assert(paused && us && us<=50); win::nowUs+=us; },nullptr,nullptr};
	assert(!active->provider());
	auto bad=parent;
	bad.reference.size--;
	assert(!active->open(bad,win::desktop));
	bad=parent;
	bad.hardware.contextIsolation=false;
	assert(!active->open(bad,win::desktop));
	assert(active->open(parent,win::desktop) && !active->open(parent,win::desktop));
	if (!api) assert(!port.bind(active->provider()) && !port.reserve(nullptr));
	const auto delay=[](unsigned us){
		assert(paused && !locked && us && us<=50);
		++unlockedWaits;
		DisplayGuard available;
		win::nowUs+=us;
		if (completionTag) {
			assert(us==50);
			win::complete(1,completionTag,current.sequence-1);
			completionTag=0;
		}
	};
	if (!api) api=port.reserve(delay);
	else assert(port.reserved(api) && !port.reserve(delay));
	assert(api && !api->ready(api->cookie,serial) && api->clockNs(api->cookie)==-1);
	{
		DisplayGuard guard;
		assert(!api->allowClient(api->cookie,19,epoch,serial));
		assert(!port.bind(api) && !port.bind(nullptr));
		assert(!port.bindOwner(*active,{}));
		assert(port.bindOwner(*active,dpc) && !port.bind(active->provider()));
		assert(api->allowClient(api->cookie,19,epoch,serial));
	}
	assert(hasIrisPoolOwner(api) && api->allowClient(api->cookie,19,epoch,serial));
	assert(!api->allowClient(api->cookie,18,epoch,serial)
		&& !api->allowClient(api->cookie,19,epoch+1,serial)
		&& !api->allowClient(api->cookie,19,epoch,serial+1));
	n150_gl::RcsReceipt q{};
	assert(NativeRcsFile::control(fd,api,20,serial,Query,&q,0)==B_NOT_ALLOWED && !fd);
	assert(run(Query,q)==B_OK && q.valid() && q.openGeneration==gen && !q.submitted);
	uint32_t map[4]{};
	Extension ex[2]{};
	ex[0].next=uintptr_t(&ex[1]);
	ex[0].param={0,16,10,uintptr_t(map)};
	ex[1].param={0,0,9,1};
	ctx={0,1,uintptr_t(ex)};
	assert(run(ContextExt,ctx)==B_OK);
	for (auto& obj:objects) obj={};
}
// Reject stale or substituted inputs before LOAD. Fork to preserve the
// unmodified control file and last eviction for the valid follow-up.
void checkRepeatedInput(ExecBuffer exec,Object* bos) {
	for (unsigned mode=0;mode<14;++mode) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			if (mode<3) {
				uint64_t fine=mode==0?0:mode==1?2:UINT64_C(0x100000001);
				Transfer tx{bos[8].handle,0,0,8,uintptr_t(&fine)};
				assert(run(Write,tx)==B_OK);
			} else if (mode<5) {
				uint32_t value=mode==3?1:3;
				Transfer tx{bos[0].handle,0,736+16,4,uintptr_t(&value)};
				assert(run(Write,tx)==B_OK);
			} else if (mode<8) {
				// Same VA and bytes, different GEM identity.
				const unsigned i=mode==5?8:mode==6?5:3;
				Gem replacement{i==8?4096u:i==5?65536u:16384u,0,0};
				assert(run(Create,replacement)==B_OK);
				static uint8_t data[65536];
				Transfer tx{bos[i].handle,0,0,replacement.size,uintptr_t(data)};
				assert(run(Read,tx)==B_OK);
				tx.handle=bos[i].handle=replacement.handle;
				assert(run(Write,tx)==B_OK);
			} else if (mode==8) exec.flags&=~1u;
			else if (mode==9 || mode==13) {
				if (mode==13) exec.flags&=~1u;
				uint32_t map[4]{};
				Extension ex[2]{};
				ex[0].next=uintptr_t(&ex[1]);
				ex[0].param={0,16,10,uintptr_t(map)};
				ex[1].param={0,0,9,1};
				Context other{0,1,uintptr_t(ex)};
				assert(run(ContextExt,other)==B_OK && other.id!=ctx.id);
				exec.context=other.id;
			} else if (mode==10) bos[5].flags=0x5c;
			else if (mode==11) bos[8].va=0x7eaa000000ull;
			else exec.bytes=744;
			const auto cancelled=rejected;
			const auto stores=win::sets;
			assert(run(Exec,exec)==B_NOT_SUPPORTED && !paused && !win::held && !win::bound);
			// Slot 0 reaches the private parser. An unrelated context
			// never obtains a lease even on a valid render slot.
			if (mode==8) assert(rejected==cancelled+1);
			if (mode==9 || mode==13) assert(rejected==cancelled);
			if (mode==8 || mode==9 || mode==13) assert(win::sets==stores);
			n150_gl::RcsReceipt q{};
			assert(run(Query,q)==B_OK && q.submitted==2 && q.completed==2);
			runWorker();
			// A refused request can consume a lease serial. The file still
			// owes its last retired ticket to the scrubber on immediate close.
			assert(NativeRcsFile::release(fd)==B_OK && !fd && !active->retained());
			_exit(0);
		}
		int code=0;
		assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
	}
}
static void checkCompactInput(ExecBuffer exec,Object* bos) {
	for (unsigned mode=0;mode<9;++mode) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			auto* fences=reinterpret_cast<Pair*>(exec.fencePtr);
			if (!mode) exec.fences=1;
			else if (mode==1) fences[1].id=renderSignal;
			else if (mode==2) {
				SyncArray a{uintptr_t(&prevSignal),1,0};
				assert(run(Reset,a)==B_OK && run(Signal,a)==B_OK);
			} else if (mode==3) {
				// Replace every result word, preserving the apparent XOR.
				static uint32_t words[3072];
				for (unsigned i=0;i<3072;++i) words[i]=(i+37)^(i==1535?0x9e3779b9u:0);
				Transfer tx{bos[5].handle,0,0,sizeof(words),uintptr_t(words)};
				assert(run(Write,tx)==B_OK);
			} else if (mode==4) {
				Gem replacement{65536,0,0};
				static uint8_t bytes[65536];
				Transfer tx{bos[4].handle,0,0,sizeof(bytes),uintptr_t(bytes)};
				assert(run(Create,replacement)==B_OK && run(Read,tx)==B_OK);
				tx.handle=bos[4].handle=replacement.handle;
				assert(run(Write,tx)==B_OK);
			} else {
				unsigned i=mode>=7 ? 5:0;
				uint32_t value=mode==5 ? 0x7fff0040u:mode==6 ? 3u:mode==7 ? 1535u:2u;
				Transfer tx{bos[i].handle,0,mode==5?12u:mode==6?172u:mode==7?6140u:0u,
					4,uintptr_t(&value)};
				assert(run(Write,tx)==B_OK);
			}
			assert(run(Exec,exec)==B_NOT_SUPPORTED && !paused && !win::held && !win::bound);
			n150_gl::RcsReceipt q{};
			assert(run(Query,q)==B_OK && q.submitted==2 && q.completed==2);
			runWorker();
			assert(NativeRcsFile::release(fd)==B_OK && !fd && !active->retained());
			_exit(0);
		}
		int code=0;
		assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
	}
}
// An unsupported draw in the first private batch has no retirement
// ticket. It must leave the arena as clean as an unopened file. A
// missing owner return remains terminal even before the first LOAD.
void checkFirstRefusal(ExecBuffer exec,Object* bos) {
	for (unsigned fault=0;fault<2;++fault) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			const auto stores=win::sets;
			uint32_t bad=0x7b000005u;
			Transfer tx{bos[0].handle,0,0,sizeof(bad),uintptr_t(&bad)};
			assert(run(Write,tx)==B_OK && owner.cleanForOpen(&old,epoch,plan));
			resume=!fault;
			const auto rc=run(Exec,exec);
			assert(!win::held && !win::bound && stores==win::sets && !win::regs[0x550/4]);
			if (fault) {
				assert(rc==B_BAD_DATA && paused && active->retained());
				assert(!api->ready(api->cookie,serial) && NativeRcsFile::release(fd)==B_BUSY);
				_exit(0);
			}
			assert(rc==B_NOT_SUPPORTED && !paused && !active->retained());
			assert(owner.cleanForOpen(&old,epoch,plan));
			n150_gl::RcsReceipt q{};
			assert(run(Query,q)==B_OK && !q.submitted && !q.completed);
			runWorker();
			assert(NativeRcsFile::release(fd)==B_OK && !fd);
			DisplayGuard guard;
			assert(port.unbindOwner(*active,epoch,serial));
			_exit(0);
		}
		int status=0;
		assert(waitpid(child,&status,0)==child && WIFEXITED(status) && !WEXITSTATUS(status));
	}
}
void issue(const Job& j,unsigned tag,bool traced=false) {
	const bool compact=traced && j.sequence>2;
	if (!traced && cpuResources.full && j.sequence<=2) cpuResources.importJob(j);
	Object bos[9]{};
	for (unsigned i=0;i<j.count;++i) {
		const auto& b=j.objects[i];
		auto& obj=objects[b.handle];
		if (!obj.handle) {
			obj.size=b.bytes;
			assert(run(Create,obj)==B_OK && obj.handle);
			Transfer tx{obj.handle,0,0,b.bytes,uintptr_t(b.storage)};
			assert(run(Write,tx)==B_OK);
		} else if (j.sequence>2) {
			assert(j.slot==1 && obj.size==b.bytes);
			Transfer tx{obj.handle,0,0,b.bytes,uintptr_t(b.storage)};
			if (compact && i==5) {
				// The no-op input lacks a GPU result. Keep the actual
				// value restored by the previous RAM retirement.
				assert(b.handle==14 && b.bytes==16384);
				static uint32_t previous[3072];
				tx.size=sizeof(previous);
				tx.data=uintptr_t(previous);
				assert(run(Read,tx)==B_OK);
				for (unsigned k=0;k<3072;++k)
					assert(previous[k]==(k^((j.sequence&1) && k==1535 ? 0x9e3779b9u:0u)));
			} else if (i==0 || i==(compact?4u:3u)) {
				assert(run(Write,tx)==B_OK);
			} else if (i==8) {
				uint64_t before=0;
				tx.size=sizeof(before);
				tx.data=uintptr_t(&before);
				assert(run(Read,tx)==B_OK && before==j.sequence-2);
			} else {
				alignas(8) static uint8_t prior[2097152];
				tx.data=uintptr_t(prior);
				assert(b.bytes<=sizeof(prior) && run(Read,tx)==B_OK && !memcmp(prior,b.storage,b.bytes));
			}
		} else {
			assert(obj.size==b.bytes && (b.handle==3 || b.handle==1));
			// A repeated BO must retain the exact previous bytes through
			// the first eviction, including WA padding and AUX contents.
			Transfer tx{obj.handle,0,0,b.bytes,uintptr_t(global)};
			if (b.handle==3) {
				alignas(8) static uint8_t wa[4096];
				tx.data=uintptr_t(wa);
				assert(run(Read,tx)==B_OK && !memcmp(wa,b.storage,b.bytes));
			} else {
				alignas(8) static uint8_t aux[2097152];
				tx.data=uintptr_t(aux);
				assert(run(Read,tx)==B_OK && !memcmp(aux,b.storage,b.bytes));
			}
		}
		bos[i]={obj.handle,0,0,0,b.gpuVa,uint64_t(b.writable?0x5c:0xd8),{}};
		if (b.handle==3) bos[i].flags=0xdc;
	}
	Pair fence{};
	assert(run(SyncCreate,fence)==B_OK);
	Pair sync[]={{fence.id,2},{prevSignal,1}};
	ExecBuffer exec{uintptr_t(bos),j.count,0,j.bytes,0,0,compact?2u:1u,uintptr_t(sync),
		0xc1800u+j.slot,ctx.id,0};
	assert(!port.scheduled());
	if (!j.slot) {
		checkFirstRefusal(exec,bos);
		const auto pid=fork();
		assert(pid>=0);
		if (!pid) {
			postOk=false;
			assert(run(Exec,exec)!=B_OK && !paused && !win::held && port.scheduled());
			assert(!port.drained(nullptr) && !port.drained(&port));
			runWorker(); // failed wakeup, late callback, no submission
			assert(!port.scheduled() && !api->ready(api->cookie,serial));
			assert(port.drained(dpc.queue) && !port.drained(dpc.queue));
			_exit(0);
		}
		int status=0;
		assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
	}
	if (j.sequence==3) {
		if (compact) checkCompactInput(exec,bos);
		else checkRepeatedInput(exec,bos);
	}
	deny=true;
	assert(run(Exec,exec)==B_NOT_SUPPORTED && !paused && !win::held);
	deny=false;
	if (j.slot) {
		// Change only the last byte in the client's program allocation.
		const unsigned program=compact?3:5;
		uint8_t value=static_cast<const uint8_t*>(j.objects[program].storage)[65535]^1;
		Transfer tx{bos[program].handle,0,65535,1,uintptr_t(&value)};
		assert(run(Write,tx)==B_OK && run(Exec,exec)==B_NOT_SUPPORTED && !paused);
		value^=1;
		assert(run(Write,tx)==B_OK);
	}
	assert(run(Exec,exec)==B_OK && win::bound && paused && active->retained());
	Ticket wrong=current,done{};
	++wrong.cookie;
	assert(api->observe(api->cookie,wrong,0,done)==Event::Refused && !done.cookie);
	assert(!api->releaseCompleted(api->cookie,current) && !win::desktop.close());
	SyncWait wait{uintptr_t(&fence.id),win::nowUs*1000+12000,1,2,0,0,0};
	const auto oldWaits=unlockedWaits;
	assert(run(Wait,wait)==-ETIME && win::nowUs*1000==wait.until && paused);
	assert(unlockedWaits==oldWaits+1 && !locked);
	prevSignal=fence.id;
	if (!j.slot) renderSignal=prevSignal;
	Transfer read{bos[compact?5:j.slot?3:1].handle,0,0,j.slot?12288u:4u,uintptr_t(file[674])};
	assert(run(Read,read)==B_BUSY);
	if (tag==1) {
		for (int mode=0;mode<4;++mode) {
			auto pid=fork();
			assert(pid>=0);
			if (!pid) {
				if (!mode) valid=false;
				if (mode==1) win::nowUs+=350000;
				if (mode==2) win::nowUs=0;
				if (mode==3) { resume=false; win::complete(j.slot,tag); }
				assert(api->observe(api->cookie,current,0,done)==Event::Lost && !done.cookie);
				assert(!api->ready(api->cookie,serial) && active->retained() && paused);
				assert(NativeRcsFile::release(fd)==B_BUSY && fd);
				_exit(0);
			}
			int code=0;
			assert(waitpid(pid,&code,0)==pid && WIFEXITED(code) && !WEXITSTATUS(code));
		}
	}
	if (j.sequence==3 || (compact && j.sequence==5)) {
		for (unsigned fault=0;fault<4;++fault) {
			const auto child=fork();
			assert(child>=0);
			if (!child) {
				win::complete(1,tag,j.sequence-(fault==0?2:1));
				if (fault==1) result[1][0]^=1; // corrupt a guard
				if (fault==2) result[5][0]|=UINT64_C(1)<<32;
				if (fault==3) reinterpret_cast<uint32_t*>(result[1])[1535]^=0x9e3779b9;
				assert(active->service()==Event::Lost && paused && active->retained());
				assert(NativeRcsFile::release(fd)==B_BUSY && fd);
				_exit(0);
			}
			int code=0;
			assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
		}
	}
	assert(active->service()==Event::Pending);
	assert(port.scheduled() && !port.drained(dpc.queue));
	if (!j.slot) win::complete(j.slot,tag);
	else {
		completionTag=tag;
		runWorker();
		assert(!completionTag && !port.scheduled() && unlockedWaits==oldWaits+2);
		assert(active->service()==Event::Completed && !paused && !win::held);
		assert(!api->releaseCompleted(api->cookie,current));
		assert(api->observe(api->cookie,wrong,0,done)==Event::Refused);
	}
	assert(run(Wait,wait)==B_OK && !win::held && !paused);
	if (!j.slot) {
		// The file observed completion before the posted worker ran.
		// Even a complete VFS release and scrub do not retire that DPC.
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			assert(NativeRcsFile::release(fd)==B_OK && !fd && !active->retained());
			assert(!paused && !cleaning && scrubbed==serial-19);
			{
				DisplayGuard guard;
				assert(port.scheduled() && !port.unbindOwner(*active,epoch,serial,
					[](const RcsIrisReturn&){ assert(false); }));
			}
			runWorker();
			DisplayGuard guard;
			assert(!port.scheduled() && port.unbindOwner(*active,epoch,serial));
			assert(port.reserved(api) && !api->allowClient(api->cookie,19,epoch,serial));
			_exit(0);
		}
		int code=0;
		assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
		runWorker();
	}
	assert(!port.scheduled() && active->service()==Event::Refused);
	assert(api->observe(api->cookie,current,0,done)==Event::Refused);
	n150_gl::RcsReceipt receipt{};
	assert(run(Query,receipt)==B_OK && receipt.completed==j.sequence
		&& receipt.submitted==j.sequence && receipt.openGeneration==serial);
	if (j.slot) {
		memset(file[674],0,read.size);
		assert(run(Read,read)==B_OK);
		const auto* words=reinterpret_cast<const uint32_t*>(file[674]);
		const auto seed=traced ? 0u:j.sequence>2 ? serial+uint32_t(j.sequence-2)*65536
			:cpuResources.full ? (serial==20?0u:65536u):serial;
		const bool flipped=!compact || !(j.sequence&1);
		for (unsigned i=0;i<3072;++i)
			assert(words[i]==((seed+i)^(flipped && i==1535 ? 0x9e3779b9u:0u)));
		if (compact) {
			uint8_t bytes[768]{};
			Transfer tx{bos[0].handle,0,0,sizeof(bytes),uintptr_t(bytes)};
			assert(run(Read,tx)==B_OK && !memcmp(bytes,j.objects[0].storage,sizeof(bytes)));
		}
	}
	assert(!api->releaseCompleted(api->cookie,wrong));
}
void closeClient(unsigned jobs) {
	assert(ended==jobs*(serial-19) && rejected==(jobs-1)*(serial-19));
	refuseScrub=true;
	assert(!owner.releaseGeneration(epoch,current)); // no peer loan after ack
	assert(NativeRcsFile::release(fd)==B_BUSY && fd && !paused && active->retained());
	{
		DisplayGuard guard;
		assert(!port.unbindOwner(*active,epoch,serial,[](const RcsIrisReturn&){ assert(false); }));
	}
	refuseScrub=false;
	assert(NativeRcsFile::release(fd)==B_OK && !fd && !active->retained());
	assert(scrubbed==serial-19 && !paused && !cleaning);
	assert(!api->ready(api->cookie,serial) && !api->releaseCompleted(api->cookie,current));
	for (auto a:areas) assert(!a);
	DisplayGuard guard;
	assert(!port.unbindOwner(*active,epoch+1,serial));
	assert(!port.unbindOwner(*active,epoch,serial+1));
	bool proof=false;
	assert(port.unbindOwner(*active,epoch,serial,[&](const RcsIrisReturn& receipt) {
		assert(!proof && receipt.epoch==epoch && receipt.serial==serial);
		assert(!active->provider() && port.reserved(api));
		proof=true;
	}) && proof);
	assert(!api->allowClient(api->cookie,19,epoch,serial));
}
}
}
