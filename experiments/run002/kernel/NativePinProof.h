// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_NATIVE_PIN_PROOF_H
#define RENKU_RUN002_NATIVE_PIN_PROOF_H
#include <stdint.h>
namespace n150_copy {
enum class PinProof : uint32_t { NotRun, NativePass, AreaFailed, AddressFailed,
	Changed, CleanupFailed, Busy };
PinProof nativePinProof();
}
#endif
