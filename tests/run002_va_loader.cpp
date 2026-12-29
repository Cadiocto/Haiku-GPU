// SPDX-License-Identifier: MIT
// Native libva frontend plus actual dlopen. File identity and VLD limits
// are injected only in the temporary host DSOs. No video hardware is used.
#include "va_renku.h"
#include "RenderMediaVld.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstdlib>

static int original,duplicate=-1;
static bool ready=false,stale=false,failClose=false;
static bool ip=false,hcp=false;
static unsigned hcpProfiles=RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10;
static unsigned maxHcpWidth=3840,extraMask=0;
static unsigned queries,limits,binds,unbinds;
extern "C" int __wrap_ioctl(int fd,unsigned long op,...)
{
	assert(fd!=original && fd>=0 && fcntl(fd,F_GETFD)==FD_CLOEXEC);
	if (duplicate<0) duplicate=fd;
	assert(fd==duplicate);
	va_list ap;
	va_start(ap,op);
	int result=0;
	if (op==RENKU_N150_MEDIA_QUERY) {
		auto* caps=va_arg(ap,renku_n150_media_caps*);
		assert(va_arg(ap,size_t)==sizeof(*caps));
		++queries;
		if (ready) *caps={1,32,0x46d48086,0x80391e50,15,
			stale ? 2u : hcp ? RENKU_N150_CODEC_HCP_IP_ONLY:ip ? RENKU_N150_CODEC_AVC_IP_ONLY:1u,0,0};
		caps->codecs|=extraMask;
	} else {
		assert(op==RENKU_N150_MEDIA_VLD);
		auto* q=va_arg(ap,renku_vld_control*);
		assert(va_arg(ap,size_t)==sizeof(*q));
		q->out.owner=31;
		q->out.result=RENKU_VLD_OK;
		switch (q->in.op) {
			case RENKU_VLD_LIMITS:
				q->out.profiles=hcp ? hcpProfiles:ip ? (RENKU_AVC_HIGH_IDR|RENKU_AVC_HIGH_IP):unsigned(RENKU_AVC_HIGH);
				q->out.max_width=hcp ? maxHcpWidth:1920;
				q->out.max_height=hcp ? 2160:1088;
				++limits;
				break;
			case RENKU_VLD_BIND:
				assert(q->in.owner==31);
				if (hcp) assert((q->in.profile&hcpProfiles) && q->in.count==3);
				else assert(q->in.profile==(ip ? RENKU_AVC_HIGH_IP:RENKU_AVC_HIGH));
				q->out.context=45;
				++binds;
				break;
			case RENKU_VLD_UNBIND:
				assert(q->in.owner==31 && q->in.context==45);
				q->out.context=45;
				if (failClose) result=-1;
				++unbinds;
				break;
			default: abort();
		}
	}
	va_end(ap);
	return result;
}

