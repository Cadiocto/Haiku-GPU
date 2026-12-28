// SPDX-License-Identifier: MIT
#include "../experiments/run002/FrameRing.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
using namespace n150_copy;
namespace {
constexpr RingInput in{4096,8192,12288,16384,0,0};
constexpr uint64_t epoch=0x100000007;
constexpr uint32_t guard=0xdad00dad;
FrameList scene(unsigned n,unsigned w,unsigned h)
{
	FrameList list{1,w,h,n,{}};
	for (unsigned i=0;i<n;++i) {
		uint32_t start=i*h/n,stop=(i+1)*h/n;
		list.rect[i]=(i&1)
			? FrameRect{0,start,w,stop-start,0,0,i,BltOperation::Fill}
			: FrameRect{1,start,w-1,stop-start,0,start,0,BltOperation::Copy};
	}
	return list;
}

void reference(unsigned count,FrameList list,const uint32_t* words,RingTails tails,FrameKey key)
{
	// Independently produce the small-surface ring. Only the ten payload
	// dwords may differ per operation. Check those with the XY encoder.
	BltBatch b{};
	b.count=count;
	for (unsigned i=0;i<count;++i)
		b.jobs[i]={1,1,1,8,1,0,32,0,i*32,0,8192,i+1,0};
	uint32_t small[256];
	RingTails t{};
	auto req=in;
	req.sequence=key.ticket.sequence;
	req.nonce=BcsLifetime::nonceFor(req.sequence);
	assert(count==1 ? packBcsRing(req,small,256,t,b.jobs[0])
		: packBcsRing(req,small,256,t,b));
	assert(t.normal==tails.normal && t.workaround==tails.workaround);
	assert(t.normal+8==t.workaround && t.workaround==4*(40+14*(count-1)));
	FramePackets p;
	assert(packFrame(list,p) && p.count==count);
	for (unsigned j=0;j<count;++j) std::copy_n(p.data[j],10,small+12+j*14);
	assert(std::equal(small,small+t.workaround/4,words));
}
bool drain(void* cookie,uint64_t serial) { return cookie && serial==*static_cast<uint64_t*>(cookie); }

void test(unsigned w,unsigned h)
{
	FrameRing q;
	auto x=in; x.hwsp=x.context+4096;
	assert(!q.bind(epoch,x) && !q.bind(0,in));
	x=in; x.context=0xffffd000;
	assert(!q.bind(epoch,x));
	x=in; x.ring++;
	assert(!q.bind(epoch,x));
	assert(q.bind(epoch,in) && !q.bind(epoch,in));
	uint32_t data[258],prior=0;
	FrameKey key{};
	RingTails t{};
	FrameObservation old{};
	for (unsigned i=0;i<6141;++i) {
		const unsigned n=i%16+1;
		const size_t words=40+(n-1)*14;
		auto list=scene(n,w,h);
		auto bad=list;
		bad.rect[n-1].h++;
		std::fill_n(data,258,guard);
		t={55,66};
		assert(!q.stage(epoch,prior,bad,data+1,256,t,key));
		assert(!q.stage(epoch,prior,list,data+1,words-1,t,key));
		assert(!q.stage(epoch,prior+1,list,data+1,256,t,key));
		assert(!q.stage(epoch+1,prior,list,data+1,256,t,key));
		assert(t.normal==55 && t.workaround==66 && q.completed()==prior);
		for (auto j:data) assert(j==guard);
		if (i && i%2046==0) {
			assert(!q.stage(epoch,prior,list,data+1,256,t,key));
			uint64_t last=i;
			assert(!q.renew(epoch,nullptr,drain));
			assert(q.renew(epoch,&last,drain));
		}
		assert(q.stage(epoch,prior,list,data+1,words,t,key));
		assert(data[0]==guard && data[words+1]==guard);
		assert(key.ticket.tag==i%2046+1 && key.ticket.series==1+i/2046);
		assert(key.ticket.sequence==i+1);
		reference(n,list,data+1,t,key);
		assert(!q.stage(epoch,prior,list,data+1,256,t,key));
		assert(q.publish(key) && !q.cancel(key) && !q.publish(key));
		const uint32_t stamp=data[4];
		FrameObservation proof{key,data[1+words-11],stamp,data[8],true,true,true,true};
		assert(!q.observe(old));
		for (unsigned j=0;j<12;++j) {
			auto b=proof;
			switch (j) {
				case 0: ++b.key.epoch; break;
				case 1: ++b.key.ticket.tag; break;
				case 2: ++b.key.ticket.series; break;
				case 3: ++b.key.ticket.generation; break;
				case 4: ++b.key.ticket.sequence; break;
				case 5: ++b.sequence; break;
				case 6: ++b.nonce; break;
				case 7: ++b.inverse; break;
				case 8: b.switchedAway=false; break;
				case 9: b.idle=false; break;
				case 10: b.visible=false; break;
				case 11: b.clean=false; break;
			}
			assert(!q.observe(b) && q.completed()==prior);
		}
		assert(q.observe(proof) && !q.observe(proof));
		old=proof;
		prior=q.completed();
		assert(prior==i+1);
	}
	const auto last=scene(16,w,h);
	assert(q.stage(epoch,prior,last,data,256,t,key) && q.cancel(key));
	assert(!q.publish(key) && q.completed()==prior);
	assert(q.stage(epoch,prior,last,data,256,t,key) && q.publish(key));
	assert(q.uncertain(key) && q.state()==BcsLifetime::Quarantined);
	assert(!q.stage(epoch,prior,last,data,256,t,key) && q.completed()==prior);
	printf("PASS %ux%u: 6141 ring comparisons, 3 tag renewals, 73692 malformed proofs, stale/late, cancel and uncertain publication. Host model only, LOAD=0.\n",w,h);
}
}
int main()
{
	test(1920,1200);
	test(1200,1920);
}
