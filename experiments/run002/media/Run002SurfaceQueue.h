// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_SURFACE_QUEUE_H
#define RENKU_RUN002_SURFACE_QUEUE_H

#include "gmmlib/LinearSurface.h"
#include "Run002PresentWindow.h"
#include "Run002YuvDisplay.h"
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

template<size_t Count> class CpuPlayback;

// One serialized stream. The owner keeps distinct mappings alive until close()
// or reconfiguration. Submit in presentation order (after decoder reordering). A seek drops
// queued output but never revokes a writer or reader's outstanding storage.
template<size_t Count>
class SurfaceQueue {
	static_assert(Count>0,"empty video pool");
	friend class CpuPlayback<Count>;
public:
	struct Ticket { const SurfaceQueue* owner=nullptr; uint64_t serial=0; };
	// The lifetime owner, never the submitter's label, supplies the observed
	// status of this exact output. CPU visibility includes producer sync.
	enum class Status { Pending, CpuVisible, FailedAndRetired };
	struct Producer {
		void* cookie=nullptr;
		Status (*observe)(void*,Ticket,const LinearStorage&)=nullptr;
	};
private:
	enum class State { Free, Writing, Discard, Ready, Displayed, Retained };
	struct Slot {
		LinearStorage storage{};
		State state=State::Free;
		bool observing=false;
		uint64_t serial=0;
		int64_t pts=0;
		Producer producer{};
	};
public:
	struct Frame {
		Ticket ticket;
		const uint8_t* base;
		LinearSurface layout;
		int64_t pts;
	};
	enum class Completion { Ready, Invalid, Discarded, Mismatch, Pending, Failed };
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
			s.producer={};
			s.serial=++fSerial;
			s.pts=fLastPts=pts;
			output=s.storage;
			ticket={this,s.serial};
			return true;
		}
		return false;
	}

	// Bind before the producer can start. Keep its cookie alive through
	// completion and serialize callbacks with every operation on this queue.
	bool beginFenced(int64_t pts,Producer producer,Ticket& ticket,LinearStorage& output)
	{
		if (!producer.observe || !begin(pts,ticket,output)) return false;
		find(ticket)->producer=producer;
		return true;
	}

	// A fenced slot cannot use the synchronous completion/cancellation path.
	// An expired wait, unknown owner, or a seek never certifies retirement.
	Completion completeFenced(Ticket ticket,const uint8_t* reference,size_t bytes)
	{
		auto* s=writer(ticket);
		if (!s || !s->producer.observe || s->observing) return Completion::Invalid;
		// A synchronous callback may re-enter the queue. A nested poll
		// must not retire this ticket ahead of the outer observation.
		struct Scope {
			bool& active;
			~Scope() { active=false; }
		} scope{s->observing};
		s->observing=true;
		const auto status=s->producer.observe(s->producer.cookie,ticket,s->storage);
		if (status!=Status::CpuVisible && status!=Status::FailedAndRetired)
			return Completion::Pending;
		s->producer={};
		if (status==Status::FailedAndRetired) {
			s->state=State::Free;
			return Completion::Failed;
		}
		return publish(*s,reference,bytes);
	}

	// Synchronous copies release the source before returning to the caller.
	Completion complete(Ticket ticket,const uint8_t* reference,size_t bytes)
	{
		auto* s=writer(ticket);
		return s && !s->producer.observe ? publish(*s,reference,bytes) : Completion::Invalid;
	}

	bool cancel(Ticket ticket)
	{
		auto* s=writer(ticket);
		if (!s || s->producer.observe) return false;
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

	// Resolve layout from the active read lease rather than a copied Frame.
	// The output may not alias any slot, including pending and future writers.
	bool copyBgra(Ticket ticket,SdrMatrix matrix,uint8_t* dst,size_t mapped,uint32_t pitch,
		VideoRotation rotation=VideoRotation::None)
	{
		auto* s=find(ticket);
		if (!s || s->state!=State::Displayed || !validTarget(dst,mapped,pitch,rotation)
			|| (matrix!=SdrMatrix::Limited601 && matrix!=SdrMatrix::Limited709))
			return false;
		const auto& source=s->storage;
		using R=VideoRotation;
		switch (rotation) {
			case R::None: detail::writeBgra<R::None>(source.base,source.layout,matrix,dst,pitch); break;
			case R::Right: detail::writeBgra<R::Right>(source.base,source.layout,matrix,dst,pitch); break;
			case R::Half: detail::writeBgra<R::Half>(source.base,source.layout,matrix,dst,pitch); break;
			case R::Left: detail::writeBgra<R::Left>(source.base,source.layout,matrix,dst,pitch); break;
			default: return false;
		}
		return true;
	}

	bool release(Ticket ticket)
	{
		auto* s=find(ticket);
		if (!s || (s->state!=State::Displayed && s->state!=State::Retained)) return false;
		s->state=State::Free;
		return true;
	}

	void pause(bool paused) { fPaused=paused; }

	void seek()
	{
		for (auto& s:fSlots) {
			if (s.state==State::Writing) s.state=State::Discard;
			else if (s.state==State::Ready) s.state=State::Free;
			else if (s.state==State::Displayed) s.state=State::Retained;
		}
		fLastPts=-1;
	}

private:
	bool outsidePool(const uint8_t* data,size_t mapped) const
	{
		if (!fConfigured || !validMapping(data,mapped)) return false;
		const auto base=reinterpret_cast<uintptr_t>(data);
		for (const auto& other:fSlots) {
			const auto a=reinterpret_cast<uintptr_t>(other.storage.base);
			if (base<a+other.storage.mapped && a<base+mapped) return false;
		}
		return true;
	}

	bool validTarget(uint8_t* dst,size_t mapped,uint32_t pitch,VideoRotation rotation) const
	{
		if (!outsidePool(dst,mapped)) return false;
		const auto& x=fSlots[0].storage.layout;
		const bool quarter=rotation==VideoRotation::Right || rotation==VideoRotation::Left;
		if (!quarter && rotation!=VideoRotation::None && rotation!=VideoRotation::Half)
			return false;
		const unsigned row=(quarter ? x.height : x.width)*4;
		const unsigned rows=quarter ? x.width : x.height;
		return pitch>=row && uint64_t(rows-1)*pitch+row<=mapped;
	}

	Completion publish(Slot& s,const uint8_t* reference,size_t bytes)
	{
		if (s.state==State::Discard) {
			s.state=State::Free;
			return Completion::Discarded;
		}
		// Even an unrelated writer may still be updating its slot.
		if (!outsidePool(reference,bytes) || !matchesPlanar420(s.storage,reference,bytes)) {
			s.state=State::Free;
			return Completion::Mismatch;
		}
		s.state=State::Ready;
		return Completion::Ready;
	}
	Slot* writer(Ticket ticket)
	{
		auto* s=find(ticket);
		return s && (s->state==State::Writing || s->state==State::Discard) ? s : nullptr;
	}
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
