// SPDX-License-Identifier: MIT
// Host-only. Use the private FFmpeg backend, loader, iHD and image handling.
// Substitute the device file and ioctls. The model copies the CPU pixels,
// so a successful run MUST still lack a VCS completion receipt.
#define N150_VIDEO_API 1
#include "IrisClientApi.h"
#include "N150WindowWorker.h"
#include "RenderMediaVld.h"
#include <algorithm>
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include "verify.inc"

#if defined(__HAIKU__) || LIBAVCODEC_VERSION_MAJOR != 60
#error "Linux host model only, use the private FFmpeg 6 build"
#endif
namespace {
constexpr uint64_t owner=UINT64_C(9)<<32;
constexpr uint64_t context=owner|1;
uint32_t codec=0,profile=0,targets[8]{},head[8]{};
unsigned queries=0,limits=0,bindings=0,submits=0,waits=0,reads=0,unbinds=0;
FILE* pixels=nullptr;
int original=-1,queryFd=-1;
bool fault(const char* type)
{
	const char* value=getenv("N150_MODEL");
	return value && !strcmp(value,type);
}

void control(renku_vld_control& q)
{
	const auto& x=q.in;
	assert(x.abi==RENKU_VLD_ABI && x.size==sizeof(q) && !x.reserved && !unbinds);
	if (x.op==RENKU_VLD_LIMITS) {
		assert(!x.owner && !x.context && !limits++ && queries>=2);
		unsigned mask=profile;
		if (profile==RENKU_AVC_HIGH_IP) mask|=RENKU_AVC_HIGH_IDR;
		q.out={owner,0,0,0,RENKU_VLD_OK,mask,256,144,0};
		return;
	}
	assert(limits==1 && x.owner==owner);
	q.out={owner,context,x.sequence,x.target,RENKU_VLD_OK,0,0,0,0};
	if (x.op==RENKU_VLD_BIND) {
		assert(!bindings++ && !x.context && x.profile==profile && x.width==256 && x.height==144);
		return;
	}
	assert(bindings==1 && x.context==context);
	switch (x.op) {
		case RENKU_VLD_SUBMIT:
			assert(submits<8 && waits==submits && reads==waits && x.sequence==submits+1
				&& x.target && x.profile==profile && x.count>=3);
			targets[submits++]=x.target;
			break;
		case RENKU_VLD_WAIT:
			assert(submits==waits+1 && x.sequence==submits && x.target==targets[waits]);
			++waits;
			q.out.result=fault("pending") ? RENKU_VLD_PENDING:RENKU_VLD_VISIBLE;
			break;
		case RENKU_VLD_READ: {
			const auto seq=reads==8 ? head[6]:reads+1;
			assert(seq && seq<=waits && reads<head[5] && x.sequence==seq && x.target==targets[seq-1]);
			assert(x.bytes==256*144*3u/(head[2]==10 ? 1:2));
			auto* data=reinterpret_cast<unsigned char*>(x.address);
			assert(fread(data,1,x.bytes,pixels)==x.bytes);
			if (fault("uv")) data[x.bytes-1]^=1;
			q.out.bytes=x.bytes;
			++reads;
			break;
		}
		case RENKU_VLD_UNBIND: ++unbinds; break;
		default: abort();
	}
}
}

extern "C" int __real_avpriv_open(const char*,int,...);
extern "C" int __wrap_avpriv_open(const char* path,int flags,...)
{
	if (strcmp(path,"/dev/misc/n150_render")) {
		assert(!(flags&O_CREAT));
		return __real_avpriv_open(path,flags);
	}
	assert(flags==O_RDWR && original<0);
	if (fault("cpu")) { errno=ENODEV; return -1; }
	original=open("/dev/null",flags);
	assert(original>=0);
	return original;
}

