// SPDX-License-Identifier: MIT
#pragma once
#include "N150VideoImport.h"
#include "N150DirectSlot.h"
#include <errno.h>
#include <time.h>

namespace n150_direct {
// The display owner snapshots desktop contents, window clipping and the
// output generation together. Its receipt must identify the corresponding
// scanout. A successful eglSwapBuffers does not constitute that receipt.
struct Scene {
	n150_gl::Ticket desktop{};
	uint64_t output=0;
	int angle=0;
	n150_gl::Box target{},visible[16]{};
	unsigned count=0,opacity=255;
};

template<class Owner,bool Window=false>
class DirectDisplay {
public:
	DirectDisplay(n150_gl::VideoSession& video,n150_gl::Exchange& desktop,Owner& host):
		session(video),desk(desktop),owner(host) {}
	template<class Source>
	bool present(Source& source,int64_t stamp,int64_t delay)
	{
		if (delay<0 || delay>maxLead || stamp<0 || !session.onProducer()) return false;
		// The physical owner draws only when due. A window can prepare
		// its private back bitmap while waiting, but cannot publish early.
		int64_t due=0;
		if constexpr (Window) {
			if (delay) {
				if (!monotonicUs(due)) return false;
				due+=delay;
			}
			// Charge VA readback and upload to the time remaining before
			// publication. Never sleep the original delay after preparing.
			if (!source.prepare(stamp)) return false;
		}
		const auto tag=source.token();
		if (tag.ptsUs!=uint64_t(stamp) || session.state()!=n150_gl::VideoState::Ready)
			return false;
		if (!Window && delay && !sleepUs(delay)) return false;
		Scene scene{};
		n150_gl::VideoSwap submitted{},receipt{};
		if (!owner.snapshot(scene,tag) || !owner.read()
			|| !session.draw(desk,scene.desktop,scene.output,scene.angle,tag,stamp,
				scene.target,scene.visible,scene.count,scene.opacity)) return false;
		if constexpr (Window) {
			// The complete bitmap is private. Switch back to the producer
			// before sleeping and keep its lease through publication.
			if (!owner.copy(tag,submitted) || !owner.write()) return false;
			if ((due && !waitUntil(due)) || !owner.publish(tag)) return false;
		} else if (!session.swap(tag,submitted) || !owner.receipt(submitted,receipt)
			|| !session.acknowledge(receipt) || !owner.write()) return false;
		return poll([&] { return source.release(submitted); })
			&& poll([&] { return desk.reclaim(scene.desktop); });
	}
	template<class Source>
	bool cancel(Source& source)
	{
		if constexpr (Window) {
			return session.onProducer() && session.state()==n150_gl::VideoState::Idle
				&& source.discard();
		} else {
			const auto tag=source.token();
			return session.onProducer() && session.state()==n150_gl::VideoState::Ready
				&& poll([&] { return source.cancel(tag); });
		}
	}
	bool close()
	{
		// The importer must release its AVBufferRef before decoder shutdown.
		return session.state()==n150_gl::VideoState::Idle && session.onProducer()
			&& owner.close();
	}
private:
	static bool monotonicUs(int64_t& now)
	{
		timespec ts{};
		if (clock_gettime(CLOCK_MONOTONIC,&ts) || ts.tv_sec<0
			|| uint64_t(ts.tv_sec)>(INT64_MAX-maxLead-1000000)/1000000) return false;
		now=int64_t(ts.tv_sec)*1000000+ts.tv_nsec/1000;
		return true;
	}
	// After a signal, include the handler's time in the original deadline.
	static bool waitUntil(int64_t due)
	{
		for (;;) {
			int64_t now;
			if (!monotonicUs(now)) return false;
			if (now>=due) return true;
			timespec t{0,long((due-now)*1000)};
			if (nanosleep(&t,nullptr)<0 && errno!=EINTR) return false;
		}
	}
	static bool sleepUs(int64_t us)
	{
		timespec t{0,long(us*1000)};
		while (nanosleep(&t,&t)<0) if (errno!=EINTR) return false;
		return true;
	}
	template<class Check>
	bool poll(Check ready)
	{
		for (unsigned i=0;i<2000;++i) {
			if (ready()) return true;
			if (session.state()==n150_gl::VideoState::Lost || desk.state()==n150_gl::State::Lost
				|| !sleepUs(250)) break;
		}
		return false;
	}
	n150_gl::VideoSession& session;
	n150_gl::Exchange& desk;
	Owner& owner;
};
}
