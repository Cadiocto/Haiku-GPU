// SPDX-License-Identifier: MIT
#ifndef RENKU_RUN002_CANDIDATE_CONTRACT_GATE_H
#define RENKU_RUN002_CANDIDATE_CONTRACT_GATE_H

inline bool n150_candidate_contract_callbacks_complete(
	bool describe,bool retain,bool check,bool release,bool translation,
	bool diagnostics,bool diagnosticsV2,bool latchFailure)
{
	return describe && retain && check && release && translation
		&& diagnostics && diagnosticsV2 && latchFailure;
}
#endif
