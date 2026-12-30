// SPDX-License-Identifier: MIT
// Native host FFmpeg decoding and pinned Media Kit PCM loop. No sound device,
// graphics, hardware decoder or simulated presentation.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
}

using int32=int32_t;
using int64=int64_t;
using bigtime_t=int64_t;
using status_t=int;
enum { B_OK=0, B_ERROR=-1 };
struct media_header { int64 start_time=0; };
struct media_decode_info {};
#define TRACE(...) ((void)0)
#define min_c std::min

struct Packet {
	int64 pts;
	std::vector<uint8_t> data;
};

struct RawDecoder {
	// Fixture-specific setup. Use the actual pinned Decode and SeekedTo
	// definitions below, including their handling of partial input packets.
	int fInputSampleSize=2, fInputFrameSize=4, fOutputFrameSize=4;
	int fFrameRate=48000, fOutputBufferFrameCount=4096;
	struct { struct { struct { int channel_count=2; } raw_audio; } u; } fInputFormat;
	size_t fChunkSize=0, cursor=0;
	int64 fStartTime=0;
	const void* fChunkBuffer=nullptr;
	void (*fSwapOutput)(void*,int)=nullptr;
	void (*fSwapInput)(void*,int)=nullptr;
	std::vector<Packet> packets;
	void fConvert(void* output,const void* source,int32 samples)
	{
		std::memcpy(output,source,size_t(samples)*2);
	}
	int GetNextChunk(const void** buffer,size_t* bytes,media_header* h)
	{
		if (cursor==packets.size()) return B_ERROR;
		const auto& p=packets[cursor++];
		h->start_time=p.pts;
		*buffer=p.data.data();
		*bytes=p.data.size();
		return B_OK;
	}
	int Decode(void*,int64*,media_header*,media_decode_info*);
	int SeekedTo(int64,bigtime_t);
};
#include "raw.inc"

static int64 timeUS(const AVStream* stream,int64 pts)
{
	assert(pts!=AV_NOPTS_VALUE);
	return av_rescale_q(pts,stream->time_base,{1,1000000});
}

