#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the complete --suite-av action against deterministic host endpoints."""
import hashlib
import importlib.util
import os
from pathlib import Path
import runpy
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
    for mode in ("close_timeout", "close_interrupt_timeout", "close_spawn_fail",
                 "close_resume_fail", "close_worker_fail", "close_panel_unstarted",
                 "close_interrupt_recover"):
        run = sp.run([binary, mode], capture_output=True, text=True, timeout=5)
        recovered = mode == "close_interrupt_recover"
        assert run.returncode == (0 if recovered else 1), (mode, run.returncode, run.stdout, run.stderr[-512:])
        assert run.stdout.count("N150_AV_RESULT ") == 1
        expected = "state=RECORDED phase=complete closed=1" if recovered else "state=ERROR phase=close closed=0"
        assert expected in run.stdout, (mode, run.stdout)
        if mode in ("close_timeout", "close_interrupt_timeout"):
            assert "N150_CLOSE_MODEL quarantine=1" in run.stderr and "owned_graph=1" in run.stderr
        if not recovered:
            assert "N150_TIMING_V1_END" not in run.stdout + run.stderr
    print("AV_SESSION_CLOSE_HOST=PASS timeout=1 interrupt_expired=1 spawn_fail=1 resume_fail=1 "
          "worker_fail=1 unstarted_panel=1 interrupt_recovered=1 native_ports=MOCK GPU=NOT_RUN")
    sp.run([sys.executable, "-B", here/"check-av-close-watchdog.py", temp/"N150AVPlayback.h"], check=True)
    minutes = {}
    for mode, fps in (("ok", 24), ("ok", 30), ("ok", 60), ("delay", 30), ("cpu_missing", 30),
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
        if mode == "ok":
            minutes[fps] = log
        analysis = info["analysis"]
        assert analysis["scanout"] == analysis["speaker"] == "UNMEASURED"
        assert analysis["frames"]["status"] == "COUNTED"
        assert analysis["frames"]["first_id"] == 5*fps//2
        assert analysis["frames"]["missing_ids"] == (3 if mode=="delay" else 0)
        assert analysis["frames"]["missing_pts"] == (2 if mode=="delay" else 0)
        assert analysis["frames"]["longest_missing_run"] == int(mode=="delay")
        assert analysis["av"]["abs_max_us"] == (33333 if mode=="delay" else 0)
        assert analysis["av"]["drift_us"] == 0
        assert analysis["av"]["abs_p95_us"] == info["metrics"]["abs_av_p95_us"]
        assert analysis["max_sync_late_us"] == (40000 if mode=="phase_delay" else 0)
        if mode == "phase_delay":
            assert analysis["av_at_sync"]["pairs"] == 1800-3
            assert analysis["av_at_sync"]["signed_min_us"] == -10000
            assert analysis["av"]["signed_min_us"] == 0
        d = info["delivery"]
        assert d["route_checks"] == 6 and d["mixer_input"]["rate_millihz"] == 48000000
        assert d["physical_output"] == dict(node=2, rate_millihz=44100000, channels=2,
                                             format=2, buffer_bytes=4096)
        assert [x["id"] for x in d["app_server_logical"]] == [(fps*18+9)//10-1, (fps*251+3)//4-1]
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
    # A genuine 24fps minute has 1440 labels, not the 1500 of a 25fps stream.
    log24 = minutes[24]
    for wrong in (25, 30, 60):
        try:
            reader.evaluate_capture(log24, wrong)
        except ValueError:
            continue
        raise AssertionError("accepted 24fps as "+str(wrong))
    p24 = reader.evaluate_capture(log24, 24)
    assert p24["analysis"]["frames"]["expected"] == 1440
    assert p24["analysis"]["frames"]["distinct_ids"] == 1440
    assert p24["metrics"]["cadence_p50_us"] in (41666, 41667)
    print("AV24_HOST=PASS model_labels=1440 rate_mismatches_rejected=3 CPU_ONLY=1")
    # A perfectly labelled CPU bitmap and a running mock speaker route
    # cannot certify the explicit VLD request if no worker ever opened.
    run = sp.run([binary, "missing_worker", "60"], capture_output=True, timeout=5)
    assert run.returncode == 2, (run.returncode, run.stdout, run.stderr[-512:])
    blocked = reader.evaluate_capture(run.stderr + run.stdout, 60, vld=True)
    assert (blocked["state"], blocked["phase"], blocked["decode"]) == ("BLOCKED", "worker", "NONE")
    print("AV_MISSING_VLD_WORKER=BLOCKED decode=NONE")
    print("AV_MINUTE_HOST=PASS model_rates=24,30,60 altered_logs=17 negative=18 logical_reads=2 output_hz=44100 missed_run=2 late_run=3 gap_us=500000 "
          "clock=MOCK cpu=MOCK media=MOCK closed=1 GPU=NOT_RUN")

    for fps in (24, 30, 60):
        for mode in ("edges", "drift", "edge_gap"):
            run = sp.run([binary, mode, str(fps)], capture_output=True, timeout=15, check=True)
            data = reader.evaluate_capture(run.stderr+run.stdout, fps)
            coverage, av = data["analysis"]["frames"], data["analysis"]["av"]
            assert data["metrics"]["skipped_ids"] == 0
            assert coverage["missing_fraction"] == (5/(fps*60) if mode=="edges" else 0)
            if mode == "edges":
                assert coverage["longest_missing_run"] == 3 and coverage["missing_pts"] == 5
            if mode == "drift":
                assert av["drift_us"] == av["signed_min_us"] == -5000 and av["abs_p95_us"] == 0
                assert av["abs_max_us"] == 5000 and av["output_clock_minus_real_us"] == 5995
            if mode == "edge_gap":
                assert av["first_second_p50_us"] is None and av["drift_us"] is None

    # These corruptions used to leave every native total unchanged.
    for old, new in ((b"BITMAP_CALL 4000000", b"BITMAP_DROP 4000000"),
                     (b"BITMAP_CALL 4000000 2", b"BITMAP_CALL 4000000 3"),
                     (b"VIEW_SYNC 4000000 2 4000000 0", b"VIEW_SYNC 4000000 2 4000000 100"),
                     (b"VIEW_SYNC 4000000 2 4000000 0", b"VIEW_SYNC 4000000 2 4000000 0 0")):
        assert old in minutes[60]
        try:
            reader.evaluate_capture(minutes[60].replace(old, new, 1), 60)
        except ValueError:
            continue
        raise AssertionError("accepted altered return "+str(new))
    # A missing play anchor cannot prove the identity of boundary labels.
    no_anchor = minutes[60].replace(b" STATE ", b" VIDEO_STATE ")
    assert reader.evaluate_capture(no_anchor, 60)["analysis"]["frames"]["status"] == "UNRESOLVED"

    # Start between source ticks and keep a nonzero state activation offset.
    row = reader.playback.Row
    for fps in (24, 30, 60):
        start = 1000001
        states = [row("OPEN_RESULT", 0, -1, 0, 0, 0, 0),
                  row("STATE", 1, -1, 1000000//fps, 1, 0, 1)]
        views = [row("VIEW_SYNC", 0, 2, n*1000000//fps, 0, 0, n-1)
                 for n in range(fps+1, 61*fps+1)]
        result = reader.frame_coverage(states, start, fps, views)
        assert result["first_id"] == fps and result["missing_ids"] == 0
        repeat = views[:1]+views[:-1]
        result = reader.frame_coverage(states, start, fps, repeat)
        assert result["missing_ids"] == result["repeated_pts"] == result["missing_pts"] == 1
        pause = row("STATE", 2, -1, 2000000, 2*fps, 2*fps-1, 0)
        assert reader.frame_coverage(states+[pause], start, fps, views)["status"] == "UNRESOLVED"

    # Exercise the actual Live ZIP writer and the independent owner's reader.
    source = temp/"N150-Results"
    source.mkdir()
    dest = temp/"N150-Results.zip"
    for name in ("SUMMARY.txt", "BUILD.txt"):
        (source/name).write_text("HOST_FIXTURE\n")
    for fps, body in minutes.items():
        (source/f"av{fps}.log").write_bytes(body)
    archive = temp/"archive"
    sp.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
            "-I", integration.parent/"app_server", "-x", "c++", "-", "-o", archive],
           input='#include "N150SuiteArchive.h"\nint main(int, char** arg){return n150_archive::save(arg[1],arg[2]);}',
           text=True, check=True)
    sp.run([archive, source, dest], check=True)
    suite = integration.parent/"research/tl18-coordination/owner-13/review-suite.py"
    files, digest = runpy.run_path(str(suite))["read_zip"](dest)
    assert digest == hashlib.sha256(dest.read_bytes()).hexdigest()
    for fps, body in minutes.items():
        member = files[f"av{fps}.log"]
        assert member == body
        assert reader.evaluate_capture(member, fps)["analysis"]["frames"]["distinct_ids"] == fps*60
    print("AV_REPLAY_HOST=PASS fps=24,30,60 edge_skips=5 repeat_gap=1 drift_us=-5000 "
          "clock_delta_us=5995 missing_edge_drift=UNKNOWN altered_returns=4 CRC=OK GPU=NOT_RUN")
