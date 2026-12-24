// SPDX-License-Identifier: MIT
// Production V4 provider-access helper: acquire/release and error-path lifecycle.
#include "../experiments/run002/kernel/PlatformReportAccess.h"
#include <assert.h>
#include <stdio.h>

namespace {
constexpr int32_t kBadValue=-1,kNotSupported=-2,kBadData=-3,kEntryNotFound=-4,kCallbackError=-5,kReleaseError=-6;
struct Registry {
	bool present=true;
	bool callbackPresent=true;
	unsigned references=0,gets=0,puts=0,calls=0;
	int32_t callbackStatus=0,releaseStatus=0;
	n150_platform_status_v4 value{};
};
Registry* sCallbackRegistry=nullptr;

// Production report-provider callbacks receive only the output snapshot;
// get_module/put_module maintain the provider lifetime around this callback.
int32_t snapshot(n150_platform_status_v4* out)
{
	assert(sCallbackRegistry && out);
	auto& r=*sCallbackRegistry;
	++r.calls;
	if (r.callbackStatus!=0) return r.callbackStatus;
	*out=r.value;
	return 0;
}
int32_t acquire(void* cookie,int32_t (**out)(n150_platform_status_v4*))
{
	auto& r=*static_cast<Registry*>(cookie);
	++r.gets;
	if (!r.present) return kEntryNotFound;
	++r.references;
	sCallbackRegistry=&r;
	*out=r.callbackPresent ? snapshot : nullptr;
	return 0;
}
int32_t release(void* cookie)
{
	auto& r=*static_cast<Registry*>(cookie);
	assert(r.references>0);
	++r.puts;
	if (r.releaseStatus!=0) return r.releaseStatus; // retain ref on failure
	--r.references;
	if (r.references==0) sCallbackRegistry=nullptr;
	return 0;
}
n150_platform_status_v4 validValue()
{
	n150_platform_status v1{};
	v1.version=1; v1.modules=0x7f; v1.phase=N150_NO_OWNER; v1.liveBoot=1;
	n150_platform_status_v2 v2{};
	v2.v1=v1; v2.version=2; v2.size=sizeof(v2);
	v2.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	v2.dmaTransition=N150_DMA_NOT_STARTED;
	v2.gpuSubmission=N150_GPU_NONE;
	v2.verification=N150_VERIFY_NOT_RUN;
	v2.outcome=N150_REPORT_NOT_RUN;
	n150_platform_status_v3 v3{};
	v3.snapshot=v2; v3.version=3; v3.size=sizeof(v3);
	n150_platform_status_v4 v4{};
	v4.snapshot=v3; v4.version=4; v4.size=sizeof(v4);
	return v4;
}
}
int main()
{
	Registry registry{};
	registry.value=validValue();
	n150_platform_report_v4_access access{&registry,acquire,release};
	n150_platform_status_v4 result{};

	// Success follows get_module -> callback -> put_module exactly once.
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==0);
	assert(registry.gets==1 && registry.puts==1 && registry.references==0 && registry.calls==1);
	assert(n150_valid_platform_status_v4(result));

	// Missing provider is distinguished and does not issue put_module.
	registry.present=false;
	const auto getsBefore=registry.gets,putsBefore=registry.puts;
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==kEntryNotFound);
	assert(registry.gets==getsBefore+1 && registry.puts==putsBefore && registry.references==0);
	registry.present=true;

	// An acquired provider with no callback is released and reported unsupported.
	registry.callbackPresent=false;
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==kNotSupported);
	assert(registry.references==0 && registry.puts==putsBefore+1);
	registry.callbackPresent=true;

	// Callback failure also attempts release. The primary callback status wins.
	registry.callbackStatus=kCallbackError;
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==kCallbackError);
	assert(registry.references==0 && registry.puts==putsBefore+2);
	registry.callbackStatus=0;

	// If put_module fails after a valid snapshot, V4 is not reported as success
	// and the provider reference remains retained rather than being fabricated free.
	registry.releaseStatus=kReleaseError;
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==kReleaseError);
	assert(registry.references==1);
	registry.releaseStatus=0;
	assert(release(&registry)==0);
	assert(registry.references==0);

	// Invalid version, size and reserved/cache evidence are rejected after callback.
	registry.value.version=3;
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==kBadData);
	registry.value=validValue(); --registry.value.size;
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==kBadData);
	registry.value=validValue(); registry.value.reserved=1;
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==kBadData);
	registry.value=validValue(); registry.value.reserved2=1;
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==kBadData);
	registry.value=validValue(); registry.value.cache.reason=n150_copy::CACHE_POLICY_REASON_LIMIT;
	assert(n150_read_platform_v4_snapshot(access,result,kBadValue,kNotSupported,kBadData)==kBadData);
	assert(registry.references==0);

	// Missing acquire/release callbacks fail closed without acquiring a module.
	n150_platform_report_v4_access noAcquire{&registry,nullptr,release};
	assert(n150_read_platform_v4_snapshot(noAcquire,result,kBadValue,kNotSupported,kBadData)==kBadValue);
	n150_platform_report_v4_access noRelease{&registry,acquire,nullptr};
	assert(n150_read_platform_v4_snapshot(noRelease,result,kBadValue,kNotSupported,kBadData)==kBadValue);
	assert(registry.references==0);

	puts("PASS: V4 provider acquire/release, missing module/callback, callback failure and validation");
	return 0;
}
