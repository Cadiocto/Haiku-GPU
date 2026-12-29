// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_VIDEO_SESSION_H
#define RENKU_N150_VIDEO_SESSION_H

#include "../research/tl17-window/present/DesktopVideo.h"
#include "../media/Run002PlaneProtocol.h"

namespace n150_gl {

// Caller declares how the producer acquired the textures. A shared texture
// or a renderer string alone says nothing about a particular VCS submission.
enum class VideoPath { Shared, SoftwareUpload, DownloadUpload };
enum class VideoState { Empty, Idle, Ready, Drawn, Sent, Draining, Lost };
struct VideoTraffic {
	uint64_t offered=0,shared=0,software=0,downloaded=0;
	uint64_t uploadBytes=0,downloadBytes=0,bitmapBytes=0;
	// Successful operations in the VAImage path, including copies that
	// preceded an unsuccessful map, unmap or offer. Count texel payload
	// only. The driver may move padding internally.
	uint64_t vaReads=0,vaReadBytes=0,vaUploadBytes=0,vaNewPairs=0,vaUpdatedPairs=0;
	uint64_t draws=0,windowCopies=0,swaps=0,acknowledged=0,released=0,canceled=0,restored=0;
};
struct VideoSwap {
	n150_ipc::Tag frame{};
	Ticket desktop{};
	uint64_t output=0,serial=0;
	bool equals(const VideoSwap& other) const {
		return frame.equals(other.frame) && desktop.texture==other.desktop.texture
			&& desktop.serial==other.desktop.serial && output==other.output && serial==other.serial;
	}
};

// One serialized producer, one dedicated presentation context in the same
// share group, and at most one pair of video textures in flight. All calls
// are nonblocking except the owner's swap. Never wait under an overlay lock.
// A Lost session retains both resources until the owner recovers the contexts.
class VideoSession {
public:
	VideoSession()=default;
	VideoSession(const VideoSession&)=delete;
	VideoSession& operator=(const VideoSession&)=delete;
	VideoState state() const { return phase; }
	bool onProducer() const { return writer && producer(); }
	const VideoTraffic& traffic() const { return stats; }

	// The production default refuses software. The display owner supplies
	// an already established window of physical size 1200x1920.
	bool start(EGLContext producer,uint64_t output,Adapter required=Adapter::Iris,bool toWindow=false,bool private1080=false)
	{
		auto ctx=eglGetCurrentContext();
		if (phase!=VideoState::Empty || !producer || producer==ctx || !ctx || !output)
			return false;
		display=eglGetCurrentDisplay();
		surface=eglGetCurrentSurface(EGL_DRAW);
		if ((!toWindow && !eglSwapInterval(display,1)) || !compositor.init(output,required,toWindow,private1080)) return false;
		windowCopy=toWindow;
		writer=producer;
		reader=ctx;
		binding=output;
		phase=VideoState::Idle;
		return true;
	}

	// Start at 1. Seek increments exactly once after the old stream drains.
	bool begin(uint64_t epoch) { return phase==VideoState::Idle && order.begin(epoch); }

	// Hold both texture names and their storage immutable until release().
	// Queue the fence in the producer after both planes are ready. External
	// imports require the native decoder's acquire before this GL fence.
	bool offer(n150_ipc::Tag tag,const Planes& planes,Box picture,VideoPath path)
	{
		if (phase!=VideoState::Idle || !producer() || !planes.y || !planes.uv
			|| planes.y==planes.uv || planes.v || !glIsTexture(planes.y) || !glIsTexture(planes.uv)
			|| planes.width<1 || planes.height<1 || planes.width>16384 || planes.height>16384
			|| (planes.matrix!=n150_media::SdrMatrix::Limited601
				&& planes.matrix!=n150_media::SdrMatrix::Limited709)
			|| (path!=VideoPath::Shared && path!=VideoPath::SoftwareUpload
				&& path!=VideoPath::DownloadUpload)) return false;
		if (planes.pairs1080 && (!windowCopy || !compositor.supportsPairs()
			|| path!=VideoPath::DownloadUpload || !DesktopVideo::pairGeometry(planes,picture)))
			return false;
		if (picture.x || picture.y || picture.w || picture.h) {
			if (picture.x<0 || picture.y<0 || picture.w<1 || picture.h<1
				|| picture.x>planes.width-picture.w || picture.y>planes.height-picture.h)
				return false;
		}
		if (glGetError()!=GL_NO_ERROR || !order.take(tag)) return false;
		produced=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		glFlush();
		if (!produced || glGetError()!=GL_NO_ERROR) return lost();
		video=planes;
		crop=picture;
		pending={tag,{},binding,0};
		++stats.offered;
		if (path==VideoPath::Shared) ++stats.shared;
		else {
			const auto w=uint64_t(planes.width),h=uint64_t(planes.height);
			const auto bytes=(w*h+2*((w+1)/2)*((h+1)/2))*(planes.ten ? 2:1);
			stats.uploadBytes+=planes.uploadBytes(bytes);
			if (path==VideoPath::SoftwareUpload) ++stats.software;
			else {
				++stats.downloaded;
				stats.downloadBytes+=bytes;
			}
		}
		phase=VideoState::Ready;
		return true;
	}

