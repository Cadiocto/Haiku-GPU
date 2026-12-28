#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the two non-desktop render-driver source selections in isolation."""
import os
from pathlib import Path
import runpy
import subprocess
import tempfile


assert __debug__
ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT / "experiments/run002"
CXX = os.environ.get("CXX", "g++")
MEDIA = ["RenderMediaAbi", "RenderMediaVld", "RenderMediaSession",
         "RenderVideoEngine", "RenderAvcIdr", "RenderAvcMfx"]


def verify(stage, name):
    for stem in MEDIA:
        header = stem + ".h"
        assert (stage / header).read_bytes() == (BASE / "render" / header).read_bytes()
    # Only the flat selection and the OS fixtures are on the search path.
    subprocess.run([CXX, "-std=c++17", "-Wall", "-Wextra", "-Werror", "-O2",
                    "-fsanitize=undefined", "-fno-sanitize-recover=all", "-pthread",
                    "-I" + str(stage), "-I" + str(ROOT / "tests/run002-mock"),
                    "-I" + str(ROOT / "tests/run002-buffer-lab"),
                    "-I" + str(ROOT / "tests/run002-tiled"),
                    stage / "NativeRenderDriver.cpp", ROOT / "tests/run002_media_query.cpp",
                    "-o", name], check=True, cwd=stage.parent)
    subprocess.run([stage.parent / name], cwd=stage.parent, check=True)


with tempfile.TemporaryDirectory() as work:
    # Execute just the production copy list. The upstream patch and Git
    # revision check are the responsibility of the clean native build.
    out = Path(work)
    body = (BASE / "kernel/stage-source.sh").read_text()
    start = 'mkdir "$dst"\n'
    end = "printf '\\nSubInclude"
    assert body.count(start) == body.count(end) == 1
    stage = out / "legacy"
    subprocess.run(["bash", "-euo", "pipefail", "-s"], cwd=out, check=True,
                   text=True, input=body[body.index(start):body.index(end)],
                   env=dict(os.environ, src=str(BASE), dst=str(stage)))
    assert not (stage / "NativeVcsEngine.cpp").exists()
    for header in ("CandidateBootLifecycle.h", "NativeMmioPage.h"):
        assert (stage / header).read_bytes() == (BASE / "kernel" / header).read_bytes()
    verify(stage, "legacy-query")
    mod = runpy.run_path(str(BASE / "integration/stage.py"))
    mod["copy_sources"](out, mod["sources"]())
    verify(out / mod["COMPONENTS"], "component-query")
    print("PASS isolated legacy and component stages, VLD headers=6 active_codecs=0 VCS=NOT_RUN")
