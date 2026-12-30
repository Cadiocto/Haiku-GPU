// SPDX-License-Identifier: MIT
// Real FFmpeg VLD, libva, private provider and CPU transfer. The simulated
// device copies a CPU-decoded image by decode sequence, never by READ count.
#include "Run002StreamWorker.h"
#include <va/va_backend.h>
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cstdio>
#include <initializer_list>
constexpr unsigned w=256,h=144;
#include "run002_va_transport.inc"

extern "C" int __wrap_av_hwdevice_ctx_create(AVBufferRef** out,AVHWDeviceType type,
	const char* name,AVDictionary*,int)
{
	assert(type==AV_HWDEVICE_TYPE_VAAPI && !strcmp(name,"/dev/misc/n150_render"));
	*out=av_hwdevice_ctx_alloc(type);
	assert(*out);
	auto* api=reinterpret_cast<AVHWDeviceContext*>((*out)->data);
	static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&TransportDriver::endpoint->display;
	return av_hwdevice_ctx_init(*out);
}

namespace {
using Driver=TransportDriver;
struct Sequence {
	unsigned submitted,hidden,count,order[40],first[81],targets[81],seenHidden;
	FILE* pixels;
} trace{};
bool av1,hevc,ten,wrong;
unsigned frames,dual;

int transport(Driver& d,renku_vld_control& q)
{
	const auto& x=q.in;
	if (wrong) assert(x.op==RENKU_VLD_LIMITS);
	if (x.op==RENKU_VLD_SUBMIT) {
		// NativeTileFile and the private HCP endpoint each own one job.
		assert(d.waits==d.issued && x.sequence<=trace.submitted);
		trace.targets[x.sequence]=x.target;
		const auto& p=*reinterpret_cast<const renku_vld_part*>(x.address);
		if (av1) {
			VADecPictureParameterBufferAV1 av{};
			memcpy(&av,reinterpret_cast<void*>(p.address),sizeof(av));
			if (!av.pic_info_fields.bits.show_frame) ++trace.seenHidden;
		} else if (!hevc) {
			VADecPictureParameterBufferVP9 vp{};
			memcpy(&vp,reinterpret_cast<void*>(p.address),sizeof(vp));
			if (!vp.pic_fields.bits.show_frame) ++trace.seenHidden;
		}
	} else if (x.op==RENKU_VLD_WAIT) {
		assert(d.waits+1==d.issued && x.sequence==d.issued && x.timeout_ns==250000000);
	} else if (x.op==RENKU_VLD_READ) {
		assert(frames<trace.count && d.waits==d.issued && x.sequence==trace.order[frames]
			&& x.target==trace.targets[x.sequence] && d.surface(x.target).tag==x.sequence);
		// Only an independently predicted display-only request may
		// re-read a surface without a new submission.
		d.expectReplay=trace.first[x.sequence]<frames+1;
	}
	const auto route=d.route;
	d.route=nullptr;
	const auto result=d.transport(q);
	d.route=route;
	if (x.op==RENKU_VLD_LIMITS) q.out.profiles=dual;
	return result;
}

void fill(uint8_t* dst,unsigned luma,unsigned seq)
{
	const unsigned n=luma*3/(ten ? 1:2);
	assert(seq==trace.order[frames] && trace.first[seq]);
	assert(!fseek(trace.pixels,long((trace.first[seq]-1)*n),SEEK_SET));
	assert(fread(dst,1,n,trace.pixels)==n);
}

struct Output {
	FILE* ordered;
	bool offer(VADisplay d,const AVFrame& f,int64_t stamp)
	{
		assert(!wrong && frames<trace.count && d==&Driver::endpoint->display);
		assert(uintptr_t(f.data[3])==trace.targets[trace.order[frames]]
			&& stamp==av_rescale(frames,1000,30)*1000);
		auto* cpu=av_frame_clone(&f);
		assert(cpu && !Run002EnsureCpuFrame(cpu,ten ? AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12)
			&& cpu->width==int(w) && cpu->height==int(h));
		const unsigned pitch=w*(ten ? 2:1);
		uint8_t row[2*w];
		for (unsigned p=0;p<2;++p) for (unsigned y=0;y<(h>>p);++y) {
			assert(fread(row,1,pitch,ordered)==pitch
				&& !memcmp(cpu->data[p]+cpu->linesize[p]*y,row,pitch));
		}
		av_frame_free(&cpu);
		return true;
	}
	bool retired(const AVFrame& f)
	{
		assert(uintptr_t(f.data[3])==trace.targets[trace.order[frames]]);
		++frames;
		return true;
	}
};

void run(const char* codec)
{
	AVFormatContext* file=nullptr;
	assert(!avformat_open_input(&file,"clip.mkv",nullptr,nullptr));
	assert(!avformat_find_stream_info(file,nullptr) && file->nb_streams==1);
	auto* stream=file->streams[0];
	auto* src=avcodec_alloc_context3(avcodec_find_decoder_by_name(codec));
	assert(src && !avcodec_parameters_to_context(src,stream->codecpar));
	src->pkt_timebase={1,1000000};
	auto* p=av_packet_alloc();
	assert(p);
	const auto profile=hevc ? (ten ? VAProfileHEVCMain10:VAProfileHEVCMain)
		:av1 ? VAProfileAV1Profile0:(ten ? VAProfileVP9Profile2:VAProfileVP9Profile0);
	Driver d(profile,ten,false,hevc,transport);
	d.allowDiscard=true;
	d.fillRead=fill;
	Output out{fopen("clip.raw","rb")};
	assert(out.ordered);
	{
		n150_stream::Decoder decoder;
		const auto mode=hevc ? n150_stream::Connection::TrustedHcpIp:n150_stream::Connection::General;
		assert(!decoder.openSurfaces(*src,mode,(ten!=wrong) ? 10:8));
		int rc=0;
		bool drained=false;
		while (!rc) {
			rc=decoder.receiveSurface(out);
			if (rc==AVERROR(EAGAIN)) {
				assert(!drained);
				const auto next=av_read_frame(file,p);
				assert(!next || next==AVERROR_EOF);
				if (!next) av_packet_rescale_ts(p,stream->time_base,src->pkt_timebase);
				else drained=true;
				rc=decoder.sendSurfacePacket(next ? nullptr:p);
				av_packet_unref(p);
			} else if (!rc) assert(decoder.retireSurface(out));
		}
		if (wrong) assert(rc<0 && rc!=AVERROR_EOF && !d.allocated && !frames);
		else assert(rc==AVERROR_EOF && frames==trace.count && fgetc(out.ordered)==EOF
			&& trace.seenHidden==trace.hidden && decoder.closeSurfaces());
	}
	assert(!d.context && d.allocated==d.freed);
	if (!wrong) {
		assert(d.issued==trace.submitted && d.waits==d.issued && d.reads==frames && d.reuse);
		printf("PASS private %s %s dual_depth_mismatch=prebind_rejected submit=%u hidden=%u "
			"wait=%u read=%u reused=%u Y_UV=CPU_reference PTS=OK VCS=NOT_RUN\n",
			codec,ten ? "P010":"NV12",d.issued,trace.hidden,d.waits,d.reads,d.reuse);
	}
	fclose(out.ordered);
	av_packet_free(&p);
	avcodec_free_context(&src);
	avformat_close_input(&file);
}
}

