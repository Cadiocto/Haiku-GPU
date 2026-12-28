// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_IRIS_RECEIPTS_H
#define RENKU_RUN002_IRIS_RECEIPTS_H
#include <stdint.h>

// The narrow query is on the current pipe_screen's owned DRM descriptor.
// The cookie is a changing, non-secret per-open generation, not a handle.
// Separate RCS receipts count this file's completed EXECBUFFER2 render
// requests only. Never count CPU paths, a queued request or another client.
namespace n150_gl {
struct RcsReceipt {
	uint32_t version,bytes;
	uint64_t openGeneration,submitted,completed;
	uint64_t faults,resets;
	bool valid() const {
		return version==1 && bytes==sizeof(*this) && openGeneration
			&& submitted>=completed && !faults && !resets;
	}
};
static_assert(sizeof(RcsReceipt)==48);

class RcsFrames {
public:
	bool begin(const RcsReceipt& s) {
		if (fOpen || !s.valid() || s.openGeneration==fLastOpen) return false;
		fPrev=s;
		fOpen=true;
		return true;
	}
	bool accept(const RcsReceipt& s) {
		if (!fOpen || !s.valid() || s.openGeneration!=fPrev.openGeneration
			|| s.submitted<=fPrev.submitted || s.completed<=fPrev.submitted) {
			fOpen=false;
			return false;
		}
		++fFrames;
		fPrev=s;
		return true;
	}
	bool end() {
		if (!fOpen) return false;
		fOpen=false;
		fLastOpen=fPrev.openGeneration;
		return true;
	}
	unsigned frames() const { return fFrames; }
private:
	RcsReceipt fPrev{};
	uint64_t fLastOpen=0;
	unsigned fFrames=0;
	bool fOpen=false;
};
}
#endif
