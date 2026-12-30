// SPDX-License-Identifier: MIT
// Opt-in window worker, built as an independent application. MediaPlayer
// retains its audio track, transport controls, clock and position.
#define N150_VIDEO_API 1
#include "IrisClientApi.h"
#include "N150WindowWorker.h"
#include <Application.h>
#include <Bitmap.h>
#include <View.h>
#include <Window.h>
#include <algorithm>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <string.h>
#include <new>
#include <sys/stat.h>

namespace {
using n150_gl::windowWidth;
using n150_gl::windowHeight;
bool privateImage(const void* entry,const char* path)
{
	Dl_info image{};
	struct stat actual{},expected{};
	return entry && dladdr(entry,&image) && image.dli_fname
		&& stat(image.dli_fname,&actual)==0 && stat(path,&expected)==0
		&& actual.st_dev==expected.st_dev && actual.st_ino==expected.st_ino;
}
class VideoView final : public BView {
public:
	explicit VideoView(BRect rect):BView(rect,"Video",B_FOLLOW_ALL,B_WILL_DRAW),
		first(BRect(0,0,windowWidth-1,windowHeight-1),B_RGB32),second(BRect(0,0,windowWidth-1,windowHeight-1),B_RGB32) {}
	void Draw(BRect) override
	{
		// Expose can arrive between two publications. Restore the entire
		// front image under the system clip, including the black bars.
		stable=false;
		if (front) DrawBitmap(front,front->Bounds(),Bounds());
	}
	// Return source pixels requested from DrawBitmap, before system clipping.
	unsigned Present(n150_gl::Box damage)
	{
		const auto source=front->Bounds(),target=Bounds();
		const bool exact=source==target;
		if (!stable || !exact || (damage.w==windowWidth && damage.h==windowHeight)) {
			DrawBitmap(front,source,target);
			stable=exact;
			return windowWidth*windowHeight;
		} else {
			// The swap has just made the previously displayed bitmap our
			// back buffer. Compare to that image, not to this buffer's
			// contents from two frames ago. Keep the system clip intact.
			const auto* current=static_cast<const unsigned char*>(front->Bits());
			const auto* previous=static_cast<const unsigned char*>(back().Bits());
			const auto sameRow=[&](int y) {
				const size_t pos=4*(y*windowWidth+damage.x);
				return !memcmp(current+pos,previous+pos,4*damage.w);
			};
			int firstRow=damage.y,lastRow=damage.y+damage.h-1;
			while (firstRow<=lastRow && sameRow(firstRow)) ++firstRow;
			if (firstRow>lastRow) return 0;
			while (lastRow>firstRow && sameRow(lastRow)) --lastRow;
			const BRect part(damage.x,firstRow,damage.x+damage.w-1,lastRow);
			DrawBitmap(front,part,part);
			return damage.w*(lastRow-firstRow+1);
		}
	}
	BBitmap& back() { return front==&first ? second:first; }
	BBitmap first,second;
	BBitmap* front=nullptr;
private:
	bool stable=false;
};
// Own the view until the stream ends even when an external quit message
// arrives. BApplication drains the window looper on an unsuccessful run.
class PlaybackWindow final : public BWindow {
public:
	PlaybackWindow():BWindow(BRect(40,40,39+windowWidth,39+windowHeight),
		"N150 experimental playback",B_TITLED_WINDOW,
		B_NOT_CLOSABLE|B_NOT_ZOOMABLE|B_NOT_RESIZABLE|B_AVOID_FOCUS) {}
	bool QuitRequested() override { return false; }
};
// Statistics are recorded on the worker thread, outside the looper lock.
// They end at synchronous BView publication and do not measure scanout.
struct WindowStats {
	static constexpr unsigned capacity=120;
	uint64_t published=0,retained=0,sourcePixels=0,samples=0,us[capacity]{};
	void record(unsigned pixels,int64_t begin,int64_t end)
	{
		++published;
		if (!pixels) ++retained;
		sourcePixels+=pixels;
		if (begin>=0 && end>=begin) us[samples++%capacity]=end-begin;
	}
	void report() const
	{
		const auto n=samples<capacity ? unsigned(samples):capacity;
		uint64_t sorted[capacity];
		std::copy_n(us,n,sorted);
		std::sort(sorted,sorted+n);
		const auto rank=[&](unsigned p) { return n ? sorted[(p*n+99)/100-1]:0; };
		fprintf(stderr,"N150_BVIEW published=%llu retained=%llu source_px=%llu n=%u "
			"publish_p95_us=%llu publish_p99_us=%llu scanout=UNTESTED\n",
			(unsigned long long)published,(unsigned long long)retained,(unsigned long long)sourcePixels,
			n,(unsigned long long)rank(95),(unsigned long long)rank(99));
	}
};
class WindowSink {
public:
	WindowStats stats;
	bool checkLibraries()
	{
		void* image=dlopen("libEGL_n150.so.1",RTLD_NOW|RTLD_LOCAL|RTLD_NOLOAD);
		if (!image) return false;
		const bool ok=privateImage(reinterpret_cast<void*>(n150_gl::eglGetProcAddress),
				"/boot/system/data/n150-va/libEGL_n150.so.1")
			&& privateImage(reinterpret_cast<void*>(
				n150_gl::eglGetProcAddress("eglRenkuIrisCurrentDeviceV1")),
				"/boot/system/data/n150-va/libEGL_n150.so.1")
			&& privateImage(dlsym(image,"drmIoctl"),"/boot/system/data/n150-va/libdrm.so.2")
			&& privateImage(reinterpret_cast<void*>(avcodec_version),"/boot/system/data/n150-va/libavcodec.so.60")
			&& privateImage(reinterpret_cast<void*>(avutil_version),"/boot/system/data/n150-va/libavutil.so.58")
			&& privateImage(reinterpret_cast<void*>(vaGetImage),"/boot/system/data/n150-va/libva.so.2");
		return dlclose(image)==0 && ok;
	}
	bool open()
	{
		window=new(std::nothrow) PlaybackWindow;
		if (!window) return false;
		view=new(std::nothrow) VideoView(window->Bounds());
		if (!view) return false;
		window->AddChild(view);
		if (view->Window()!=window) { delete view; return false; }
		for (BBitmap* image : {&view->first,&view->second})
			if (image->InitCheck()!=B_OK || image->BytesPerRow()!=windowWidth*4
				|| image->BitsLength()!=windowWidth*windowHeight*4 || !image->Bits()) return false;
		if (view->first.Bits()==view->second.Bits()) return false;
		// Do not open a visible window during codec negotiation. In
		// particular a failed VA profile query must leave no blank UI.
		return window->Run()>=B_OK; // Run releases the constructor lock.
	}
	// The loader check must not show a window, decode, or create a GL
	// context. Exercise the same View, storage and looper as playback.
	bool checkHidden()
	{
		if (!open() || window->LockWithTimeout(250000)!=B_OK) return false;
		const bool ok=window->IsHidden() && view->Window()==window && !view->front
			&& view->first.Bits()!=view->second.Bits();
		window->Quit();
		window=nullptr;
		return ok;
	}
	void* bits() const { return view->back().Bits(); }
	size_t size() const { return view->back().BitsLength(); }
	bool publish(n150_ipc::Tag,n150_gl::Box damage)
	{
		const auto start=nowUs();
		if (!window || !view || damage.x<0 || damage.y<0 || damage.w<1 || damage.h<1
			|| damage.x>windowWidth-damage.w || damage.y>windowHeight-damage.h
			|| window->LockWithTimeout(250000)!=B_OK) return false;
		// Expose events can only read the front image. DrawBitmap is
		// synchronous, so the previous front is reusable after the swap.
		const bool first=!view->front;
		view->front=&view->back();
		if (first) window->Show();
		const auto pixels=view->Present(damage);
		window->Unlock();
		stats.record(pixels,start,nowUs());
		return true;
	}
	bool close()
	{
		if (window->LockWithTimeout(250000)!=B_OK) return false;
		window->Quit();
		window=nullptr;
		return true;
	}
private:
	static int64_t nowUs()
	{
		timespec t{};
		if (clock_gettime(CLOCK_MONOTONIC,&t) || t.tv_sec<0
			|| uint64_t(t.tv_sec)>=uint64_t(INT64_MAX)/1000000) return -1;
		return int64_t(t.tv_sec)*1000000+t.tv_nsec/1000;
	}
	BWindow* window=nullptr;
	VideoView* view=nullptr;
};
}
// N150_STREAM_BEGIN
// The isolated loader fixture has no codec headers. In the actual worker
// Run002StreamWorker.h provides libavcodec and the fixed-pool VA decoder.
#ifdef LIBAVCODEC_VERSION_MAJOR
namespace n150_verify {
using n150_stream::Connection;
constexpr unsigned width=256,height=144,pictures=8;
struct Clip {
	const char* name;
	AVCodecID codec;
	const char* software;
	unsigned depth;
	Connection mode;
};
constexpr Clip clips[]={
	{"h264-ip",AV_CODEC_ID_H264,"h264",8,Connection::TrustedHighIp},
	{"hevc-main",AV_CODEC_ID_HEVC,"hevc",8,Connection::TrustedHcpIp},
	{"hevc-main10",AV_CODEC_ID_HEVC,"hevc",10,Connection::TrustedHcpIp},
	{"vp9-8",AV_CODEC_ID_VP9,"vp9",8,Connection::General},
	{"vp9-10",AV_CODEC_ID_VP9,"vp9",10,Connection::General},
	{"av1-8",AV_CODEC_ID_AV1,"libdav1d",8,Connection::General},
	{"av1-10",AV_CODEC_ID_AV1,"libdav1d",10,Connection::General}
};

static int64_t micros(clockid_t id)
{
	timespec t{};
	if (clock_gettime(id,&t) || t.tv_sec<0 || uint64_t(t.tv_sec)>=uint64_t(INT64_MAX)/1000000)
		return -1;
	return int64_t(t.tv_sec)*1000000+t.tv_nsec/1000;
}

// A read-only staging index points into the same short Matroska files a
// user can open in N150Player. No container parser, GL or device handle is
// passed into this command. Validate the entire input before opening VA.
class Probe {
public:
	explicit Probe(const Clip& c):clip(c),ten(c.depth==10),
		frameBytes(width*height*3/(ten ? 1:2)) {}
	~Probe()
	{
		for (auto& p:packets) av_packet_free(&p);
		av_frame_free(&frame);
		avcodec_free_context(&src);
		av_free(reference);
	}
	int run(bool referenceOnly=false)
	{
		if (!load()) return error("corpus");
		// The independent guest reference must never open the render device.
		int status=referenceOnly ? AVERROR(ENODEV):decoder.openSurfaces(*src,clip.mode,clip.depth);
		if (!referenceOnly)
			fprintf(stderr,"N150_VA_OPEN clip=%s stage=%s rc=%d device_rc=%d submit=NOT_RUN\n",
				clip.name,decoder.openStage(),status,decoder.deviceStatus());
		if (status==AVERROR(ENODEV)) {
			const auto* cpu=avcodec_find_decoder_by_name(clip.software);
			if (!cpu) {
				if (referenceOnly) return error("missing_cpu_decoder");
				printf("VIDEO %s BLOCKED reason=VA_unavailable CPU_decoder_missing=%s\n",
					clip.name,clip.software);
				return 0;
			}
			if (cpu->id!=clip.codec || avcodec_open2(src,cpu,nullptr)<0) return error("cpu_open");
		} else if (status<0) return error("VA_open",status);
		else hardware=true;
		const char* selected=hardware ? decoder.activeDecoder():src->codec->name;
		// Once VA accepts this stream there is no retry on the CPU.
		const auto start=micros(CLOCK_MONOTONIC),cpuStart=micros(CLOCK_PROCESS_CPUTIME_ID);
		unsigned sent=0;
		const char* failure=nullptr;
		for (;;) {
			status=hardware ? decoder.receiveSurface(*this):avcodec_receive_frame(src,frame);
			if (!status) {
				if (hardware ? !decoder.retireSurface(*this):!checkCpu()) {
					failure=hardware ? "retire":"CPU_pixels_or_PTS";
					break;
				}
				av_frame_unref(frame);
				++done;
			} else if (status==AVERROR(EAGAIN) && sent<=count) {
				if (sent<count) sentAt[sent]=micros(CLOCK_MONOTONIC);
				// The null packet drains delayed pictures. EAGAIN from both
				// directions with no progress is an error, never a busy loop.
				status=hardware ? decoder.sendSurfacePacket(packets[sent])
					:avcodec_send_packet(src,packets[sent]);
				if (status<0) { failure="send"; break; }
				++sent;
			} else {
				if (status!=AVERROR_EOF || done!=count || sent!=count+1)
					failure=readError ? readError:"receive_or_drain";
				break;
			}
		}
		const auto end=micros(CLOCK_MONOTONIC),cpuEnd=micros(CLOCK_PROCESS_CPUTIME_ID);
		if (display && vaDestroyImage(display,image.image_id)) failure="destroy_image";
		if (hardware && !decoder.closeSurfaces() && !failure) failure="close";
		if (failure) return error(failure,status);
		if (start<0 || end<=start || cpuStart<0 || cpuEnd<cpuStart) return error("clock");
		if (referenceOnly) {
			if (hardware || done!=pictures+unsigned(repeat!=0)) return error("reference");
			printf("N150_CPU_CLIP %s format=%s frames=%u repeats=%u pixels=OK pts=OK GPU=NOT_RUN\n",
				clip.name,ten ? "P010":"NV12",done,unsigned(repeat!=0));
			return 0;
		}
		std::sort(latency,latency+done);
		const auto rank=[&](unsigned p) { return (long long)latency[(p*done+99)/100-1]; };
		// Distinguish packet-to-plane checking from display cadence. Count
		// only the visible bytes requested via vaGetImage, not internal
		// copies or a hypothetical presentation.
		fprintf(stderr,"N150_DECODE clip=%s backend=%s decoder=%s depth=%u duration_us=%lld cpu_us=%lld "
			"YUV_read_bytes=%u latency_p50_us=%lld latency_p95_us=%lld latency_p99_us=%lld scanout=NOT_RUN\n",
			clip.name,hardware ? "VA":"CPU",selected,clip.depth,(long long)(end-start),
			(long long)(cpuEnd-cpuStart),hardware ? done*frameBytes:0,rank(50),rank(95),rank(99));
		printf("VIDEO %s %s path=%s format=%s decoded=%u synced=%u retired=%u "
			"pixels=OK close=OK drops=0 repeats=%u check_fps=%.2f cpu_pct=%.2f "
			"p95_us=%lld p99_us=%lld\n",clip.name,
			hardware ? "BLOCKED reason=VCS_receipt_missing":"SOFTWARE reason=VA_unavailable",
			hardware ? "VA":"CPU",ten ? "P010":"NV12",done,hardware ? done:0,
			hardware ? done:0,unsigned(repeat!=0),1000000.0*done/(end-start),
			100.0*(cpuEnd-cpuStart)/(end-start),rank(95),rank(99));
		return 0;
	}

