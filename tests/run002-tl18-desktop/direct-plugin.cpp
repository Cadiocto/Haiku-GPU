// SPDX-License-Identifier: MIT
#include "Run002StreamClient.h"
#include "Run002Vaapi.h"
#include "Run002VideoPump.h"
#include "Run002CpuFrame.h"
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cstdio>
#include <cstring>
#define TRACE(...) ((void)0)
using int64=int64_t;
struct media_decode_info {};
#include "harness.inc"

#include <vector>
extern "C" {
#include <libavutil/imgutils.h>
}

// Supply the staged reader with a BPositionIO-like source. Only redirect
// the read-only Live corpus paths, never the input file being tested.
using int32=int32_t;
enum { B_MEDIA_SEEKABLE=12 };
extern "C" FILE* __real_fopen(const char*,const char*);
extern "C" FILE* __wrap_fopen(const char* name,const char* mode)
{
	static const char prefix[]="/boot/system/data/n150-test/";
	if (!strncmp(name,prefix,sizeof(prefix)-1)) {
		assert(!strcmp(mode,"rb") && getenv("N150_TEST_COPY_CLIP"));
		char local[100];
		const int len=snprintf(local,sizeof(local),"corpus/%s",name+sizeof(prefix)-1);
		assert(len>0 && len<int(sizeof(local)));
		return __real_fopen(local,mode);
	}
	return __real_fopen(name,mode);
}
struct PlayerSource {
	FILE* file=nullptr;
	void GetFlags(int32* flags) { *flags=getenv("N150_TEST_STREAMING") ? 1:B_MEDIA_SEEKABLE; }
	int GetSize(off_t* size) {
		assert(file && !fseek(file,0,SEEK_END));
		*size=ftell(file);
		return B_OK;
	}
	ssize_t ReadAt(size_t pos,void* data,size_t n) {
		assert(!fseek(file,pos,SEEK_SET));
		return fread(data,1,n,file);
	}
};
static int fSourceLock;
static PlayerSource* fSource;

// A packet with no PTS must still carry its payload through Media Kit.
// Decode both versions in software and compare all visible planes in
// display order, including delayed pictures released by draining.
static void softwareRecovery(const char* path)
{
	std::vector<uint8_t> reference;
	for (int missing=0;missing<2;++missing) {
		if (missing) assert(!setenv("RENKU_N150_PRIVATE_VA","direct",1));
		else assert(!unsetenv("RENKU_N150_PRIVATE_VA"));
		AVFormatContext* input=nullptr;
		assert(!avformat_open_input(&input,path,nullptr,nullptr));
		assert(!avformat_find_stream_info(input,nullptr) && input->nb_streams==1);
		auto* stream=input->streams[0];
		// In the private 6.1.5 build, "av1" only supports hardware.
		// Select the CPU decoder explicitly for this comparison alone.
		const auto* sw=stream->codecpar->codec_id==AV_CODEC_ID_AV1
			? avcodec_find_decoder_by_name("libdav1d"):avcodec_find_decoder(stream->codecpar->codec_id);
		auto* codec=avcodec_alloc_context3(sw);
		assert(sw && codec && !avcodec_parameters_to_context(codec,stream->codecpar));
		codec->pkt_timebase={1,1000000};
		codec->thread_count=1;
		assert(!avcodec_open2(codec,sw,nullptr));
		auto* packet=av_packet_alloc();
		auto* frame=av_frame_alloc();
		assert(packet && frame);
		unsigned packets=0,frames=0;
		std::vector<uint8_t> image;
		for (;;) {
			const auto rc=av_read_frame(input,packet);
			assert(rc==0 || rc==AVERROR_EOF);
			if (!rc) {
				if (missing && packets==6) {
					packet->pts=AV_NOPTS_VALUE;
					packet->duration=0;
				}
				StreamBase reader{*packet,stream};
				media_header h{};
				const void* ptr=nullptr;
				size_t n=0;
				assert(reader.GetNextChunk(&ptr,&n,&h)==B_OK);
				assert(ptr==packet->data && n==size_t(packet->size));
				avpacket_user_data m{};
				memcpy(&m,h.user_data,sizeof(m));
				if (missing && packets==6)
					assert(m.pts==AV_NOPTS_VALUE && h.start_time==m.dts && !m.duration);
				packet->pts=m.pts;
				packet->dts=m.dts;
				packet->duration=m.duration;
				++packets;
			}
			assert(!avcodec_send_packet(codec,rc ? nullptr:packet));
			av_packet_unref(packet);
			int r=0;
			while ((r=avcodec_receive_frame(codec,frame))==0) {
				assert(!frame->hw_frames_ctx && frame->width==128 && frame->height==80);
				const auto fmt=AVPixelFormat(frame->format);
				const int bytes=av_image_get_buffer_size(fmt,128,80,1);
				assert(bytes>0 && frames<16);
				const auto offset=image.size();
				image.resize(offset+bytes);
				assert(av_image_copy_to_buffer(image.data()+offset,bytes,frame->data,
					frame->linesize,fmt,128,80,1)==bytes);
				++frames;
			}
			assert(r==(rc ? AVERROR_EOF:AVERROR(EAGAIN)));
			if (rc) break;
		}
		assert(packets==16 && frames==16);
		if (!missing) reference.swap(image);
		else assert(image==reference);
		av_frame_free(&frame);
		av_packet_free(&packet);
		avcodec_free_context(&codec);
		avformat_close_input(&input);
	}
	puts("PASS reader CPU missing PTS and duration, 16/16 decoded images byte-exact");
}

