// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <kernel.h>
#include <lock.h>
#include "CandidateBootExercise.h"
#include "CandidateBootProfile.h"
#ifdef N150_M2_LIVE
#include "CandidateM2.h"
#include "RenderTransaction.h"
#ifdef N150_JOINED_LIVE
#include "LiveRender.h"
#endif
#endif
#include "CandidatePlatformContract.h"
#include "CandidateBootLifecycle.h"
#include "CandidateReportState.h"
#include "util/kernel_cpp.h"

using namespace n150_copy;
static_assert(uint32_t(JobStatus::Verified)==N150_EXEC_JOB_VERIFIED);
static_assert(uint32_t(JobStatus::Mismatch)==N150_EXEC_JOB_MISMATCH);
static_assert(uint32_t(JobStatus::Quarantine)==N150_EXEC_JOB_QUARANTINE);
static_assert(uint32_t(JobStatus::CleanupPending)==N150_EXEC_JOB_CLEANUP_PENDING);
static_assert(uint32_t(JobStatus::PublicationUncertain)==N150_EXEC_JOB_PUBLICATION_UNCERTAIN);
static_assert(uint32_t(Result::Passed)==N150_EXEC_DATA_PASSED);
namespace {
mutex sLock;
bool sTried=false,sPutLost=false;
n150_candidate_result sResult{};
struct PhaseTimes {
	uint64_t start=0,prepare=0,submit=0,poll=0,returned=0,proved=0;
	bool validProof(uint64_t stopped) const {
		// Retirement is measured before cleanup. Cleanup is ordered but
		// may finish beyond the proof deadline.
		return start && start<=prepare && prepare<=submit && submit<=poll
			&& poll<=proved && proved>submit && proved-submit<90000
			&& proved<=returned && returned<=stopped && stopped<=INT64_MAX;
	}
};
struct FinalTrace {
	PhaseTimes times{};
	PrepareDiagnostic prepare{};
	n150_platform_status_v4 platform{};
	n150_scanout_detail scanout{};
	bool havePlatform=false,haveV4=false,haveScanout=false,cleanupReported=false;
	status_t firstPut=B_OK,firstRead=B_OK;
	unsigned failedPuts=0;
	bool joined=false;
	n150_session_tag prefix{};
	n150_capture_session session{};
};
FinalTrace sTrace{};
unsigned sPending=0, sSealed=0;
n150_candidate_boot_profile* sProvider=nullptr;
CandidateEngineOwner* sOwner=nullptr;

// put_module consumes the caller's reference before uninit. Even an
// unexpected error is not permission to try the same reference again.
enum { kPutV4=1, kPutV3=2, kPutScanout=4, kPutLatch=8, kPutCleanup=16, kPutViewOwner=32,
	kPutProof=64, kPutProfile=128 };
bool checkDiagnosticPut(unsigned source,status_t status)
{
	if (status==B_OK) return true;
	if (!sTrace.failedPuts) sTrace.firstPut=status;
	sTrace.failedPuts|=source;
	sPutLost=true;
	return false;
}
void latchCandidateFailure(uint32_t stage,uint32_t code,int32_t nativeStatus,
	FinalTrace* refresh=nullptr)
{
	n150_platform_contract_info* contract=nullptr;
	if (get_module(RENKU_N150_PLATFORM_CONTRACT,
			reinterpret_cast<module_info**>(&contract))!=B_OK)
		return;
	if (contract && contract->latchFailure)
		contract->latchFailure(stage,code,nativeStatus);
	// A late failure invalidates the previously clean view. Only use the
	// provider's updated V2 while holding this independently acquired lease.
	// Legacy V2 rejects an ambiguous real INT32_MIN cleanup failure.
	bool valid=false;
	if (refresh && contract && contract->diagnosticsV2) {
		auto& v=refresh->platform.snapshot.snapshot;
		valid=contract->diagnosticsV2(&v)==B_OK && n150_valid_platform_status_v1(v.v1)
			&& n150_valid_platform_status_v2(v) && v.firstFailure;
		refresh->cleanupReported=v.cleanupStatus!=N150_NATIVE_STATUS_UNSET;
	}
	if (checkDiagnosticPut(kPutLatch,put_module(RENKU_N150_PLATFORM_CONTRACT)) && refresh)
		refresh->havePlatform=valid;
}
bool platformCleanupFailed()
{
	n150_platform_contract_info* contract=nullptr;
	if (get_module(RENKU_N150_PLATFORM_CONTRACT,
			reinterpret_cast<module_info**>(&contract))!=B_OK)
		return true; // An unavailable provider cannot confirm a clean release.
	n150_platform_status_v2 status{};
	const status_t result=contract && contract->diagnosticsV2
		? contract->diagnosticsV2(&status) : B_NOT_SUPPORTED;
	if (!checkDiagnosticPut(kPutCleanup,put_module(RENKU_N150_PLATFORM_CONTRACT)))
		return true;
	// In particular, legacy v2 refuses an ambiguous raw cleanup INT32_MIN.
	if (result!=B_OK || status.version!=2 || status.size!=sizeof(status)) return true;
	return status.cleanupStatus!=N150_NATIVE_STATUS_UNSET && status.cleanupStatus!=B_OK;
}

template<class Owner>
JobStatus verifyPair(Owner& owner,uint64_t client,Pattern p,Check& evidence,
	bool& submitted,PhaseTimes& times)
{
	times.prepare=uint64_t(system_time());
	owner.traceBoot(times.prepare);
	if (!times.start || times.prepare<times.start || times.prepare>INT64_MAX) {
		owner.rejectStart("prepare_clock",B_BAD_DATA);
		return JobStatus::Blocked;
	}
	auto r=owner.prepare(client,p);
	if (r!=JobStatus::Ready) return r;
	const uint64_t start=times.submit=uint64_t(system_time());
	const bool invalid=start<times.prepare || start>uint64_t(INT64_MAX)-90000;
	if (invalid || gKernelShutdown) {
		// Record the primary refusal before attempting to cancel. A failed
		// cancellation must retain its real status and ownership.
		owner.rejectStart(invalid ? "submit_clock":"shutdown",invalid ? B_BAD_DATA:B_NOT_ALLOWED);
		return owner.cancel(client);
	}
	r=owner.submit(client,start+90000,start);
	if (r!=JobStatus::Submitted) return r;
	submitted=true;
	uint64_t entry=times.poll=uint64_t(system_time());
	for (unsigned i=0;i<1000;++i) {
		r=owner.poll(evidence,&entry);
		if (r!=JobStatus::Pending && r!=JobStatus::Busy) return r;
		// Busy may return before CopyJob could check the supplied sample.
		// Never let a retry discard an expired or regressing observation.
		if (entry<start || entry>=start+90000 || i==999) break;
		snooze(100);
		const uint64_t next=uint64_t(system_time());
		if (next<entry) break;
		entry=next;
	}
	// The driver keeps custody of the command. Do not mask an unretired
	// pair as cancelled if the clock stopped advancing.
	return JobStatus::Quarantine;
}
#ifdef N150_M2_LIVE
// Sole boot client. These resident arrays never alias the panel, a caller
// allocation or DMA. Every row and all untouched bytes have an oracle.
#ifndef N150_JOINED_LIVE
RenderOutput sOutput;
#else
n150_render_service_info* sLiveService=nullptr;
bool sLiveBound=false;
#endif
#ifdef N150_TL17_LIVE
// Resident scratch. Do not put an ABI-sized 16-entry list on kernel stack.
BltBatch sPacked{};
#endif
uint8_t sSurface[2][kBacking],sExpected[2][kBacking];

JobStatus verifySeries(CandidateEngineOwner& owner,Check& evidence,
	bool& submitted,PhaseTimes& times)
{
#ifdef N150_JOINED_LIVE
	if (get_module(RENKU_N150_RENDER_SERVICE,reinterpret_cast<module_info**>(&sLiveService))!=B_OK)
		return JobStatus::Blocked;
	if (sLiveService!=&gN150RenderService || beginLiveRender(owner,kM2Jobs)!=B_OK)
		return JobStatus::Blocked;
	sLiveBound=true;
#else
	if (!owner.beginSeries(kM2Jobs)) return JobStatus::Blocked;
#endif
	for (unsigned j=0;j<2;++j)
		for (unsigned i=0;i<kBacking;++i)
			sSurface[j][i]=sExpected[j][i]=uint8_t(i*(j ? 19:7)+(j ? 3:1));
	TransitionClock clock;
	if (!clock.observe(times.start)) return JobStatus::Blocked;
	auto& d=gN150M2;
	for (unsigned i=0;i<kM2Jobs;++i) {
		const bool copy=i==1;
		const uint32_t color=i==0 ? 0xff932414u:0xff03a8e1u;
		const uint32_t offset=copy ? 608:288;
		const BltRequest request{1,copy ? 2u:1u,1,32,22,copy ? 256u:0u,256,
			copy ? 288u:0u,offset,copy ? uint32_t(kBacking):0u,kBacking,copy ? 0:color,0};
		const void* source=copy ? sSurface[0]:nullptr;
		auto& j=d.jobs[i];
		++d.attempted;
		// Never report the previous job's oracle on an incomplete attempt.
		d.pixels=0;
		j.start=uint64_t(system_time());
		if (!clock.observe(j.start)) return JobStatus::Blocked;
		if (!i) owner.traceBoot(j.start);
		RenderTimes t{};
		const auto execute=[&](const auto& commands,const void* from,void* to) {
#ifdef N150_JOINED_LIVE
			return runLiveRender(owner,i+1,commands,from,to,t);
#else
			return sOutput.execute(commands,from,to,
			[&](void* target) {
				return renderTransaction(owner,clock,1,commands,from,target,
					[] { return system_time(); },[] { return gKernelShutdown; },
					[] { snooze(100); },&t);
			});
#endif
		};
#ifdef N150_TL17_LIVE
		if (i==3) {
			sPacked.count=4;
			for (uint32_t n=0;n<4;++n) {
				const auto at=(1+8*n)*256+32;
				const bool move=n&1;
				sPacked.jobs[n]={1,move ? 2u:1u,1,32,6,move ? 256u:0u,256,
					move ? at:0u,at,move ? uint32_t(kBacking):0u,kBacking,
					move ? 0u:(n ? 0xff67e123u:0xff3271cau),0};
			}
		}
		const auto state=i==3 ? execute(sPacked,sSurface[0],sSurface[1]) :
#else
		const auto state=
#endif
			execute(request,source,sSurface[copy ? 1:0]);
		j.readback=uint64_t(system_time());
#ifdef __HAIKU__
		dprintf("tl17_poll job=%u polls=%u waits=%u wait_us=%llu\n",
			i+1,t.polls,t.waits,static_cast<unsigned long long>(t.waitUs));
#endif
		j.status=uint32_t(state);
		j.prepare=t.prepare;
		j.submit=t.submit;
		j.poll=t.poll;
		j.proof=t.proof;
		if (t.submit) {
			j.tag=owner.currentTag();
			owner.milestones(j.visible,j.descriptor,j.load);
		}
		if (t.submitted) ++d.submitted;
		if (t.proof) ++d.proved;
		// V1 is an atomic verdict on the terminal transaction. The M2
		// ledger preserves every earlier publication, including a partial series.
		submitted=t.submitted;
		times.prepare=j.prepare;
		times.submit=j.submit;
		times.poll=j.poll;
		j.returned=j.readback;
		if (state!=JobStatus::Verified) return state;
		if (!clock.observe(j.readback)) return JobStatus::Quarantine;
#ifdef N150_TL17_LIVE
		if (i==3) {
			// Independent oracle for all four regions, including unchanged
			// bytes outside x=8..39 and the two-row gaps between regions.
			for (unsigned row=1;row<=30;++row) {
				if ((row-1)%8>=6) continue;
				const uint32_t fill=row<8 ? 0xff3271cau:0xff67e123u;
				const unsigned at=row*256+32;
				if ((row>=9 && row<=14) || row>=25)
					memcpy(sExpected[1]+at,sExpected[0]+at,128);
				else for (unsigned x=0;x<128;x+=4)
					memcpy(sExpected[1]+at+x,&fill,4);
			}
		} else
#endif
		for (unsigned y=0;y<22;++y) {
			const auto p=y*256;
			if (copy) memcpy(sExpected[1]+offset+p,sExpected[0]+288+p,128);
			else for (unsigned x=0;x<32;++x)
				memcpy(sExpected[0]+offset+p+4*x,&color,4);
		}
		for (unsigned k=0;k<2;++k)
			if (!memcmp(sSurface[k],sExpected[k],kBacking)) d.pixels|=1u<<k;
		if (d.pixels!=3) {
			j.status=uint32_t(JobStatus::Mismatch);
			return JobStatus::Mismatch;
		}
#ifdef N150_JOINED_LIVE
		if (!confirmLiveRender(owner,i+1,j.readback)) return JobStatus::Quarantine;
#endif
		++d.verified;
		j.returned=uint64_t(system_time());
		if (!clock.observe(j.returned)) return JobStatus::Quarantine;
	}
	if (!n150_complete_m2(d)) return JobStatus::Quarantine;
	evidence={Result::Passed,0,0,Result::Passed};
	return JobStatus::Verified;
}
#endif
// No exercise lock here. Each provider copies its saved state under its
// own mutex. Never borrow CandidateVendorProfile's sContract after release.
void captureFinal(FinalTrace& t,n150_candidate_result& result)
{
	// Profile and clean-proof failures were already latched before
	// capture. A fresh V4 obtained afterwards describes that failure.
	// Only a new loss during capture invalidates this newer snapshot.
	const unsigned settled=t.failedPuts & (kPutProfile|kPutProof);
	auto& x=t.platform;
	auto& v3=x.snapshot;
	auto read=[&](status_t status,bool valid) {
		if (status==B_OK && valid) return true;
		if (!t.firstRead) t.firstRead=status==B_OK ? B_BAD_DATA : status;
		return false;
	};
	n150_platform_report_v4_info* v4=nullptr;
	const auto opened=get_module(RENKU_N150_PLATFORM_REPORT_V4,reinterpret_cast<module_info**>(&v4));
	if (opened==B_OK) {
		const auto status=v4 && v4->snapshot ? v4->snapshot(&x) : B_NOT_SUPPORTED;
		t.haveV4=read(status,n150_valid_platform_status_v4(x));
		if (!checkDiagnosticPut(kPutV4,put_module(RENKU_N150_PLATFORM_REPORT_V4)))
			t.haveV4=false;
	} else if (opened!=B_ENTRY_NOT_FOUND && opened!=B_NOT_SUPPORTED)
		read(opened,false);
	// An absent optional V4 can fall back to V3. A malformed V4 or failed
	// release is still an error, even if a separate V3 is readable.
	t.havePlatform=t.haveV4;
	if (!t.havePlatform) {
		v3={};
		n150_platform_report_info* prior=nullptr;
		const auto got=get_module(RENKU_N150_PLATFORM_REPORT_V3,reinterpret_cast<module_info**>(&prior));
		if (got==B_OK) {
			const auto status=prior && prior->snapshot ? prior->snapshot(&v3) : B_NOT_SUPPORTED;
			t.havePlatform=read(status,n150_valid_platform_status_v3(v3));
			if (!checkDiagnosticPut(kPutV3,put_module(RENKU_N150_PLATFORM_REPORT_V3)))
				t.havePlatform=false;
		} else read(got,false);
	}
	t.cleanupReported=t.havePlatform && v3.cleanupReported;
	n150_platform_contract_info* c=nullptr;
	auto& detail=t.scanout;
	const auto got=get_module(RENKU_N150_PLATFORM_CONTRACT,reinterpret_cast<module_info**>(&c));
	if (got==B_OK) {
		const auto status=c && c->scanoutDetail ? c->scanoutDetail(&detail) : B_NOT_SUPPORTED;
		t.haveScanout=read(status,status==B_OK && detail.version==1 && detail.size==sizeof(detail)
			&& !detail.reserved && detail.cause<=6
			&& (result.outcome!=N150_HARDWARE_PASSED || !detail.cause)
			&& (!t.haveV4 || n150_valid_scanout_detail(detail,result,x)));
		// The loader does not forward reportOps(UNINIT)'s return value.
		// Check the owner again after both view releases, before certifying.
		if (!result.teardown) {
			n150_platform_status_v2 now{};
			const auto rc=c && c->diagnosticsV2 ? c->diagnosticsV2(&now) : B_NOT_SUPPORTED;
			if (rc==B_BAD_DATA) {
				// An ambiguous V2 cleanup (e.g. actual INT32_MIN) cannot
				// prove ownership was returned. Do not invent its value.
				read(rc,false);
				checkDiagnosticPut(kPutViewOwner,rc);
			} else if (rc==B_OK && now.cleanupStatus!=N150_NATIVE_STATUS_UNSET && now.cleanupStatus!=B_OK)
				checkDiagnosticPut(kPutViewOwner,now.cleanupStatus);
			else if (result.outcome==N150_HARDWARE_PASSED && !t.failedPuts)
				read(rc,t.havePlatform && n150_candidate_clean_return(now)
					&& n150_same_platform_status_v2(v3.snapshot,now));
		}
		if (!checkDiagnosticPut(kPutScanout,put_module(RENKU_N150_PLATFORM_CONTRACT)))
			t.haveScanout=false;
	} else read(got,false);
	if (result.outcome==N150_HARDWARE_PASSED && t.havePlatform && !t.firstRead && !t.failedPuts) {
		auto& v=v3.snapshot;
		read(B_OK,t.haveScanout && !detail.cause && n150_merge_candidate_report(v,result,t.cleanupReported)
			&& (!t.haveV4 || n150_validate_candidate_report_v4(result,v.v1,x)));
	}
	if (t.failedPuts!=settled || (result.outcome==N150_HARDWARE_PASSED && t.firstRead)) {
		// A failed get, snapshot or put must never turn into a terminal
		// confirmation. Keep the two job verdicts and the first platform
		// error. Never merge pre-failure cache/cleanup data as a new proof.
		t.haveV4=t.havePlatform=false;
		if (!t.failedPuts)
			latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_HANDOFF_INCOMPLETE,t.firstRead,&t);
		if (t.failedPuts) {
			result.outcome=N150_QUARANTINED;
			if (!result.teardown) result.teardown=B_BUSY;
			latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_PLATFORM_RELEASE_FAILED,t.firstPut,&t);
		} else result.outcome=N150_FAILED;
	}
}

