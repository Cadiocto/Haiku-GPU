// SPDX-License-Identifier: MIT
// Exclusive planning owner. No VCS publication through the AVC/HEVC
// entry points. The separate tile job queue retains the same lease.
#pragma once
#include "Gen12Av1Wa.h"
#include "../kernel/NativeVcsPark.h"

namespace n150_media { template<bool> class NativeTileProbe; }
namespace n150_tiles {
class NativeTileDesktop {
	using L=n150_media::AvcLayout;
	using Pool=n150_media::AvcMemory;
	using B=n150_media::NativeVcsBacking;
	using Resources=Gen12TileResources;
	static constexpr unsigned slots=Resources::slots;
public:
	struct Binding {
		uint64_t owner,context,epoch;
		unsigned profile,width,height,count;
		uint32_t targets[RENKU_VLD_MAX_TARGETS];
	};
	struct Policy {
		void* cookie;
		// Side-effect-free proof under the display owner's service lock,
		// including stepping, reserved peers, MOCS3/AUX and PAT policy.
		bool (*approved)(void*,uint64_t,unsigned profile,unsigned mocs,unsigned pat);
		unsigned pat;
	};
	NativeTileDesktop(const Binding& x,Policy p,Av1Cdf* a,Vp9Probabilities* v)
		: binding(x),policy(p),cdf(a),prob(v),
		parser(x.owner,x.context,x.epoch,x.profile,x.width,x.height,x.targets,x.count,a,v),
		link{{this,x.epoch,held,nullptr,denySubmit,denyPoll,denyDrop,false,nullptr,false,true},{}} {}
	NativeTileDesktop(const NativeTileDesktop&)=delete;
	NativeTileDesktop& operator=(const NativeTileDesktop&)=delete;
	status_t start(B& b,const n150_media::VcsParkLease& lease)
	{
		const auto& x=binding;
		if (backing || closed || !x.owner || uint32_t(x.owner) || !uint32_t(x.context)
			|| (x.owner>>32)!=(x.context>>32) || !x.epoch || x.epoch!=lease.epoch
			|| x.count<2 || x.count>RENKU_VLD_MAX_TARGETS || x.width<16 || x.height<16
			|| ((x.width|x.height)&7) || !lease.prediction || !b.hasHcpPool()
			|| bool(cdf)==bool(prob) || !approved()) return B_NOT_ALLOWED;
		for (unsigned i=0;i<x.count;++i) {
			if (!x.targets[i] || x.targets[i]==VA_INVALID_ID) return B_BAD_VALUE;
			for (unsigned j=0;j<i;++j) if (x.targets[i]==x.targets[j]) return B_BAD_VALUE;
		}
		backing=&b;
		control=lease;
		// The normal build refuses AVP before any command or context.
		if (cdf && !n150_media::VcsContext::avpModel) return B_NOT_SUPPORTED;
		const auto rc=park.startApproved(b,lease,&link,bool(cdf));
		if (rc!=B_OK) return rc;
		const auto borrow=b.borrowHcp(x.epoch,x.width,x.height,B::hcpSlots,
			job ? job:this,job ? verifyJob:denyBatch,pool,bool(cdf));
		if (borrow!=B_OK) return borrow;
		reserved=true;
		enabled=detached();
		return enabled ? B_OK:B_NOT_ALLOWED;
	}
	// The parent supplies an authenticated ticket, checks the destination
	// has no outstanding readers and serializes through close(). The NAL
	// portion of the pre-seal pool is limited to 1 MiB plus prefetch.
	template<class CopyIn> bool stage(const DecodeTicket& t,const renku_vld_request& q,CopyIn& copy)
	{
		if (!enabled || pending.sequence || closed || !detached()) return false;
		const auto& nal=pool.object[L::Nal];
		if (!backing->hcpPinned(t.epoch,L::Nal,0,nal.bytes)
			|| !parser.stage(t,q,nal.cpu,nal.bytes,copy)) return false;
		pending=t;
		if (!detached() || !resolve(plan) || !pins(plan) || !initialize() || !verify(t)) {
			enabled=false;
			return false;
		}
		return true;
	}
	// Rederive every role and address from the private parser and live
	// DPB before inspecting the complete page table and its guard leaves.
	bool verify(const DecodeTicket& t)
	{
		return detached() && immutable(t) && detached();
	}
private:
	friend class NativeTileQueue;
	friend class NativeTileFile;
	friend class NativeTileSession;
	template<bool> friend class n150_media::NativeTileProbe;
	bool immutable(const DecodeTicket& t)
	{
		if (!enabled || !pending.sequence || !pending.same(t) || !held(this,binding.epoch,&pool)
			|| !resolve(expected) || !pins(expected) || expected.count!=plan.count
			|| expected.batchOffset!=plan.batchOffset || expected.words!=plan.words || expected.tables!=plan.tables || expected.root!=plan.root
			|| expected.slot!=plan.slot || expected.entropy!=plan.entropy || expected.segments!=plan.segments
			|| expected.updateTile!=plan.updateTile || (cdf && plan.updateTile!=cdf->updateTile())
			|| memcmp(expected.pipe,plan.pipe,sizeof(plan.pipe))
			|| !expected.image(pool,true)) return false;
		// Span has tail padding after its write flag. Compare fields
		// individually, including when compiler-generated padding differs.
		for (unsigned i=0;i<plan.count;++i) {
			const auto& a=expected.spans[i];
			const auto& b=plan.spans[i];
			if (a.va!=b.va || a.id!=b.id || a.offset!=b.offset
				|| a.bytes!=b.bytes || a.write!=b.write) return false;
		}
		return (!cdf || Gen12Av1Wa::matches(plan,pool,cdf->initializationTable()))
			&& held(this,binding.epoch,&pool);
	}
public:
	status_t close()
	{
		if (closed) return B_OK;
		if (jobActive) return B_BUSY;
		enabled=false;
		if (reserved) {
			const auto& q=link.queue;
			if (!q.evicted(q.cookie,q.epoch) || !stopped()) return B_BUSY;
			if (pending.sequence && !parser.retire(pending,true,false,Av1Cdf::noUpdate,nullptr,nullptr))
				return B_BUSY;
			pending={};
			if (backing->giveBack(q.epoch,q.evicted,q.cookie)!=B_OK) return B_BUSY;
			reserved=false;
			blank=nullptr;
			blankBytes=0;
		}
		const auto rc=park.stop();
		if (rc==B_OK) closed=true;
		return rc;
	}

private:
#ifdef N150_TILE_OWNER_TEST
	friend struct TileOwnerFixture;
#endif
	bool approved() const
	{
		const unsigned p=binding.profile;
		return (cdf ? (p==RENKU_AV1_MAIN || p==RENKU_AV1_MAIN10):(p==RENKU_VP9_0 || p==RENKU_VP9_2))
			&& policy.cookie && policy.approved && policy.pat<=3
			&& policy.approved(policy.cookie,binding.epoch,p,3,policy.pat);
	}
	static bool held(void* cookie,uint64_t epoch,const Pool* mem)
	{
		auto& d=*static_cast<NativeTileDesktop*>(cookie);
		const auto& q=d.link.queue;
		return d.backing && !d.closed && q.hcp && q.epoch==epoch && q.exclusive(q.cookie,epoch)
			&& d.approved() && (!mem || mem->pat==d.policy.pat) && d.backing->held(epoch,mem);
	}
	bool detached()
	{
		const auto& q=link.queue;
		return reserved && held(this,binding.epoch,&pool) && q.evicted(q.cookie,q.epoch)
			&& stopped();
	}
	bool stopped()
	{
		if (stoppedSerial) return park.stoppedVideo(stoppedSerial);
		if (control.continuation) return park.initialStop();
		auto& c=control;
		if (lost || !c.held(c.cookie,c.epoch) || !c.enter(c.cookie,c.epoch)) return false;
		const auto sample=[&] {
			return c.held(c.cookie,c.epoch) && backing->held(c.epoch,&pool)
				&& n150_media::VcsEvict::stopped(c.vd0,0,0,0,{},false);
		};
		const bool ok=sample() && sample();
		if (!c.leave(c.cookie,c.epoch)) lost=true;
		return !lost && ok && c.held(c.cookie,c.epoch);
	}
	static bool denyBatch(void*,uint64_t,uint64_t,uint64_t,unsigned) { return false; }
	static status_t denySubmit(void*,uint64_t,const n150_media::VideoTag&,uint64_t,uint64_t,
		uint32_t,uint32_t) { return B_NOT_SUPPORTED; }
	static status_t denyPoll(void*,uint64_t,const n150_media::VideoTag&,uint64_t,uint64_t,
		n150_media::VcsRetirement&) { return B_NOT_SUPPORTED; }
	static status_t denyDrop(void*,uint64_t) { return B_NOT_ALLOWED; }

