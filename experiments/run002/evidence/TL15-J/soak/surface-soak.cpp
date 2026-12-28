// SPDX-License-Identifier: MIT
// Serialized Linux host test. One reference ledger in issue order, no
// knowledge of the queue's physical slot order or internal state machine.
#include "Run002SurfaceQueue.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <list>

using namespace n150_media;
namespace {
constexpr unsigned n=6, w=17, h=9, cw=9, ch=5, size=768, step=48;
constexpr unsigned samples=w*h+2*cw*ch;
using Q=SurfaceQueue<n>;
using E=Q::Event;
using C=Q::Completion;
using S=Q::Status;
struct Item {
	Q::Ticket key{};
	LinearStorage slot{};
	unsigned epoch=0,due=0;
	int64_t pts=0;
	bool writing=true,reading=false;
	S signal=S::Pending;
	unsigned calls=0;
	uint8_t frozen[size]{},ref[2*samples]{};
};
S observe(void* cookie,Q::Ticket ticket,const LinearStorage& slot)
{
	auto& i=*static_cast<Item*>(cookie);
	assert(ticket.owner==i.key.owner && ticket.serial==i.key.serial);
	assert(slot.base==i.slot.base && slot.mapped==size);
	++i.calls;
	return i.signal;
}

void paint(Item& i,bool ten)
{
	// Use independent planar and semiplanar offsets, including odd edges.
	memset(i.frozen,0xbc,size);
	const unsigned bytes=ten ? 2:1;
	for (unsigned p=0;p<samples;++p) {
		const bool y=p<w*h;
		const unsigned a=y ? p:(p-w*h)%(cw*ch);
		const unsigned offset=y ? 8+a/w*step+a%w*bytes
			: 448+a/cw*56+(a%cw*2+(p>=w*h+cw*ch))*bytes;
		const unsigned v=(i.key.serial*91+p*157+3)%(ten ? 1024:256);
		i.ref[p*bytes]=uint8_t(v);
		i.frozen[offset]=uint8_t(ten ? v<<6:v);
		if (ten) {
			i.ref[p*bytes+1]=uint8_t(v>>8);
			i.frozen[offset+1]=uint8_t(v>>2);
		}
	}
	memcpy(i.slot.base,i.frozen,size);
}

void run(bool ten)
{
	uint32_t seed=ten ? 710:812;
	const auto next=[&]() { seed=1664525u*seed+1013904223u; return seed; };
	uint8_t data[n][size],bgra[h][w*4+7];
	LinearStorage pool[n];
	for (unsigned j=0;j<n;++j)
		pool[j]={data[j],size,{size,8,448,w,h,step,56,ten}};
	Q q,other;
	Q::Ticket stale{};
	std::list<Item> outstanding;
	const size_t refBytes=samples*(ten ? 2:1);
	unsigned epoch=0,issued=0,accounted=0,blocked=0,shown=0,retained=0,paused=0;
	unsigned pending=0,failed=0,mismatch=0,discard=0,late=0,seekWriting=0,released=0;
	unsigned seekDropped=0,nonhead=0,early=0,waited=0,readbacks=0;
	const auto staleCheck=[&](Q::Ticket key) {
		assert(!q.cancel(key) && !q.release(key));
		assert(q.completeFenced(key,nullptr,0)==C::Invalid);
		assert(q.complete(key,nullptr,0)==C::Invalid);
		assert(!q.copyBgra(key,SdrMatrix::Limited709,*bgra,sizeof bgra,sizeof bgra[0]));
	};
	const auto seek=[&]() {
		q.seek();
		++epoch;
		for (auto j=outstanding.begin();j!=outstanding.end();) {
			if (j->writing || j->reading) {
				if (j->writing && j->epoch+1==epoch) ++seekWriting;
				++j;
			} else {
				stale=j->key;
				j=outstanding.erase(j);
				++accounted;
				++seekDropped;
			}
		}
	};
	constexpr unsigned cycles=1000,ticks=500;
	for (unsigned cycle=0;cycle<cycles;++cycle) {
		assert(q.configure(pool));
		int64_t last=0;
		bool pause=false;
		for (unsigned now=0;now<=ticks;++now) {
			const bool drain=now==ticks;
			if (drain || next()%37==0) { seek(); last=0; }
			if (!drain && next()%29==0) { pause=!pause; q.pause(pause); }
			for (auto j=outstanding.begin();j!=outstanding.end();) {
				auto& i=*j;
				assert(!memcmp(i.frozen,i.slot.base,size));
				bool retire=false;
				if (i.writing) {
					assert(!q.cancel(i.key) && !q.release(i.key));
					assert(q.complete(i.key,i.ref,refBytes)==C::Invalid);
					const unsigned roll=next()%19;
					i.signal=(!drain && now<i.due) ? S::Pending
						: roll==0 ? S::FailedAndRetired:S::CpuVisible;
					const bool corrupt=roll==1;
					const auto calls=i.calls;
					if (corrupt) i.ref[refBytes-1]^=1;
					const auto result=q.completeFenced(i.key,i.ref,refBytes);
					if (corrupt) i.ref[refBytes-1]^=1;
					assert(i.calls==calls+1);
					if (i.signal==S::Pending) { assert(result==C::Pending); ++pending; }
					else if (i.signal==S::FailedAndRetired) {
						assert(result==C::Failed); ++failed; retire=true;
					} else if (i.epoch!=epoch) {
						assert(result==C::Discarded); ++discard; retire=true;
					} else if (corrupt) {
						assert(result==C::Mismatch); ++mismatch; retire=true;
					} else {
						assert(result==C::Ready);
						i.writing=false;
						for (auto k=outstanding.begin();k!=j;++k)
							if (k->writing && k->epoch==epoch) { ++nonhead; break; }
					}
				} else if (i.reading) {
					memset(bgra,0x55,sizeof bgra);
					const bool allowed=i.epoch==epoch;
					assert(q.copyBgra(i.key,SdrMatrix::Limited709,*bgra,sizeof bgra,
						sizeof bgra[0])==allowed);
					if (allowed) ++readbacks;
					for (const auto& row:bgra) {
						for (unsigned x=allowed ? w*4:0;x<sizeof row;++x) assert(row[x]==0x55);
						if (allowed) for (unsigned x=3;x<w*4;x+=4) assert(row[x]==255);
					}
					if (drain || now>=i.due) {
						assert(q.release(i.key)); ++released;
						if (!allowed) ++retained;
						retire=true;
					}
				}
				if (retire) {
					stale=i.key;
					j=outstanding.erase(j);
					staleCheck(stale);
					++accounted;
				} else ++j;
			}
			if (drain) break;
			// A full queue has no right to reuse a reader's or writer's mapping.
			if (next()%5!=0) {
				const bool available=outstanding.size()<n;
				outstanding.emplace_back();
				auto& i=outstanding.back();
				i.pts=last+next()%214;
				i.epoch=epoch; i.due=now+1+next()%10;
				assert(q.beginFenced(i.pts,{&i,observe},i.key,i.slot)==available);
				if (!available) {
					assert(!i.key.serial && !i.slot.base);
					++blocked; outstanding.pop_back();
				} else {
					++issued; last=i.pts;
					assert(i.key.owner==&q && i.key.serial==issued);
					for (auto& k:outstanding)
						if (&k!=&i) assert(k.slot.base!=i.slot.base);
					paint(i,ten);
					staleCheck({&other,i.key.serial});
				}
			}
			if (stale.serial) staleCheck(stale);
			auto head=outstanding.begin();
			while (head!=outstanding.end() && (head->reading || head->epoch!=epoch)) ++head;
			constexpr int delays[]={-3001,-3000,-1,0,1,1999,2000,2001};
			const int delta=delays[(next()>>16)%8];
			const bool offline=next()%11==0;
			const int64_t clock=(head==outstanding.end() ? 0:head->pts)+delta;
			int64_t wait=-1;
			Q::Frame frame{};
			const E result=q.poll(clock,2000,offline,wait,frame);
			const E wanted=pause ? E::Paused : head==outstanding.end() ? E::Empty
				: head->writing ? E::Pending : offline ? E::Display : clock<0 ? E::Invalid
				: delta>=2000 ? E::Late : delta>=0 ? E::Display : delta< -3000 ? E::Early:E::Wait;
			assert(result==wanted);
			assert(wait==((wanted==E::Wait || wanted==E::Early) ? -delta:0));
			paused+=result==E::Paused; early+=result==E::Early; waited+=result==E::Wait;
			if (result==E::Display) {
				assert(frame.ticket.owner==&q && frame.ticket.serial==head->key.serial);
				assert(frame.base==head->slot.base && frame.pts==head->pts && frame.layout.p010==ten);
				head->reading=true; head->due=now+2+next()%17;
				++shown;
			} else {
				assert(!frame.ticket.owner && !frame.ticket.serial && !frame.base);
				if (result==E::Late) {
					stale=head->key; outstanding.erase(head);
					++late; ++accounted;
				}
			}
			assert(q.idle()==outstanding.empty());
			if (!outstanding.empty()) assert(!q.close() && !q.configure(pool));
			assert(issued==accounted+outstanding.size());
		}
		assert(q.idle() && outstanding.empty() && q.close());
		Q::Ticket key; LinearStorage slot{};
		assert(!q.begin(0,key,slot));
		staleCheck(stale);
	}
	assert(issued==released+seekDropped+late+discard+failed+mismatch && released==shown);
	for (auto count:{shown,retained,pending,paused,failed,mismatch,discard,late,seekWriting,
			seekDropped,blocked,nonhead,early,waited,readbacks}) assert(count>100);
	printf("PASS %s ticks=%u cycles=%u issued=%u returned=%u displayed=%u retained_release=%u "
		"pending=%u failed=%u mismatch=%u discarded=%u late=%u seek_writer=%u seek_ready=%u "
		"blocked=%u reordered=%u paused=%u early=%u waited=%u readbacks=%u\n",
		ten ? "P010":"NV12",ticks*cycles,cycles,issued,accounted,shown,retained,pending,
		failed,mismatch,discard,late,seekWriting,seekDropped,blocked,nonhead,paused,early,waited,readbacks);
}
}
int main() { run(false); run(true); }