extern "C" void checkSoftware(const char* path,const char* reference)
{
	assert(n150_stream::candidate(AV_CODEC_ID_H264,AV_PROFILE_UNKNOWN,AV_PIX_FMT_NONE));
	assert(!n150_stream::candidate(AV_CODEC_ID_H264,AV_PROFILE_H264_HIGH_10,AV_PIX_FMT_NONE));
	assert(!n150_stream::candidate(AV_CODEC_ID_HEVC,AV_PROFILE_HEVC_MAIN,AV_PIX_FMT_YUV420P10LE));
	assert(!n150_stream::candidate(AV_CODEC_ID_VP9,AV_PROFILE_VP9_2,AV_PIX_FMT_YUV420P));
	assert(!n150_stream::candidate(AV_CODEC_ID_AV1,AV_PROFILE_AV1_MAIN,AV_PIX_FMT_YUV444P));
	const bool fallback=getenv("N150_TEST_FALLBACK");
	const auto pixel=fallback ? AV_PIX_FMT_YUV420P:AV_PIX_FMT_YUV420P10LE;
	for (const char* mode:{"1","direct","auto-direct","renku-ip"}) {
		if (getenv("N150_TEST_IP") ? strcmp(mode,"renku-ip")!=0 : !strcmp(mode,"renku-ip")) continue;
		if (fallback && strcmp(mode,"auto-direct") && strcmp(mode,"renku-ip")) continue;
		assert(!setenv("RENKU_N150_PRIVATE_VA",mode,1));
		AVCodecDecoder d;
		assert(!avformat_open_input(&d.input,path,nullptr,nullptr));
		assert(!avformat_find_stream_info(d.input,nullptr) && d.input->nb_streams==1);
		auto* codecParams=d.input->streams[0]->codecpar;
		assert(codecParams->codec_id==AV_CODEC_ID_H264
			&& codecParams->profile==(fallback ? AV_PROFILE_H264_HIGH:AV_PROFILE_H264_HIGH_10));
		auto* format=&d.fInputFormat;
		memcpy(format->user_data,"avc1",5);
#include "colors.inc"
		assert(!memcmp(format->user_data,"avc1",5));
		d.fCodec=d.fContextCodec=avcodec_find_decoder_by_name("h264");
		d.fCodecContext=avcodec_alloc_context3(d.fCodec);
		assert(!avcodec_parameters_to_context(d.fCodecContext,codecParams));
		d.fCodecContext->pkt_timebase={1,1000000};
		d.fCodecContext->thread_count=1;
		// Native AVCodecDecoder has no parsed profile until the first
		// packet. Only the reader can identify High 10 this early.
		d.fCodecContext->profile=AV_PROFILE_UNKNOWN;
		d.fCodecContext->pix_fmt=AV_PIX_FMT_NONE;
		assert(n150_stream::candidate(*d.fCodecContext,false,format->user_data));
		assert(n150_stream::candidate(*d.fCodecContext,true,format->user_data)==fallback);
		assert(d._OpenVideoCodec()==B_OK && avcodec_is_open(d.fCodecContext));
		assert(!d.fRun002Stream.selected() && d._ResetTempPacket());
		auto* cpu=fopen(reference,"rb");
		assert(cpu);
		const unsigned bytes=128*80*3/(fallback?2:1);
		std::vector<uint8_t> expected(bytes),decoded(bytes);
		int64_t last=-1;
		for (unsigned i=0;i<16;++i) {
			assert(d._DecodeNextVideoFrame()==B_OK);
			const auto& frame=*d.fRawDecodedPicture;
			assert(!frame.hw_frames_ctx && frame.format==pixel
				&& frame.width==128 && frame.height==80 && frame.best_effort_timestamp>last);
			last=frame.best_effort_timestamp;
			assert(av_image_copy_to_buffer(decoded.data(),bytes,frame.data,frame.linesize,
				pixel,128,80,1)==int(bytes));
			assert(fread(expected.data(),1,bytes,cpu)==bytes && expected==decoded);
		}
		assert(d._DecodeNextVideoFrame()==B_LAST_BUFFER_ERROR && fgetc(cpu)==EOF && !fclose(cpu));
		assert(!d.fRun002Stream.frames() && !d.fRun002Stream.downloaded());
		printf("PASS Media Kit mode=%s H264 %s CPU frames=16 byte-exact VCS=NOT_RUN\n",mode,fallback?"High":"High10");
	}
}

