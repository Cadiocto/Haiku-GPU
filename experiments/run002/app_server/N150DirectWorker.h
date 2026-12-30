// SPDX-License-Identifier: MIT
#pragma once
#include "N150DirectProtocol.h"
#include "N150DirectGeometry.h"
#include "N150DirectDisplay.h"
#include "N150VaTransfer.h"
#include "Run002StreamWorker.h"
#include <type_traits>

namespace n150_direct {
// The decoder owns the exact synced AVFrame until retireSurface. Defer the
// window copy until the client commits to presenting that frame. Preroll,
// late-frame catch-up and a pending seek require no CPU or GL image.
class WindowTransfer {
public:
	explicit WindowTransfer(n150_gl::VideoSession& session):owner(session),view(session) {}
	bool begin(uint64_t generation) { return view.begin(generation); }
	bool offer(VADisplay d,AVFrame& input,int64_t stamp)
	{
		n150_media::SdrMatrix matrix;
		if (pending || !d || stamp<=last || view.lost() || !owner.onProducer()
			|| owner.state()!=n150_gl::VideoState::Idle
			|| input.width<=0 || input.height<=0 || input.crop_left>=size_t(input.width)
			|| input.crop_right>=input.width-input.crop_left || input.crop_top>=size_t(input.height)
			|| input.crop_bottom>=input.height-input.crop_top
			|| !n150_gl::AvPlaneUpload::describe(input,matrix,true)) return false;
		pending=&input;
		display=d;
		last=stamp;
		return true;
	}
	bool prepare(int64_t stamp)
	{
		return pending && !discarded && !uploaded && last==stamp
			&& (uploaded=view.offer(display,*pending,stamp));
	}
	bool discard()
	{
		return pending && !discarded && !uploaded && !view.lost() && (discarded=true);
	}
	n150_ipc::Tag token() const { return view.token(); }
	bool release(const n150_gl::VideoSwap& swap) { return uploaded && view.release(swap); }
	bool retired(const AVFrame& frame)
	{
		if (pending!=&frame || (uploaded ? !view.retired(frame):!discarded)) return false;
		pending=nullptr;
		display=nullptr;
		discarded=uploaded=false;
		return true;
	}
	bool close() { return !pending && view.close(); }
private:
	n150_gl::VideoSession& owner;
	n150_gl::VaTransfer view;
	AVFrame* pending=nullptr;
	VADisplay display=nullptr;
	int64_t last=-1;
	bool discarded=false,uploaded=false;
};

// A receiver is local to the private FFmpeg worker. The producer GL
// context is current throughout receive, offer and retirement. Display
// must return with that context current, after the physical acknowledgement
// and release of the exact lease. Decoder::retireSurface verifies release.
template<class Importer,class Display>
class Receiver {
	using Request=n150_stream::Request;
	using Reply=n150_stream::Reply;
	using Pipe=n150_stream::Pipe;
public:
	Receiver(Importer& view,Display& owner):source(view),display(owner) {}
	Receiver(const Receiver&)=delete;
	Receiver& operator=(const Receiver&)=delete;
	bool serve(int fd)
	{
		struct stat input{};
		if (used || fstat(fd,&input) || !S_ISSOCK(input.st_mode)) return false;
		used=true;
		const int flags=fcntl(fd,F_GETFL);
		if (flags<0 || (flags&O_ACCMODE)!=O_RDWR || fcntl(fd,F_SETFL,flags|O_NONBLOCK)
			|| signal(SIGPIPE,SIG_IGN)==SIG_ERR || !source.begin(1)) return false;
		Pipe pipe(fd);
		for (uint64_t id=1;id;++id) {
			Request q{};
			Reply r{};
			r.abi=version;
			r.serial=id;
			if (!pipe.start(2147483647) || !pipe.receive(&q,sizeof(q)) || q.abi!=version
				|| q.serial!=id || q.reserved || q.bytes>n150_stream::limit || q.key>1
				|| (id==1)!=(q.op==n150_stream::Open) || !pipe.start()) return false;
			const int rc=process(q,r,pipe);
			if (rc==0) r.status=q.op==n150_stream::Receive ? n150_stream::Frame:n150_stream::Success;
			else if (rc==AVERROR(EAGAIN)) r.status=n150_stream::Again;
			else if (rc==AVERROR_EOF) r.status=n150_stream::End;
			else r.status=n150_stream::Failed;
			if (!pipe.transmit(&r,sizeof(r),write) || r.status==n150_stream::Failed) return false;
			if (q.op==n150_stream::Close) return r.status==n150_stream::Success;
		}
		return false;
	}

