// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_IRIS_ISSUER_H
#define RENKU_RUN002_NATIVE_IRIS_ISSUER_H
#include "NativeIrisControl.h"
#include "NativeRcsIrisMeasurements.h"

namespace n150_copy {
// One qualification owner, one independently isolated render client. The
// board owner retains every original policy callback through the final put.
// The reference is available before sealing. Neither that copy nor a PCI
// match alone supplies a worker. No references to a client GEM are kept.
class NativeIrisIssuer {
	using Checks=NativeRcsIrisMeasurements;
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
	bool sample(NativeRcsPlatform& platform,uint64_t epoch)
	{
		return fLoaded && fRead && !fBound && fChecks.sample(platform,epoch);
	}
	template<class PCI>
	bool delegate(const Checks::Recipient& who,const PCI& pci,const Checks::Inventory& inventory,
		Checks::Isolated isolated,const RcsIrisPeerPolicy& permission)
	{
		if (!fLoaded || !fRead || fBound || who.publisher!=fPublisher
			|| permission.reference.bytes || permission.reference.size) return false;
		auto p=permission;
		if (!fChecks.verify(who,pci,inventory,isolated,p)) return false;
		fPolicy=p;
		fBound=true;
		return true;
	}

	template<NativeIrisIssuer& Source>
	static constexpr RcsIrisAuthority table()
	{
		return {{RENKU_IRIS_AUTHORITY,0,ops<Source>},1,sizeof(RcsIrisAuthority),
			[](uint64_t publisher,RcsIrisProgram& out) {
				if (!Source.fLoaded || publisher!=Source.fPublisher || Source.fRead) return false;
				Source.fRead=true;
				out={Source.fCode,sizeof(Source.fCode)};
				return true;
			},
			[](uint64_t publisher,int32_t team,uint64_t epoch,uint32_t serial,RcsIrisPeerPolicy& out) {
				const auto& p=Source.fPolicy;
				if (!Source.fLoaded || !Source.fBound || publisher!=Source.fPublisher || team!=p.team
					|| epoch!=p.epoch || serial!=p.serial || !p.live(p.cookie,epoch,serial)) return false;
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
			if (Source.fLoaded || Source.fRead) return B_BUSY;
			Source.fLoaded=true;
			return B_OK;
		}
		if (op!=B_MODULE_UNINIT || !Source.fLoaded) return B_BAD_VALUE;
		// The consuming service joins DPC and drains the peer before put.
		Source.fLoaded=false;
		Source.fBound=false;
		Source.fRead=true;
		Source.fPolicy={};
		memset(Source.fCode,0,sizeof(Source.fCode));
		return B_OK;
	}
	Checks fChecks;
	RcsIrisPeerPolicy fPolicy{};
	uint64_t fPublisher=0;
	bool fLoaded=false,fRead=false,fBound=false;
	uint8_t fCode[65536]{};
};
}
#endif
