// SPDX-License-Identifier: MIT
// Kernel-only alternative on the same NativeVcsQueue, status page and
// eviction gate. Only a file retained by the qualified VCS owner may post.
#pragma once
#include "NativeTileDesktop.h"
#include "Gen12TileJob.h"
#include "Gen12AvpTable.h"

namespace n150_tiles {
struct NativeTileAccess {
	void* cookie;
	bool (*retained)(void*,uint64_t owner,uint64_t context,uint64_t epoch);
};
class NativeTileQueue {
	using D=NativeTileDesktop;
	using L=n150_media::AvcLayout;
	using R=Gen12TileResources;
	using Job=Gen12TileJob;
	using Tag=n150_media::VideoTag;
	using Status=n150_media::VcsRetirement;
public:
	// Allocate both objects off-stack. Keep the queue alive until close()
	// succeeds even on partial publication or revoked authorization.
	explicit NativeTileQueue(D& desktop) : d(desktop) {}
	NativeTileQueue(const NativeTileQueue&)=delete;
	NativeTileQueue& operator=(const NativeTileQueue&)=delete;
	status_t start(n150_media::NativeVcsBacking& b,const n150_media::VcsParkLease& l)
	{
		if (d.backing || (d.job && d.job!=this) || d.closed) return B_BUSY;
		d.job=this;
		d.verifyJob=check;
		return d.start(b,l);
	}

	// Serialize after the private SUBMIT snapshot. The serial is allocated
	// by the display owner and is never a user-supplied sequence number.
	bool prepare(const DecodeTicket& t,uint64_t serial,bool disablePrefetch)
	{
		if (!serial || serial<=last || d.job!=this || d.jobActive || sealed
			|| (d.cdf && disablePrefetch) || !d.verify(t)) return false;
		const auto& p=*d.parser.plan();
		if (p.packed>sizeof(snapshot) || !d.plan.batchOffset
			|| (d.cdf && !projection.configure(p.state,t,past)))
			return false;
		memcpy(snapshot,d.parser.input(),p.packed);
		identity=t;
		number=serial;
		root=d.plan.root;
		wa=disablePrefetch;
		auto* stamp=d.pool.object[L::Stamp].cpu;
		memset(stamp,0,4096);
		// AVP writes a separate backward-adaptation image. Poison this
		// area before dispatch so an absent writer cannot promote zeros.
		if (d.cdf && d.plan.updateTile!=Av1Cdf::noUpdate) {
			auto* dst=entropy(true);
			memset(dst,0xff,sizeof(av));
			if (!D::sync(dst,R::round(sizeof(av)))) return false;
		}
		const auto n=Job::image(p,d.plan,projection,number,wa,batch(),R::batchBytes/4,false);
		if (!n || !D::sync(reinterpret_cast<uint8_t*>(batch()),R::batchBytes)
			|| !D::sync(stamp,4096) || !d.verify(t)) return false;
		bytes=n*4;
		sealed=proof(true);
		return sealed;
	}
	bool verify(const DecodeTicket& t,uint64_t serial)
	{
		return sealed && !d.jobActive && t.same(identity) && serial==number
			&& d.verify(t) && proof(true);
	}
	status_t submit(const DecodeTicket& t,uint64_t serial)
	{
		if (!verify(t,serial) || !admitted()) return B_NOT_ALLOWED;
		auto& q=d.link.queue;
		if (!q.readyForRoot || !q.readyForRoot(q.cookie,t.epoch,root,number)) return B_NOT_ALLOWED;
		d.jobActive=true;
		last=number;
		armed=true;
		const auto rc=q.enqueue(q.cookie,t.epoch,tag(),number,root,R::batchVa,bytes);
		armed=false;
		submitted=rc==B_OK;
		return rc;
	}

