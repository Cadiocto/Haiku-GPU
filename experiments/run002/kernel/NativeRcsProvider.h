// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_RCS_PROVIDER_H
#define RENKU_RUN002_NATIVE_RCS_PROVIDER_H
#include <stdint.h>

// Lightweight declarations shared by the device driver and DMA owner.
// Keep user mappings, team and VM entry points out of the platform module.
namespace n150_copy {
// Layouts and ioctl values checked with the pinned Haiku libdrm by
// tests/run002-iris/file-abi.cpp. Keep Linux headers out of the kernel.
namespace rcs_file {
enum : uint32_t {
	VersionOp=0xc0406400,GetCap=0xc010640c,GetI915=0xc0106446,QueryI915=0xc0106479,
	ApertureOp=0x80106463,SetDomain=0x400c645f,SetCaching=0x4008646f,
	Advise=0xc00c6466,Signal=0xc01064c5,
	GemBusy=0xc0086457,GemWait=0xc010646c,RenderTime=0xc0106471,Stats=0xc0186472,
	Create=0xc010645b,Read=0x4020645c,Write=0x4020645d,MmapOffset=0xc0206464,
	ContextCreate=0xc008646d,ContextExt=0xc010646d,ContextDestroy=0x4008646e,
	SetParam=0xc0186475,GetParam=0xc0186474,VmCreate=0xc010647a,VmDestroy=0x4010647b,
	Exec=0x40406469,ExecWr=0xc0406469,SyncCreate=0xc00864bf,SyncDestroy=0xc00864c0,
	Wait=0xc02864c3,Reset=0xc01064c4,Close=0x40086409,Map=0xc02064f0,
	Unmap=0x400864f1,Info=0x802c64f2,Query=0x803064f9
};
struct Version {
	int32_t major,minor,patch;
	uint32_t pad;
	uint64_t nameLen,name,dateLen,date,descLen,desc;
};
struct Cap { uint64_t key,value; };
struct Get { int32_t key; uint32_t pad; uint64_t value; };
struct Items { uint32_t count,flags; uint64_t items; };
struct Item { uint64_t id; int32_t size; uint32_t flags; uint64_t data; };
struct Topology {
	uint16_t flags,slices,subslices,eus,subOffset,subStride,euOffset,euStride;
	uint8_t sliceMask,subMask;
	uint16_t euMasks[6];
};
struct Engines {
	uint32_t count,reserved[3];
	uint16_t engineClass,instance;
	uint32_t reserved0;
	uint64_t flags,capabilities,reserved1[4];
};
struct Aperture { uint64_t size,available; };
struct Domain { uint32_t handle,reads,write; };
struct Advice { uint32_t handle,advice,retained; };
struct Timeout { uint32_t handle,flags; int64_t relativeNs; };
struct Timestamp { uint64_t selector,ticks; };
struct ResetCounts { uint32_t total,active,pending; };
struct ResetStats { uint32_t context,flags; ResetCounts counters; uint32_t pad; };
// Supplied from the qualified device, not synthesized from the PCI ID.
// Gen12 LP reports one slice with at most six dual subslices.
struct Hardware {
	uint32_t timestampHz,dss;
	uint16_t euMasks[6];
	bool contextIsolation;
};
struct Gem { uint64_t size; uint32_t handle,pad; };
struct Transfer { uint32_t handle,pad; uint64_t offset,size,data; };
struct Offset { uint32_t handle,pad; uint64_t offset,flags,extensions; };
struct Pair { uint32_t id,flags; };
struct Context { uint32_t id,flags; uint64_t extensions; };
struct Param { uint32_t id,size; uint64_t param,value; };
struct Extension { uint64_t next; uint32_t name,flags,reserved[4]; Param param; };
struct Vm { uint64_t extensions; uint32_t flags,id; };
struct Object { uint32_t handle,relocs; uint64_t ptr,alignment,va,flags,reserved[2]; };
struct ExecBuffer {
	uint64_t buffers;
	uint32_t count,start,bytes,dr1,dr4,fences;
	uint64_t fencePtr,flags,context,reserved;
};
struct SyncWait { uint64_t ids; int64_t until; uint32_t count,flags,first,pad; uint64_t hint; };
struct SyncArray { uint64_t ids; uint32_t count,pad; };
struct CpuMap { uint64_t offset,size; uint32_t flags; int32_t area; uint64_t address; };
struct Device {
	uint32_t minor,type;
	uint16_t domain;
	uint8_t bus,device,function,revision;
	uint16_t vendor,id,subvendor,subdevice;
	uint32_t category,file[2],reserved[2];
};
static_assert(sizeof(Device)==44 && sizeof(Object)==56 && sizeof(ExecBuffer)==64
	&& sizeof(Pair)==8 && sizeof(SyncWait)==40 && sizeof(CpuMap)==32);
struct Binding { uint32_t handle,bytes; uint64_t gpuVa; bool writable; const void* storage; };
struct Job {
	uint64_t generation,sequence;
	uint32_t context,vm,start,bytes,count;
	const Binding* objects;
	// Distinct logical state even when two slots refer to the same RCS0.
	// Legacy DEFAULT and RENDER refer to a single logical state.
	uint32_t slot=0;
	// Kernel-only. Nonzero for a WAIT on the preceding retired SIGNAL.
	uint64_t previousCookie=0;
};
enum class Event { Refused,Queued,Pending,Completed,Lost };
struct Ticket { uint64_t generation,sequence,cookie; };
}

// The per-open ioctl decoder never submits a physical address or a user's
// pointer. A registered provider must snapshot and validate mutable GEM
// contents, enforce VM permissions, and execute privately on RCS0. Return
// Completed only for an independently observed fence with visible results
// after all references to this job have been dropped. The fixed triangle
// owner is NOT a general Iris provider. No registration is the default.
struct RcsFileProvider {
	void* cookie;
	bool (*ready)(void*,uint64_t generation);
	bool (*identify)(void*,rcs_file::Device&);
	bool (*hardware)(void*,rcs_file::Hardware&);
	rcs_file::Event (*submit)(void*,const rcs_file::Job&,rcs_file::Ticket&);
	// INT64_MAX means no caller timeout. The owner must enforce its own
	// bounded deadline for every dispatch, including this case.
	rcs_file::Event (*observe)(void*,const rcs_file::Ticket&,int64_t absoluteNs,
		rcs_file::Ticket&);
	// Optional fixed-function observations. No register selector is ever
	// forwarded, and an unavailable observation must not yield a fake zero.
	bool (*timestamp)(void*,uint64_t generation,uint64_t& ticks)=nullptr;
	bool (*resetStats)(void*,uint64_t generation,uint32_t context,rcs_file::ResetCounts&)=nullptr;
	int64_t (*clockNs)(void*)=nullptr; // monotonic, same origin as observe
	// A byte-exact boot draw can exercise a GEM file but must fail
	// Mesa's mandatory context-isolation check. Never claim general Iris.
	bool fixedSceneOnly=false;
	// Shared VM owners authenticate the last evicted ticket before reuse.
	// Returning false leaves the completed file pinned for a retry.
	bool (*releaseCompleted)(void*,const rcs_file::Ticket&)=nullptr;
	// Pure admission check, called under the display mutex. No allocation,
	// submission, session lock or recursion into service operations.
	bool (*allowClient)(void*,int32_t team,uint64_t epoch,uint32_t serial)=nullptr;
};

// A complete registration is required before reserving Iris-only pages.
// This is not a capability claim. Each open still checks ready, identity,
// clock, topology and actual context isolation.
inline bool hasIrisPoolOwner(const RcsFileProvider* p)
{
	return p && !p->fixedSceneOnly && p->cookie && p->ready && p->identify
		&& p->hardware && p->submit && p->observe && p->releaseCompleted && p->allowClient;
}
}
#endif
