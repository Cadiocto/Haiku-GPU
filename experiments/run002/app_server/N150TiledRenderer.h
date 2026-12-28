// SPDX-License-Identifier: MIT
#ifndef RENKU_N150_TILED_RENDERER_H
#define RENKU_N150_TILED_RENDERER_H

#include <atomic>
#include <stddef.h>
#include <stdint.h>

namespace n150_render {

// Borrowed, CPU-accessible linear XRGB8888. Serialize access for the entire
// operation. Rectangles are half-open and coordinates are signed.
struct Surface {
	uint8_t* pixels;
	size_t bytes;
	uint32_t width,height,pitch;
	bool valid() const;
};
struct Rect {
	int32_t x,y;
	uint32_t width,height;
};

enum class Present { Invalid, Empty, Deferred, Published };
class ScreenDamage {
public:
	ScreenDamage();
	~ScreenDamage();
	ScreenDamage(const ScreenDamage&)=delete;
	ScreenDamage& operator=(const ScreenDamage&)=delete;
	bool ready() const { return fData!=nullptr; }
	bool add(Rect rect);
	// Caller supplies the measured interval and a monotonic time sample.
	// Published means CPU stores completed, never a hardware vblank receipt.
	// Mark the whole panel before replacing a buffer or changing rotation.
	// The owner must also do so on address reuse after unmap/remap.
	Present present(Surface logical,Surface front,unsigned rotation,
		int64_t nowUs,int64_t intervalUs,const Rect* cursor=nullptr);
	uint64_t publishedPixels() const { return fPublished; }
private:
	friend class DesktopQueue;
	void flush(Surface logical,Surface front,unsigned rotation);
	struct Data;
	Data* fData;
	int64_t fLast=-1,fDue=0;
	uint64_t fPublished=0;
};

struct Counts {
	uint64_t verifiedTiles=0,verifiedPixels=0;
	uint64_t cpuTiles=0,cpuPixels=0,backendFailures=0;
};

// Attempted controls and transfer payloads. Storage belongs to one open file,
// never to the address or generation of a borrowed bitmap.
struct Traffic {
	uint64_t controls=0,blits=0,upload=0,download=0,reused=0;
	uint64_t packets=0,groupedOps=0,replicatedTiles=0,replicatedPixels=0;
	uint64_t cachedScrollPixels=0,discardedScrolls=0;
	uint64_t preparedScrolls=0,cpuScrollPixels=0;
};

// One serialized client owns a pair of private render-v1 surfaces. Rendering
// may continue on the CPU if open fails. A failed operation disables further
// device requests for this object. Close is terminal and discharges both slots.
class TiledRenderer {
public:
	enum class Upload { Full, Reuse, Packed };
	static constexpr unsigned maxSyncTiles=16;
	struct Op {
		bool copy;
		int32_t x,y;
		Rect from;
		uint32_t color;
	};
	TiledRenderer()=default;
	explicit TiledRenderer(Upload policy):fUpload(policy) {}
	~TiledRenderer();
	TiledRenderer(const TiledRenderer&)=delete;
	TiledRenderer& operator=(const TiledRenderer&)=delete;
	bool open();
	bool openReady() { return openDevice(true); }
	bool close();
	bool active() const;
	const Counts& counts() const { return fCounts; }
	const Traffic& traffic() const { return fTraffic; }

	// Exclusive access for the entire synchronous list. The operation
	// array is immutable and disjoint from the destination. On failure
	// discard the frame; never replay a potentially completed prefix.
	bool batch(Surface bitmap,const Op* list,size_t length);
	bool fill(Surface destination,Rect rect,uint32_t color,ScreenDamage* damage=nullptr);
	bool copy(Surface destination,int32_t dx,int32_t dy,Surface source,Rect rect,
		ScreenDamage* damage=nullptr);
	// Constant layer opacity. Intermediate values use the CPU compositor.
	bool composite(Surface destination,int32_t dx,int32_t dy,Surface source,Rect rect,
		uint8_t opacity,ScreenDamage* damage=nullptr);
private:
	friend class DesktopQueue;
	struct Device;
	bool openDevice(bool readyOnly);
	void dropDevice();
	bool copyPacked(uint32_t* pixels,uint32_t count);
	bool draw(Surface destination,int32_t dx,int32_t dy,const Surface* source,Rect rect,
		uint32_t color,uint8_t opacity,ScreenDamage* damage,bool cpuOnly=false);
	Device* fDevice=nullptr;
	bool fAttempted=false,fClosed=false,fClean=true;
	Counts fCounts{};
	Traffic fTraffic{};
	Upload fUpload=Upload::Reuse;
};

// One drawing thread and one display thread, one borrowed logical surface in
// flight. The producer owns every call except present(). Keep the mapping
// alive until reclaim() or cancel() succeeds. Stop both threads before
// destruction. A new generation is mandatory after remap or rotation.
class DesktopQueue {
public:
	DesktopQueue()=default;
	~DesktopQueue();
	explicit DesktopQueue(TiledRenderer::Upload policy):fRenderer(policy) {}
	struct Ticket { const DesktopQueue* owner=nullptr; uint64_t serial=0; };
	// End of a synchronous call. Counts separate fully verified private
	// tiles from CPU work, including any fallback after a backend fault.
	struct CommandReceipt {
		Ticket ticket{};
		uint64_t generation=0,ordinal=0;
		Counts work{};
	};
	struct Receipt {
		Present result;
		uint64_t pixels;
		Ticket ticket{};
		uint64_t generation=0,commands=0;
	};

