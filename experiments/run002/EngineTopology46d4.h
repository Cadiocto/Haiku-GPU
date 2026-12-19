// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_ENGINE_TOPOLOGY_46D4_H
#define RENKU_RUN002_ENGINE_TOPOLOGY_46D4_H
#include <stdint.h>
namespace n150_copy {
struct Topology46d4 {
	uint64_t epoch=0;
	uint32_t geometryDss=0;
	uint8_t vcsPhysical=0,vecsPhysical=0;
	bool canStageRcs() const { return epoch && geometryDss; }
	bool vcsPresent(unsigned instance) const {
		return epoch && instance<8 && (vcsPhysical&(1u<<instance));
	}
};
struct TopologyFuseWords {
	uint32_t geometryDss,mediaDisable;
};
// ADL-N's ADL-P engine-mask ceiling is RCS0/BCS0/VECS0/VCS0/VCS2.
// Bit meaning is disable on media IP 12.0, unlike >=12.55. A fused
// physical VCS2 must not be relabelled VCS1 or treated as a codec feature.
// A positive result is topology only, not a submission or codec capability.
inline bool topology46d4(uint16_t device,uint16_t subsystemVendor,uint16_t subsystem,
	uint8_t revision,uint64_t epoch,TopologyFuseWords a,TopologyFuseWords b,Topology46d4& out)
{
	if (device!=0x46d4 || subsystemVendor!=0x1e50 || subsystem!=0x8039
		|| revision || !epoch || a.geometryDss!=b.geometryDss || a.mediaDisable!=b.mediaDisable
		|| a.geometryDss==UINT32_MAX || a.mediaDisable==UINT32_MAX) return false;
	const auto enabled=~a.mediaDisable;
	out={epoch,a.geometryDss,uint8_t(enabled&0x05),uint8_t((enabled>>16)&1)};
	return true;
}
}
#endif
