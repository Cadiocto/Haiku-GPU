// SPDX-License-Identifier: MIT
// Reuse the private player's packet conversion and actual pull contract.
// No VA device, software device shim or synthetic completion is used.
extern "C" {
#include <libavformat/avformat.h>
}
#include "Run002TimeWindow.h"
#include "Run002VideoPump.h"
#include "Run002VaDecoder.h"
#include "Run002CpuFrame.h"
#include "N150DirectProtocol.h"
#include "N150AvcPresentation.h"
#include <cassert>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <vector>

using Ledger=n150_media::AvcPresentation;
using Output=Ledger::Output;
constexpr int width=256,height=144,pixels=width*height,size=pixels*3/2;
constexpr int frames=48;

static void negatives()
{
	Ledger q;
	Ledger::Picture entry{};
	assert(!q.start(0,3,1,0) && !q.start(1,17,1,0) && !q.start(1,1,2,0));
	assert(q.start(1,3,1,1));
	assert(!q.accepted(1,1,false,0,-1));
	assert(!q.accepted(1,1,true,0,INT64_MIN));
	assert(q.accepted(1,1,true,0,-1));
	assert(!q.accepted(1,2,false,0,0));
	assert(!q.accepted(1,2,false,2,-1));
	assert(!q.accepted(1,3,false,2,0));
	assert(q.accepted(1,2,false,2,0));
	assert(q.decoded(1,2,entry)==Output::Invalid && !entry.packet);
	assert(q.decoded(1,0,entry)==Output::Preroll && entry.packet==1);
	assert(q.accepted(1,3,false,1,1));
	assert(q.decoded(1,1,entry)==Output::Ready && entry.packet==3);
	assert(!q.accepted(1,4,false,1,2));
	assert(q.drain(1) && !q.complete(1) && !q.drain(1));
	assert(!q.accepted(1,4,false,3,2) && !q.start(1,3,1,1));
	assert(q.start(2,1,1,0) && !q.queued());
	assert(q.accepted(2,1,true,0,-1) && !q.accepted(1,2,false,2,0));
	assert(q.decoded(1,0,entry)==Output::Invalid && !entry.packet);
	assert(q.accepted(2,2,false,2,0) && !q.accepted(2,3,false,1,1));
	assert(q.decoded(2,0,entry)==Output::Ready && q.drain(2));
	assert(q.decoded(2,2,entry)==Output::Ready && q.complete(2));
	assert(q.decoded(2,2,entry)==Output::Invalid);
	assert(q.start(3,4,1,0) && q.accepted(3,1,true,3,-2));
	assert(q.accepted(3,2,false,2,-1) && !q.accepted(3,3,false,1,0));
	assert(q.queued()==2);
	// Optional Matroska prefix, with a VA identity bound to each packet.
	assert(q.start(4,4,2,0,true) && q.accepted(4,1,true,1,INT64_MIN,14));
	assert(!q.accepted(4,2,false,3,INT64_MIN,14));
	assert(q.accepted(4,2,false,3,0,15) && !q.accepted(4,3,false,2,INT64_MIN,16));
	assert(q.holds(4,1,14) && q.holds(4,2,15));
	assert(!q.holds(3,1,14) && !q.holds(4,1,15) && !q.holds(4,0,14));
	assert(q.decoded(4,1,entry)==Output::Invalid && q.decoded(4,1,entry,1,15)==Output::Invalid);
	assert(q.decoded(4,1,entry,1,14)==Output::Ready && entry.surface==14);
	assert(!q.holds(4,1,14) && q.holds(4,2,15));
	assert(q.accepted(4,3,false,2,1,14));
	assert(q.decoded(4,2,entry,1,14)==Output::Invalid && q.decoded(4,2,entry,3,14)==Output::Ready);
	assert(q.start(5,4,2,0,true) && q.accepted(5,1,true,1,0,14));
	assert(!q.accepted(5,2,false,3,INT64_MIN,15)); // cannot resume missing DTS after a known one
	assert(q.decoded(4,1,entry,1,14)==Output::Invalid && q.decoded(5,1,entry,1,14)==Output::Ready);
	assert(q.start(6,4,2,0) && !q.accepted(6,1,true,0,INT64_MIN,14));
	assert(!q.queued());
}

// Compare only visible pixels. The NV12 reference is decoded separately
// from the original MP4 by the host CLI. Row padding is not image data.
static bool planeMatch(AVFrame& f,const uint8_t* nv)
{
	if (f.width!=width || f.height!=height || f.format!=AV_PIX_FMT_YUV420P ||
		f.hw_frames_ctx || !Run002CpuPlanes(&f)) return false;
	for (unsigned y=0;y<height;++y)
		if (memcmp(nv+width*y,f.data[0]+y*f.linesize[0],width)) return false;
	for (unsigned y=0;y<height/2;++y) for (unsigned x=0;x<width/2;++x) {
		const auto* uv=nv+pixels+y*width+2*x;
		if (f.data[1][y*f.linesize[1]+x]!=uv[0] || f.data[2][y*f.linesize[2]+x]!=uv[1])
			return false;
	}
	return true;
}

