// SPDX-License-Identifier: MIT
// A bounded timestamp ledger for closed-GOP, progressive AVC. One picture
// per access unit, unique PTS and strictly ordered known DTS. The decoder owns the
// actual DPB. This ledger never guesses a frame's identity from FIFO order.
#pragma once
#include <stdint.h>

namespace n150_media {
class AvcPresentation {
public:
	enum class Output { Invalid, Preroll, Ready };
	struct Picture {
		int64_t dueUs;
		uint64_t packet;
		uint32_t surface=0; // zero for the CPU-only timestamp ledger
	};

	// Start only after flushing the previous decoder or opening a new one.
	// An old ticket must not survive seek even if the PTS is reused.
	bool start(uint64_t epoch,unsigned dpb,unsigned reorder,int64_t cutUs,
		bool allowMissingInitialDts=false)
	{
		if (epoch<=generation || !dpb || dpb>16 || reorder>dpb || cutUs<0) return false;
		generation=epoch;
		cut=cutUs;
		allowPrefix=allowMissingInitialDts;
		lastDts=INT64_MIN;
		lastPts=-1;
		lastPacket=0;
		count=peak=0;
		maxReorder=reorder;
		capacity=dpb+1; // allow one current picture in addition to the DPB
		draining=false;
		return true;
	}

	// Record exactly once after a successful avcodec_send_packet. A packet
	// left pending by EAGAIN must not acquire a second ticket.
	bool accepted(uint64_t epoch,uint64_t serial,bool key,int64_t ptsUs,int64_t dtsUs,uint32_t surface=0)
	{
		if (!epoch || epoch!=generation || !serial || serial!=lastPacket+1 || draining
			|| count>=capacity || (!lastPacket && !key) || ptsUs<=lastPts)
			return false;
		// Opt in only for containers which omit the DTS of the initial
		// reorder window. Never invent DTS, nor accept a later hole.
		if (dtsUs==INT64_MIN) {
			if (!allowPrefix || lastDts!=INT64_MIN || serial>maxReorder) return false;
		} else if (dtsUs<=lastDts || ptsUs<dtsUs) return false;
		if (surface)
			for (unsigned i=0;i<count;++i) if (pending[i].surface==surface) return false;
		unsigned pos=0;
		while (pos<count && pending[pos].dueUs<ptsUs) ++pos;
		// Pictures already accepted with a later PTS are precisely the
		// preceding decode-order pictures that follow this one in output.
		if (count-pos>maxReorder || (pos<count && pending[pos].dueUs==ptsUs)) return false;
		for (unsigned i=count;i>pos;--i) pending[i]=pending[i-1];
		pending[pos]={ptsUs,serial,surface};
		if (++count>peak) peak=count;
		lastPacket=serial;
		lastDts=dtsUs;
		return true;
	}

	// Check the reordered FFmpeg frame before handing it to the player.
	// FFmpeg has already selected the next output, so never require all
	// future packets to be resident before reporting the current frame.
	Output decoded(uint64_t epoch,int64_t ptsUs,Picture& picture,
		uint64_t serial=0,uint32_t surface=0)
	{
		picture={};
		if (epoch!=generation || !count || pending[0].dueUs!=ptsUs
			|| pending[0].surface!=surface || ((surface || serial) && pending[0].packet!=serial))
			return Output::Invalid;
		picture=pending[0];
		for (unsigned i=1;i<count;++i) pending[i-1]=pending[i];
		--count;
		lastPts=ptsUs;
		return ptsUs<cut ? Output::Preroll:Output::Ready;
	}
	bool drain(uint64_t epoch)
	{
		if (epoch!=generation || !lastPacket || draining) return false;
		draining=true;
		return true;
	}
	// This is an application presentation obligation, independent of
	// whether the same picture still has decoder-reference users.
	bool holds(uint64_t epoch,uint64_t serial,uint32_t surface) const
	{
		if (!epoch || epoch!=generation || !serial || !surface) return false;
		for (unsigned i=0;i<count;++i)
			if (pending[i].packet==serial && pending[i].surface==surface) return true;
		return false;
	}
	bool complete(uint64_t epoch) const { return epoch==generation && draining && !count; }
	unsigned queued() const { return count; }
	unsigned highWater() const { return peak; }
private:
	uint64_t generation=0,lastPacket=0;
	int64_t cut=0,lastDts=INT64_MIN,lastPts=-1;
	unsigned capacity=0,count=0,peak=0,maxReorder=0;
	bool draining=false,allowPrefix=false;
	Picture pending[17]{};
};
}
