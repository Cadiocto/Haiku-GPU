// SPDX-License-Identifier: MIT
// Optional host-only adapter. Use the private dispatcher and VA frontend,
// and deliver each of their unmodified requests to the real render driver.
// /dev/null supplies only fcntl(F_DUPFD_CLOEXEC) and close semantics.
#include "Run002StreamWorker.h"
#include "RenderMediaVld.h"
#include "RenderMediaAbi.h"
extern "C" {
#include <libavformat/avformat.h>
}
#include <cassert>
#include <cstdarg>
#include <cerrno>
#include <unistd.h>

namespace {
int original=-1,duplicate=-1,client=-1;
unsigned queries=0,limits=0,binds=0,submits=0;
uint32_t expected=0;
using Open=int (*)(int32_t);
using Control=int (*)(int,uint32_t,void*,size_t);
Open openFile;
Control control;
}
extern "C" int __real_avpriv_open(const char*,int,...);
extern "C" int __wrap_avpriv_open(const char* path,int flags,...)
{
	if (strcmp(path,"/dev/misc/n150_render")) {
		assert(!(flags&O_CREAT));
		return __real_avpriv_open(path,flags);
	}
	assert(flags==O_RDWR && original<0 && client<0);
	client=openFile(55);
	original=open("/dev/null",flags);
	assert(original>=0 && client>=0);
	return original;
}
extern "C" int n150MediaCall(int fd,unsigned long op,...) noexcept
{
	assert(original>=0 && fd!=original && fcntl(fd,F_GETFD)==FD_CLOEXEC);
	if (duplicate<0) duplicate=fd;
	assert(fd==duplicate);
	va_list ap;
	va_start(ap,op);
	int rc=-1;
	if (op==RENKU_N150_MEDIA_QUERY) {
		auto* c=va_arg(ap,renku_n150_media_caps*);
		assert(va_arg(ap,size_t)==sizeof(*c));
		rc=control(client,op,c,sizeof(*c));
		assert(!rc && c->codecs==(expected==RENKU_AVC_HIGH_IP
			? RENKU_N150_CODEC_AVC_IP_ONLY:RENKU_N150_CODEC_HCP_IP_ONLY));
		++queries;
	} else {
		assert(op==RENKU_N150_MEDIA_VLD);
		auto* q=va_arg(ap,renku_vld_control*);
		assert(va_arg(ap,size_t)==sizeof(*q));
		const auto& x=q->in;
		rc=control(client,op,q,sizeof(*q));
		switch (x.op) {
			case RENKU_VLD_LIMITS:
				assert(!rc && (q->out.profiles&expected) && !limits++);
				break;
			case RENKU_VLD_BIND:
				assert(!rc && !binds++ && x.profile==expected && x.count<=20 && x.count>=3);
				break;
			case RENKU_VLD_SUBMIT:
				assert(rc && !submits++ && x.sequence==1 && x.profile==expected);
				break;
			case RENKU_VLD_UNBIND: break; // Released by final fd scrub after a lost reply.
			default: abort();
		}
	}
	va_end(ap);
	return rc ? -1:0;
}
extern "C" int testPrivateDecoder(const char* dir,uint32_t profile,Open open,Control issue)
{
	assert(dir && profile && open && issue);
	openFile=open;
	control=issue;
	expected=profile;
	const bool hcp=profile!=RENKU_AVC_HIGH_IP;
	char path[1024]{};
	const int n=snprintf(path,sizeof(path),"%s/%s.mkv",dir,
		!hcp ? "ip":profile==RENKU_HEVC_MAIN ? "main":"main10");
	assert(n>0 && unsigned(n)<sizeof(path));
	AVFormatContext* format=nullptr;
	assert(avformat_open_input(&format,path,nullptr,nullptr)==0 && format->nb_streams==1);
	auto* src=avcodec_alloc_context3(nullptr);
	auto* stream=format->streams[0];
	assert(src && avcodec_parameters_to_context(src,stream->codecpar)==0);
	src->pkt_timebase={1,1000000};
	auto* p=av_packet_alloc();
	assert(p && av_read_frame(format,p)==0);
	av_packet_rescale_ts(p,stream->time_base,src->pkt_timebase);
	{
		n150_stream::Decoder decoder;
		using Mode=n150_stream::Connection;
		assert(decoder.openSurfaces(*src,hcp ? Mode::TrustedHcpIp:Mode::TrustedHighIp)==0);
		// The platform gate denies the very first GGTT request. The
		// consumed packet cannot be replayed and no WAIT may be issued.
		assert(decoder.sendSurfacePacket(p)<0 && submits==1);
		assert(decoder.sendSurfacePacket(p)<0 && submits==1);
	}
	av_packet_free(&p);
	avcodec_free_context(&src);
	avformat_close_input(&format);
	assert(queries>=2 && limits==1 && binds==1 && original>=0 && duplicate>=0);
	assert(fcntl(original,F_GETFD)==-1 && errno==EBADF);
	assert(fcntl(duplicate,F_GETFD)==-1 && errno==EBADF);
	return client;
}