// Interleaved PCM is independently checked against the host decoder.
static unsigned timelineRemaining;
static void pcm(const char* path)
{
	AVFormatContext* input=nullptr;
	assert(!avformat_open_input(&input,path,nullptr,nullptr));
	assert(!avformat_find_stream_info(input,nullptr) && input->nb_streams==2);
	auto* audio=input->streams[1];
	const auto* params=audio->codecpar;
	assert(params->codec_id==AV_CODEC_ID_PCM_S16LE && params->ch_layout.nb_channels==2
		&& params->sample_rate==48000);
	auto* p=av_packet_alloc();
	FILE* out=fopen("pcm.raw","wb");
	assert(p && out);
	int status;
	const unsigned rate=unsigned(atoi(getenv("N150_TIMELINE_FPS")));
	assert(rate==24 || rate==30 || rate==60);
	const bool soak=getenv("N150_TIMELINE_SOAK");
	std::vector<std::vector<uint8_t>> reference(soak ? rate : 0);
	unsigned frames=0;
	int64_t samples=0;
	while ((status=av_read_frame(input,p))==0) {
		if (p->stream_index==1) {
			assert(p->pts!=AV_NOPTS_VALUE && p->size>0 && !(p->size%4));
			const auto time=av_rescale_q(p->pts,audio->time_base,AVRational{1,1000000});
			assert(llabs(time-samples*1000000/48000)<=500);
			assert(fwrite(p->data,4,p->size/4,out)==size_t(p->size/4));
			samples+=p->size/4;
		} else if (soak) {
			// The one-GOP reference cache is sound only for an exact
			// compressed repeat with new timestamps and no reordering.
			const auto* video=input->streams[0];
			assert(!p->stream_index && p->data && p->size>0 && p->pts==p->dts && p->pts>=0
				&& bool(p->flags&AV_PKT_FLAG_KEY)==!(frames%rate)
				&& video->codecpar->codec_id==AV_CODEC_ID_H264
				&& video->codecpar->width==1920 && video->codecpar->height==1080);
			const auto time=av_rescale_q(p->pts,video->time_base,AVRational{1,1000000});
			assert(llabs(time*rate-int64_t(frames)*1000000)<=500*rate);
			auto& bytes=reference[frames%rate];
			if (frames<rate) bytes.assign(p->data,p->data+p->size);
			else assert(bytes.size()==size_t(p->size) && !memcmp(bytes.data(),p->data,bytes.size()));
			++frames;
		}
		av_packet_unref(p);
	}
#ifdef N150_TEST_VLD_MINUTE
	assert(samples==65*48000 && status==AVERROR_EOF && !fclose(out));
#else
	assert(samples>=4*48000 && samples<=60*48000 && !(samples%48000)
		&& status==AVERROR_EOF && !fclose(out));
#endif
	assert(!soak || frames==unsigned(samples/48000)*rate);
	timelineRemaining=unsigned(samples/48000-1)*rate;
	av_packet_free(&p);
	avformat_close_input(&input);
}

