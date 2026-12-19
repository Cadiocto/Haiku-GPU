// SPDX-License-Identifier: MIT
#include "IdentityDmaOwner.h"

namespace n150_copy {
namespace {
class TryLock {
public:
	explicit TryLock(bool& flag) : fFlag(flag),
		fHeld(!__atomic_test_and_set(&flag,__ATOMIC_ACQUIRE)) {}
	~TryLock() { if (fHeld) __atomic_clear(&fFlag,__ATOMIC_RELEASE); }
	explicit operator bool() const { return fHeld; }
private:
	bool& fFlag;
	bool fHeld;
};
}

bool IdentityDmaOwner::buildPolicy(const IdentityInventory& p)
{
	fCount = 0;
	// Only the fully resolved N150 rev2 inventory. In particular root-bus
	// enumeration is not evidence that a Renku logical domain is ACPI seg 0.
	if (!p.epoch || p.epoch <= fLastEpoch || !p.segmentVerified
		|| p.pciSegment != 0 || !p.translationHeld || !p.completeScanout
		|| !p.scanoutPages || !p.scanoutCount || p.scanoutCount > 58
		|| p.dmar.addressBits != 39 || p.dmar.unitCount != 2 || p.dmar.rangeCount != 1
		|| !p.dmar.units[0].endpointN150 || p.dmar.units[0].includeAll
		|| p.dmar.units[1].endpointN150 || !p.dmar.units[1].includeAll
		|| p.dmar.units[0].segment != 0 || p.dmar.units[1].segment != 0
		|| assessIdentityDma(p.dmar,nullptr,0) != IdentityDma::UnknownStatus)
		return false;
	const auto add = [&](DmaRange r) {
		if (!r.bytes || ((r.start | r.bytes) & (kGpuPage - 1))
			|| r.start >= kVaLimit || r.bytes > kVaLimit - r.start || fCount >= 64)
			return false;
		fExclusions[fCount++] = r;
		return true;
	};
	if (!add(p.bar0) || !add(p.bar2) || !add(p.stolen) || !add(p.dmar.reserved[0]))
		return false;
	const auto overlaps = [](DmaRange a,DmaRange b) {
		return a.start < b.start+b.bytes && b.start < a.start+a.bytes;
	};
	if (overlaps(p.bar0,p.bar2) || overlaps(p.bar0,p.stolen) || overlaps(p.bar2,p.stolen))
		return false;
	for (unsigned i = 0; i < p.dmar.unitCount; ++i) {
		const DmaRange r{p.dmar.units[i].mmio,kGpuPage};
		if (!add(r) || overlaps(r,p.bar0) || overlaps(r,p.bar2)
			|| overlaps(r,p.stolen) || overlaps(r,p.dmar.reserved[0])) return false;
	}
	constexpr uint64_t frameSize = 4800*1920; // Exact RC2 boot scanout layout.
	uint64_t length = 0;
	for (size_t i = 0; i < p.scanoutCount; ++i) {
		const auto& r = p.scanoutPages[i];
		if (!add(r) || r.bytes > frameSize - length || overlaps(r,p.bar0) || overlaps(r,p.bar2))
			return false;
		for (size_t j = 0; j < i; ++j)
			if (overlaps(r,p.scanoutPages[j])) return false;
		length += r.bytes;
	}
	if (length != frameSize) return false;
	return true;
}

IdentityLeaseResult IdentityDmaOwner::acquire()
{
	TryLock lock(fLock);
	if (!lock || fRetained) return IdentityLeaseResult::Busy;
	if (!fBackend.retain || !fBackend.observe || !fBackend.release)
		return IdentityLeaseResult::Unsupported;
	fData = {};
	if (!fBackend.retain(fBackend.cookie,fData))
		return IdentityLeaseResult::Unsupported;
	fRetained = true;
	if (buildPolicy(fData)) {
		fLastEpoch = fData.epoch;
		fReady = true;
		if (verifyLocked(fData.epoch)) return IdentityLeaseResult::Ready;
	}
	return releaseLocked() ? IdentityLeaseResult::Stale : IdentityLeaseResult::CleanupPending;
}

bool IdentityDmaOwner::verifyLocked(uint64_t epoch)
{
	if (!fRetained || !fReady || fData.epoch != epoch) return false;
	DrhdObservation reads[16]{};
	if (fBackend.observe(fBackend.cookie,epoch,fData.dmar,reads,fData.dmar.unitCount)
		&& assessIdentityDma(fData.dmar,reads,fData.dmar.unitCount) == IdentityDma::Candidate)
		return true;
	// No silent reuse even if TES returns to zero or topology changes back.
	fReady = false;
	return false;
}

uint64_t IdentityDmaOwner::epoch()
{
	TryLock lock(fLock);
	return lock && fRetained && fReady ? fData.epoch : 0;
}

bool IdentityDmaOwner::verify(uint64_t epoch)
{
	TryLock lock(fLock);
	return lock && verifyLocked(epoch);
}

CopyMemoryPolicy IdentityDmaOwner::policy(uint64_t epoch)
{
	TryLock lock(fLock);
	if (!lock || !verifyLocked(epoch)) return {};
	const AddressRestrictions exclusions{fExclusions,fCount,kVaLimit};
	return {exclusions,exclusions};
}

bool IdentityDmaOwner::releaseLocked()
{
	if (!fRetained) return true;
	if (fAttached) return false;
	fReady = false;
	if (!fBackend.release(fBackend.cookie,fData.epoch)) return false;
	fRetained = false;
	fData = {};
	fCount = 0;
	return true;
}

bool IdentityDmaOwner::release()
{
	TryLock lock(fLock);
	return lock && releaseLocked();
}

DmaOwner IdentityDmaOwner::callbacks()
{
	return {this,attach,map,detach,[](void* who) {
		auto& d = *static_cast<IdentityDmaOwner*>(who);
		TryLock lock(d.fLock);
		return lock && d.fAttached && d.verifyLocked(d.fData.epoch);
	}};
}

bool IdentityDmaOwner::attach(void* who)
{
	auto& d = *static_cast<IdentityDmaOwner*>(who);
	TryLock lock(d.fLock);
	if (!lock || d.fAttached || !d.verifyLocked(d.fData.epoch)) return false;
	d.fAttached = true;
	return true;
}

bool IdentityDmaOwner::map(void* who, uint64_t physical, uint64_t& device)
{
	auto& d = *static_cast<IdentityDmaOwner*>(who);
	TryLock lock(d.fLock);
	if (!lock || !d.fAttached || !validDmaPage(physical) || !d.verifyLocked(d.fData.epoch))
		return false;
	for (size_t i = 0; i < d.fCount; ++i)
		if (intersectsDmaPage(physical,d.fExclusions[i])) return false;
	// CopyJob calls this only from its B_FULL_LOCK native kernel area.
	// No IOVA is created, remapped or revoked by this identity backend.
	device = physical;
	return true;
}

bool IdentityDmaOwner::detach(void* who)
{
	auto& d = *static_cast<IdentityDmaOwner*>(who);
	TryLock lock(d.fLock);
	if (!lock || !d.fAttached) return false;
	d.fAttached = false;
	return true;
}

} // namespace n150_copy
