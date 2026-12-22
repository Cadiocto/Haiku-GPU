// SPDX-License-Identifier: MIT
// Execute both production CLI mains with wrapped POSIX open/read/ioctl/close.
// This is a host protocol test, not a guest kernel or hardware test.
#include <cassert>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "Run002Report.h"
#include "CandidateBootResult.h"
#include "PlatformEvidence.h"

extern int n150_report_main();
extern int n150_candidate_report_main();

static constexpr const char kDevice[]="/dev/misc/n150_run002";
static unsigned sOpenCount=0,sCloseCount=0,sReadCount=0,sInventoryIoctls=0;
static unsigned sCandidateIoctls=0;
static size_t sReadOffset=0;
static n150_probe_report sProbe{};
static n150_candidate_result sCandidate{};
static n150_platform_status sV1{};
static n150_platform_status_v2 sV2{};

extern "C" int __wrap_open(const char* path,int flags,...)
{
	assert(path && std::strcmp(path,kDevice)==0);
	assert((flags&O_ACCMODE)==O_RDONLY);
	++sOpenCount;
	return int(100+sOpenCount);
}
static ssize_t mockRead(int fd,void* buffer,size_t bytes)
{
	assert(fd==101);
	++sReadCount;
	if(sReadOffset>=sizeof(sProbe)) {
		std::fprintf(stderr,"DEBUG read EOF fd=%d calls=%u offset=%zu\\n",fd,sReadCount,sReadOffset);
		return 0;
	}
	const size_t count=bytes<sizeof(sProbe)-sReadOffset
		? bytes : sizeof(sProbe)-sReadOffset;
	std::memcpy(buffer,reinterpret_cast<const uint8_t*>(&sProbe)+sReadOffset,count);
	sReadOffset+=count;
	return static_cast<ssize_t>(count);
}
extern "C" ssize_t __wrap_read(int fd,void* buffer,size_t bytes)
{
	return mockRead(fd,buffer,bytes);
}
extern "C" ssize_t __wrap___read_chk(int fd,void* buffer,size_t bytes,size_t bufferSize)
{
	assert(bytes<=bufferSize);
	return mockRead(fd,buffer,bytes);
}
extern "C" ssize_t __wrap___read(int fd,void* buffer,size_t bytes)
{
	return mockRead(fd,buffer,bytes);
}
extern "C" int __wrap_ioctl(int fd,unsigned long request,...)
{
	va_list args;
	va_start(args,request);
	void* output=va_arg(args,void*);
	size_t bytes=va_arg(args,size_t);
	va_end(args);
	assert(output);
	if(fd==101 && request==RENKU_N150_READ_EFI_INVENTORY) {
		assert(bytes==sizeof(n150_efi_inventory_status));
		const n150_efi_inventory_status inventory{1,0,0,0};
		std::memcpy(output,&inventory,sizeof(inventory));
		++sInventoryIoctls;
		return 0;
	}
	assert(fd==102);
	if(request==RENKU_N150_READ_BOOT_RESULT) {
		assert(bytes==sizeof(sCandidate));
		std::memcpy(output,&sCandidate,sizeof(sCandidate));
	} else if(request==RENKU_N150_READ_PLATFORM) {
		assert(bytes==sizeof(sV1));
		std::memcpy(output,&sV1,sizeof(sV1));
	} else if(request==RENKU_N150_READ_PLATFORM_V2) {
		assert(bytes==sizeof(sV2));
		std::memcpy(output,&sV2,sizeof(sV2));
	} else {
		assert(false && "unexpected diagnostic ioctl");
	}
	++sCandidateIoctls;
	return 0;
}
extern "C" int __wrap_close(int fd)
{
	assert(fd==101 || fd==102);
	++sCloseCount;
	return 0;
}

int main()
{
	sProbe.magic=N150_REPORT_MAGIC;
	sProbe.version=N150_REPORT_VERSION;
	sProbe.bytes=sizeof(sProbe);
	sCandidate.version=RENKU_N150_BOOT_RESULT_VERSION;
	sCandidate.size=sizeof(sCandidate);
	sCandidate.outcome=N150_NOT_RUN;
	sV1.version=1;
	sV1.modules=UINT32_C(0x7f);
	sV1.phase=N150_NO_OWNER;
	sV1.liveBoot=1;
	sV2.v1=sV1;
	sV2.version=2;
	sV2.size=sizeof(sV2);
	sV2.cleanupStatus=N150_NATIVE_STATUS_UNSET;
	sV2.dmaTransition=N150_DMA_NOT_STARTED;
	sV2.gpuSubmission=N150_GPU_NONE;
	sV2.verification=N150_VERIFY_NOT_RUN;
	sV2.outcome=N150_REPORT_NOT_RUN;

	std::fprintf(stderr,"DEBUG fixture bytes=%zu magic=%08x version=%u reportBytes=%u device=%u dmar=%u dmarStage=%u ggtt=%u pages=%u runs=%u pin=%u display=%u/%u submission=%u\\n",
		sizeof(sProbe),sProbe.magic,sProbe.version,sProbe.bytes,sProbe.device,
		sProbe.dmar,sProbe.dmarStage,sProbe.ggttSample,sProbe.ggttScanoutPages,
		sProbe.ggttScanoutRuns,sProbe.nativePinProof,sProbe.nativeDisplayModule,
		sProbe.nativeDisplayState,sProbe.submissionEnabled);
	assert(n150_report_main()==0);
	assert(sOpenCount==1 && sCloseCount==1 && sReadCount==2);
	assert(sInventoryIoctls==1 && sCandidateIoctls==0);
	sReadOffset=0;

	assert(n150_candidate_report_main()==0);
	assert(sOpenCount==2 && sCloseCount==2 && sReadCount==2);
	assert(sInventoryIoctls==1 && sCandidateIoctls==3);
	std::puts("PASS: both production diagnostic CLIs open /dev/misc/n150_run002 read-only and complete their report paths");
	return 0;
}