// Count decoded CPU pictures including reference and output frames. A
// live-buffer peak is deliberately not reported as the SPS DPB size.
struct Lifetimes {
	unsigned acquired=0,released=0,peak=0;
	struct Plane { Lifetimes* owner; AVBufferRef* original; };
	static void release(void* cookie,uint8_t*)
	{
		auto* plane=static_cast<Plane*>(cookie);
		++plane->owner->released;
		av_buffer_unref(&plane->original);
		delete plane;
	}
	static int acquire(AVCodecContext* c,AVFrame* frame,int flags)
	{
		const auto rc=avcodec_default_get_buffer2(c,frame,flags);
		if (rc<0) return rc;
		auto& life=*static_cast<Lifetimes*>(c->opaque);
		auto* origin=frame->buf[0];
		assert(origin && av_buffer_is_writable(origin));
		auto* wrapped=av_buffer_create(origin->data,origin->size,release,new Plane{&life,origin},0);
		assert(wrapped);
		frame->buf[0]=wrapped;
		const auto live=++life.acquired-life.released;
		if (live>life.peak) life.peak=live;
		return 0;
	}
};

struct Stream {
	int references,delay;
	int64_t pts[frames],dts[frames];
	char types[frames];
	std::vector<uint8_t> nv;
	AVFormatContext* format=nullptr;
	AVCodecContext* codec=nullptr;
	AVPacket* packet=nullptr;
	AVFrame* frame=nullptr;
	Lifetimes lifetime;
	Ledger timing;
	unsigned epoch=0,total=0,totalPreroll=0,queuedAtSeek=0,totalTail=0;

	void open(const char* clip,const char* order,const char* reference)
	{
		FILE* input=fopen(order,"r");
		assert(input && fscanf(input,"%d %d",&references,&delay)==2);
		for (int i=0;i<frames;++i)
			assert(fscanf(input,"%" SCNd64 " %" SCNd64 " %c",&pts[i],&dts[i],&types[i])==3);
		assert(!fclose(input));
		input=fopen(reference,"rb");
		nv.resize(frames*size);
		assert(input && fread(nv.data(),1,nv.size(),input)==nv.size());
		assert(fgetc(input)==EOF && !ferror(input) && !fclose(input));
		assert(!avformat_open_input(&format,clip,nullptr,nullptr));
		assert(avformat_find_stream_info(format,nullptr)>=0 && format->nb_streams==1);
		const auto& stream=*format->streams[0];
		const auto& p=*stream.codecpar;
		assert(stream.time_base.num==1 && stream.time_base.den==90000 && !stream.start_time);
		assert(p.codec_id==AV_CODEC_ID_H264 && p.profile==AV_PROFILE_H264_HIGH
			&& p.format==AV_PIX_FMT_YUV420P && p.video_delay==delay && p.width==width && p.height==height);
		assert(!n150_direct::ipMetadata(p));
		unsigned char metadata[48]{};
		n150_direct::remember(metadata,p,n150_direct::copyHighIp);
		assert(!n150_direct::playbackConnection("auto-direct",true,metadata));
		bool touched=false;
		assert(!n150_direct::includedMovie(p,avio_size(format->pb),
			[&](int64_t,uint8_t*,size_t)->int64_t { touched=true; return 0; }) && !touched);
		const auto* decoder=avcodec_find_decoder_by_name("h264");
		assert(decoder);
		codec=avcodec_alloc_context3(decoder);
		assert(codec && avcodec_parameters_to_context(codec,&p)>=0);
		codec->thread_count=1;
		codec->pkt_timebase={1,1000000};
		codec->err_recognition=AV_EF_EXPLODE|AV_EF_CAREFUL;
		codec->get_format=[](AVCodecContext*,const AVPixelFormat* choices) {
			while (*choices!=AV_PIX_FMT_NONE && *choices!=AV_PIX_FMT_YUV420P) ++choices;
			return *choices;
		};
		codec->opaque=&lifetime;
		codec->get_buffer2=Lifetimes::acquire;
		assert(!avcodec_open2(codec,decoder,nullptr));
		frame=av_frame_alloc();
		packet=av_packet_alloc();
		assert(packet && frame);
	}

