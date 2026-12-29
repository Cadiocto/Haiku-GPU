// SPDX-License-Identifier: MIT
#include <fcntl.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <time.h>
#include "CandidateBootResult.h"
#ifdef N150_M2_LIVE
#include "CandidateM2.h"
#ifdef N150_TL17_LIVE
#include "CandidateCpuScene.h"
#include "CandidateFrameScene.h"
#endif
#endif
#include "CandidateReportState.h"
#include "PlatformEvidence.h"

static const char* pictureName(uint32_t value)
{
	switch (value) {
		case 0: return "not_checked";
		case 1: return "equal";
		case 2: return "changed_or_unreadable";
		default: return "invalid";
	}
}
static const char* awName(uint32_t value,bool known)
{
	if (!known) return "unknown";
	if (value==0) return "absent";
	return value==1 ? "1" : value==2 ? "2" : "invalid";
}
// V2 has no cleanupReported bit; its legacy sentinel is the only
// representation of an unreported cleanup result.
static const char* cleanupNameV2(int32_t value)
{
	if (value==N150_NATIVE_STATUS_UNSET) return "NOT_REPORTED";
	return value==0 ? "OK" : "FAILED";
}
// V3 carries an explicit presence bit. INT32_MIN is therefore a reportable
// failure value whenever cleanupReported is set.
static const char* cleanupNameV3(int32_t value,bool reported)
{
	if (!reported) return "NOT_REPORTED";
	return value==0 ? "OK" : "FAILED";
}
static void printV1(const n150_platform_status& p)
{
	printf("platform_v1=valid version=1 modules=%02x live_usb=%u phase=%s "
		"engine_mask=%02x failed_engine=%u parked=%u domain_restored=%u picture=%s "
		"cap=%016" PRIx64 " ecap=%016" PRIx64 " prior_aw=%s selected_aw=%s format_known=%u\n",
		p.modules,p.liveBoot,n150_phase_name(p.phase),p.engines,p.failedEngine,
		p.parked,p.restored,pictureName(p.picture),p.cap,p.ecap,
		awName(p.priorAw,p.formatKnown),awName(p.selectedAw,p.formatKnown),p.formatKnown);
}
static void printV2(const n150_platform_status_v2& v)
{
	const auto& p=v.v1;
	printf("platform_v2=valid version=2 size=%u reserved=%u/%u "
		"v1_modules=%02x v1_live_usb=%u v1_phase=%s v1_engine_mask=%02x "
		"v1_failed_engine=%u v1_parked=%u v1_domain_restored=%u v1_picture=%s "
		"v1_cap=%016" PRIx64 " v1_ecap=%016" PRIx64 " v1_prior_aw=%s "
		"v1_selected_aw=%s v1_format_known=%u first_failure=%s failure_stage=%s "
		"native_status=%" PRId32 " cleanup_status=%s cleanup_native_status=%" PRId32 " "
		"dma_transition=%s gpu_submission=%s verification=%s outcome=%s\n",
		v.size,v.reserved,v.reserved2,p.modules,p.liveBoot,n150_phase_name(p.phase),
		p.engines,p.failedEngine,p.parked,p.restored,pictureName(p.picture),
		p.cap,p.ecap,awName(p.priorAw,p.formatKnown),awName(p.selectedAw,p.formatKnown),
		p.formatKnown,n150_failure_name(v.firstFailure),n150_failure_stage_name(v.failureStage),
		v.nativeStatus,cleanupNameV2(v.cleanupStatus),v.cleanupStatus,
		n150_dma_transition_name(v.dmaTransition),n150_gpu_submission_name(v.gpuSubmission),
		n150_verification_name(v.verification),n150_report_outcome_name(v.outcome));
}
static void printV3(const n150_platform_status_v3& x)
{
	const auto& v=x.snapshot;
	printf("platform_v3=valid version=%u size=%u cleanup_reported=%u reserved=%u "
		"first_failure=%s failure_stage=%s native_status=%" PRId32
		" cleanup_status=%s cleanup_native_status=%" PRId32
		" dma_transition=%s gpu_submission=%s verification=%s outcome=%s\n",
		x.version,x.size,x.cleanupReported,x.reserved,
		n150_failure_name(v.firstFailure),n150_failure_stage_name(v.failureStage),
		v.nativeStatus,cleanupNameV3(v.cleanupStatus,x.cleanupReported!=0),v.cleanupStatus,
		n150_dma_transition_name(v.dmaTransition),n150_gpu_submission_name(v.gpuSubmission),
		n150_verification_name(v.verification),n150_report_outcome_name(v.outcome));
}
static void printV4(const n150_platform_status_v4& x)
{
	const auto& d=x.cache;
	const auto& a=d.samples[0];
	const auto& b=d.samples[1];
	printf("cache_policy_v4=valid version=%u size=%u reason=%s stage=%s item=%s "
		"valid_flags=%08" PRIx32 " native_status=%" PRId32
		" map_mocs_pat_status=%" PRId32 " map_l3cc_status=%" PRId32
		" owner_state=%u sample_stability=%u selected_pat=%u "
		"vm_mocs_pat_state=%u vm_l3cc_state=%u "
		"sample0_mocs3=%08" PRIx32 " sample1_mocs3=%08" PRIx32
		" sample0_pat=%08" PRIx32 "/%08" PRIx32 "/%08" PRIx32 "/%08" PRIx32
		" sample1_pat=%08" PRIx32 "/%08" PRIx32 "/%08" PRIx32 "/%08" PRIx32
		" sample0_l3_pair=%08" PRIx32 " sample1_l3_pair=%08" PRIx32
		" cleanup_status=%" PRId32 " cleanup_first_error=%" PRId32 "\n",
		x.version,x.size,n150_copy::cachePolicyReasonName(d.reason),
		n150_copy::cachePolicyStageName(d.stage),n150_copy::cachePolicyItemName(d.item),
		d.validFlags,d.nativeStatus,d.mapMocsPatStatus,d.mapL3ccStatus,
		d.ownerState,d.sampleStability,d.selectedPat,d.vmStateMocsPat,d.vmStateL3cc,
		a.mocs3,b.mocs3,a.pat[0],a.pat[1],a.pat[2],a.pat[3],
		b.pat[0],b.pat[1],b.pat[2],b.pat[3],a.l3Pair,b.l3Pair,
		d.cleanupStatus,d.cleanupFirstError);
}
#ifdef RENKU_N150_READ_SCANOUT
static void printScanout(bool available,const n150_scanout_detail& detail,int error)
{
	static const char* const names[]={"none","writer","unknown_alias",
		"ownership_lost","read_error","changed","unavailable"};
	if (available)
		printf("scanout_detail_v1=valid version=1 cause=%s\n",names[detail.cause]);
	else
		printf("scanout_detail_v1=unavailable errno=%d\n",error);
}
#endif
static void printCandidate(const n150_candidate_result& r)
{
	printf("candidate_execution=%s startup=%" PRId32 " teardown=%" PRId32
		" copy_status=%" PRIu32 " copy_result=%" PRIu32
		" color_fill_status=%" PRIu32 " color_fill_result=%" PRIu32
		" submitted_mask=%" PRIu32 " verified_mask=%" PRIu32
		" elapsed_us=%" PRIu64 "\n",
		n150_outcome_name(r.outcome),r.startup,r.teardown,r.copy,r.copyResult,
		r.fill,r.fillResult,r.submitted,r.verified,r.elapsedUs);
}
// Reading this device a second time with open() would execute another probe.
// Only the confirmed board's Live capture opts into observing the ledger.
static bool enabled(const char* key,const char* expected="1")
{
	const char* value=getenv(key);
	return value && strcmp(value,expected)==0;
}

