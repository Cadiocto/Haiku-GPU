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
    for name in ("N150AVPlayback.h", "N150AVStats.h", "N150AVMinute.h", "N150PlaybackTrace.h"):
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
            assert info["delivery"]["route_checks"] == 8 and info["delivery"]["app_server_logical"] == []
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
    for mode, fps in (("ok", 30), ("ok", 60), ("delay", 30), ("cpu_missing", 30),
                      ("cpu_bad", 30), ("missing", 60), ("muted", 30), ("stale", 60),
                      ("phase_delay", 30), ("gap", 30), ("partial", 30),
                      ("wrong_size", 60), ("wrong_rate", 60), ("wrong_pcm", 30),
                      ("wildcard", 30), ("partial_buffer", 60), ("mismatch", 30),
                      ("change", 60), ("rebind", 30), ("read_failure", 60),
                      ("stale_pixels", 30), ("bad_channel", 60), ("moved", 30)):
        run = sp.run([binary, mode, str(fps)], capture_output=True, timeout=15)
        rc = 0 if mode in ("ok", "delay", "phase_delay", "gap") else 2
        assert run.returncode == rc, (mode, fps, run.returncode, run.stdout, run.stderr[-512:])
        log = run.stderr + run.stdout
        info = reader.evaluate_capture(log, fps)
        assert info["fps"] == fps and info["state"] == ("RECORDED" if not rc else "BLOCKED")
        if rc:
            continue
        d = info["delivery"]
        assert d["route_checks"] == 6 and d["mixer_input"]["rate_millihz"] == 48000000
        assert d["physical_output"] == dict(node=2, rate_millihz=44100000, channels=2,
                                             format=2, buffer_bytes=4096)
        assert [x["id"] for x in d["app_server_logical"]] == [fps*18//10-1, (fps*251+3)//4-1]
        m = info["metrics"]
        assert m["fps"] == fps and m["window_us"] == 60000000 and m["expected"] == fps*60
        assert m["system_busy_permille"] == 500 and m["player_milli_cores"] == 1250
        assert m["views"] == m["bitmap_stages"] == 60*fps - (2 if mode=="delay" else 0)
        assert m["paired"] == m["views"] - (15 if mode=="gap" else 0)
        assert m["pair_span_us"] == 60000000-(1000000+fps-1)//fps
        assert m["audio_max_gap_us"] == 60000000-m["audio_covered_us"] == (500000 if mode=="gap" else 0)
        assert m["late_syncs"] == m["longest_late_sync_run"] == (3 if mode=="phase_delay" else 0)
        assert m["shared_stages"] == 30*fps
        assert m["bitmap_copy_bytes"] == 1920*1080*2*(m["views"]-m["shared_stages"])
        if mode=="delay":
            assert m["long_intervals"] == m["longest_run"] == 2 and m["cadence_max_us"] == 66667
            assert m["skipped_ids"] == 3 and m["repeated_ids"] == 1 and m["video_events_lost"] == 2
        else:
            assert m["skipped_ids"] == m["repeated_ids"] == m["abs_av_p99_us"] == 0
            assert m["cadence_p95_us"] == m["cadence_p99_us"] == (1000000+fps-1)//fps
        if mode=="ok" and fps==60:
            assert log.count(b"N150_TIMING_V1_ROW") > 16384
            for old, new in ((b"views=3600", b"views=3601"), (b"player_cpu_us=75000000", b"player_cpu_us=0"),
                             (b"window_us=60000000", b"window_us=59999999"), (b"RATE_START", b"RATE_OPEN"),
                             (b"fps=60", b"fps=30"), (b"BITMAP_STAGE 4000000", b"VIEW_MISS 4000000"),
                             (b"audio_covered_us=60000000", b"audio_covered_us=1"),
                             (b"LOGICAL_READ", b"VIEW_MISS"), (b"MIXER_PCM", b"OUTPUT_PCM"),
                             (b"44100000 2 2 4096", b"44100000 2 2 4095"),
                             (b"1920 1080 1000000 48000 2", b"1920 1080 1000000 44100 2"),
                             (b"late_syncs=0", b"late_syncs=1"),
                             (b"abs_av_p95_us=0", b"abs_av_p95_us=1"), (b"N150_TIMING_V1_END", b"LOST")):
                assert old in log, old
                try:
                    reader.evaluate_capture(log.replace(old, new, 1), fps)
                except ValueError:
                    continue
                raise AssertionError("accepted changed minute "+str(old))
            for wrong in (0, 30, 55):
                try:
                    reader.evaluate_capture(log, wrong)
                except ValueError:
                    continue
                raise AssertionError("accepted wrong fps "+str(wrong))
    print("AV_MINUTE_HOST=PASS model_rates=30,60 altered_logs=17 negative=18 logical_reads=2 output_hz=44100 missed_run=2 late_run=3 gap_us=500000 "
          "clock=MOCK cpu=MOCK media=MOCK closed=1 GPU=NOT_RUN")