	// Input is already in presentation order. The media clock and PTS are
	// expressed in microseconds on the same timeline; do not present early.
	bool draw(Exchange& desk,Ticket scene,uint64_t output,int angle,n150_ipc::Tag frame,
		int64_t mediaUs,Box target,const Box* visible,unsigned count,unsigned opacity=255)
	{
		if (phase!=VideoState::Ready || !consumer() || output!=binding
			|| mediaUs<0 || frame.ptsUs>uint64_t(mediaUs) || !order.owns(frame)
			|| !count || count>16 || opacity>255 || !visible || (windowCopy ? angle!=0:(angle!=90 && angle!=270))
			|| stats.swaps==UINT64_MAX || desk.state()!=State::Ready) return false;
		VideoView view{};
		view.planes=video;
		view.picture=crop;
		view.target=target;
		view.opacity=opacity;
		view.generation=binding;
		view.count=count;
		for (unsigned i=0;i<count;++i) view.visible[i]=visible[i];
		if (!glIsSync(produced)) return lost();
		glWaitSync(produced,0,GL_TIMEOUT_IGNORED);
		if (glGetError()!=GL_NO_ERROR || !identity(1,video.y) || !identity(2,video.uv))
			return lost();
		if (!compositor.draw(desk,scene,output,angle,&view,windowCopy)) {
			// Geometry or a stale desktop ticket did not consume anything.
			if (desk.state()!=State::Ready) return lost();
			return false;
		}
		pending.desktop=scene;
		++stats.draws;
		phase=VideoState::Drawn;
		return true;
	}

	Box picture() const { return crop; }

	// The separate application window owns a complete CPU copy. Never
	// count it as an EGL swap, a physical receipt or a zero-copy frame.
	// Only the private fixed-background window can retain its black bars.
	// An area is in bitmap pixels, not in the 1920x1200 shader coordinates.
	bool copyWindow(n150_ipc::Tag frame,void* pixels,size_t length,VideoSwap& ticket,
		Box area={0,0,windowWidth,windowHeight})
	{
		constexpr size_t bytes=windowWidth*windowHeight*4;
		if (!windowCopy || phase!=VideoState::Drawn || !consumer() || !order.owns(frame)
			|| !pixels || length!=bytes || stats.bitmapBytes>UINT64_MAX-bytes
			|| stats.windowCopies==UINT64_MAX || area.x<0 || area.y<0 || area.w<1 || area.h<1
			|| area.x>windowWidth-area.w || area.y>windowHeight-area.h) return false;
		glBindBuffer(GL_PIXEL_PACK_BUFFER,0);
		glPixelStorei(GL_PACK_ALIGNMENT,4);
		glPixelStorei(GL_PACK_ROW_LENGTH,windowWidth);
		glPixelStorei(GL_PACK_SKIP_ROWS,0);
		glPixelStorei(GL_PACK_SKIP_PIXELS,0);
		if (glGetError()!=GL_NO_ERROR) return lost();
		auto* dst=static_cast<uint8_t*>(pixels)+4*(area.y*windowWidth+area.x);
		glReadPixels(area.x,area.y,area.w,area.h,GL_BGRA,GL_UNSIGNED_BYTE,dst);
		glPixelStorei(GL_PACK_ROW_LENGTH,0);
		consumed=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		glFlush();
		if (!consumed || glGetError()!=GL_NO_ERROR) return lost();
		stats.bitmapBytes+=uint64_t(area.w)*area.h*4;
		pending.serial=++stats.windowCopies;
		ticket=pending;
		phase=VideoState::Draining;
		return true;
	}

	// A successful EGL swap is submission only. It cannot certify scanout.
	bool swap(n150_ipc::Tag frame,VideoSwap& ticket)
	{
		if (windowCopy || phase!=VideoState::Drawn || !consumer() || !order.owns(frame)) return false;
		if (!send()) return lost();
		consumed=glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0);
		glFlush();
		if (!consumed || glGetError()!=GL_NO_ERROR) return lost();
		pending.serial=++stats.swaps;
		ticket=pending;
		phase=VideoState::Sent;
		return true;
	}

