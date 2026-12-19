// SPDX-License-Identifier: MIT
#include <KernelExport.h>
#include "NativePinProof.h"

namespace n150_copy {
PinProof nativePinProof()
{
	constexpr unsigned kAreas=2, kPages=2;
	constexpr size_t kBytes=kPages*B_PAGE_SIZE;
	static bool busy=false;
	// Failed deletion latches the diagnostic off. Never grow allocations
	// across repeated read-only requests when the platform refuses cleanup.
	static bool cleanupFailed=false;
	if (__atomic_test_and_set(&busy,__ATOMIC_ACQUIRE)) return PinProof::Busy;
	if (cleanupFailed) {
		__atomic_clear(&busy,__ATOMIC_RELEASE);
		return PinProof::CleanupFailed;
	}
	area_id areas[kAreas]{-1,-1};
	void* cpu[kAreas]{};
	uint64_t phys[kAreas*kPages]{};
	const auto take = [&]() {
		for (unsigned i=0;i<kAreas;++i) {
			areas[i]=create_area("N150 native pin self-test",&cpu[i],B_ANY_KERNEL_ADDRESS,
				kBytes,B_FULL_LOCK,B_KERNEL_READ_AREA|B_KERNEL_WRITE_AREA);
			if (areas[i]<B_OK || !cpu[i]) return PinProof::AreaFailed;
		}
		const auto read = [&](unsigned i,unsigned j,uint64_t& a) {
			physical_entry entry{};
			const auto* p=static_cast<uint8_t*>(cpu[i])+j*B_PAGE_SIZE;
			if (get_memory_map(p,B_PAGE_SIZE,&entry,1)!=B_OK
				|| entry.size!=B_PAGE_SIZE || !entry.address
				|| (entry.address & (B_PAGE_SIZE-1))) return false;
			a=entry.address;
			return true;
		};
		for (unsigned i=0;i<kAreas;++i) for (unsigned j=0;j<kPages;++j) {
			const auto index=i*kPages+j;
			if (!read(i,j,phys[index])) return PinProof::AddressFailed;
			for (unsigned prior=0;prior<index;++prior)
				if (phys[prior]==phys[index]) return PinProof::AddressFailed;
			auto* w=reinterpret_cast<volatile uint32_t*>(
				static_cast<uint8_t*>(cpu[i])+j*B_PAGE_SIZE);
			w[0]=0x9d150200U+index;
			w[B_PAGE_SIZE/sizeof(uint32_t)-1]=~(0x9d150200U+index);
		}
		for (unsigned i=0;i<kAreas;++i) for (unsigned j=0;j<kPages;++j) {
			const auto index=i*kPages+j;
			uint64_t back=0;
			const auto* w=reinterpret_cast<const volatile uint32_t*>(
				static_cast<uint8_t*>(cpu[i])+j*B_PAGE_SIZE);
			if (!read(i,j,back) || back!=phys[index] || w[0]!=0x9d150200U+index
				|| w[B_PAGE_SIZE/sizeof(uint32_t)-1]!=~(0x9d150200U+index))
				return PinProof::Changed;
		}
		return PinProof::NativePass; // VM/pin only. GPU mapper was not called.
	};
	auto result=take();
	for (unsigned i=0;i<kAreas;++i) {
		if (areas[i]>=B_OK && delete_area(areas[i])!=B_OK)
			cleanupFailed=true;
	}
	if (cleanupFailed) result=PinProof::CleanupFailed;
	__atomic_clear(&busy,__ATOMIC_RELEASE);
	return result;
}
}
