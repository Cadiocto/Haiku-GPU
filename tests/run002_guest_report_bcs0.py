#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
from pathlib import Path
import runpy

root = Path(__file__).resolve().parents[1]
verify = runpy.run_path(root / "experiments/run002/boot/verify-guest-report-bcs0.py")["verify"]

base = """RENKU-N150 RUN002 read-only report v5
efi_boot_inventory=valid records=11 bytes=3088 authority=none
pci_8086_46d4_1e50_8039=rejected source=pci.bus_manager matches=0 revision=0
dmar=unknown source=ACPICA stage=not_run status=0
DRHD=unknown RMRR=unknown address_bits=unknown
firmware_scope_0000_00_02_0=unknown source=DMAR (not an OS attachment)
vtd_snapshot=unknown identity_dma_candidate=unknown
boot_layout=unknown boot_area=unknown stride=0 active_scanout=unknown
protected_dma_ranges=unknown dma_owner=unknown ggtt_owner=unknown bcs_owner=unknown bcs_context_46d4=unknown
ggtt_scanout_sample=not_run table_kib=0 pages=0 runs=0 (not ownership)
native_pin_selftest=1 display_owner_module=1 display_owner_state=0 (no GPU DMA)
probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=2
platform_v1=valid version=1 modules=7f live_usb=1 phase=none engine_mask=00 failed_engine=0 parked=0 domain_restored=0 picture=not_checked cap=0000000000000000 ecap=0000000000000000 prior_aw=unknown selected_aw=unknown format_known=0
platform_v2=valid version=2 size=112 reserved=0/0 v1_modules=7f v1_live_usb=1 v1_phase=none v1_engine_mask=00 v1_failed_engine=0 v1_parked=0 v1_domain_restored=0 v1_picture=not_checked v1_cap=0000000000000000 v1_ecap=0000000000000000 v1_prior_aw=unknown v1_selected_aw=unknown v1_format_known=0 first_failure=NONE failure_stage=none native_status=0 cleanup_status=NOT_REPORTED cleanup_native_status=-2147483648 dma_transition=NOT_STARTED gpu_submission=NONE verification=NOT_RUN outcome=NOT_RUN
platform_v3=valid version=3 size=128 cleanup_reported=0 reserved=0 first_failure=NONE failure_stage=none native_status=0 cleanup_status=NOT_REPORTED cleanup_native_status=-2147483648 dma_transition=NOT_STARTED gpu_submission=NONE verification=NOT_RUN outcome=NOT_RUN
cache_policy_v4=valid version=4 size=248 reason=none stage=none item=none valid_flags=00000000 native_status=0 map_mocs_pat_status=-2147483648 map_l3cc_status=-2147483648 owner_state=0 sample_stability=0 selected_pat=4294967295 vm_mocs_pat_state=4294967295 vm_l3cc_state=4294967295 sample0_mocs3=00000000 sample1_mocs3=00000000 sample0_pat=00000000/00000000/00000000/00000000 sample1_pat=00000000/00000000/00000000/00000000 sample0_l3_pair=00000000 sample1_l3_pair=00000000 cleanup_status=-2147483648 cleanup_first_error=-2147483648
candidate_execution=NOT_RUN startup=0 teardown=0 copy_status=0 copy_result=0 color_fill_status=0 color_fill_result=0 submitted_mask=0 verified_mask=0 elapsed_us=0
n150_report_exit=0
candidate_report_exit=0
capture=complete
"""
assert verify(base)

