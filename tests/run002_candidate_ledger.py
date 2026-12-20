#!/usr/bin/env python3
import importlib.util
from pathlib import Path

path = Path(__file__).resolve().parents[1] / "experiments/run002/kernel/classify-candidate.py"
spec = importlib.util.spec_from_file_location("candidate_ledger", path)
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)

pass_row = ("candidate_execution=HARDWARE_PASSED startup=0 teardown=0 copy_status=8 copy_result=0 "
            "color_fill_status=8 color_fill_result=0 submitted_mask=3 verified_mask=3 elapsed_us=3900")
blocked = ("candidate_execution=BLOCKED startup=-1 teardown=0 copy_status=1 copy_result=1 "
           "color_fill_status=1 color_fill_result=1 submitted_mask=0 verified_mask=0 elapsed_us=1")
def report(*rows): return "\n".join((m.EXACT,*rows,"capture=complete",""))
assert m.classify(report()) == "NOT_RUN"
assert m.classify(report(blocked)) == "BLOCKED"
bad_clock = pass_row.replace("HARDWARE_PASSED", "FAILED").replace("elapsed_us=3900", "elapsed_us=0")
try:
    m.classify(report(bad_clock))
except ValueError:
    pass
else:
    raise AssertionError("contradictory failed ledger was accepted")
valid_failed = (pass_row.replace("HARDWARE_PASSED", "FAILED")
                .replace("copy_status=8", "copy_status=4")
                .replace("copy_result=0", "copy_result=2")
                .replace("verified_mask=3", "verified_mask=2"))
assert m.classify(report(valid_failed)) == "FAILED"
platform = ("platform_v2=loaded modules=7f live_usb=1 phase=complete "
            "engine_mask=07 failed_engine=0 parked=1 domain_restored=1 picture=equal")
walk = "IGD CAP=01c0000c40660462 ECAP=0000029a00f0505e SAGAW=04 MGAW=39 prior_AW=absent selected_AW=2"
assert m.classify(report(platform, walk, pass_row)) == "HARDWARE_PASSED"  # synthetic only
for bad in (report(pass_row), report(platform, pass_row),
            report(platform.replace("picture=equal", "picture=changed_or_unreadable"), walk, pass_row),
            report(platform.replace("domain_restored=1", "domain_restored=0"), walk, pass_row),
            report(platform, walk.replace("selected_AW=2", "selected_AW=1"), pass_row),
            report(pass_row.replace("HARDWARE_PASSED", "FAILED")),
            report(pass_row, blocked), report(pass_row).replace(m.EXACT,"foreign"),
            report(pass_row).replace("verified_mask=3","verified_mask=1"),
            report(pass_row).replace("elapsed_us=3900","elapsed_us=0"),
            report(pass_row).replace("color_fill_result=0","color_fill_result=5"),
            report(pass_row).replace("teardown=0","teardown=-4")):
    try:
        m.classify(bad)
    except ValueError:
        pass
    else:
        raise AssertionError("candidate false positive")
print("PASS: synthetic candidate ledger rejects missing board, duplicate, contradictory and partial evidence")