	// Decoder calls these with an already synced and validated VA frame.
	bool offer(VADisplay d,AVFrame& input,int64_t stamp)
	{
		if (held || !input.hw_frames_ctx || !input.hw_frames_ctx->data
			|| input.hw_frames_ctx->size<sizeof(AVHWFramesContext)) return false;
		const auto& pool=*reinterpret_cast<const AVHWFramesContext*>(input.hw_frames_ctx->data);
		const unsigned depth=pool.sw_format==AV_PIX_FMT_P010LE ? 10:
			pool.sw_format==AV_PIX_FMT_NV12 ? 8:0;
		if (!geometry.offer(input.width,input.height,input.crop_left,input.crop_top,
			input.crop_right,input.crop_bottom,depth,[&] { return source.offer(d,input,stamp); }))
			return false;
		info={};
		info.stamp=stamp;
		info.width=geometry.width();
		info.height=geometry.height();
		info.depth=depth;
		info.matrix=input.colorspace;
		info.range=input.color_range;
		info.primaries=input.color_primaries;
		info.trc=input.color_trc;
		info.chroma=input.chroma_location;
		held=true;
		return true;
	}
	bool retired(const AVFrame& frame) { return held && source.retired(frame); }
private:
	// Imported pairs belong to the display owner. A transfer worker has
	// its own VAImage and producer textures to release before the pool.
	static bool finish(WindowTransfer& view) { return view.close(); }
	static bool finish(n150_gl::VaTransfer& view) { return view.close(); }
	template<class Source> static bool finish(Source&) { return true; }
	int start(const Request& q,Pipe& pipe)
	{
		Track defaults{};
		if (q.pts || q.dts || q.duration || q.key || !n150_stream::sizeOk(q.width,q.height)
			|| !pipe.receive(&defaults,sizeof(defaults)) || !defaults.valid()
			|| !matchesCodec(defaults.reserved,q.codec))
			return AVERROR(EINVAL);
		AVCodecContext c{};
		c.codec_id=q.codec==1 ? AV_CODEC_ID_H264:q.codec==2 ? AV_CODEC_ID_HEVC
			:q.codec==4 ? AV_CODEC_ID_VP9:q.codec==8 ? AV_CODEC_ID_AV1:AV_CODEC_ID_NONE;
		c.width=q.width;
		c.height=q.height;
		c.pkt_timebase={1,1000000};
		c.colorspace=AVColorSpace(defaults.matrix);
		c.color_range=AVColorRange(defaults.range);
		c.color_primaries=AVColorPrimaries(defaults.primaries);
		c.color_trc=AVColorTransferCharacteristic(defaults.trc);
		c.chroma_sample_location=AVChromaLocation(defaults.chroma);
		c.extradata_size=q.bytes;
		if (q.bytes && !(c.extradata=static_cast<uint8_t*>(av_malloc(q.bytes)))) return AVERROR(ENOMEM);
		const auto mode=defaults.reserved==trustedHighIp ? n150_stream::Connection::TrustedHighIp
			: defaults.reserved==trustedHcpIp ? n150_stream::Connection::TrustedHcpIp
			: n150_stream::Connection::General;
		const int rc=pipe.receive(c.extradata,q.bytes) ? decoder.openSurfaces(c,mode):AVERROR(EIO);
		av_free(c.extradata);
		if (!rc && !geometry.begin(q.width,q.height)) return AVERROR(EINVAL);
		return rc;
	}