static bool early(int fd,const char* state,int error=0)
{
	// An inherited, output-only capture descriptor. Never write to the
	// diagnostic descriptor even if the script omitted its redirection.
	if (!enabled("N150_EARLY_FD","3")) return true;
	if (fd==3) {
		fprintf(stderr,"candidate_early_write=failed errno=%d\n",EBADF);
		return false;
	}
	char line[96];
	const int bytes=!strcmp(state,"unavailable")
		? snprintf(line,sizeof(line),"candidate_early=unavailable errno=%d\n",error)
		: snprintf(line,sizeof(line),"candidate_early=%s\n",state);
	if (bytes<=0 || size_t(bytes)>=sizeof(line)) return false;
	errno=0;
	if (write(3,line,bytes)==bytes) return true;
	fprintf(stderr,"candidate_early_write=failed errno=%d\n",errno);
	return false;
}

template<class T>
static bool query(int fd,uint32_t op,T& record,const char* field,int* saved=nullptr)
{
	errno=0;
	if (ioctl(fd,op,&record,sizeof(record))==0) return true;
	const int error=errno;
	if (saved) *saved=error;
	if (field) fprintf(stderr,"candidate_ioctl=%s errno=%d\n",field,error);
	return false;
}

#ifdef N150_M2_LIVE
// The same read-only fd is used for every view. No request in this utility
// can prepare work, replay the previous exercise or open a second owner.
static bool emitM2(int fd,const n150_candidate_result& ledger,
	const n150_capture_session* session)
{
	n150_m2_record record{};
	if (!query(fd,RENKU_N150_READ_M2,record,"m2") || !n150_valid_m2(record)
		|| memcmp(&ledger,&record.ledger,sizeof(ledger))
		|| (session && memcmp(session,&record.session,sizeof(*session)))) return false;
	char id[33];
	n150_session_hex(record.session,id);
	const auto& d=record.data;
#ifdef N150_TL17_LIVE
	const char* scene=ledger.outcome==N150_HARDWARE_PASSED
		? (n150_cpu_scene() ? "PASS":"FAIL") : "NOT_RUN";
	const char* frame=ledger.outcome==N150_HARDWARE_PASSED && strcmp(scene,"PASS")==0
		? (n150_frame_ram() ? "PASS":"FAIL") : "NOT_RUN";
	printf(N150_M2_HEADER "=valid build=" N150_TRACE_BUILD " sid=%s "
		"attempted=%u submitted=%u proved=%u verified=%u pixels=%u cpu_scene=%s frame_ram=%s\n",
		id,d.attempted,d.submitted,d.proved,d.verified,d.pixels,scene,frame);
#else
	printf(N150_M2_HEADER "=valid build=" N150_TRACE_BUILD " sid=%s "
		"attempted=%u submitted=%u proved=%u verified=%u pixels=%u\n",
		id,d.attempted,d.submitted,d.proved,d.verified,d.pixels);
#endif
	static const char* const op[]={"fill_a_x","copy_a_b","fill_a_y","batch4"};
	for (unsigned i=0;i<kM2Jobs;i++) {
		const auto& j=d.jobs[i];
		printf("m2_job=%u op=%s status=%u tag=%u start_us=%" PRIu64
			" prepare_us=%" PRIu64 " submit_us=%" PRIu64 " visible_us=%" PRIu64
			" descriptor_us=%" PRIu64 " load_us=%" PRIu64 " poll_us=%" PRIu64
			" proof_us=%" PRIu64 " readback_us=%" PRIu64 " return_us=%" PRIu64 "\n",
			i+1,op[i],j.status,j.tag,j.start,j.prepare,j.submit,j.visible,
			j.descriptor,j.load,j.poll,j.proof,j.readback,j.returned);
	}
	return true;
}
#endif

