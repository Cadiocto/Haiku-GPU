// SPDX-License-Identifier: MIT
// Compare host work outside the wrapped ioctl. No DMA or panel timers.
#include "model.h"
#include "N150FrameClient.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <ctime>
#include <vector>

using namespace n150_render;
namespace {
int64_t cpuNs()
{
	timespec t{};
	assert(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t)==0);
	return int64_t(t.tv_sec)*1000000000+t.tv_nsec;
}

enum Case { ChangeRow,Move,Resize,Scroll,Split };

void measure(Case workload,const char* name)
{
	constexpr unsigned w=1920,h=1200,pitch=w+7;
	std::vector<uint32_t> back(w*h,0),front(w*h,17),input(pitch*h);
	for (unsigned i=0;i<input.size();++i) input[i]=i*0x9183517u;
	const Surface logical{reinterpret_cast<uint8_t*>(back.data()),4*back.size(),w,h,4*w};
	const Surface panel{reinterpret_cast<uint8_t*>(front.data()),4*front.size(),h,w,4*h};
	const Surface image{reinterpret_cast<uint8_t*>(input.data()),4*input.size(),960,640,4*pitch};
	const LayerSource source{image.pixels,4*pitch};
	const bool scrolling=workload==Scroll || workload==Split;
	model={};
	DesktopQueue queue;
	FrameClient client;
	constexpr unsigned n=41,warmup=7;
	int64_t samples[n]{},bytes=0;
	for (unsigned i=0;i<n+warmup;++i) {
		const unsigned a=i%2,b=1-a;
		n150_frame_rect boxes[2]{};
		if (workload==ChangeRow) {
			input[(131*i%h)*pitch+w-1]^=1;
			boxes[0]={0,0,w,h,0,0,0,N150_FRAME_COPY};
		} else if (workload==Move) {
			boxes[0]={71+a,53+a,1663,935,71+a,53+a,0,N150_FRAME_COPY};
		} else if (workload==Resize) {
			boxes[0]={71,53,1663+a,935+a,71,53,0,N150_FRAME_COPY};
		} else {
			input[1+pitch]^=i+1;
			boxes[0]={a,a,workload==Split ? 479u:959u,639,b,b,0,N150_FRAME_COPY};
			boxes[1]={485+a,a,474,639,485+b,b,0,N150_FRAME_COPY};
		}
		const auto before=model;
		const auto start=cpuNs();
		assert(client.submit(queue,logical,panel,90,1,boxes,workload==Split ? 2:1,1,
			scrolling ? nullptr:&source,scrolling ? &image:nullptr));
		const auto delta=cpuNs()-start-(model.ioctlCpuNs-before.ioctlCpuNs);
		assert(delta>0 && model.sequence==i+1 && model.upload==model.download);
		if (i>=warmup) {
			samples[i-warmup]=delta;
			bytes+=model.upload-before.upload;
		}
	}
	assert(client.traffic().verified==n+warmup && !client.traffic().failed);
	assert(std::all_of(front.begin(),front.end(),[](auto p){return p==17;}));
	std::sort(samples,samples+n);
	printf("PROJECT_CPU case=%s n=%u p50_us=%.1f p95_us=%.1f transfer_B_per_direction=%lld GPU=NOT_RUN\n",
		name,n,samples[n/2]*.001,samples[(n*95+99)/100-1]*.001,(long long)bytes);
}
}

int main()
{
	measure(ChangeRow,"single_row");
	measure(Move,"move");
	measure(Resize,"resize");
	measure(Scroll,"scroll");
	measure(Split,"split");
}
