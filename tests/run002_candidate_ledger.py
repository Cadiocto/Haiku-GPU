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
assert m.classify(report(bad_clock)) == "FAILED"
assert m.classify(report(pass_row)) == "HARDWARE_PASSED"  # synthetic consistency only
for bad in (report(pass_row.replace("HARDWARE_PASSED", "FAILED")),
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