struct Observation {
	bool observe;
	uint32_t first=N150_NOT_RUN;
	unsigned samples=0;
	bool running=false,earlyOK=true;
	uint64_t last=0,start=0;
	unsigned interrupted=0;

	bool poll(int fd,n150_candidate_result& result,bool resumed)
	{
		// The first RUNNING sample gets its own full interval, including
		// a transition observed while the idle report was being joined.
		constexpr uint64_t kSecond=1000000;
		constexpr uint64_t kStart=5*kSecond,kFinish=30*kSecond;
		for (;;) {
			if (!resumed) {
				n150_candidate_result next{};
				int error=0;
				if (!query(fd,RENKU_N150_READ_BOOT_RESULT,next,"boot",&error)) {
					if (!samples) early(fd,"unavailable",error);
					return false;
				}
				result=next;
			}
			resumed=false;
			if (!n150_valid_outcome(result) || (running && result.outcome==N150_NOT_RUN)) {
				if (!samples) early(fd,"invalid");
				fprintf(stderr,"candidate_result=invalid reason=%s\n",
					running && result.outcome==N150_NOT_RUN ? "rollback" : "semantic");
				return false;
			}
			const bool pending=result.outcome==N150_NOT_RUN || result.outcome==N150_RUNNING;
			// A failed inventory probe can still request the early record.
			// Only the confirmed board may poll beyond the first sample.
			if (!samples) {
				first=result.outcome;
				earlyOK=early(fd,pending ? n150_outcome_name(first) : "terminal");
			}
			++samples;
			if (!observe || !pending) return true;

			struct timespec ts{};
			if (clock_gettime(CLOCK_MONOTONIC,&ts)!=0 || ts.tv_sec<0 || ts.tv_nsec<0
				|| ts.tv_nsec>=1000000000 || uint64_t(ts.tv_sec)>=UINT64_MAX/kSecond)
				return false;
			const uint64_t now=uint64_t(ts.tv_sec)*kSecond+uint64_t(ts.tv_nsec)/1000;
			if (now<last || samples>64) return false; // broken or stalled clock
			last=now;
			if (samples==1 || (!running && result.outcome==N150_RUNNING)) start=now;
			running=result.outcome==N150_RUNNING;
			if (now-start>=(running ? kFinish : kStart)) return true;
			errno=0;
			if (sleep(1)!=0 && (errno!=EINTR || ++interrupted>8)) return false;
		}
	}

