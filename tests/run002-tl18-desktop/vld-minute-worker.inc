// SPDX-License-Identifier: MIT
// The full packed reference comes from an independent software decoder.
// Validate all generated VA parameters, short references and MFX batches.
// Never open a device or use a generated batch as a completion.
#include "RenderAvcBatch.h"
namespace minute_model {
using namespace n150_media;
static FILE* reference;
static unsigned staged=0,idrs=0,previous=0;
static void attach(TransportDriver& d)
{
	reference=fopen("reference.nv12","rb");
	assert(reference);
	d.inspect=[](const renku_vld_request& in) {
		auto& driver=*TransportDriver::endpoint;
		assert(in.profile==RENKU_AVC_HIGH_IP && in.sequence==staged+1);
		AvcIdrQueue::Binding binding{};
		binding.owner=in.owner;
		binding.context=in.context;
		binding.width=1920;
		binding.height=1088;
		binding.previous=staged;
		binding.count=driver.allocated;
		for (unsigned i=0;i<binding.count;++i) binding.targets[i]=driver.targets[i].id;
		binding.lowDelay=true;
		static uint8_t arena[AvcLayout::maxNal];
		AvcIdrQueue queue(binding,arena,sizeof(arena));
		renku_vld_control q{};
		q.in=in;
		q.in.profile=RENKU_AVC_HIGH; // Same internal parser as RenderMediaSession.
		const auto result=queue.stage(q,[](void* dst,uint64_t src,size_t size) {
			memcpy(dst,reinterpret_cast<const void*>(src),size);
			return true;
		});
		if (result!=AvcIdrQueue::Result::Staged)
			fprintf(stderr,"parser rejected frame %u reason %u\n",staged,unsigned(result));
		assert(result==AvcIdrQueue::Result::Staged);
		const auto* frame=queue.front();
		const bool idr=staged%60==0;
		assert(frame && frame->reference==(idr ? 0:previous) && frame->count==1
			&& frame->weightedPred && frame->maxRefs==1);
		AvcMfx state{};
		AvcLayout layout{};
		static uint32_t words[AvcLayout::predictionPages*1024];
		assert(state.encode(queue) && layout.configure(1920,1088,true));
		const auto n=AvcBatch::encode(layout,*frame,state,in.sequence,words,sizeof(words)/4);
		assert(n && AvcBatch::validBytes(4*n,!idr,!idr) && words[n-3]==in.sequence);
		previous=in.target;
		idrs+=idr;
		++staged;
	};
	d.fillRead=[](uint8_t* pixels,unsigned luma,unsigned tag) {
		assert(luma==1920*1088 && tag==staged);
		// Fill the coded bottom padding with an unmistakable marker.
		constexpr unsigned y=1920*1080;
		assert(fread(pixels,y,1,reference)==1 && fread(pixels+luma,y/2,1,reference)==1);
		memset(pixels+y,0xa5,luma-y);
		memset(pixels+luma+y/2,0xa5,(luma-y)/2);
	};
}
static void finish(const TransportDriver& d)
{
	assert(d.issued==3780 && d.waits==staged && d.reads==staged && staged==3780
		&& idrs==63 && fgetc(reference)==EOF && !ferror(reference) && !fclose(reference));
	fprintf(stderr,"VLD_MODEL cpu_pixels=1 staged=%u idr=%u p=%u reuse=%u VCS=NOT_RUN\n",
		staged,idrs,staged-idrs,d.reuse);
}
}
