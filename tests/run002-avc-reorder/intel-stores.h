// SPDX-License-Identifier: MIT
#pragma once
// Harness for the unchanged Intel ordered frame-store allocator, extracted
// from the user's pinned media-driver checkout into the build directory.
// Only the fields and helpers this method accesses are provided here.
namespace intel_stores {
using MOS_STATUS=int;
constexpr MOS_STATUS MOS_STATUS_SUCCESS=0;
constexpr unsigned CODEC_AVC_MAX_NUM_REF_FRAME=16;
struct CodechalDecodeAvc {
	struct Record {
		uint8_t ucFrameId=0x7f,ucNumRef=0;
		struct { uint8_t FrameIdx; } RefList[16]{};
	} refs[64]{};
	Record* m_avcRefList[64]{};
	struct Store { bool inUse=false; } stores[16]{};
	Store* m_avcFrameStoreId=stores;
	MOS_STATUS SetFrameStoreIds(uint8_t frameIdx);

	void check(const VAPictureParameterBufferH264& p,unsigned count,
		const unsigned (&expected)[16])
	{
		const auto id=p.CurrPic.picture_id;
		assert(id && id<64 && count<=16);
		for (unsigned i=0;i<64;++i) m_avcRefList[i]=&refs[i];
		// CodechalDecodeAvc keeps a store if the same picture also
		// occurred in the preceding list, then fills the holes.
		for (auto& store:stores) store.inUse=false;
		auto& dst=refs[id];
		dst={};
		dst.ucNumRef=count;
		bool present[64]{};
		for (unsigned i=0;i<count;++i) {
			const auto ref=p.ReferenceFrames[i].picture_id;
			assert(ref && ref<64 && ref!=id && !present[ref]);
			dst.RefList[i].FrameIdx=ref;
			present[ref]=true;
			const auto slot=refs[ref].ucFrameId;
			if (slot!=0x7f) {
				assert(slot<16 && !stores[slot].inUse);
				stores[slot].inUse=true;
			}
		}
		for (unsigned i=0;i<64;++i) if (!present[i]) refs[i].ucFrameId=0x7f;
		assert(SetFrameStoreIds(id)==MOS_STATUS_SUCCESS);
		for (unsigned i=0;i<count;++i)
			assert(refs[dst.RefList[i].FrameIdx].ucFrameId==expected[i]);
	}
};
#define CODECHAL_DECODE_CHK_NULL_RETURN(ptr) assert((ptr)!=nullptr)
#define CODECHAL_PUBLIC_ASSERT(cond) assert(cond)
#include "set-stores.inc"
#undef CODECHAL_PUBLIC_ASSERT
#undef CODECHAL_DECODE_CHK_NULL_RETURN
}