	// Alternative synchronous mode for the display owner. The CPU producer
	// has already drawn the region, excluding any software cursor. Only
	// Fallback permits the caller to read it via the stock copy routine.
	struct Completion { uint64_t generation; bool cpuComplete; };
	enum class Transfer { Held, Fallback, Published };
	// Check a direct software cursor read under the same display lock.
	bool canReadCompleted(Surface logical,Surface front,unsigned rotation,
		uint64_t generation,Completion completion) const;
	// A producer that knows the next scroll can freeze its source under
	// the draw lock. The worker only touches private memory and executes
	// at most one LOAD per advance. Join the worker before destruction.
	struct ScrollTicket { const DesktopQueue* owner=nullptr; uint64_t serial=0; };
	enum class Progress { Rejected, More, Ready, Failed };
	// A drawing call must not stream an entire image through 8 KiB slots.
	// Use tryBlt directly for larger moves. Exhaustive is diagnostic only.
	enum class ScrollMode { Bounded, Exhaustive };
	static constexpr uint32_t scrollCapacity=64*32;
	bool prepareScroll(Surface logical,Surface front,unsigned rotation,uint64_t generation,
		Rect source,int32_t dx,int32_t dy,int64_t nowUs,ScrollTicket& ticket,
		ScrollMode mode=ScrollMode::Bounded);
	Progress advanceScroll(ScrollTicket ticket);
	// A running step retains ownership. Cancel between steps or after
	// completion. Neither cancellation nor failure writes a caller pixel.
	bool cancelScroll(ScrollTicket ticket);
	// Synchronous desktop producer under the same lock as presentCompleted.
	// A non-null color fills the rectangle. Copy takes a destination origin.
	// False guarantees no destination write, so stock drawing can run once.
	bool tryBlt(Surface logical,Surface front,unsigned rotation,uint64_t generation,
		Rect source,int32_t dx,int32_t dy,const uint32_t* color,int64_t nowUs,
		const ScrollTicket* prepared=nullptr);
	Transfer presentCompleted(Surface logical,Surface front,unsigned rotation,
		uint64_t generation,Completion completion,const Rect* damage,size_t count,
		Receipt& receipt);

	// Optional, explicit render-v1 opt-in before the first frame.
	bool open();
	// Producer-side snapshots stay stable during worker execution.
	bool active() const;
	Counts counts() const;
	Traffic traffic() const;
	bool begin(Surface logical,uint64_t generation,Ticket& ticket);
	bool fill(Ticket ticket,Rect rect,uint32_t color,CommandReceipt* done=nullptr);
	bool copy(Ticket ticket,int32_t dx,int32_t dy,Surface source,Rect rect,
		uint8_t opacity=255,CommandReceipt* done=nullptr);
	bool submit(Ticket ticket);
	bool cancel(Ticket ticket);
	bool reclaim(Ticket ticket,Receipt& receipt);
	bool close();

	// Only the display owner supplies the front mapping, for this call only.
	// Invalid and Deferred keep the same frame pending for retry or cancel.
	// A clipped cursor rectangle belongs to the display owner. Its old
	// pixels re-enter damage on movement or removal, even on an idle frame.
	Present present(Surface front,uint64_t generation,unsigned rotation,
		int64_t nowUs,int64_t intervalUs,const Rect* cursor=nullptr);
private:
	enum class State { Idle, Drawing, Ready, Presenting, Done, Closed };
	enum class Step { Idle, Pending, Running, Ready, Failed };
	struct Scroll;
	Scroll* fScroll=nullptr;
	uint32_t* fPacked=nullptr;
	std::atomic<Step> fStep{Step::Idle};
	uint64_t fScrollSerial=0;
	bool acceptScroll(ScrollTicket ticket,Surface logical,Surface front,unsigned rotation,
		uint64_t generation,Rect source,int32_t dx,int32_t dy);
	bool current(Ticket ticket) const;
	void complete(Ticket ticket,const Counts& before,CommandReceipt* done);
	std::atomic<State> fState{State::Idle};
	TiledRenderer fRenderer;
	ScreenDamage fDamage;
	Surface fLogical{};
	Receipt fReceipt{};
	uint64_t fSerial=0,fGeneration=0,fCommands=0;
	uintptr_t fSource=0,fFront=0;
	uint32_t fPitch=0;
	unsigned fRotation=0;
	bool fExternal=false;
	int64_t fLastProbe=-1;
	unsigned fProbesLeft=4;
};

} // namespace n150_render
#endif
