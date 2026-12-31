// SPDX-License-Identifier: MIT
// Private process only. AVCodecContext, its DPB, pool and device never leave it.
#pragma once
#include "Run002StreamWire.h"
#include "Run002VaDecoder.h"
#include "Run002CpuFrame.h"
#include <sys/stat.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>
extern "C" {
#include <libavutil/dict.h>
}

namespace n150_stream {
enum class Connection { General, TrustedHighIp, TrustedHcpIp, CopyVp9_8, CopyVp9_10 };
inline Connection copyMode(const char* arg)
{
	if (arg && !strcmp(arg,"--copy-avc")) return Connection::TrustedHighIp;
	if (arg && !strcmp(arg,"--copy-hevc")) return Connection::TrustedHcpIp;
	if (arg && !strcmp(arg,"--copy-vp9-8")) return Connection::CopyVp9_8;
	if (arg && !strcmp(arg,"--copy-vp9-10")) return Connection::CopyVp9_10;
	return Connection::General;
}
// Copyback v1 transmits exact visible bytes. FFmpeg's default cropping
// rounds crop_left down to retain SIMD alignment and resets the crop
// fields, which silently changes the geometry. Only this byte-copy
// protocol uses unaligned cropping; no filter or decoder receives the
// adjusted pointers. 4:2:0 origins must remain chroma-aligned.
inline bool visibleCrop(AVFrame* frame)
{
	if (!frame || (frame->format!=AV_PIX_FMT_NV12 && frame->format!=AV_PIX_FMT_P010LE)
		|| frame->width<1 || frame->height<1 || !Run002CpuPlanes(frame)
		|| frame->crop_left>=size_t(frame->width)
		|| frame->crop_right>=size_t(frame->width)-frame->crop_left
		|| frame->crop_top>=size_t(frame->height)
		|| frame->crop_bottom>=size_t(frame->height)-frame->crop_top
		|| ((frame->crop_left|frame->crop_top)&1)) return false;
	const unsigned width=frame->width-frame->crop_left-frame->crop_right;
	const unsigned height=frame->height-frame->crop_top-frame->crop_bottom;
	if (!sizeOk(width,height)) return false;
	const unsigned bytes=frame->format==AV_PIX_FMT_P010LE ? 2:1;
	uint8_t* expected[2];
	int pitch[2];
	for (unsigned i=0;i<2;++i) {
		pitch[i]=frame->linesize[i];
		// Run002CpuPlanes checked the full plane extent, and the even
		// origin is strictly inside it. These offsets cannot leave it.
		expected[i]=frame->data[i]+(frame->crop_top>>i)*size_t(pitch[i])+frame->crop_left*bytes;
	}
	return av_frame_apply_cropping(frame,AV_FRAME_CROP_UNALIGNED)>=0
		&& frame->width==int(width) && frame->height==int(height)
		&& !frame->crop_left && !frame->crop_right && !frame->crop_top && !frame->crop_bottom
		&& frame->data[0]==expected[0] && frame->data[1]==expected[1]
		&& frame->linesize[0]==pitch[0] && frame->linesize[1]==pitch[1]
		&& Run002CpuPlanes(frame);
}
class Decoder {
public:
	Decoder()=default;
	Decoder(const Decoder&)=delete;
	Decoder& operator=(const Decoder&)=delete;
	~Decoder() { finish(); }
	const char* openStage() const { return stage; }
	int deviceStatus() const { return deviceRc; }
	const char* activeDecoder() const {
		return codec && codec->codec && codec->codec->name ? codec->codec->name:"unknown";
	}
	// A GL-capable private worker may consume ready VA surfaces in-process.
	// Keep the v1 byte stream separate. No GL name, VADisplay or AVFrame
	// can be sent over the socket to the Media Kit client.
	int openSurfaces(const AVCodecContext& context,Connection mode=Connection::General,
		unsigned requiredDepth=0)
	{
		if (used || context.pkt_timebase.num!=1 || context.pkt_timebase.den!=1000000
			|| context.extradata_size<0 || unsigned(context.extradata_size)>limit
			|| (context.extradata_size && !context.extradata)) return AVERROR(EINVAL);
		struct Input {
			const AVCodecContext& codec;
			bool receive(void* p,size_t bytes) const {
				if (bytes!=size_t(codec.extradata_size)) return false;
				memcpy(p,codec.extradata,bytes);
				return true;
			}
		} input{context};
		Request q{};
		q.codec=codecBit(context.codec_id);
		q.width=context.width;
		q.height=context.height;
		q.bytes=context.extradata_size;
		used=true;
		const int result=start(q,input,&context,mode,requiredDepth);
		local=result==0;
		if (!local) finish();
		return result;
	}
	int sendSurfacePacket(const AVPacket* p)
	{
		if (!local || phase!=Idle || (p && (p->size<=0 || unsigned(p->size)>limit
			|| !p->data || (p->flags&AV_PKT_FLAG_CORRUPT) || p->side_data_elems)))
			return AVERROR(EINVAL);
		const int status=avcodec_send_packet(codec,p);
		if (restricted && status<0 && status!=AVERROR(EAGAIN) && status!=AVERROR_EOF)
			local=false;
		return status;
	}
	// The importer borrows this exact frame for the entire draw. Do not
	// send another packet or tear down its pool while a frame is in use.
	template<class Importer>
	int receiveSurface(Importer& importer)
	{
		if (!local || phase!=Idle) return AVERROR(EINVAL);
		// The importer can re-enter synchronously. Reserve the frame before
		// calling libva or the importer, and allow exactly one retirement.
		phase=Delivering;
		int64_t stamp=0;
		const auto rc=readySurface(stamp);
		if (rc<0) {
			if (rc!=AVERROR(EAGAIN) && rc!=AVERROR_EOF) local=false;
			phase=Idle;
			return rc;
		}
		if (!importer.offer(display,*frame,stamp) || !samePicture()) {
			// An importer may retain its own frame, but cannot change the
			// producer's checked identity. On an uncertain offer, never
			// reuse this worker or retry as a CPU download.
			local=false;
			return AVERROR(EIO);
		}
		borrower=&importer;
		phase=Borrowed;
		return 0;
	}
	template<class Importer>
	bool retireSurface(Importer& importer)
	{
		if (!local || phase!=Borrowed || borrower!=&importer || !samePicture()) return false;
		phase=Retiring;
		const bool accepted=importer.retired(*frame);
		if (!samePicture()) {
			// A changed frame after the callback makes the release
			// uncertain. The importer may already have released it;
			// never offer another retirement or publish another frame.
			local=false;
			return false;
		}
		if (!accepted) {
			phase=Borrowed;
			return false;
		}
		av_frame_unref(frame);
		borrower=nullptr;
		phase=Idle;
		return true;
	}
	bool closeSurfaces()
	{
		if (!local || phase!=Idle) return false;
		local=false;
		return finish();
	}
	bool serve(int fd,Connection mode=Connection::General)
	{
		if (used) return false;
		used=true;
		Pipe pipe(fd);
		const auto abi=mode==Connection::General ? version:copyVersion;
		for (uint64_t id=1;id;++id) {
			Request q{};
			Reply r{};
			r.abi=abi;
			r.serial=id;
			// A paused track can be idle for a long time. Once a command
			// begins, the client's timeout also bounds a stalled child.
			if (!pipe.start(2147483647) || !pipe.receive(&q,sizeof(q)) || q.abi!=abi
				|| q.serial!=id || q.reserved || q.bytes>limit || q.key>1
				|| (id==1)!=(q.op==Open) || !pipe.start()) return false;
			int result=process(q,r,pipe,mode);
			if (result==0) r.status=q.op==Receive ? Frame : Success;
			else if (result==AVERROR(EAGAIN)) r.status=Again;
			else if (result==AVERROR_EOF) r.status=End;
			else r.status=Failed;
			if (!pipe.transmit(&r,sizeof(r),write) || r.status==Failed) return false;
			if (r.status==Frame && abi==copyVersion) {
				if (!writeCopy(r,pipe)) return false;
			} else if (r.status==Frame) {
				const unsigned pitch=r.width*(r.depth==10 ? 2 : 1);
				const auto emit=[&](const uint8_t* data,size_t n) { return pipe.transmit(data,n,write); };
				for (unsigned i=0;i<2;++i)
					if (!transferPlane(frame->data[i],frame->linesize[i],pitch,r.height>>i,emit))
						return false;
				av_frame_unref(frame);
			}
			if (q.op==Close) return r.status==Success;
		}
		return false;
	}
private:
	int openCodec(const AVCodec* decoder)
	{
		stage="avcodec";
		const auto rc=avcodec_open2(codec,decoder,nullptr);
		if (!rc) stage="ready";
		return rc;
	}
	bool finish()
	{
		// The iHD context must outlive its VAImage. On uncertain teardown
		// retain the device in this disposable process until the fd closes.
		// In particular the destructor must not retry a failed unmap.
		if (imageUncertain) return false;
		if (hasImage) {
			if (vaDestroyImage(display,image.image_id)!=VA_STATUS_SUCCESS) {
				imageUncertain=true;
				return false;
			}
			hasImage=false;
		}
		av_frame_free(&frame);
		av_packet_free(&packet);
		// If teardown must be retried, a retained probe still needs its
		// original display. Never retry through a freed AVHWDeviceContext.
		if (gate.releaseProbe()!=VA_STATUS_SUCCESS) return false;
		avcodec_free_context(&codec);
		return true;
	}
	template<class Input>
	int start(const Request& q,Input& pipe,const AVCodecContext* source=nullptr,
		Connection mode=Connection::General,unsigned requiredDepth=0)
	{
		hcp=mode==Connection::TrustedHcpIp;
		restricted=mode==Connection::TrustedHighIp || hcp;
		// The VP9 copy worker is bound to the exact depth on its command
		// line. No depth or profile can be selected by a socket packet.
		const unsigned vp9=mode==Connection::CopyVp9_8 ? 8:mode==Connection::CopyVp9_10 ? 10:0;
		if (vp9) {
			if (source || q.codec!=4 || !vp9CopySize(q.width,q.height) || requiredDepth)
				return AVERROR(EINVAL);
			requiredDepth=vp9;
		}
		if ((!restricted && !vp9 && mode!=Connection::General) || !sizeOk(q.width,q.height)
			|| (hcp && (q.codec!=2 || q.width>3840 || q.height>2160))
			|| (mode==Connection::TrustedHighIp && (q.codec!=1 || q.width>1920
				|| q.height>1088))) return AVERROR(EINVAL);
		const char* name=q.codec==1 ? "h264" : q.codec==2 ? "hevc"
			: q.codec==4 ? "vp9" : q.codec==8 ? "av1" : nullptr;
		const AVCodec* decoder=name ? avcodec_find_decoder_by_name(name) : nullptr;
		if (!decoder || codecBit(decoder->id)!=q.codec) return AVERROR(EINVAL);
		codec=avcodec_alloc_context3(decoder);
		frame=av_frame_alloc();
		packet=av_packet_alloc();
		if (!codec || !frame || !packet) return AVERROR(ENOMEM);
		codec->width=int(q.width);
		codec->height=int(q.height);
		codec->pkt_timebase={1,1000000};
		// VP9 may carry transfer and primaries only in the container.
		// Let FFmpeg override these defaults with the bitstream metadata.
		if (source) {
			codec->colorspace=source->colorspace;
			codec->color_range=source->color_range;
			codec->color_primaries=source->color_primaries;
			codec->color_trc=source->color_trc;
			codec->chroma_sample_location=source->chroma_sample_location;
		}
		codec->thread_count=1;
		codec->err_recognition=AV_EF_EXPLODE|AV_EF_CAREFUL;
		if (q.bytes) {
			codec->extradata=static_cast<uint8_t*>(av_mallocz(q.bytes+AV_INPUT_BUFFER_PADDING_SIZE));
			if (!codec->extradata || !pipe.receive(codec->extradata,q.bytes)) return AVERROR(EINVAL);
			codec->extradata_size=int(q.bytes);
		}
		// Native libva validates the exact render fd, QUERY, LIMITS and PCI
		// tuple during creation. Check the advertised profile on this display.
		stage="device";
		AVDictionary* options=nullptr;
		int rc=restricted ? av_dict_set(&options,"connection_type",hcp ? "renku-hcp":"renku-ip",0):0;
		if (rc>=0) rc=av_hwdevice_ctx_create(&codec->hw_device_ctx,AV_HWDEVICE_TYPE_VAAPI,
			"/dev/misc/n150_render",options,0);
		av_dict_free(&options);
		deviceRc=rc;
		if (rc<0 || !codec->hw_device_ctx || !codec->hw_device_ctx->data
			|| codec->hw_device_ctx->size<sizeof(AVHWDeviceContext)) return AVERROR(ENODEV);
		const auto* dev=reinterpret_cast<AVHWDeviceContext*>(codec->hw_device_ctx->data);
		if (!dev || !dev->hwctx || dev->type!=AV_HWDEVICE_TYPE_VAAPI) return AVERROR(ENODEV);
		display=static_cast<AVVAAPIDeviceContext*>(dev->hwctx)->display;
		stage="vendor";
		const char* vendor=display ? vaQueryVendorString(display) : nullptr;
		const char* expected=hcp ? "RenkuOS N150 HCP Main/Main10 IP subset"
			:restricted ? "RenkuOS N150 AVC High IP subset":"RenkuOS N150 native VLD";
		if (!vendor || strcmp(vendor,expected) || vaMaxNumProfiles(display)!=8)
			return AVERROR(ENODEV);
		stage="profiles";
		VAProfile profiles[8]{};
		int n=0;
		if (vaQueryConfigProfiles(display,profiles,&n) || n<=0 || n>8) return AVERROR(ENODEV);
		if (vp9 && n!=1) return AVERROR(ENODEV);
		// The fixed verification corpus knows its exact profile before
		// opening the codec. A device offering only the other bit depth
		// must be declined before FFmpeg consumes even one packet.
		if (requiredDepth) {
			const bool ten=requiredDepth==10;
			if ((!ten && requiredDepth!=8) || (q.codec==1 && ten)) return AVERROR(EINVAL);
			const auto required=q.codec==1 ? VAProfileH264High
				:q.codec==2 ? (ten ? VAProfileHEVCMain10:VAProfileHEVCMain)
				:q.codec==4 ? (ten ? VAProfileVP9Profile2:VAProfileVP9Profile0)
				:VAProfileAV1Profile0;
			bool found=false;
			for (int i=0;i<n;++i) if (profiles[i]==required) found=true;
			if (!found) return AVERROR(ENODEV);
			// AV1 shares profile 0 between NV12 and P010.
			stage="format";
			VAConfigAttrib rt{VAConfigAttribRTFormat,VA_ATTRIB_NOT_SUPPORTED};
			if (vaGetConfigAttributes(display,required,VAEntrypointVLD,&rt,1)
				|| rt.type!=VAConfigAttribRTFormat) return AVERROR(EIO);
			if (rt.value==VA_ATTRIB_NOT_SUPPORTED
				|| !(rt.value&(ten ? VA_RT_FORMAT_YUV420_10:VA_RT_FORMAT_YUV420))) return AVERROR(ENODEV);
		}
		stage="attach";
		if (hcp) {
			if (n>2 || (n==2 && profiles[0]==profiles[1])) return AVERROR(ENODEV);
			for (int i=0;i<n;++i) {
				if (profiles[i]!=VAProfileHEVCMain && profiles[i]!=VAProfileHEVCMain10)
					return AVERROR(ENODEV);
			}
			if (!gate.attach(*codec,RENKU_N150_CODEC_HCP_IP_ONLY,requiredDepth)) return AVERROR(ENODEV);
			return openCodec(decoder);
		}
		if (restricted) {
			// max_profiles is storage capacity. The IP display must expose
			// exactly one logical VA profile, even though its wire has two bits.
			if (n!=1 || profiles[0]!=VAProfileH264High
				|| !gate.attach(*codec,RENKU_N150_CODEC_AVC_IP_ONLY,requiredDepth)) return AVERROR(ENODEV);
			return openCodec(decoder);
		}
		unsigned mask=0;
		for (int i=0;i<n;++i) {
			switch (profiles[i]) {
				case VAProfileH264ConstrainedBaseline:
				case VAProfileH264Main:
				case VAProfileH264High: mask|=1; break;
				case VAProfileHEVCMain:
				case VAProfileHEVCMain10: mask|=2; break;
				case VAProfileVP9Profile0:
				case VAProfileVP9Profile2: mask|=4; break;
				case VAProfileAV1Profile0: mask|=8; break;
				default: return AVERROR(ENODEV);
			}
		}
		if (!(mask&q.codec) || !gate.attach(*codec,mask,requiredDepth)) return AVERROR(ENODEV);
		return openCodec(decoder);
	}
	// The producer's picture identity includes the presentation metadata
	// consumed by the Direct worker or the copy receiver. A valid pool and
	// timestamp alone cannot establish that the same crop or color frame
	// was presented; preserve these fields across WAIT and callbacks.
	struct PictureMetadata {
		int width=0,height=0;
		size_t left=0,top=0,right=0,bottom=0;
		int matrix=0,range=0,primaries=0,trc=0,chroma=0,type=0,flags=0;
		int64_t pts=0,best=0,duration=0;
		bool capture(const AVFrame& f,const AVHWFramesContext& pool)
		{
			if (f.width<=0 || f.height<=0 || f.width>pool.width || f.height>pool.height
				|| f.crop_left>=size_t(f.width) || f.crop_right>=size_t(f.width)-f.crop_left
				|| f.crop_top>=size_t(f.height) || f.crop_bottom>=size_t(f.height)-f.crop_top)
				return false;
			*this={f.width,f.height,f.crop_left,f.crop_top,f.crop_right,f.crop_bottom,
				f.colorspace,f.color_range,f.color_primaries,f.color_trc,f.chroma_location,
				f.pict_type,f.flags,f.pts,f.best_effort_timestamp,f.duration};
			return true;
		}
		bool matches(const AVFrame& f) const
		{
			return f.width==width && f.height==height && f.crop_left==left && f.crop_top==top
				&& f.crop_right==right && f.crop_bottom==bottom && f.colorspace==matrix
				&& f.color_range==range && f.color_primaries==primaries && f.color_trc==trc
				&& f.chroma_location==chroma && f.pict_type==type && f.flags==flags
				&& f.pts==pts && f.best_effort_timestamp==best && f.duration==duration;
		}
	};
	// One fixed VA pool per worker. A successful wait applies to one
	// allocation on that pool, not to an arbitrary frame with a reused ID.
	bool validPicture(int64_t& stamp) const
	{
		return gate.owns(*frame,stamp) && frame->format==AV_PIX_FMT_VAAPI
			&& !(frame->flags&(AV_FRAME_FLAG_DISCARD|AV_FRAME_FLAG_CORRUPT|AV_FRAME_FLAG_INTERLACED))
			&& !frame->decode_error_flags && frame->buf[0] && frame->buf[0]->buffer
			&& frame->buf[0]->data==frame->data[3];
	}
	bool samePicture() const
	{
		int64_t stamp;
		if (!validPicture(stamp) || stamp!=currentStamp || !picture.matches(*frame)
			|| frame->buf[0]->buffer!=allocation
			|| uintptr_t(frame->data[3])!=currentId || frame->hw_frames_ctx->buffer!=poolBuffer)
			return false;
		const auto* pool=reinterpret_cast<const AVHWFramesContext*>(frame->hw_frames_ctx->data);
		return pool->hwctx==targets && pool->initial_pool_size==count
			&& targets->nb_surfaces==count && targets->surface_ids==ids
			&& !memcmp(ids,snapshot,count*sizeof(*ids));
	}
	int readySurface(int64_t& stamp,uint32_t* token=nullptr)
	{
		const auto status=avcodec_receive_frame(codec,frame);
		if (status<0) return status;
		if (!validPicture(stamp)) return AVERROR_INVALIDDATA;
		const auto* pool=reinterpret_cast<const AVHWFramesContext*>(frame->hw_frames_ctx->data);
		if (!picture.capture(*frame,*pool)) return AVERROR_INVALIDDATA;
		const auto* va=static_cast<const AVVAAPIFramesContext*>(pool->hwctx);
		const uintptr_t id=uintptr_t(frame->data[3]);
		if (!va || !va->surface_ids || va->nb_surfaces!=pool->initial_pool_size
			|| (restricted && (!(hcp ? gate.hcpPoolSize(va->nb_surfaces):gate.ipPoolSize(va->nb_surfaces))
				|| (!poolBuffer && frame->pict_type!=AV_PICTURE_TYPE_I))))
			return AVERROR_INVALIDDATA;
		const auto found=surfaceToken(id,va->surface_ids,va->nb_surfaces);
		if (!found) return AVERROR_INVALIDDATA;
		if (!poolBuffer) {
			poolBuffer=frame->hw_frames_ctx->buffer;
			targets=va;
			ids=va->surface_ids;
			count=va->nb_surfaces; // bounded by surfaceToken
			for (int i=0;i<count;++i) {
				for (int j=0;j<i;++j) if (ids[j]==ids[i]) return AVERROR_INVALIDDATA;
				snapshot[i]=ids[i];
			}
		}
		allocation=frame->buf[0]->buffer;
		currentId=VASurfaceID(id);
		currentStamp=stamp;
		// WAIT is required both for a shared GPU image and a CPU download.
		if (!samePicture() || vaSyncSurface2(display,currentId,250000000)!=VA_STATUS_SUCCESS
			|| !samePicture()) return AVERROR(EIO);
		if (token) *token=found;
		return 0;
	}
	// Only the private Renku iHD worker promises packed, little-endian
	// NV12/P010 with Y first. Reuse one image for this immutable VA pool.
	// Keep the decoded AVFrame alive until both planes have been sent.
	bool readCopy(const AVHWFramesContext& pool,Reply& r)
	{
		const bool ten=pool.sw_format==AV_PIX_FMT_P010LE;
		if ((!ten && pool.sw_format!=AV_PIX_FMT_NV12) || !sizeOk(pool.width,pool.height)
			|| frame->width<1 || frame->height<1 || frame->width>pool.width
			|| frame->height>pool.height || frame->crop_left>=unsigned(frame->width)
			|| frame->crop_right>=unsigned(frame->width)-frame->crop_left
			|| frame->crop_top>=unsigned(frame->height)
			|| frame->crop_bottom>=unsigned(frame->height)-frame->crop_top
			|| ((frame->crop_top|frame->crop_left)&1)) return false;
		r.width=frame->width-frame->crop_left-frame->crop_right;
		r.height=frame->height-frame->crop_top-frame->crop_bottom;
		r.depth=ten ? 10:8;
		if (!sizeOk(r.width,r.height)) return false;
		const unsigned b=ten ? 2:1;
		const unsigned stride=pool.width*b,yBytes=stride*pool.height;
		const unsigned fourcc=ten ? VA_FOURCC_P010:VA_FOURCC_NV12;
		if (!hasImage) {
			VAImageFormat fmt{};
			fmt.fourcc=fourcc;
			fmt.byte_order=VA_LSB_FIRST;
			fmt.bits_per_pixel=12*b;
			if (vaCreateImage(display,&fmt,pool.width,pool.height,&image)) return false;
			hasImage=true;
		}
		return image.image_id!=VA_INVALID_ID && image.buf!=VA_INVALID_ID
			&& image.format.fourcc==fourcc && image.format.byte_order==VA_LSB_FIRST
			&& image.format.bits_per_pixel==12*b && image.num_planes==2
			&& image.width==pool.width && image.height==pool.height
			&& image.pitches[0]==stride && image.pitches[1]==stride
			&& !image.offsets[0] && image.offsets[1]==yBytes && image.data_size==yBytes*3/2
			&& !vaGetImage(display,currentId,0,0,pool.width,pool.height,image.image_id)
			&& samePicture();
	}
	bool writeCopy(const Reply& r,Pipe& pipe)
	{
		void* mapped=nullptr;
		if (!hasImage || vaMapBuffer(display,image.buf,&mapped)) return false;
		const auto emit=[&](const uint8_t* data,size_t n) { return pipe.transmit(data,n,write); };
		const unsigned b=r.depth==10 ? 2:1;
		bool sent=mapped && uintptr_t(mapped)<=UINTPTR_MAX-image.data_size && samePicture();
		for (unsigned i=0;sent && i<2;++i) {
			const auto offset=image.offsets[i]+(picture.top>>i)*image.pitches[i]+picture.left*b;
			sent=transferPlane(static_cast<uint8_t*>(mapped)+offset,image.pitches[i],
				r.width*b,r.height>>i,emit);
		}
		if (vaUnmapBuffer(display,image.buf)!=VA_STATUS_SUCCESS) {
			imageUncertain=true;
			return false;
		}
		if (!sent || !samePicture()) return false;
		av_frame_unref(frame);
		const CopyDone done{r.serial,r.abi,r.bytes};
		return pipe.transmit(&done,sizeof(done),write);
	}
	int receive(Reply& r)
	{
		uint32_t token=0;
		const auto status=readySurface(r.stamp,&token);
		if (status<0) return status;
		const auto* pool=reinterpret_cast<AVHWFramesContext*>(frame->hw_frames_ctx->data);
		if (r.abi==copyVersion) {
			if (!readCopy(*pool,r)) return AVERROR(EIO);
		} else {
			if (Run002EnsureCpuFrame(frame,pool->sw_format)<0 || !visibleCrop(frame))
				return AVERROR(EIO);
			r.width=frame->width;
			r.height=frame->height;
			r.depth=frame->format==AV_PIX_FMT_NV12 ? 8 : 10;
		}
		r.surface=token;
		r.bytes=r.width*r.height*3/2*(r.depth==10 ? 2 : 1);
		r.matrix=frame->colorspace;
		r.range=frame->color_range;
		r.trc=frame->color_trc;
		r.primaries=frame->color_primaries;
		r.chroma=frame->chroma_location;
		return 0;
	}
	int process(const Request& q,Reply& r,Pipe& pipe,Connection mode)
	{
		if (q.op==Open) return start(q,pipe,nullptr,mode);
		if (!codec || !avcodec_is_open(codec) || q.width || q.height || q.codec
			|| (q.op!=Send && (q.bytes || q.key))) return AVERROR(EINVAL);
		switch (q.op) {
			case Close: return finish() ? 0 : AVERROR(EIO);
			case Receive: return receive(r);
			case Drain: return avcodec_send_packet(codec,nullptr);
			case Send: {
				if (!q.bytes || av_new_packet(packet,int(q.bytes))<0
					|| !pipe.receive(packet->data,q.bytes)) return AVERROR(EINVAL);
				packet->pts=q.pts;
				packet->dts=q.dts;
				packet->duration=q.duration;
				packet->flags=q.key ? AV_PKT_FLAG_KEY : 0;
				int status=avcodec_send_packet(codec,packet);
				av_packet_unref(packet);
				return status;
			}
			default: return AVERROR(EINVAL);
		}
	}
	enum Phase { Idle, Delivering, Borrowed, Retiring } phase=Idle;
	const char* stage="input";
	int deviceRc=0;
	const void* borrower=nullptr;
	const AVBuffer *poolBuffer=nullptr,*allocation=nullptr;
	const AVVAAPIFramesContext* targets=nullptr;
	const VASurfaceID* ids=nullptr;
	VASurfaceID snapshot[64]{},currentId=VA_INVALID_SURFACE;
	int count=0;
	int64_t currentStamp=0;
	PictureMetadata picture;
	bool used=false,local=false,restricted=false,hcp=false;
	AVCodecContext* codec=nullptr;
	AVPacket* packet=nullptr;
	AVFrame* frame=nullptr;
	VAImage image{};
	bool hasImage=false,imageUncertain=false;
	VADisplay display=nullptr;
	n150_media::VaDecoder gate;
};

// The trusted subset is selected by the private worker invocation.
// It cannot be negotiated or changed by packet data on the socket.
inline int copyStream(Connection mode)
{
	// Called exclusively by the disposable child, never in Media Kit.
	struct stat input{};
	if (fstat(STDIN_FILENO,&input) || !S_ISSOCK(input.st_mode)) return 1;
	int flags=fcntl(STDIN_FILENO,F_GETFL);
	if (flags<0 || (flags&O_ACCMODE)!=O_RDWR || fcntl(STDIN_FILENO,F_SETFL,flags|O_NONBLOCK)
		|| signal(SIGPIPE,SIG_IGN)==SIG_ERR) return 1;
	n150_stream::Decoder decoder;
	return decoder.serve(STDIN_FILENO,mode) ? 0 : 1;
}
}

extern "C" int n150_va_decode_stream_v1()
{
	return n150_stream::copyStream(n150_stream::Connection::General);
}
