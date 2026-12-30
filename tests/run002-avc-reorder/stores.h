// SPDX-License-Identifier: MIT
#pragma once
#include "Run002AvcStores.h"
#include <cstddef>

// One mock record per retained object. No memory addresses or device.
// The FFmpeg fixture allocates consecutive VA IDs, starting with 1.
struct StoreTest {
	using Stores=n150_media::AvcStores;
	using Role=Stores::Role;
	using Pair=Stores::Pair;
	using Lease=Stores::Lease;
	using Picture=Stores::Picture;
	static constexpr unsigned dummy=128,imageBytes=3133440,motionBytes=524288;
	Stores pool;
	Lease leases[dummy+1]{};
	unsigned rejected=0,checked=0,reused=0,sharedSlot=0,spare=0;
	unsigned verified=0,descriptorRefused=0,retiredRefused=0;

	static Pair pair(VASurfaceID id)
	{
		assert(id && id<64);
		return {id,2*id,2*id+1};
	}
	void open(uint64_t epoch,unsigned allocated)
	{
		assert(allocated>=5 && allocated<64);
		Pair all[64]{};
		for (unsigned i=0;i<allocated;++i) all[i]=pair(i+1);
		leases[dummy]={epoch,0,dummy,0,0,motionBytes,Role::ZeroMotion};
		assert(!pool.start(0,w,h,all,allocated,dummy));
		assert(!pool.start(epoch,w,h,all,65,dummy));
		assert(!pool.start(epoch,w,h,all,allocated,all[0].motion));
		assert(!pool.start(epoch,w,1080,all,allocated,dummy));
		const auto last=allocated-1;
		for (auto bad:{Pair{all[0].surface,all[last].image,all[last].motion},
			Pair{last+1,all[last].motion,all[last].motion},Pair{last+1,all[0].motion,all[last].motion},
			Pair{last+1,all[last].image,all[0].image},Pair{last+1,all[0].image,all[last].motion},
			Pair{last+1,all[last].image,all[0].motion},Pair{last+1,0,all[last].motion}}) {
			all[last]=bad;
			assert(!pool.start(epoch,w,h,all,allocated,dummy));
		}
		all[last]=pair(last+1);
		assert(pool.start(epoch,w,h,all,allocated,dummy));
		assert(!pool.start(epoch,w,h,all,allocated,dummy));
	}

