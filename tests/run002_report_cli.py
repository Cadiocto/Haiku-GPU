#!/usr/bin/env python3
from pathlib import Path
source = Path("experiments/run002/kernel/n150-candidate-report.cpp").read_text()
assert 'printf("platform_v1=' in source
assert 'puts("platform_v1=unavailable")' in source
assert 'printf("platform_v2=valid first_failure=' in source
assert 'platform_v2=unavailable first_failure=' in source
assert 'printf("platform_v2=%s' not in source

profile = Path("experiments/run002/kernel/CandidateVendorProfile.cpp").read_text()
assert "contract->diagnosticsV2!=nullptr" in profile
assert "if (described!=B_OK) return fail(described," in profile
assert "if (translatedStatus!=B_OK) return fail(translatedStatus," in profile
assert "n150_candidate_contract_callbacks_complete(" in profile

provider = Path("experiments/run002/kernel/Platform46d4.cpp").read_text()
describe = provider[provider.index("status_t describe("):provider.index("status_t retain(")]
retain = provider[provider.index("status_t retain("):provider.index("bool grant(")]
for code in ("N150_FAIL_WRONG_SCOPE", "N150_FAIL_DMAR_SNAPSHOT_FAILED",
             "N150_FAIL_IDENTITY_LEASE_REJECTED", "N150_FAIL_SCANOUT_MISMATCH",
             "N150_FAIL_APERTURE_UNAVAILABLE", "N150_FAIL_PROFILE_MISMATCH"):
    assert code in describe, code
cleanup_refusal = provider[provider.index("void cleanupRefusal("):provider.index("status_t describe(")]
assert "N150_FAIL_CLEANUP_FAILED" in cleanup_refusal
latch = provider[provider.index("void latchFailure("):provider.index("void dmaState(")]
assert "sTried=true;" in latch
for code in ("N150_FAIL_PROFILE_MISMATCH", "N150_FAIL_ROUTE_LEASE_LOST",
             "N150_FAIL_WRONG_SCOPE", "N150_FAIL_IDENTITY_LEASE_REJECTED",
             "N150_FAIL_SCANOUT_MISMATCH"):
    assert code in retain, code

session = Path("experiments/run002/kernel/NativeCopySession.cpp").read_text()
assert "fDma.failStart(" in session
assert "fDma.reportFailure(" in session
print("PASS: provider refusal map, profile status and NativeCopySession source contracts")
print("PASS: candidate report distinguishes platform_v1 and platform_v2")
