// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_VTD_AML_FENCE_H
#define RENKU_RUN002_VTD_AML_FENCE_H
#include <stdint.h>
#include <stddef.h>

namespace n150_copy {
struct AmlRange { uint64_t base,bytes; };
enum class AmlWriter : uint8_t { SystemMemory, Pci, ConfigPort, Power };
// The caller serializes transitions with a spin lock, never the underlying
// potentially sleeping operation. Lease admission fails while any monitored
// operation is in flight, including one admitted before the protected list
// was configured. Does not synchronize SMM, a hypervisor or arbitrary KMDs.
class VtdAmlFence {
public:
	bool hold(uint64_t epoch,const AmlRange* r,size_t count)
	{
		if (!epoch || epoch<=fPrevious || fEpoch || fWriters || fTerminal
			|| !r || count<2 || count>kMax) return false;
		for (size_t i=0;i<count;++i) {
			if (!r[i].base || !r[i].bytes || ((r[i].base|r[i].bytes)&4095)
				|| r[i].base>=kLimit || r[i].bytes>kLimit-r[i].base) return false;
			for (size_t j=0;j<i;++j)
				if (overlap(r[i].base,r[i].bytes,r[j])) return false;
		}
		for (size_t i=0;i<count;++i) fRanges[i]=r[i];
		fCount=count; fPrevious=fEpoch=epoch;
		return true;
	}
	bool live(uint64_t epoch) const { return epoch && epoch==fEpoch && !fTerminal; }
	bool drop(uint64_t epoch)
	{
		if (!live(epoch)) return false;
		fEpoch=0; fCount=0;
		return true;
	}
	bool begin(AmlWriter writer,uint64_t base,uint64_t bytes)
	{
		if (!bytes || bytes>UINT64_MAX-base || fWriters==UINT32_MAX) return false;
		bool protectedWrite=writer!=AmlWriter::SystemMemory;
		if (writer==AmlWriter::SystemMemory)
			for (size_t i=0;i<fCount;++i) protectedWrite|=overlap(base,bytes,fRanges[i]);
		if (fEpoch && !fTerminal && protectedWrite) return false;
		++fWriters;
		return true;
	}
	void end() { if (fWriters) --fWriters; else fTerminal=true; }
	// Terminal S5/reset is never delayed by a wedged diagnostic job.
	// All positive platform checks immediately fail; resources stay pinned.
	void terminal() { fTerminal=true; }
	bool resident() const { return fEpoch!=0; }
private:
	static bool overlap(uint64_t base,uint64_t bytes,AmlRange r)
	{ return base < r.base+r.bytes && r.base < base+bytes; }
	static constexpr uint64_t kLimit=UINT64_C(1)<<39;
	static constexpr size_t kMax=6;
	AmlRange fRanges[kMax]{};
	uint64_t fEpoch=0,fPrevious=0;
	size_t fCount=0;
	uint32_t fWriters=0;
	bool fTerminal=false;
};
}
#endif
