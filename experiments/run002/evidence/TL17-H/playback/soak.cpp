// SPDX-License-Identifier: MIT
// Linux CPU playback with real demux, software decode and player worker.
// Dated audio is a PCM reference. Only the time of its consumption is modeled.
#include "Run002VideoPump.h"
#include "Run002CopySurface.h"
extern "C" {
#include <libavformat/avformat.h>
}
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <vector>

using namespace n150_media;
using Bytes=std::vector<uint8_t>;
using Player=CpuPlayback<3>;
using Event=Player::Event;
using Steady=std::chrono::steady_clock;
using Time=Steady::time_point;
static long long ns(Time a,Time b) { return std::chrono::duration_cast<std::chrono::nanoseconds>(b-a).count(); }
static constexpr int W=128,H=80,N=16,AudioRate=48000;
static constexpr int fmtWidth=H*4+16,filmLength=W*fmtWidth;
static constexpr int64_t late=33333;

struct Input {
	AVFormatContext* fmt=nullptr;
	AVCodecContext* decoder=nullptr;
	AVFrame* raw=av_frame_alloc();
	AVPacket* packet=av_packet_alloc();
	Run002VideoPump pump;
	AVRational base{};
	explicit Input(const char* path,AVMediaType type)
	{
		assert(raw && packet && !avformat_open_input(&fmt,path,nullptr,nullptr));
		assert(avformat_find_stream_info(fmt,nullptr)>=0 && fmt->nb_streams==1);
		auto* stream=fmt->streams[0];
		base=stream->time_base;
		auto* params=stream->codecpar;
		const AVCodec* codec=avcodec_find_decoder(params->codec_id);
		assert(codec && params->codec_type==type);
		decoder=avcodec_alloc_context3(codec);
		assert(decoder && !avcodec_parameters_to_context(decoder,params));
		decoder->thread_count=1;
		decoder->pkt_timebase=base;
		assert(!avcodec_open2(decoder,codec,nullptr));
	}
	~Input()
	{
		av_frame_free(&raw);
		av_packet_free(&packet);
		avcodec_free_context(&decoder);
		avformat_close_input(&fmt);
	}
	void rewind()
	{
		assert(av_seek_frame(fmt,0,0,AVSEEK_FLAG_BACKWARD)>=0);
		avcodec_flush_buffers(decoder);
		av_packet_unref(packet);
		av_frame_unref(raw);
		pump={};
	}
	bool next()
	{
		const auto ret=pump.Pull([&]{return avcodec_receive_frame(decoder,raw);},[&]{
			if (packet->size) return Run002Chunk::Packet;
			int n=av_read_frame(fmt,packet);
			return n==0 ? Run002Chunk::Packet:n==AVERROR_EOF ? Run002Chunk::End:Run002Chunk::Error;
		},[&](bool end){return avcodec_send_packet(decoder,end ? nullptr:packet);},
		[&]{av_packet_unref(packet);});
		assert(ret==Run002PumpResult::Frame || ret==Run002PumpResult::End);
		return ret==Run002PumpResult::Frame;
	}
	int64_t pts() const
	{
		assert(raw->best_effort_timestamp!=AV_NOPTS_VALUE);
		return av_rescale_q(raw->best_effort_timestamp,base,AVRational{1,1000000});
	}
};

static int decodeAudio()
{
	Input input("reference.wav",AVMEDIA_TYPE_AUDIO);
	int n=0;
	while (input.next()) {
		auto* f=input.raw;
		assert(f->sample_rate==AudioRate && f->ch_layout.nb_channels==1 && f->format==AV_SAMPLE_FMT_S16);
		assert(input.pts()==av_rescale(n,1000000,AudioRate));
		for (int i=0;i<f->nb_samples;++i,++n) {
			int16_t sample;
			memcpy(&sample,f->data[0]+2*i,2);
			assert(sample==((n%120)<60 ? 8192:-8192));
		}
	}
	assert(n==28800);
	return n;
}