	void print(uint32_t outcome,bool extended=false) const
	{
		if (!observe) return;
		const bool pending=outcome==N150_NOT_RUN || outcome==N150_RUNNING;
		printf("candidate_observation=bounded first=%s samples=%u saw_running=%u "
			"last=%s end=%s%s\n",n150_outcome_name(first),samples,running?1u:0u,
			n150_outcome_name(outcome),pending?"window":"terminal",extended?" submission=v1":"");
	}
};

struct Views {
	n150_platform_status v1{};
	n150_platform_status_v2 v2{};
	n150_platform_status_v3 v3{};
	n150_platform_status_v4 v4{};
	bool haveV1=false,haveV2=false,haveV3=false,haveV4=false;
	int v4Error=0;
	n150_submission_record submission{};
	bool haveSubmission=false;
	int submissionError=0;
#ifdef RENKU_N150_READ_SCANOUT
	n150_scanout_detail scanout{};
	bool haveScanout=false;
	int scanoutError=0;
#endif

	void readAll(int fd,bool terminal)
	{
		haveV1=query(fd,RENKU_N150_READ_PLATFORM,v1,"v1");
		haveV2=query(fd,RENKU_N150_READ_PLATFORM_V2,v2,"v2");
		haveV3=query(fd,RENKU_N150_READ_PLATFORM_V3,v3,"v3");
		haveV4=query(fd,RENKU_N150_READ_PLATFORM_V4,v4,"v4",&v4Error);
		haveSubmission=terminal && haveV4
			&& query(fd,RENKU_N150_READ_SUBMISSION,submission,nullptr,&submissionError);
#ifdef RENKU_N150_READ_SCANOUT
		haveScanout=terminal && haveV4
			&& query(fd,RENKU_N150_READ_SCANOUT,scanout,nullptr,&scanoutError);
#else
		(void)terminal;
#endif
	}