	void play(int seek,int stop)
	{
		// Closed GOPs begin at 0,16,32. Seek into a B-picture and keep
		// decoding from the last IDR, withhold only the preroll outputs.
		const int start=seek/16*16;
		const auto deadline=[](int i)->int64_t { return (int64_t(i)*100100+2)/3; };
		queuedAtSeek+=timing.queued();
		assert(!av_seek_frame(format,0,int64_t(seek)*3003,AVSEEK_FLAG_BACKWARD));
		avcodec_flush_buffers(codec);
		assert(lifetime.acquired==lifetime.released);
		assert(timing.start(++epoch,references,delay,deadline(seek)));
		Run002VideoPump pump;
		int input=start,output=start,tail=0;
		for (;;) {
			auto rc=pump.Pull([&] { return avcodec_receive_frame(codec,frame); },[&] {
				if (packet->size) return Run002Chunk::Packet; // retry after EAGAIN
				const int status=av_read_frame(format,packet);
				if (status==AVERROR_EOF) return Run002Chunk::End;
				assert(!status && input<frames && packet->stream_index==0 && packet->size>0);
				assert(packet->pts==pts[input] && packet->dts==dts[input] && packet->duration==3003);
				n150_media::TimeWindow window{};
				assert(n150_media::packetTime(packet->pts,packet->dts,packet->duration,
					0,1,90000,window,packet->dts,packet->duration));
				packet->pts=window.dueUs;
				assert(packet->pts==deadline(int(pts[input]/3003))
					&& window.floorUs==pts[input]*100/9 && packet->dts==dts[input]*100/9);
				return Run002Chunk::Packet;
			},[&](bool end) {
				const auto sent=pump.SendPacket(codec,end ? nullptr:packet);
				if (!sent && end) assert(timing.drain(epoch));
				return sent;
			},[&] {
				assert(timing.accepted(epoch,input-start+1,packet->flags&AV_PKT_FLAG_KEY,
					packet->pts,packet->dts));
				av_packet_unref(packet);
				++input;
			});
			if (rc==Run002PumpResult::End) {
				assert(stop==frames && output==frames && input==frames && timing.complete(epoch));
				assert(tail==delay);
				break;
			}
			assert(rc==Run002PumpResult::Frame && output<stop && output<input);
			assert(!(frame->flags&AV_FRAME_FLAG_CORRUPT) && !frame->decode_error_flags
				&& av_get_picture_type_char(frame->pict_type)==types[output]);
			int64_t due;
			assert(n150_media::decodedTime(*frame,codec->pkt_timebase,due) && due==deadline(output));
			Ledger::Picture picture;
			assert(timing.decoded(epoch,due,picture)==(output<seek ? Output::Preroll:Output::Ready));
			assert(picture.dueUs==due && picture.packet && picture.packet<=unsigned(input-start)
				&& pts[start+picture.packet-1]==int64_t(output)*3003);
			const auto when=n150_direct::prepareAt(due,due,deadline(output+1));
			assert(when>=0 && when<=due && due-when<=n150_direct::maxLead);
			auto* ref=nv.data()+size*output;
			assert(planeMatch(*frame,ref));
			if (!output && epoch==1) {
				for (int offset:{pixels-1,pixels,size-1}) {
					ref[offset]^=1;
					assert(!planeMatch(*frame,ref));
					ref[offset]^=1;
				}
				assert(!planeMatch(*frame,ref+size));
			}
			av_frame_unref(frame);
			++total;
			if (output<seek) ++totalPreroll;
			if (pump.draining) ++tail;
			if (++output==stop && stop!=frames) {
				assert(timing.queued()==unsigned(delay));
				break;
			}
		}
		totalTail+=tail;
		assert(timing.highWater()==unsigned(delay+1));
		printf("AVC_EPOCH epoch=%u idr=%d cut=%d stop=%d tail=%d queued=%u peak=%u\n",
			epoch,start,seek,stop,tail,timing.queued(),timing.highWater());
	}

	void close()
	{
		av_frame_free(&frame);
		av_packet_free(&packet);
		avcodec_free_context(&codec);
		avformat_close_input(&format);
		assert(lifetime.acquired && lifetime.acquired==lifetime.released && queuedAtSeek==unsigned(delay));
		printf("AVC_REORDER=PASS libavcodec=%u dpb=%d delay=%d frames=%u preroll=%u drain=%u "
			"interrupted=%u released=%u live_peak=%u Y=%u UV=%u decode=CPU "
			"high_ip=REFUSED GPU=NOT_RUN scanout=UNMEASURED\n",
			avcodec_version()>>16,references,delay,total,totalPreroll,totalTail,queuedAtSeek,
			lifetime.released,lifetime.peak,total*pixels,total*pixels/2);
	}
};

int main(int argc,char** argv)
{
	assert(argc==4);
	negatives();
	Stream stream;
	stream.open(argv[1],argv[2],argv[3]);
	stream.play(0,frames);
	stream.play(0,11);
	stream.play(21,frames);
	stream.play(5,frames);
	stream.close();
}
