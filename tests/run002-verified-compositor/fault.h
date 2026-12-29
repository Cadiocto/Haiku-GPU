// SPDX-License-Identifier: MIT
#pragma once
enum Failure { NoFailure, FailOpen, FailAcquire, Alias, BackendLost, NoWrite,
	LostAfter, NoProof, Stale, BadPixel, Deferred };
extern Failure fault;
