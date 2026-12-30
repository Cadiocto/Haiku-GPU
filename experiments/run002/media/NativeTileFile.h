// SPDX-License-Identifier: MIT
// A private file for the VLD owner. The owner serializes all operations
// through successful close. Display order may differ from decode order.
#pragma once
#include "NativeTileQueue.h"
#include "../hevc/HevcReadback.h"

namespace n150_tiles {
class NativeTileFile {
	using D=NativeTileDesktop;
	using L=n150_media::AvcLayout;
	using R=Gen12TileResources;
public:
	// Bound by the render file after its own BIND snapshot and exclusive
	// queue start. retained must check the file, team, role and generation
	// without acquiring any resource or accepting a user-supplied ticket.
	using Access=NativeTileAccess;
	NativeTileFile(NativeTileQueue& q,Access a) : jobs(q),d(q.d),access(a) {}
	NativeTileFile(const NativeTileFile&)=delete;
	NativeTileFile& operator=(const NativeTileFile&)=delete;

	// q is a private snapshot. Only the owner assigns the dispatch serial
	// and chooses the VP9 prefetch workaround. No user pointer survives.
	template<class CopyIn>
	status_t submit(renku_vld_control& q,uint64_t serial,bool disablePrefetch,CopyIn& copy)
	{
		const auto& x=q.in;
		if (!accepts(q,RENKU_VLD_SUBMIT)) return B_NOT_ALLOWED;
		if (inFlight || (d.cdf && d.link.queue.continuation && number!=readNumber)) return B_BUSY;
		if (!serial || serial<=number || !x.sequence || x.sequence!=ticket.sequence+1
			|| (d.cdf && disablePrefetch)) return B_BAD_VALUE;
		const DecodeTicket next{x.owner,x.context,d.binding.epoch,x.sequence,x.target};
		if (!d.stage(next,x,copy)) return B_BAD_DATA;
		// Once staged, even a lost submit acknowledgement must force
		// teardown. Do not retry or reopen the preceding output.
		lost=true;
		visible=false;
		if (!held() || !jobs.prepare(next,serial,disablePrefetch) || !held()) return B_BAD_DATA;
		const auto rc=jobs.submit(next,serial);
		if (rc!=B_OK || !held()) return rc==B_OK ? B_NOT_ALLOWED:rc;
		ticket=next;
		number=serial;
		inFlight=true;
		lost=false;
		reply(q,RENKU_VLD_OK);
		return B_OK;
	}
	status_t wait(renku_vld_control& q)
	{
		const auto& x=q.in;
		if (!matches(q,RENKU_VLD_WAIT)) return B_NOT_ALLOWED;
		if (x.address || x.bytes) return B_BAD_VALUE;
		if (inFlight) {
			bool done=false;
			const uint64_t limit=250000000;
			const auto rc=jobs.poll(ticket,number,x.timeout_ns<limit ? x.timeout_ns:limit,done);
			if (rc!=B_OK || !held()) return fail(rc==B_OK ? B_NOT_ALLOWED:rc);
			if (!done) {
				reply(q,RENKU_VLD_PENDING);
				return B_OK;
			}
			inFlight=false;
			visible=true;
			if (auto* chain=d.link.queue.continuation) {
				if (!current()) return fail(B_BAD_DATA);
				if (d.cdf) {
					// AVP WAIT validates the complete retirement, but cannot
					// authorize a successor before the matching READ.
					if (!chain->expects(number) || readNumber>=number) return fail(B_BAD_DATA);
					reply(q,RENKU_VLD_VISIBLE);
					return B_OK;
				}
				const auto* sample=chain->visibleHcp(&d,ticket.epoch,number);
				if (!sample) return fail(B_BAD_DATA);
#ifdef __HAIKU__
				if (ticket.sequence<=16 || !(ticket.sequence%120))
					dprintf("N150_HCP_SAMPLE gen=%llu profile=%lu file=%lu seq=%llu target=%lu "
						"serial=%llu id=%lu csb=%lu el=%08lx cabac=%08lx dec=%08lx\n",
						(unsigned long long)ticket.epoch,(unsigned long)d.binding.profile,
						(unsigned long)(ticket.owner>>32),(unsigned long long)ticket.sequence,
						(unsigned long)ticket.target,(unsigned long long)sample->serial,
						(unsigned long)sample->id,(unsigned long)sample->cursor,(unsigned long)sample->status,
						(unsigned long)sample->error,(unsigned long)sample->conceal);
#endif
			}
		}
		if (!current()) return fail(B_BAD_DATA);
		reply(q,RENKU_VLD_VISIBLE);
		return B_OK;
	}