	// Completion consumes only the owner's matching HWSP, CSB, codec
	// status, PPGTT root, stamp and evicted lease. Never import an entropy
	// pointer, result or update tile from a caller.
	status_t poll(const DecodeTicket& t,uint64_t serial,uint64_t ns,bool& complete)
	{
		complete=false;
		if (!d.jobActive || !submitted || !identity.same(t) || serial!=number
			|| ns>250000000 || !admitted()) return B_NOT_ALLOWED;
		auto& q=d.link.queue;
		Status result{};
		const auto rc=q.poll(q.cookie,t.epoch,tag(),number,ns,result);
		if (rc!=B_OK || !result.complete) return rc;
		const bool valid=matches(result) && d.backing->stamped(t.epoch,serial);
		if (!park()) return B_BUSY;
		if (!valid || !admitted() || !d.verify(t) || !proof(false)
			|| !visiblePlanes() || !d.backing->stamped(t.epoch,serial) || !writeback()) {
			d.enabled=false;
			return B_BAD_DATA;
		}
		complete=true;
		return B_OK;
	}
	status_t close()
	{
		if (d.job!=this) return B_NOT_ALLOWED;
		if (d.jobActive && !park()) return B_BUSY;
		const auto rc=d.close();
		if (rc==B_OK) {
			memset(snapshot,0,sizeof(snapshot));
			memset(&av,0,sizeof(av));
			memset(&vp,0,sizeof(vp));
			sealed=false;
		}
		return rc;
	}
private:
	friend class NativeTileFile;
	friend class NativeTileSession;
	template<bool> friend class n150_media::NativeTileProbe;
	NativeTileAccess access{};
	// Acquire the decoded image and temporal MV before either becomes a
	// resident reference. The batch stamp alone is not a cache operation.
	bool visiblePlanes()
	{
		for (unsigned i=1;i<=2;++i) {
			const auto& span=d.plan.spans[i];
			if (!span.write || span.id!=(i==1 ? L::Output:L::Mv)
				|| !d.backing->hcpPinned(identity.epoch,span.id,span.offset,span.bytes)) return false;
			auto* cpu=d.pool.object[span.id].cpu+span.offset;
			if (!(i==1 ? D::syncPixels(cpu,span.bytes):D::sync(cpu,span.bytes))) return false;
		}
		return d.detached();
	}
#if defined(N150_TILE_OWNER_TEST) && !defined(__HAIKU__)
	friend struct TileOwnerFixture;
	bool modelOnly=false;
#endif
	bool admitted() const
	{
#if defined(N150_TILE_OWNER_TEST) && !defined(__HAIKU__)
		if (modelOnly) return d.approved();
#endif
		// NativeTileSession installs this immutable binding before start().
		// No observation of a command, context ID or completion grants access.
		const auto& b=d.binding;
		return access.cookie && access.retained && d.job==this && d.enabled
			&& d.reserved && !d.closed && !d.lost && d.control.epoch==b.epoch
			&& d.control.prediction && d.control.held(d.control.cookie,b.epoch)
			&& d.link.queue.hcp && d.approved()
			&& access.retained(access.cookie,b.owner,b.context,b.epoch);
	}
	Tag tag() const { return {identity.owner,identity.context,identity.sequence,identity.target}; }
	uint32_t* batch() const
	{
		return reinterpret_cast<uint32_t*>(d.pool.object[L::DummyMv].cpu+d.plan.batchOffset);
	}
	uint8_t* entropy(bool out) const
	{
		if (out && d.cdf && d.plan.updateTile==Av1Cdf::noUpdate) return nullptr;
		const auto& s=d.plan.spans[d.plan.entropy+unsigned(d.cdf && out)];
		return d.pool.object[s.id].cpu+s.offset;
	}
	static bool check(void* p,uint64_t e,uint64_t root,uint64_t serial,unsigned length)
	{
		auto& j=*static_cast<NativeTileQueue*>(p);
		return j.armed && j.sealed && j.d.jobActive && e==j.identity.epoch && j.admitted()
			&& root==j.root && serial==j.number && length==j.bytes && j.proof(true);
	}
	bool proof(bool before)
	{
		if (!d.immutable(identity) || d.plan.root!=root || !bytes || !d.plan.batchOffset)
			return false;
		const auto& p=*d.parser.plan();
		const auto* src=d.parser.input();
		if (!src || p.packed>sizeof(snapshot) || memcmp(src,snapshot,p.packed)) return false;
		for (unsigned i=p.packed;i<p.mapped;++i) if (src[i]) return false;
		Job::Projection current{};
		if (d.cdf && (!current.configure(p.state,identity,past)
			|| memcmp(current.words,projection.words,sizeof(current.words)))) return false;
		const auto n=Job::image(p,d.plan,current,number,wa,batch(),R::batchBytes/4,true);
		if (!n || n*4!=bytes) return false;
		const auto* s=reinterpret_cast<const volatile uint64_t*>(d.pool.object[L::Stamp].cpu);
		if (s[0]!=(before ? 0:number)) return false;
		for (unsigned i=1;i<512;++i) if (s[i]) return false;
		if (d.cdf) {
			// immutable() rebuilt and pinned every span. The last two
			// AVP mappings are the picture report and block streamout.
			// No report was requested. Reject unexpected writes anywhere
			// in its zeroed private page, including past the cache line.
			// An unchanged page never establishes successful decoding.
			if (d.plan.count<2 || d.plan.count>R::maxSpans) return false;
			const auto& report=d.plan.spans[d.plan.count-2];
			if (!report.write || report.id!=L::Output || report.bytes!=R::page
				|| d.plan.pipe[176]!=report.va || d.plan.pipe[177]) return false;
			auto* cpu=d.pool.object[L::Output].cpu+report.offset;
			if (!before && !D::sync(cpu,R::page)) return false;
			const volatile uint8_t* guard=cpu;
			for (unsigned i=0;i<R::page;++i) if (guard[i]) return false;
			if (!d.cdf->input() || !Gen12AvpTable::valid(*d.cdf->input())
				|| memcmp(entropy(false),d.cdf->input(),sizeof(av))) return false;
			if (before && d.plan.updateTile!=Av1Cdf::noUpdate)
				for (unsigned i=0;i<sizeof(av);++i) if (entropy(true)[i]!=255) return false;
		} else if (before && (!d.prob->input() || memcmp(entropy(false),d.prob->input(),sizeof(vp))))
			return false;
		return true;
	}
	bool matches(const Status& r) const
	{
		if (!r.tag.equals(tag()) || r.serial!=number || !r.complete || !r.idle || !r.statusRead
			|| r.mfxErrors || r.hcpErrors || r.hcpConcealed) return false;
		return d.cdf ? r.avpQuiet(identity.epoch) && r.avpRoot==root && !r.hcpRoot
			:r.hcpRoot==root && !r.hasAvp();
	}
	bool park()
	{
		auto& q=d.link.queue;
		if (q.park(q.cookie,q.epoch)!=B_OK || !q.evicted(q.cookie,q.epoch)) return false;
		if (d.park.stoppedVideo(number)) d.stoppedSerial=number;
		if ((submitted && d.stoppedSerial!=number) || !d.stopped()) return false;
		d.jobActive=false;
		sealed=submitted=false;
		return true;
	}
	bool writeback()
	{
		const auto& p=*d.parser.plan();
		const bool key=d.cdf ? !p.state.refs:!(p.state.picture[2]&1);
		const unsigned update=d.cdf ? d.cdf->updateTile():Av1Cdf::noUpdate;
		const bool write=d.cdf ? update!=Av1Cdf::noUpdate:bool(p.state.picture[2]&(1<<14));
		if (d.cdf && write && (update>=p.tiles.used/9 || (p.tiles.words[9*update+4]>>31)))
			return false;
		if (write) {
			auto* src=entropy(true);
			const unsigned size=d.cdf ? sizeof(av):sizeof(vp);
			void* dst=d.cdf ? static_cast<void*>(&av):static_cast<void*>(&vp);
			if (!src || !D::sync(src,R::round(size))) return false;
			memcpy(dst,src,size);
			if (!D::sync(src,R::round(size)) || memcmp(dst,src,size)) return false;
			// Reject missing or out-of-range active words. The device is
			// not required to overwrite unused lanes in a cache line.
			if (d.cdf && !Gen12AvpTable::normalize(av)) return false;
		}
		Job::History next{};
		next.ticket=identity;
		next.inter=!key;
		if (d.cdf) for (unsigned i=0;i<p.state.refs;++i) next.hints[i]=p.state.ref[i].hint;
		if (!admitted() || !d.backing->stamped(identity.epoch,number)
			|| !d.commit(identity,update,d.cdf && write ? &av:nullptr,d.prob && write ? &vp:nullptr))
			return false;
		if (key) for (auto& h:past) h={};
		past[d.plan.slot]=next;
		return true;
	}
	D& d;
	DecodeTicket identity{};
	Job::Projection projection{};
	Job::History past[R::slots]{};
	uint64_t root=0,number=0,last=0;
	unsigned bytes=0;
	bool wa=false,sealed=false,armed=false,submitted=false;
	Av1Table av{};
	Vp9Table vp{};
	uint8_t snapshot[L::maxNal]{};
};
}
