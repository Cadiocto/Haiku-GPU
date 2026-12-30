// SPDX-License-Identifier: MIT
// Both real gate implementations share a single host array. The UC
// registers, forcewake and retirement are deliberately simulated.
namespace gates=n150_gate;
static uint64_t table[128*512]{},baseline[512]{},token;
static n150_va_ticket bcs{};
static int opens;
static void initGate()
{
	constexpr uint64_t pa=0xa0000000,bytes=4800*1920,bar=0x90000000;
	n150_gate_backing back{1,{{0x7c800000,bytes}},{pa,0x10000000}};
	assert(gates::init(pa,bytes));
	gates::inheritGop(pa,bytes);
	assert(gates::mapped(true,1) && gates::mapped(false,2));
	assert(!gates::acquire(101,epoch,pa,bytes,1,2,&back,&token));
	assert(!gates::confirm(token,&back) && gates::bindGgtt(epoch,bar,192));
	assert(!gates::enter(token,false));
	gates::hostGgttPage=[](uint64_t pa,void** out)->int32_t {
		assert(pa==0x90808000 && !gates::canRemoveVa() && !gates::observePhysical(pa,4096));
		*out=table;
		return ++opens+2;
	};
	gates::hostClock=[]()->uint64_t {return 100;};
	gates::hostDrop=[](int32_t id)->int32_t {
		assert(gates::canRemoveVa());
		gates::removedGgttArea(id);
		return 0;
	};
	assert(gates::takeoverGgtt(epoch,bar,192,back.aperture,{0x7c000000,64u<<20},{0,bytes},23));
	for (unsigned i=7;i<512;++i) table[i]=1;
	const bool nonzero=getenv("N150_INACTIVE_GGTT_TEST")!=nullptr;
	for (unsigned i=485;i<511;++i)
		table[i]=nonzero ? UINT64_C(0x8000000000034000)+i*4096:0;
	// Inert stolen, local-memory and live words are never eligible.
	for (unsigned i=110;i<132;++i) table[i]=0x7c800000;
	for (unsigned i=140;i<162;++i) table[i]=2;
	table[511]=nonzero ? 0x4000:1;
	assert(gates::allocateGgtt(epoch,200,&bcs) && bcs.index==8);
	n150_vcs_ticket v{};
	auto& gate=gates::sVcsGrant;
	assert(!gate.claim(epoch,200,&v));
	void* cpu=nullptr;
	assert(gates::attachGgtt(&bcs,&cpu)==4 && opens==2 && cpu==table);
	assert(gates::controlGgtt(&bcs,N150_VA_CLAIM));
	assert(!gate.claim(epoch,200,&v));
	assert(!gates::leave(token,false));
	assert(!gates::present(101,epoch,token,2));
	assert(!gate.claim(epoch,200,&v) && !gates::enter(token,false));
	assert(!gate.claim(epoch,200,&v));
	for (unsigned j=0;j<7;++j) table[bcs.slots[j]]=0x1000001+j*4096;
	memcpy(baseline,table,sizeof(baseline));
	assert(!gate.claim(epoch,100,&v) && !gate.claim(epoch+1,200,&v));
	assert(!gate.claim(epoch,400101,&v));
	assert(!gates::enter(token,false) && !gate.claim(epoch,200,&v));
	assert(!gates::leave(token,false));
	n150_rcs_ticket r{};
	assert(gates::sRcsGrant.claim(epoch,200,&r) && !gate.claim(epoch,200,&v));
	assert(gates::sRcsGrant.release(&r));
	assert(gate.claim(epoch,200,&v) && v.base==0x1000000+485*4096);
	assert(!gates::sRcsGrant.claim(epoch,200,&r));
	assert(!gates::controlGgtt(&bcs,N150_VA_HOLDS));
	for (unsigned i=0;i<4;++i) {
		auto bad=v;
		if (i==0) ++bad.serial;
		if (i==1) ++bad.epoch;
		if (i==2) ++bad.reserved;
		if (i==3) bad.base-=4096;
		assert(!gate.install(&bad,0x2000000) && !gate.bound(&bad,0x2000000) && !gate.release(&bad));
	}
	for (auto bad:{UINT64_C(0),UINT64_C(1),gates::kHostLimit-5*4096,UINT64_C(0x7c000000),
			UINT64_C(0x1000000)})
		assert(!gate.install(&v,bad));
	assert(gate.install(&v,0x2000000) && !gate.install(&v,0x2000000));
	assert(gate.bound(&v,0x2000000) && !gate.bound(&v,0x2001000));
	for (unsigned i=0;i<512;++i) {
		const auto wanted=i>=485 && i<491 ? 0x2000001+(i-485)*4096:baseline[i];
		assert(table[i]==wanted);
		table[i]^=4096;
		assert(!gate.bound(&v,0x2000000) && !gate.release(&v));
		table[i]^=4096;
	}
	assert(gate.release(&v) && !gate.release(&v) && !memcmp(table,baseline,sizeof(baseline)));
	assert(gates::controlGgtt(&bcs,N150_VA_NEIGHBOURS));
}
static void finishGate(bool verbose=true)
{
	assert(!memcmp(table,baseline,sizeof(baseline)) && opens==2);
	n150_vcs_ticket t{};
	auto& gate=gates::sVcsGrant;
	assert(gate.claim(epoch,200,&t) && gate.install(&t,0x2000000));
	assert(!gates::leave(token,false));
	assert(!gate.bound(&t,0x2000000) && !gate.release(&t));
	gates::emergency();
	assert(!gates::enter(token,true) && !gate.bound(&t,0x2000000));
	assert(gates::detachGgtt(&bcs,4)<0 && gate.release(&t));
	for (unsigned i=0;i<7;++i) table[bcs.slots[i]]=bcs.original[i];
	assert(!gates::detachGgtt(&bcs,4) && !gates::leave(token,true));
	assert(gates::controlGgtt(&bcs,N150_VA_RETURN));
	assert(gates::finish(token)==N150_GATE_RETURNED_REVOKED && opens==2);
	if (verbose) puts("PASS desktop gate BCS7/RCS18/VCS6 mutually exclusive, 512 drifts, revocation, exact return");
}
static unsigned expectedEnters=7;
VcsParkLease cold()
{
	memset(regs,0,sizeof(vd0Pages[0]));
	regs[0x9c/4]=0x300;
	regs[0x29c/4]=8;
	return {&model,&storage,epoch,regs,
		[](void* p,uint64_t e){
			return p==&model && online(p,e);
		},
		[](void*,uint64_t e){
			assert(e==epoch && !model.pinned);
			model.pinned=true;
			++model.enters;
			return !gates::enter(token,false);
		},
		[](void*,uint64_t e){
			assert(e==epoch && model.pinned);
			model.pinned=false;
			++model.leaves;
			if (regs[0x550/4]==1 && !model.issued) {
				assert(regs[0x510/4]==(model.g.lrca()|0x11d) && regs[0x514/4]==(0x20000000|(model.expectedId<<5)));
				assert(model.enters==expectedEnters && !regs[0x518/4] && !regs[0x51c/4]);
				if (model.expectedRoot) {
					const auto* lrca=model.g.cpu+3*1024;
					assert((uint64_t(lrca[0x31])<<32|lrca[0x33])==model.expectedRoot);
					const auto stamp=model.expectedSerial>2046 ? model.expectedSerial:model.expectedId;
					assert(model.g.ring()[4]==stamp && model.g.ring()[35]==stamp);
					regs[0x550/4]=0; // the posted LOAD pulse is consumed
				}
				model.issued=true;
			}
			if (model.attached && model.stopped && !regs[0x80/4]) {
				assert(regs[0x9c/4]==0x300 && regs[0x38/4]==model.g.base);
				assert(regs[0x34/4]==176 && regs[0x30/4]==176 && !regs[0x3c/4]);
				assert(!regs[0x510/4] && !regs[0x514/4]);
				model.attached=false;
				++model.unbinds;
			}
			return !gates::leave(token,false);
		},
		[](void*){ return model.now; },
		[](void*,unsigned us){
			assert(us==5);
			model.now+=us;
			auto& mi=regs[0x9c/4];
			if (mi==0x01000000) {
				assert(model.pinned && !model.attached);
				const auto& t=gates::vcs::grant.ticket;
				model.g={reinterpret_cast<uint32_t*>(areas[L::Count].cpu),gates::vcs::grant.iova,t.base};
				assert(model.g.valid() && regs[0x80/4]==model.g.hwsp());
				assert(gates::sVcsGrant.bound(&t,model.g.iova));
				model.attached=true;
				mi=0x200;
			} else if (mi==0x01000100) {
				assert(model.pinned && model.attached && model.signaled);
				model.stopped=true;
				mi=0x300;
			} else {
				model.complete();
				if (fillVideo) fillVideo();
			}
		}};
}
