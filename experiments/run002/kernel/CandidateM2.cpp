// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include <string.h>
#include "CandidateBootExercise.h"
#include "CandidateM2Module.h"

n150_m2_data gN150M2{};
namespace {
unsigned sReady=0;
n150_m2_record sRecord{};

status_t snapshotM2(n150_m2_record* out)
{
	if (!out) return B_BAD_VALUE;
	if (__atomic_load_n(&sReady,__ATOMIC_ACQUIRE)!=2) return B_BUSY;
	n150_capture_session current{};
	if (!n150_read_session(current)
		|| memcmp(&current,&sRecord.session,sizeof(current))) return B_BAD_DATA;
	*out=sRecord;
	return B_OK;
}
status_t reportOps(int32 op,...)
{
	return op==B_MODULE_INIT || op==B_MODULE_UNINIT ? B_OK : B_BAD_VALUE;
}
}

void n150_seal_m2(const n150_capture_session& session,const n150_candidate_result& result)
{
	unsigned empty=0;
	if (!__atomic_compare_exchange_n(&sReady,&empty,1u,false,__ATOMIC_ACQ_REL,
			__ATOMIC_ACQUIRE)) return;
	sRecord.version=kM2Version;
	sRecord.size=sizeof(sRecord);
	sRecord.session=session;
	sRecord.data=gN150M2;
	sRecord.ledger=result;
	__atomic_store_n(&sReady,2u,__ATOMIC_RELEASE);
}

n150_candidate_boot_m2 gN150BootM2={{RENKU_N150_BOOT_M2,0,reportOps},snapshotM2};
