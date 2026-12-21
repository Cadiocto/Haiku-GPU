// SPDX-License-Identifier: MIT
#include "run002_job-fixture.inc"
#include <initializer_list>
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
	for (unsigned faults=0;faults<7;++faults) {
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
		}
		assert(f.writes==5 && f.deletes==1 && f.drops==1);
		assert(job.prepare(90,paired)==JobStatus::Ready && job.close(90)==JobStatus::Cancelled);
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
	puts("PASS: fixed BCS job, concurrency, closure, quarantine and cleanup counters (mock device)");
}
