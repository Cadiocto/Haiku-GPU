// SPDX-License-Identifier: MIT
#include "../experiments/run002/media/gmmlib/LinearSurface.h"
#include "../experiments/run002/media/Run002SurfaceQueue.h"
#include "run002_yuv_reference.h"
#include <assert.h>
#include <string.h>
#include <initializer_list>
#include <stdio.h>
using n150_media::LinearSurface;
using n150_media::validLinearSurface;
using n150_media::LinearStorage;
using n150_media::matchesPlanar420;
using Queue=n150_media::SurfaceQueue<3>;

static void checkFence(const LinearStorage (&pool)[3],const uint8_t* ref,size_t bytes)
{
	using C=Queue::Completion;
	using E=Queue::Event;
	using S=Queue::Status;
	using M=n150_media::SdrMatrix;
	Queue queue,other;
	struct Owner {
		Queue::Ticket ticket;
		S status;
		const uint8_t* base;
		unsigned observations;
	} owner{{},S::Pending,pool[0].base,0};
	const Queue::Producer producer{&owner,[](void* cookie,Queue::Ticket ticket,
		const LinearStorage& storage) {
		auto& f=*static_cast<Owner*>(cookie);
		assert(ticket.owner==f.ticket.owner && ticket.serial==f.ticket.serial);
		assert(storage.base==f.base);
		++f.observations;
		return f.status;
	}};
	auto& t=owner.ticket;
	LinearStorage slot{};
	Queue::Frame frame{};
	int64_t wait=0;
	assert(queue.configure(pool) && !queue.beginFenced(0,{},t,slot));
	assert(queue.beginFenced(0,producer,t,slot));
	const auto old=t;
	assert(other.completeFenced(t,ref,bytes)==C::Invalid);
	assert(queue.complete(t,ref,bytes)==C::Invalid && !queue.cancel(t));
	assert(queue.poll(0,1000,false,wait,frame)==E::Pending);
	assert(queue.completeFenced(t,nullptr,0)==C::Pending);
	queue.seek();
	owner.status=S(99);
	assert(queue.completeFenced(t,nullptr,0)==C::Pending);
	assert(!queue.close() && !queue.configure(pool) && !queue.cancel(t));
	Queue::Ticket next;
	assert(queue.begin(0,next,slot) && slot.base!=pool[0].base && queue.cancel(next));
	owner.status=S::CpuVisible;
	assert(queue.completeFenced(t,nullptr,0)==C::Discarded);
	assert(queue.beginFenced(0,producer,t,slot));
	assert(queue.completeFenced(old,ref,bytes)==C::Invalid);
	owner.status=S::FailedAndRetired;
	assert(queue.completeFenced(t,nullptr,0)==C::Failed && queue.idle());
	assert(queue.begin(0,next,slot) && queue.beginFenced(0,producer,t,slot));
	uint8_t saved[54];
	memcpy(saved,slot.base,bytes);
	memcpy(slot.base,ref,bytes);
	assert(queue.complete(next,slot.base,bytes)==C::Mismatch);
	memcpy(slot.base,saved,bytes);
	owner.base=slot.base;
	assert(queue.completeFenced(t,nullptr,0)==C::Failed);
	owner.base=pool[0].base;
	assert(queue.beginFenced(0,producer,t,slot));
	owner.status=S::CpuVisible;
	assert(queue.completeFenced(t,ref,bytes)==C::Ready);
	assert(queue.completeFenced(t,ref,bytes)==C::Invalid && owner.observations==6);

	uint8_t pixels[3*24];
	memset(pixels,0xcc,sizeof(pixels));
	assert(!queue.copyBgra(t,M::Limited709,pixels,sizeof(pixels),24));
	assert(queue.poll(0,1000,false,wait,frame)==E::Display);
	assert(!queue.copyBgra(t,M::Limited709,pixels,67,24));
	assert(!queue.copyBgra(t,M::Limited709,pixels,sizeof(pixels),19));
	assert(!queue.copyBgra(t,M(99),pixels,sizeof(pixels),24));
	assert(!queue.copyBgra(t,M::Limited709,pool[2].base,pool[2].mapped,24));
	assert(!queue.copyBgra(t,M::Limited709,slot.base,slot.mapped,24));
	for (auto b:pixels) assert(b==0xcc);
	for (auto matrix:{M::Limited601,M::Limited709}) {
		assert(queue.copyBgra(t,matrix,pixels,68,24));
		checkBgra(ref,slot.layout.p010,matrix==M::Limited709,5,3,pixels,24);
		for (unsigned i=0;i<3;++i) for (unsigned j=20;j<24;++j)
			assert(pixels[i*24+j]==0xcc);
	}
	using R=n150_media::VideoRotation;
	uint8_t portrait[5*16];
	memset(portrait,0xa5,sizeof(portrait));
	assert(!queue.copyBgra(t,M::Limited709,portrait,75,16,R::Right));
	assert(!queue.copyBgra(t,M::Limited709,portrait,80,11,R::Left));
	assert(!queue.copyBgra(t,M::Limited709,portrait,80,24,R(45)));
	assert(!queue.copyBgra(t,M::Limited709,portrait,80,UINT32_MAX,R::Right));
	assert(!queue.copyBgra(t,M::Limited709,pool[1].base,pool[1].mapped,16,R::Left));
	for (auto b:portrait) assert(b==0xa5);
	for (auto angle:{R::Right,R::Left}) {
		assert(queue.copyBgra(t,M::Limited709,portrait,76,16,angle));
		checkBgra(ref,slot.layout.p010,true,5,3,portrait,16,unsigned(angle));
		for (unsigned i=0;i<5;++i) for (unsigned j=12;j<16;++j)
			assert(portrait[i*16+j]==0xa5);
	}
	queue.seek();
	assert(!queue.copyBgra(t,M::Limited709,portrait,76,16,R::Right));
	assert(!queue.copyBgra(t,M::Limited709,pixels,sizeof(pixels),24));
	assert(!queue.close() && queue.release(t) && queue.close());
	assert(!queue.copyBgra(t,M::Limited709,pixels,sizeof(pixels),24));
}

