// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_IRIS_ISSUER_H
#define RENKU_RUN002_NATIVE_IRIS_ISSUER_H
#include "NativeIrisControl.h"
#include "NativeRcsIrisMeasurements.h"
#ifdef N150_DESKTOP_LIVE_PORTS
#include <PCI.h>
#endif

namespace n150_copy {
// One qualification owner and one isolated file at a time. The two
// control opens per workload use separate validators and permanent cookies.
// Keep all original policy callbacks pinned through the final put.
class NativeIrisIssuer {
	using Checks=NativeRcsIrisMeasurements;
	// The production path holds the service mutex across peer sampling,
	// delegation and binding. The service serializes authorize, all file
	// callbacks, the return notification and the final module put.
	enum : uint32_t { Cold, Loaded, Measuring, Writing, Bound, Spent, Closed };
	bool enter(uint32_t from,uint32_t to)
	{
		return __atomic_compare_exchange_n(&fState,&from,to,false,
			__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
	}
	uint32_t state() const { return __atomic_load_n(&fState,__ATOMIC_ACQUIRE); }
	void leave(uint32_t to) { __atomic_store_n(&fState,to,__ATOMIC_RELEASE); }
public:
	NativeIrisIssuer()=default;
	NativeIrisIssuer(const NativeIrisIssuer&)=delete;
	NativeIrisIssuer& operator=(const NativeIrisIssuer&)=delete;
	bool qualify(uint64_t publisher,const uint8_t (&control)[65536])
	{
		if (!publisher || fPublisher || !iris_control::matches(control)) return false;
		memcpy(fCode,control,sizeof(fCode));
		if (!iris_control::matches(fCode)) return false;
		__atomic_store_n(&fPublisher,publisher,__ATOMIC_RELEASE);
		return true;
	}
	bool owns(uint64_t publisher,const RcsIrisProgram& program) const
	{
		return program.bytes==fCode && program.size==sizeof(fCode)
			&& publisher && publisher==fPublisher;
	}
	bool sample(NativeRcsPlatform& platform,uint64_t epoch)
	{
		if (!enter(Measuring,Writing)) return false;
		const bool ok=fChecks[fIndex].sample(platform,epoch);
		leave(Measuring);
		return ok;
	}
	template<class PCI>
	bool delegate(const Checks::Recipient& who,const PCI& pci,const Checks::Inventory& inventory,
		Checks::Isolated isolated,const RcsIrisPeerPolicy& permission)
	{
		if (!enter(Measuring,Writing)) return false;
		auto p=permission;
		// The same display epoch cannot become a different device. Each
		// new recipient must still pass every independent check.
		const bool same=!fIndex || (who.epoch==fPolicy.epoch && who.serial>fPolicy.serial
			&& Checks::matches(p.device,fPolicy.device) && p.timestampHz==fPolicy.timestampHz
			&& p.census.eu==fPolicy.census.eu && p.census.slices==fPolicy.census.slices
			&& p.census.dss==fPolicy.census.dss);
		const bool ok=same && who.publisher==fPublisher && !p.reference.bytes && !p.reference.size
			&& fChecks[fIndex].verify(who,pci,inventory,isolated,p);
		if (ok) fPolicy=p;
		leave(ok ? Bound:Measuring);
		return ok;
	}
#ifdef N150_DESKTOP_LIVE_PORTS
	using Client=Checks::Recipient;
	using Permit=bool (*)(const Client&);
	// Called once by the platform image while retaining this boot's
	// display. The pointed-to inventory outlives the issuer. No capture
	// uploaded by the client or values from a previous boot enter here.
	bool retainBoard(uint64_t e,const Qualified46d4& profile,const DmarLayout& layout,
		const NativeScanoutInfo& scan)
	{
		if (!e || fBoardEpoch || !actual46d4(profile,layout,scan)) return false;
		fBoardEpoch=e;
		fProfile=&profile;
		fLayout=&layout;
		fScan=&scan;
		return true;
	}
	// A refused measurement is terminal for this validator. Never retry
	// with a partly filled triple or a different owner. B_BUSY means an
	// uncertain return: retain the peer and stop the desktop owner.
	status_t measureAndDelegate(CandidateEngineOwner& owner,NativeRcsIrisPeer& peer,
		const Client& who,Permit allow)
	{
		const auto e=who.epoch;
		if (state()!=Measuring || !allow || !who.publisher || who.publisher!=fPublisher
			|| who.team<=0 || !who.serial || !e || e!=fBoardEpoch || !allow(who)
			|| peer.fOwner || peer.retained() || !peer.fPrevious.valid(e)
			|| peer.fPrevious.tag>2044 || peer.fPrevious.serial>UINT64_MAX-2
			|| owner.paused() || !owner.active(e)) return B_NOT_SUPPORTED;
		auto& slot=fSlots[fIndex];
		Topology46d4 topo{};
		if (slot.owner || !owner.topology(topo) || topo.epoch!=e || !topo.canStageRcs()
			|| !owner.ownIris(e,&peer.fDesktop,who.serial)) return B_NOT_SUPPORTED;
		slot={&owner,&peer.fDesktop,who,allow};
		const auto decline=[&]() {
			if (!enter(Measuring,Spent) || !owner.dropIris(e,slot.executor,who.serial))
				return B_BUSY;
			return B_NOT_SUPPORTED;
		};
		auto* page=owner.pausePeer(e,1);
		if (!page) return owner.paused() ? B_BUSY:decline();
		const auto lease=NativePeerSession::retainedRender(owner,page);
		pci_info pci{};
		// The private DRM adapter exposes one node, its own first render
		// minor. This is independent of the PCI function and the fd number.
		Checks::Inventory inventory{*fProfile,*fLayout,*fScan,topo,{},{},128};
		RcsClockSource before{},after{};
		auto& clock=fClock[fIndex];
		bool ok=owner.renderPci(e,pci) && owner.coldInventory(e,inventory.first,before)
			&& before.nominalHz(before) && inventory.first.valid()
			&& clock.open(lease,topo,&peer.fPrevious);
		if (ok) {
			for (unsigned i=0;i<3 && ok;++i) {
				if (i) lease.delay(lease.cookie,11000);
				ok=sample(clock,e);
			}
			ok=ok && owner.coldInventory(e,inventory.second,after);
			if (!clock.finish()) return B_BUSY;
		}
		if (clock.retained() || !owner.resumePeer(e,1) || owner.paused()) return B_BUSY;
		RcsIrisPeerPolicy p{};
		p.cookie=&slot;
		p.team=who.team;
		p.serial=who.serial;
		p.epoch=e;
		p.timestampHz=before.nominalHz(after);
		p.census=inventory.first;
		p.contextIsolation=slot.isolated(who);
		p.live=[](void* c,uint64_t epoch,uint32_t serial) {
			auto& s=*static_cast<Slot*>(c);
			return epoch==s.client.epoch && serial==s.client.serial && s.allow(s.client);
		};
		const auto check=[](void* c,const Client& w) { return static_cast<Slot*>(c)->isolated(w); };
		if (!ok || !p.timestampHz || !p.contextIsolation || !Checks::device(pci,inventory,p.device)
			|| !delegate(who,pci,inventory,check,p)) return decline();
		return B_OK;
	}
#endif
#ifdef N150_DESKTOP_LIVE_PORTS
	// Nothing was published. Spend the failed delegation without issuing
	// a successor. Release isolation only after an idle disconnect.
	bool abandonUnpublished(CandidateEngineOwner& owner,NativeRcsIrisPeer& peer,
		const Client& who)
	{
		auto& slot=fSlots[fIndex];
		if (slot.owner!=&owner || slot.executor!=&peer.fDesktop || peer.fOwner
			|| peer.retained() || !slot.isolated(who) || !enter(Bound,Spent)) return false;
		fChecks[fIndex].fLost=true;
		return owner.dropIris(who.epoch,slot.executor,who.serial);
	}
#endif
	// The canonical display service supplies this proof under its mutex,
	// after VFS removal, clean scrub, DPC completion and exact disconnect.
	// An expired permission never enables another sample or delegation.
	bool returned(uint64_t publisher,int32_t team,const RcsIrisReturn& proof)
	{
		if (state()!=Bound || publisher!=fPublisher || team!=fPolicy.team
			|| proof.epoch!=fPolicy.epoch || proof.serial!=fPolicy.serial
			|| !enter(Bound,Writing)) return false;
		// Preserve the two-file contract for already qualified external
		// fixtures. This boot's own provider allows two opens per workload.
		unsigned limit=2;
#ifdef N150_DESKTOP_LIVE_PORTS
		auto& slot=fSlots[fIndex];
		if (slot.owner) limit=kFiles;
#endif
		const bool next=fIndex+1<limit && proof.serial<UINT32_MAX;
		bool ok=fChecks[fIndex].retire(next ? &fChecks[fIndex+1]:nullptr);
#ifdef N150_DESKTOP_LIVE_PORTS
		if (ok && slot.owner) ok=slot.owner->dropIris(proof.epoch,slot.executor,proof.serial);
#endif
		const bool more=ok && next;
		if (more) ++fIndex;
		leave(more ? Measuring:Spent);
		return ok;
	}

	template<NativeIrisIssuer& Source>
	static constexpr RcsIrisAuthority table()
	{
		return {{RENKU_IRIS_AUTHORITY,0,ops<Source>},1,sizeof(RcsIrisAuthority),
			[](uint64_t publisher,RcsIrisProgram& out) {
				if (!publisher || publisher!=Source.fPublisher || !Source.enter(Loaded,Writing)) return false;
				out={Source.fCode,sizeof(Source.fCode)};
				Source.leave(Measuring);
				return true;
			},
			[](uint64_t publisher,int32_t team,uint64_t epoch,uint32_t serial,RcsIrisPeerPolicy& out) {
				if (Source.state()!=Bound) return false;
				const auto& p=Source.fPolicy;
				if (publisher!=Source.fPublisher || team!=p.team || epoch!=p.epoch
					|| serial!=p.serial || !p.live(p.cookie,epoch,serial)) return false;
				out=p;
				return true;
			}};
	}
private:
	template<NativeIrisIssuer& Source>
	static status_t ops(int32_t op,...)
	{
		if (op==B_MODULE_INIT) {
			if (!__atomic_load_n(&Source.fPublisher,__ATOMIC_ACQUIRE)) return B_ENTRY_NOT_FOUND;
			return Source.enter(Cold,Loaded) ? B_OK:B_BUSY;
		}
		if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
		const auto s=Source.state();
		if (s==Cold || s==Closed) return B_BAD_VALUE;
		if (s==Writing || !Source.enter(s,Closed)) return B_BUSY;
		// The consuming service joins DPC and drains the peer before put.
		Source.fChecks[Source.fIndex].fLost=true;
		Source.fPolicy={};
		memset(Source.fCode,0,sizeof(Source.fCode));
		return B_OK;
	}
#ifdef N150_DESKTOP_LIVE_PORTS
	// Separate permanent observations for two opens of each independent
	// compute, shared draw, shared texture, triangle, blend and depth workload.
	// The port still binds one client at a time, with no reuse on failure.
	static constexpr unsigned kFiles=2*6;
	struct Slot {
		CandidateEngineOwner* owner;
		void* executor;
		Client client;
		Permit allow;
		bool isolated(const Client& who) const {
			return who.publisher==client.publisher && who.epoch==client.epoch
				&& who.team==client.team && who.serial==client.serial
				&& owner->isolatedIris(who.epoch,executor,who.serial);
		}
	};
	uint64_t fBoardEpoch=0;
	const Qualified46d4* fProfile=nullptr;
	const DmarLayout* fLayout=nullptr;
	const NativeScanoutInfo* fScan=nullptr;
	Slot fSlots[kFiles]{};
	NativeRcsPlatform fClock[kFiles];
#else
	static constexpr unsigned kFiles=2;
#endif
	Checks fChecks[kFiles];
	RcsIrisPeerPolicy fPolicy{};
	uint64_t fPublisher=0;
	uint32_t fState=Cold;
	unsigned fIndex=0;
	uint8_t fCode[65536]{};
};
}
#endif