int main(int argc,char** argv)
{
	assert(argc==3);
	av1=!strcmp(argv[1],"av1");
	hevc=!strcmp(argv[1],"hevc");
	ten=!strcmp(argv[2],"10");
	assert((av1 || hevc || !strcmp(argv[1],"vp9")) && (ten || !strcmp(argv[2],"8")));
	if (av1 && !ten) transportControls();
	dual=hevc ? RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10:
		av1 ? RENKU_AV1_MAIN|RENKU_AV1_MAIN10:RENKU_VP9_0|RENKU_VP9_2;
	FILE* order=fopen("clip.order","r");
	assert(order && fscanf(order,"%u%u%u",&trace.submitted,&trace.hidden,&trace.count)==3
		&& trace.submitted<=80 && trace.count==(hevc ? 36u:38u));
	for (unsigned i=0;i<trace.count;++i) {
		unsigned& seq=trace.order[i];
		assert(fscanf(order,"%u",&seq)==1 && seq && seq<=trace.submitted);
		if (!trace.first[seq]) trace.first[seq]=i+1;
	}
	assert(!fclose(order));
	trace.pixels=fopen("clip.raw","rb");
	assert(trace.pixels);
	wrong=true;
	run(argv[1]);
	wrong=false;
	run(argv[1]);
	assert(!fclose(trace.pixels));
}
