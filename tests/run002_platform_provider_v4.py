#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-file integration invariants for the V4 provider and callback chain."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
run = root / "experiments/run002"
kernel = run / "kernel"
platform = (kernel / "Platform46d4.cpp").read_text()
evidence = (kernel / "PlatformEvidence.h").read_text()
handoff = (kernel / "NativeTranslatedDma.h").read_text()
translated = (kernel / "NativeTranslatedDma.cpp").read_text()
dma = (run / "DmaSession.h").read_text()
copy_session = (kernel / "NativeCopySession.cpp").read_text()
cache = (kernel / "NativeCachePolicy.cpp").read_text()
report_driver = (kernel / "Run002ReportDriver.cpp").read_text()
access = (kernel / "PlatformReportAccess.h").read_text()
cli = (kernel / "n150-candidate-report.cpp").read_text()
state = (kernel / "CachePolicyReportState.h").read_text()
bcs_stage = (run / "boot/stage-source-bcs0.sh").read_text()
full_stage = (kernel / "stage-source.sh").read_text()
jam = (kernel / "Jamfile.bcs0").read_text()

# Frozen layouts: the V3 structure is not edited to accommodate V4.
for token in (
    'sizeof(n150_platform_status)==64',
    'sizeof(n150_platform_status_v2)==112',
    'sizeof(n150_platform_status_v3)==128',
    'sizeof(n150_platform_status_v4)==248',
    'offsetof(n150_platform_status_v4,version)==128',
    'offsetof(n150_platform_status_v4,cache)==136',
    'offsetof(n150_platform_status_v4,reserved)==240',
    'offsetof(n150_platform_status_v4,reserved2)==244',
):
    assert token in evidence, token
v3_helper_begin = platform.index("void snapshotLockedV3(")
v3_begin = platform.index("status_t diagnosticsV3(", v3_helper_begin)
v4_begin = platform.index("status_t diagnosticsV4(", v3_begin)
assert "out->reserved=0;" in platform[v3_helper_begin:v3_begin]
assert "reserved2" not in platform[v3_begin:v4_begin]

# V4 is a registered read-only module with a V3-independent snapshot and
# the same retained contract-provider lifetime/refcount callbacks.
assert "n150_platform_report_v4_info sReportV4" in platform
assert "RENKU_N150_PLATFORM_REPORT_V4,0,reportOps" in platform
# The three public positions stay fixed. Only the private desktop
# profile exports the peer transaction, at a fourth, independent slot.
table = """module_info* modules[]={&sContract.info,&sReport.info,&sReportV4.info,
#ifdef N150_DESKTOP_SESSION
	&sPeerControl.info,
#ifdef N150_DESKTOP_LIVE_PORTS
	&sRegistration.info,&sIrisTable.info,&sMediaTable.info,
#endif
#endif
	nullptr};"""
assert platform.count("module_info* modules[]") == 1 and platform.count(table) == 1
assert "sPeerControl={{RENKU_N150_PEER_CONTROL,0,reportOps}," in platform
assert "pausePeer,peerHeld,resumePeer,sampleRender};" in platform
assert "get_module(RENKU_N150_PLATFORM_CONTRACT" in platform
assert "put_module(RENKU_N150_PLATFORM_CONTRACT)" in platform
assert "sReport={{RENKU_N150_PLATFORM_REPORT_V3,0,reportOps},diagnosticsV3}" in platform
assert "sReportV4={{RENKU_N150_PLATFORM_REPORT_V4,0,reportOps},diagnosticsV4}" in platform
assert "sCachePolicyReport.snapshot(v3,*out);" in platform
diagnostics_v4 = platform[platform.index("status_t diagnosticsV4("):platform.index("status_t reportOps", platform.index("status_t diagnosticsV4("))]
assert "n150_valid_platform_status_v4(*out)" in diagnostics_v4
assert "out.version=4;" in state and "out.size=sizeof(out);" in state

