#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the ordinary player track, cache, and clock methods with host endpoints."""
import os
from pathlib import Path
import shlex
import subprocess as sp
import sys
import tempfile

here = Path(__file__).resolve().parent
base, staged = map(Path, sys.argv[1:])


def section(source, token):
    i = source.index(token)
    return source[i:(source+"\n\n").index("\n}\n\n", i)+2]+"\n"


def methods(root, private):
    supplier = root/"src/apps/mediaplayer/supplier"
    video = (supplier/"MediaTrackVideoSupplier.cpp").read_text()
    audio = (supplier/"MediaTrackAudioSupplier.cpp").read_text()
    files = (supplier/"MediaFileTrackSupplier.cpp").read_text()
    code = section(video, "static void\nclear_uncovered(")
    for name in ("_SetDecodedFormat", "_SwitchFormat", "ReadFrame"):
        code += section(video, "status_t\nMediaTrackVideoSupplier::"+name+"(")
    code += section(audio, "void\nMediaTrackAudioSupplier::_InitFromTrack()")
    code += section(audio, "status_t\nMediaTrackAudioSupplier::InitCheck()")
    code += section(files, "AudioTrackSupplier*\nMediaFileTrackSupplier::CreateAudioTrackForIndex(")
    if private:
        kit = root/"src/kits/media"
        manager = (kit/"PluginManager.cpp").read_text()
        assert "&& n150MatchesPlugin(ref, pinfo->image)" in manager
        code += section(manager, "static bool\nn150MatchesPlugin(")
        code += section(manager, "static const char*\nn150DecoderImage(")
        code += section((kit/"MediaRoster.cpp").read_text(), "status_t\nBMediaRoster::GetTimeSource(")
    return code


with tempfile.TemporaryDirectory() as work:
    for mode, root in enumerate((base, staged)):
        temp = Path(work)
        (temp/"routes.inc").write_text(methods(root, mode))
        exe = temp/"routes"
        sp.run([os.environ.get("CXX", "g++"), "-std=c++17", "-Wall", "-Wextra", "-Werror",
                "-Wno-unused-parameter", "-I", temp, "-I", staged/"src/kits/media",
                "-I", staged/"src/apps/mediaplayer/media_node_framework/video", f"-DPRIVATE={mode}",
                *shlex.split(os.environ.get("PLAYBACK_FLAGS", "")), here/"player-routes.cpp", "-o", exe],
               check=True)
        run = sp.run([exe], capture_output=True, text=True, timeout=10)
        assert not run.returncode, (run.returncode, run.stdout, run.stderr)
        if mode:
            output = run.stderr.splitlines()
            for marker in ("fallback=software", "fallback=failed", "fallback=external",
                           "addon=hmulti_audio", "addon=other", "audio_track=0 unavailable=",
                           "video_negotiation=failed status=-1 retry=0"):
                assert any(marker in line for line in output), marker
            assert sum("addon=unknown" in line for line in output) == 3
            assert sum("addon=hmulti_audio" in line for line in output) == 1
            assert sum("fallback=" in line for line in output) == 3
            assert all("N150_" not in line for line in output)
        print(run.stdout.splitlines()[-1])
