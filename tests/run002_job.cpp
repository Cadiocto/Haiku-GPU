// SPDX-License-Identifier: MIT
#include "run002_job-fixture.inc"
#include <initializer_list>
#include <array>
int main()
{
	Check c{};
	{
		Fake f; g = &f; CopyJob job(platform()); f.job = &job; f.reenter = true;
		assert(job.prepare(47) == JobStatus::Ready);
		assert(job.submit(47,200) == JobStatus::Submitted && f.writes == 5);
		assert(job.close(47) == JobStatus::Pending);
		assert(job.prepare(99) == JobStatus::Busy && f.allocations == 1);
		assert(job.poll(c) == JobStatus::Pending);
		mockCompletion(true); assert(job.poll(c) == JobStatus::Pending);
		mockCompletion(false); f.visible = false; assert(job.poll(c) == JobStatus::Pending);
		f.visible = true; assert(job.poll(c) == JobStatus::Verified);
		assert(f.releases == 1 && f.drops == 1 && f.deletes == 1);
		assert(job.prepare(99,{true,0x91234567}) == JobStatus::Ready);
		assert(bytes[kSourcePage * kGpuPage + kGuard] == 0x67);
		assert(job.close(99) == JobStatus::Cancelled && f.allocations == 2);
	}
	for (unsigned interruption = 0; interruption < 9; ++interruption) {
		Fake f; g = &f; CopyJob job(platform());
		assert(job.prepare(47) == JobStatus::Ready);
		if (interruption < 5) f.stop = interruption + 1;
		const auto sent = job.submit(47,200);
		if (interruption < 5) assert(sent == JobStatus::PublicationUncertain);
		else {
			assert(sent == JobStatus::Submitted);
			if (interruption == 5) f.ticks = 200;
			if (interruption == 6) f.liveOwner = false;
			if (interruption == 7) f.safeScanout = false;
			if (interruption == 8) f.dmaLive = false;
			assert(job.poll(c) == JobStatus::Quarantine);
		}
		assert(job.close(47) == JobStatus::Quarantine);
		assert(job.retryCleanup() == JobStatus::Quarantine);
		assert(job.prepare(99) == JobStatus::Quarantine);
		assert(f.area && f.lease && f.ggtt && f.allocations == 1);
		assert(!(f.releases || f.drops || f.deletes));
	}
	{
		Fake f; g = &f; f.stop = 5;
		{
			CopyJob job(platform());
			assert(job.prepare(47) == JobStatus::Ready);
			assert(job.submit(47,200) == JobStatus::PublicationUncertain);
			assert(job.close(47) == JobStatus::Quarantine);
		}
		// Even a mistaken reconstruction cannot get the mapping lease from
		// the device owner, which outlives the per-request view.
		CopyJob replacement(platform());
		assert(replacement.prepare(99) == JobStatus::StageFailed);
		assert(f.lease && f.ggtt && f.area && f.allocations == 1
			&& f.writes == 5 && !f.deletes && !f.drops && !f.releases);
	}

	{
		Fake f; g = &f; CopyJob job(platform()); f.failReserve = f.failGgtt = true;
		assert(job.prepare(47) == JobStatus::CleanupPending);
		assert(f.allocations == 1 && f.releases == 1 && !f.drops && !f.deletes);
		assert(job.prepare(99) == JobStatus::Busy);
		f.failGgtt = false; f.failDrop = true;
		assert(job.retryCleanup() == JobStatus::CleanupPending && !f.ggtt);
		assert(f.releases == 2 && f.drops == 1 && !f.deletes);
		f.failDrop = false; f.failDelete = true;
		assert(job.retryCleanup() == JobStatus::CleanupPending && !f.lease);
		assert(f.releases == 2 && f.drops == 2 && f.deletes == 1);
		f.failDelete = false;
		assert(job.retryCleanup() == JobStatus::Ready && !f.area);
		assert(f.releases == 2 && f.drops == 2 && f.deletes == 2);
	}
	{
		Fake f; g = &f; CopyJob job(platform());
		assert(job.prepare(47) == JobStatus::Ready);
		f.liveOwner = false;
		assert(job.submit(47,200) == JobStatus::CleanupPending);
		assert(!f.writes && f.area && f.lease && f.ggtt && !f.deletes);
		f.liveOwner = true;
		assert(job.retryCleanup() == JobStatus::Ready && !f.area);
	}
	constexpr Pattern paired{false,0x71a4d639,true,true};
	{
		Fake f; g=&f; CopyJob job(platform());
		assert(job.prepare(47,paired)==JobStatus::Blocked && !f.allocations);
	}
	for (unsigned faults=0;faults<12;++faults) {
		Fake f; g=&f; f.paired=true; CopyJob job(platform());
		assert(job.prepare(47,paired)==JobStatus::Ready);
		assert(f.ring[15]==kCopyDestination.va+kGuard && f.ring[21]==0x13000002
			&& f.ring[29]==kCopyDestination.va+kFillOffset && f.ring[31]==paired.pixel);
		assert(job.submit(47,200)==JobStatus::Submitted && f.writes==5);
		assert(job.close(47)==JobStatus::Pending);
		assert(job.prepare(90,paired)==JobStatus::Busy);
		mockCompletion(false,faults!=1,faults!=2);
		if (faults==3) bytes[kDestinationPage*kGpuPage+kFillOffset-1]^=1;
		if (faults==4) bytes[kSourcePage*kGpuPage+kGuard]^=1;
		if (faults==5) f.ticks=200;
		if (faults==6) f.failGgtt=true;
		if (faults==7) bytes[kSourcePage*kGpuPage+kStorage]^=1;
		if (faults==8) bytes[kDestinationPage*kGpuPage+kStorage]^=1;
		if (faults==9) bytes[kSourcePage*kGpuPage+kBacking-1]^=1;
		if (faults==10) bytes[kDestinationPage*kGpuPage+kBacking-1]^=1;
		if (faults==11) bytes[kSourcePage*kGpuPage-1]^=1; // private scratch
		const auto r=job.poll(c);
		if (faults==5) {
			assert(r==JobStatus::Quarantine && f.area && f.ggtt && f.lease && !f.deletes);
			continue;
		}
		if (faults==6) {
			assert(r==JobStatus::CleanupPending && f.area && f.ggtt && f.lease && !f.deletes);
			f.failGgtt=false;
			assert(job.retryCleanup()==JobStatus::Ready);
		} else {
			assert(r==(faults ? JobStatus::Mismatch : JobStatus::Verified));
			assert((c.result==Result::Passed)==(faults==0 || faults==2));
			assert((c.fillResult==Result::Passed)==(faults==0 || faults==1));
			if (faults>=7) assert(c.result==Result::GuardChanged && c.fillResult==c.result);
		}
		assert(f.writes==5 && f.deletes==1 && f.drops==1);
		assert(job.prepare(90,paired)==JobStatus::Ready && job.close(90)==JobStatus::Cancelled);
	}
	// No command may be issued with a pre-existing result or receipt.
	for (unsigned fault=0;fault<6;++fault) {
		Fake f; g=&f; f.paired=true; CopyJob job(platform());
		assert(job.prepare(47,paired)==JobStatus::Ready);
		switch (fault) {
			case 0: memcpy(bytes+kDestinationPage*kGpuPage+kGuard,
				bytes+kSourcePage*kGpuPage+kGuard,kPairedBytes); break;
			case 1: memcpy(bytes+kDestinationPage*kGpuPage+kFillOffset,&paired.pixel,4); break;
			case 2: f.hwsp[0x100/4]=f.ring[43]; break;
			case 3: f.evidence[0]=f.ring[3]; break;
			case 4: f.hwsp[kCsbTailOffset/4]=1; break;
			case 5: f.hwsp[kCsbRingOffset/4]=0; break;
		}
		assert(job.submit(47,200)==JobStatus::Cancelled && !f.writes);
		assert(!f.area && !f.lease && !f.ggtt && !job.proofClock());
	}
	// Neither receipt nor pixels may change during the scanout walk.
	for (unsigned fault=0;fault<4;++fault) {
		Fake f; g=&f; f.paired=true;
		auto p=platform();
		p.cookie=&fault;
		p.noteRetirement=[](void* cookie,uint64_t) {
			switch (*static_cast<unsigned*>(cookie)) {
				case 0: g->evidence[1]^=1; break;
				case 1: bytes[kDestinationPage*kGpuPage+kGuard]^=1; break;
				case 2: bytes[kDestinationPage*kGpuPage+kFillOffset]^=1; break;
				case 3: g->dmaLive=false; break;
			}
			return true;
		};
		CopyJob job(p);
		assert(job.prepare(47,paired)==JobStatus::Ready);
		assert(job.submit(47,200)==JobStatus::Submitted);
		mockCompletion(false);
		assert(job.poll(c)==JobStatus::Quarantine && !job.proofClock() && f.writes==5);
		assert(job.retryCleanup()==JobStatus::Quarantine && f.area && f.lease && f.ggtt);
	}
	for (bool sealFail: {false,true}) {
		Fake f; g=&f; f.translated=true; f.paired=true; f.sealBlocked=sealFail;
		auto p=platform(); p.dma.seal=sealTestMapping; p.dma.mapPinnedPageAccess=mapTestAccess; CopyJob job(p);
		const auto result=job.prepare(47,paired);
		if (sealFail) {
			assert(result==JobStatus::StageFailed && f.seals==1 && !f.ggtt && !f.writes
				&& !f.area && !f.lease && f.drops==1);
			continue;
		}
		assert(result==JobStatus::Ready && f.seals==1 && f.ggtt && f.sealed);
		assert(job.submit(47,200)==JobStatus::Submitted);
		mockCompletion(false);
		assert(job.poll(c)==JobStatus::Verified && c.fillResult==Result::Passed);
		assert(!f.area && !f.lease && !f.ggtt && !f.sealed);
	}

	// Same production CopyJob and Native BCS packet path with a validated
	// non-pattern rectangle copy. The expected full buffer is independent of
	// the mock GPU operation, and source must remain unchanged.
	{
		Fake f; g=&f; f.blt=true;
		CopyJob job(platform());
		std::array<uint8_t,kBacking> source{},destination{},sourceBefore{},expected{};
		for(size_t i=0;i<kBacking;++i) {
			source[i]=uint8_t(i*17u+3u);
			destination[i]=uint8_t(i*29u+7u);
		}
		sourceBefore=source; expected=destination;
		const BltRequest request{1,uint32_t(BltOperation::Copy),uint32_t(BltFormat::XRGB8888),
			3,2,32,48,32,64,uint32_t(kBacking),uint32_t(kBacking),0,0};
		for(uint32_t y=0;y<request.height;++y)
			memcpy(expected.data()+request.destinationOffset+y*request.destinationPitch,
				source.data()+request.sourceOffset+y*request.sourcePitch,request.width*4);
		f.bltRequest=request;
		assert(job.prepareBlt(47,request,source.data(),destination.data())==JobStatus::Ready);
		assert(f.ring[11]==0x50800008 && f.ring[12]==((3u<<24)|48)
			&& f.ring[14]==((2u<<16)|3u));
		assert(job.submit(47,200)==JobStatus::Submitted);
		mockCompletion(false);
		assert(job.poll(c)==JobStatus::Verified);
		assert(source==sourceBefore && destination==expected);
	}
	// Solid fill uses the same production CopyJob, but requires the existing
	// platform color-fill capability bit. No caller-supplied GPU address exists.
	{
		Fake f; g=&f; f.blt=true; f.nativeColorFill=true;
		CopyJob job(platform());
		std::array<uint8_t,kBacking> destination{},expected{};
		for(size_t i=0;i<kBacking;++i) destination[i]=uint8_t(i*11u+5u);
		expected=destination;
		const BltRequest request{1,uint32_t(BltOperation::Fill),uint32_t(BltFormat::XRGB8888),
			2,3,0,32,0,96,0,uint32_t(kBacking),0xfedcbafe,0};
		for(uint32_t y=0;y<request.height;++y)
			for(uint32_t x=0;x<request.width;++x)
				memcpy(expected.data()+request.destinationOffset+y*request.destinationPitch+x*4,
					&request.color,4);
		f.bltRequest=request;
		assert(job.prepareBlt(48,request,nullptr,destination.data())==JobStatus::Ready);
		assert(f.ring[11]==0x54300005 && f.ring[12]==(0x03f00000u|32u)
			&& f.ring[17]==request.color);
		assert(job.submit(48,200)==JobStatus::Submitted);
		mockCompletion(false);
		assert(job.poll(c)==JobStatus::Verified && destination==expected);
	}
	// A caller can request a BLT whose correct result equals every old pixel.
	// Even a full receipt must not turn a skipped/partial write into success.
	for (const auto op:{BltOperation::Copy,BltOperation::Fill}) {
		for (unsigned mode=0;mode<4;++mode) {
			Fake f; g=&f; f.blt=true; f.nativeColorFill=true;
			CopyJob job(platform());
			std::array<uint8_t,kBacking> source{},destination{};
			const bool copy=op==BltOperation::Copy;
			const BltRequest request{1,uint32_t(op),uint32_t(BltFormat::XRGB8888),
				2,2,copy ? 32u:0u,48,0,96,copy ? uint32_t(kBacking):0u,
				uint32_t(kBacking),0,0};
			f.bltRequest=request;
			assert(job.prepareBlt(48,request,copy ? source.data():nullptr,destination.data())
				==JobStatus::Ready);
			assert(job.submit(48,200)==JobStatus::Submitted);
			if (mode==3) {
				assert(job.close(48)==JobStatus::Pending && !job.hasBorrowedSurface());
				destination.fill(0x55);
			}
			const auto before=destination;
			mockCompletion(false,mode!=0,mode!=0);
			if (mode==1) bytes[kDestinationPage*kGpuPage+96+48+7]^=0xff;
			assert(job.poll(c)==(mode<2 ? JobStatus::Mismatch:JobStatus::Verified));
			if (mode<2) assert(c.mismatches==(mode==0 ? 16u:1u));
			assert(destination==before && f.writes==5 && f.deletes==1 && f.drops==1);
		}
	}
	puts("PASS TL09 whole DMA guards, stale receipts, pre-matched BLT and detached surfaces");
	// Invalid rectangles and unsupported fill fail closed before GGTT/MMIO.
	{
		Fake f; g=&f; CopyJob job(platform());
		std::array<uint8_t,kBacking> source{},destination{};
		const BltRequest valid{1,uint32_t(BltOperation::Copy),uint32_t(BltFormat::XRGB8888),
			4,2,32,64,32,64,uint32_t(kBacking),uint32_t(kBacking),0,0};
		auto bad=valid; bad.width=0;
		assert(job.prepareBlt(49,bad,source.data(),destination.data())==JobStatus::Blocked);
		bad=valid; bad.sourceOffset=UINT32_MAX;
		assert(job.prepareBlt(49,bad,source.data(),destination.data())==JobStatus::Blocked);
		assert(job.prepareBlt(49,valid,source.data(),source.data())==JobStatus::StageFailed);
		assert(!f.writes && !f.ggtt && !f.lease && !f.area);
		const BltRequest fill{1,uint32_t(BltOperation::Fill),uint32_t(BltFormat::XRGB8888),
			2,2,0,32,0,64,0,uint32_t(kBacking),0xff112233,0};
		assert(job.prepareBlt(50,fill,nullptr,destination.data())==JobStatus::Blocked);
		assert(job.prepareBlt(51,fill,source.data(),destination.data())==JobStatus::Blocked);
		assert(!f.writes && !f.ggtt && !f.lease && !f.area);
	}


	// A prepared but not published BLT never keeps a borrowed user surface
	// pointer across close(), even if private GGTT/DMA cleanup must be retried.
	{
		Fake f; g=&f; f.nativeColorFill=true; CopyJob job(platform());
		std::array<uint8_t,kBacking> destination{};
		const BltRequest fill{1,uint32_t(BltOperation::Fill),uint32_t(BltFormat::XRGB8888),
			2,2,0,32,0,96,0,uint32_t(kBacking),0xff123456,0};
		assert(job.prepareBlt(60,fill,nullptr,destination.data())==JobStatus::Ready);
		assert(job.hasBorrowedSurface());
		f.failGgtt=true;
		assert(job.close(60)==JobStatus::CleanupPending);
		assert(!job.hasBorrowedSurface() && f.area && f.lease && f.ggtt);
		f.failGgtt=false;
		assert(job.retryCleanup()==JobStatus::Ready);
	}
	// A definite pre-publication refusal likewise drops the caller surface
	// before returning CleanupPending; only private DMA state remains retained.
	{
		Fake f; g=&f; CopyJob job(platform());
		std::array<uint8_t,kBacking> source{},destination{};
		const BltRequest copy{1,uint32_t(BltOperation::Copy),uint32_t(BltFormat::XRGB8888),
			2,2,32,32,32,64,uint32_t(kBacking),uint32_t(kBacking),0,0};
		assert(job.prepareBlt(61,copy,source.data(),destination.data())==JobStatus::Ready);
		assert(job.hasBorrowedSurface());
		f.liveOwner=false;
		assert(job.submit(61,200)==JobStatus::CleanupPending);
		assert(!job.hasBorrowedSurface() && f.area && f.lease && f.ggtt && !f.writes);
		f.liveOwner=true;
		assert(job.retryCleanup()==JobStatus::Ready);
	}

	// Hold the real job lock during observe. A retry sees the last
	// accepted dispatch/previous Pending floor, not merely submit time.
	{
		Fake f; g=&f; f.paired=true; f.ticks=1200;
		auto p=platform();
		p.broker.nowUs=[](void*) { return g->ticks; };
		p.observe=[](void* cookie,const JobProof& proof,const GgttPlan& plan,
			const BcsLifetime::Ticket& ticket) {
			Check unused{};
			uint64_t last=g->ticks-20;
			assert(g->job->poll(unused,&last)==JobStatus::Busy);
			--last;
			assert(g->job->poll(unused,&last)==JobStatus::Quarantine);
			return observe(cookie,proof,plan,ticket);
		};
		CopyJob job(p); f.job=&job;
		assert(job.prepare(77,{false,0x71a4d639,true,true})==JobStatus::Ready);
		assert(job.submit(77,91200)==JobStatus::Submitted && f.writes==5);
		mockCompletion(false);
		for (bool visible:{false,true}) {
			f.visible=visible;
			f.ticks+=20;
			const auto entry=f.ticks;
			assert(job.poll(c,&entry)==(visible ? JobStatus::Verified:JobStatus::Pending));
		}
		assert(f.writes==5 && f.deletes==1 && f.releases==1);
		puts("PASS TL08 reentrant Busy clock after dispatch and Pending, 1 LOAD");
	}
	// Drive the production queue's time source by phase, not by call index.
	// An accepted proof survives a slow cleanup. A timed-out observation
	// can never authorize a release, even if it is followed by a rollback.
	for (unsigned mode=0;mode<10;++mode) {
		Fake f; g=&f; f.paired=true;
		constexpr uint64_t submit=1000,deadline=submit+90000;
		f.ticks=submit;
		auto p=platform();
		p.broker.nowUs=[](void*) { return g->ticks; };
		p.cookie=&mode;
		p.noteRetirement=[](void* cookie,uint64_t) {
			const auto scenario=*static_cast<unsigned*>(cookie);
			if (scenario<3) g->ticks=submit+89999+scenario;
			if (scenario==3) g->ticks=submit+1; // reverse after observe
			if (scenario==4) g->ticks=UINT64_MAX;
			return true;
		};
		p.releaseGgtt=[](void* cookie) {
			if (*static_cast<unsigned*>(cookie)==0) g->ticks=deadline+5000;
			return release(cookie);
		};
		CopyJob job(p);
		assert(job.prepare(77,{false,0x71a4d639,true,true})==JobStatus::Ready);
		if (mode>=8) {
			f.failGgtt=mode==9;
			auto closed=job.close(77);
			assert(closed==(mode==9 ? JobStatus::CleanupPending:JobStatus::Cancelled));
			assert(!f.writes && !job.proofClock() && f.ggtt==f.failGgtt);
			f.failGgtt=false;
			assert(job.retryCleanup()==JobStatus::Ready && !f.area && !f.lease);
			continue;
		}
		assert(job.submit(77,deadline)==JobStatus::Submitted && f.writes==5);
		mockCompletion(false);
		uint64_t entry=mode==6 ? deadline:submit;
		f.ticks=mode==5 ? submit:submit+100;
		if (mode==7) {
			f.visible=false;
			assert(job.poll(c,&entry)==JobStatus::Pending && !job.proofClock());
			f.visible=true;
			entry=f.ticks-1;
		}
		const auto result=job.poll(c,&entry);
		if (!mode) {
			assert(result==JobStatus::Verified && job.proofClock()==deadline-1);
			assert(f.ticks>deadline && !f.ggtt && f.deletes==1 && f.drops==1);
			assert(job.prepare(78,paired)==JobStatus::Ready && !job.proofClock());
			assert(job.close(78)==JobStatus::Cancelled);
		} else {
			assert(result==JobStatus::Quarantine && !job.proofClock());
			assert(f.area && f.lease && f.ggtt && !f.releases && !f.drops && !f.deletes);
			assert(job.retryCleanup()==JobStatus::Quarantine && f.writes==5);
		}
	}
	puts("PASS TL07 10/10 phase-driven proof clock, cancellation and retention cases");

	puts("PASS: fixed BCS job, concurrency, closure, quarantine and cleanup counters (mock device)");
}
