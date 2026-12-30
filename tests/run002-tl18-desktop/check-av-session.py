#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the complete --suite-av action against deterministic host endpoints."""
import importlib.util
import os
from pathlib import Path
import shlex
import subprocess as sp
import sys
import tempfile

here = Path(__file__).resolve().parent
app = Path(sys.argv[1]).resolve() / "src/apps/mediaplayer"
integration = here.parents[1] / "experiments/run002/integration"
spec = importlib.util.spec_from_file_location("check", integration/"review-av.py")
reader = importlib.util.module_from_spec(spec)
spec.loader.exec_module(reader)
with tempfile.TemporaryDirectory() as work:
    temp = Path(work)
    for name in ("N150AVPlayback.h", "N150AVStats.h", "N150PlaybackTrace.h"):
        unit = app/"media_node_framework"/name if name == "N150PlaybackTrace.h" else app/name
        assert unit.read_bytes() == (integration/name).read_bytes()
        (temp/name).write_bytes(unit.read_bytes())
    for name in ("Controller EventQueue FilePlaylistItem VideoView Application Bitmap MediaRoster "
                 "Screen TimeSource Window OS Referenceable").split():
        (temp/(name+".h")).touch()
    binary = temp/"av"
    sp.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
            "-I", temp, *shlex.split(os.environ.get("PLAYBACK_FLAGS", "")),
            here/"av-session.cpp", "-o", binary], check=True)
    for mode in ("ok", "missing", "roster", "virtual", "system", "wrong_clock", "mixer",
                 "broken", "stale", "stopped", "missing_clip", "bad_clip", "view_lock"):
        run = sp.run([binary, mode], capture_output=True, text=True, timeout=5)
        rc = 0 if mode=="ok" else 1 if mode=="missing_clip" else 2
        assert run.returncode == rc, (mode, run.returncode, run.stdout, run.stderr[-512:])
        assert run.stdout.count("N150_AV_RESULT ") == 1
        assert "closed=1 decode=CPU speaker=UNMEASURED scanout=UNMEASURED hardware_verdict=NONE" in run.stdout
        capture_text = run.stderr + run.stdout
        if rc != 1:
            info = reader.evaluate_capture(capture_text)
            assert info["state"] == ("RECORDED" if rc==0 else "BLOCKED")
        if mode=="ok":
            assert info["metrics"]["views"] == info["metrics"]["paired"] == 400
            for before, after in (("views=400", "views=399"), ("clock=2", "clock=3"),
                                  ("state=RECORDED", "state=PASS"), ("PAUSE_REQUEST", "VIDEO_SKIP"),
                                  ("N150_TIMING_V1_END", "LOST_END"), ("reopened=1", "reopened=0"),
                                  ("abs_av_p99_us=40000", "abs_av_p99_us=0"), ("paired=400", "paired=399")):
                assert before in capture_text
                try:
                    reader.evaluate_capture(capture_text.replace(before, after, 1))
                except ValueError:
                    continue
                raise AssertionError("accepted mutation "+before)
            assert "state=RECORDED phase=complete" in run.stdout
            assert "views=400" in run.stdout and "paired=400 abs_av_p95_us=0 abs_av_p99_us=40000" in run.stdout
            assert "paused=1 seeks=1 opens=3 reopened=1" in run.stdout
            capture = temp/"av.log"
            capture.write_text(run.stderr+run.stdout)
            sp.run([sys.executable, "-B", integration/"review-playback.py", capture], check=True, stdout=sp.DEVNULL)
        else:
            assert "state=RECORDED" not in run.stdout
    print("AV_SESSION_HOST=PASS model_frames=400 negative=12 tamper_rejected=8 decoded_label_tests=1200 "
          "clock=MOCK media=MOCK closed=1 GPU=NOT_RUN")