	// Called ONLY by the display owner after the matching presentation
	// acknowledgement. EGL alone never fabricates this signal. The host
	// pbuffer fixture supplies an explicitly simulated acknowledgement.
	bool acknowledge(const VideoSwap& ticket)
	{
		if (phase!=VideoState::Sent || !pending.equals(ticket)) return false;
		phase=VideoState::Draining;
		++stats.acknowledged;
		return true;
	}

	// Poll in the producer without making any other frame reusable.
	bool release(const VideoSwap& ticket)
	{
		if (phase!=VideoState::Draining || !producer() || !pending.equals(ticket)
			|| !done(consumed)) return false;
		glDeleteSync(consumed);
		consumed=nullptr;
		if (!retire()) return false;
		++stats.released;
		return true;
	}

	// Cancel only BEFORE a successful draw. The read fence does not exist
	// yet and the desktop ticket remains available for full restoration.
	bool cancel(n150_ipc::Tag frame)
	{
		if (phase!=VideoState::Ready || !producer() || !order.owns(frame)
			|| !done(produced) || !retire()) return false;
		++stats.canceled;
		return true;
	}

	bool restore(Exchange& desk,Ticket scene,uint64_t output,int angle)
	{
		if (windowCopy || phase!=VideoState::Idle || !consumer() || output!=binding) return false;
		if (!compositor.draw(desk,scene,output,angle,nullptr)) {
			if (desk.state()==State::Lost) return lost();
			return false;
		}
		if (!send()) return lost();
		++stats.restored;
		return true;
	}

	bool close()
	{
		if (phase!=VideoState::Idle || !consumer()) return false;
		if (!compositor.close()) return lost();
		phase=VideoState::Empty;
		return true;
	}
private:
	friend class VaTransfer;
	bool producer() const {
		return eglGetCurrentContext()==writer && eglGetCurrentDisplay()==display;
	}
	bool consumer() const {
		return eglGetCurrentContext()==reader && eglGetCurrentDisplay()==display
			&& eglGetCurrentSurface(EGL_DRAW)==surface;
	}
	bool send() {
		if (glGetError()!=GL_NO_ERROR || !eglSwapBuffers(display,surface)) return false;
#ifdef __HAIKU__
		// The Intel Haiku EGL window backend transfers the whole image
		// to BBitmap. This is separate from the decoder transfer.
		stats.bitmapBytes+=1200*1920*4;
#endif
		return true;
	}
	static bool identity(unsigned unit,GLuint texture) {
		if (!glIsTexture(texture)) return false;
		glActiveTexture(GL_TEXTURE0+unit);
		glBindTexture(GL_TEXTURE_2D,texture);
		GLint swizzle[4]{};
		glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_SWIZZLE_RGBA,swizzle);
		return glGetError()==GL_NO_ERROR && swizzle[0]==GL_RED && swizzle[1]==GL_GREEN
			&& swizzle[2]==GL_BLUE && swizzle[3]==GL_ALPHA;
	}
	bool done(GLsync fence) {
		if (!glIsSync(fence)) return lost();
		const auto rc=glClientWaitSync(fence,0,0);
		if (glGetError()!=GL_NO_ERROR) return lost();
		if (rc==GL_TIMEOUT_EXPIRED) return false;
		if (rc!=GL_ALREADY_SIGNALED && rc!=GL_CONDITION_SATISFIED) return lost();
		return true;
	}
	bool retire() {
		glDeleteSync(produced);
		produced=nullptr;
		if (glGetError()!=GL_NO_ERROR || !order.release(pending.frame)) return lost();
		pending={};
		video={};
		phase=VideoState::Idle;
		return true;
	}
	bool lost() { phase=VideoState::Lost; return false; }
	EGLDisplay display=EGL_NO_DISPLAY;
	EGLSurface surface=EGL_NO_SURFACE;
	EGLContext writer=EGL_NO_CONTEXT,reader=EGL_NO_CONTEXT;
	GLsync produced=nullptr,consumed=nullptr;
	VideoState phase=VideoState::Empty;
	DesktopVideo compositor;
	n150_ipc::Order order;
	uint64_t binding=0;
	bool windowCopy=false;
	VideoTraffic stats{};
	VideoSwap pending{};
	Planes video{};
	Box crop{};
};

} // namespace n150_gl
#endif
