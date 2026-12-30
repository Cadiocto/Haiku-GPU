// SPDX-License-Identifier: MIT
// Build a standalone child, isolated from the Media Kit client and plugin.
// Reuse the explicit software GL fixture, including its synthetic VLD ioctl.
#define main unused_video_test
#include "video.cpp"
#undef main
#include "N150DirectDisplay.h"
#include "N150DirectWorker.h"
#include "N150WindowWorker.h"
#ifdef N150_TEST_VLD_MINUTE
#include "vld-minute-worker.inc"
#endif

// Inject a request for 21 targets before the frame-pool API can bind it.
extern "C" int __real_avcodec_get_hw_frames_parameters(
	AVCodecContext*,AVBufferRef*,AVPixelFormat,AVBufferRef**);
extern "C" int __wrap_avcodec_get_hw_frames_parameters(
	AVCodecContext* codec,AVBufferRef* device,AVPixelFormat format,AVBufferRef** result)
{
	const int status=__real_avcodec_get_hw_frames_parameters(codec,device,format,result);
	if (!status && !access("ip-large-pool",F_OK)) {
		assert(TransportDriver::endpoint->profile==RENKU_AVC_HIGH_IP);
		auto* pool=reinterpret_cast<AVHWFramesContext*>((*result)->data);
		pool->initial_pool_size=18; // +3 working surfaces
		fprintf(stderr,"IP_INJECT targets=21\n");
	}
	return status;
}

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
	const bool ip=!access("ip",F_OK);
	const bool hcp=!access("hcp",F_OK);
	TransportDriver driver(VAProfile(profile),ten,ip,hcp);
	if (ip || hcp) {
		assert(!n150_media::VaDecoder::ipPoolSize(1) && n150_media::VaDecoder::ipPoolSize(2)
			&& n150_media::VaDecoder::ipPoolSize(20) && !n150_media::VaDecoder::ipPoolSize(21));
		if (!access("ip-vendor",F_OK)) driver.driver.str_vendor="RenkuOS N150 native VLD";
		if (!access("ip-capacity",F_OK)) driver.driver.max_profiles=9;
		if (!access("ip-list",F_OK)) driver.va.vaQueryConfigProfiles=
			[](VADriverContextP,VAProfile* p,int* n) -> VAStatus {
				p[0]=p[1]=VAProfileH264High;
				*n=2;
				return VA_STATUS_SUCCESS;
			};
		if (!access("ip-profile",F_OK)) driver.va.vaQueryConfigProfiles=
			[](VADriverContextP,VAProfile* p,int* n) -> VAStatus {
				p[0]=VAProfileH264Main;
				*n=1;
				return VA_STATUS_SUCCESS;
			};
		if (!access("ip-lost",F_OK)) driver.fault=TransportDriver::LostSubmit;
	}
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
			&& t.vaReads==driver.reads && t.vaNewPairs==1 && t.vaUpdatedPairs+1==t.vaReads
			&& t.vaReadBytes==t.downloadBytes && t.vaUploadBytes==t.uploadBytes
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
	assert(!t.vaReads && !t.vaReadBytes && !t.vaUploadBytes && !t.vaNewPairs && !t.vaUpdatedPairs);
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
	using n150_stream::Connection;
	const auto mode=n150_stream::copyMode(argc==2 ? argv[1]:nullptr);
	if (mode!=Connection::General) {
		assert(!getenv("RENKU_N150_PRIVATE_VA"));
		const bool avc=mode==Connection::TrustedHighIp;
		const bool hcp=mode==Connection::TrustedHcpIp;
		const bool vp9=!avc && !hcp;
		FILE* input=fopen("setting","r");
		int profile,ten,count;
		assert(input && fscanf(input,"%d%d%d",&profile,&ten,&count)==3 && !fclose(input));
#ifdef N150_TEST_VLD_MINUTE
		assert(count==3780 && avc && !ten);
#else
		assert(count==8 || count==16 || count==128 || count==2070);
#endif
		const bool hd=count>8;
		const bool wrong=!access("copy-depth",F_OK);
		if (vp9) {
			assert(mode==(ten ? Connection::CopyVp9_10:Connection::CopyVp9_8)
				&& profile==(ten ? VAProfileVP9Profile2:VAProfileVP9Profile0));
			if (wrong) {
				ten=!ten;
				profile=ten ? VAProfileVP9Profile2:VAProfileVP9Profile0;
			}
		}
		TransportDriver driver(VAProfile(profile),ten,avc,hcp);
		if (vp9 && !hd) driver.route=[](TransportDriver& d,renku_vld_control& q) {
			if (q.in.op==RENKU_VLD_READ) {
				d.expectReplay=d.reads==8;
				assert(d.waits==d.issued && d.reads<=8);
				if (d.expectReplay) assert(d.issued==8 && q.in.sequence<8);
				else assert(q.in.sequence==d.reads+1);
			}
			const auto route=d.route;
			d.route=nullptr;
			const auto rc=d.transport(q);
			d.route=route;
			return rc;
		};
		driver.codedWidth=hd ? 1920:256;
		driver.codedHeight=hd ? (avc ? 1088:1080):144;
#ifdef N150_TEST_VLD_MINUTE
		minute_model::attach(driver);
#endif
		// v3 holds one packed VAImage for this pool, including repeats.
		static unsigned created=0,maps=0,unmaps=0,destroyed=0;
		static const bool lateUnmap=!access("late-unmap",F_OK);
		static const bool lateClose=!access("late-close",F_OK);
		static auto createImage=driver.va.vaCreateImage;
		static auto mapImage=driver.va.vaMapBuffer;
		static auto unmapImage=driver.va.vaUnmapBuffer;
		static auto destroyImage=driver.va.vaDestroyImage;
		driver.va.vaCreateImage=[](VADriverContextP d,VAImageFormat* fmt,int x,int y,VAImage* v) {
			assert(!created++ && !maps && !destroyed);
			const auto rc=createImage(d,fmt,x,y,v);
			if (!rc && !access("copy-layout",F_OK)) v->offsets[1]--;
			return rc;
		};
		driver.va.vaMapBuffer=[](VADriverContextP d,VABufferID id,void** p) -> VAStatus {
			assert(created==1 && !destroyed && maps==unmaps);
			++maps;
			if (!access("copy-map",F_OK)) return VA_STATUS_ERROR_OPERATION_FAILED;
			return mapImage(d,id,p);
		};
		driver.va.vaUnmapBuffer=[](VADriverContextP d,VABufferID id) -> VAStatus {
			assert(created==1 && !destroyed && maps==unmaps+1);
			++unmaps;
			const auto rc=unmapImage(d,id);
			if (!rc && ((lateUnmap && unmaps==4) || !access("copy-unmap",F_OK)))
				return VA_STATUS_ERROR_OPERATION_FAILED;
			return rc;
		};
		driver.va.vaDestroyImage=[](VADriverContextP d,VAImageID id) {
			assert(created==1 && !destroyed++);
			if (lateClose) return VAStatus(VA_STATUS_ERROR_OPERATION_FAILED);
			return destroyImage(d,id);
		};
		if (!access("copy-lost",F_OK)) driver.fault=TransportDriver::LostSubmit;
		if (!access("copy-short",F_OK)) driver.fault=TransportDriver::ShortRead;
		static auto destroy=driver.va.vaDestroyContext;
		static auto release=driver.va.vaDestroySurfaces;
		static unsigned contexts=0,released=0;
		if (vp9 && driver.fault!=TransportDriver::None) {
			driver.va.vaDestroyContext=[](VADriverContextP driver,VAContextID id) {
				const auto rc=destroy(driver,id);
				assert(rc==VA_STATUS_SUCCESS && !contexts++);
				return rc;
			};
			driver.va.vaDestroySurfaces=[](VADriverContextP driver,VASurfaceID* ids,int count) {
				const auto rc=release(driver,ids,count);
				assert(rc==VA_STATUS_SUCCESS && contexts==1 && count>0);
				released+=unsigned(count);
				return rc;
			};
		}
		const auto rc=n150_stream::copyStream(mode);
#ifdef N150_TEST_VLD_MINUTE
		minute_model::finish(driver);
#endif
		if (wrong) {
			assert(vp9 && rc && !driver.issued && !driver.allocated && !driver.context);
			fprintf(stderr,"VP9_DEPTH_REJECT bind=0 submit=0\n");
			return 1;
		}
		if (lateUnmap || lateClose) {
			const auto seen=lateUnmap ? 4u:3u;
			assert(count==16 && rc==1 && created==1 && maps==seen && unmaps==seen
				&& driver.reads==seen && driver.waits==seen && driver.issued==seen
				&& destroyed==unsigned(lateClose) && driver.context && !driver.freed);
			fprintf(stderr,"LATE_WORKER cause=%s issued=%u destroy_attempts=%u retry=0 VCS=NOT_RUN\n",
				lateUnmap ? "unmap":"close",seen,destroyed);
			return 1;
		}
		if (!access("copy-layout",F_OK) || !access("copy-map",F_OK) || !access("copy-unmap",F_OK)) {
			const bool layout=!access("copy-layout",F_OK),lost=!access("copy-unmap",F_OK);
			assert(rc && created==1 && driver.issued==1 && driver.waits==1
				&& driver.reads==unsigned(!layout) && maps==unsigned(!layout)
				&& unmaps==unsigned(lost) && destroyed==unsigned(!lost) && driver.context==lost);
			fprintf(stderr,"COPY_FAULT no_reuse=1 released=%u\n",destroyed);
			return 1;
		}
		if (driver.fault!=TransportDriver::None) {
			assert(rc && driver.issued==1 && driver.reads==unsigned(driver.fault==TransportDriver::ShortRead));
			if (vp9) {
				assert(driver.context && !driver.freed && contexts==1 && released==driver.allocated);
				fprintf(stderr,"VP9_LOSS VA=discarded FD=retained submit=1\n");
			}
			return 1;
		}
		assert(!rc && driver.reads==(vp9 && !hd ? 9u:unsigned(count))
			&& driver.issued==unsigned(count) && driver.waits==unsigned(count)
			&& created==1 && destroyed==1 && maps==driver.reads && unmaps==maps
			&& !driver.context && driver.freed==driver.allocated);
		if (count>=128) {
			assert(driver.allocated && driver.issued>driver.allocated
				&& driver.reuse>=driver.issued-driver.allocated);
			fprintf(stderr,"COPY_POOL frames=%u allocated=%u reused=%u waits=%u freed=%u synthetic=1 VCS=NOT_RUN\n",
				driver.issued,driver.allocated,driver.reuse,driver.waits,driver.freed);
		}
		fprintf(stderr,"COPY_V3 frames=%u images=%u maps=%u closed=1\n",driver.reads,created,maps);
		return 0;
	}
	if (argc==2 && !strcmp(argv[1],"--decode")) {
		TransportDriver driver(VAProfileH264High,false);
		assert(!n150_va_decode_stream_v1() && driver.reads==16);
		return 0;
	}
	assert(!getenv("RENKU_N150_PRIVATE_VA"));
	assert(!setenv("LIBGL_ALWAYS_SOFTWARE","1",1) && !setenv("GALLIUM_DRIVER","llvmpipe",1));
	if (argc==2 && !strcmp(argv[1],"--transfer-faults")) {
		n150_gl::transferFaults();
		n150_gl::resizeTransfer();
		return 0;
	}
	assert(argc==2 && !strcmp(argv[1],"--direct"));
	if (!access("refuse",F_OK)) return 77;
	return n150_gl::child(argc,argv);
}
extern "C" const char* __asan_default_options() { return "detect_leaks=0"; }
