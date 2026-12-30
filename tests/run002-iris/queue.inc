// SPDX-License-Identifier: MIT
// Fake UC window. Only CPU RAM is allocated. The producer advances the
// CSB independently of the production readout and the fine-fence.
namespace {
NativeRcsIrisQueue irisQueue;
bool execution=false;
struct IrisWindow {
	alignas(4096) uint32_t regs[1024]{};
	alignas(4096) uint64_t hwsp[512]{};
	int64_t time=1;
	unsigned visits=0,fault=0;
	bool gate=false,pin=false,stopped=false,cut=false;
	Ticket ticket{};
	uint64_t serial=700;
	static IrisWindow& self(void* p) { return *static_cast<IrisWindow*>(p); }
	static bool mapped(void* p,uint64_t e,uint64_t grant,const Ticket& t,GgttSpan r,GgttSpan c,
		const DmaPage (&g)[kRcsGlobalPages],GgttSpan s,uint64_t bus) {
		auto& w=self(p);
		assert(w.gate && !w.cut);
		for (unsigned i=0;i<kRcsGlobalPages;++i)
			if (g[i].cpu!=pages[i].cpu || g[i].dma!=pages[i].dma) return false;
		return w.serial==grant && w.ticket.generation==t.generation && w.ticket.cookie==t.cookie
			&& w.ticket.sequence==t.sequence && e==epoch && r.offset==ring.offset
			&& c.offset==ctx.offset && s.offset==0x60000 && bus==0x40000000
			&& (w.fault!=1 || w.visits!=5);
	}
	RcsKernelBinding init(Ticket t) {
		assert(!gate && !pin);
		memset(regs,0,sizeof(regs));
		memset(hwsp,0,sizeof(hwsp));
		for (unsigned i=8;i<20;++i) hwsp[i]=UINT64_MAX;
		regs[0x9c/4]=0x200;
		regs[0x29c/4]=8;
		ticket=t;
		time=1;
		visits=fault=0;
		stopped=cut=false;
		return {this,regs,hwsp,{0x60000,4096},0x40000000,
			[](void* p)->uint64_t { assert(!self(p).gate); self(p).gate=true; return self(p).fault==14 ? self(p).serial:++self(p).serial; },
			[](void* p,uint64_t e){ return self(p).gate && e==self(p).serial; },
			[](void* p,uint64_t){ auto& w=self(p); assert(!w.pin && w.gate); ++w.visits; return w.pin=true; },
			[](void* p,uint64_t){ auto& w=self(p); assert(w.pin); w.pin=false; return true; },
			[](void* p,uint64_t){
				auto& w=self(p);
				assert(w.pin);
				if (w.visits==5) {
					if (w.fault==2) global[2][4]^=1;
					if (w.fault==3) data[0][1]^=1;
					if (w.fault==4) tables[0][0]^=1;
					if (w.fault==5) w.time=100;
				}
				return true;
			},
			[](void* p,uint64_t){
				auto& w=self(p);
				assert(!w.pin && !w.stopped);
				w.stopped=true;
				if (w.fault!=8) w.regs[0x9c/4]|=0x100;
				if (w.fault==9) w.hwsp[9]^=1;
				return true;
			},
			[](void* p,uint64_t){
				auto& w=self(p);
				assert(!w.pin && w.stopped && !w.cut && !w.regs[0x510/4] && !w.regs[0x514/4]);
				w.cut=true;
				return w.fault!=10;
			},
			[](void* p,uint64_t){
				auto& w=self(p);
				assert(!w.pin && w.gate && w.cut && owner.releasable());
				w.gate=false;
				return true;
			},
			[](void* p){ return self(p).time; },
			[](void* p,uint64_t,GgttSpan span){ self(p).regs[0x80/4]=span.offset; return true; }};
	}
	void retire(unsigned tag) {
		assert(gate && !pin && regs[0x550/4]==1 && regs[0x514/4]==tag<<5);
		regs[0x3a0/4]=(tag&1)?2:0x2002;
		regs[0x234/4]=1;
		regs[0x38/4]=ring.offset;
		regs[0x34/4]=regs[0x30/4]=24;
		regs[0x3c/4]=1;
		hwsp[9]=(UINT64_C(0x7ff)<<47)|(uint64_t(tag)<<15)|1;
		hwsp[10]=(uint64_t(tag)<<47)|(UINT64_C(0x7ff)<<15);
		reinterpret_cast<uint32_t*>(hwsp)[0xbc/4]=2;
	}
} engine;
}
static __attribute__((noinline)) void dispatchPair(const Ticket& t,unsigned tag,unsigned slot)
{
	auto io=engine.init(t);
	const Ticket wrong{t.generation,t.sequence,t.cookie+1};
	auto start=[&](RcsKernelBinding b,const Ticket& id){ return irisQueue.start(owner,id,b,IrisWindow::mapped,100); };
	assert(start(io,wrong)==Event::Refused && !engine.gate);
	auto alias=io;
	alias.statusDma=pages[1].dma;
	assert(start(alias,t)==Event::Refused && !engine.gate);
	alias=io;
	alias.hwsp=result[0];
	assert(start(alias,t)==Event::Refused && !engine.gate);
	const auto simulate=[&] {
		result[slot?5:1][0]=1;
		if (slot) reinterpret_cast<uint32_t*>(result[1])[1535]^=0x9e3779b9;
		engine.retire(tag);
	};
	for (unsigned fault=1;fault<=(tag==1?13u:14u);++fault) {
		const auto child=fork();
		assert(child>=0);
		if (!child) {
			engine.fault=fault;
			const auto began=start(io,t);
			if (fault<=5 || fault==14) assert(began==Event::Lost && !engine.regs[0x550/4]);
			else {
				assert(began==Event::Queued);
				simulate();
				if (fault==6) engine.time=100;
				if (fault==7) engine.hwsp[9]^=1;
				if (fault==11) result[slot?5:1][0]=0;
				if (fault==12) engine.regs[0x34/4]=16;
				if (fault==13) engine.time=0;
				if (fault==12) {
					assert(irisQueue.poll(t)==Event::Pending);
					engine.time=101;
				}
				assert(irisQueue.poll(t)==Event::Lost);
			}
			assert(irisQueue.retained() && !irisQueue.retired(epoch,t));
			assert(!owner.releasable() && !owner.restore(epoch,t) && !file[545][0]);
			assert(start(io,t)==Event::Refused);
			_exit(0);
		}
		int code=0;
		assert(waitpid(child,&code,0)==child && WIFEXITED(code) && !WEXITSTATUS(code));
	}
	assert(start(io,t)==Event::Queued && irisQueue.retained());
	assert(irisQueue.poll(wrong)==Event::Refused && irisQueue.poll(t)==Event::Pending);
	assert(!irisQueue.retired(epoch,t) && !owner.restore(epoch,t));
	simulate();
	assert(!owner.restore(epoch,t) && irisQueue.poll(t)==Event::Completed);
	assert(irisQueue.retired(epoch,t) && !irisQueue.retired(epoch,wrong));
	assert(!irisQueue.retained() && irisQueue.poll(t)==Event::Refused && !engine.gate);
}