	unsigned select(const Gen12TilePackets& p,bool key) const
	{
		if (key) return 0;
		for (unsigned i=0;i<slots;++i) if (resident[i].target==pending.target) return i;
		for (unsigned i=0;i<slots;++i) if (!resident[i].sequence) return i;
		for (unsigned i=0;i<slots;++i) {
			bool keep=false;
			for (auto id:p.keep) if (resident[i].target==id) keep=true;
			if (!keep) return i;
		}
		return slots;
	}
	bool resolve(Resources& out) const
	{
		const auto* p=parser.plan();
		if (!p || p->state.refs>7) return false;
		unsigned refs[7]{};
		for (unsigned i=0;i<p->state.refs;++i) {
			const auto& r=p->state.ref[i];
			const DecodeTicket tag{binding.owner,binding.context,binding.epoch,r.sequence,r.target};
			if (!r.sequence || r.sequence>=pending.sequence || r.target==pending.target) return false;
			unsigned k=0;
			while (k<slots && !resident[k].same(tag)) ++k;
			if (k==slots) return false;
			refs[i]=k;
		}
		const auto profile=binding.profile;
		const bool ten=profile==RENKU_AV1_MAIN10 || profile==RENKU_VP9_2;
		const bool key=cdf ? !p->state.refs:!(p->state.picture[2]&1);
		return out.layout(pool,unsigned((pending.sequence-1)%B::hcpSlots),select(*p,key),refs,
			*p,bool(cdf),ten,binding.width,binding.height,pending.sequence)
			&& (!job || out.job(pool));
	}
	bool pins(const Resources& image) const
	{
		const auto e=binding.epoch;
		if (!backing->acceptsRoot(e,image.root) || !backing->hcpPinned(e,L::Tables,
			unsigned(image.root-pool.object[L::Tables].iova),image.tables*4096)) return false;
		if (job && (!image.batchOffset
			|| !backing->hcpPinned(e,L::DummyMv,image.batchOffset,Resources::batchBytes)
			|| !backing->hcpPinned(e,L::Stamp,0,4096))) return false;
		for (unsigned i=0;i<image.count;++i) {
			const auto& m=image.spans[i];
			if (!backing->hcpPinned(e,m.id,m.offset,m.bytes)) return false;
		}
		return true;
	}
	static bool sync(uint8_t* cpu,unsigned bytes)
	{
		while (bytes) {
			const unsigned amount=bytes>128*4096 ? 128*4096:bytes;
			if (!n150_copy::syncPinnedVtdTables(cpu,amount/4096)) return false;
			cpu+=amount;
			bytes-=amount;
		}
		return true;
	}
	// Only WB pixel spans, never tables, motion vectors or compressed
	// input. Keep both fences and per-chunk CPU feature checks.
	static bool syncPixels(uint8_t* cpu,unsigned bytes)
	{
#ifdef N150_DESKTOP_SESSION
		if (!bytes || bytes%4096) return false;
		while (bytes) {
			const unsigned amount=bytes>128*4096 ? 128*4096:bytes;
			if (!n150_copy::syncPinnedFrame(cpu,amount/4096)) return false;
			cpu+=amount;
			bytes-=amount;
		}
		return true;
#else
		return sync(cpu,bytes);
#endif
	}
	// The zero reference is a fixed prefix during one exclusive lease.
	// Every PPGTT and the underlying VT-d allocation map it read-only.
	// pins() rechecks all pages before each use. Never cache the variable
	// MV, segmentation or CDF areas that follow this prefix.
	bool prepareBlank(const Resources::Span& span,unsigned bytes)
	{
		const auto& a=pool.object[L::DummyMv];
		if (span.id!=L::DummyMv || span.offset || span.bytes!=bytes || span.write
			|| a.writable || !a.cpu || !bytes || bytes%4096 || bytes>a.bytes) return false;
		if (blank) {
			if (blank!=a.cpu || blankBytes!=bytes) return false;
			static constexpr uint8_t zero[4096]{};
			for (unsigned at=0;at<bytes;at+=sizeof(zero))
				if (memcmp(a.cpu+at,zero,sizeof(zero))) return false;
			return true;
		}
		memset(a.cpu,0,bytes);
		if (!syncPixels(a.cpu,bytes)) return false;
		blank=a.cpu;
		blankBytes=bytes;
		return true;
	}
	bool initialize()
	{
		const auto* p=parser.plan();
		if (!p || !(cdf ? bool(cdf->input()):bool(prob->input()))) return false;
		const bool reset=!cdf && (!(p->state.picture[2]&1) || (p->state.picture[2]&((1<<2)|(1<<15))));
		for (unsigned i=0;i<plan.count;++i) {
			const auto& m=plan.spans[i];
			if (i==3) {
				if (!prepareBlank(m,Resources::round(p->surfaceBytes))) return false;
				continue;
			}
			auto* cpu=pool.object[m.id].cpu+m.offset;
			if (i!=0 && (m.write || m.id==L::DummyMv)
				&& (i!=plan.segments || cdf || reset)) memset(cpu,0,m.bytes);
			if (cdf && i+5==plan.entropy) memcpy(cpu,&cdf->initializationTable(),sizeof(Av1Table));
			if (cdf && i+4==plan.entropy)
				memcpy(cpu,Gen12Av1Wa::bsBuffer,sizeof(Gen12Av1Wa::bsBuffer));
			if (i==plan.entropy) {
				if (cdf) memcpy(cpu,cdf->input(),sizeof(Av1Table));
				else memcpy(cpu,prob->input(),sizeof(Vp9Table));
			}
			const bool pixels=m.id==L::Output && (i==1 || !m.write);
			if (!(pixels ? syncPixels(cpu,m.bytes):sync(cpu,m.bytes))) return false;
		}
		const auto& pt=pool.object[L::Tables];
		return plan.image(pool,false) && sync(pt.cpu+(plan.root-pt.iova),plan.tables*4096);
	}
	// Commit only after codec status, STOP, cache visibility and entropy
	// writeback have been checked for this exact ticket.
	bool commit(const DecodeTicket& t,unsigned update,const Av1Table* av,const Vp9Table* vp)
	{
		if (!verify(t)) return false;
		const auto* p=parser.plan();
		const bool key=cdf ? !p->state.refs:!(p->state.picture[2]&1);
		if (!parser.retire(t,true,true,update,av,vp)) return false;
		if (key) for (auto& r:resident) r={};
		resident[plan.slot]=t;
		pending={};
		return true;
	}
	const Binding binding;
	const Policy policy;
	Av1Cdf* const cdf;
	Vp9Probabilities* const prob;
	Gen12TileProgram parser;
	void* job=nullptr;
	B::VerifyHcp verifyJob=nullptr;
	uint64_t stoppedSerial=0;
	bool jobActive=false;
	n150_media::VcsHcpLease link;
	n150_media::NativeVcsPark park;
	n150_media::VcsParkLease control{};
	B* backing=nullptr;
	Pool pool{};
	const uint8_t* blank=nullptr;
	unsigned blankBytes=0;
	Resources plan{},expected{};
	DecodeTicket resident[slots]{},pending{};
	bool enabled=false,reserved=false,closed=false,lost=false;
};
}
