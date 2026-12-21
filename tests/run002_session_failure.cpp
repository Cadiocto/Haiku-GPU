// SPDX-License-Identifier: MIT
#include "../experiments/run002/DmaSession.h"
#include "../experiments/run002/kernel/FirstFailure.h"
#include <assert.h>
#include <stdio.h>

struct Mock { n150_platform_status_v2 status{}; };
static void failure(void* p,uint32_t stage,uint32_t code,int32_t native)
{
	auto& s=static_cast<Mock*>(p)->status;
	n150_latch_first_failure(s,stage,code,native);
}
static void cleanup(void* p,int32_t status)
{
	static_cast<Mock*>(p)->status.cleanupStatus=status;
}
int main()
{
	Mock mock{};
	mock.status.version=2; mock.status.size=sizeof(mock.status);
	mock.status.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	n150_copy::DmaSession dma{};
	dma.cookie=&mock;
	dma.failureStatusFn=failure;
	dma.cleanupStatusFn=cleanup;
	const int32_t startup=-17;
	const int32_t success=dma.failStart(N150_FAIL_STAGE_ACQUIRE_POLICY,
		N150_FAIL_MEMORY_POLICY_REJECTED,startup,-2,[&]() {
			dma.reportCleanup(0);
			return 0;
		});
	assert(success==startup);
	assert(mock.status.firstFailure==N150_FAIL_MEMORY_POLICY_REJECTED);
	assert(mock.status.nativeStatus==startup);
	assert(mock.status.cleanupStatus==0);

	const int32_t failed=dma.failStart(N150_FAIL_STAGE_DMA_TRANSITION,
		N150_FAIL_ENGINE_PARK_REJECTED,startup,-2,[&]() {
			dma.reportCleanup(-23);
			return -23;
		});
	assert(failed==-2);
	assert(mock.status.firstFailure==N150_FAIL_MEMORY_POLICY_REJECTED);
	assert(mock.status.failureStage==N150_FAIL_STAGE_ACQUIRE_POLICY);
	assert(mock.status.nativeStatus==startup);
	assert(mock.status.cleanupStatus==-23);
	puts("PASS: DmaSession latches startup cause before cleanup and keeps cleanup independent");
	return 0;
}