	// Decoder calls offer only after checking ownership and vaSyncSurface2.
	bool offer(VADisplay d,const AVFrame& f,int64_t stamp)
	{
		readError="VA_picture_or_PTS";
		if (!d || held || !picture(f,stamp) || f.format!=AV_PIX_FMT_VAAPI) return false;
		const auto& pool=*reinterpret_cast<const AVHWFramesContext*>(f.hw_frames_ctx->data);
		if (pool.width!=int(width) || pool.height!=int(height)
			|| pool.sw_format!=(ten ? AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12)) return false;
		const auto id=VASurfaceID(uintptr_t(f.data[3]));
		if (done+1==repeat) replayId=id;
		if (done==pictures && id!=replayId) { readError="repeat_surface"; return false; }
		readError="VA_image";
		if (!display) {
			VAImageFormat fmt{};
			fmt.fourcc=ten ? VA_FOURCC_P010:VA_FOURCC_NV12;
			fmt.byte_order=VA_LSB_FIRST;
			fmt.bits_per_pixel=ten ? 24:12;
			if (vaCreateImage(d,&fmt,width,height,&image)) return false;
			display=d;
		}
		if (d!=display || !n150_gl::VaTransfer::layout(image,width,height,ten)
			|| vaGetImage(d,id,0,0,width,height,image.image_id)) return false;
		void* mapped=nullptr;
		if (vaMapBuffer(d,image.buf,&mapped)) return false;
		const unsigned row=width*(ten ? 2:1);
		const auto* expected=reference+done*frameBytes;
		bool exact=mapped;
		for (unsigned p=0;exact && p<2;++p) {
			for (unsigned y=0;y<(height>>p);++y) {
				const auto* bytes=static_cast<uint8_t*>(mapped)+image.offsets[p]+y*image.pitches[p];
				if (memcmp(bytes,expected,row)) { exact=false; break; }
				expected+=row;
			}
		}
		if (vaUnmapBuffer(d,image.buf)) { readError="VA_unmap"; return false; }
		if (!exact) { readError="VA_pixels"; return false; }
		readError=nullptr;
		held=&f;
		return true;
	}
	bool retired(const AVFrame& f)
	{
		if (held!=&f) return false;
		held=nullptr;
		return true;
	}
private:
	int error(const char* reason,int status=0) const
	{
		printf("VIDEO %s FAIL reason=%s rc=%d verified=%u path=%s\n",
			clip.name,reason,status,done,hardware ? "VA":"preflight_or_CPU");
		return hardware ? 2:1;
	}
	FILE* openClip(const char* ext) const
	{
		char path[128];
		const int len=snprintf(path,sizeof(path),"/boot/system/data/n150-test/%s.%s",clip.name,ext);
		return len>0 && size_t(len)<sizeof(path) ? fopen(path,"rb"):nullptr;
	}
	bool load()
	{
		FILE* mkv=openClip("mkv");
		FILE* meta=openClip("nvp");
		bool ok=mkv && meta && read(mkv,meta);
		if (mkv && fclose(mkv)) ok=false;
		if (meta && fclose(meta)) ok=false;
		return ok;
	}
	bool read(FILE* mkv,FILE* meta)
	{
		// NVP1 little-endian uint32_t fields, x86-64 Live only.
		uint32_t h[8];
		const unsigned codec=clip.codec==AV_CODEC_ID_H264 ? 1:clip.codec==AV_CODEC_ID_HEVC ? 2:
			clip.codec==AV_CODEC_ID_VP9 ? 3:4;
		if (fread(h,1,sizeof(h),meta)!=sizeof(h) || memcmp(h,"NVP1",4) || h[1]!=codec
			|| h[2]!=clip.depth || h[3]!=width || h[4]!=height || h[7]>65536
			|| h[5]!=pictures+(codec>=3) || (codec>=3)!=(h[6]>0) || h[6]>=pictures) return false;
		count=h[5];
		repeat=h[6];
		unsigned end=0;
		for (unsigned i=0;i<count;++i) {
			uint32_t p[3];
			if (fread(p,1,sizeof(p),meta)!=sizeof(p) || p[0]<end || p[0]>262144
				|| p[1]==0 || p[1]>65536 || p[0]+p[1]>262144 || p[2]>300000
				|| p[2]*30+30000<i*1000000 || p[2]*30>i*1000000+30000) return false;
			end=p[0]+p[1];
			auto* packet=packets[i]=av_packet_alloc();
			if (!packet || av_new_packet(packet,p[1]) || fseek(mkv,p[0],SEEK_SET)
				|| fread(packet->data,1,p[1],mkv)!=p[1]) return false;
			packet->pts=packet->dts=p[2];
			packet->duration=33333;
			if (!i) packet->flags=AV_PKT_FLAG_KEY;
		}
		src=avcodec_alloc_context3(nullptr);
		frame=av_frame_alloc();
		if (!src || !frame) return false;
		src->codec_id=clip.codec;
		src->width=width;
		src->height=height;
		src->thread_count=1;
		src->pkt_timebase={1,1000000};
		src->err_recognition=AV_EF_EXPLODE|AV_EF_CAREFUL;
		src->color_range=AVCOL_RANGE_MPEG;
		src->colorspace=AVCOL_SPC_BT709;
		src->color_trc=AVCOL_TRC_BT709;
		src->color_primaries=AVCOL_PRI_BT709;
		if (h[7]) {
			src->extradata_size=h[7];
			src->extradata=static_cast<uint8_t*>(av_mallocz(h[7]+AV_INPUT_BUFFER_PADDING_SIZE));
			if (!src->extradata || fread(src->extradata,1,h[7],meta)!=h[7]) return false;
		}
		reference=static_cast<uint8_t*>(av_mallocz(count*frameBytes));
		return reference && fread(reference,frameBytes,count,meta)==count
			&& fgetc(meta)==EOF && !ferror(meta)
			&& (!repeat || !memcmp(reference+(repeat-1)*frameBytes,
				reference+pictures*frameBytes,frameBytes));
	}
	bool picture(const AVFrame& f,int64_t pts)
	{
		const auto now=micros(CLOCK_MONOTONIC);
		if (done>=count || pts!=packets[done]->pts || sentAt[done]<=0 || now<sentAt[done]
			|| f.width!=int(width) || f.height!=int(height) || f.decode_error_flags
			|| f.crop_top || f.crop_bottom || f.crop_left || f.crop_right
			|| f.flags&(AV_FRAME_FLAG_DISCARD|AV_FRAME_FLAG_CORRUPT|AV_FRAME_FLAG_INTERLACED))
			return false;
		latency[done]=now-sentAt[done];
		return true;
	}
	bool checkCpu()
	{
		int64_t stamp;
		if (!n150_media::decodedTime(*frame,src->pkt_timebase,stamp) || !picture(*frame,stamp)
			|| frame->hw_frames_ctx || !Run002CpuPlanes(frame)
			|| frame->format!=(ten ? AV_PIX_FMT_YUV420P10LE:AV_PIX_FMT_YUV420P)) return false;
		const auto* expected=reference+done*frameBytes;
		// Compare planar FFmpeg without invoking swscale. P010 stores each
		// 10-bit sample in the high bits of a little-endian word.
		for (unsigned p=0;p<2;++p) {
			for (unsigned y=0;y<(height>>p);++y) {
				for (unsigned x=0;x<width;++x) {
					const unsigned plane=p ? 1+(x&1):0;
					const auto* row=frame->data[plane]+y*size_t(frame->linesize[plane]);
					if (ten) {
						uint16_t value,want;
						memcpy(&value,row+2*(x>>p),2);
						memcpy(&want,expected,2);
						if ((value<<6)!=want) return false;
						expected+=2;
					} else if (row[x>>p]!=*expected++) return false;
				}
			}
		}
		return true;
	}
	const Clip& clip;
	const bool ten;
	const unsigned frameBytes;
	bool hardware=false;
	unsigned count=0,repeat=0,done=0;
	int64_t sentAt[pictures+1]{},latency[16]{};
	n150_stream::Decoder decoder;
	AVCodecContext* src=nullptr;
	AVPacket* packets[pictures+2]{};
	AVFrame* frame=nullptr;
	uint8_t* reference=nullptr;
	const char* readError=nullptr;
	VADisplay display=nullptr;
	VAImage image{};
	VASurfaceID replayId=VA_INVALID_SURFACE;
	const AVFrame* held=nullptr;
};
static int cpuCorpus()
{
	// Separate process, no playback and no changes to any desktop service.
	av_log_set_level(AV_LOG_ERROR);
	for (const auto& clip:clips)
		if (Probe(clip).run(true)) return 1;
	return 0;
}
}
#endif
// N150_STREAM_END
int main(int argc,char** argv)
{
#ifdef LIBAVCODEC_VERSION_MAJOR
	const bool cpuOnly=argc==2 && argv && argv[1] && !strcmp(argv[1],"--verify-cpu-corpus");
	const bool copyAvc=argc==2 && argv && argv[1] && !strcmp(argv[1],"--copy-avc");
	const bool copyHcp=argc==2 && argv && argv[1] && !strcmp(argv[1],"--copy-hevc");
	if (cpuOnly || copyAvc || copyHcp
		|| (argc==3 && argv && argv[1] && argv[2] && !strcmp(argv[1],"--verify-stream"))) {
		if (getuid()!=geteuid() || getgid()!=getegid()
			|| !privateImage(reinterpret_cast<void*>(avcodec_version),"/boot/system/data/n150-va/libavcodec.so.60")
			|| !privateImage(reinterpret_cast<void*>(avutil_version),"/boot/system/data/n150-va/libavutil.so.58")
			|| !privateImage(reinterpret_cast<void*>(vaGetImage),"/boot/system/data/n150-va/libva.so.2")) return 1;
		if (cpuOnly) return n150_verify::cpuCorpus();
		// No RCS or EGL acquisition on the ordinary Media Kit copy path.
		// VCS owns decode. The player still converts and publishes in RAM.
		if (copyAvc || copyHcp)
			return n150_stream::copyStream(copyAvc ? n150_stream::Connection::TrustedHighIp
				:n150_stream::Connection::TrustedHcpIp);
		for (const auto& clip:n150_verify::clips)
			if (!strcmp(clip.name,argv[2])) return n150_verify::Probe(clip).run();
		return 1;
	}
#endif
	struct stat socket{};
	if (argc!=2 || !argv || !argv[1] || getuid()!=geteuid() || getgid()!=getegid()) return 1;
	const bool check=!strcmp(argv[1],"--verify-window-loader");
	if (!check && (strcmp(argv[1],"--direct") || fstat(STDIN_FILENO,&socket)
		|| !S_ISSOCK(socket.st_mode))) return 1;
	status_t status=B_ERROR;
	BApplication app("application/x-vnd.RenkuOS-N150Video",&status);
	if (status!=B_OK || app.InitCheck()!=B_OK) return 1;
	WindowSink sink;
	if (check) {
		if (!n150_gl::loadEgl() || !sink.checkLibraries()
			|| n150_gl::eglGetCurrentContext()!=EGL_NO_CONTEXT
			|| n150_gl::eglGetCurrentDisplay()!=EGL_NO_DISPLAY || !sink.checkHidden())
			return 1;
		puts("N150_WINDOW_LINK=PASS EGL=private DRM=private VA=private FFmpeg=private "
			"context=none hidden_view=1 bitmaps=2 VCS=NOT_RUN GPU=NOT_RUN");
		return 0;
	}
	n150_gl::WindowWorker<WindowSink> worker(sink);
	const int rc=worker.run(argc,argv);
	sink.stats.report();
	const auto& t=worker.traffic();
	fprintf(stderr,"N150_WINDOW result=%d frames=%llu VA_bytes=%llu GL_bytes=%llu bitmap_bytes=%llu "
		"VA_reads=%llu VA_read_bytes=%llu VA_upload_bytes=%llu new_pairs=%llu updated_pairs=%llu "
		"scanout=UNTESTED\n",
		rc,(unsigned long long)t.windowCopies,(unsigned long long)t.downloadBytes,
		(unsigned long long)t.uploadBytes,(unsigned long long)t.bitmapBytes,
		(unsigned long long)t.vaReads,(unsigned long long)t.vaReadBytes,
		(unsigned long long)t.vaUploadBytes,(unsigned long long)t.vaNewPairs,
		(unsigned long long)t.vaUpdatedPairs);
	return rc;
}
