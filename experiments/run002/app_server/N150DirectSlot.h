// SPDX-License-Identifier: MIT
#pragma once
#include <stdint.h>

// The plugin and the VideoProducer are separate images. Match only a
// synchronous ReadFrames into this exact producer or track fit buffer,
// on this thread. No C++ object crosses the image boundary.
namespace n150_direct {
using Claim=int (*)(void*,int64_t*);
constexpr int64_t maxLead=100000;
// App-local status_t in the developer-defined error range. The private
// FFmpeg plugin and MediaPlayer share this marker; ordinary CPU/media
// errors and B_LAST_BUFFER_ERROR keep their original meaning.
constexpr int32_t streamFailure=-0x18415602;
enum Action { Reject,Deliver,Skip };

// The child publishes synchronously. As soon as one picture has been
// presented, use the next interval for decoding and preparing its successor.
// Keep the original deadline and late-frame test on the media clock.
inline int64_t prepareAt(int64_t scheduled,int64_t due,int64_t next)
{
	if (scheduled<0 || due<0 || next<=due) return scheduled;
	const int64_t interval=next-due;
	const int64_t lead=interval<maxLead/2 ? interval:maxLead/2;
	return due>=lead && scheduled>due-lead ? due-lead:scheduled;
}

class Scope;
extern thread_local Scope* current;
class Scope {
public:
	Scope(void* storage,void* source,int64_t when,int64_t (*clock)(void*),
		unsigned gap=0):
		previous(current),buffer(storage),cookie(source),due(when),now(clock),dropped(gap)
	{
		current=this;
	}
	Scope(const Scope&)=delete;
	Scope& operator=(const Scope&)=delete;
	~Scope() { current=previous; }
	bool claimed() const { return used; }
	bool presented() const { return delivered; }
	bool catchUp(const void* storage,int64_t next,int64_t wanted) const
	{
		// Only the producer can supply a bounded count of late frames.
		// A seek, a changed source position or normal CPU playback uses zero.
		return storage && storage==buffer && !used && !reading && !skipping
			&& dropped && dropped<=15 && next>=0 && wanted>next && wanted-next==dropped;
	}
	int claim(void* target,int64_t* delay)
	{
		if (!reading || target!=reading || claimedRead || !delay || !cookie || !now)
			return Reject;
		claimedRead=used=true;
		if (delivered) return Reject;
		if (skipping) return Skip;
		const int64_t time=now(cookie);
		if (due<0 || time<0 || due-time>maxLead) return Reject;
		*delay=due>time ? due-time:0;
		delivered=true;
		return Deliver;
	}
private:
	friend class Preroll;
	friend class TrackRead;
	Scope* previous;
	void* buffer;
	void* cookie;
	int64_t due;
	int64_t (*now)(void*);
	unsigned dropped;
	void* reading=nullptr;
	bool used=false,delivered=false,skipping=false,claimedRead=false;
};

// ProxyVideoSupplier can decode several discarded frames during a seek.
// Keep the decoder's DPB advancing but never draw these frames.
class Preroll {
public:
	Preroll():scope(current),old(scope && scope->skipping) {
		if (scope) scope->skipping=true;
	}
	Preroll(const Preroll&)=delete;
	Preroll& operator=(const Preroll&)=delete;
	~Preroll() { if (scope) scope->skipping=old; }
private:
	Scope* scope;
	bool old;
};
class TrackRead {
public:
	TrackRead(void* buffer,void* target):scope(current) {
		if (!scope || scope->reading || !buffer || buffer!=scope->buffer || !target) {
			scope=nullptr;
			return;
		}
		scope->reading=target;
		scope->claimedRead=false;
	}
	TrackRead(const TrackRead&)=delete;
	TrackRead& operator=(const TrackRead&)=delete;
	~TrackRead() { if (scope) scope->reading=nullptr; }
	bool claimed() const { return scope && scope->claimedRead; }
private:
	Scope* scope;
};
}
#ifdef N150_DIRECT_PRODUCER
namespace n150_direct {
thread_local Scope* current=nullptr;
}
extern "C" __attribute__((visibility("default")))
int n150_player_claim_v2(void* target,int64_t* delay)
{
	auto* s=n150_direct::current;
	return s ? s->claim(target,delay) : 0;
}
#endif
