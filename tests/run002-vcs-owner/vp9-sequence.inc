// SPDX-License-Identifier: MIT
// Two 8-frame HEVC files on the same real continuation and MMIO model.
// Re-use the first IDR for each LOAD so the work here is independent of
// the kernel probes' IPP bindings. All displayed pixels are synthetic.
static void hevcFile(n150_copy::CandidateEngineOwner& owner,VcsContinuation& chain,
	uint32_t worker,bool ten)
{
	static constexpr uint8_t idr8[]={
		0x28,0x01,0xac,0x1a,0xe0,0xa5,0x1c,0x73,0xff,0x49,0x48,0xff,0xff,0xfb,0x6e,0x8f,
		0xa1,0xfe,0xd2,0xce,0xab,0x31,0x3f,0x9d,0x1d,0x74,0xbf,0xe6,0xa4,0xbf,0xff,0xf9,
		0xcd,0xb3,0x8f,0xf0,0x20,0x10,0xff,0x3a,0x5c,0x86,0x33,0x6d,0x1e,0xea,0x5b,0xfa,
		0xc0,0x88,0x8a,0x61,0x15,0xe9,0xcc,0x4a,0x5e,0xc5,0x04,0x4a,0x7e,0x15,0x69,0x0c,
		0x96,0x9c,0x2f,0x17,0xeb,0xcf,0xda,0x6c,0x49,0x57,0x5b,0xb3,0xf4,0x84,0xb6,0x17,
		0xab,0x52,0xd0,0x2f,0xd3,0x1a,0xab,0x4c,0x90,0x43,0x39,0x26,0xb5,0x45,0x66,0x7d,
		0x8b,0x48,0xbf,0xe7,0x24,0xad,0x05,0x40,0xf3,0xe6,0x3b,0x83,0xc0,0x29,0xa0
	};
	static constexpr uint8_t idr10[]={
		0x28,0x01,0xac,0x15,0xe0,0x98,0x94,0x69,0xfe,0x4d,0x3f,0xff,0xff,0x94,0x93,0xf7,
		0xff,0xd1,0xa7,0x0e,0xca,0xbf,0x9d,0x95,0xf7,0xdf,0xe0,0x24,0x87,0xff,0xf3,0x91,
		0x2a,0x8f,0xda,0xf5,0x51,0x73,0xcc,0x26,0xfc,0x81,0x5f,0x3f,0xc8,0xa6,0x00,0x1f,
		0xe0
	};
	const uint32_t profile=ten ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN;
	const uint64_t id=uint64_t(worker)<<32;
	const HevcHcp::Binding binding{id,id|1,epoch,0,profile,128,80,3,{22,21,20}};
	uint8_t arena[256]{},pic[604]{},slice[264]{};
	HevcHcp parser(binding,arena,sizeof(arena));
	const auto* payload=ten ? idr10:idr8;
	const unsigned bytes=ten ? sizeof(idr10):sizeof(idr8);
	for (unsigned i=1;i<=15;++i) {
		memset(pic+28*i,255,4);
		pic[28*i+8]=1;
	}
	pic[448]=128;
	pic[450]=80;
	pic[452]=0x81;
	pic[453]=1;
	pic[454]=3;
	pic[456]=2;
	pic[457]=pic[458]=ten ? 2:0;
	pic[459]=pic[460]=255;
	pic[462]=pic[464]=3;
	pic[465]=253;
	pic[556]=pic[560]=4;
	pic[557]=56;
	slice[0]=bytes;
	slice[12]=5;
	memset(slice+20,255,30);
	slice[52]=9;
	slice[53]=48;
	slice[56]=255;
	slice[59]=ten ? 235:230;
	const renku_vld_part parts[]={{uintptr_t(pic),0,sizeof(pic)},{uintptr_t(slice),4,sizeof(slice)},
		{uintptr_t(payload),5,bytes}};
	high=ten;
	auto l=peerModel;
	l.leave=originalLeave;
	l.vd0=owner.pausePeer(epoch,2);
	l.prediction=true;
	l.continuation=&chain;
	NativeHevcDesktop desktop(parser,{&owner,[](void* p,uint64_t e,uint32_t m,bool wa){
		return NativeHcpPolicy::retained(*static_cast<CandidateEngineOwner*>(p),e,m,wa);
	},false});
	assert(desktop.start(storage,l)==B_OK);
	for (unsigned i=0;i<8;++i) {
		frame=i%3;
		pic[0]=binding.targets[frame];
		const renku_vld_control q{{RENKU_VLD_ABI,sizeof(q),RENKU_VLD_SUBMIT,0,
			id,id|1,i+1,0,profile,0,0,pic[0],uintptr_t(parts),3,
			uint32_t(sizeof(pic)+sizeof(slice)+bytes)},{}};
		assert(parser.stage(q,epoch,[](void* dst,uint64_t src,size_t size){
			memcpy(dst,reinterpret_cast<const void*>(src),size);
			return true;
		})==HevcHcp::Result::Staged);
		const auto time=model.now;
		model={};
		model.now=time;
		model.expectedSerial=model.expectedId=++submitted;
		model.expectedRoot=root0+frame*budget.tables;
		expectedEnters=7;
		model.breadcrumb=HevcBatch::idrWords-6;
		assert(desktop.submit(submitted)==B_OK);
		VideoCompletion result{};
		const VideoTag t{id,id|1,i+1,pic[0]};
		assert(desktop.wait(t,250000000,result)==B_OK && result.tag.equals(t)
			&& result.result==RENKU_VLD_VISIBLE);
	}
	VcsParkReturn proof{};
	assert(desktop.close()==B_OK && desktop.receipt(proof) && proof.newer(owner.previous));
	owner.expected=submitted;
	assert(owner.resumePeer(epoch,2,&proof) && chain.returned(proof) && chain.ready(epoch));
}
#ifdef N150_TILE_OWNER_TEST
static bool avpModel=false;
#endif
static void vp9Output()
{
	using R=n150_tiles::Gen12TileResources;
	assert(model.signaled && model.issued && !model.pinned && frame<3);
#ifdef N150_TILE_OWNER_TEST
	if (avpModel) {
		assert(model.g.ring()[25]==0x2b04 && model.g.ring()[29]==0x2b00);
		model.status()[0x104/4]=scenario==AvpStatusMbz ? 4:scenario==AvpError ? 2:0;
		model.status()[0x108/4]=scenario==AvpUnitMbz ? 1:scenario==AvpBusy ? 1u<<9:0;
	} else
#endif
	{
		assert(model.g.ring()[25]==0x2804 && model.g.ring()[29]==0x2800);
		model.status()[0x104/4]=scenario==Vp9Cabac ? 1:2;
		model.status()[0x108/4]=scenario==Vp9Dec ? (1u<<18):1;
	}
	auto* batch=reinterpret_cast<uint32_t*>(areas[L::DummyMv].cpu
		+budget.picture+budget.mv-R::batchBytes);
	unsigned at=0;
	while (at+6<=R::batchBytes/4 && !(batch[at]==0x13004083 && batch[at+1]==R::stampVa
		&& batch[at+5]==0x05000000)) ++at;
	assert(at+6<=R::batchBytes/4 && batch[at+3]==submitted && !batch[at+4]);
	memcpy(areas[L::Stamp].cpu,batch+at+3,8);
	HevcStorage s{};
	assert(HevcStorage::plan(128,80,high ? 10:8,6,s));
	auto* out=areas[L::Output].cpu+frame*R::round(s.surfaceBytes);
	for (unsigned p=0;p<2;++p) {
		auto* plane=out+(p ? s.pitch*s.uvRows:0);
		for (unsigned y=0;y<(80u>>p);++y) {
			for (unsigned x=0;x<128;++x) {
				const bool red=x/32==frame;
				const unsigned v=p ? (x%2 ? (red ? 240:110):(red ? 90:240)):(red ? 81:41);
				const unsigned byte=x*(high ? 2:1);
				const unsigned off=y/32*s.pitch*32+(byte/16)*512+y%32*16+byte%16;
				plane[off]=high ? 0:v;
				if (high) plane[off+1]=v;
			}
		}
	}
#ifdef N150_TILE_OWNER_TEST
	if (avpModel) {
		assert(batch[8]==0x718a0001 && batch[24]==0x718200ba && batch[316]==0x00100030);
		static n150_tiles::Gen12Defaults defaults{};
		assert(n150_tiles::loadNativeTileDefaults(defaults));
		const auto offset=R::slots*R::round(s.surfaceBytes)+7*4096;
		if (scenario!=AvpNoCdf)
			memcpy(areas[L::Output].cpu+offset,&defaults.cdf[0],sizeof(defaults.cdf[0]));
		if (scenario==AvpY) out[15]^=1;
		if (scenario==AvpUv && high) out[s.pitch*s.uvRows+14]^=1;
		if (scenario==AvpRetained && frame==1) areas[L::Output].cpu[9]^=1;
	}
#endif
	if (scenario==Vp9Y) out[15]^=1;
	if (scenario==Vp9Uv && high) out[s.pitch*s.uvRows+14]^=1;
	if (scenario==Vp9Retained && frame==1) areas[L::Output].cpu[9]^=1;
}
static bool vp9Observe(void* p,uint64_t e)
{
	if (regs[0x550/4]==1 && !model.issued) {
		model.expectedSerial=model.expectedId=++submitted;
		model.expectedRoot=root0+frame*budget.tables;
		// Pin counts include the preceding public read plus the retained
		// reference read starting with the second inter frame.
		expectedEnters=frame ? (frame==1 ? 28:30):(high ? 34:19);
#ifdef N150_TILE_OWNER_TEST
		if (avpModel) expectedEnters=frame ? (frame==1 ? 27:31):(high ? 35:34);
#endif
	}
	const bool result=originalLeave(p,e);
	if (!model.attached && model.stopped && model.issued) {
		assert(model.signaled && model.unbinds==1 && !model.pinned);
		const auto time=model.now;
		model={};
		model.now=time;
		++frame;
	}
	return result;
}
#ifdef N150_TILE_OWNER_TEST
static void testAvp(n150_copy::CandidateEngineOwner& owner,VcsContinuation& chain,uint32_t file)
{
	assert(chain.ready(epoch) && chain.last()==47 && submitted==47);
	avpModel=true;
	for (unsigned depth=0;depth<2;++depth) {
		high=depth;
		frame=0;
		const auto mode=high ? RENKU_AV1_MAIN10:RENKU_AV1_MAIN;
		const auto base=submitted;
		auto l=peerModel;
		l.vd0=owner.pausePeer(epoch,2);
		l.prediction=true;
		l.continuation=&chain;
		NativeAv1Probe denied(epoch,file,mode,{});
		VcsParkReturn proof{};
		assert(denied.start(storage,l)==B_NOT_ALLOWED && denied.close(proof)==B_OK && !proof.epoch);
		NativeHevcDesktop::Policy modelPolicy{&owner,[](void* p,uint64_t e,uint32_t profile,bool wa){
			return !wa && e==epoch && profile==(high ? RENKU_AV1_MAIN10:RENKU_AV1_MAIN)
				&& static_cast<n150_copy::CandidateEngineOwner*>(p)->peerHeld(e,2);
		},false};
		auto* job=new NativeAv1Probe(epoch,file,mode,modelPolicy);
		assert(job->start(storage,l)==B_OK && !chain.ready(epoch));
		for (unsigned i=0;i<3;++i) {
			const auto rc=job->step();
			assert(frame==i+1 && submitted==base+frame);
			assert(!model.pinned && !model.attached && !gates::vcs::grant.ticket.serial);
			if (scenario!=AvpGood && (scenario!=AvpUv || high) && (scenario!=AvpRetained || i==1)) {
				assert(rc!=B_OK && job->frames()==i && job->step()==B_NOT_ALLOWED);
				assert(job->close(proof)==B_OK && proof.newer(owner.previous) && !references);
				assert(!job->acknowledge(proof) && !chain.ready(epoch) && !chain.returned(proof));
				delete job;
				puts("PASS AVP rejects corrupt status, unconfirmed CDF or mismatched surface, VCS=NOT_RUN");
				return;
			}
			assert(rc==B_OK && job->frames()==frame && !job->yErrors() && !job->uvErrors());
		}
		assert(job->step()==B_NOT_ALLOWED && job->close(proof)==B_OK);
		assert(!references && proof.newer(owner.previous) && !job->acknowledge(owner.previous));
		owner.expected=submitted;
		assert(owner.resumePeer(epoch,2,&proof) && job->acknowledge(proof));
		assert(!job->acknowledge(proof) && chain.ready(epoch) && chain.last()==submitted);
		delete job;
	}
	puts("PASS AVP 8/10 protected key+inter+inter, independent status and read handoff, model only");
}
#endif
static void publishVp9(n150_copy::CandidateEngineOwner& owner,VcsContinuation& chain,
	MediaReference& board,NativeHcpQualification& hevc,uint64_t pub,uint32_t file,uint32_t worker)
{
	constexpr uint32_t both=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
	for (unsigned i=1;i<=2;++i) {
		assert(issuer.delegate(pub,18,epoch,worker+i,both,3840,2160));
		hevcFile(owner,chain,worker+i,i==2);
		assert(issuer.revoke(worker+i) && issuer.drained() && chain.last()==25+i*8);
	}
	assert(submitted==41 && !owner.paused() && !references);
	const auto time=model.now;
	model={};
	model.now=time;
	fillVideo=vp9Output;
	peerModel.leave=vp9Observe;
	NativeVp9Qualification q;
	const auto attempt=[&](){return issuer.publishVp9(board,q,hevc,chain,epoch,file,worker+2);};
	assert(!attempt() && issuer.owns(board) && !q.pending() && !q.blocked());
	for (unsigned depth=0;depth<2;++depth) {
		high=depth;
		frame=0;
		const auto mode=high ? RENKU_VP9_2:RENKU_VP9_0;
		const uint64_t before=23+depth;
		const auto run=[&](uint32_t profile){
			return q.run(owner,chain,pub,epoch,file,before,profile,
				[](void*){return peerModel.clockUs(peerModel.cookie);},
				[](void*,unsigned us){peerModel.pauseUs(peerModel.cookie,us);});
		};
		assert(run(high ? RENKU_VP9_0:RENKU_VP9_2)==B_NOT_ALLOWED && run(RENKU_AV1_MAIN)==B_NOT_ALLOWED);
		const bool bad=scenario==Vp9Y || scenario==Vp9Cabac || scenario==Vp9Dec
			|| (scenario==Vp9Uv && high);
		owner.expected=submitted+(bad ? 1:scenario==Vp9Retained ? 2:3);
		owner.fail=scenario==Vp9Return;
		owner.invalid=scenario==Vp9BadBoard || (scenario==Vp9FirstSkip && high);
		owner.decline=scenario==Vp9NoPause;
		const auto rc=run(mode);
		assert(!attempt() && issuer.owns(board) && board.profiles==1560);
		if (owner.decline || owner.invalid) {
			assert(rc==B_NOT_SUPPORTED && !q.uncertain() && !q.pending() && !owner.paused());
			assert(!frame && submitted==41u+depth*3 && chain.ready(epoch) && !references);
			const auto snapshot=[&](){return q.coldRefusal(owner,epoch,rc,mode,chain.last());};
			assert(!snapshot());
			owner.invalid=0; // the existing board is available again, no second probe
			const bool cold=scenario==Vp9BadBoard;
			assert(snapshot()==cold && q.blocked()!=cold && !q.pending());
			assert(!q.coldRefusal(owner,epoch,B_BUSY,mode,chain.last())
				&& !q.coldRefusal(owner,epoch,rc,mode,chain.last()+1)
				&& !q.coldRefusal(owner,epoch,rc,RENKU_VP9_2,chain.last())
				&& !q.coldRefusal(owner,epoch+1,rc,mode,chain.last()));
			assert(chain.ready(epoch) && chain.last()==submitted && issuer.owns(board));
			printf("PASS Vp9 unstarted depth=%u stopped=%u cold=%u no new profile\n",
				depth,submitted,unsigned(cold));
			return;
		}
		assert(q.blocked() && run(mode)==B_NOT_ALLOWED);
		if (owner.fail) {
			assert(rc==B_BUSY && q.uncertain() && owner.paused() && !q.pending());
			puts("PASS VP9 failed handoff retains instance, no publication");
			return;
		}
		assert(!q.uncertain() && !owner.paused() && !references);
		if (bad || scenario==Vp9Retained) {
			assert(rc==B_BAD_DATA && !q.pending() && !chain.ready(epoch) && frame==(bad ? 1u:2u));
			puts("PASS VP9 corrupt depth, prior resident or HCP status rejected");
			return;
		}
		assert(rc==B_OK && q.pending() && frame==3 && q.current()==unsigned(mode)
			&& q.last()==submitted && submitted==44+depth*3 && chain.last()==submitted);
		if (scenario==Vp9WrongResume) {
			assert(!q.resume(owner,chain,pub,epoch,file,before+2) && !q.pending());
			assert(!q.resume(owner,chain,pub,epoch,file,before+1) && !attempt() && q.blocked());
			puts("PASS VP9 skipped BCS completion never authorizes second depth");
			return;
		}
		assert(q.resume(owner,chain,pub,epoch,file,before+1) && !q.pending() && q.blocked());
		if (!high) assert(!attempt() && issuer.owns(board) && board.profiles==1560);
	}
	assert(!issuer.publishVp9(board,q,hevc,chain,epoch,file+1,worker+2));
	assert(!issuer.publishVp9(board,q,hevc,chain,epoch,file,worker+1));
	assert(attempt() && !attempt() && issuer.owns(board) && !q.blocked());
	assert(board.profiles==1656 && !issuer.delegate(pub,18,epoch,worker+3,RENKU_AV1_MAIN,1920,1088));
	assert(issuer.delegate(pub,18,epoch,worker+3,RENKU_VP9_0,1920,1088) && issuer.revoke(worker+3));
	assert(issuer.delegate(pub,18,epoch,worker+4,RENKU_VP9_2,1920,1088) && issuer.revoke(worker+4));
#ifdef N150_TILE_OWNER_TEST
	if (scenario>=AvpGood) testAvp(owner,chain,file);
#endif
	auto table=NativeMediaIssuer::table<issuer>();
	assert(table.info.ops(B_MODULE_UNINIT)==B_OK);
	puts("PASS HEVC 25-33-41, VP9 44-47, exact BCS resumes, model only, VCS=NOT_RUN");
}