static AVCodecDecoder decoder;
extern "C" bool open_stream(const char* path,const char* name)
{
	if (!n150_direct::vldMinute(getenv("RENKU_N150_PRIVATE_VA"))) checkReader();
	if (getenv("N150_COPY_MODE")) assert(!setenv("RENKU_N150_PRIVATE_VA",getenv("N150_COPY_MODE"),1));
	else if (getenv("N150_TEST_OBSERVE")) assert(!setenv("RENKU_N150_PRIVATE_VA","renku-ip-copy",1));
	else if (getenv("N150_TEST_HCP")) assert(!setenv("RENKU_N150_PRIVATE_VA","renku-hcp",1));
	else if (getenv("N150_TEST_IP")) assert(!setenv("RENKU_N150_PRIVATE_VA","renku-ip",1));
	else if (getenv("N150_WINDOW")) assert(!setenv("RENKU_N150_PRIVATE_VA","auto-direct",1));
	if (getenv("N150_FRACTIONAL")) softwareRecovery(path);
	const bool timeline=getenv("N150_TIMELINE");
	if (timeline) pcm(path);
	auto& d=decoder;
	assert(!avformat_open_input(&d.input,path,nullptr,nullptr));
	assert(!avformat_find_stream_info(d.input,nullptr) && d.input->nb_streams==(timeline?2u:1u));
	d.fCodec=d.fContextCodec=avcodec_find_decoder_by_name(name);
	d.fCodecContext=avcodec_alloc_context3(d.fCodec);
	assert(!avcodec_parameters_to_context(d.fCodecContext,d.input->streams[0]->codecpar));
	d.fCodecContext->pkt_timebase={1,1000000};
	auto* format=&d.fInputFormat;
	auto* codecParams=d.input->streams[0]->codecpar;
	PlayerSource movie{};
	if (getenv("N150_TEST_COPY_CLIP") && !getenv("N150_COPY_MODE")) {
		assert((movie.file=fopen(path,"rb")));
		fSource=&movie;
	}
#include "colors.inc"
	if (movie.file) {
		assert(!fclose(movie.file));
		fSource=nullptr;
		const auto mode=n150_direct::playbackConnection("auto-direct",true,format->user_data);
		assert(mode==(getenv("N150_TEST_COPY_NEGATIVE") ? 0:
			codecParams->codec_id==AV_CODEC_ID_VP9 ? (codecParams->profile==AV_PROFILE_VP9_2
				? n150_direct::copyVp9_10:n150_direct::copyVp9_8):
			codecParams->codec_id==AV_CODEC_ID_H264 ? n150_direct::copyHighIp:n150_direct::copyHcpIp));
	}
	d.fCodecContext->colorspace=AVCOL_SPC_UNSPECIFIED;
	d.fCodecContext->color_range=AVCOL_RANGE_UNSPECIFIED;
	d.fCodecContext->color_primaries=AVCOL_PRI_UNSPECIFIED;
	d.fCodecContext->color_trc=AVCOL_TRC_UNSPECIFIED;
	d.fCodecContext->chroma_sample_location=AVCHROMA_LOC_UNSPECIFIED;
	return d._OpenVideoCodec()==B_OK && !avcodec_is_open(d.fCodecContext);
}
#ifdef N150_TEST_VLD_MINUTE
#include "Run002VideoConvert.h"
#include <va/va.h>
static FILE* samples;
extern "C" void minute_open()
{
	assert(n150_direct::vldMinute(getenv("RENKU_N150_PRIVATE_VA")));
	FILE* settings=fopen("setting","w");
	assert(settings && fprintf(settings,"%d 0 3780\n",int(VAProfileH264High))>0 && !fclose(settings));
	assert(open_stream("minute.mkv","h264") && decoder.fRun002Stream.active());
	assert(decoder._ResetTempPacket());
	samples=fopen("pcm.raw","rb");
	assert(samples);
}
extern "C" int64_t minute_audio(unsigned index)
{
	const long offset=ftell(samples);
	assert(offset==long(index)*800*4);
	uint8_t span[800*4];
	assert(fread(span,sizeof(span),1,samples)==1);
	bool any=false;
	for (unsigned i=0;i<sizeof(span);i+=4) {
		assert(span[i]==span[i+2] && span[i+1]==span[i+3]);
		any|=span[i] || span[i+1];
	}
	assert(any);
	return offset/4;
}
extern "C" void minute_frame(unsigned index,uint8_t* bitmap,unsigned bytes)
{
	assert(decoder._DecodeNextVideoFrame()==B_OK && !decoder.fRun002Stream.pending());
	auto* f=decoder.fRawDecodedPicture;
	assert(f->format==AV_PIX_FMT_NV12 && f->width==1920 && f->height==1080
		&& f->pts==int64_t((index*1000+30)/60)*1000 && f->colorspace==AVCOL_SPC_BT709
		&& f->color_range==AVCOL_RANGE_MPEG && decoder.fRun002Stream.frames()==index+1);
	assert(n150_media::convertVideoBgra(f,bitmap,bytes,1920*4)==n150_media::Conversion::Complete);
}
extern "C" void minute_close()
{
	assert(ftell(samples)==63*48000*4 && !fclose(samples));
	assert(decoder.fRun002Stream.frames()==3780 && decoder.fRun002Stream.stop());
}
#endif
extern "C" void checkNoReplay()
{
	auto& d=decoder;
	assert(d._ResetTempPacket());
	assert(d._DecodeNextVideoFrame()!=B_OK);
	assert(d.fRun002Stream.selected() && !avcodec_is_open(d.fCodecContext));
	assert(!d.fRun002Stream.frames() && !d.fRun002Stream.stop());
	puts("IP_SUBMIT_FAILURE CPU_REPLAY=0");
}
extern "C" void negotiate(bool seek,bool rewind)
{
	auto& d=decoder;
	assert(d.fCodecContext->colorspace==AVCOL_SPC_BT709
		&& d.fCodecContext->color_primaries==AVCOL_PRI_BT709
		&& d.fCodecContext->color_trc==AVCOL_TRC_BT709);
	if (seek) {
		if (rewind) {
			assert(getenv("N150_TIMELINE_SOAK") && timelineRemaining==d.fRun002Stream.frames());
			timelineRemaining+=unsigned(atoi(getenv("N150_TIMELINE_FPS")));
		}
		const auto pts=!rewind && getenv("N150_TIMELINE") ? av_rescale_q(1,AVRational{1,1},
			d.input->streams[0]->time_base):0;
		assert(!av_seek_frame(d.input,0,pts,AVSEEK_FLAG_BACKWARD));
		assert(d.fRun002Stream.seek(*d.fCodecContext));
	}
	assert(d._ResetTempPacket());
	assert(d._DecodeNextVideoFrame()==B_OK && d.fRun002Stream.pending());
}
extern "C" int64_t frame(void* data)
{
	auto& d=decoder;
	media_header h{};
	int64_t count=0;
	auto status=d._DecodeVideo(data,&count,&h,nullptr);
	if (status!=B_OK) {
		assert(!count);
		return status==B_LAST_BUFFER_ERROR ? -1:-2;
	}
	assert(count==1 && h.size_used==0 && !d.fRun002Stream.pending());
	assert(!d.fRawDecodedPicture->buf[0] && !d.fRawDecodedPicture->data[0]);
	assert(d.fRawDecodedPicture->format==AV_PIX_FMT_NONE && !d.fRun002Stream.downloaded());
	return h.start_time;
}
extern "C" void close_stream()
{
	assert(decoder.fRun002Stream.frames()==(timelineRemaining?timelineRemaining:16u) && !decoder.fRun002Stream.downloaded());
	assert(decoder.fRun002Stream.stop());
}

