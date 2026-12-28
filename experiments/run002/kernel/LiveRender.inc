// SPDX-License-Identifier: MIT
// Same mutex, transaction, lifetime and output retention as the normal
// service. The boot caller holds the service module and the only owner.
// No second qualification or DMA epoch can be triggered by an ioctl.
namespace {
unsigned sLimit=0,sVerified=0;
bool sOutstanding=false;
struct LiveLock {
	LiveLock() { mutex_lock(&sLock); }
	~LiveLock() { mutex_unlock(&sLock); }
};
template<class Request>
JobStatus dispatchLive(CandidateEngineOwner& owner,unsigned ordinal,const Request& blt,
	const void* source,void* destination,RenderTimes& t)
{
	LiveLock lock;
	if (sFinished || sQuarantined || sOwner!=&owner || sLastStatus!=B_OK
		|| sOutstanding || ordinal!=sVerified+1 || ordinal>sLimit || gKernelShutdown)
		return JobStatus::Blocked;
	sOutstanding=true;
	t={};
	const auto state=sOutput.execute(blt,source,destination,[&](void* target) {
		return renderTransaction(owner,sClock,1,blt,source,target,
			[] { return system_time(); },[] { return gKernelShutdown; },
			[] { snooze(100); },&t);
	});
	if (state!=JobStatus::Verified) {
		sLastStatus=state==JobStatus::Mismatch ? B_BAD_DATA:B_NOT_ALLOWED;
		sQuarantined=state==JobStatus::Quarantine || state==JobStatus::CleanupPending
			|| state==JobStatus::PublicationUncertain;
	}
	return state;
}
}

namespace n150_copy {
status_t beginLiveRender(CandidateEngineOwner& owner,unsigned jobs)
{
	LiveLock lock;
	if (sOwner || sAttempted || sFinished || gKernelShutdown) return B_BUSY;
	sAttempted=true;
	if (!jobs || !owner.beginSeries(jobs)) {
		sFinished=true;
		return sLastStatus=B_NOT_ALLOWED;
	}
	sLimit=jobs;
	sOwner=&owner;
	sLastStatus=B_OK;
	return B_OK;
}
JobStatus runLiveRender(CandidateEngineOwner& owner,unsigned ordinal,const BltRequest& blt,
	const void* src,void* dst,RenderTimes& t)
{
	return dispatchLive(owner,ordinal,blt,src,dst,t);
}
JobStatus runLiveRender(CandidateEngineOwner& owner,unsigned ordinal,const BltBatch& blt,
	const void* src,void* dst,RenderTimes& t)
{
	return dispatchLive(owner,ordinal,blt,src,dst,t);
}
bool confirmLiveRender(CandidateEngineOwner& owner,unsigned ordinal,uint64_t readback)
{
	LiveLock lock;
	// Both backing buffers have matched the independent oracle. A late
	// receipt, changed tag or duplicate must never advance the series.
	if (sOwner!=&owner || sFinished || sQuarantined || sLastStatus!=B_OK || !sOutstanding
		|| gKernelShutdown || ordinal!=sVerified+1 || ordinal>sLimit
		|| owner.currentTag()!=ordinal || !owner.proofClock()
		|| readback<owner.proofClock() || !sClock.observe(readback)) return false;
	sOutstanding=false;
	++sVerified;
	return true;
}
status_t endLiveRender(CandidateEngineOwner& owner,bool retained,int32_t result)
{
	LiveLock lock;
	if (sFinished || sOwner!=&owner) return B_BAD_VALUE;
	sFinished=true;
	sQuarantined|=retained;
	if (sLastStatus==B_OK) sLastStatus=result;
	if (sLastStatus==B_OK && (sOutstanding || sVerified!=sLimit)) sLastStatus=B_BAD_DATA;
	if (!retained) {
		sOutput.clearAfterRetirement();
		sOwner=nullptr;
		sOutstanding=false;
	}
	return sQuarantined ? B_BUSY:sLastStatus;
}
}
