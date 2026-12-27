// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_COPY_SURFACE_H
#define RENKU_RUN002_COPY_SURFACE_H

#include "Run002CpuFrame.h"
#include "Run002SurfaceQueue.h"
#include <string.h>

namespace n150_media {

// Synchronous copy from a CPU AVFrame (e.g. after Run002EnsureCpuFrame)
// into an exclusive queue writer. The caller retains its AVFrame reference.
// Reject bad input before touching either destination plane.
inline bool copyCpuSurface(AVFrame* frame,const LinearStorage& dst)
{
	const auto& x=dst.layout;
	if (!frame || frame->hw_frames_ctx || !validStorage(dst)
		|| frame->width!=int(x.width) || frame->height!=int(x.height)) return false;
	// Planar software output and semiplanar copyback have different
	// component order and ten-bit justification. No YUVJ/full-range path.
	const bool planar=frame->format==(x.p010 ? AV_PIX_FMT_YUV420P10LE : AV_PIX_FMT_YUV420P);
	if ((!planar && frame->format!=(x.p010 ? AV_PIX_FMT_P010LE : AV_PIX_FMT_NV12))
		|| !Run002CpuPlanes(frame)) return false;

	const size_t component=x.p010 ? 2 : 1;
	const size_t cw=(x.width+1)/2,ch=(x.height+1)/2;
	const size_t rows[]{x.height,ch,ch};
	const size_t widths[]{x.width,cw*(planar ? 1 : 2),cw};
	const unsigned planes=planar ? 3 : 2;
	const auto base=reinterpret_cast<uintptr_t>(dst.base);
	for (unsigned p=0;p<planes;++p) {
		const auto at=reinterpret_cast<uintptr_t>(frame->data[p]);
		const size_t span=(rows[p]-1)*frame->linesize[p]+widths[p]*component;
		if (base<at+span && at<base+dst.mapped) return false;
	}
	// Check the final V sample too, before committing any output. Planar
	// 10-bit input stores values in bits 9:0, P010 stores them in 15:6.
	if (planar && x.p010) {
		for (unsigned p=0;p<planes;++p) for (size_t y=0;y<rows[p];++y) {
			const auto* line=frame->data[p]+y*frame->linesize[p];
			for (size_t i=0;i<widths[p];++i) if (line[2*i+1]&0xfc) return false;
		}
	}
	for (unsigned p=0;p<planes;++p) {
		auto* out=dst.base+(p ? x.uvOffset : x.yOffset);
		const auto pitch=p ? x.uvPitch : x.yPitch;
		for (size_t y=0;y<rows[p];++y) {
			auto* row=out+y*pitch;
			const auto* in=frame->data[p]+y*frame->linesize[p];
			if (!planar || (!p && !x.p010)) {
				memcpy(row,in,widths[p]*component);
				continue;
			}
			for (size_t i=0;i<widths[p];++i) {
				const size_t index=p ? 2*i+p-1 : i;
				if (x.p010) {
					row[2*index]=uint8_t(in[2*i]<<6);
					row[2*index+1]=uint8_t((in[2*i]>>2)|(in[2*i+1]<<6));
				} else row[index]=in[i];
			}
		}
	}
	return true;
}

template<size_t Count> class VaPlayback;

// Serialized CPU playback, separate from the independent-reference test path.
// Supply CPU AVFrames after decoder reordering and copyback. Only this adapter
// owns the queue. It cannot admit pending asynchronous writes or report a
// reference match. Bitmap storage belongs to the player and outlives its use
// by the target. Neither callback may reenter the adapter.
template<size_t Count>
class CpuPlayback {
	using Queue=SurfaceQueue<Count>;
public:
	using Event=typename Queue::Event;
	enum class Push { Accepted, Full, Invalid };
	struct Bitmap {
		uint8_t* bits;
		size_t length;
		uint32_t pitch;
		// Right and Left require height x width, in pixels.
		VideoRotation rotation=VideoRotation::None;
	};

