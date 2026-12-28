// SPDX-License-Identifier: MIT
#include <lock.h>

static std::atomic<bool> inFlight{false},contended{false},closeDone{false};
static thread_local bool closeProbe=false;

// Called after the device model consumed a LOAD but before the service
// observed retirement. Wait for a proven contention, not just a thread start.
static void awaitSeriesFlag(const std::atomic<bool>& flag)
{
	const auto end=Timing::Clock::now()+std::chrono::seconds(10);
	while (!flag.load()) {
		assert(Timing::Clock::now()<end);
		std::this_thread::yield();
	}
}
void signalSeriesClose()
{
	assert(!inFlight.exchange(true));
	awaitSeriesFlag(contended);
	assert(!closeDone);
}
void observeSeriesLock(mutex* lock)
{
	if (closeProbe) {
		assert(!lock->try_lock());
		closeProbe=false;
		contended=true;
	}
	mutex_lock(lock);
}

// Each ioctl reaches the production driver and render service. The model
// independently decodes ring words and walks the page tables. All clients
// and the retired owner predate each fork. No sequence counter is forged.
template<class Verify>
static void batchSeries(unsigned index,int fd,int other,uint64_t src,uint64_t dst,
	uint8_t* source,uint8_t* destination,Verify check)
{
	using C=Case16;
	constexpr uint32_t bytes=N150_RENDER_SURFACE_BYTES;
	constexpr uint32_t counts[]{16,4,2};
	const unsigned seq=index+1;
	n150_render_batch batch{};
	batch.count=counts[index%3];
	uint8_t expected[bytes];
	memcpy(expected,destination,bytes);
	for (unsigned j=0;j<batch.count;++j) {
		const bool copy=(seq+j)%2;
		const unsigned w=8+(seq+j)%17;
		const unsigned at=2*j*256+32;
		const unsigned from=(30-2*j)*256+64;
		const uint32_t color=0xff000000u|(seq<<4)|j;
		batch.jobs[j]={1,copy?2u:1u,1,w,2,copy?256u:0u,256,
			copy?from:0u,at,copy?bytes:0u,bytes,copy?0u:color,0};
		for (unsigned y=0;y<2;++y) for (unsigned x=0;x<w;++x) {
			const auto d=at+y*256+x*4,s=from+y*256+x*4;
			if (copy) {
				const uint32_t value=0xa0000000u|(seq<<12)|(j<<8)|(y<<6)|x;
				memcpy(source+s,&value,4);
				memcpy(expected+d,&value,4);
			} else memcpy(expected+d,&color,4);
			// A stale surface must never look like a fresh completion.
			for (unsigned b=0;b<4;++b) destination[d+b]=~expected[d+b];
		}
	}
	assert(transfer(fd,N150_RENDER_WRITE,src,source));
	assert(transfer(fd,N150_RENDER_WRITE,dst,destination));
	const auto commit=[&] {
		memcpy(destination,expected,bytes);
		check(); // Source, destination, every padding byte and peer surface.
	};
	if (index && index%2046==0) {
		assertHeld(index);
		// Reject an overlapping tail before rearming or consuming a tag.
		auto bad=batch;
		bad.jobs[batch.count-1].destinationOffset=batch.jobs[0].destinationOffset;
		assert(!drawBatch(fd,src,dst,bad) && lastStatus==B_BAD_VALUE);
		assert(queryState(other)==N150_RENDER_BACKEND_READY);
		check();
		assertHeld(index);
		for (auto fault:{C::StaleTable,C::LateReceipt,C::LateCsb,C::LateSq,C::NoCursor,
			C::DuringRearm,C::ReplaySequence,C::ReplayNonce,C::ReplaySequenceNonce,
			C::ReplayComplement,C::ReplaySequenceComplement,C::ReplayNonceComplement,
			C::ReplayReceipt,C::SeriesDuplicate,C::SeriesLostReply,C::SeriesClose}) {
			const pid_t pid=fork();
			assert(pid>=0);
			if (!pid) {
				scenario16=fault;
				betweenJobs();
				assert(gN150RenderService.info.ops(B_MODULE_UNINIT)==B_BUSY);
				if (fault==C::SeriesClose) {
					assert(close(other)==0);
					auto* cookie=sessions[fd-kFd];
					std::thread closer([&]{
						awaitSeriesFlag(inFlight);
						closeProbe=true;
						assert(hooks->close(cookie)==B_OK && !closeProbe);
						closeDone=true;
					});
					assert(drawBatch(fd,src,dst,batch));
					closer.join();
					assert(closeDone && contended);
					assert(areas[0] && areas[1] && same(areas[0],source,bytes)
						&& same(areas[1],expected,bytes));
					assert(!drawBatch(fd,src,dst,batch));
					assertHeld(seq);
					assert(hooks->free(cookie)==B_OK);
					sessions[fd-kFd]=nullptr;
					checkSeriesCleanup(seq,false);
				} else if (fault==C::SeriesLostReply) {
					// The driver completed the job. Simulate a lost user
					// reply only after this success. Inspect once, no replay.
					dropSeriesReply=true;
					assert(!drawBatch(fd,src,dst,batch) && !dropSeriesReply);
					assert(lastStatus==B_OK && queryState(other)==N150_RENDER_BACKEND_READY);
					commit();
					assertHeld(seq);
					assert(close(fd)==0 && queryState(other)==N150_RENDER_BACKEND_READY);
					assertHeld(seq);
					assert(close(other)==0);
					checkSeriesCleanup(seq,false);
				} else {
					const bool after=replayMask(fault)!=0 || fault==C::SeriesDuplicate;
					for (unsigned attempt=0;attempt<2;++attempt) {
						assert(!drawBatch(fd,src,dst,batch) && lastStatus==B_BUSY);
						assert(queryState(other)==N150_RENDER_BACKEND_QUARANTINED);
						check();
						assertHeld(index+unsigned(after));
					}
					assert(close(other)==0 && close(fd)<0 && freeResult==B_BUSY);
					assert(gN150RenderService.info.ops(B_MODULE_UNINIT)==B_BUSY);
					checkSeriesCleanup(index+unsigned(after),true);
				}
				_exit(0);
			}
			int status=0;
			assert(waitpid(pid,&status,0)==pid && WIFEXITED(status) && !WEXITSTATUS(status));
		}
		printf("PASS batch boundary=%u overlapping_tail=rejected pre=6 replay=7 "
			"late_duplicate=1 held=14 lost_response=1 peer_retained=1 close_inflight=1 no_retry=1\n",seq);
	}
	assert(drawBatch(fd,src,dst,batch));
	assert(queryState(fd)==N150_RENDER_BACKEND_READY);
	commit();
	if (seq<=3 || (seq+1)%2046<4 || seq==6141) {
		assertHeld(seq);
		printf("M2 batch seq=%u tag=%u packets=%u A+B+peer=24576 matched\n",
			seq,index%2046+1,batch.count);
	}
}
