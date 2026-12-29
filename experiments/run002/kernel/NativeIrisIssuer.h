// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_IRIS_ISSUER_H
#define RENKU_RUN002_NATIVE_IRIS_ISSUER_H
#include "NativeIrisControl.h"
#include "NativeRcsIrisMeasurements.h"

namespace n150_copy {
// One qualification owner and one isolated file at a time. The two
// control opens use separate validators, each with a permanent cookie.
// Keep all original policy callbacks pinned through the final put.
class NativeIrisIssuer {
	using Checks=NativeRcsIrisMeasurements;
	// The measurement owner runs outside the display mutex. Publish a
	// complete policy only. The service serializes authorize, all file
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
	// The canonical display service supplies this proof under its mutex,
	// after VFS removal, clean scrub, DPC completion and exact disconnect.
	// An expired permission never enables another sample or delegation.
	bool returned(uint64_t publisher,int32_t team,const RcsIrisReturn& proof)
	{
		if (state()!=Bound || publisher!=fPublisher || team!=fPolicy.team
			|| proof.epoch!=fPolicy.epoch || proof.serial!=fPolicy.serial
			|| !enter(Bound,Writing)) return false;
		const bool ok=fChecks[fIndex].retire(fIndex ? nullptr:&fChecks[1]);
		const bool more=ok && !fIndex && proof.serial<UINT32_MAX;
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
	Checks fChecks[2];
	RcsIrisPeerPolicy fPolicy{};
	uint64_t fPublisher=0;
	uint32_t fState=Cold;
	unsigned fIndex=0;
	uint8_t fCode[65536]{};
};
}
#endif