	int reject(const n150_candidate_result& result,const char* reason,const char* field) const
	{
		fprintf(stderr,"candidate_report=INVALID reason=%s field=%s v1=%u v2=%u v3=%u v4=%u\n",
			reason,field,haveV1?1u:0u,haveV2?1u:0u,haveV3?1u:0u,haveV4?1u:0u);
		// Preserve independently validated negative evidence, never turn a
		// partial view into the authoritative joined ledger or a PASS.
		auto cause=[](const char* source,const n150_platform_status_v2& v) {
			if (v.firstFailure!=N150_FAIL_NONE)
				fprintf(stderr,"candidate_primary=%s first_failure=%s failure_stage=%s "
					"native_status=%" PRId32 "\n",source,n150_failure_name(v.firstFailure),
					n150_failure_stage_name(v.failureStage),v.nativeStatus);
		};
		if (haveV2 && n150_validate_candidate_report(true,result,true,v2.v1,true,v2))
			cause("v2",v2);
		if (haveV3 && n150_validate_candidate_report_v3(result,v3.snapshot.v1,v3))
			cause("v3",v3.snapshot);
		if (haveV4 && n150_validate_candidate_report_v4(result,v4.snapshot.snapshot.v1,v4))
			cause("v4",v4.snapshot.snapshot);
		return 2;
	}

	int emit(const n150_candidate_result& result,bool haveResult,const Observation& watch,
		const n150_capture_session* session) const
	{
		const bool observe=watch.observe;
		// V2 cannot express an actual INT32_MIN cleanup error. Keep V3's
		// explicit presence bit and the original cause; this remains partial.
		const bool extendedFailure=!haveV2 && haveV1 && haveResult && haveV3
			&& result.outcome==N150_QUARANTINED
			&& n150_validate_candidate_report_v3(result,v1,v3)
			&& v3.cleanupReported && v3.snapshot.cleanupStatus==INT32_MIN;
		if (!haveResult || !haveV1 || (!haveV2 && !extendedFailure) || !haveV3)
			return reject(result,!haveV1 && !haveV2 && !haveV3 && !haveV4
				? "unavailable" : "partial",!haveResult ? "boot" : !haveV1 ? "v1"
					: !haveV3 ? "v3" : "v2");
		if (!n150_valid_platform_status_v1(v1)) return reject(result,"semantic","v1");
		if (haveV2 && !n150_valid_platform_status_v2(v2)) return reject(result,"semantic","v2");
		if (!n150_valid_platform_status_v3(v3)) return reject(result,"semantic","v3");
		if (!n150_same_platform_status_v1(v1,v3.snapshot.v1)
			|| (haveV2 && !n150_same_platform_status_v2(v2,v3.snapshot)))
			return reject(result,"snapshot_mismatch","v1_v2_v3");
		if ((haveV2 && !n150_validate_candidate_report(haveResult,result,haveV1,v1,haveV2,v2))
			|| !n150_validate_candidate_report_v3(result,v1,v3))
			return reject(result,"semantic","boot_platform");
		if (haveV4 && !n150_same_platform_status_v3(v3,v4.snapshot))
			return reject(result,"snapshot_mismatch","v3_v4");
		if (haveV4 && !n150_validate_candidate_report_v4(result,v1,v4))
			return reject(result,"semantic","v4");
#ifdef RENKU_N150_READ_SCANOUT
		const bool terminal=result.outcome!=N150_NOT_RUN && result.outcome!=N150_RUNNING;
		if (haveScanout && !n150_valid_scanout_detail(scanout,result,v4))
			return reject(result,"semantic","scanout");
		if (terminal && haveV4 && !haveScanout && (observe || scanoutError!=ENOTTY
			|| result.outcome==N150_HARDWARE_PASSED))
			return reject(result,"partial","scanout");
#else
		(void)observe;
#endif
		// Older unbound diagnostics have no submission endpoint. Bound Live
		// captures always require the original terminal record, including
		// a failed publication whose current boot ID might have changed.
		if (haveSubmission) {
			if (!n150_valid_submission(submission))
				return reject(result,"semantic","submission");
			if (memcmp(&result,&submission.ledger,sizeof(result))!=0
				|| (session && memcmp(session,&submission.session,sizeof(*session))!=0))
				return reject(result,"snapshot_mismatch","submission");
		} else if (haveV4 && result.outcome!=N150_NOT_RUN && result.outcome!=N150_RUNNING
			&& (session || submissionError!=ENOTTY)) {
			fprintf(stderr,"candidate_ioctl=submission errno=%d\n",submissionError);
			return reject(result,"partial","submission");
		}
		if (!haveV4 && result.outcome==N150_HARDWARE_PASSED)
			return reject(result,"partial","v4");

		// An incomplete report must never print an unconfirmed PASS even in the header.
		watch.print(result.outcome,haveSubmission);
		if (haveSubmission) {
			char id[33];
			n150_session_hex(submission.session,id);
#ifdef N150_TRACE_BUILD
			if (!session)
				printf("candidate_telemetry=15 build=" N150_TRACE_BUILD " sid=%s\n",id);
#endif
			printf("submission_v1=valid sid=%s " N150_SUBMISSION_FIELDS "\n",
				id,N150_SUBMISSION_VALUES(submission.event));
		}
		printV1(v1);
		if (haveV2) printV2(v2);
		printV3(v3);
		if (haveV4) {
			printV4(v4);
#ifdef RENKU_N150_READ_SCANOUT
			if (terminal) printScanout(haveScanout,scanout,scanoutError);
#endif
		} else
			printf("cache_policy_v4=unavailable reason=ioctl_failed errno=%d\n",v4Error);
		printCandidate(result);
		if (extendedFailure) {
			fprintf(stderr,"candidate_report=INVALID v2_unrepresentable_cleanup=1\n");
			return 2;
		}
		if (!haveV4) {
			if (enabled("N150_ALLOW_LEGACY_REPORT")) {
				puts("diagnostic_profile=legacy_incomplete v4_required=1");
				return 5;
			}
			fprintf(stderr,"candidate_report=INVALID v4_missing=1 reason=partial "
				"legacy_opt_in=N150_ALLOW_LEGACY_REPORT\n");
			return 2;
		}
		if (observe && result.outcome==N150_NOT_RUN) {
			puts("candidate_wait=incomplete reason=start_timeout");
			return 4;
		}
		return result.outcome==N150_RUNNING ? 4 : 0;
	}
};