// Compare the independent CLI planar reference against the decoder before
// queue upload. Check output with a separate floating-point BT.709 oracle.
static void checkFrame(const AVFrame& f,const uint8_t* src,int step)
{
	assert(f.width==W && f.height==H && !f.hw_frames_ctx && f.colorspace==AVCOL_SPC_BT709
		&& f.color_range==AVCOL_RANGE_MPEG && (step==1 ? f.format==AV_PIX_FMT_YUV420P
		:f.format==AV_PIX_FMT_YUV420P10LE));
	for (int p=0;p<3;++p) {
		const int row=(p ? W/2:W)*step;
		for (int y=0;y<(p ? H/2:H);++y,src+=row)
			assert(!memcmp(f.data[p]+f.linesize[p]*y,src,row));
	}
}
static void checkBitmap(const uint8_t* bits,const uint8_t* yuv,int step,bool right)
{
	const int count=W*H,scale=step==1 ? 1:4;
	auto sample=[&](int i) {return step==1 ? int(yuv[i]):int(yuv[2*i])+256*yuv[2*i+1];};
	for (int y=0;y<H;++y) for (int x=0;x<W;++x) {
		const int c=(y/2)*(W/2)+x/2;
		double luma=(sample(y*W+x)/double(scale)-16)/219;
		double u=(sample(count+c)/double(scale)-128)/224;
		double v=(sample(count+count/4+c)/double(scale)-128)/224;
		double b=luma+2*(1-.0722)*u,r=luma+2*(1-.2126)*v;
		double g=(luma-.0722*b-.2126*r)/.7152;
		auto* pixel=bits+(right ? x:W-1-x)*fmtWidth+4*(right ? H-1-y:y);
		auto ok=[](int actual,double value){
			return std::abs(actual-int(std::lround(255*std::clamp(value,0.,1.))))<=1;
		};
		assert(ok(pixel[0],b) && ok(pixel[1],g) && ok(pixel[2],r) && pixel[3]==255);
	}
	for (int y=0;y<W;++y) for (int x=H*4;x<fmtWidth;++x) assert(bits[y*fmtWidth+x]==0xda);
}

struct Sample {
	long long decode,upload,convert=0,worker=0;
	Time queued;
	int64_t pts;
};