status_t traceOps(int32 op,...)
{
	return op==B_MODULE_INIT || op==B_MODULE_UNINIT ? B_OK:B_BAD_VALUE;
}
void emitFinal()
{
	// A zero pending flag is safe even if the exercise was never loaded.
	// Once pending, both objects are immutable in the B_KEEP_LOADED image.
	if (!__atomic_exchange_n(&sPending,0u,__ATOMIC_ACQUIRE)) return;
	const auto& r=sResult;
	const auto& t=sTrace;
	const auto& p=t.prepare;
	const auto& g=p.window;
	const char* prefix=t.prefix;
	const bool tagged=prefix[0]!=0;
	const char* end=tagged ? " end":"";
	dprintf("%sn150_final outcome=%u startup=%d teardown=%d elapsed_us=%llu submitted=%u "
		"verified=%u copy=%u/%u fill=%u/%u%s\n",prefix,unsigned(r.outcome),int(r.startup),int(r.teardown),
		static_cast<unsigned long long>(r.elapsedUs),unsigned(r.submitted),unsigned(r.verified),
		unsigned(r.copy),unsigned(r.copyResult),unsigned(r.fill),unsigned(r.fillResult),end);
	dprintf("%sn150_prepare reason=%s preflight=%s ggtt=%s checked=%u zero=%u occupied=%u "
		"unstable=%u unavailable=%u longest=%u metadata=%u%s\n",prefix,p.reason ? p.reason:"not_run",
		p.preflight,g.name(),unsigned(g.checked),unsigned(g.zero),unsigned(g.occupied),
		unsigned(g.unstable),unsigned(g.unavailable),unsigned(g.longest),unsigned(g.metadata),end);
	const auto& x=t.platform;
	if (t.havePlatform) {
		const auto& v=x.snapshot.snapshot;
		const bool reported=t.cleanupReported;
		const bool joined=t.joined;
		dprintf("%sn150_platform_final first=%s stage=%s native=%d phase=%s dma=%s picture=%u%s\n",prefix,
			n150_failure_name(v.firstFailure),n150_failure_stage_name(v.failureStage),
			int(v.nativeStatus),n150_phase_name(v.v1.phase),n150_dma_transition_name(v.dmaTransition),
			unsigned(v.v1.picture),end);
		if (reported) dprintf("%sn150_cleanup_final cleanupReported=1 status=%d%s\n",prefix,int(v.cleanupStatus),end);
		else dprintf("%sn150_cleanup_final cleanupReported=0 status=unavailable%s\n",prefix,end);
		dprintf("%sn150_execution_final merged=%u gpu=%s verification=%s%s\n",prefix,unsigned(joined),
			joined ? n150_gpu_submission_name(v.gpuSubmission):"unavailable",
			joined ? n150_verification_name(v.verification):"unavailable",end);
	} else {
		dprintf("%sn150_platform_final unavailable=1%s\n",prefix,end);
		dprintf("%sn150_cleanup_final cleanupReported=unavailable status=unavailable%s\n",prefix,end);
		dprintf("%sn150_execution_final merged=0 gpu=unavailable verification=unavailable%s\n",prefix,end);
	}
	if (t.haveV4)
		dprintf("%sn150_cache_final v4=1 valid_flags=%08x reason=%s stage=%s%s\n",prefix,unsigned(x.cache.validFlags),
			cachePolicyReasonName(x.cache.reason),cachePolicyStageName(x.cache.stage),end);
	else dprintf("%sn150_cache_final v4=unavailable%s\n",prefix,end);
	if (t.haveScanout) dprintf("%sn150_scanout_final cause=%u%s\n",prefix,unsigned(t.scanout.cause),end);
	else dprintf("%sn150_scanout_final cause=unavailable%s\n",prefix,end);
	// The deferred emitter runs after the panel lock is released, even
	// when clone_ready() remains false. It never consults live MMIO.
#ifdef N150_TRACE_BUILD
	// Describe the expected frames independently of the lossy cold/CSB
	// pair. Neither an unobserved pointer nor a missing log implies zero.
	if (tagged) {
		const auto& obs=p.reset;
		dprintf("%sn150_origin tl=15 build=" N150_TRACE_BUILD " sample=%u "
			"park=%02x%x%x%04x%08x%04x gt=%u%02u%08x ctl=%u%02u%08x end\n",prefix,
			!(p.coldSnapshot&(1u<<16)) ? 0u : (p.csb.seed==CsbSamples::none ? 1u:2u),
			unsigned(obs.valid),unsigned(obs.ctl1),unsigned(obs.ctl2),unsigned(obs.resetCsb),
			unsigned(obs.postMask),unsigned(obs.modeCsb),
			unsigned(p.gt.kind),unsigned(p.gt.phase),unsigned(p.gt.raw),
			unsigned(p.ctl.kind),unsigned(p.ctl.phase),unsigned(p.ctl.raw));
	}
#endif
	if (tagged)
		dprintf("%sn150_submission " N150_SUBMISSION_FIELDS " end\n",
			prefix,N150_SUBMISSION_VALUES(p.submission));
	if (tagged && (p.coldSnapshot&(1u<<16))) {
		const unsigned v=unsigned(p.coldSnapshot);
		const auto& c=p.csb;
		const bool seeded=c.seed!=CsbSamples::none;
		dprintf("%sn150_cold csb_lo=%u csb_hi=%u eq_invalid=%u mask_all=%u reset=%u%s end\n",
			prefix,v&255u,(v>>8)&255u,(v>>17)&1u,(v>>18)&1u,(v>>20)&15u,seeded ? " v=15":"");
		if (seeded)
			dprintf("%sn150_csb raw=%u seed=%u bind=%u load=%u done=%u tail=%u stop=%u exit=%u mask=%u end\n",
				prefix,v&65535u,unsigned(c.seed),unsigned(c.bind),unsigned(c.load),unsigned(c.done),
				unsigned(c.tail),unsigned(c.stop),unsigned(c.exit),unsigned(c.mask));
	}
	const auto& m=t.times;
	dprintf("%sn150_timing start_us=%llu prepare_us=%llu submit_us=%llu poll_us=%llu "
		"return_us=%llu budget_us=90000%s\n",prefix,static_cast<unsigned long long>(m.start),
		static_cast<unsigned long long>(m.prepare),static_cast<unsigned long long>(m.submit),
		static_cast<unsigned long long>(m.poll),static_cast<unsigned long long>(m.returned),end);
	if (tagged && r.outcome==N150_HARDWARE_PASSED) {
		const auto& receipt=p.receipt;
		dprintf("%sn150_proof load=%u restored=%u index=%u limit=%u proved_us=%llu end\n",
			prefix,receipt.loads,receipt.restored,receipt.index,receipt.limit,
			static_cast<unsigned long long>(m.proved));
	}
	if (t.firstRead || t.failedPuts)
		dprintf("%sn150_capture read=%d put=%d failed_puts=%02x%s\n",prefix,
			int(t.firstRead),int(t.firstPut),t.failedPuts,end);
	const auto& w=p.windows;
	// Indices are in 1..511. Do not log addresses or PTE contents.
	const auto index=[](unsigned id,char (&out)[4]) -> const char* {
		if (!id || id>511) return "none";
		unsigned i=3;
		out[i]=0;
		do { out[--i]=char('0'+id%10); id/=10; } while (id);
		return out+i;
	};
	char a[4],b[4];
	dprintf("%sn150_windows allowed=%u tried=%u first=%s selected=%s skip=%s reserve=%s%s\n",prefix,
		w.allowed,w.tried,index(w.first,a),index(w.selected,b),w.skip,w.reserve,end);
	if (!tagged) return; // Untagged history can never complete a live capture.
	const auto& a4=w.scan;
    const bool scanned=a4.zero || a4.invalid || a4.present || a4.unstable || a4.unavailable;
    dprintf("%sn150_grant source=%s allocation=%s inventory=%u eligible=%u pages=%u ranges=%u%s end\n",
        prefix,w.source,w.allocation,w.inventory,w.eligible,w.pages,w.ranges,scanned ? " v=4":"");
    if (scanned) {
        dprintf("%sn150_scan4 z=%u np=%u p=%u guard=%u deny=%u same=%u run=%u free=%u span=%u "
            "saved=%u change=%u miss=%u last=%u tail=%u end\n",prefix,
            a4.zero,a4.invalid,a4.present,a4.guard,a4.excluded,a4.repeated,a4.maxRepeat,
            a4.finalFree,a4.finalSpan,a4.replaced,a4.unstable,a4.unavailable,a4.finalZero,a4.guardZero);
    }
	for (unsigned i=0;i<w.ranges && i<sizeof(w.observations)/sizeof(w.observations[0]);i++) {
		const auto& entry=w.observations[i];
		const auto& stats=entry.stats;
		dprintf("%sn150_range ordinal=%u index=%u ggtt=%s checked=%u zero=%u occupied=%u "
			"unstable=%u unavailable=%u longest=%u metadata=%u end\n",prefix,i+1,entry.index,
			stats.name(),unsigned(stats.checked),unsigned(stats.zero),unsigned(stats.occupied),
			unsigned(stats.unstable),unsigned(stats.unavailable),unsigned(stats.longest),
			unsigned(stats.metadata));
	}
}