static int inspectLedger(int fd,bool observe)
{
	n150_capture_session session{};
	const bool bind=observe && enabled("N150_CAPTURE_SESSION");
	if (bind) {
		if (!query(fd,RENKU_N150_READ_SESSION,session,"session")
			|| !n150_valid_session(session)) {
			fprintf(stderr,"candidate_report=INVALID reason=incomplete field=session\n");
			return 2;
		}
		char id[33],line[64];
		n150_session_hex(session,id);
#ifdef N150_TRACE_BUILD
		// Record the client expectation in both files before the wait.
		// Only the kernel may state which samples were actually acquired.
		char origin[128];
		const int len=snprintf(origin,sizeof(origin),
			"candidate_telemetry=15 build=" N150_TRACE_BUILD " sid=%s\n",id);
		if (len<=0 || size_t(len)>=sizeof(origin) || fputs(origin,stdout)==EOF
			|| (enabled("N150_EARLY_FD","3") && (fd==3 || write(3,origin,len)!=len))) return 3;
#endif
		const int n=snprintf(line,sizeof(line),"candidate_session_v1=%s\n",id);
		if (n<=0 || size_t(n)>=sizeof(line) || fputs(line,stdout)==EOF
			|| fflush(stdout)!=0 || (enabled("N150_EARLY_FD","3")
				&& (fd==3 || write(3,line,n)!=n))) return 3;
	}
#if defined(N150_DESKTOP_SESSION) && defined(N150_TL17_LIVE) && defined(N150_TRACE_BUILD)
	// Desktop publishes the read-only, empty M2 ledger. Its actual canary
	// belongs to the publisher, never start or await an M2 job here.
	if (bind && enabled("N150_CAPTURE_DESKTOP")) {
		n150_candidate_result idle{},again{};
		n150_capture_session after{};
		if (!query(fd,RENKU_N150_READ_BOOT_RESULT,idle,"desktop")
			|| idle.outcome!=N150_NOT_RUN || !n150_valid_outcome(idle)
			|| !early(fd,"NOT_RUN") || !enabled("N150_EARLY_FD","3")
			|| !query(fd,RENKU_N150_READ_BOOT_RESULT,again,"desktop")
			|| !n150_valid_outcome(again) || again.outcome!=N150_NOT_RUN
			|| !query(fd,RENKU_N150_READ_SESSION,after,"session")
			|| memcmp(&session,&after,sizeof(session))) return 2;
		char id[33];
		n150_session_hex(session,id);
		puts("candidate_execution=NOT_RUN");
		puts(N150_M2_HEADER "=NOT_RUN build=" N150_TRACE_BUILD);
		printf("desktop_profile_v1=active build=" N150_TRACE_BUILD " sid=%s\n",id);
		return 0;
	}
#endif
	Observation watch{observe};
	n150_candidate_result result{};
	for (unsigned attempt=0;attempt<2;++attempt) {
		const bool haveResult=watch.poll(fd,result,attempt!=0);
		if (observe && !haveResult) {
			fprintf(stderr,"candidate_report=INVALID reason=observation field=boot\n");
			return 2;
		}
		if (observe && result.outcome==N150_RUNNING) {
			// A partial platform may already carry the exercise's first
			// failure. Never ask a RUNNING ledger to certify that join.
			watch.print(result.outcome);
			printCandidate(result);
			puts("candidate_wait=incomplete reason=completion_timeout");
			return 4;
		}
		Views views{};
		const bool terminal=haveResult && result.outcome!=N150_NOT_RUN
			&& result.outcome!=N150_RUNNING;
		views.readAll(fd,terminal);
#ifdef RENKU_N150_READ_SCANOUT
		if (terminal && views.haveV4 && !views.haveScanout
			&& (observe || views.scanoutError!=ENOTTY || result.outcome==N150_HARDWARE_PASSED))
			fprintf(stderr,"candidate_ioctl=scanout errno=%d\n",views.scanoutError);
#endif
		if (observe) {
			n150_candidate_result after{};
			if (!query(fd,RENKU_N150_READ_BOOT_RESULT,after,"recheck"))
				return views.reject(result,"partial","recheck");
			if (!n150_valid_outcome(after)) return views.reject(result,"semantic","recheck");
			// B_KEEP_LOADED and start_once permit exactly one forward change
			// from an idle ledger. Discard its unjoined platform and use the
			// same descriptor. An immutable terminal must match byte for byte.
			if (result.outcome==N150_NOT_RUN && after.outcome!=N150_NOT_RUN && !attempt) {
				fprintf(stderr,"candidate_retry=state_changed\n");
				result=after;
				continue;
			}
			if (memcmp(&result,&after,sizeof(result))!=0)
				return views.reject(result,"snapshot_mismatch","recheck");
		}
		if (bind) {
			n150_capture_session after{};
			if (!query(fd,RENKU_N150_READ_SESSION,after,"session")
				|| memcmp(&session,&after,sizeof(session))!=0)
				return views.reject(result,"snapshot_mismatch","session");
		}
#ifdef N150_M2_LIVE
		if (terminal && !emitM2(fd,result,bind ? &session : nullptr))
			return views.reject(result,"snapshot_mismatch","m2");
		if (haveResult && result.outcome==N150_NOT_RUN)
			puts(N150_M2_HEADER "=NOT_RUN build=" N150_TRACE_BUILD);
#endif
		const int status=views.emit(result,haveResult,watch,bind ? &session : nullptr);
		return status==0 && !watch.earlyOK ? 3 : status;
	}
	return 2;
}

int main()
{
	const bool observe=enabled("N150_OBSERVE_LEDGER");
	const int fd=open("/dev/misc/n150_run002",O_RDONLY);
	if (fd<0) {
		const int error=errno;
		early(fd,"unavailable",error);
		fprintf(stderr,"candidate_open=failed errno=%d\n",error);
		return 1;
	}
	const int status=inspectLedger(fd,observe);
	const int closed=close(fd);
	if (closed!=0) fprintf(stderr,"candidate_close=failed errno=%d\n",errno);
	if (fflush(stdout)!=0 || ferror(stdout)) return 3;
	return closed==0 ? status : 2;
}
