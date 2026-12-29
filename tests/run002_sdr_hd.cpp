// SPDX-License-Identifier: MIT
// Compare only CPU conversion of already decoded full-range frames. No
// presentation, device timing or GPU processing is inferred from this.
#include "Run002VideoConvert.h"
#include "run002_yuv_reference.h"
extern "C" {
#include <libavutil/opt.h>
#include <libswscale/swscale.h>
}
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
#include <sys/resource.h>

constexpr int W=1920,H=1080;
using Clock=std::chrono::steady_clock;
struct Samples {
	std::vector<int64_t> wall,cpu;
	unsigned late=0,preemptedLate=0;
	template<class Operation> void measure(Operation convert,bool warm)
	{
		rusage start{},end{};
		assert(!getrusage(RUSAGE_SELF,&start));
		const auto ticks=std::clock();
		const auto at=Clock::now();
		convert();
		const auto delta=Clock::now()-at;
		const auto used=std::clock()-ticks;
		if (warm) return;
		assert(!getrusage(RUSAGE_SELF,&end));
		wall.push_back(std::chrono::duration_cast<std::chrono::microseconds>(delta).count());
		if (wall.back()*60>1000000) {
			++late;
			preemptedLate+=end.ru_nivcsw!=start.ru_nivcsw;
		}
		cpu.push_back(int64_t(used)*1000000/CLOCKS_PER_SEC);
	}
	void report(const char* label)
	{
		auto print=[](std::vector<int64_t>& samples) {
			std::sort(samples.begin(),samples.end());
			for (unsigned p:{50,95,99}) printf(" %lld",(long long)samples[(samples.size()*p-1)/100]);
		};
		printf("%s frames=%zu wall_us_p50_p95_p99",label,wall.size());
		print(wall);
		printf(" cpu_us_p50_p95_p99");
		print(cpu);
		printf(" over_16.67ms=%u preempted_long_calls=%u\n",late,preemptedLate);
	}
};

int main(int argc,char** argv)
{
	assert(argc==3 && (!strcmp(argv[1],"nv12") || !strcmp(argv[1],"p010le")));
	const bool ten=!strcmp(argv[1],"p010le");
	const int n=atoi(argv[2]),step=ten?2:1;
	assert(n>=10 && n<=10000);
	auto frame=[](int fmt) {
		auto* f=av_frame_alloc();
		assert(f);
		f->format=fmt;
		f->width=W;
		f->height=H;
		assert(av_frame_get_buffer(f,64)==0);
		return f;
	};
	auto* input=frame(ten?AV_PIX_FMT_P010LE:AV_PIX_FMT_NV12);
	input->color_range=AVCOL_RANGE_JPEG;
	input->colorspace=AVCOL_SPC_BT709;
	input->color_primaries=AVCOL_PRI_BT709;
	input->color_trc=AVCOL_TRC_BT709;
	auto* before=frame(AV_PIX_FMT_BGRA);
	auto* after=frame(AV_PIX_FMT_BGRA);
	assert(after->linesize[0]==4*W && before->linesize[0]==4*W);
	// The same default options as the Media Kit scaler on four cores.
	// Retain the output reference here to omit per-call AVFrame setup.
	auto* scaler=sws_alloc_context();
	assert(scaler);
	auto set=[&](const char* key,int value){ assert(!av_opt_set_int(scaler,key,value,0)); };
	set("srcw",W); set("srch",H); set("src_format",input->format);
	set("dstw",W); set("dsth",H); set("dst_format",after->format);
	set("sws_flags",SWS_FAST_BILINEAR); set("threads",4);
	assert(sws_init_context(scaler,nullptr,nullptr)>=0);
	int *from=nullptr,*to=nullptr,range=0,outRange=0,brightness=0,contrast=0,saturation=0;
	assert(!sws_getColorspaceDetails(scaler,&from,&range,&to,&outRange,&brightness,&contrast,&saturation));
	printf("default_range=%d expected_range=1 default_coeff=%d expected_coeff=%d\n",
		range,from[0],sws_getCoefficients(SWS_CS_ITU709)[0]);
	Samples oldPath,newPath;
	unsigned drift=0,maxDelta=0,checked=0;
	for (int i=0;i<n;++i) {
		for (int p=0;p<2;++p) for (int y=0;y<(H>>p);++y)
			assert(fread(input->data[p]+y*input->linesize[p],1,W*step,stdin)==size_t(W*step));
		auto baseline=[&]{assert(sws_scale_frame(scaler,before,input)>=0);};
		auto updated=[&]{
			assert(n150_media::convertVideoBgra(input,after->data[0],W*H*4,W*4)
				==n150_media::Conversion::Complete);
		};
		if (i&1) oldPath.measure(baseline,i<4);
		newPath.measure(updated,i<4);
		if (!(i&1)) oldPath.measure(baseline,i<4);
		if (i!=0 && i!=n/2 && i!=n-1) continue;
		std::vector<uint8_t> planar(W*H*step*3/2);
		auto* dst=planar.data();
		for (int p=0;p<3;++p) for (int y=0;y<(p?H/2:H);++y) {
			const auto* row=input->data[p!=0]+input->linesize[p!=0]*y;
			for (int x=0;x<(p?W/2:W);++x) {
				const auto* s=row+(p?2*x+p-1:x)*step;
				if (ten) { *dst++=uint8_t((s[1]<<2)|(s[0]>>6)); *dst++=s[1]>>6; }
				else *dst++=*s;
			}
		}
		checkBgra(planar.data(),ten,true,W,H,after->data[0],4*W,0,true);
		checked+=W*H;
		// Record disagreement with the default scaler independently.
		// swscale is not the reference for the tags or chroma sampling.
		for (int y=128;y<600;y+=40) for (int x=80;x<W;x+=160)
			for (int ch=0;ch<3;++ch) {
				const int j=4*(W*y+x)+ch;
				const unsigned delta=std::abs(int(before->data[0][j])-int(after->data[0][j]));
				maxDelta=std::max(maxDelta,delta);
				drift+=delta>3;
			}
	}
	assert(getchar()==EOF && !ferror(stdin));
	oldPath.report("default_sws4");
	newPath.report("sdr_sse2");
	printf("PASS %s 1920x1080 full709 RGB32_checked=%u probe_delta_max=%u over3=%u/1296 GPU=NOT_RUN\n",
		argv[1],checked,maxDelta,drift);
	sws_freeContext(scaler);
	av_frame_free(&input);
	av_frame_free(&after);
	av_frame_free(&before);
}