status_t launch()
{
	mutex_lock(&sLock);
	if (sTried || gKernelShutdown) {
		mutex_unlock(&sLock);
		return B_NOT_ALLOWED;
	}
	sTried=true;
	sResult.outcome=N150_RUNNING;
	mutex_unlock(&sLock);
	n150_candidate_result result{};
	result.version=RENKU_N150_BOOT_RESULT_VERSION;
	result.size=sizeof(result);
	auto& prepare=sTrace.prepare;
	bool blocked=false,retained=false;
	result.copy=result.fill=uint32_t(JobStatus::Blocked);
	result.copyResult=result.fillResult=uint32_t(Result::BadInput);
	// The resident module owns the one-shot latch. A direct caller cannot
	// start with a missing or changed boot ID, even without the publisher.
	if (!n150_session_matches(sTrace.prefix)) {
		result.startup=B_BAD_DATA;
		result.outcome=N150_BLOCKED;
		mutex_lock(&sLock);
		sResult=result;
		mutex_unlock(&sLock);
		dprintf("n150_session_refused stage=launch reason=invalid_or_changed\n");
		return result.startup;
	}
#if defined(N150_TL17_LIVE) && defined(N150_TRACE_BUILD)
	char metricId[33];
	n150_session_hex(sTrace.session,metricId);
	dprintf("tl17_scope begin build=" N150_TRACE_BUILD " session=%s\n",metricId);
#endif
	const uint64_t started=sTrace.times.start=uint64_t(system_time());
	CandidateBootProfile profile{};
	result.startup=started && started<=uint64_t(INT64_MAX)
		? get_module(RENKU_N150_BOOT_PROFILE,reinterpret_cast<module_info**>(&sProvider)):B_BAD_DATA;
	if (result.startup==B_OK) result.startup=sProvider->qualified(profile);
	if (result.startup==B_OK && !n150_session_matches(sTrace.prefix)) {
		dprintf("n150_session_refused stage=profile reason=invalid_or_changed\n");
		result.startup=B_BAD_DATA;
	}
	auto* const timeline=profile.translated.cookie;
	if (result.startup==B_OK && (!timeline || timeline!=profile.power.cookie
		|| !timeline->observe(started))) result.startup=B_BAD_DATA;
	uint64_t lastOwnerTime=started;
	bool badReturnClock=false;
	blocked=result.startup!=B_OK;
	if (result.startup!=B_OK) {
		// Provider-specific first cause, when present, remains immutable.
		latchCandidateFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,
			N150_FAIL_HANDOFF_INCOMPLETE,result.startup);
		retained=platformCleanupFailed();
	}
	if (result.startup==B_OK) {
		sOwner=new(std::nothrow) CandidateEngineOwner(profile.vtd,profile.power,profile.hardware,
			profile.context,profile.authority,profile.translated);
		if (!sOwner) {
			result.startup=B_NO_MEMORY;
			latchCandidateFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,
				N150_FAIL_PROFILE_INCOMPLETE,B_NO_MEMORY);
		} else {
			result.startup=sOwner->start(profile.registers,profile.allowed,profile.wake);
		}
		blocked=result.startup==B_NOT_ALLOWED || result.startup==B_NOT_SUPPORTED
			|| result.startup==B_BAD_DATA;
		if (result.startup!=B_OK) {
			// Catch owner-level refusals that occur before NativeCopySession
			// can invoke its own first-failure callback. An earlier, more
			// precise provider/session cause remains immutable.
			latchCandidateFailure(N150_FAIL_STAGE_ACQUIRE_PROFILE,
				result.startup==B_NOT_ALLOWED ? N150_FAIL_ROUTE_LEASE_LOST
					: N150_FAIL_PROFILE_MISMATCH,result.startup);
			retained=platformCleanupFailed();
		}
	}
	if (result.startup==B_OK) {
		Check evidence{Result::BadInput,0,0};
		bool submitted=false;
#ifdef N150_M2_LIVE
		const auto pair=verifySeries(*sOwner,evidence,submitted,sTrace.times);
		const auto grant=confirmSeriesGrant;
#else
		const auto pair=verifyPair(*sOwner,1,{false,0x71a4d639,true,true},evidence,submitted,sTrace.times);
		const auto grant=confirmBootGrant;
#endif
		sTrace.times.returned=uint64_t(system_time());
		sTrace.times.proved=sOwner->proofClock();
		badReturnClock=!timeline->observe(sTrace.times.returned);
		if (pair==JobStatus::Verified && (badReturnClock || !sTrace.times.validProof(sTrace.times.returned))) {
			latchCandidateFailure(N150_FAIL_STAGE_GPU_VERIFICATION,
				N150_FAIL_HANDOFF_INCOMPLETE,B_BAD_DATA);
		}
		sOwner->diagnostic(prepare);
		// No missing selected index or page count can skip the proof.
		if (pair==JobStatus::Verified && (!submitted || !grant(prepare))) {
			latchCandidateFailure(N150_FAIL_STAGE_GPU_VERIFICATION,
				N150_FAIL_HANDOFF_INCOMPLETE,B_BAD_DATA);
			sTrace.firstRead=B_BAD_DATA;
		}
		if (!prepare.reason) {
			prepare.reason=pair==JobStatus::PublicationUncertain ? "publication_uncertain"
				: pair==JobStatus::Cancelled ? "submit_cancelled"
				: pair==JobStatus::Busy ? "busy"
				: submitted ? "ready":"unclassified";
		}
		blocked=pair==JobStatus::Blocked;
		retained=pair==JobStatus::Quarantine || pair==JobStatus::PublicationUncertain;
		if (submitted) result.submitted=N150_EXEC_BOTH;
		if (pair==JobStatus::PublicationUncertain) {
			latchCandidateFailure(N150_FAIL_STAGE_DMA_TRANSITION,
				N150_FAIL_GPU_SUBMISSION_UNCERTAIN,B_BUSY);
		} else if (pair==JobStatus::Quarantine && submitted) {
			latchCandidateFailure(N150_FAIL_STAGE_DMA_TRANSITION,
				N150_FAIL_GPU_RETIREMENT_UNCERTAIN,B_BUSY);
		} else if (pair==JobStatus::Quarantine) {
			latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,
				N150_FAIL_CLEANUP_FAILED,B_BUSY);
		} else if (pair==JobStatus::Mismatch) {
			latchCandidateFailure(N150_FAIL_STAGE_GPU_VERIFICATION,
				N150_FAIL_GPU_DATA_MISMATCH,B_BAD_DATA);
		} else if (pair==JobStatus::Blocked || pair==JobStatus::StageFailed) {
			// A typed native/prepare failure was already latched before unwind.
			// Never infer a cache refusal from the shared job status.
			latchCandidateFailure(pair==JobStatus::Blocked ? N150_FAIL_STAGE_ACQUIRE_PROFILE
				: N150_FAIL_STAGE_DMA_TRANSITION,pair==JobStatus::Blocked
				? N150_FAIL_PROFILE_MISMATCH:N150_FAIL_REGISTER_TRANSITION_REFUSED,B_NOT_ALLOWED);
		} else if (pair==JobStatus::CleanupPending) {
			latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,
				N150_FAIL_CLEANUP_FAILED,B_BUSY);
		} else if (pair==JobStatus::Cancelled) {
			latchCandidateFailure(N150_FAIL_STAGE_DMA_TRANSITION,
				N150_FAIL_ROUTE_LEASE_LOST,B_NOT_ALLOWED);
		} else if (pair==JobStatus::Busy || pair==JobStatus::Exhausted) {
			latchCandidateFailure(N150_FAIL_STAGE_ACQUIRE_LEASE,
				N150_FAIL_LEASE_BUSY,B_BUSY);
		}
		result.copy=result.fill=uint32_t(pair);
		result.copyResult=uint32_t(evidence.result);
		result.fillResult=uint32_t(evidence.fillResult);
		// Only interpret component checks after proven retirement and cleanup.
		if (submitted && (pair==JobStatus::Verified || pair==JobStatus::Mismatch)) {
			result.copy=uint32_t(evidence.result==Result::Passed ? JobStatus::Verified : JobStatus::Mismatch);
			result.fill=uint32_t(evidence.fillResult==Result::Passed ? JobStatus::Verified : JobStatus::Mismatch);
			if (evidence.result==Result::Passed) result.verified|=N150_EXEC_COPY;
			if (evidence.fillResult==Result::Passed) result.verified|=N150_EXEC_FILL;
		}
	}
	if (sOwner) {
		const status_t localClose=sOwner->close();
		// Copy the terminal return observations before dropping this owner.
		// Keep the prepare verdict selected above, including the fallback
		// strings used for a cancelled or uncertain publication.
		const char* reason=prepare.reason;
		sOwner->diagnostic(prepare);
		if (reason) prepare.reason=reason;
		// The platform may be unpinned below. Never keep its pointer.
		lastOwnerTime=timeline->last();
		if (prepare.windows.selected)
			prepare.windows.reserve=localClose==B_OK ? "released":"retained";
		result.teardown=n150_candidate_close_status(localClose,retained,B_BUSY);
		retained=result.teardown!=B_OK;
	} else {
		result.teardown=retained ? B_BUSY : B_OK;
	}