	void check(const Dpb& queue,uint64_t epoch,unsigned packet,unsigned allocated,
		const VAPictureParameterBufferH264& p,unsigned count,const unsigned (&stores)[16],
		unsigned futureStore)
	{
		if (packet==1) open(epoch,allocated);
		const auto id=p.CurrPic.picture_id;
		const auto dst=pair(id);
		const int32_t poc=p.CurrPic.TopFieldOrderCnt;
		if (leases[dst.image].serial) ++reused;
		leases[dst.image]={epoch,packet,dst.image,id,poc,imageBytes,Role::ReservedImage};
		leases[dst.motion]={epoch,packet,dst.motion,id,poc,motionBytes,Role::ReservedMotion};
		auto source=[&](uint64_t object,Lease& record) {
			assert(object && object<=dummy);
			record=leases[object];
			return true;
		};
		Picture result{};
		assert(pool.prepare(queue,epoch,packet,id,source,result));
		assert(result.target.surface==id && result.target.image==dst.image && result.target.motion==dst.motion);
		const auto& pred=result.prediction;
		assert(pred.sourceCount==count && pred.width==w && pred.height==h);
		unsigned first=16,mask=0;
		uint32_t expected[34]{};
		expected[32]=p.CurrPic.TopFieldOrderCnt;
		expected[33]=p.CurrPic.BottomFieldOrderCnt;
		for (unsigned i=0;i<count;++i) {
			const auto slot=stores[i];
			assert(slot<16 && slot==pred.stores[i] && !(mask&(1u<<slot)));
			mask|=1u<<slot;
			const auto& ref=p.ReferenceFrames[i];
			const auto input=pair(ref.picture_id);
			expected[2*slot]=ref.TopFieldOrderCnt;
			expected[2*slot+1]=ref.BottomFieldOrderCnt;
			assert(result.image[slot]==input.image && result.motion[slot]==input.motion);
			assert(pred.sources[i].serial==leases[input.motion].serial);
			if (slot<first) first=slot;
			sharedSlot+=slot==futureStore;
		}
		assert(pred.used==mask && !memcmp(pred.poc,expected,sizeof(expected)));
#ifdef N150_AVC_MFX_REFERENCE
		using Pipe=Mfx::MFX_PIPE_BUF_ADDR_STATE_CMD;
		using Direct=Mfx::MFX_AVC_DIRECTMODE_STATE_CMD;
		static_assert(offsetof(Pipe,Refpicbaseaddr)==19*4 && sizeof(Pipe::Refpicbaseaddr)==16*8);
		static_assert(offsetof(Direct,DirectMvBufferBaseAddress)==4);
		static_assert(offsetof(Direct,DirectMvBufferBaseAddressForWrite)==34*4);
		static_assert(offsetof(Direct,PocList)==37*4 && sizeof(Direct::PocList)==sizeof(expected));
		Direct direct;
		for (unsigned i=0;i<34;++i) direct.PocList[i]=expected[i];
		assert(!memcmp(pred.poc,direct.PocList,sizeof(expected)));
#endif
		for (unsigned i=0;i<16;++i) if (!(mask&(1u<<i))) {
			assert(result.image[i]==(first<16 ? result.image[first]:dst.image));
			assert(result.motion[i]==dummy);
			++spare;
		}
		// Corrupt the image, its matching vectors and the independent
		// dummy separately. Include unselected and soon-removed references.
		auto reject=[&](uint64_t object) {
			++checked;
			for (unsigned fault=0;fault<9;++fault) {
				auto altered=[&](uint64_t key,Lease& r) {
					if (!source(key,r)) return false;
					if (key!=object) return true;
					if (!fault) return false;
					if (fault==1) --r.epoch;
					if (fault==2) r.serial^=1;
					if (fault==3) r.object^=1;
					if (fault==4) r.surface^=1;
					if (fault==5) r.poc^=1;
					if (fault==6) --r.bytes;
					if (fault==7) r.role=Role::None;
					if (fault==8) r.role=r.role==Role::VisibleImage ? Role::ReservedImage:Role::VisibleImage;
					return true;
				};
				Picture invalid=result;
				assert(!pool.prepare(queue,epoch,packet,id,altered,invalid));
				assert(!invalid.target.image && !invalid.motion[0] && !invalid.prediction.used);
				++rejected;
			}
		};
		reject(dummy);
		reject(dst.image);
		reject(dst.motion);
		for (unsigned i=0;i<count;++i) {
			reject(result.image[stores[i]]);
			reject(result.motion[stores[i]]);
		}

		// The consumer must not trust the mutable builder result at mock
		// publication. Check each altered field against the retained
		// snapshot, including the empty IDR dummy and every unused slot.
		auto verify=[&](const Picture& candidate) {
			return pool.verify(queue,epoch,packet,id,source,candidate);
		};
		auto changed=[&](auto mutate) {
			Picture candidate=result;
			mutate(candidate);
			assert(!verify(candidate));
			++descriptorRefused;
		};
		changed([](Picture& v) { v.target.surface^=1; });
		changed([](Picture& v) { v.target.image^=1; });
		changed([](Picture& v) { v.target.motion^=1; });
		changed([](Picture& v) { v.prediction.width^=16; });
		changed([](Picture& v) { v.prediction.height^=16; });
		changed([](Picture& v) { v.prediction.sourceCount^=1; });
		changed([](Picture& v) { v.prediction.listCount^=1; });
		changed([](Picture& v) { v.prediction.recordCount^=1; });
		changed([](Picture& v) { v.prediction.used^=1; });
		changed([](Picture& v) { v.prediction.counts^=1; });
		changed([](Picture& v) { v.prediction.prediction^=1; });
		for (unsigned i=0;i<16;++i) {
			changed([&](Picture& v) { v.image[i]^=1; });
			changed([&](Picture& v) { v.motion[i]^=1; });
			changed([&](Picture& v) { v.prediction.stores[i]^=1; });
			changed([&](Picture& v) { v.prediction.sources[i].serial^=1; });
			changed([&](Picture& v) { v.prediction.sources[i].epoch^=1; });
			changed([&](Picture& v) { v.prediction.sources[i].poc^=1; });
			changed([&](Picture& v) { v.prediction.sources[i].surface^=1; });
			changed([&](Picture& v) { v.prediction.sources[i].visible=!v.prediction.sources[i].visible; });
			changed([&](Picture& v) { v.prediction.sources[i].vectors=!v.prediction.sources[i].vectors; });
		}
		for (unsigned i=0;i<34;++i) changed([&](Picture& v) { v.prediction.poc[i]^=1; });
		for (unsigned i=0;i<2;++i) for (unsigned j=0;j<10;++j)
			changed([&](Picture& v) { v.prediction.lists[i].words[j]^=1; });
		// A stale owner snapshot during revalidation must fail even when
		// the descriptor bytes are unchanged.
		auto stale=[&](uint64_t object,Lease& record) {
			if (!source(object,record)) return false;
			if (object==dummy) ++record.epoch;
			return true;
		};
		assert(!pool.verify(queue,epoch,packet,id,stale,result));
		++descriptorRefused;
		assert(verify(result));
		++verified;
	}

	void commit(const Dpb& queue,uint64_t epoch,unsigned packet,VASurfaceID id,bool reference)
	{
		const auto dst=pair(id);
		leases[dst.image].role=reference ? Role::VisibleImage:Role::None;
		leases[dst.motion].role=reference ? Role::VisibleMotion:Role::None;
		Picture closed{};
		auto unexpected=[](uint64_t,Lease&) { assert(false); return false; };
		assert(!pool.prepare(queue,epoch,packet,id,unexpected,closed));
		assert(!pool.verify(queue,epoch,packet,id,unexpected,closed));
		++retiredRefused;
	}
};
