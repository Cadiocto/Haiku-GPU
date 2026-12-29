// SPDX-License-Identifier: MIT
// Exercise the real session entry points against a model platform. Only
// the simulated device writes pixels, sourced from an independent CPU decode.
static constexpr unsigned width=N150_TILE_WIDTH,height=N150_TILE_HEIGHT;
static inline FILE* referenceFile=nullptr;
static inline bool denied=false,revokeAfterCopy=false;
static inline uint8_t rows[width*height*3],scratch[width*height*3];
static inline renku_vld_request previousRead{};
static inline uint8_t priorPixels[width*height*3];
static inline unsigned repeats=0;
static void writeOutput(D& d)
{
	const auto& s=d.plan.spans[1];
	const auto* p=d.parser.plan();
	const unsigned row=width*((profile==RENKU_VP9_2 || profile==RENKU_AV1_MAIN10) ? 2:1);
	assert(p && s.id==L::Output && s.write && s.bytes>=p->surfaceBytes
		&& fread(rows,1,row*height*3/2,referenceFile)==row*height*3/2);
	auto* dst=areas[s.id].cpu+s.offset;
	memset(dst,0xca,s.bytes);
	// Inverse test mapping in 4K tile order, independent of the row walk.
	for (unsigned y=0;y<height+height/2;++y) {
		const unsigned line=y<height ? y:p->uvRows+y-height;
		for (unsigned x=0;x<row;x+=16) {
			const auto tile=(line>>5)*(p->pitch>>7)+(x>>7);
			const auto at=tile*4096+((x&127)<<5)+((line&31)<<4);
			const unsigned bytes=row-x<16 ? row-x:16;
			assert(at+bytes<=s.bytes);
			memcpy(dst+at,rows+y*row+x,bytes);
		}
	}
}
static bool retainFile(void* token,uint64_t owner,uint64_t context,uint64_t generation)
{
	if (revokeAfterCopy && !memcmp(rows,scratch,64)) denied=true;
	return token==&storage && owner==(UINT64_C(9)<<32) && context==(owner|1)
		&& generation==epoch && !denied;
}
static int fileDispatch(renku_vld_control& q,const Gen12Defaults& defaults)
{
	const auto& x=q.in;
	static D::Binding b{};
	if (x.op==RENKU_VLD_BIND) {
		assert(x.owner==(UINT64_C(9)<<32) && !x.context && !b.owner && !x.target && !x.sequence);
		b={x.owner,x.owner|1,epoch,x.profile,x.width,x.height,x.count,{}};
		memcpy(b.targets,reinterpret_cast<const void*>(x.address),x.bytes);
		profile=x.profile;
	}
	const bool av1=profile==RENKU_AV1_MAIN || profile==RENKU_AV1_MAIN10;
	const bool ten=profile==RENKU_AV1_MAIN10 || profile==RENKU_VP9_2;
	const unsigned bytes=width*height*3/(ten ? 1:2);
	static NativeTileSession file;
	if (x.op==RENKU_VLD_BIND) {
		const D::Policy policy{&storage,approve,2};
		const NativeTileFile::Access access{&storage,retainFile};
		auto bad=b;
		bad.targets[1]=bad.targets[0];
		assert(file.prepare(bad,policy,access)==B_BAD_VALUE);
		bad=b;
		bad.profile=RENKU_VP9_0|RENKU_AV1_MAIN;
		assert(file.prepare(bad,policy,access)==B_BAD_VALUE);
		assert(file.prepare(b,policy,access)==B_OK && !memcmp(&file.defaults,&defaults,sizeof(defaults)));
		assert(file.prepare(b,policy,access)==B_BUSY);
	}
	auto& d=*file.desktop;
	auto& queue=*file.queue;
	const auto address=uintptr_t(&q);
	if (x.op==RENKU_VLD_BIND) {
		walk=ten ? VtdAw::Four:VtdAw::Three;
		referenceFile=fopen("pixels.raw","rb");
		assert(referenceFile);
		begin();
		running=&queue;
		denied=true;
		assert(file.bind(storage,makeLease())==B_NOT_ALLOWED && !references);
		denied=false;
		assert(file.bind(storage,makeLease())==B_OK && references==1 && !queue.modelOnly);
		assert(file.bind(storage,makeLease())==B_NOT_ALLOWED && references==1);
		q.out={b.owner,b.context,0,0,RENKU_VLD_OK,0,0,0,0};
		return 0;
	}
	assert(x.owner==b.owner && x.context==b.context);
	if (x.op==RENKU_VLD_SUBMIT) {
		const auto now=model.now;
		model={};
		model.now=now;
		const uint64_t serial=(UINT64_C(0x110022)<<32)+x.sequence;
		auto copy=[](void* dst,uint64_t src,size_t n) {
			memcpy(dst,reinterpret_cast<const void*>(src),n);
			return true;
		};
		assert(file.submit(q,serial,!av1)==B_NOT_ALLOWED && !model.issued);
		auto failed=[](void*,uint64_t,size_t) { return false; };
		assert(file.snapshot(q,failed)==B_BAD_DATA && !model.issued && !q.out.result);
		auto bad=q;
		bad.in.address=UINT64_C(1)<<47;
		assert(file.snapshot(bad,copy)==B_BAD_DATA);
		assert(file.snapshot(q,copy)==B_OK && file.snapshot(q,copy)==B_BUSY);
		denied=true;
		assert(file.submit(q,serial,!av1)==B_NOT_ALLOWED && !model.issued);
		file.clear();
		denied=false;
		assert(file.snapshot(q,copy)==B_OK);
		bad=q;
		++bad.in.sequence;
		assert(file.submit(bad,serial,!av1)==B_BAD_VALUE && !model.issued);
		file.clear();
		assert(file.snapshot(q,copy)==B_OK);
		assert(file.submit(q,serial,!av1)==B_OK && model.issued && !model.signaled);
		file.clear();
		auto again=q;
		again.out={};
		assert(file.snapshot(again,copy)==B_OK && file.submit(again,serial+1,!av1)==B_BUSY);
		file.clear();
		if (previousRead.sequence) {
			again.in=previousRead;
			assert(file.read(again,address,scratch,bytes)==B_NOT_ALLOWED);
		}
		again.in={RENKU_VLD_ABI,sizeof(q),RENKU_VLD_WAIT,0,b.owner,b.context,x.sequence,
			0,0,0,0,x.target,0,0,0};
		assert(file.wait(again)==B_OK && again.out.result==RENKU_VLD_PENDING);
		again.out={};
		again.in.op=RENKU_VLD_READ;
		assert(file.read(again,address,scratch,bytes)==B_BUSY);
	} else if (x.op==RENKU_VLD_WAIT) {
		auto stale=q;
		stale.in.context++;
		assert(file.wait(stale)==B_NOT_ALLOWED && !model.signaled);
		const auto before=pixelSync;
		assert(file.wait(q)==B_OK && q.out.result==RENKU_VLD_VISIBLE);
		const auto size=d.plan.spans[1].bytes;
		assert(pixelSync==before+size && blankSync==size && d.blankBytes==size);
		auto* data=areas[L::DummyMv].cpu;
		assert(d.blank==data && size>=bytes);
		const auto span=d.plan.spans[3];
		data[size-1]=1;
		assert(!d.prepareBlank(span,size));
		data[size-1]=0;
		assert(!d.prepareBlank(span,size-4096));
		assert(d.prepareBlank(span,size) && blankSync==size);
		assert(model.signaled && model.stopped && !model.attached);
	} else if (x.op==RENKU_VLD_READ) {
		assert(x.bytes==bytes && x.address);
		if (x.sequence!=loads) {
			// A real FFmpeg display-only packet. No new WAIT, STOP or LOAD.
			// The consumer independently checks both planes against show.raw.
			assert(loads==6 && x.sequence && x.sequence<loads && x.target!=previousRead.target);
			const auto before=loads;
			assert(file.read(q,address,scratch,bytes)==B_OK && q.out.bytes==bytes && loads==before);
			memcpy(reinterpret_cast<void*>(x.address),scratch,bytes);
			memset(scratch,0,bytes);
			return 0;
		}
		auto invalid=q;
		invalid.in.bytes--;
		assert(file.read(invalid,address,scratch,bytes)==B_BAD_VALUE);
		invalid=q;
		invalid.in.address=address+sizeof(q)-1;
		assert(file.read(invalid,address,scratch,bytes)==B_BAD_VALUE);
		invalid.in.address=(UINT64_C(1)<<47)-bytes+1;
		assert(file.read(invalid,address,scratch,bytes)==B_BAD_VALUE);
		assert(file.read(q,address,scratch,bytes-1)==B_BAD_VALUE);
		assert(file.read(q,address,areas[L::Mv].cpu,bytes)==B_BAD_VALUE);
		denied=true;
		assert(file.read(q,address,scratch,bytes)==B_NOT_ALLOWED);
		denied=false;
		if (previousRead.sequence && x.target!=previousRead.target) {
			// A show-existing operation does not submit a new batch or
			// publish bytes belonging to the latest decode.
			auto old=q;
			old.in=previousRead;
			old.in.address=old.in.bytes=0;
			old.in.op=RENKU_VLD_WAIT;
			const auto origLoads=loads;
			assert(file.wait(old)==B_OK && old.out.result==RENKU_VLD_VISIBLE);
			for (unsigned i=0;i<2;++i) {
				old.out={};
				old.in=previousRead;
				assert(file.read(old,address,scratch,bytes)==B_OK && old.out.bytes==bytes);
				assert(!memcmp(scratch,priorPixels,bytes) && loads==origLoads);
				++repeats;
			}
			old.out={};
			old.in.target=x.target;
			assert(file.read(old,address,scratch,bytes)==B_NOT_ALLOWED);
			old.in=previousRead;
			unsigned index=0;
			while (index<R::slots && d.resident[index].target!=previousRead.target) ++index;
			assert(index<R::slots && index!=d.plan.slot);
			auto& oldTicket=d.resident[index];
			assert(oldTicket.sequence==previousRead.sequence);
			++oldTicket.sequence;
			assert(file.read(old,address,scratch,bytes)==B_NOT_ALLOWED);
			--oldTicket.sequence;
		}
		assert(file.read(q,address,scratch,bytes)==B_OK && q.out.bytes==bytes);
		assert(!memcmp(rows,scratch,bytes));
		memcpy(reinterpret_cast<void*>(x.address),scratch,bytes);
		memset(scratch,0,bytes);
		previousRead=x;
		memcpy(priorPixels,rows,bytes);
	} else {
		assert(x.op==RENKU_VLD_UNBIND && loads==6 && fgetc(referenceFile)==EOF && !fclose(referenceFile));
		referenceFile=nullptr;
		auto stale=q;
		stale.in=previousRead;
		if (ten) {
			assert(memcmp(rows,scratch,64));
			revokeAfterCopy=true;
			assert(file.read(stale,address,scratch,bytes)==B_BAD_DATA && !stale.out.bytes && denied);
			for (unsigned i=0;i<bytes;++i) assert(!scratch[i]);
			denied=revokeAfterCopy=false;
		} else {
			const auto& s=d.plan.spans[1];
			pool::changed=areas[L::Output].cpu+s.offset+s.bytes-4096;
			assert(file.read(stale,address,scratch,bytes)!=B_OK && !stale.out.bytes);
			pool::changed=nullptr;
		}
		assert(file.read(stale,address,scratch,bytes)==B_NOT_ALLOWED);
		regs[0x9c/4]^=0x100;
		assert(file.close()==B_BUSY && !storage.releasable());
		regs[0x9c/4]^=0x100;
		assert(file.close()==B_OK && file.close()==B_OK && !references && storage.releasable());
		assert(!d.blank && !d.blankBytes && blankSync && pixelSync>blankSync);
		VcsParkReturn proof{};
		assert(file.receipt(proof) && proof.valid(epoch) && proof.id==loads && repeats==10);
		assert(file.read(stale,address,scratch,bytes)==B_NOT_ALLOWED);
		auto successor=savedLease;
		successor.prediction=true;
		sequence::checkTerminal(successor,proof);
		printf("PASS tile session profile=%u retained_reads=%u loads=%u VCS=NOT_RUN\n",
			profile,repeats,loads);
		printf("PASS tile file zero_ref_wb_bytes=%llu avoided_clear_and_flush_bytes=%llu profile=%u VCS=NOT_RUN\n",
			(unsigned long long)blankSync,(unsigned long long)(blankSync*(loads-1)),profile);
		assert(!memcmp(&saved,&maps,sizeof(maps)) && gN150VideoEngine.info.ops(B_MODULE_UNINIT)==B_OK);
		active=false;
		assert(vtd.discard()==B_OK);
		dropped=true;
		assert(storage.discard()==B_OK);
		for (const auto& a:areas) assert(!a.cpu);
		q.out={b.owner,b.context,0,0,RENKU_VLD_OK,0,0,0,0};
	}
	return 0;
}