#ifdef N150_JOINED_LIVE
	status_t serviceResult=B_NOT_ALLOWED;
	if (sLiveBound) {
		serviceResult=endLiveRender(*sOwner,retained,result.verified==N150_EXEC_BOTH ? B_OK:B_BAD_DATA);
		if (serviceResult!=B_OK && result.verified==N150_EXEC_BOTH) {
			result.verified=0;
			latchCandidateFailure(N150_FAIL_STAGE_GPU_VERIFICATION,
				N150_FAIL_HANDOFF_INCOMPLETE,serviceResult);
		}
	}
	if (sLiveService && !retained) {
		sLiveService=nullptr;
		if (put_module(RENKU_N150_RENDER_SERVICE)!=B_OK) {
			sPutLost=retained=true;
			result.teardown=B_BUSY;
			latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_CLEANUP_FAILED,B_BUSY);
		}
	}
	dprintf("tl17_service build=" N150_TRACE_BUILD " session=%s bound=%u verified=%u rc=%d retained=%u desktop=BLOCKED end\n",
		metricId,unsigned(sLiveBound),gN150M2.verified,int(serviceResult),unsigned(retained));
#endif
	if (n150_candidate_release_handles(result.teardown)) {
		delete sOwner; sOwner=nullptr;
		if (sProvider) {
			const auto put=put_module(RENKU_N150_BOOT_PROFILE);
			if (checkDiagnosticPut(kPutProfile,put)) sProvider=nullptr;
			else {
				retained=true;
				result.teardown=B_BUSY;
				latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_PLATFORM_RELEASE_FAILED,put);
			}
		}
	}
	// A quarantined module stays resident even after the display closes.
	const uint64_t stopped=uint64_t(system_time());
	const bool badProof=result.verified==N150_EXEC_BOTH
		&& (badReturnClock || stopped<lastOwnerTime || !sTrace.times.validProof(stopped));
	if (badProof)
		latchCandidateFailure(N150_FAIL_STAGE_GPU_VERIFICATION,
			N150_FAIL_HANDOFF_INCOMPLETE,B_BAD_DATA);
	result.elapsedUs=!badProof && started && stopped<=INT64_MAX && stopped>=started
		? stopped-started : 0;
	result.outcome=n150_finish_outcome(result,blocked,retained);
	if (result.outcome==N150_HARDWARE_PASSED && (!n150_complete_submission(prepare.submission)
		|| !prepare.gt.complete(prepare.submission.closedLegacy())
		|| !prepare.ctl.complete(prepare.submission.closedLegacy()))) {
		latchCandidateFailure(N150_FAIL_STAGE_GPU_VERIFICATION,
			N150_FAIL_HANDOFF_INCOMPLETE,B_BAD_DATA);
		sTrace.firstRead=B_BAD_DATA;
	}
	if (result.outcome==N150_HARDWARE_PASSED && (badProof || sTrace.firstRead))
		result.outcome=N150_FAILED;
	// Both jobs may have retired before an emergency or the last panel
	// comparison. Only the complete release proof can certify both bits.
	if (result.outcome==N150_HARDWARE_PASSED) {
		n150_platform_contract_info* c=nullptr;
		n150_platform_status_v2 proof{};
		bool clean=false;
		if (get_module(RENKU_N150_PLATFORM_CONTRACT,reinterpret_cast<module_info**>(&c))==B_OK) {
			clean=c && c->diagnosticsV2 && c->diagnosticsV2(&proof)==B_OK
				&& n150_candidate_clean_return(proof);
			const auto put=put_module(RENKU_N150_PLATFORM_CONTRACT);
			if (!checkDiagnosticPut(kPutProof,put)) {
				result.outcome=N150_QUARANTINED;
				result.teardown=B_BUSY;
				latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_PLATFORM_RELEASE_FAILED,put);
			}
		}
		if (!clean && !sPutLost) {
			result.outcome=N150_FAILED;
			latchCandidateFailure(N150_FAIL_STAGE_DMA_RESTORE,
				N150_FAIL_SCANOUT_REVALIDATION,B_BAD_DATA);
		}
	}
	if (result.outcome==N150_HARDWARE_PASSED && !n150_session_matches(sTrace.prefix)) {
		dprintf("n150_session_refused stage=final reason=invalid_or_changed\n");
		result.outcome=N150_FAILED;
		latchCandidateFailure(N150_FAIL_STAGE_CLEANUP,N150_FAIL_HANDOFF_INCOMPLETE,B_BAD_DATA);
	}
	// Only the winning launch writes this storage, before publishing
	// the terminal ledger. Never keep an owner or a provider pointer.
	captureFinal(sTrace,result);