static void one(Player& player,const char* name,int round,Run002BitmapStage stage)
{
	bool ten=strstr(name,"-10");
	const unsigned step=ten ? 2:1,span=W*H*3*step/2;
	auto file=std::string(name);
	Input input((file+".mkv").c_str(),AVMEDIA_TYPE_VIDEO);
	Bytes planar(span*N);
	std::ifstream raw(file+".yuv",std::ios::binary);
	assert(raw.read(reinterpret_cast<char*>(planar.data()),planar.size()));
	int audio=decodeAudio();
	const unsigned stride=W*step+16;
	const unsigned uv=32+stride*H;
	std::array<Bytes,3> pool;
	LinearStorage slots[3];
	for (unsigned i=0;i<3;++i) {
		pool[i].assign(uv+stride*(H/2)+16,0xac);
		slots[i]={pool[i].data(),pool[i].size(),{pool[i].size(),16,uv,W,H,stride,stride,ten}};
	}
	assert(player.configure(slots,SdrMatrix::Limited709));
	// Pre-roll into three slots, reject overflow, seek and replay from a
	// real keyframe with both FFmpeg and the project queue reset.
	for (int i=0;i<4;++i) {
		assert(input.next());
		assert(player.push(input.pts(),input.raw)==(i==3 ? Player::Push::Full:Player::Push::Accepted));
	}
	player.seek();
	input.rewind();
	Bytes pixels[2]={Bytes(filmLength+32,0xda),Bytes(filmLength+32,0xda)};
	Bytes privateBitmap(filmLength,0);
	Sample stats[N]{};
	int spare=0,queued=0,released=0;
	bool right=round%2==0;
	const auto rot=right ? VideoRotation::Right:VideoRotation::Left;
	int64_t start=0;
	assert(Run002StartTime(0,2000,6000,2000,2000,start) && start==10000);
	int64_t current=start;
	for (int i=0;i<N;++i) {
		while (queued<N && queued-i<3) {
			auto& info=stats[queued];
			auto a=Steady::now();
			assert(input.next());
			auto b=Steady::now();
			checkFrame(*input.raw,planar.data()+span*queued,step);
			info.pts=input.pts();
			assert(info.pts==((queued+(queued>=8 ? 2:0))*1000+15)/30*1000);
			auto c=Steady::now();
			assert(player.push(start+info.pts,input.raw)==Player::Push::Accepted);
			auto d=Steady::now();
			info.decode=ns(a,b);
			info.upload=ns(c,d);
			info.queued=d;
			av_frame_unref(input.raw);
			++queued;
		}
		auto& rec=stats[i];
		const int64_t at=start+rec.pts;
		Player::Bitmap back{pixels[spare].data()+16,filmLength,fmtWidth,rot};
		int64_t wait=0,wake=0;
		const bool shared=(i+round)%2==0;
		int commits=0;
		auto poll=[&](int64_t tick,bool fail) {
			auto a=Steady::now();
			return player.present(back,[&]{return tick;},late,false,wait,
				[&](const Player::Bitmap& image,int64_t pts){
					if (fail) return false;
					assert(pts==at && image.bits==back.bits);
					auto* target=shared ? image.bits:privateBitmap.data();
					auto b=Steady::now();
					assert(stage(target,image.length,image.bits,image.length,shared)==1);
					auto c=Steady::now();
					rec.convert=ns(a,b);
					rec.worker=ns(b,c);
					assert(!memcmp(image.bits,target,image.length));
					checkBitmap(target,planar.data()+span*i,step,right);
					++commits;
					return true;
				});
		};
		assert(Run002QueueTime(at,current,2000,2000,wake) && wake==at+4000);
		if (i==1) {
			player.pause(true);
			assert(poll(current,false)==Event::Paused);
			player.pause(false);
			assert(poll(current,false)==Event::Early && wait==at-current);
			assert(poll(at-500,false)==Event::Wait && wait==500);
		}
		// 10 ms chunks from the decoded PCM track. Every third pass
		// inject a delayed wake at 170 ms, dropping frames 3 and 4.
		int samples=int((rec.pts+9999)/10000)*480;
		if (round%3==0 && (i==3 || i==4)) samples=8160;
		assert(samples<=audio && samples*1000000LL/AudioRate+start>=current);
		current=start+samples*1000000LL/AudioRate;
		if (i==2) assert(poll(current,true)==Event::Invalid && !commits);
		const bool skip=round%3==0 && (i==3 || i==4);
		auto pre=Steady::now();
		const auto status=poll(current,false);
		assert(skip ? status==Event::Late && !commits : status==Event::Display && commits==1);
		if (!skip) { spare^=1; ++released; }
		printf("%d,%s,%d,%d,%lld,%d,%lld,%d,%d,%d,%lld,%lld,%lld,%lld,%lld\n",
			round,name,i,int(rot),(long long)rec.pts,samples,(long long)(current-at),queued-i,
			int(!skip),int(shared),rec.decode,rec.upload,ns(rec.queued,pre),rec.convert,rec.worker);
	}
	assert(!input.next() && released==(round%3==0 ? 14:16));
	assert(!player.close([](const auto&){ return false; }));
	assert(!player.configure(slots,SdrMatrix::Limited709));
	assert(player.close([&](const auto& final){ return final.bits==pixels[spare^1].data()+16; }));
	for (auto& b:pixels) for (int j=0;j<16;++j)
		assert(b[j]==0xda && b[16+filmLength+j]==0xda);
	for (auto& b:pool) {
		for (int i=0;i<16;++i)
			assert(b[i]==0xac && b[uv-16+i]==0xac && b[b.size()-16+i]==0xac);
		for (int y=0;y<H+H/2;++y) for (unsigned j=W*step;j<stride;++j)
			assert(b[(y<H ? 16:32)+y*stride+j]==0xac);
	}
}

int main()
{
	av_log_set_level(AV_LOG_ERROR);
	assert(avformat_version()>>16==61 && avcodec_version()>>16==61 && avutil_version()>>16==59);
	auto stage=Run002BitmapWorker();
	assert(stage && stage!=Run002CpuBitmapStage);
	Player player;
	const auto started=Steady::now();
	const auto cpu=std::clock();
	puts("round,clip,index,angle,pts_us,pcm_cursor,model_audio_minus_pts_us,depth,shown_ram,shared,decode_ns,upload_ns,residence_ns,convert_ns,stage_ns");
	for (int r=0;r<120;++r)
		for (auto name:{"h264-8","hevc-8","hevc-10","vp9-8","vp9-10","av1-8","av1-10"})
			one(player,name,r,stage);
	fprintf(stderr,"PASS DSO PCM+video CPU wall_ns=%lld process_cpu_ns=%lld\n",
		ns(started,Steady::now()),(long long)((std::clock()-cpu)*1e9/CLOCKS_PER_SEC));
}