// A producer may synchronously enter the callback chain again. A nested
// observation must never publish storage that the outer observer still owns.
static void checkReentry(const LinearStorage (&pool)[3],const uint8_t* ref,size_t bytes)
{
	using C=Queue::Completion;
	using S=Queue::Status;
	Queue queue;
	struct Nested {
		Queue& queue;
		const uint8_t* ref;
		size_t bytes;
		unsigned calls=0;
		C inner=C::Ready;
	} owner{queue,ref,bytes};
	const Queue::Producer producer{&owner,[](void* cookie,Queue::Ticket ticket,
		const LinearStorage&) {
		auto& f=*static_cast<Nested*>(cookie);
		if (++f.calls==1) {
			f.inner=f.queue.completeFenced(ticket,f.ref,f.bytes);
			return S::Pending;
		}
		return S::CpuVisible;
	}};
	Queue::Ticket t;
	LinearStorage slot{};
	Queue::Frame frame{};
	int64_t wait=0;
	assert(queue.configure(pool) && queue.beginFenced(7,producer,t,slot));
	assert(queue.completeFenced(t,ref,bytes)==C::Pending);
	assert(owner.inner==C::Invalid && owner.calls==1);
	assert(queue.poll(7,50,false,wait,frame)==Queue::Event::Pending && !frame.base);
	assert(!queue.cancel(t) && !queue.close());
	assert(queue.completeFenced(t,ref,bytes)==C::Ready && owner.calls==2);
	assert(queue.poll(7,50,false,wait,frame)==Queue::Event::Display && frame.base==slot.base);
	assert(queue.release(frame.ticket) && queue.close());
}