static void test(const char* path,int fps,int seconds)
{
	AVFormatContext* file=nullptr;
	assert(avformat_open_input(&file,path,nullptr,nullptr)==0);
	assert(avformat_find_stream_info(file,nullptr)>=0 && file->nb_streams==2);
	const auto& v=*file->streams[0]->codecpar;
	const auto& a=*file->streams[1]->codecpar;
	assert(v.codec_id==AV_CODEC_ID_H264 && v.width==1920 && v.height==1080);
	assert(a.codec_id==AV_CODEC_ID_PCM_S16LE && a.sample_rate==48000 && a.ch_layout.nb_channels==2);
	const AVRational rate=av_guess_frame_rate(nullptr,file->streams[0],nullptr);
	assert(rate.num==fps*rate.den && file->duration==seconds*1000000LL);
	const AVCodec* codec=avcodec_find_decoder(v.codec_id);
	assert(codec);
	AVCodecContext* decoder=avcodec_alloc_context3(codec);
	assert(decoder && avcodec_parameters_to_context(decoder,&v)==0);
	decoder->thread_count=1;
	assert(avcodec_open2(decoder,codec,nullptr)==0);
	AVPacket* packet=av_packet_alloc();
	AVFrame* frame=av_frame_alloc();
	assert(packet && frame);
	int images=0, reordered=0, bframes=0;
	int64 prior=-1;
	RawDecoder raw;
	int samples=0;
	auto decode=[&](AVPacket* p) {
		assert(avcodec_send_packet(decoder,p)==0);
		int rc;
		while ((rc=avcodec_receive_frame(decoder,frame))==0) {
			assert(frame->width==1920 && frame->height==1080 && frame->format==AV_PIX_FMT_YUV420P);
			assert(std::abs(timeUS(file->streams[0],frame->pts)-images*1000000LL/fps)<=500);
			const uint8_t* row=frame->data[0]+48*frame->linesize[0];
			for (int bit=0; bit<(fps==25 ? 10 : 12); ++bit) {
				const int y=row[48+bit*96];
				assert((images & (1<<bit)) ? y>192 : y<64);
			}
			bframes+=frame->pict_type==AV_PICTURE_TYPE_B;
			++images;
			av_frame_unref(frame);
		}
		assert(rc==(p ? AVERROR(EAGAIN) : AVERROR_EOF));
	};
	int read;
	while ((read=av_read_frame(file,packet))==0) {
		if (packet->stream_index==0) {
			reordered+=packet->pts<prior;
			prior=packet->pts;
			decode(packet);
		} else {
			assert(packet->stream_index==1 && packet->size>0 && packet->size%4==0);
			const int64 pts=timeUS(file->streams[1],packet->pts);
			assert(std::abs(pts-samples*1000000LL/48000)<=500);
			raw.packets.push_back({pts,{packet->data,packet->data+packet->size}});
			samples+=packet->size/4;
		}
		av_packet_unref(packet);
	}
	assert(read==AVERROR_EOF);
	const int buffered=images;
	decode(nullptr);
	assert(images==fps*seconds && samples==seconds*48000);
	assert((fps==30)==(reordered>0));
	assert(bframes==(fps==30 ? 1235:0) && images-buffered==(fps==30 ? 2:0));
	assert(raw.SeekedTo(0,0)==B_OK);
	int64 processed=0;
	size_t position=0, offset=0;
	media_header h;
	for (;;) {
		uint8_t pcm[4096*4];
		int64 n;
		int rc=raw.Decode(pcm,&n,&h,nullptr);
		if (rc!=B_OK) { assert(n==0); break; }
		assert(n>0 && n<=4096 && std::abs(h.start_time-processed*1000000/48000)<=501);
		bool signal=false;
		for (int i=0;i<n;++i) {
			const auto& bytes=raw.packets.at(position).data;
			assert(!std::memcmp(pcm+4*i,bytes.data()+offset,4));
			assert(!std::memcmp(pcm+4*i,pcm+4*i+2,2));
			signal|=pcm[4*i] || pcm[4*i+1];
			offset+=4;
			if (offset==bytes.size()) { ++position; offset=0; }
		}
		assert(signal);
		processed+=n;
	}
	assert(samples==processed && position==raw.packets.size() && !offset);
	// Leave part of a chunk queued, then simulate the extractor seeking
	// to another packet. The old chunk must not contribute any samples.
	raw.cursor=0;
	raw.fOutputBufferFrameCount=257;
	uint8_t small[257*4];
	int64 n;
	assert(raw.SeekedTo(0,0)==B_OK && raw.Decode(small,&n,&h,nullptr)==B_OK);
	assert(n==257 && raw.fChunkSize>0);
	raw.cursor=raw.packets.size()/2;
	const auto& target=raw.packets[raw.cursor];
	assert(target.data.size()>=sizeof(small));
	assert(raw.SeekedTo(target.pts*48000/1000000,target.pts)==B_OK);
	assert(raw.Decode(small,&n,&h,nullptr)==B_OK && n==257 && h.start_time==target.pts);
	assert(!std::memcmp(small,target.data.data(),sizeof(small)));
	std::printf("AV_REFERENCE_HOST=PASS ffmpeg=%s fps=%d labels=%d B=%d drained=%d pcm_stereo=%d "
		"partial_pcm_seek=PASS GPU=NOT_RUN speaker=NOT_RUN\n",av_version_info(),fps,images,bframes,images-buffered,samples);
	av_frame_free(&frame);
	av_packet_free(&packet);
	avcodec_free_context(&decoder);
	avformat_close_input(&file);
}

int main(int argc,char** argv)
{
	assert(argc==5);
	test(argv[1],25,24);
	test(argv[2],24,65);
	test(argv[3],30,65);
	test(argv[4],60,65);
}
