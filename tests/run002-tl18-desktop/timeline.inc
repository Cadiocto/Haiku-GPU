// SPDX-License-Identifier: MIT
#include <sys/resource.h>
namespace {
static void waitUntil(int64_t due)
{
	const int64_t delay=due-system_time();
	if (delay>0) std::this_thread::sleep_for(std::chrono::microseconds(delay));
}
// A timed stereo PCM file sink takes the place of the unavailable audio device.
static void playAudio(unsigned start,unsigned end,int64_t origin)
{
	auto* data=fopen("pcm.raw","rb");
	auto* out=fopen("rendered.raw","ab");
	auto* trace=fopen("audio.csv","a");
	assert(data && out && trace && !fseek(data,long(start*2000*4),SEEK_SET));
	for (unsigned at=start*2000;at<end*2000;) {
		const unsigned block=min_c(480,end*2000-at);
		int16_t pcm[480*2];
		assert(fread(pcm,4,block,data)==block);
		const auto due=origin+int64_t(at)*1000000/48000;
		waitUntil(due);
		const auto actual=system_time();
		assert(actual>=due && fwrite(pcm,4,block,out)==block);
		assert(fprintf(trace,"%u,%u,%lld,%lld\n",at,block,(long long)due,(long long)actual)>0);
		at+=block;
	}
	waitUntil(origin+Clock::stamp(end));
	assert(!fclose(data) && !fclose(out) && !fclose(trace));
}
static int64_t cpu(int who)
{
	rusage spent{};
	assert(!getrusage(who,&spent));
	return int64_t(spent.ru_utime.tv_sec+spent.ru_stime.tv_sec)*1000000
		+spent.ru_utime.tv_usec+spent.ru_stime.tv_usec;
}
static void playVideo(ProxyVideoSupplier& proxy,Buffer& buffer,unsigned start,unsigned end)
{
	Clock clock;
	clock.origin=system_time()+30000-Clock::stamp(start);
	std::thread audio(playAudio,start,end,clock.origin);
	auto* log=fopen("video.csv","a");
	assert(log);
	int droppedFrames=0;
	constexpr int kMaxDroppedFrames=15;
	constexpr int64_t fBufferLatency=12000;
	for (unsigned i=start;i<end;++i) {
		const auto due=clock.origin+Clock::stamp(i);
		const auto nextWaitUntil=clock.origin+Clock::stamp(i+1)-fBufferLatency;
		// Pin both boundaries to compare the last output and the first one
		// after pause/seek. Use the actual producer predicate in between.
		const bool forceSendingBuffer=i==start || i+1==end;
		waitUntil(due-fBufferLatency);
		if (i==12 || i==54) std::this_thread::sleep_for(std::chrono::milliseconds(320));
		const bool drop=
#include "drop.inc"
			;
		if (drop) ++droppedFrames;
		else {
			produce(&clock,&buffer,&proxy,i,droppedFrames);
			assert(proxy.supplier.CurrentFrame()==i+1);
			droppedFrames=0;
		}
		assert(fprintf(log,"%u,%d,%lld,%lld\n",i,int(drop),(long long)due,(long long)system_time())>0);
	}
	audio.join();
	assert(!fclose(log));
}
static int runTimeline(const char* path)
{
	const auto wall=system_time(),parent=cpu(RUSAGE_SELF),children=cpu(RUSAGE_CHILDREN);
	Buffer buffer{};
	memset(buffer.Data(),0xa5,buffer.storage.size());
	// Outside an exact late-frame gap, keep the supplier's normal seek
	// bound. A CPU caller or a mismatch cannot opt in to a long preroll.
	for (unsigned gap : {0u,1u,16u}) {
		ProxyVideoSupplier test;
		bool cached=false;
		n150_direct::Scope target(buffer.Data(),&test,0,[](void*) -> int64_t { return 0; },gap);
		assert(!target.catchUp(buffer.Data(),-1,15) && !target.catchUp(buffer.Data(),5,2));
		assert(!target.catchUp(&test,0,gap) && !target.catchUp(nullptr,0,gap));
		assert(test.FillBuffer(gap==16 ? 16:7,buffer.Data(),{},false,cached)==B_TIMED_OUT);
		assert(!target.claimed() && !test.supplier.CurrentFrame());
	}
	setup(VAProfileH264High,false,-48);
	assert(open_stream(path,"h264"));
	negotiate(false);
	ProxyVideoSupplier initial;
	playVideo(initial,buffer,0,24);
	const auto pause=system_time();
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	assert(initial.supplier.CurrentFrame()==24 && system_time()-pause>=100000);
	playVideo(initial,buffer,24,48);
	setup(VAProfileH264High,false,-int(timeline-24));
	int64_t seek=29;
	assert(initial.supplier.SeekToFrame(&seek)==B_OK && seek==24);
	playVideo(initial,buffer,29,timeline);
	assert(frame(buffer.Data())==-1);
	close_stream();
	for (auto b:buffer.storage) assert(b==0xa5);
	printf("TIMELINE_CPU player_us=%lld children_us=%lld wall_us=%lld recycled=%u\n",
		(long long)(cpu(RUSAGE_SELF)-parent),(long long)(cpu(RUSAGE_CHILDREN)-children),
		(long long)(system_time()-wall),buffer.recycled);
	return 0;
}
}