bad_cases = [
    # The disposable second boot must reject the same non-idle
    # snapshots before it starts a single userspace check.
    base.replace("records=11", "records=0"),
    base.replace("records=11", "records=01"),
    base.replace("bytes=3088", "bytes=a1"),
    base.replace("bytes=3088", "bytes=3088 bytes=1"),
    base.replace("bytes=3088", "bytes=0"),
    base.replace("failed_engine=0", "failed_engine=3"),
    base.replace("parked=0", "parked=1"),
    base.replace("domain_restored=0", "domain_restored=1"),
    base.replace("v1_picture=not_checked", "v1_picture=equal"),
    base.replace("active_scanout=unknown", "active_scanout=confirmed"),
    base.replace("ggtt_owner=unknown", "ggtt_owner=confirmed"),
    base.replace("table_kib=0", "table_kib=1024"),
    base.replace("source=DMAR", "source=bad"),
    base.replace("map_mocs_pat_status=-2147483648", "map_mocs_pat_status=0"),
    base.replace("cleanup_native_status=-2147483648", "cleanup_native_status=0"),
    base.replace("failure_stage=none", "failure_stage=prepare"),
    base.replace("sample_stability=0", "sample_stability=1"),
    base.replace("blocker_code=2","blocker_code=5"),
    base.replace("stage=not_run status=0","stage=table_not_found status=-5"),
    base.replace("vtd_snapshot=unknown", "vtd_snapshot=confirmed"),
    base.replace("format_known=0", "format_known=1"),
    base.replace("capture=complete", "capture=complete\x00"),
    base.replace("native_pin_selftest=1", "native_pin_selftest=0"),
    base.replace("native_pin_selftest=1", "native_pin_selftest=2"),
    base.replace("v1_phase=none", "v1_phase=live_boot"),
    base.replace("phase=none", "phase=active"),
    base.replace("candidate_report_exit=0", "candidate_report_exit=2\ncandidate_report_exit=0"),
    base.replace("dma_owner=unknown", "dma_owner=confirmed"),
    base.replace("n150_report_exit=0", "unparsed=yes\nn150_report_exit=0"),
    base.replace("platform_v1=valid", "platform_v1=unavailable"),
    base.replace("platform_v2=valid", "platform_v2=unavailable"),
    base.replace("platform_v3=valid", "platform_v3=unavailable"),
    base.replace("size=128 cleanup_reported=0", "size=129 cleanup_reported=0"),
    base.replace("cache_policy_v4=valid", "cache_policy_v4=unavailable"),
    base.replace("version=2 size=112", "version=3 size=112"),
    base.replace("reserved=0/0", "reserved=1/0"),
    base.replace("v1_modules=7f", "v1_modules=3f"),
    base.replace("first_failure=NONE", "first_failure=TREE_CHANGED"),
    base.replace("outcome=NOT_RUN", "outcome=QUARANTINED"),
    base.replace("cleanup_status=NOT_REPORTED", "cleanup_status=FAILED"),
    base.replace("dma_transition=NOT_STARTED", "dma_transition=QUARANTINED"),
    base.replace("gpu_submission=NONE", "gpu_submission=PUBLISHED"),
    base.replace("submitted_mask=0", "submitted_mask=1"),
    base.replace("verified_mask=0", "verified_mask=1"),
    base.replace("candidate_execution=NOT_RUN", "candidate_execution=BLOCKED"),
    base.replace("matches=0", "matches=1"),
    base.replace("display_owner_state=0", "display_owner_state=2"),
    base.replace("candidate_report_exit=0", "candidate_report_exit=2"),
    base.replace("capture=complete", "capture=failed"),
    base.replace("capture=complete", "capture=complete\nextra=truncated"),
    base.replace("capture=complete", "capture=complete\ncapture=complete"),
]
for bad in bad_cases:
    assert bad != base
    try:
        verify(bad)
    except ValueError:
        pass
    else:
        raise AssertionError("accepted incomplete, malformed or unsafe guest report")
print("PASS: strict BCS0 guest-report regression fixtures")

# TL16 must reject the old 20-line report as a substitute for this client.
build = '0123456789abcdef0123456789abcdef01234567'
stamp = 'candidate_m2_v3=NOT_RUN build=' + build + '\n'
stamped = base.replace('platform_v1=', stamp + 'platform_v1=')
assert verify(stamped, build)
m2_bad = [base, stamped.replace('m2_v3=', 'm2_v2='), stamped.replace(stamp, stamp*2), stamped.replace(build, build[::-1]),
          stamped.replace('m2_v3=NOT_RUN', 'm2_v3=valid'), stamped.replace(stamp, stamp + 'm2_job=1\n')]
m2_bad.extend(sample.replace('platform_v1=', stamp + 'platform_v1=') for sample in bad_cases)
for sample in m2_bad:
    try:
        verify(sample, build)
    except ValueError:
        pass
    else:
        raise AssertionError('accepted guest with stale or incomplete M2 evidence')
print('PASS: M2 foreign VGA, strict build-bound NOT_RUN,',len(m2_bad),'negative mutations')
