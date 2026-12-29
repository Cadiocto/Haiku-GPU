// SPDX-License-Identifier: MIT
// Host-only VLD capture. A process-local mock transport supplies fixture
// tickets. No device is opened or accelerated capability advertised by Renku.
#include "HevcHcp.h"
#include "Run002VaDecoder.h"
#include "va_renku.h"
#include "RenderMediaVld.h"
#include <va/va_backend.h>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/hwcontext_vaapi.h>
VAStatus __vaDriverInit_1_22(VADriverContextP);
}
#include <cassert>
#include <cstddef>
#include <cstdarg>
#include <cstdio>
#include <cstring>

using Picture=VAPictureParameterBufferHEVC;
using Slice=VASliceParameterBufferHEVC;
static renku_va_transport fixture{};
using Queue=n150_media::HevcHcp;
using Result=Queue::Result;
static unsigned bits,seen,idrs,retired;
#include "storage.inc"
#include "intel.inc"
#include "addresses.inc"
#include "readback.inc"
static constexpr uint64_t epoch=18;
static uint8_t arena[1024*1024];
static Queue::Binding binding{};
static Queue* session;
static Queue* damaged;
static uint8_t backup[sizeof(arena)];
static bool copyIn(void* to,uint64_t from,size_t bytes)
{
	memcpy(to,reinterpret_cast<const void*>(from),bytes);
	return true;
}

#include "reject.inc"
#include "vcs.inc"
#ifdef N150_VCS_HCP_TEST
void nativeHcpBind(Queue::Binding);
void nativeHcpSubmit(renku_vld_control,const uint8_t*,size_t);
void nativeHcpWait(const uint8_t*,size_t);
void nativeHcpClose();
#endif

