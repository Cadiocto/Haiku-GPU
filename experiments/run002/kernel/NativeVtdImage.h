// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_VTD_IMAGE_H
#define RENKU_RUN002_NATIVE_VTD_IMAGE_H
#include <KernelExport.h>
#include "VtdSecondLevel.h"

namespace n150_copy {
struct VtdPredecessor;
// This staging owner does not export a physical root or any programming
// operation. A future boot owner must supply the live transfer/revoke proof
// before adding a method to publish an image or use it for DMA.
class NativeVtdImage {
public:
	NativeVtdImage()=default;
	NativeVtdImage(const NativeVtdImage&)=delete;
	NativeVtdImage& operator=(const NativeVtdImage&)=delete;
	status_t prepare(const VtdSlMap*,size_t,unsigned hostBits,uint16_t domain, uint64_t keepPage=0,
		const VtdPredecessor* predecessor=nullptr,VtdAw aw=VtdAw::Three,
		const DmaRange* denied=nullptr,size_t exclusions=0);
	status_t discard();
private:
	friend class NativeTranslatedDma;
	void* fCpu=nullptr;
	size_t fPages=0;
	uint64_t fRoot=0;
	VtdAw fAw=VtdAw::Invalid;
	bool fPublished=false;
	area_id fArea=-1;
};
}
#endif