	// Copy only into an independent, exact-sized kernel staging allocation.
	// The render file must copy out and erase it under the same file lock.
	// A user's address is checked for range/alias only, never dereferenced.
	status_t read(renku_vld_control& q,uintptr_t control,uint8_t* dst,size_t length)
	{
		return readOwned(q,dst,length,control,false);
	}
	status_t close()
	{
		lost=true;
		return jobs.close();
	}
private:
	template<bool> friend class n150_media::NativeTileProbe;
	status_t readOwned(renku_vld_control& q,uint8_t* dst,size_t length,uintptr_t control,bool kernel)
	{
		const auto& x=q.in;
		if (!matches(q,RENKU_VLD_READ)) return B_NOT_ALLOWED;
		if (!visible || inFlight) return B_BUSY;
		const auto& b=d.binding;
		const bool ten=b.profile==RENKU_AV1_MAIN10 || b.profile==RENKU_VP9_2;
		const unsigned pitch=b.width*(ten ? 2:1);
		if (x.timeout_ns || length!=uint64_t(pitch)*b.height*3/2 || x.bytes!=length
			|| (kernel ? (x.address || control):(!userSpan(x.address,x.bytes)
				|| !userSpan(control,sizeof(q))
				|| (x.address<control+sizeof(q) && control<x.address+x.bytes)))
			|| !d.backing->separateHcpCopy(ticket.epoch,dst,length)) return B_BAD_VALUE;
		if (!current()) return fail(B_BAD_DATA);
		const auto& out=d.plan.spans[1];
		// Gen12 AVP/HCP here share the uncompressed legacy Tile Y layout.
		// Validate the exact extent, not the size of the whole pinned pool.
		n150_media::HevcStorage shape{};
		const n150_media::LinearSurface linear{length,0,uint64_t(pitch)*b.height,
			b.width,b.height,pitch,pitch,ten};
		if (!n150_media::HevcStorage::plan(b.width,b.height,ten ? 10:8,6,shape)
			|| out.id!=L::Output || !out.write || out.bytes!=R::round(shape.surfaceBytes)
			|| out.offset!=d.plan.slot*out.bytes
			|| !d.backing->hcpPinned(ticket.epoch,out.id,out.offset,out.bytes)) return fail(B_BAD_DATA);
		// The status page belongs to the most recently retired batch.
		// A repeated presentation uses the resident ticket and its own
		// retained slot. Recheck both identities on each side of the copy.
		const unsigned slot=resident(x);
		if (slot>=R::slots) return B_NOT_ALLOWED;
		const unsigned offset=slot*out.bytes;
		if (!d.backing->hcpPinned(ticket.epoch,out.id,offset,out.bytes))
			return fail(B_BAD_DATA);
		const auto* src=d.pool.object[out.id].cpu+offset;
		if (!n150_media::hevcReadback(shape,src,out.bytes,linear,dst,length)
			|| !current() || resident(x)!=slot
			|| !d.backing->hcpPinned(ticket.epoch,out.id,offset,out.bytes)) {
			memset(dst,0,length);
			return fail(B_BAD_DATA);
		}
		if (d.cdf && d.link.queue.continuation && x.sequence==ticket.sequence
			&& readNumber!=number) {
			auto* chain=d.link.queue.continuation;
			const auto* sample=slot==d.plan.slot && x.target==ticket.target && readNumber<number
				? chain->visibleAvp(&d,ticket.epoch,number):nullptr;
			if (!sample) {
				memset(dst,0,length);
				return fail(B_BAD_DATA);
			}
			readNumber=number;
#ifdef __HAIKU__
			if (ticket.sequence<=16 || !(ticket.sequence%120))
				dprintf("N150_AVP_SAMPLE gen=%llu profile=%lu file=%lu seq=%llu target=%lu "
					"serial=%llu id=%lu csb=%lu el=%08lx status=%08lx units=%08lx\n",
					(unsigned long long)ticket.epoch,(unsigned long)d.binding.profile,
					(unsigned long)(ticket.owner>>32),(unsigned long long)ticket.sequence,
					(unsigned long)ticket.target,(unsigned long long)sample->serial,
					(unsigned long)sample->id,(unsigned long)sample->cursor,(unsigned long)sample->status,
					(unsigned long)sample->error,(unsigned long)sample->conceal);
#endif
		}
		reply(q,RENKU_VLD_OK);
		q.out.bytes=x.bytes;
		return B_OK;
	}
	static bool userSpan(uint64_t a,unsigned bytes)
	{
		return a && bytes && a<=(UINT64_C(1)<<47)-bytes;
	}
	bool held() const
	{
		const auto& b=d.binding;
		return d.job==&jobs && d.enabled && !d.closed && access.cookie && access.retained
			&& jobs.admitted() && access.retained(access.cookie,b.owner,b.context,b.epoch);
	}
	bool accepts(const renku_vld_control& q,unsigned op) const
	{
		const auto& x=q.in;
		const renku_vld_reply empty{};
		return !lost && x.op==op && x.abi==RENKU_VLD_ABI && x.size==sizeof(q)
			&& !x.reserved && x.owner==d.binding.owner && x.context==d.binding.context
			&& !memcmp(&q.out,&empty,sizeof(empty)) && held();
	}
	unsigned resident(const renku_vld_request& x) const
	{
		const DecodeTicket wanted{x.owner,x.context,ticket.epoch,x.sequence,x.target};
		for (unsigned i=0;i<R::slots;++i)
			if (d.resident[i].same(wanted) && jobs.past[i].ticket.same(wanted)) return i;
		return R::slots;
	}
	bool matches(const renku_vld_control& q,unsigned op) const
	{
		const auto& x=q.in;
		if (!accepts(q,op) || !x.sequence || !x.target || x.count || x.profile
			|| x.width || x.height) return false;
		if (x.sequence==ticket.sequence) return x.target==ticket.target;
		return visible && !inFlight && x.sequence<ticket.sequence && resident(x)<R::slots;
	}
	bool current()
	{
		return visible && !inFlight && held() && !d.pending.sequence && !d.jobActive
			&& !jobs.sealed && !jobs.submitted && jobs.identity.same(ticket)
			&& jobs.last==number && d.stoppedSerial==number && d.detached()
			&& d.plan.slot<R::slots && d.resident[d.plan.slot].same(ticket)
			&& jobs.past[d.plan.slot].ticket.same(ticket)
			&& d.backing->stamped(ticket.epoch,number);
	}
	static void reply(renku_vld_control& q,uint32_t result)
	{
		const auto& x=q.in;
		q.out={x.owner,x.context,x.sequence,x.target,result,0,0,0,0};
	}
	status_t fail(status_t status) { lost=true; return status; }
	NativeTileQueue& jobs;
	D& d;
	const Access access;
	DecodeTicket ticket{};
	uint64_t number=0,readNumber=0;
	bool inFlight=false,visible=false,lost=false;
};
}
