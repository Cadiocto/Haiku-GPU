// SPDX-License-Identifier: MIT
// Nested in the existing model so the private gate cannot escape a host
// test build. Feed the first output span from an independent CPU decode.
static constexpr unsigned width=N150_TILE_WIDTH,height=N150_TILE_HEIGHT;
static inline FILE* referenceFile=nullptr;
static inline bool denied=false,revokeAfterCopy=false;
static inline uint8_t rows[width*height*3],scratch[width*height*3];
static inline renku_vld_request previousRead{};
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
	static Av1Cdf c(b.owner,b.context,epoch,ten,defaults);
	static Vp9Probabilities v(b.owner,b.context,epoch,ten,defaults);
	static D d(b,{&storage,approve,2},av1 ? &c:nullptr,av1 ? nullptr:&v);
	static Queue queue(d);
	static NativeTileFile file(queue,{&storage,retainFile});
	const auto address=uintptr_t(&q);
	if (x.op==RENKU_VLD_BIND) {
		walk=ten ? VtdAw::Four:VtdAw::Three;
		referenceFile=fopen("pixels.raw","rb");
		assert(referenceFile);
		begin();
		running=&queue;
		assert(queue.start(storage,makeLease())==B_OK && references==1);
		q.out={b.owner,b.context,0,0,RENKU_VLD_OK,0,0,0,0};
		return 0;
	}
	assert(x.owner==b.owner && x.context==b.context);
	if (x.op==RENKU_VLD_SUBMIT) {
		const auto now=model.now;
		model={};
		model.now=now;
		const uint64_t serial=(UINT64_C(0x110022)<<32)+x.sequence;
		auto copy=[](void* dst,uint64_t src,unsigned n) {
			memcpy(dst,reinterpret_cast<const void*>(src),n);
			return true;
		};
		queue.modelOnly=false;
		assert(file.submit(q,serial,!av1,copy)==B_NOT_ALLOWED && !model.issued);
		queue.modelOnly=true;
		denied=true;
		assert(file.submit(q,serial,!av1,copy)==B_NOT_ALLOWED && !model.issued);
		denied=false;
		auto failed=[](void*,uint64_t,unsigned) { return false; };
		assert(file.submit(q,serial,!av1,failed)==B_BAD_DATA && !model.issued && !q.out.result);
		assert(file.submit(q,serial,!av1,copy)==B_OK && model.issued && !model.signaled);
		auto again=q;
		again.out={};
		assert(file.submit(again,serial+1,!av1,copy)==B_BUSY);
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
		assert(x.bytes==bytes && x.address && x.sequence==loads);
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
		assert(file.read(q,address,scratch,bytes)==B_OK && q.out.bytes==bytes);
		assert(!memcmp(rows,scratch,bytes));
		memcpy(reinterpret_cast<void*>(x.address),scratch,bytes);
		memset(scratch,0,bytes);
		previousRead=x;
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
