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
#include <stdio.h>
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
	void Present(n150_gl::Box damage)
	{
		const auto source=front->Bounds(),target=Bounds();
		const bool exact=source==target;
		if (!stable || !exact) {
			DrawBitmap(front,source,target);
		} else {
			const BRect part(damage.x,damage.y,damage.x+damage.w-1,damage.y+damage.h-1);
			DrawBitmap(front,part,part);
		}
		stable=exact;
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
class WindowSink {
public:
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
		if (!window || !view || damage.x<0 || damage.y<0 || damage.w<1 || damage.h<1
			|| damage.x>windowWidth-damage.w || damage.y>windowHeight-damage.h
			|| window->LockWithTimeout(250000)!=B_OK) return false;
		// Expose events can only read the front image. DrawBitmap is
		// synchronous, so the previous front is reusable after the swap.
		const bool first=!view->front;
		view->front=&view->back();
		if (first) window->Show();
		view->Present(damage);
		window->Unlock();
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
