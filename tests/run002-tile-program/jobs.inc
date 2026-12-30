// SPDX-License-Identifier: MIT
// Model VCS register reads, CSB movement and decoder-owned memory only.
// The real queue must supply tag, root, command stream, STOP and eviction.
using Queue=NativeTileQueue;
using Job=Gen12TileJob;
static inline Queue* running=nullptr;
static inline VcsParkLease savedLease{};
static inline unsigned jobWords=0,loads=0,writebacks=0;
static inline uint64_t completedSerial=0;
static inline uint8_t expectedByte[64]{};
static inline unsigned expectedTarget[64]{};
static inline unsigned faultMode=0;
static inline bool skipFirst=false,checkedSkip=false;
static inline Av1Table firstTable{};
static void completeJob()
{
	auto& j=*running;
	auto& d=j.d;
	auto& r=d.plan;
	assert(model.signaled && model.issued && !model.pinned && model.attached);
	const auto& t=j.identity;
	const auto* b=j.batch();
	const auto end=j.bytes/4;
	assert(end>11 && b[end-6]==0x13004083 && b[end-5]==R::stampVa && b[end-1]==0x05000000);
	memcpy(areas[L::Stamp].cpu,b+end-3,8);
	assert(*reinterpret_cast<uint64_t*>(areas[L::Stamp].cpu)==j.number);
	model.status()[0x104/4]=faultMode==1 ? 1:0;
	model.status()[0x108/4]=faultMode==2 ? (d.cdf ? 1u<<9:1u<<18):0;
	for (unsigned at:{1u,2u}) {
		const auto& s=r.spans[at];
		assert(s.write);
		areas[s.id].cpu[s.offset]=t.sequence;
	}
	if (referenceFile) writeOutput(d);
	if (d.cdf) {
		// The same nonzero value in both fields must fail too. Bit 16
		// is MBZ in STATUS and an inverted done signal in UNIT_DONE.
		if (faultMode==10)
			model.status()[0x104/4]=model.status()[0x108/4]=1u<<16;
		using C=n150_media::VcsContext;
		const auto sample=C::avpSample(model.status()[C::errors/4],model.status()[C::conceal/4]);
		assert(sample==(faultMode==1 ? C::AvpSample::Error:
			faultMode==2 ? C::AvpSample::Busy:faultMode==10 ? C::AvpSample::Invalid:C::AvpSample::Quiet));
		if (faultMode==8 || faultMode==9) {
			const auto& report=r.spans[r.count-2];
			assert(report.id==L::Output && report.va==r.pipe[176] && report.write);
			areas[L::Output].cpu[report.offset+(faultMode==8 ? 63:R::page-1)]=0x80;
		}
		const auto tile=d.cdf->updateTile();
		if (tile!=Av1Cdf::noUpdate && faultMode!=3) {
			auto after=*d.cdf->input();
			after.entries[6*32]=uint16_t(0x100+t.sequence);
			// Exercise partly written padding. Word 13 of line zero
			// is not a CDF in the Gen12 or the Mesa layout.
			after.entries[13]=0xffff;
			if (faultMode==7) after.entries[6*32]=0x8001;
			memcpy(j.entropy(true),&after,sizeof(after));
			if (faultMode==4) memset(j.entropy(true)+sizeof(after)-2,255,2);
		}
	} else {
		// Working image changed by the decoder before STOP.
		j.entropy(true)[22]=uint8_t(100+t.sequence);
	}
	if (faultMode==5) j.batch()[8]^=1;
	if (faultMode==6) areas[L::Nal].cpu[0]^=1;
}
static VcsParkLease makeLease()
{
	savedLease=cold();
	auto l=savedLease;
	l.prediction=true;
	l.leave=[](void* p,uint64_t e){
		if (regs[0x550/4]==1 && !model.issued) {
			auto& j=*running;
			assert(model.pinned && model.attached && regs[0x510/4]==(model.g.lrca()|0x11d));
			assert(regs[0x514/4]==(0x20000000|((loads+1)<<5)));
			const auto* r=model.g.ring();
			assert(r[4]==loads+1 && r[35]==loads+1 && r[18]==R::batchVa);
			assert(r[25]==(j.d.cdf ? 0x2b04u:0x2804u));
			assert(r[29]==(j.d.cdf ? 0x2b00u:0x2800u));
			const auto* ctx=model.g.cpu+3*1024;
			assert((uint64_t(ctx[0x31])<<32|ctx[0x33])==j.root);
			regs[0x550/4]=0;
			model.issued=true;
			++loads;
		}
		return savedLease.leave(p,e);
	};
	fillVideo=completeJob;
	return l;
}
static void independent(const Queue& j)
{
	const auto* b=j.batch();
	const auto& p=*j.d.parser.plan();
	const unsigned n=j.bytes/4;
	const bool av1=j.d.cdf;
	unsigned pos=0;
	const auto word=[&](uint32_t x){ assert(pos<n && b[pos++]==x); };
	const auto compare=[&](const uint32_t* q,unsigned count) {
		assert(pos+count<=n && !memcmp(b+pos,q,count*4));
		pos+=count;
	};
	const unsigned tiles=av1 ? 4:1;
	if (av1) {
		for (unsigned n=0;n<2;++n) { word(0x0e800000); word(0x03000100); }
		word(0x13000082); word(0); word(0); word(0);
		compare(Gen12Av1Wa::section1,16);
		auto& r=j.d.plan;
		assert(r.entropy>=10 && r.entropy+2<r.count);
		const auto* wa=&r.spans[r.entropy-5];
		word(0x718200ba);
		for (unsigned n=1;n<188;++n) {
			if (n==18) word(wa[2].va);
			else if (n==27) word(wa[0].va);
			else if (n==30) word(wa[4].va);
			else if (n==56) word(wa[3].va);
			else if (n==20 || n==29 || n==32 || n==58) word(6);
			else word(n>=62 ? r.pipe[n]:0);
		}
		word(0x71830004); word(wa[1].va); word(0);
		word(6); word(wa[1].va+4096); word(0);
		compare(Gen12Av1Wa::section2,99);
	}
	for (unsigned k=0;k<tiles;++k) {
		if (av1) {
			for (unsigned i=0;i<2;++i) { word(0x0e800000); word(0x03000100); }
			word(0x13000082); word(0); word(0); word(0); word(0x718a0001);
		} else {
			word(0x13000083); word(0); word(0); word(0); word(0);
			word(0x0e800000); word(0x03000100); word(0x738a0001);
		}
		word(1); word(0);
		for (unsigned i=0;i<p.modeWords;++i)
			word(p.mode[i]|((i==2 && j.wa) ? 0x40000:0));
		for (unsigned i=0;i<p.surfaces;++i) compare(p.surface[i],5);
		compare(j.d.plan.pipe,av1 ? 188:121);
		compare(p.indirect,av1 ? 6:29);
		if (av1) {
			compare(p.state.picture,51);
			mhw_vdbox_avp_g12_X::AVP_INTER_PRED_STATE_CMD inter;
			auto* out=reinterpret_cast<unsigned char*>(&inter);
			for (unsigned i=0;i<p.state.refs;++i) {
				const auto& ref=p.state.ref[i];
				const auto& h=j.past[ref.sequence-1];
				assert(h.ticket.target==ref.target);
				memcpy(out+4+i*8,h.hints,7);
			}
			if (p.state.picture[6]&(1<<7)) {
				const auto& a=j.past[p.state.ref[0].sequence-1];
				const auto& b2=j.past[p.state.ref[1].sequence-1];
				// Display-order stream has no backward references.
				inter.DW2.ActiveReferenceBitmaskForMotionFieldProjection=
					(a.inter && a.hints[6]!=p.state.ref[3].hint) | (b2.inter<<1);
			}
			assert(pos+15<=n && !memcmp(&inter,b+pos,sizeof(inter)));
			pos+=15;
			for (unsigned i=0;i<p.state.segmentCount;++i) compare(p.state.segments[i],4);
			compare(p.tiles.filter.words,15);
			compare(p.tiles.words+9*k,9);
		} else {
			compare(p.tiles.filter.words,p.tiles.filter.used);
			compare(p.state.picture,12);
			compare(p.tiles.words,3);
		}
	}
	word(av1 ? 0x718a0001:0x738a0001); word(0); word(4);
	word(0x77800000); word(av1 ? (1u<<20)|(1u<<5)|(1u<<4):0x10011);
	word(0x13004083); word(0x240000); word(0);
	word(uint32_t(j.number)); word(uint32_t(j.number>>32)); word(0x05000000);
	assert(pos==n);
	for (unsigned i=n;i<R::batchBytes/4;++i) assert(!b[i]);
	jobWords+=n;
}
static void run(Queue& j,const DecodeTicket& t)
{
	auto& d=j.d;
	running=&j;
	const uint64_t serial=(UINT64_C(0x110022)<<32)+t.sequence;
	const bool av1=d.cdf;
	auto stale=t;
	stale.context++;
	assert(!j.prepare(stale,serial,false) && !j.prepare(t,0,false));
	assert(j.prepare(t,serial,!av1) && !j.prepare(t,serial,false));
	assert(j.verify(t,serial) && !j.verify(t,serial+1) && !j.verify(stale,serial));
	independent(j);
	uint32_t* cmd=j.batch();
	for (unsigned i:{0u,10u,j.bytes/4-3,j.bytes/4-1,j.bytes/4,R::batchBytes/4-1}) {
		cmd[i]^=1;
		assert(!j.verify(t,serial));
		cmd[i]^=1;
	}
	for (auto* ptr:{areas[L::Nal].cpu,areas[L::Stamp].cpu,j.entropy(false)}) {
		*ptr^=1;
		assert(!j.verify(t,serial));
		*ptr^=1;
	}
	if (av1) {
		const auto* wa=&d.plan.spans[d.plan.entropy-5];
		for (unsigned i=0;i<2;++i) {
			auto* data=areas[wa[i].id].cpu+wa[i].offset;
			for (unsigned byte:{0u,wa[i].bytes-1}) {
				data[byte]^=1;
				assert(!j.verify(t,serial));
				data[byte]^=1;
			}
		}
		assert(j.verify(t,serial));
		const auto& report=d.plan.spans[d.plan.count-2];
		auto* guard=areas[L::Output].cpu+report.offset;
		for (unsigned i:{0u,63u,64u,R::page-1}) {
			guard[i]^=1;
			assert(!j.verify(t,serial));
			guard[i]^=1;
		}
		assert(j.verify(t,serial));
	}
	if (av1 && skipFirst && t.sequence==1) {
		assert(d.plan.updateTile==Av1Cdf::noUpdate && !j.entropy(true));
		assert(!d.plan.pipe[30] && !d.plan.pipe[31] && !d.plan.pipe[32]);
		assert(d.plan.segments==d.plan.entropy+2);
		firstTable=*d.cdf->input();
	} else if (av1) {
		j.entropy(true)[100]^=1;
		assert(!j.verify(t,serial));
		j.entropy(true)[100]^=1;
	}
	VcsRetirement receipt{j.tag(),serial,0,true,true,true};
	if (av1) {
		receipt.avpRoot=j.root;
		assert(!j.matches(receipt));
		receipt.avpStatus=0;
		assert(!j.matches(receipt));
		receipt.avpStatus=UINT32_MAX;
		receipt.avpUnitDone=0;
		assert(!j.matches(receipt));
		receipt.avpStatus=0;
		assert(!j.matches(receipt)); // stale zero pair without events
		const uint64_t id=(t.sequence-1)%2046+1;
		receipt.avpEvidence={t.epoch,serial,(UINT64_C(0x7ff)<<47)|(id<<15)|9,
			(id<<47)|(UINT64_C(0x7ff)<<15)|8,uint32_t(id),uint32_t(id),0};
		// All mutations preserve both quiet status values and the root.
		using A=VcsRetirement::Attribution;
		for (auto field:{&A::enter,&A::exit,&A::serial,&A::epoch}) {
			for (unsigned bit=0;bit<64;++bit) {
				auto bad=receipt;
				bad.avpEvidence.*field^=UINT64_C(1)<<bit;
				assert(!j.matches(bad));
			}
		}
		for (auto field:{&A::before,&A::after,&A::series}) {
			for (unsigned bit=0;bit<32;++bit) {
				auto bad=receipt;
				bad.avpEvidence.*field^=1u<<bit;
				assert(!j.matches(bad));
			}
		}
		auto next=receipt.avpEvidence;
		next.serial=next.before=next.after=uint32_t(id)+2046;
		next.series=1;
		assert(next.paired(t.epoch,next.serial));
		next.before=next.after=uint32_t(id);
		assert(!next.paired(t.epoch,next.serial));
		next.before=next.after=uint32_t(id)+4092;
		assert(!next.paired(t.epoch,next.serial));
	} else {
		receipt.hcpRoot=j.root;
		auto wrong=receipt;
		wrong.avpEvidence.epoch=t.epoch;
		assert(!j.matches(wrong));
	}
	assert(j.matches(receipt));
	receipt.idle=false;
	assert(!j.matches(receipt));
	receipt.idle=true;
	receipt.statusRead=false;
	assert(!j.matches(receipt));
	receipt.statusRead=true;
	receipt.serial++;
	assert(!j.matches(receipt));
	receipt.serial--;
	receipt.tag.target++;
	assert(!j.matches(receipt));
	receipt.tag=j.tag();
	auto& resultRoot=av1 ? receipt.avpRoot:receipt.hcpRoot;
	resultRoot+=4096;
	assert(!j.matches(receipt));
	resultRoot-=4096;
	for (unsigned bit=0;bit<32;++bit) {
		auto corrupt=receipt;
		corrupt.avpStatus=1u<<bit;
		assert(!j.matches(corrupt));
		corrupt=receipt;
		corrupt.avpUnitDone=1u<<bit;
		assert(!j.matches(corrupt));
	}
	if (t.sequence>1) {
		assert(completedSerial==serial-1);
		if (d.cdf) {
			const auto& p=d.parser.plan()->state;
			const unsigned primary=(p.picture[3]>>28)&7;
			if (primary<7) {
				const auto prev=p.ref[primary].sequence;
				assert(expectedTarget[prev]==p.ref[primary].target);
				assert(!d.cdf->input()->entries[13]);
				if (skipFirst && prev==1) {
					assert(!memcmp(&firstTable,d.cdf->input(),sizeof(firstTable)));
					checkedSkip=true;
				} else assert(d.cdf->input()->entries[6*32]==uint16_t(0x100+expectedByte[prev]));
				++writebacks;
			}
		} else {
			assert(j.entropy(false)[22]==uint8_t(100+t.sequence-1));
			++writebacks;
		}
	}
	const auto now=model.now;
	model={};
	model.now=now;
	j.modelOnly=false;
	assert(j.submit(t,serial)==B_NOT_ALLOWED && !model.issued && !d.jobActive);
	j.modelOnly=true;
	assert(j.submit(t,serial)==B_OK && model.issued && d.jobActive);
	assert(j.submit(t,serial)==B_NOT_ALLOWED && d.close()==B_BUSY);
	bool done=false;
	assert(j.poll(stale,serial,1000,done)==B_NOT_ALLOWED && !done);
	assert(j.poll(t,serial+1,1000,done)==B_NOT_ALLOWED && !done);
	assert(j.poll(t,serial,0,done)==B_OK && !done && !model.signaled);
	assert(j.poll(t,serial,5000000,done)==(faultMode ? B_BAD_DATA:B_OK));
	assert(done==!faultMode && model.signaled && model.stopped && !model.attached);
	assert(!d.jobActive && d.stoppedSerial==serial);
	assert(j.poll(t,serial,0,done)==B_NOT_ALLOWED && !done);
	j.modelOnly=false;
	if (faultMode) {
		assert(!d.enabled && !d.resident[d.plan.slot].sequence);
		return;
	}
	expectedTarget[t.sequence]=t.target;
	expectedByte[t.sequence]=uint8_t(t.sequence);
	completedSerial=serial;
}

