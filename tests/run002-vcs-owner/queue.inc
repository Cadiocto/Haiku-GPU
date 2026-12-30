// SPDX-License-Identifier: MIT
// UC register model only. The subject writes the five real ELSQ ports,
// interprets CSB/MFX data and STOP and withdraws its descriptor.
alignas(4096) uint32_t vd0Pages[2][1024];
uint32_t* regs=vd0Pages[0];
struct QueueModel {
	enum Case { Good, Error, Conceal, NoPre, NoDone, NoError, NoMbs, NoStop, BadStop,
		Tag, BadEngine, ExtraEvent, Tail, Stale, NoLoad, LostLoad, Slow, Wedged, Flush,
		RefuseBind, RefuseReturn, BadWithdrawal, DelayedStop, Count };
	Case scenario=Good;
	VcsGlobals g{};
	bool attached=false,pinned=false,issued=false,stopped=false,signaled=false,blocked=false;
	unsigned enters=0,leaves=0,pauses=0,unbinds=0;
	unsigned expectedId=1,breadcrumb=AvcBatch::slices+18;
	uint64_t expectedSerial=1,expectedRoot=0;
	int64_t now=500;
	uint32_t* status() { return reinterpret_cast<uint32_t*>(g.status()); }
	void complete()
	{
		assert(issued && !signaled && attached && !stopped && !pinned);
		signaled=true;
		const unsigned id=(regs[0x514/4]>>5)&0x7ff;
		auto* s=status();
		if (scenario!=NoPre) s[0x10c/4]=g.ring()[4];
		if (scenario!=NoDone) s[0x100/4]=g.ring()[35];
		if (scenario!=NoError) s[0x104/4]=scenario==Error ? 1:0x400;
		if (scenario!=NoMbs) s[0x108/4]=scenario==Conceal ? 12:0x30000;
		const uint64_t engine=scenario==BadEngine ? 0x18:8;
		g.status()[9]=(UINT64_C(0x7ff)<<47)|(uint64_t(id)<<15)|engine|1;
		g.status()[10]=(uint64_t(id+(scenario==Tag))<<47)|(UINT64_C(0x7ff)<<15)|engine;
		if (scenario==ExtraEvent) g.status()[11]=1;
		s[0xbc/4]=2;
		regs[0x3a0/4]=2;
		regs[0x234/4]=1;
		regs[0x38/4]=g.base;
		regs[0x34/4]=regs[0x30/4]=scenario==Tail ? 8:176;
		auto* w=reinterpret_cast<uint32_t*>(areas[L::Batch].cpu);
		const auto at=breadcrumb;
		memcpy(areas[L::Stamp].cpu,w+at+3,8);
	}
} model;
VcsPlatformLease platform()
{
	using M=QueueModel;
	return {&storage,epoch,regs,0x2000000,online,
		[](void*,uint64_t e){ return e==epoch && !model.attached; },
		[](void*,uint64_t e,const VcsGlobals& g) {
			assert(e==epoch && !model.attached && !model.pinned && g.base==0x2000000);
			model.attached=true;
			model.g=g;
			memset(regs,0,sizeof(vd0Pages[0]));
			regs[0x80/4]=g.hwsp();
			regs[0x29c/4]=8;
			regs[0x9c/4]=0x200;
			if (model.scenario==M::Stale) regs[0x51c/4]=1;
			const auto* r=g.ring();
			assert(r[0]==0x02800101 && r[1]==0x13044082 && r[2]==g.hwsp()+0x10c);
			assert(r[7]==0x4218 && r[11]==0x4218);
			assert(r[17]==0x18800101 && r[18]==0x201000 && !r[19]);
			assert(r[24]==0x12480002 && r[25]==0x800 && r[26]==g.hwsp()+0x104);
			assert(r[28]==0x12480002 && r[29]==0x868 && r[30]==g.hwsp()+0x108);
			assert(r[32]==0x13004002 && r[33]==g.hwsp()+0x104 && r[35]==model.expectedId);
			assert(r[44]==0x02800000 && !r[45]);
			const auto* lrca=g.cpu+3*1024;
			if (model.expectedRoot)
				assert((uint64_t(lrca[0x31])<<32|lrca[0x33])==model.expectedRoot);
			assert(lrca[2]==0x1c0244 && lrca[6]==0x1c0030 && lrca[7]==176
				&& lrca[9]==g.base && lrca[0x22]==0x1c03a8 && lrca[0x32]==0x1c0270);
			assert(g.cpu[4*1024+15]==0x4218 && g.cpu[5*1024]==0x05000000);
			return model.scenario!=M::RefuseBind;
		},
		[](void*,uint64_t e,const VcsGlobals& g){
			return e==epoch && model.attached && model.g.cpu==g.cpu && model.g.base==g.base;
		},
		[](void*,uint64_t e){
			assert(e==epoch && model.attached && !model.pinned);
			if (!model.blocked && model.enters==4 && (model.scenario==M::NoLoad
				|| model.scenario==M::BadWithdrawal)) {
				model.blocked=true;
				if (model.scenario==M::BadWithdrawal) regs[0x510/4]^=4096;
				return false;
			}
			model.pinned=true;
			++model.enters;
			return true;
		},
		[](void*,uint64_t e){
			assert(e==epoch && model.pinned);
			model.pinned=false;
			++model.leaves;
			if (model.scenario==M::Slow) model.now+=100000;
			if (regs[0x550/4]==1 && !model.issued) {
				assert(regs[0x510/4]==0x200211d && regs[0x514/4]==(0x20000000|(model.expectedId<<5)));
				assert(model.enters==5 && !regs[0x518/4] && !regs[0x51c/4]);
				model.issued=true;
				if (model.scenario==M::LostLoad) return false;
			}
			return true;
		},
		[](void*,uint64_t e){
			assert(e==epoch && !model.stopped && !model.pinned);
			assert((model.issued && model.signaled) || model.scenario==M::NoLoad);
			if (model.scenario==M::DelayedStop) model.now+=1000;
			if (model.scenario==M::NoStop) return false;
			model.stopped=true;
			regs[0x9c/4]=0x300;
			if (model.scenario==M::BadStop) model.status()[0x104/4]^=1;
			return true;
		},
		[](void*,uint64_t e,const VcsGlobals& g,const VcsEviction& proof){
			assert(e==epoch && model.attached && model.g.cpu==g.cpu && !model.pinned);
			assert(proof.loaded==model.issued && (!proof.loaded ||
				(proof.id==model.expectedId && proof.serial==model.expectedSerial
					&& proof.cursor==2 && proof.status==1)));
			if (model.expectedRoot) assert(storage.stamped(e,proof.serial));
			++model.unbinds;
			if (model.issued)
				assert(model.stopped && model.signaled && !regs[0x510/4] && !regs[0x514/4]);
			if (model.scenario==M::RefuseReturn) return false;
			model.attached=false;
			return true;
		},
		[](void*){ return model.now; },
		[](void*,unsigned us){
			assert(us==5);
			model.now+=us;
			if (!model.pauses++ && model.scenario!=M::Wedged) model.complete();
		}};
}
void exerciseQueue(NativeVcsBacking& b,const AvcMemory& image)
{
	using M=QueueModel;
	const auto root=image.object[L::Tables].iova;
	const auto va=uint32_t(0x201000);
	const auto size=uint32_t((AvcBatch::slices+18+6)*4);
	const VideoTag tag{1,2,3,4};
	L l{};
	assert(l.configure(144,48));
	AvcMemory next{};
	for (unsigned i=0;i<M::Count;++i) {
		// In this host-only fixture every trial receives a fresh UC model.
		// A quarantined hardware binding may never be reset in this way.
		evicted=true;
		assert(b.giveBack(epoch,retired)==B_OK);
		model={};
		model.scenario=M::Case(i);
		NativeVcsQueue queue;
		auto denied=platform();
		denied.epoch++;
		assert(!queue.prepare(b,denied).cookie);
		denied=platform();
		denied.stop=nullptr;
		assert(!queue.prepare(b,denied).cookie);
		auto q=queue.prepare(b,platform());
		assert(q.cookie && !queue.prepare(b,platform()).cookie && b.borrow(epoch,l,next)==B_OK);
		assert(q.enqueue(q.cookie,epoch,tag,1,root+4096,va,size)!=B_OK && !model.attached);
		assert(q.enqueue(q.cookie,epoch,tag,1,root,va,size+4)!=B_OK && !model.attached);
		const auto rc=q.enqueue(q.cookie,epoch,tag,1,root,va,size);
		assert(q.enqueue(q.cookie,epoch,tag,1,root,va,size)!=B_OK);
		if (i==M::Stale || i==M::NoLoad || i==M::Slow || i==M::RefuseBind) {
			assert(rc!=B_OK && !model.issued && q.park(q.cookie,epoch)==B_OK && model.unbinds==1);
			continue;
		}
		if (i==M::BadWithdrawal) {
			const auto low=regs[0x510/4];
			assert(rc!=B_OK && !model.issued && q.park(q.cookie,epoch)!=B_OK
				&& !model.unbinds && low && low==regs[0x510/4]);
			continue;
		}
		if (i==M::LostLoad) {
			assert(rc!=B_OK && model.issued && q.park(q.cookie,epoch)==B_BUSY && !model.unbinds);
			continue;
		}
		assert(rc==B_OK && model.issued && model.enters==5 && model.leaves==5);
		VcsRetirement out{};
		assert(q.poll(q.cookie,epoch,tag,2,0,out)!=B_OK);
		assert(q.poll(q.cookie,epoch,tag,1,0,out)==B_OK && !out.complete);
		if (i==M::Flush) {
			assert(q.park(q.cookie,epoch)==B_OK && model.signaled && model.unbinds==1);
			continue;
		}
		const auto wait=q.poll(q.cookie,epoch,tag,1,10000,out);
		if (i==M::DelayedStop) {
			assert(wait==B_OK && !out.complete && model.stopped);
			assert(q.poll(q.cookie,epoch,tag,1,10000,out)==B_OK && out.complete);
			assert(q.park(q.cookie,epoch)==B_OK && model.unbinds==1);
			continue;
		}
		if (i==M::Good || i==M::Error || i==M::Conceal || i==M::RefuseReturn) {
			const auto err=i==M::Error ? 1u:i==M::Conceal ? 12u<<16:0;
			assert(wait==B_OK && out.complete && out.idle && out.statusRead && out.mfxErrors==err);
			assert((q.park(q.cookie,epoch)==B_OK)==(i!=M::RefuseReturn) && model.unbinds==1);
			if (i==M::RefuseReturn) assert(q.park(q.cookie,epoch)!=B_OK && model.unbinds==1);
		} else {
			assert(!out.complete && (wait==B_OK)==(i==M::Tail || i==M::Wedged));
			assert(q.park(q.cookie,epoch)!=B_OK && !model.unbinds);
		}
		assert(model.enters==model.leaves && !model.pinned);
	}
	model={};
	printf("PASS Gen12 VCS0 submission cases=%u ELSQ=5 CSB=2 MFX=checked UC=model VCS=NOT_RUN\n",unsigned(M::Count));
}
