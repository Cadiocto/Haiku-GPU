// SPDX-License-Identifier: MIT
// Use real window, RCS and cache code with in-memory page tables, fake
// kernel pages and a distinct engine status page. No device file or GPU.
#include "NativeRcsDesktop.h"
namespace {
namespace win {
int64_t nowUs=1;
bool client=false,use=false,held=false,bound=false,pinned=false,stopped=false,allocated=false;
alignas(4096) uint64_t area[NativeRcsBacking::pages][512]{};
alignas(4096) uint32_t regs[1024]{};
uint64_t entries[512]{},serial=800;
unsigned maps=0,sets=0,clears=0;
constexpr uint64_t pa=0x8000000,bus=0x9000000,base=8*kLeaseWindow;
NativeRcsBacking globals;
NativeRcsDesktop desktop;
constexpr GgttSpan screen{0x300000,0x100000};
bool active(void*) { return allocated && attached; }
bool reserve(void*,uint64_t physical,uint64_t& va,bool writable)
{
	assert(!attached && allocated && maps<34 && physical==pa+4096*maps);
	assert(writable==(!maps || maps==15 || maps==16 || maps>=18));
	va=bus+4096*maps++;
	return appendVtdPrivate(plan,va,physical,writable?VtdAccess::ReadWrite:VtdAccess::Read);
}
bool reject(void*) { assert(false); return false; }
const DmaOwner dma{&plan,reject,nullptr,reject,active,reject,reserve};
bool owns(const n150_rcs_ticket* t,bool)
{
	return held && t->epoch==epoch && t->serial==serial && t->index==8;
}
const n150_rcs_grant gate{1,sizeof(n150_rcs_grant),
	[](uint64_t e,uint64_t until,n150_rcs_ticket* out) {
		assert(e==epoch && until==(client ? uint64_t(nowUs+350000):100u) && !held && !bound);
		out->epoch=e;
		out->serial=++serial;
		out->index=8;
		out->slots[0]=23;
		out->slots[1]=27;
		for (unsigned i=0;i<16;++i) out->slots[i+2]=128+i;
		return held=true;
	},owns,[](const n150_rcs_ticket* t,unsigned i,uint64_t* out,bool recovery) {
		assert(i<512 && owns(t,recovery));
		*out=entries[i];
		return true;
	},[](const n150_rcs_ticket* t,unsigned i,uint64_t v) {
		assert(i<512 && !bound && !pinned && owns(t,!v));
		assert(i==23 || i==27 || (i>=128 && i<144));
		if (v) { assert(entries[i]==0); ++sets; }
		else { assert(entries[i]); ++clears; }
		entries[i]=v;
		return true;
	},owns,[](const n150_rcs_ticket* t) {
		assert(owns(t,true) && !bound && !pinned && sets==clears);
		for (auto word:entries) assert(!word);
		held=false;
		return true;
	}};
bool quiet(void*,uint64_t e) { return e==epoch && !bound; }
const RcsPlatformLease platform{&globals,regs,
	[](void*,uint64_t e){ return active(nullptr) && e==epoch; },
	[](void*,uint64_t){ assert(!pinned && bound); return pinned=true; },
	[](void*,uint64_t){ assert(pinned && bound); pinned=false; return true; },
	[](void*,uint64_t e,GgttSpan status){
		assert(e==epoch && held && !bound && !pinned && status.offset==base+27*4096);
		assert(entries[27]==(bus|1) && entries[23]==((bus+17*4096)|1));
		for (unsigned i=0;i<16;++i) assert(entries[128+i]==((bus+(18+i)*4096)|1));
		regs[0x80/4]=status.offset;
		regs[0x9c/4]=0x200;
		regs[0x29c/4]=8;
		stopped=false;
		return bound=true;
	},[](void*,uint64_t){
		assert(bound && !pinned && !stopped);
		regs[0x9c/4]|=0x100;
		return stopped=true;
	},[](void*,uint64_t){
		assert(stopped && bound && !pinned && !regs[0x510/4] && !regs[0x514/4]);
		bound=false;
		memset(regs,0,sizeof(regs));
		return true;
	},[](void*)->int64_t { return nowUs; }};
void complete(unsigned slot,unsigned tag,uint64_t fine=1)
{
	result[slot?5:1][0]=fine;
	if (slot) reinterpret_cast<uint32_t*>(result[1])[1535]^=0x9e3779b9;
	regs[0x3a0/4]=(tag&1)?2:0x2002;
	regs[0x234/4]=1;
	regs[0x38/4]=base+23*4096;
	regs[0x34/4]=regs[0x30/4]=24;
	regs[0x3c/4]=1;
	area[0][9]=(UINT64_C(0x7ff)<<47)|(uint64_t(tag)<<15)|1;
	area[0][10]=(uint64_t(tag)<<47)|(UINT64_C(0x7ff)<<15);
	reinterpret_cast<uint32_t*>(area[0])[0xbc/4]=2;
}
void frame(const Job& job,const Ticket& t,RcsIrisProgram program,unsigned tag,bool setupOnly=false)
{
	auto send=[&](RcsIrisProgram ref) {
		return desktop.submitIris(globals,owner,gate,platform,quiet,screen,nullptr,0,
			profile,job,t,ref,100);
	};
	if (job.slot && !setupOnly) {
		assert(send({})==Event::Refused && owner.releasable());
		assert(desktop.close() && !held && !bound && !regs[0x550/4]);
	}
	assert(send(program)==Event::Queued && bound && !desktop.close());
	assert(regs[0x550/4]==1 && regs[0x514/4]==tag<<5);
	assert(desktop.pollIris(t)==Event::Pending && !desktop.retiredIris(epoch,t));
	complete(setupOnly ? 0:job.slot,tag);
	assert(desktop.pollIris(t)==Event::Completed && desktop.retiredIris(epoch,t));
	assert(!bound && stopped && held && sets==clears && desktop.close() && !held);
	assert(owner.releasable() && globals.releasable());
}
}
}