static void closed()
{
	assert(duplicate>=0 && fcntl(duplicate,F_GETFD)==-1 && errno==EBADF);
	assert(fcntl(original,F_GETFD)>=0);
	duplicate=-1;
}
int main()
{
	original=open("/dev/null",O_RDWR);
	assert(original>=0);
	assert(!vaGetDisplayRenkuN150(original) && !limits);
	closed();
	ready=true;
	auto dpy=vaGetDisplayRenkuN150(original);
	assert(dpy);
	stale=true;
	int major=0,minor=0;
	assert(vaInitialize(dpy,&major,&minor)!=VA_STATUS_SUCCESS && !limits);
	assert(!vaTerminate(dpy));
	closed();
	stale=false;
	for (unsigned i=0;i<2;++i) {
		failClose=i!=0;
		dpy=vaGetDisplayRenkuN150(original);
		assert(dpy && !vaInitialize(dpy,&major,&minor));
		assert(major==1 && minor==22);
		assert(!strcmp(vaQueryVendorString(dpy),"RenkuOS N150 native VLD"));
		VAProfile profiles[16]{};
		int n=0;
		assert(!vaQueryConfigProfiles(dpy,profiles,&n) && n==1 && profiles[0]==VAProfileH264High);
		VAConfigID config=0;
		VASurfaceID surface=0;
		VAContextID context=0;
		assert(!vaCreateConfig(dpy,profiles[0],VAEntrypointVLD,nullptr,0,&config));
		assert(!vaCreateSurfaces(dpy,VA_RT_FORMAT_YUV420,128,80,&surface,1,nullptr,0));
		assert(!vaCreateContext(dpy,config,128,80,VA_PROGRESSIVE,&surface,1,&context));
		if (!failClose) {
			assert(!vaDestroyContext(dpy,context));
			assert(!vaDestroySurfaces(dpy,&surface,1));
			assert(!vaDestroyConfig(dpy,config));
		}
		assert(vaTerminate(dpy)==(failClose ? VA_STATUS_ERROR_OPERATION_FAILED : VA_STATUS_SUCCESS));
		closed();
	}
	assert(queries==9 && limits==2 && binds==2 && unbinds==2);
	failClose=false;
	assert(!vaGetDisplayRenkuN150IP(original));
	closed();
	ip=true;
	assert(!vaGetDisplayRenkuN150(original));
	closed();
	dpy=vaGetDisplayRenkuN150IP(original);
	assert(dpy && !vaInitialize(dpy,&major,&minor));
	assert(!strcmp(vaQueryVendorString(dpy),"RenkuOS N150 AVC High IP subset"));
	VAConfigID id=0;
	VASurfaceID pair[2]{};
	VAContextID context=0;
	assert(!vaCreateConfig(dpy,VAProfileH264High,VAEntrypointVLD,nullptr,0,&id));
	assert(!vaCreateSurfaces(dpy,VA_RT_FORMAT_YUV420,128,80,pair,2,nullptr,0));
	assert(vaCreateContext(dpy,id,128,80,VA_PROGRESSIVE,pair,1,&context)!=VA_STATUS_SUCCESS);
	assert(!vaCreateContext(dpy,id,128,80,VA_PROGRESSIVE,pair,2,&context));
	assert(!vaDestroyContext(dpy,context) && !vaDestroySurfaces(dpy,pair,2));
	assert(!vaDestroyConfig(dpy,id) && !vaTerminate(dpy));
	closed();
	assert(queries==14 && limits==3 && binds==3 && unbinds==3);
	assert(!vaGetDisplayRenkuN150HCP(original));
	closed();
	ip=false;
	assert(!vaGetDisplayRenkuN150HCP(original));
	closed();
	hcp=true;
	for (unsigned i=0;i<2;++i) {
		extraMask=i ? RENKU_N150_CODEC_AVC_IP_ONLY:RENKU_N150_CODEC_HEVC;
		assert(!vaGetDisplayRenkuN150(original));
		closed();
		assert(!vaGetDisplayRenkuN150IP(original));
		closed();
		assert(!vaGetDisplayRenkuN150HCP(original));
		closed();
	}
	extraMask=0;
	assert(!vaGetDisplayRenkuN150(original));
	closed();
	assert(!vaGetDisplayRenkuN150IP(original));
	closed();
	for (unsigned i=0;i<5;++i) {
		hcpProfiles=i==0 ? 0u : (RENKU_HEVC_MAIN|RENKU_HEVC_MAIN10);
		if (i==1) hcpProfiles|=RENKU_AVC_HIGH_IP;
		if (i==2) hcpProfiles|=RENKU_AVC_HIGH;
		if (i==3) maxHcpWidth=4096;
		if (i==4) maxHcpWidth=3839;
		dpy=vaGetDisplayRenkuN150HCP(original);
		assert(dpy && vaInitialize(dpy,&major,&minor)!=VA_STATUS_SUCCESS);
		assert(!vaTerminate(dpy));
		closed();
	}
	maxHcpWidth=3840;
	for (unsigned i=0;i<2;++i) {
		hcpProfiles=i ? RENKU_HEVC_MAIN10:RENKU_HEVC_MAIN;
		dpy=vaGetDisplayRenkuN150HCP(original);
		assert(dpy && !vaInitialize(dpy,&major,&minor));
		assert(!strcmp(vaQueryVendorString(dpy),"RenkuOS N150 HCP Main/Main10 IP subset"));
		VAProfile profiles[8]{};
		int n=0;
		const auto wanted=i ? VAProfileHEVCMain10:VAProfileHEVCMain;
		const auto other=i ? VAProfileHEVCMain:VAProfileHEVCMain10;
		assert(!vaQueryConfigProfiles(dpy,profiles,&n) && n==1 && profiles[0]==wanted);
		assert(vaCreateConfig(dpy,other,VAEntrypointVLD,nullptr,0,&id)!=VA_STATUS_SUCCESS);
		assert(!vaCreateConfig(dpy,wanted,VAEntrypointVLD,nullptr,0,&id));
		VASurfaceID surfaces[21]{};
		assert(!vaCreateSurfaces(dpy,i ? VA_RT_FORMAT_YUV420_10:VA_RT_FORMAT_YUV420,
			128,80,surfaces,21,nullptr,0));
		assert(vaCreateContext(dpy,id,128,80,VA_PROGRESSIVE,surfaces,2,&context)!=VA_STATUS_SUCCESS);
		assert(vaCreateContext(dpy,id,128,80,VA_PROGRESSIVE,surfaces,21,&context)!=VA_STATUS_SUCCESS);
		assert(!vaCreateContext(dpy,id,128,80,VA_PROGRESSIVE,surfaces,3,&context));
		assert(!vaDestroyContext(dpy,context));
		assert(vaCreateContext(dpy,id,128,80,VA_PROGRESSIVE,surfaces,3,&context)!=VA_STATUS_SUCCESS);
		assert(!vaDestroySurfaces(dpy,surfaces,21) && !vaDestroyConfig(dpy,id));
		assert(!vaTerminate(dpy));
		closed();
	}
	assert(limits==10 && binds==5 && unbinds==5 && !close(original));
	puts("PASS private HCP Main/Main10, five invalid LIMITS, two mixed masks refused, 2/21 refused, 3 bound once");
	puts("PASS distinct private AVC IP display, generic discovery refused, 1 target refused, 2 targets bound");
	puts("PASS libva 2.22 actual dlopen + renku_iHD, fd lifetime, BCS_ONLY, stale, clean and failed unbind. Mock ioctl only, VCS=NOT_RUN");
}
