// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <kernel.h>
#include <lock.h>
#include "CandidateBootProfile.h"
#include "CandidatePlatformContract.h"
#include "../owner/CandidateContractGate.h"

using namespace n150_copy;
namespace {
mutex sLock;
n150_platform_contract_info* sContract=nullptr;
Qualified46d4 sProfile{};
uint64_t sEpoch=0;
bool sRevoked=false;

bool own(uint64_t e)
{
	return e && e==sEpoch && sContract && !sRevoked && !gKernelShutdown;
}
bool holdFirmware(void*,uint64_t e,const DmarLayout& d,const NativeScanoutInfo& scan)
{
	mutex_lock(&sLock);
	const bool ok=e && !sEpoch && !sRevoked && !gKernelShutdown && sContract
		&& actual46d4(sProfile,d,scan) && sContract->retain(e,&sProfile)==B_OK;
	if (ok) sEpoch=e;
	mutex_unlock(&sLock);
	return ok;
}
bool stillHeld(void*,uint64_t e)
{
	mutex_lock(&sLock);
	const bool ok=own(e) && sContract->check(e);
	if (sEpoch && e==sEpoch && !ok) sRevoked=true;
	mutex_unlock(&sLock);
	return ok;
}
bool dropFirmware(void*,uint64_t e)
{
	mutex_lock(&sLock);
	// A refused or revoked contract is never silently released/reused.
	const bool ok=own(e) && sContract->check(e) && sContract->release(e)==B_OK;
	if (ok) sEpoch=0;
	else if (e && e==sEpoch) sRevoked=true;
	mutex_unlock(&sLock);
	return ok;
}
bool power(void* c,uint64_t e,DmaRange regs)
{
	return sameRange(regs,sProfile.bar0) && stillHeld(c,e);
}
Preflight inspect(void*,JobProof& p)
{
	mutex_lock(&sLock);
	const bool ok=own(sEpoch) && sContract->check(sEpoch);
	if (ok) {
		p={};
		p.lease={0x8086,sProfile.device,sProfile.subsystemVendor,sProfile.subsystemDevice,
			sProfile.revision,sEpoch};
		p.profile={0,UINT64_C(0x600000000000011d),0x22510,0x22514,0x22518,0x2251c,0x22550};
		p.allowed=sProfile.ggttAllowed;
		p.nativeColorFill=sProfile.layout==EngineLayout::AdlNGen12Lp;
	}
	mutex_unlock(&sLock);
	return ok ? Preflight::Ready : Preflight::NoOwner;
}
status_t qualified(CandidateBootProfile& out)
{
	out={};
	mutex_lock(&sLock);
	const auto check=[&]() -> status_t {
		if (sContract || gKernelShutdown) {
			if (sContract && sContract->latchFailure)
				sContract->latchFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,
					N150_FAIL_ROUTE_LEASE_LOST,B_BUSY);
			return B_BUSY;
		}
		n150_platform_contract_info* contract=nullptr;
		const status_t opened=get_module(RENKU_N150_PLATFORM_CONTRACT,
			reinterpret_cast<module_info**>(&contract));
		if (opened!=B_OK) return opened; // No provider exists to publish a v2 cause.
		if (!contract || !contract->latchFailure) {
			put_module(RENKU_N150_PLATFORM_CONTRACT);
			return B_NOT_SUPPORTED;
		}
		const auto fail=[&](status_t native,uint32_t code) {
			contract->latchFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,code,native);
			put_module(RENKU_N150_PLATFORM_CONTRACT);
			return native;
		};
		Qualified46d4 p{};
		NativeTranslatedHandoff translated{};
		if (!n150_candidate_contract_callbacks_complete(
				contract->describe!=nullptr,contract->retain!=nullptr,
				contract->check!=nullptr,contract->release!=nullptr,
				contract->translation!=nullptr,contract->diagnostics!=nullptr,
				contract->diagnosticsV2!=nullptr,contract->latchFailure!=nullptr))
			return fail(B_NOT_SUPPORTED,N150_FAIL_HANDOFF_INCOMPLETE);
		const status_t described=contract->describe(&p);
		if (described!=B_OK) return fail(described,N150_FAIL_PROFILE_MISMATCH);
		if (!valid46d4(p)) return fail(B_BAD_DATA,N150_FAIL_PROFILE_MISMATCH);
		const status_t translatedStatus=contract->translation(&translated);
		if (translatedStatus!=B_OK) return fail(translatedStatus,N150_FAIL_HANDOFF_INCOMPLETE);
		if (!translated.complete()) return fail(B_NOT_SUPPORTED,N150_FAIL_HANDOFF_INCOMPLETE);
		sContract=contract;
		sProfile=p;
		out.vtd={nullptr,holdFirmware,stillHeld,dropFirmware};
		out.translated=translated;
		out.power={nullptr,power};
		out.hardware={nullptr,stillHeld,stillHeld};
		// Select the Gen12LP encoders. Hardware access still requires
		// the retained owner, actual ACKs, cache policy and parked GT.
		const bool gen12=p.layout==EngineLayout::AdlNGen12Lp;
		out.context={p.device,p.revision,gen12,gen12,gen12,gen12,gen12};
		out.authority={nullptr,inspect,nullptr};
		out.registers=p.bar0;
		out.allowed=p.ggttAllowed;
		out.wake={p.device,p.revision,gen12};
		return B_OK;
	}();
	mutex_unlock(&sLock);
	return check;
}
status_t ops(int32 op,...)
{
	if (op==B_MODULE_INIT) { mutex_init(&sLock,"n150 46d4 profile"); return B_OK; }
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	if (sEpoch || sRevoked) return B_BUSY;
	if (sContract) put_module(RENKU_N150_PLATFORM_CONTRACT);
	sContract=nullptr; sProfile={};
	mutex_destroy(&sLock);
	return B_OK;
}
}
n150_candidate_boot_profile gN150VendorProfile={{RENKU_N150_BOOT_PROFILE,0,ops},qualified};