	int process(const Request& q,Reply& r,Pipe& pipe)
	{
		using namespace n150_stream;
		if (q.op==Open) return start(q,pipe);
		if (q.width || q.height || q.codec || (q.op!=Send && (q.bytes || q.key || q.dts))
			|| (q.op!=Send && q.op!=present && q.op!=discard && (q.pts || q.duration))
			|| (held && q.op!=present && q.op!=discard && q.op!=Close)) return AVERROR(EINVAL);
		switch (q.op) {
			case Close:
				if (held && (!display.cancel(source) || !decoder.retireSurface(*this)))
					return AVERROR(EIO);
				held=false;
				return finish(source) && display.close() && decoder.closeSurfaces() ? 0:AVERROR(EIO);
			case Receive: {
				const auto rc=decoder.receiveSurface(*this);
				if (rc) return rc;
				info.abi=r.abi;
				info.serial=r.serial;
				r=info;
				return 0;
			}
			case Send: {
				if (!q.bytes) return AVERROR(EINVAL);
				AVPacket* packet=av_packet_alloc();
				int rc=AVERROR(EIO);
				if (packet && av_new_packet(packet,int(q.bytes))==0
					&& pipe.receive(packet->data,q.bytes)) {
					packet->pts=q.pts;
					packet->dts=q.dts;
					packet->duration=q.duration;
					packet->flags=q.key ? AV_PKT_FLAG_KEY:0;
					rc=decoder.sendSurfacePacket(packet);
				}
				av_packet_free(&packet);
				return rc;
			}
			case Drain: return decoder.sendSurfacePacket(nullptr);
			case discard:
			case present:
				if (!held || q.pts!=info.stamp || q.serial!=info.serial+1
					|| q.duration<0 || q.duration>maxLead) return AVERROR(EINVAL);
				if (q.op==discard) {
					if (q.duration || !display.cancel(source)) return AVERROR(EIO);
				} else if (!display.present(source,q.pts,q.duration)) return AVERROR(EIO);
				if (!decoder.retireSurface(*this))
					return AVERROR(EIO);
				held=false;
				return 0;
			default: return AVERROR(EINVAL);
		}
	}
	Importer& source;
	Display& display;
	n150_stream::Decoder decoder;
	Geometry geometry;
	Reply info{};
	bool used=false,held=false;
};

// Entry point for the private child after the display owner establishes
// a verified output, desktop exchange and pool-backed plane exporter.
// The child exits on failure. Never reopen a lost session or reuse its pool.
template<class Planes,class Owner>
int run(int argc,char** argv,n150_gl::VideoSession& session,n150_gl::Exchange& desktop,
	Planes& planes,Owner& owner)
{
	if (argc!=2 || !argv || !argv[1] || strcmp(argv[1],"--direct")
		|| !session.onProducer() || session.state()!=n150_gl::VideoState::Idle) return 1;
	n150_gl::VideoImport<Planes> view(session,planes);
	DirectDisplay<Owner> display(session,desktop,owner);
	Receiver<decltype(view),decltype(display)> server(view,display);
	return server.serve(STDIN_FILENO) ? 0:1;
}

// Select the transfer path at startup, never during an in-flight offer.
// This worker accounts for both the VA read and the GL upload.
template<bool Window=false,class Owner>
int runTransfer(int argc,char** argv,n150_gl::VideoSession& session,
	n150_gl::Exchange& desktop,Owner& owner)
{
	if (argc!=2 || !argv || !argv[1] || strcmp(argv[1],"--direct")
		|| !session.onProducer() || session.state()!=n150_gl::VideoState::Idle) return 1;
	std::conditional_t<Window,WindowTransfer,n150_gl::VaTransfer> view(session);
	DirectDisplay<Owner,Window> display(session,desktop,owner);
	Receiver<decltype(view),decltype(display)> server(view,display);
	return server.serve(STDIN_FILENO) ? 0:1;
}
}
