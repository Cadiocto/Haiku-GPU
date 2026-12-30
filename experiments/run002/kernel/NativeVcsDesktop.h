// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VCS_DESKTOP_H
#define RENKU_RUN002_NATIVE_VCS_DESKTOP_H
#include "NativeVcsEngine.h"
#include "NativeVcsBacking.h"

namespace n150_media {

// The display owner must arbitrate STOP across BCS, RCS and VCS. A separate
// forcewake, context and status slot are required for VCS0. evicted checks
// the status/ring/context PTEs and old HWSP. Enqueue must enter the retained
// platform epoch again before any publication. A timeout does not imply idle.
class VcsContinuation;
struct VcsQueueLease {
	void* cookie;
	uint64_t epoch;
	bool (*exclusive)(void*,uint64_t);
	bool (*evicted)(void*,uint64_t);
	status_t (*enqueue)(void*,uint64_t,const VideoTag&,uint64_t,uint64_t,uint32_t,uint32_t);
	status_t (*poll)(void*,uint64_t,const VideoTag&,uint64_t,uint64_t,VcsRetirement&);
	status_t (*park)(void*,uint64_t);
	void* domain=nullptr;
	// Explicit kernel-only opt-in for a reusable queue. The platform
	// proves a fresh context and invalidations for this root and serial
	// under the same retained display lease. The cold VD0 lease has no
	// such callback and remains single-shot even with surplus storage.
	bool (*readyForRoot)(void*,uint64_t,uint64_t root,uint64_t serial)=nullptr;
	// Explicit owner approval in addition to the pre-seal memory budget.
	bool lowDelay=false;
	bool hcp=false;
	VcsContinuation* continuation=nullptr;
};

// Exclusive HCP endpoint. Only an internal codec owner can provide this.
// The lease is returned to the owner before attachment, never to an fd.
struct VcsHcpLease {
	VcsOwner owner;
	VcsQueueLease queue;
};

// Must remain resident from attach through detach, including any failed
// recovery. No second hardware claimant or active page-table amendment.
// Serialize attach/detach with the display lifecycle, outside the VCS lock.
class NativeVcsDesktop {
public:
	NativeVcsDesktop()=default;
	NativeVcsDesktop(const NativeVcsDesktop&)=delete;
	NativeVcsDesktop& operator=(const NativeVcsDesktop&)=delete;