extern "C" void check_v1()
{
	auto& d=decoder;
	assert(!av_seek_frame(d.input,0,0,AVSEEK_FLAG_BACKWARD));
	assert(!setenv("RENKU_N150_PRIVATE_VA","1",1));
	assert(d._OpenVideoCodec()==B_OK && d._ResetTempPacket());
	auto& client=d.fRun002Stream;
	for (unsigned i=0;i<16;++i) {
		assert(d._DecodeNextVideoFrame()==B_OK && !client.pending());
		const auto& frame=*d.fRawDecodedPicture;
		if (getenv("N150_FRACTIONAL")) assert(frame.pts==((i+2*(i>=8))*100100+2)/3);
		assert(frame.format==AV_PIX_FMT_NV12 && frame.data[0] && frame.data[1]);
	}
	assert(d._DecodeNextVideoFrame()==B_LAST_BUFFER_ERROR);
	assert(client.frames()==16 && client.downloaded()==16*128*80*3/2 && client.stop());
	puts("V1 regression frames=16 NV12 PASS");
}

// No Direct claim or GL provider. Exercise two separate workers and the
// existing RAM handoff into AVCodecDecoder, with exact synthetic Y + UV.
extern "C" void checkCopy(bool ten)
{
	auto& d=decoder;
	auto& client=d.fRun002Stream;
	const bool vp9=d.fCodecContext->codec_id==AV_CODEC_ID_VP9;
	const bool hd=getenv("N150_COPY_MODE");
	const unsigned count=hd ? (getenv("N150_COPY_COUNT") ? unsigned(atoi(getenv("N150_COPY_COUNT"))):16u)
		:vp9 ? 9:8;
	assert(!hd || count==16 || count==128 || count==2070);
	const unsigned width=hd ? 1920:256,height=hd ? 1080:144;
	if (const auto* late=getenv("N150_TEST_COPY_LATE")) {
		assert(hd && count==16 && d._ResetTempPacket());
		for (unsigned i=1;i<=3;++i)
			assert(d._DecodeNextVideoFrame()==B_OK && client.frames()==i && !client.pending());
		AVFrame* shown=av_frame_clone(d.fRawDecodedPicture);
		assert(shown && shown->width==int(width) && shown->height==int(height)
			&& shown->format==(ten ? AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12)
			&& llabs(shown->pts*30-2000000LL)<=30000);
		const auto position=d.fFrame;
		if (!strcmp(late,"unmap")) {
			for (unsigned j=0;j<2;++j) {
				assert(d._DecodeNextVideoFrame()!=B_OK && !client.pending()
					&& !d.fRawDecodedPicture->data[0] && !d.fRawDecodedPicture->data[1]);
			}
		} else assert(!strcmp(late,"close"));
		assert(!client.stop() && !client.stop() && !client.seek(*d.fCodecContext));
		assert(!client.active() && client.selected() && !avcodec_is_open(d.fCodecContext)
			&& client.frames()==3 && d.fFrame==position
			&& client.downloaded()==uint64_t(3)*width*height*3/2*(ten ? 2:1));
		for (unsigned p=0;p<2;++p) for (unsigned y=0;y<(height>>p);++y) {
			const auto* row=shown->data[p]+shown->linesize[p]*y;
			for (unsigned x=0;x<width;++x) {
				const unsigned v=p ? 128:((x+3*y+3)%17<8 ? 235:16);
				if (ten) assert(!row[2*x] && row[2*x+1]==v);
				else assert(row[x]==v);
			}
		}
		av_frame_free(&shown);
		printf("PASS late=%s mode=%s depth=%u accepted=3 prior_intact=1 reopen=0 CPU_replay=0 VCS=NOT_RUN\n",
			late,getenv("N150_COPY_MODE"),ten ? 10u:8u);
		return;
	}
	unsigned prior=0;
	if (vp9 && !hd) {
		FILE* input=fopen(ten ? "corpus/vp9-10.nvp":"corpus/vp9-8.nvp","rb");
		uint32_t h[8];
		assert(input && fread(h,sizeof(h),1,input)==1 && !fclose(input)
			&& !memcmp(h,"NVP1",4) && h[1]==3 && h[2]==(ten ? 10u:8u)
			&& h[3]==256 && h[4]==144 && h[5]==9 && h[6] && h[6]<8);
		prior=h[6];
	}
	for (unsigned pass=0;pass<2;++pass) {
		if (pass) {
			assert(!av_seek_frame(d.input,0,0,AVSEEK_FLAG_BACKWARD));
			assert(client.seek(*d.fCodecContext));
		}
		assert(d._ResetTempPacket());
		for (unsigned i=1;i<=count;++i) {
			const auto tag=prior && i==9 ? prior:i;
			assert(d._DecodeNextVideoFrame()==B_OK && !client.pending());
			const auto& frame=*d.fRawDecodedPicture;
			assert(!frame.hw_frames_ctx && frame.format==(ten?AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12)
				&& frame.width==int(width) && frame.height==int(height) && frame.pts>=0
				&& llabs(frame.pts*30-1000000LL*(i-1))<=30000);
			for (unsigned p=0;p<2;++p)
				for (unsigned y=0;y<(height>>p);++y) {
					const auto* row=frame.data[p]+frame.linesize[p]*y;
					for (unsigned x=0;x<width;++x) {
						const unsigned v=p ? 128:((x+3*y+tag)%17<8 ? 235:16);
						if (ten) assert(!row[2*x] && row[2*x+1]==v);
						else assert(row[x]==v);
					}
				}
		}
		assert(d._DecodeNextVideoFrame()==B_LAST_BUFFER_ERROR && client.frames()==count
			&& client.downloaded()==uint64_t(count)*width*height*3/2*(ten?2:1));
	}
	assert(client.stop());
	if (hd) {
		printf("PASS Media Kit %s 1920x1080 workers=2 pictures=%u seek=1 exact_visible_planes=1 synthetic=1 VCS=NOT_RUN bytes_per_worker=%llu\n",
			getenv("N150_COPY_MODE"),2*count,(unsigned long long)client.downloaded());
		return;
	}
	if (vp9) printf("PASS Media Kit VP9 %d-bit, workers=2, per worker issued=8 read=9 repeat=%u VCS=NOT_RUN\n",
		ten ? 10:8,prior);
	puts("PASS Media Kit RAM, auto selected exact corpus, 2 workers, seek, all planes, synthetic VLD, VCS=NOT_RUN");
}