# The only production NativeTranslatedHandoff aggregate carries cachePolicy.
assert "bool complete() const" in handoff and "&& cachePolicy && workStatus && enter && leave && confirm && original && requestLegacy;" in handoff
translation = platform[platform.index("status_t translation("):platform.index("status_t diagnostics(", platform.index("status_t translation("))]
assert "*out={&sEngines.clock(),grant,parked,reserved,park,unpark,record,failure,dmaState,cleanup,cachePolicy,workStatus,enter,leave,confirm,&sEngines.baseline(),requestLegacy};" in translation
assert "return cookie && grant" in handoff
assert "fRegisters(io(this),p.cookie)" in translated
assert "out.power={translated.cookie,power};" in (kernel / "CandidateVendorProfile.cpp").read_text()
assert "TransitionClock.h" in bcs_stage
assert "cachePolicy(void*,uint64_t e,const CachePolicyDiagnostic& evidence)" in platform
assert "!sEpoch || e!=sEpoch || !sGranted" in platform
assert "sCachePolicyReport.record(sEpoch,sGranted,e,evidence,B_BAD_DATA)" in platform
assert "callbackEpoch" in state and "activeEpoch!=callbackEpoch" in state
assert "fEpoch!=activeEpoch" in state and "fEvidence.cleanupFirstError" in state

# The retained owner epoch is preserved through every callback hop.
assert "cachePolicyFn)(void*,uint64_t,const CachePolicyDiagnostic&)" in dma
assert "&& cachePolicyFn" in dma
assert "reportCachePolicy(uint64_t epoch,const CachePolicyDiagnostic& evidence)" in dma
assert "static_cast<T*>(p)->reportCachePolicy(epoch,evidence)" in dma
assert "reportCachePolicy(uint64_t epoch,const CachePolicyDiagnostic& evidence)" in translated
assert "epoch!=fDiagnosticEpoch" in translated
assert "fHandoff.cachePolicy(fHandoff.cookie,epoch,evidence)" in translated
assert "fDma.reportCachePolicy(epoch,evidence)" in copy_session
assert "fEpoch=epoch;" in cache

# The ioctl obtains the V4 provider through a paired get_module/put_module
# adapter, then uses the same helper tested in a host executable.
assert '#include "PlatformReportAccess.h"' in report_driver
assert "get_module(RENKU_N150_PLATFORM_REPORT_V4" in report_driver
assert "put_module(RENKU_N150_PLATFORM_REPORT_V4)" in report_driver
assert "n150_read_platform_v4_snapshot(" in report_driver
# The module reference is cookie-scoped and must have one typed acquire/release
# pair. A stale untracked helper overload breaks the native C++ build and can
# bypass the held-state bookkeeping.
assert report_driver.count("status_t acquirePlatformReportV4(") == 1
assert report_driver.count("status_t releasePlatformReportV4(") == 1
assert "void releasePlatformReportV4(" not in report_driver
assert "n150_platform_report_v4_info** out" not in report_driver
lease = report_driver[
    report_driver.index("struct PlatformReportV4ModuleLease"):
    report_driver.index("status_t readPlatformV4(")
]
assert "bool held=false;" in lease
assert "if (!snapshot || lease.held) return B_BAD_VALUE;" in lease
assert "if (!lease.held) return B_BAD_VALUE;" in lease
assert "if (status==B_OK)" in lease
assert "lease.provider=nullptr;" in lease and "lease.held=false;" in lease
assert "access.release(access.cookie);" in access
assert "n150_valid_presence_v4(local)" in access

# The candidate CLI independently requests V1/V2/V3/V4; no silent V4 fallback.
for token in (
    "RENKU_N150_READ_PLATFORM",
    "RENKU_N150_READ_PLATFORM_V2",
    "RENKU_N150_READ_PLATFORM_V3",
    "RENKU_N150_READ_PLATFORM_V4",
    "!haveV3",
    "!haveV4",
    "N150_ALLOW_LEGACY_REPORT",
    "diagnostic_profile=legacy_incomplete v4_required=1",
    "return 5;",
):
    assert token in cli, token

# Both BCS0 and historical full-source staging must ship both diagnostic headers.
for token in ("CachePolicyEvidence.h", "CachePolicyReportState.h", "PlatformReportAccess.h"):
    assert token in bcs_stage, ("BCS0 stage missing " + token)
    assert token in full_stage, ("full stage missing " + token)
for token in ("NativeCachePolicy.cpp", "NativeTranslatedDma.cpp", "Platform46d4.cpp", "Run002ReportDriver.cpp"):
    assert token in jam, ("BCS0 Jamfile missing " + token)

print("PASS: V4 provider registration, V3 freeze, get_module lifecycle and epoch callback chain")