	bool configure(const LinearStorage (&pool)[Count],SdrMatrix matrix)
	{
		if (fFront.bits || (matrix!=SdrMatrix::Limited601 && matrix!=SdrMatrix::Limited709)
			|| !fQueue.configure(pool)) return false;
		fMatrix=matrix;
		return true;
	}

	Push push(int64_t pts,AVFrame* decoded)
	{
		return writeSlot(pts,[&](const LinearStorage& output) {
			return copyCpuSurface(decoded,output);
		});
	}

private:
	friend class VaPlayback<Count>;

	// Only the two synchronous producers may publish unchecked playback
	// frames. A failed transfer must retire its ticket without advancing PTS.
	template<class Writer>
	Push writeSlot(int64_t pts,Writer write)
	{
		const auto previous=fQueue.fLastPts;
		if (!fQueue.fConfigured || pts<0 || pts<previous || fQueue.fSerial==UINT64_MAX)
			return Push::Invalid;
		typename Queue::Ticket ticket;
		LinearStorage output{};
		if (!fQueue.begin(pts,ticket,output)) return Push::Full;
		if (!write(output)) {
			fQueue.cancel(ticket);
			fQueue.fLastPts=previous;
			return Push::Invalid;
		}
		fQueue.find(ticket)->state=Queue::State::Ready;
		return Push::Accepted;
	}

public:
	// Supply a spare B_RGB32 bitmap. A successful swap commits the new target
	// and ends all reads from the old bitmap. Failed swaps leave it displayed.
	template<class Clock,class Swap>
	Event present(Bitmap back,Clock now,int64_t maxLate,bool offline,int64_t& wait,Swap swap)
	{
		wait=0;
		if (!fQueue.validTarget(back.bits,back.length,back.pitch,back.rotation)) return Event::Invalid;
		const auto a=reinterpret_cast<uintptr_t>(back.bits);
		const auto b=reinterpret_cast<uintptr_t>(fFront.bits);
		if (fFront.bits && a<b+fFront.length && b<a+back.length) return Event::Invalid;

		typename Queue::Frame frame{};
		const auto start=now();
		const auto result=fQueue.poll(start,maxLate,offline,wait,frame);
		if (result!=Event::Display) return result;
		auto* slot=fQueue.find(frame.ticket);
		if (!fQueue.copyBgra(frame.ticket,fMatrix,back.bits,back.length,back.pitch,back.rotation)) {
			slot->state=Queue::State::Ready;
			return Event::Invalid;
		}
		// Conversion can make a frame late. A clock rollback or a failed
		// target change keeps the same frame at the front for retry.
		const auto finish=now();
		const auto timing=Run002PresentWindow(frame.pts,finish,maxLate,offline,wait);
		if (!offline && finish<start && timing==Run002PresentDecision::OnTime) {
			slot->state=Queue::State::Ready;
			return Event::Invalid;
		}
		if (timing==Run002PresentDecision::Late) {
			fQueue.release(frame.ticket);
			return Event::Late;
		}
		if (timing!=Run002PresentDecision::OnTime || !swap(back,frame.pts)) {
			slot->state=Queue::State::Ready;
			if (timing==Run002PresentDecision::Early) return Event::Early;
			if (timing==Run002PresentDecision::Wait) return Event::Wait;
			return Event::Invalid;
		}
		fFront=back;
		fQueue.release(frame.ticket);
		return Event::Display;
	}

	void pause(bool paused) { fQueue.pause(paused); }
	void seek() { fQueue.seek(); }

	// The player must detach its target before the backing store is released.
	template<class Detach>
	bool close(Detach detach)
	{
		if (fFront.bits && !detach(fFront)) return false;
		fFront={};
		fQueue.seek();
		return fQueue.close();
	}

private:
	Queue fQueue{};
	Bitmap fFront{};
	SdrMatrix fMatrix=SdrMatrix::Limited709;
};

}
#endif
