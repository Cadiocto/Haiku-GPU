// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_SURFACE_QUEUE_H
#define RENKU_RUN002_SURFACE_QUEUE_H

#include "gmmlib/LinearSurface.h"
#include "Run002PresentWindow.h"
#include <stddef.h>

namespace n150_media {

// The actual mapped length must come from the allocation owner. LinearSurface
// alone is only layout metadata and cannot establish the size of a CPU map.
struct LinearStorage {
	uint8_t* base;
	size_t mapped;
	LinearSurface layout;
};

inline bool validMapping(const void* base,size_t bytes)
{
	return base && bytes && bytes<=PTRDIFF_MAX
		&& bytes<=UINTPTR_MAX-reinterpret_cast<uintptr_t>(base);
}

inline bool validStorage(const LinearStorage& s)
{
	return validMapping(s.base,s.mapped) && s.layout.bytes<=s.mapped
		&& validLinearSurface(s.layout);
}

// Reference format is tightly packed planar Y, U, V, with 8-bit components
// for NV12 or low-aligned 10-bit LE components for P010. Compare all visible
// samples including the last rounded chroma pair. Ignore pitch and P010 pad bits.
inline bool matchesPlanar420(const LinearStorage& s,const uint8_t* ref,size_t bytes)
{
	if (!validStorage(s) || !validMapping(ref,bytes)) return false;
	const auto& x=s.layout;
	const size_t component=x.p010 ? 2 : 1;
	const size_t cw=(x.width+1)/2, ch=(x.height+1)/2;
	const size_t luma=size_t(x.width)*x.height;
	if (bytes!=(luma+2*cw*ch)*component) return false;
	const auto src=reinterpret_cast<uintptr_t>(ref);
	const auto dst=reinterpret_cast<uintptr_t>(s.base);
	if (src<dst+s.mapped && dst<src+bytes) return false;

	const auto match=[&](const uint8_t* sample,size_t index) {
		const auto* expected=ref+index*component;
		if (!x.p010) return *sample==*expected;
		return ((sample[0] | sample[1]<<8)>>6)==(expected[0] | expected[1]<<8);
	};
	for (size_t y=0;y<x.height;++y) {
		const uint8_t* row=s.base+x.yOffset+y*x.yPitch;
		for (size_t col=0;col<x.width;++col)
			if (!match(row+col*component,y*x.width+col)) return false;
	}
	for (size_t y=0;y<ch;++y) {
		const uint8_t* row=s.base+x.uvOffset+y*x.uvPitch;
		for (size_t col=0;col<cw;++col) {
			const auto i=luma+y*cw+col;
			const auto* pair=row+2*col*component;
			if (!match(pair,i) || !match(pair+component,i+cw*ch)) return false;
		}
	}
	return true;
}

// One serialized stream. The owner keeps distinct mappings alive until close()
// or reconfiguration. Submit in presentation order (after decoder reordering). A seek drops
// queued output but never revokes a writer or reader's outstanding storage.
template<size_t Count>
class SurfaceQueue {
	static_assert(Count>0,"empty video pool");
	enum class State { Free, Writing, Discard, Ready, Displayed };
	struct Slot {
		LinearStorage storage{};
		State state=State::Free;
		uint64_t serial=0;
		int64_t pts=0;
	};
public:
	struct Ticket { const SurfaceQueue* owner=nullptr; uint64_t serial=0; };
	struct Frame {
		Ticket ticket;
		const uint8_t* base;
		LinearSurface layout;
		int64_t pts;
	};
	enum class Completion { Ready, Invalid, Discarded, Mismatch };
	enum class Event { Empty, Pending, Paused, Wait, Early, Late, Invalid, Display };

	SurfaceQueue()=default;
	SurfaceQueue(const SurfaceQueue&)=delete;
	SurfaceQueue& operator=(const SurfaceQueue&)=delete;

	bool idle() const
	{
		for (const auto& s:fSlots)
			if (s.state!=State::Free) return false;
		return true;
	}