static void checkQueue(bool p010)
{
	// Odd size, two distinct pitches, nonzero offsets and untouched padding.
	uint8_t backing[3][96],reference[54]{};
	memset(backing,0xa5,sizeof(backing));
	const size_t component=p010 ? 2 : 1;
	const size_t bytes=27*component;
	const LinearSurface layout{96,4,48,5,3,12,16,p010};
	LinearStorage pool[3]{};
	for (unsigned i=0;i<3;++i) {
		pool[i]={backing[i],sizeof(backing[i]),layout};
		for (unsigned sample=0;sample<27;++sample) {
			const auto value=(sample*67+25)%(p010 ? 1024 : 256);
			const auto index=sample<15 ? sample : (sample-15)%6;
			const size_t at=sample<15 ? 4+(index/5)*12+(index%5)*component
				: 48+(index/3)*16+(2*(index%3)+(sample>=21))*component;
			reference[component*sample]=uint8_t(value);
			backing[i][at]=uint8_t(value<<(p010 ? 6 : 0));
			if (p010) {
				reference[2*sample+1]=uint8_t(value>>8);
				backing[i][at]|=0x3f; // unused low bits
				backing[i][at+1]=uint8_t(value>>2);
			}
		}
		assert(matchesPlanar420(pool[i],reference,bytes));
	}
	checkFence(pool,reference,bytes);
	checkReentry(pool,reference,bytes);
	for (size_t sample=0;sample<27;++sample) {
		reference[sample*component]^=1;
		assert(!matchesPlanar420(pool[0],reference,bytes));
		reference[sample*component]^=1;
	}
	assert(!matchesPlanar420(pool[0],reference,bytes-1));
	assert(!matchesPlanar420(pool[0],reference,bytes+1));
	assert(!matchesPlanar420(pool[0],nullptr,bytes));
	assert(!matchesPlanar420(pool[0],backing[0],bytes));
	Queue queue,other;
	Queue::Ticket a,b,c,d;
	LinearStorage output{};
	assert(!queue.begin(0,a,output));
	pool[2].mapped=95;
	assert(!queue.configure(pool));
	pool[2].mapped=96;
	pool[2].base=reinterpret_cast<uint8_t*>(UINTPTR_MAX-95);
	assert(!queue.configure(pool));
	pool[2].base=backing[1]+1;
	assert(!queue.configure(pool));
	pool[2].base=backing[2];
	pool[2].layout.width=4;
	assert(!queue.configure(pool));
	pool[2].layout.width=5;
	assert(queue.configure(pool));
	assert(!queue.begin(-1,a,output));
	assert(queue.begin(10000,a,output) && output.base==backing[0]);
	assert(!queue.begin(9999,b,output));
	assert(queue.begin(10000,b,output) && output.base==backing[1]);
	assert(queue.begin(20000,c,output) && output.base==backing[2]);
	assert(!queue.begin(30000,d,output) && !queue.configure(pool));
	assert(!queue.release(a) && !other.cancel(a));
	using C=Queue::Completion;
	using E=Queue::Event;
	Queue::Frame frame{};
	int64_t wait=-1;
	auto poll=[&](int64_t now) { return queue.poll(now,1000,false,wait,frame); };
	assert(queue.complete(b,reference,bytes)==C::Ready);
	assert(queue.complete(b,reference,bytes)==C::Invalid);
	assert(poll(10000)==E::Pending && !frame.base);
	assert(queue.complete(a,reference,bytes)==C::Ready);
	queue.pause(true);
	assert(poll(12000)==E::Paused);
	queue.pause(false);
	assert(poll(-1)==E::Invalid && !wait);
	assert(poll(6000)==E::Early && wait==4000);
	assert(poll(9000)==E::Wait && wait==1000);
	assert(poll(10000)==E::Display && frame.base==backing[0] && frame.pts==10000);
	assert(frame.ticket.serial==a.serial && !queue.cancel(a));
	assert(!queue.begin(30000,d,output));
	assert(poll(11000)==E::Late && !frame.base && !queue.release(b));
	assert(queue.begin(30000,d,output) && output.base==backing[1]);
	assert(queue.complete(d,reference,bytes)==C::Ready);
	queue.seek();
	assert(poll(0)==E::Empty && !queue.idle() && !queue.close());
	assert(queue.begin(0,d,output) && output.base==backing[1]);
	assert(!queue.begin(1,b,output)); // old writer and display still hold slots
	assert(queue.complete(c,nullptr,0)==C::Discarded);
	assert(!other.release(a) && queue.release(a) && !queue.release(a));
	assert(queue.complete(c,reference,bytes)==C::Invalid);
	output.base[4]^=0x80;
	assert(queue.complete(d,reference,bytes)==C::Mismatch);
	output.base[4]^=0x80;
	assert(queue.idle() && poll(0)==E::Empty);
	assert(queue.configure(pool) && queue.begin(100,d,output));
	assert(!queue.cancel(a) && !queue.release(a));
	assert(queue.complete(d,reference,bytes)==C::Ready);
	assert(queue.poll(-1,0,true,wait,frame)==E::Display && !wait);
	assert(queue.release(frame.ticket) && queue.idle());
	assert(queue.begin(200,d,output) && queue.cancel(d));
	assert(!queue.cancel(d) && queue.idle());
	queue.pause(true);
	assert(queue.close() && !queue.begin(201,b,output));
	assert(queue.configure(pool) && queue.begin(0,b,output));
	assert(!queue.cancel(d) && poll(0)==E::Pending);
	assert(queue.cancel(b) && queue.close());

	// Synthetic media clock, 60 seeks and 30 stream lifetimes. Keep the
	// previous display lease until its replacement has been delivered.
	Queue::Frame shown{};
	for (unsigned i=0;i<36000;++i) {
		if (i%1200==0) assert(queue.configure(pool));
		if (i%600==0) queue.seek();
		const int64_t pts=int64_t(i%600)*1001000/60;
		assert(queue.begin(pts,a,output) && shown.base!=output.base);
		assert(queue.complete(a,reference,bytes)==C::Ready);
		if (i%100==0) {
			queue.pause(true);
			assert(poll(pts)==E::Paused);
			queue.pause(false);
		}
		assert(poll(pts)==E::Display && frame.base==output.base);
		if (shown.base) assert(queue.release(shown.ticket));
		shown=frame;
		if (i%1200==1199) {
			assert(queue.release(shown.ticket) && queue.close());
			shown={};
		}
	}
}

int main()
{
	for (bool p010: {false,true}) {
		checkQueue(p010);
		const LinearSurface good{16384,0,8192,63,61,128,128,p010};
		assert(validLinearSurface(good));
		for (int i=0;i<8;++i) {
			auto x=good;
			switch(i) {
				case 0: x.width=0; break;
				case 1: x.height=UINT32_MAX; break;
				case 2: x.yPitch=p010?124:62; break;
				case 3: x.uvPitch=p010?126:63; break;
				case 4: x.yOffset=x.uvOffset; break;
				case 5: x.uvOffset=x.bytes-1; break;
				case 6: x.uvOffset=64; break;
				case 7: x.yOffset=UINT64_MAX; break;
			}
			assert(!validLinearSurface(x));
		}
	}
	puts("PASS: NV12/P010 bounds, rounded chroma, pitch, producer fences, seek retention, BT.601/709 BGRA and queue lifetimes");
}
