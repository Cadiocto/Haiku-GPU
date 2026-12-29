// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_ENGINE_TOPOLOGY_H
#define RENKU_RUN002_NATIVE_ENGINE_TOPOLOGY_H
#include "EngineTopology46d4.h"
#include "NativeCachePolicy.h"
#include "BcsDispatch.h"
namespace n150_copy {
struct RenderPower;
class NativeEngineTopology {
public:
	explicit NativeEngineTopology(CachePowerGuard owner):fOwner(owner) {}
	NativeEngineTopology(const NativeEngineTopology&)=delete;
	NativeEngineTopology& operator=(const NativeEngineTopology&)=delete;
	int32_t open(DmaRange,const BcsLease&);
	bool read(Topology46d4&);
#if defined(N150_DESKTOP_SESSION) && defined(N150_DESKTOP_RCS)
	bool sampleRcsFuses(uint64_t epoch,RenderPower&);
#endif
	int32_t close();
private:
	const CachePowerGuard fOwner;
	BcsLease fLease{};
	int32_t fArea=-1;
	void* fRegisters=nullptr;
};
}
#endif