	status_t attach(NativeVcsBacking& b,const VcsQueueLease& lease,const VcsOwner* hcp=nullptr)
	{
		if (fBacking) return B_BUSY;
		if (!lease.cookie || !lease.epoch || !lease.exclusive || !lease.evicted
			|| !lease.enqueue || !lease.poll || !lease.park
			|| lease.hcp!=bool(hcp)
			|| (hcp && (!hcp->hcp || hcp->epoch!=lease.epoch || !lease.readyForRoot
				|| !b.hasHcpPool() || lease.lowDelay))
			|| (lease.readyForRoot && !b.hasPool())
			|| (lease.lowDelay && (!lease.readyForRoot || !b.hasPredictionPool()))
			|| !b.domain(lease.domain ? lease.domain:lease.cookie,lease.epoch) || !b.releasable()
			|| !b.held(lease.epoch,nullptr) || !lease.exclusive(lease.cookie,lease.epoch)
			|| !lease.evicted(lease.cookie,lease.epoch)) return B_NOT_ALLOWED;
		module_info* info=nullptr;
		const auto rc=get_module(RENKU_N150_VCS_IDR,&info);
		if (rc!=B_OK) return rc;
		if (info!=&gN150VideoEngine.info) {
			put_module(RENKU_N150_VCS_IDR);
			return B_NOT_SUPPORTED;
		}
		fBacking=&b;
		fLease=lease;
		const bool reusable=lease.readyForRoot!=nullptr;
		const VcsOwner avc{this,lease.epoch,held,reserve,publish,poll,release,
			!reusable,reusable ? reservePool:nullptr,lease.lowDelay};
		const auto result=attachVcsOwner(hcp ? *hcp:avc,lease.continuation);
		if (result==B_OK) fCookie=hcp ? hcp->cookie:this;
		if (result!=B_OK) {
			fBacking=nullptr;
			fLease={};
			put_module(RENKU_N150_VCS_IDR);
		}
		return result;
	}
#ifdef N150_DESKTOP_SESSION
	bool suspend(uint64_t e,uint64_t serial,bool suspend)
	{
		return fBacking && fCookie==this && fLease.lowDelay && !fLease.hcp
			&& fLease.epoch==e && fSerial==serial && !fBorrowed && !fPendingRoot
			&& !fPreviousRoot && fBacking->releasable()
			&& suspendVcsOwner(this,e,serial,suspend);
	}
#endif
	status_t detach()
	{
		if (!fBacking) return B_OK;
		if (fLease.hcp && !fBacking->releasable()) return B_BUSY;
		const auto rc=detachVcsOwner(fCookie,fLease.epoch);
		if (rc!=B_OK) return rc;
		fBacking=nullptr;
		fLease={};
		return put_module(RENKU_N150_VCS_IDR);
	}
private:
	static NativeVcsDesktop& self(void* p) { return *static_cast<NativeVcsDesktop*>(p); }
	static bool held(void* p,uint64_t e,const AvcMemory* mem)
	{
		auto& d=self(p);
		const auto& q=d.fLease;
		return d.fBacking && q.epoch==e && q.exclusive(q.cookie,e)
			&& d.fBacking->held(e,mem);
	}
	static status_t reserve(void* p,uint64_t e,const AvcLayout& l,AvcMemory& out)
	{
		return reservePool(p,e,l,1,out);
	}
	static status_t reservePool(void* p,uint64_t e,const AvcLayout& l,unsigned targets,
		AvcMemory& out)
	{
		auto& d=self(p);
		if (d.fBorrowed || !held(p,e,nullptr) || !d.fLease.evicted(d.fLease.cookie,e))
			return B_NOT_ALLOWED;
		if (targets>1 && !d.fLease.readyForRoot) return B_NOT_SUPPORTED;
		const auto rc=d.fBacking->borrowPool(e,l,targets,out);
		if (rc!=B_OK) return rc;
		d.fBorrowed=true;
		d.fImage=out;
		d.fLayout=l;
		return held(p,e,&out) ? B_OK:B_NOT_ALLOWED;
	}
	static status_t publish(void* p,uint64_t e,const VideoTag& tag,uint64_t n,
		uint64_t root,uint32_t va,uint32_t bytes)
	{
		using L=AvcLayout;
		auto& d=self(p);
		const auto& q=d.fLease;
		if (!d.fBorrowed || d.fPendingRoot || !held(p,e,&d.fImage) || !n || n<=d.fSerial
			|| !d.fBacking->acceptsRoot(e,root) || va!=d.fLayout.bo[L::Batch].va
			|| bytes<4*(AvcBatch::slices+24) || bytes>d.fImage.object[L::Batch].bytes)
			return B_NOT_ALLOWED;
		const auto* words=reinterpret_cast<const uint32_t*>(d.fImage.object[L::Batch].cpu);
		const bool inter=words[AvcBatch::slices]==0x71040008;
		const bool weighted=inter && words[AvcBatch::slices+10]==0x71050060;
		if (!AvcBatch::validBytes(bytes,inter,weighted)
			|| (inter && (!d.fLayout.lowDelay || !d.fPreviousRoot))
			|| (!inter && words[AvcBatch::slices]!=0x71030009)) return B_BAD_DATA;
		const auto* end=words+bytes/4-6;
		if (words[0]!=0x68000100 || words[1]!=0x70000003 || words[6]!=words[0]
			|| end[0]!=0x13004083 || end[1]!=d.fLayout.bo[L::Stamp].va || end[2]
			|| (uint64_t(end[4])<<32|end[3])!=n || end[5]!=0x05000000) return B_BAD_DATA;
		if (q.readyForRoot && (!q.evicted(q.cookie,e) || !q.readyForRoot(q.cookie,e,root,n)
			|| !held(p,e,&d.fImage) || !q.evicted(q.cookie,e))) return B_NOT_ALLOWED;
		if (d.fLayout.lowDelay && (!q.lowDelay || !d.fBacking->references(e,
				d.fLayout,root,inter ? d.fPreviousRoot:0))) return B_BAD_DATA;
		// Updated only for this binding. No next publish is accepted until
		// poll has proved retirement and evicted the old root.
		d.fPendingRoot=root;
		d.fSerial=n;
		return q.enqueue(q.cookie,e,tag,n,root,va,bytes);
	}
	static status_t poll(void* p,uint64_t e,const VideoTag& tag,uint64_t n,
		uint64_t timeout,VcsRetirement& r)
	{
		auto& d=self(p);
		const auto& q=d.fLease;
		if (!d.fBorrowed || !d.fPendingRoot || n!=d.fSerial || !held(p,e,&d.fImage)) return B_NOT_ALLOWED;
		const auto rc=q.poll(q.cookie,e,tag,n,timeout,r);
		if (rc!=B_OK || !r.complete || !q.readyForRoot) return rc;
		// NativeVcsEngine will clear the shared breadcrumb and batch on
		// the next SUBMIT. Park *now*, while the receipt for the old root
		// can still be checked. Never reuse memory on STOP alone.
		if (!r.tag.equals(tag) || r.serial!=n || !r.idle || !r.statusRead || r.hcpRoot
			|| r.avpRoot || r.avpErrors
			|| !held(p,e,&d.fImage) || !d.fBacking->stamped(e,n)) return B_BAD_DATA;
		const auto parked=q.park(q.cookie,e);
		if (parked!=B_OK) return parked;
		if (!q.evicted(q.cookie,e) || !held(p,e,&d.fImage)
			|| !d.fBacking->stamped(e,n)) return B_NOT_ALLOWED;
		// Promote only a fully retired, clean result as the next L0 reference.
		if (!r.mfxErrors) {
			d.fPreviousRoot=d.fPendingRoot;
			d.fPendingRoot=0;
		}
		return B_OK;
	}
	static status_t release(void* p,uint64_t e)
	{
		auto& d=self(p);
		const auto& q=d.fLease;
		if (!d.fBacking || e!=q.epoch) return B_NOT_ALLOWED;
		if (!d.fBorrowed) return B_OK;
		// Revoked admission still permits recovery. A failed park leaves
		// the VM, engine and parent pinned for the next recovery attempt.
		const auto rc=q.park(q.cookie,e);
		if (rc!=B_OK) return rc;
		const auto released=d.fBacking->giveBack(e,q.evicted,q.cookie);
		if (released!=B_OK) return released;
		d.fImage={};
		d.fLayout={};
		d.fPendingRoot=d.fPreviousRoot=0;
		d.fBorrowed=false;
		return B_OK;
	}
	void* fCookie=nullptr;
	NativeVcsBacking* fBacking=nullptr;
	VcsQueueLease fLease{};
	AvcMemory fImage{};
	AvcLayout fLayout{};
	uint64_t fSerial=0,fPreviousRoot=0,fPendingRoot=0;
	bool fBorrowed=false;
};
}
#endif
