// SPDX-License-Identifier: MIT
// Lightweight Media Kit types for the staged RenkuOS GetNextChunk method.
// Real libavformat supplies the packets and time base in playback tests.
#pragma once
#include "Run002TimeWindow.h"
using bigtime_t=int64_t;
struct BAutolock { explicit BAutolock(int) {} bool IsLocked() const { return true; } };
enum { B_MEDIA_ENCODED_VIDEO=23,B_MEDIA_RAW_VIDEO,B_MEDIA_RAW_AUDIO,B_MEDIA_ENCODED_AUDIO,
	B_MEDIA_KEY_FRAME };
struct VideoFormat {
	struct Raw { struct { unsigned line_count=80; } display; } raw_video;
	struct { Raw output; } encoded_video;
};
struct media_header {
	size_t size_used=0;
	int64_t start_time=0,file_pos=0;
	int data_offset=0,type=0,buffer=0,destination=0,time_source=0;
	struct { struct { unsigned field_flags=0,line_count=0; } encoded_video;
		struct { unsigned line_count=0; } raw_video;
		struct { unsigned buffer_flags=0; } encoded_audio;
	} u;
	uint32_t user_data_type=0;
	alignas(avpacket_user_data) unsigned char user_data[64]{};
};
struct StreamBase {
	AVPacket& fPacket;
	AVStream* fStream;
	int fStreamLock=0;
	struct { int type=B_MEDIA_ENCODED_VIDEO; VideoFormat u; } fFormat{};
	status_t _NextPacket(bool) { return B_OK; }
	bigtime_t _ConvertFromStreamTimeBase(int64_t) const;
	status_t GetNextChunk(const void**,size_t*,media_header*);
};
#define TRACE_PACKET(...) ((void)0)
#include "reader.inc"
#undef TRACE_PACKET

static void checkReader()
{
	AVPacket packet{};
	AVStream stream{};
	AVCodecParameters codec{};
	stream.codecpar=&codec;
	codec.codec_id=AV_CODEC_ID_H264;
	StreamBase reader{packet,&stream};
	uint8_t byte=0;
	packet.data=&byte;
	packet.size=1;
	packet.duration=1;
	media_header h{};
	avpacket_user_data m{};
	auto pull=[&](bool ok=true) {
		const void* ptr=nullptr;
		size_t n=0;
		const auto rc=reader.GetNextChunk(&ptr,&n,&h);
		if (ok) {
			assert(rc==B_OK && ptr==&byte && n==1 && h.user_data_type==AVPACKET_USER_DATA_TYPE);
			memcpy(&m,h.user_data,sizeof(m));
		} else assert(rc==B_BAD_DATA && !ptr && !n);
	};
	const AVRational us={1,1000000};
	const AVRational bases[]={{1,90000},{1001,24000},{1,1000},{1,1000000},{1,48000}};
	for (auto tb:bases) {
		stream.time_base=tb;
		stream.start_time=417;
		int64_t corrected=0;
		for (int64_t n=-100;n<9900;++n) {
			packet.pts=stream.start_time+n;
			packet.dts=packet.pts-2;
			pull();
			assert(h.start_time==av_rescale_q_rnd(n,tb,us,AV_ROUND_DOWN));
			assert(m.pts==av_rescale_q_rnd(n,tb,us,AV_ROUND_UP));
			assert(m.dts==av_rescale_q_rnd(n-2,tb,us,AV_ROUND_ZERO));
			assert(m.duration==av_rescale_q_rnd(1,tb,us,AV_ROUND_ZERO));
			corrected+=h.start_time!=m.pts;
		}
		if (tb.den==90000) assert(corrected>8000);
	}
	stream.start_time=AV_NOPTS_VALUE;
	stream.time_base={1,90000};
	packet.pts=3003;
	packet.dts=AV_NOPTS_VALUE;
	pull();
	assert(m.pts==33367 && h.start_time==33366 && m.dts==AV_NOPTS_VALUE);
	reader.fFormat.type=B_MEDIA_ENCODED_AUDIO;
	pull();
	assert(m.pts==33366);
	reader.fFormat.type=B_MEDIA_ENCODED_VIDEO;
	assert(!unsetenv("RENKU_N150_PRIVATE_VA"));
	pull();
	assert(m.pts==33366);
	assert(!setenv("RENKU_N150_PRIVATE_VA","1",1));
	pull();
	assert(m.pts==33367);
	assert(!setenv("RENKU_N150_PRIVATE_VA","direct",1));
	packet.pts=AV_NOPTS_VALUE;
	packet.dts=3003;
	packet.duration=0;
	pull();
	assert(m.pts==AV_NOPTS_VALUE && h.start_time==33366 && m.dts==33366 && !m.duration);
	packet.dts=-3003;
	packet.duration=AV_NOPTS_VALUE;
	pull();
	assert(m.pts==AV_NOPTS_VALUE && h.start_time==-33366 && m.dts==-33366 && !m.duration);
	packet.dts=AV_NOPTS_VALUE;
	pull();
	assert(m.pts==AV_NOPTS_VALUE && m.dts==AV_NOPTS_VALUE && h.start_time==AV_NOPTS_VALUE);
	packet.pts=3003;
	pull();
	assert(m.pts==33367 && h.start_time==33366 && m.dts==AV_NOPTS_VALUE && !m.duration);
	packet.pts=INT64_MAX;
	stream.start_time=INT64_MIN+1;
	pull(false);
	stream.time_base={1,0};
	pull(false);
	stream.time_base={1,1000000};
	stream.start_time=0;
	pull();
	assert(m.pts==INT64_MAX && h.start_time==INT64_MAX);
	packet.duration=-1;
	pull(false);
	puts("PASS staged reader 50000 PTS floor/ceil, DTS preroll, origin, bad data, CPU and audio");
}
