// SPDX-License-Identifier: MIT
// Polling sequence from BcsRing.h. See LICENSE.intel, LICENSE.reference and LICENSE.bcs.
// Copyright © 2014, 2016, 2003-2018, 2019 Intel Corporation.
// Native integration Copyright (c) 2026 chevydan6.
#include "FrameRing.h"

namespace n150_copy {
bool FrameRing::bind(uint64_t epoch,RingInput in)
{
	if (!epoch || fEpoch || in.sequence || in.nonce) return false;
	const uint64_t address[]={in.ring,in.hwsp,in.evidence,in.context};
	const uint64_t bytes[]={4096,4096,4096,16384};
	for (unsigned i=0;i<4;++i) {
		if (!address[i] || (address[i]&4095)
			|| address[i]>(UINT64_C(1)<<32)-bytes[i]) return false;
		for (unsigned j=0;j<i;++j)
			if (address[i]<address[j]+bytes[j] && address[j]<address[i]+bytes[i])
				return false;
	}
	fInput=in;
	fEpoch=epoch;
	return true;
}

bool FrameRing::stage(uint64_t epoch,uint32_t after,const FrameList& list,uint32_t* ring,
	size_t words,RingTails& tails,FrameKey& key)
{
	static_assert(kRingWords==40 && kPairExtraWords==14 && kPacketDwords==10);
	static_assert(kRingWords+(kMaxBltBatch-1)*kPairExtraWords<=kGpuPage/4);
	if (!epoch || epoch!=fEpoch || after!=fCompleted || !ring
		|| (reinterpret_cast<uintptr_t>(ring)&3) || state()!=BcsLifetime::Idle)
		return false;
	FramePackets packets;
	if (!packFrame(list,packets)) return false;
	const size_t size=kRingWords+kPairExtraWords*(packets.count-1);
	if (words<size || !fLifetime.prepare(fActive)) return false;

	const uint32_t stamp=BcsLifetime::nonceFor(fActive.sequence);
	const uint32_t begin[]={
		0x10400002,uint32_t(fInput.evidence),0,stamp,
		0x10400002,uint32_t(fInput.evidence+4),0,~stamp,
		0,0x11000001,0x22204,0x606
	};
	const uint32_t end[]={
		0x13004002,uint32_t(fInput.hwsp+0x100)|4,0,fActive.sequence,
		0,0x04000001,0x02800000,0x0e40c003,0,
		uint32_t(fInput.hwsp+kBcsPreemptOffset),0,0,0x02800000,0
	};
	static_assert(sizeof(begin)+sizeof(end)==(kRingWords-kPairExtraWords)*4);
	size_t pos=0;
	for (auto w:begin) ring[pos++]=w;
	for (unsigned i=0;i<packets.count;++i) {
		for (auto w:packets.data[i]) ring[pos++]=w;
		ring[pos++]=0x13000002;
		for (unsigned j=0;j<3;++j) ring[pos++]=0;
	}
	for (auto w:end) ring[pos++]=w;
	tails={uint32_t((pos-2)*4),uint32_t(pos*4)};
	key={epoch,fActive};
	return true;
}

bool FrameRing::matches(FrameKey key) const
{
	const auto& t=key.ticket;
	return fEpoch && fEpoch==key.epoch && t.generation==fActive.generation
		&& t.sequence==fActive.sequence && t.tag==fActive.tag && t.series==fActive.series;
}
bool FrameRing::cancel(FrameKey key)
{
	return matches(key) && fLifetime.cancelBeforePublish(key.ticket);
}
bool FrameRing::publish(FrameKey key)
{
	// An owner must transition before issuing LOAD. This call alone
	// never sends anything and is not evidence that a command ran.
	return matches(key) && fLifetime.publish(key.ticket);
}
bool FrameRing::observe(const FrameObservation& p)
{
	if (!matches(p.key) || p.sequence!=fActive.sequence
		|| p.nonce!=BcsLifetime::nonceFor(p.sequence) || p.inverse!=~p.nonce
		|| !fLifetime.retire(p.key.ticket,p.switchedAway,p.idle,p.visible,p.clean))
		return false;
	fCompleted=fActive.sequence;
	return true;
}
bool FrameRing::uncertain(FrameKey key)
{
	return matches(key) && fLifetime.timeout(key.ticket);
}
bool FrameRing::renew(uint64_t epoch,void* cookie,bool (*proveDrained)(void*,uint64_t))
{
	return epoch && fEpoch==epoch && fLifetime.renewTags(cookie,proveDrained);
}
}
