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

template<class Owner>
class DirectDisplay {
public:
	DirectDisplay(n150_gl::VideoSession& video,n150_gl::Exchange& desktop,Owner& host):
		session(video),desk(desktop),owner(host) {}
	template<class Source>
	bool present(Source& source,int64_t stamp,int64_t delay)
	{
		const auto tag=source.token();
		if (delay<0 || delay>maxLead || stamp<0 || tag.ptsUs!=uint64_t(stamp)
			|| session.state()!=n150_gl::VideoState::Ready || !session.onProducer()) return false;
		// Relative to the player's clock sampled at delivery. Waiting here
		// may be late by the socket latency, but never draws before due.
		if (delay && !sleepUs(delay)) return false;
		Scene scene{};
		n150_gl::VideoSwap submitted{},receipt{};
		return owner.snapshot(scene,tag)
			&& owner.read()
			&& session.draw(desk,scene.desktop,scene.output,scene.angle,tag,stamp,
				scene.target,scene.visible,scene.count,scene.opacity)
			&& session.swap(tag,submitted)
			&& owner.receipt(submitted,receipt)
			&& session.acknowledge(receipt)
			&& owner.write()
			&& poll([&] { return source.release(submitted); })
			&& poll([&] { return desk.reclaim(scene.desktop); });
	}
	template<class Source>
	bool cancel(Source& source)
	{
		const auto tag=source.token();
		return session.onProducer() && session.state()==n150_gl::VideoState::Ready
			&& poll([&] { return source.cancel(tag); });
	}
	bool close()
	{
		// The importer must release its AVBufferRef before decoder shutdown.
		return session.state()==n150_gl::VideoState::Idle && session.onProducer()
			&& owner.close();
	}
private:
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