// Worst-case packet sizes in the fixed desktop reservation. This deliberately
// tests packet construction, not a second media decode or a valid bitstream.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
static void bounds(D& d,const renku_vld_request& request,bool av1,bool ten)
{
	const auto* part=reinterpret_cast<const renku_vld_part*>(request.address);
	auto p=*d.parser.plan();
	Job::Projection projection{};
	const DecodeTicket frame{9ull<<32,(9ull<<32)|1,epoch,11,10};
	const unsigned refs[]={0,1,2,3,4,5,6};
	p.state.refs=av1 ? 7:3;
	for (unsigned i=0;i<p.state.refs;++i) p.state.ref[i]={i+1,i+1,uint8_t(i)};
	constexpr unsigned count=14*9;
	static_assert(maxTiles==127 && count==maxTiles-1); // 127 is prime and exceeds maxAxis.
	if (av1) {
		VADecPictureParameterBufferAV1 av;
		memcpy(&av,reinterpret_cast<const void*>(part[0].address),sizeof(av));
		av.frame_width_minus1=1919;
		av.frame_height_minus1=1087;
		av.seq_info_fields.fields.use_128x128_superblock=0;
		av.seq_info_fields.fields.enable_order_hint=1;
		av.order_hint_bits_minus_1=7;
		av.order_hint=3;
		av.pic_info_fields.bits.use_ref_frame_mvs=1;
		av.pic_info_fields.bits.uniform_tile_spacing_flag=0;
		av.pic_info_fields.bits.frame_type=1;
		av.tile_cols=14;
		av.tile_rows=9;
		memset(av.width_in_sbs_minus_1,0,sizeof(av.width_in_sbs_minus_1));
		memset(av.height_in_sbs_minus_1,0,sizeof(av.height_in_sbs_minus_1));
		av.context_update_tile_id=count-1;
		av.seg_info={};
		auto& f=av.seg_info.segment_info_fields.bits;
		f.enabled=f.update_data=f.update_map=1;
		VASliceParameterBufferAV1 tiles[count]{};
		for (unsigned i=0;i<count;++i) {
			auto& tile=tiles[i];
			tile.tile_row=i/14;
			tile.tile_column=i%14;
			tile.tg_start=tile.tg_end=i;
			tile.slice_data_size=i==count-1 ? L::maxNal-(count-1):1;
		}
		assert(p.tiles.avp(av,ten,tiles,count,L::maxNal) && p.state.avp(av));
		Job::History history[R::slots]{};
		for (unsigned i=0;i<7;++i) {
			auto& h=history[i];
			h.ticket={frame.owner,frame.context,frame.epoch,i+1,i+1};
			h.inter=true;
			h.hints[4]=i+1;
		}
		++history[6].ticket.epoch;
		assert(!projection.configure(p.state,frame,history));
		--history[6].ticket.epoch;
		assert(projection.configure(p.state,frame,history));
		assert(projection.words[2]==0x31000001 && projection.words[14]==7);
		history[0].hints[6]=3;
		history[4].inter=history[5].inter=false;
		assert(projection.configure(p.state,frame,history));
		assert(projection.words[2]==0x42030001);
	} else {
		VADecPictureParameterBufferVP9 vp;
		VASliceParameterBufferVP9 slice;
		memcpy(&vp,reinterpret_cast<const void*>(part[0].address),sizeof(vp));
		memcpy(&slice,reinterpret_cast<const void*>(part[1].address),sizeof(slice));
		vp.frame_width=1920;
		vp.frame_height=1088;
		vp.pic_fields.bits.frame_type=1;
		vp.pic_fields.bits.intra_only=0;
		vp.pic_fields.bits.segmentation_enabled=1;
		for (unsigned i=1;i<8;++i) slice.seg_param[i]=slice.seg_param[0];
		assert(p.tiles.filter.hcp(vp,slice,ten) && p.state.hcp(vp,{}));
		p.tiles.words[1]=L::maxNal-p.tiles.words[2];
	}
	p.layout(1920,1088,av1,ten,L::maxNal);
	R r{};
	assert(r.layout(d.pool,1,8,refs,p,av1,ten,1920,1088,frame.sequence) && r.job(d.pool));
	alignas(4096) static uint32_t big[R::batchBytes/4];
	const unsigned capacity=R::batchBytes/4,size=av1 ? 380*count+11+317:279;
	auto test=[&](unsigned n,bool verify){
		return Job::image(p,r,projection,frame.sequence,false,big,n,verify);
	};
	if (av1) {
		big[0]=0xdeadbeef;
		p.mode[2]|=1u<<3;
		assert(!test(capacity,false) && big[0]==0xdeadbeef);
		p.mode[2]&=~(1u<<3);
		p.mode[4]=1;
		assert(!test(capacity,false) && big[0]==0xdeadbeef);
		p.mode[4]=0;
	}
	assert(!test(size-1,false) && !test(capacity+1,false));
	assert(test(capacity,false)==size && big[size-1]==0x05000000 && !big[size]);
	assert(test(capacity,true)==size);
	big[size-12]^=1;
	assert(!test(capacity,true));
	big[size-12]^=1;
	assert(test(size,true)==size);
	p.layout(1920,1088,av1,ten,L::maxNal+1);
	assert(!r.layout(d.pool,1,8,refs,p,av1,ten,1920,1088,frame.sequence));
	printf("PASS packet limit %s %u-bit words=%u bytes=%u synthetic=1 VCS=NOT_RUN\n",
		av1 ? "av1":"vp9",ten ? 10:8,size,L::maxNal);
}
#pragma GCC diagnostic pop
