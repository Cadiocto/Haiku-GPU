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
int main(int argc,char** argv)
{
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