extern "C" int n150ModelCall(int fd,unsigned long op,...) noexcept
{
	assert(original>=0 && fd!=original && fcntl(fd,F_GETFD)==FD_CLOEXEC);
	va_list ap;
	va_start(ap,op);
	if (op==RENKU_N150_MEDIA_QUERY) {
		auto* caps=va_arg(ap,renku_n150_media_caps*);
		assert(va_arg(ap,size_t)==sizeof(*caps));
		const renku_n150_media_caps empty{1,32,0,0,0,0,0,0};
		assert(!memcmp(caps,&empty,sizeof(empty)));
		queryFd=fd;
		// NativeRenderDriver::mediaQuery + MediaSession::discover retain
		// the empty header when the render file has no VD0 media offer.
		if (!fault("no-offer")) *caps={1,32,0x46d48086,0x80391e50,15,codec,0,0};
		++queries;
	} else {
		assert(op==RENKU_N150_MEDIA_VLD);
		auto* q=va_arg(ap,renku_vld_control*);
		assert(va_arg(ap,size_t)==sizeof(*q));
		control(*q);
	}
	va_end(ap);
	return 0;
}

int main(int argc,char** argv)
{
	if (argc==2 && !strcmp(argv[1],"--verify-window-loader")) {
		puts("N150_WINDOW_LINK=PASS EGL=private DRM=private VA=private FFmpeg=private "
			"context=none hidden_view=1 bitmaps=2 VCS=NOT_RUN GPU=NOT_RUN");
		return 0;
	}
	if (argc==2 && !strcmp(argv[1],"--verify-cpu-corpus")) {
		const int rc=n150_verify::cpuCorpus();
		assert(!queries && !limits && !bindings && !submits && !waits && !reads && !unbinds);
		return rc;
	}
	if (argc!=3 || strcmp(argv[1],"--verify-stream")) return 1;
	for (const auto& clip:n150_verify::clips) if (!strcmp(clip.name,argv[2])) {
		if (fault("cpu")) return n150_verify::Probe(clip).run();
		if (fault("no-offer")) {
			const auto rc=n150_verify::Probe(clip).run();
			assert(queries==1 && !limits && !bindings && !submits && !waits && !reads && !unbinds);
			assert(original>=0 && queryFd>=0 && fcntl(original,F_GETFD)<0 && errno==EBADF
				&& fcntl(queryFd,F_GETFD)<0 && errno==EBADF);
			return rc;
		}
		switch (clip.codec) {
			case AV_CODEC_ID_H264:
				codec=RENKU_N150_CODEC_AVC_IP_ONLY;
				profile=RENKU_AVC_HIGH_IP;
				break;
			case AV_CODEC_ID_HEVC:
				codec=RENKU_N150_CODEC_HCP_IP_ONLY;
				profile=clip.depth==8 ? RENKU_HEVC_MAIN:RENKU_HEVC_MAIN10;
				break;
			case AV_CODEC_ID_VP9:
				codec=RENKU_N150_CODEC_VP9;
				profile=clip.depth==8 ? RENKU_VP9_0:RENKU_VP9_2;
				break;
			case AV_CODEC_ID_AV1:
				codec=RENKU_N150_CODEC_AV1;
				profile=clip.depth==8 ? RENKU_AV1_MAIN:RENKU_AV1_MAIN10;
				break;
			default: abort();
		}
		if (fault("other-depth") && clip.codec!=AV_CODEC_ID_H264) {
			profile=clip.depth==8 ? profile<<1:profile>>1;
			const auto rc=n150_verify::Probe(clip).run();
			assert(!rc && original>=0 && queryFd>=0 && fcntl(original,F_GETFD)<0 && errno==EBADF
				&& fcntl(queryFd,F_GETFD)<0 && errno==EBADF);
			assert(queries>=2 && limits==1 && !bindings && !submits && !waits && !reads && !unbinds);
			return rc;
		}
		char name[80];
		snprintf(name,sizeof(name),"./clips/%s.nvp",clip.name);
		pixels=fopen(name,"rb");
		assert(pixels && fread(head,1,sizeof(head),pixels)==sizeof(head));
		assert(!fseek(pixels,head[5]*12+head[7],SEEK_CUR));
		const int rc=n150_verify::Probe(clip).run();
		fprintf(stderr,"HOST_MODEL profile=%u submits=%u waits=%u reads=%u unbinds=%u\n",
			profile,submits,waits,reads,unbinds);
		fclose(pixels);
		if (fault("uv") || fault("pending")) {
			assert(rc==2 && submits==1 && waits==1 && reads==unsigned(fault("uv")));
		} else {
			assert(!rc && submits==8 && waits==8 && reads==head[5] && unbinds==1);
		}
		return rc;
	}
	return 1;
}