	bool configure(const LinearStorage (&pool)[Count])
	{
		if (!idle()) return false;
		for (size_t i=0;i<Count;++i) {
			const auto& x=pool[i];
			if (!validStorage(x) || x.layout.width!=pool[0].layout.width
				|| x.layout.height!=pool[0].layout.height
				|| x.layout.p010!=pool[0].layout.p010) return false;
			const auto a=reinterpret_cast<uintptr_t>(x.base);
			for (size_t j=0;j<i;++j) {
				const auto b=reinterpret_cast<uintptr_t>(pool[j].base);
				if (a<b+pool[j].mapped && b<a+x.mapped) return false;
			}
		}
		for (size_t i=0;i<Count;++i) fSlots[i].storage=pool[i];
		fLastPts=-1;
		fConfigured=true;
		return true;
	}

	// Prevent stale mappings and tickets surviving a stream close/reopen.
	bool close()
	{
		if (!idle()) return false;
		for (auto& s:fSlots) s={};
		fConfigured=fPaused=false;
		return true;
	}

	bool begin(int64_t pts,Ticket& ticket,LinearStorage& output)
	{
		if (!fConfigured || pts<0 || pts<fLastPts || fSerial==UINT64_MAX)
			return false;
		for (auto& s:fSlots) {
			if (s.state!=State::Free) continue;
			s.state=State::Writing;
			s.serial=++fSerial;
			s.pts=fLastPts=pts;
			output=s.storage;
			ticket={this,s.serial};
			return true;
		}
		return false;
	}

	// Both calls require the producer to have stopped writing and synchronized
	// CPU visibility. A timeout alone does not permit either call.
	Completion complete(Ticket ticket,const uint8_t* reference,size_t bytes)
	{
		auto* s=find(ticket);
		if (!s) return Completion::Invalid;
		if (s->state==State::Discard) {
			s->state=State::Free;
			return Completion::Discarded;
		}
		if (s->state!=State::Writing) return Completion::Invalid;
		if (!matchesPlanar420(s->storage,reference,bytes)) {
			s->state=State::Free;
			return Completion::Mismatch;
		}
		s->state=State::Ready;
		return Completion::Ready;
	}

	bool cancel(Ticket ticket)
	{
		auto* s=find(ticket);
		if (!s || (s->state!=State::Writing && s->state!=State::Discard)) return false;
		s->state=State::Free;
		return true;
	}

	// Only Display returns a frame. The consumer must release each displayed
	// ticket after the target is finished reading it, including across seeks.
	Event poll(int64_t now,int64_t maxLate,bool offline,int64_t& wait,Frame& frame)
	{
		wait=0;
		frame={};
		if (fPaused) return Event::Paused;
		Slot* first=nullptr;
		for (auto& s:fSlots) {
			if (s.state!=State::Writing && s.state!=State::Ready) continue;
			if (!first || s.serial<first->serial) first=&s;
		}
		if (!first) return Event::Empty;
		if (first->state==State::Writing) return Event::Pending;
		switch (Run002PresentWindow(first->pts,now,maxLate,offline,wait)) {
			case Run002PresentDecision::Early: return Event::Early;
			case Run002PresentDecision::Wait: return Event::Wait;
			case Run002PresentDecision::Invalid: return Event::Invalid;
			case Run002PresentDecision::Late:
				first->state=State::Free;
				return Event::Late;
			case Run002PresentDecision::OnTime: break;
		}
		first->state=State::Displayed;
		frame={{this,first->serial},first->storage.base,first->storage.layout,first->pts};
		return Event::Display;
	}

	bool release(Ticket ticket)
	{
		auto* s=find(ticket);
		if (!s || s->state!=State::Displayed) return false;
		s->state=State::Free;
		return true;
	}

	void pause(bool paused) { fPaused=paused; }

	void seek()
	{
		for (auto& s:fSlots) {
			if (s.state==State::Writing) s.state=State::Discard;
			else if (s.state==State::Ready) s.state=State::Free;
		}
		fLastPts=-1;
	}

private:
	Slot* find(Ticket ticket)
	{
		if (ticket.owner!=this || !ticket.serial) return nullptr;
		for (auto& s:fSlots)
			if (s.serial==ticket.serial) return &s;
		return nullptr;
	}

	Slot fSlots[Count]{};
	uint64_t fSerial=0;
	int64_t fLastPts=-1;
	bool fConfigured=false,fPaused=false;
};

}
#endif
