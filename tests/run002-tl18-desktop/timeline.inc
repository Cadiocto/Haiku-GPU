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
	const unsigned samples=48000/rate;
	auto* data=fopen("pcm.raw","rb");
	auto* out=fopen("rendered.raw","ab");
	auto* trace=fopen("audio.csv","a");
	assert(data && out && trace && !fseek(data,long(start*samples*4),SEEK_SET));
	for (unsigned at=start*samples;at<end*samples;) {
		const unsigned block=min_c(480,end*samples-at);
		int16_t pcm[480*2];
		assert(fread(pcm,4,block,data)==block);
		const auto due=origin+int64_t(at)*1000000/48000;
		waitUntil(due);
		assert(fwrite(pcm,4,block,out)==block);
		const auto actual=system_time();
		assert(actual>=due);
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
	const int64_t cpuStart=cpu(RUSAGE_SELF),wallStart=system_time();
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
		const auto wake=due-fBufferLatency;
		waitUntil(forceSendingBuffer ? wake
			:n150_direct::prepareAt(wake,due,nextWaitUntil+fBufferLatency));
		if (!getenv("N150_TIMELINE_SOAK") && (i==rate/2 || i==2*rate+6))
			std::this_thread::sleep_for(std::chrono::milliseconds(320));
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
	if (getenv("N150_TIMELINE_SOAK"))
		printf("SOAK_PLAYER cpu_us=%lld elapsed_us=%lld\n",
			(long long)(cpu(RUSAGE_SELF)-cpuStart),(long long)(system_time()-wallStart));
}
static int runTimeline(const char* path)
{
	const auto wall=system_time(),parent=cpu(RUSAGE_SELF),children=cpu(RUSAGE_CHILDREN);
	assert(n150_direct::prepareAt(88000,100000,141667)==58333);
	assert(n150_direct::prepareAt(88000,100000,133333)==66667);
	assert(n150_direct::prepareAt(88000,100000,100000)==88000);
	assert(n150_direct::prepareAt(88000,100000,500000)==50000);
	assert(n150_direct::prepareAt(30000,100000,133333)==30000);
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
	setup(VAProfileH264High,false,-int(2*rate));
	assert(open_stream(path,"h264"));
	negotiate(false);
	ProxyVideoSupplier initial;
	playVideo(initial,buffer,0,rate);
	const auto pause=system_time();
	std::this_thread::sleep_for(std::chrono::milliseconds(100));
	assert(initial.supplier.CurrentFrame()==rate && system_time()-pause>=100000);
	playVideo(initial,buffer,rate,2*rate);
	setup(VAProfileH264High,false,-int(timeline-rate));
	int64_t seek=rate+5;
	assert(initial.supplier.SeekToFrame(&seek)==B_OK && seek==rate);
	playVideo(initial,buffer,rate+5,timeline);
	assert(frame(buffer.Data())==-1);
	if (getenv("N150_TIMELINE_SOAK")) {
		setup(VAProfileH264High,false,-int(timeline));
		int64_t rewind=0;
		assert(initial.supplier.SeekToFrame(&rewind)==B_OK && !rewind);
		playVideo(initial,buffer,0,timeline);
		assert(frame(buffer.Data())==-1);
	}
	close_stream();
	for (auto b:buffer.storage) assert(b==0xa5);
	printf("TIMELINE_CPU player_us=%lld children_us=%lld wall_us=%lld recycled=%u\n",
		(long long)(cpu(RUSAGE_SELF)-parent),(long long)(cpu(RUSAGE_CHILDREN)-children),
		(long long)(system_time()-wall),buffer.recycled);
	return 0;
}
}