static void capture(renku_vld_control& q)
{
	const auto& x=q.in;
	const auto raw=q;
	q.out={x.owner,x.context,x.sequence,x.target,RENKU_VLD_OK,0,0,0,0};
	switch (x.op) {
	case RENKU_VLD_LIMITS:
		q.out={7,0,0,0,RENKU_VLD_OK,bits==8?8u:16u,4096,4096,0};
		return;
	case RENKU_VLD_BIND:
		assert(!session && x.count==20 && x.bytes==x.count*4);
		q.out.context=12;
		binding={x.owner,q.out.context,epoch,0,x.profile,x.width,x.height,x.count,{}};
		copyIn(binding.targets,x.address,x.bytes);
		session=new Queue(binding,arena,sizeof(arena));
		damaged=new Queue(binding,backup,sizeof(backup));
		vcs::bind();
#ifdef N150_VCS_HCP_TEST
		nativeHcpBind(binding);
#endif
		return;
	case RENKU_VLD_WAIT: {
		assert(session && session->front());
		const auto t=session->front()->ticket;
		assert(t.owner==x.owner && t.context==x.context
			&& t.output.sequence==x.sequence && t.output.target==x.target);
		const auto size=session->front()->bytes;
		vcs::wait(t);
#ifdef N150_VCS_HCP_TEST
		nativeHcpWait(readback::reference.data(),readback::reference.size());
#endif
		assert(!session->retire(t,true,true));
		++stale;
		for (unsigned i=0;i<size;++i) assert(!arena[i]);
		assert(!session->front() && !session->nal());
		++retired;
		q.out.result=RENKU_VLD_VISIBLE;
		return;
	}
	case RENKU_VLD_UNBIND:
		assert(session && !session->front());
		vcs::close();
#ifdef N150_VCS_HCP_TEST
		nativeHcpClose();
#endif
		delete damaged;
		delete session;
		session=nullptr;
		return;
	}
	assert(x.op==RENKU_VLD_SUBMIT && x.count==3 && session);
	++seen;
	auto* a=reinterpret_cast<renku_vld_part*>(x.address);
	auto& p=*reinterpret_cast<Picture*>(a[0].address);
	auto& s=*reinterpret_cast<Slice*>(a[1].address);
	auto* nal=reinterpret_cast<uint8_t*>(a[2].address);
	invalid(raw,p,s,nal);
	if (seen==1) {
		assert(damaged->stage(raw,epoch,copyIn)==Result::Staged);
		const auto t=damaged->front()->ticket;
		assert(damaged->retire(t,true,false));
	} else if (seen==2) {
		assert(damaged->stage(raw,epoch,copyIn)==Result::Reference);
		++rejects;
	}
	unsigned copies=0;
	auto counted=[&](void* to,uint64_t from,size_t bytes) {
		++copies;
		return copyIn(to,from,bytes);
	};
	const auto result=session->stage(raw,epoch,counted);
	if (result!=Result::Staged) {
		fprintf(stderr,"staging error %u at %u flags=%x syntax=%x poc=%d sf=%x sa=%u qp=%d header=%u\n",
			unsigned(result),seen,p.pic_fields.value,p.slice_parsing_fields.value,p.CurrPic.pic_order_cnt,
			s.LongSliceFlags.value,s.collocated_ref_idx,s.slice_qp_delta,s.slice_data_byte_offset);
		for (unsigned i=0;i<16 && i<a[2].bytes;++i) fprintf(stderr,"%02x ",nal[i]);
		fprintf(stderr,"\n");
	}
	assert(result==Result::Staged && copies==4);
	pending(raw);
	const auto& f=*session->front();
	assert(f.bytes==s.slice_data_size && !memcmp(session->nal(),nal,f.bytes));
	idrs+=f.refCount==0;
	intel(f,p,s);
	const auto vm=addresses::test(*session,binding);
	readback::test(f.storage,binding.width,binding.height,bits==10);
	vcs::submit(vm,raw);
#ifdef N150_VCS_HCP_TEST
	nativeHcpSubmit(raw,readback::tiles.data(),readback::tiles.size());
#endif
	const auto word=f.slice[3];
	nal[0]^=128;
	s.LongSliceFlags.value^=0x40;
	assert(session->nal()[0]!=nal[0] && f.slice[3]==word);
	s.LongSliceFlags.value^=0x40;
	nal[0]^=128;
}
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd==fixture.fd);
	va_list ap;
	va_start(ap,op);
	if (op==RENKU_N150_MEDIA_QUERY) {
		auto* caps=va_arg(ap,renku_n150_media_caps*);
		assert(va_arg(ap,size_t)==sizeof(*caps));
		*caps=fixture.caps;
	} else {
		assert(op==RENKU_N150_MEDIA_VLD);
		auto* q=va_arg(ap,renku_vld_control*);
		assert(va_arg(ap,size_t)==sizeof(*q));
		capture(*q);
	}
	va_end(ap);
	return 0;
}
int main(int argc,char** argv)
{
	assert(argc==4);bits=atoi(argv[2]);
	IntelSizes::boundaries();
	assert(avcodec_version()==LIBAVCODEC_VERSION_INT);
	n150_media::HevcStorage odd{};
	assert(n150_media::HevcStorage::plan(136,72,8,6,odd));
	readback::test(odd,136,72,false,true);
	// No actual device.
	av_log_set_level(AV_LOG_QUIET);
	VADisplayContext display{};
	VADriverContext driver{};
	VADriverVTable va{};
	display.vadpy_magic=VA_DISPLAY_MAGIC;
	display.pDriverContext=&driver;
	driver.pDisplayContext=&display;
	driver.vtable=&va;
	driver.native_dpy=&fixture;
	driver.display_type=VA_DISPLAY_RENKU_N150;
	fixture.fd=70000;
	fixture.caps={1,32,0x46d48086,0x80391e50,0,0,0,0};
	assert(__vaDriverInit_1_22(&driver)==VA_STATUS_ERROR_INVALID_DISPLAY && !driver.pDriverData);
	// Only this process-local capture fixture exposes a parser target.
	fixture.caps.capabilities=15;
	fixture.caps.codecs=RENKU_N150_CODEC_HEVC;
	assert(__vaDriverInit_1_22(&driver)==VA_STATUS_SUCCESS);
	AVFormatContext* format=nullptr;
	assert(avformat_open_input(&format,argv[1],nullptr,nullptr)==0 && format->nb_streams==1);
	const AVCodec* codec=avcodec_find_decoder_by_name("hevc");
	auto* ctx=avcodec_alloc_context3(codec);
	assert(ctx && avcodec_parameters_to_context(ctx,format->streams[0]->codecpar)==0);
	ctx->thread_count=1;
	ctx->err_recognition=AV_EF_EXPLODE;
	ctx->hw_device_ctx=av_hwdevice_ctx_alloc(AV_HWDEVICE_TYPE_VAAPI);
	assert(ctx->hw_device_ctx);
	auto* api=reinterpret_cast<AVHWDeviceContext*>(ctx->hw_device_ctx->data);
	static_cast<AVVAAPIDeviceContext*>(api->hwctx)->display=&display;
	assert(!av_hwdevice_ctx_init(ctx->hw_device_ctx));
	n150_media::VaDecoder gate;
	assert(gate.attach(*ctx,RENKU_N150_CODEC_HEVC));
	assert(avcodec_open2(ctx,codec,nullptr)==0);
	AVPacket* packet=av_packet_alloc();
	auto* frame=av_frame_alloc();
	unsigned frames=0;
	while (av_read_frame(format,packet)==0) {
		++frames;
		assert(avcodec_send_packet(ctx,packet)==0);
		assert(avcodec_receive_frame(ctx,frame)==0);
		assert(frame->format==AV_PIX_FMT_VAAPI && frame->hw_frames_ctx);
		assert(va.vaSyncSurface(&driver,uintptr_t(frame->data[3]))==VA_STATUS_SUCCESS);
		av_packet_unref(packet);
		av_frame_unref(frame);
	}
	assert(frames==unsigned(atoi(argv[3])) && frames==seen && frames==retired && idrs);
	av_frame_free(&frame);
	av_packet_free(&packet);
	avcodec_free_context(&ctx);
	avformat_close_input(&format);
	assert(va.vaTerminate(&driver)==VA_STATUS_SUCCESS && !session);
	assert(fgetc(stdin)==EOF && !ferror(stdin));
	printf("CPU fixture libavcodec=%u %s TileY readback=%zu\n",
		avcodec_version()>>16,bits==10 ? "P010":"NV12",readback::bytes);
	assert(idrs==2 && slot[0] && slot[1] && addresses::frames==seen);
	printf("HCP ADDR frames=%u commands=%u DWORD=%u drifts=%u private_PPGTT=detached GPU=NOT_RUN\n",
		seen,seen*2,seen*150,addresses::drifts);
	printf("HEVC %u-bit %ux%u frames=%u IDR=%u P=%u L0=%u/%u negativeQP=%u"
		" commands=%u DWORD=%u rejects=%u stale-or-busy=%u\n",bits,binding.width,binding.height,
		seen,idrs,seen-idrs,slot[0],slot[1],negativeQp,commands,dwords,rejects,stale);
}