#if defined(N150_TL17_LIVE) && defined(N150_TRACE_BUILD)
	dprintf("tl17_scope end build=" N150_TRACE_BUILD " session=%s elapsed_us=%llu\n",
		metricId,static_cast<unsigned long long>(result.elapsedUs));
#endif
	// An invalid final proof cannot certify an end-to-end pass. Wait
	// until all references are settled: quarantine, like an earlier
	// close failure, preserves the retired per-operation data checks.
	if (result.outcome==N150_FAILED && result.verified==N150_EXEC_BOTH)
		result.verified=0;
	// Prepare the immutable trace in place. Its delayed emitter has
	// no need for a platform copy, provider access or a boot-item lookup.
	sTrace.joined=sTrace.havePlatform && n150_merge_candidate_report(
		sTrace.platform.snapshot.snapshot,result,sTrace.cleanupReported);
	mutex_lock(&sLock);
	sResult=result;
#ifdef N150_M2_LIVE
	n150_seal_m2(sTrace.session,result);
#endif
	__atomic_store_n(&sSealed,1u,__ATOMIC_RELEASE);
	mutex_unlock(&sLock);
	__atomic_store_n(&sPending,1u,__ATOMIC_RELEASE);
	if (result.outcome==N150_HARDWARE_PASSED) return B_OK;
	if (result.outcome==N150_QUARANTINED) return B_BUSY;
	return result.startup!=B_OK ? result.startup
		: result.outcome==N150_BLOCKED ? B_NOT_ALLOWED : B_ERROR;
}
status_t report(n150_candidate_result* out)
{
	if (!out) return B_BAD_VALUE;
	mutex_lock(&sLock);
	*out=sResult;
	out->version=RENKU_N150_BOOT_RESULT_VERSION; out->size=sizeof(*out);
	mutex_unlock(&sLock);
	// Do not expose a successful ledger under a different boot ID.
	if (out->outcome==N150_HARDWARE_PASSED && !n150_session_matches(sTrace.prefix))
		return B_BAD_DATA;
	return B_OK;
}
status_t submissionSnapshot(n150_submission_record* out)
{
	// An independent read must not run the exercise or consume the delayed
	// trace. Only a terminal B_KEEP_LOADED ledger may be read without sLock.
	if (!out) return B_BAD_VALUE;
	if (!__atomic_load_n(&sSealed,__ATOMIC_ACQUIRE)) return B_BUSY;
	if (sResult.outcome==N150_HARDWARE_PASSED && !n150_session_matches(sTrace.prefix))
		return B_BAD_DATA;
	*out={1,sizeof(*out),sTrace.session,sTrace.prepare.submission,0,sResult};
	return B_OK;
}
status_t exerciseOps(int32 op,...)
{
	if (op==B_MODULE_INIT) {
		mutex_init(&sLock,"n150 boot exercise");
		// B_KEEP_LOADED. Bind even an invalid first read to this instance.
		// Never rewrite the prefix while publishing or emitting a result.
		n150_session_prefix(sTrace.prefix,&sTrace.session);
		return B_OK;
	}
	if (op!=B_MODULE_UNINIT) return B_BAD_VALUE;
	if (sOwner || sProvider || sPutLost) return B_BUSY;
	mutex_destroy(&sLock);
	return B_OK;
}
}
n150_candidate_boot_exercise gN150BootExercise={{RENKU_N150_BOOT_EXERCISE,B_KEEP_LOADED,exerciseOps},
	launch,report};
#ifdef N150_DESKTOP_SESSION
// Only this view is installed in the desktop module table. The report
// driver still consumes the v1 ledger, but cannot start a second owner.
n150_candidate_boot_exercise gN150BootReport={{RENKU_N150_BOOT_EXERCISE,B_KEEP_LOADED,exerciseOps},
	nullptr,report};
#endif
n150_candidate_boot_trace gN150BootTrace={{RENKU_N150_BOOT_TRACE,0,traceOps},emitFinal};
n150_candidate_boot_submission gN150BootSubmission={{RENKU_N150_BOOT_SUBMISSION,0,traceOps},
	submissionSnapshot};
