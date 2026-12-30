#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Require the complete 60 s VLD model and reject mixed CPU evidence."""
import importlib.util
from pathlib import Path
import re
import sys

here = Path(__file__).resolve().parent
path = here.parents[1] / "experiments/run002/integration/review-av.py"
spec = importlib.util.spec_from_file_location("check", path)
reader = importlib.util.module_from_spec(spec)
spec.loader.exec_module(reader)
log = Path(sys.argv[1]).read_text()
info = reader.evaluate_capture(log, 60, vld=True)
m = info["metrics"]
w = info["worker"]
assert w["frames"] == 3780 and w["model"] and w["ram_bytes"] == 3780*3110400
assert w["engine_verdict"] == info["hardware_verdict"] == "NONE"
assert m["views"] == m["paired"] == 3600 and m["window_us"] == m["audio_covered_us"] == 60000000
assert m["abs_av_p99_us"] == m["bad_ids"] == m["repeated_ids"] == m["skipped_ids"] == 0
assert re.search(r"^VLD_MODEL cpu_pixels=1 staged=3780 idr=63 p=3717 reuse=[1-9][0-9]+ VCS=NOT_RUN$",
                 log, re.MULTILINE)
assert "COPY_V3 frames=3780 images=1 maps=3780 closed=1" in log
for old, new in (("ram_bytes=", "ram_bytes=1"), ("VLD_FRAME", "VLD_CLOSE"),
                 ("VLD_OPEN", "VLD_FRAME"), ("VLD_CLOSE", "VLD_LOST"),
                 ("decode=PRIVATE_VLD", "decode=CPU"), ("close=OK", "close=FAIL"),
                 (str(w["pid"])+" 17000 3110400 ", str(w["pid"])+" 16000 3110400 "),
                 ("N150_MEDIAKIT open", "N150_MEDIAKIT source=cpu\nN150_MEDIAKIT open")):
    assert old in log, old
    try:
        reader.evaluate_capture(log.replace(old, new, 1), 60, vld=True)
    except ValueError:
        continue
    raise AssertionError("accepted changed VLD capture "+old)
for fps, vld in ((60,False), (30,True), (0,True)):
    try:
        reader.evaluate_capture(log, fps, vld=vld)
    except ValueError:
        continue
    raise AssertionError("wrong capture route accepted")
print("AV_VLD_HOST=PASS model=1 frames=3780 views=3600 paired=3600 yuv=CPU_REFERENCE "
      "mixer=MOCK clock=MOCK altered=8 wrong_route=3 VCS=NOT_RUN")
