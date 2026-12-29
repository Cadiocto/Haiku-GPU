// SPDX-License-Identifier: MIT
// Build a standalone child, isolated from the Media Kit client and plugin.
// Reuse the explicit software GL fixture, including its synthetic VLD ioctl.
#define main unused_video_test
#include "video.cpp"
#undef main
#include "N150DirectDisplay.h"
#include "N150DirectWorker.h"
#include "N150WindowWorker.h"

namespace n150_gl {
#include "transfer.inc"
#include "window.inc"
struct Screen {
	Context& c;
	Pattern& pattern;
	bool transfer=false;
	int angle=0;
	bool snapshot(n150_direct::Scene& scene,n150_ipc::Tag tag) {
		scene.desktop=c.publish();
		scene.output=generation;
		scene.angle=angle=(tag.serial%2 ? 270:90);
		scene.target=target;
		scene.count=2;
		scene.visible[0]=visible[0];
		scene.visible[1]=visible[1];
		return true;
	}
	bool read() { c.read(); return true; }
	bool write() { c.write(); return true; }
	bool receipt(const VideoSwap& submitted,VideoSwap& ack) {
		assert(c.session.state()==VideoState::Sent);
		if (transfer) {
			assert(!pattern.last && pattern.driver.lastRead);
			verifyTransfer(angle,pattern.driver.lastRead);
		} else verify(angle,{0,0,w,h},255,pattern.seq,pattern.driver.ten,false,true);
		ack=submitted; // Simulated ACK for a pbuffer only.
		return true;
	}
	bool close() { pattern.close(); return true; }
};
static int child(int argc,char** argv)
{
	FILE* input=fopen("setting","r");
	int profile,ten,count;
	assert(input && fscanf(input,"%d%d%d",&profile,&ten,&count)==3 && !fclose(input));
	TransportDriver driver(VAProfile(profile),ten);
	if (!access("window",F_OK)) return runWindow(argc,argv,driver,count);
	Context c;
	Pattern pattern(driver,true);
	const bool useRead=!access("transfer",F_OK);
	Screen owner{c,pattern,useRead};
	if (useRead) {
		layouts(ten);
		assert(n150_direct::runTransfer(1,argv,c.session,c.desk,owner)==1);
		assert(!n150_direct::runTransfer(argc,argv,c.session,c.desk,owner));
		const auto& t=c.session.traffic();
		assert(!driver.context && driver.freed==driver.allocated && driver.reads==driver.waits
			&& driver.reads==t.downloaded && !t.shared && !t.software
			&& t.downloaded==t.released+t.canceled && t.downloadBytes==t.uploadBytes
			&& t.uploadBytes==w*h*3/2*(ten?2:1)*t.downloaded && t.released==unsigned(count)
			&& t.canceled==unsigned(count?16-count:1)
			&& t.draws==t.swaps && t.swaps==t.acknowledged && checked==W*H*t.released);
		printf("VA_TRANSFER frames=%u reads=%u checked=%llu bytes_each_way=%llu synthetic=1 simulated_ack=1 VCS=NOT_RUN\n",
			count,driver.reads,(unsigned long long)checked,(unsigned long long)t.downloadBytes);
		return 0;
	}
	assert(n150_direct::run(1,argv,c.session,c.desk,pattern,owner)==1);
	assert(!n150_direct::run(argc,argv,c.session,c.desk,pattern,owner));
	assert(!driver.context && driver.freed==driver.allocated && !driver.reads);
	const auto& t=c.session.traffic();
	assert(t.shared==t.released+t.canceled && t.shared==driver.waits && !t.uploadBytes
		&& !t.downloadBytes && t.draws==t.swaps && t.swaps==t.acknowledged);
	if (count) assert(t.released==unsigned(count) && t.canceled==unsigned(16-count));
	else assert(t.canceled==1 && t.released==0);
	printf("worker=%d frames=%llu canceled=%llu checked=%llu synthetic=1 llvmpipe=1 simulated_ack=1 VLD_READ=0\n",
		int(getpid()),(unsigned long long)t.released,(unsigned long long)t.canceled,
		(unsigned long long)checked);
	return 0;
}
}
int main(int argc,char** argv)
{
	if (argc==2 && !strcmp(argv[1],"--decode")) {
		TransportDriver driver(VAProfileH264High,false);
		assert(!n150_va_decode_stream_v1() && driver.reads==16);
		return 0;
	}
	assert(!getenv("RENKU_N150_PRIVATE_VA"));
	assert(!setenv("LIBGL_ALWAYS_SOFTWARE","1",1) && !setenv("GALLIUM_DRIVER","llvmpipe",1));
	if (argc==2 && !strcmp(argv[1],"--transfer-faults")) {
		n150_gl::transferFaults();
		return 0;
	}
	assert(argc==2 && !strcmp(argv[1],"--direct"));
	if (!access("refuse",F_OK)) return 77;
	return n150_gl::child(argc,argv);
}
extern "C" const char* __asan_default_options() { return "detect_leaks=0"; }
