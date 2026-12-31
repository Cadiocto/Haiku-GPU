#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Stage only the independent component targets in a disposable RenkuOS checkout."""
import hashlib
from os.path import normpath
from pathlib import Path
import re
import shutil
import subprocess
import sys

HERE = Path(__file__).resolve().parent
SOURCE = HERE.parent
COMPONENTS = Path("src/add-ons/kernel/generic/n150_components")
DRAWING = Path("src/servers/app/drawing")
ROOTS = [SOURCE / d for d in ("", "kernel", "render", "owner", "acpi",
                              "media", "app_server", "integration")]
PATCH = SOURCE / "boot/n150-render-appserver.patch"
DESKTOP_PATCH = SOURCE / "app_server/desktop-queue.patch"
METRICS_PATCH = SOURCE / "app_server/m2-compositor.patch"
DRAWING_INPUTS = ("N150RenderAdapter.cpp", "N150RenderAdapter.h", "RenderAbi.h",
                  "N150TiledRenderer.cpp", "N150TiledRenderer.h", "N150ScreenDamage.cpp",
                  "Run002FrameClock.h", "Run002StageTile.h", "N150FrameSampler.h")


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def resolve(name):
    if name == "UserRcsImage.cpp":
        name = "Run002Rcs.cpp"
    matches = [d / name for d in ROOTS if (d / name).is_file()]
    require(len(matches) == 1, f"missing or ambiguous source {name}: {matches}")
    return matches[0]


def sources():
    # Flatten the same include roots as the native driver build. Preserve
    # rcs/ and gmmlib/ so their relative includes keep working unmodified.
    jam = HERE / "Jamfile"
    files = {COMPONENTS / "Jamfile": jam}
    pending = re.findall(r"\b[\w-]+\.cpp\b", jam.read_text())
    while pending:
        name = pending.pop()
        rel = COMPONENTS / name
        if rel in files:
            continue
        path = files[rel] = resolve(name)
        for inc in re.findall(r'^\s*#\s*include\s+"([^"]+)"', path.read_text(), re.M):
            local = (Path(name).parent / inc)
            if (path.parent / inc).is_file():
                inc = normpath(local)
            require(not Path(inc).is_absolute() and ".." not in Path(inc).parts,
                    f"include escapes component tree: {inc}")
            pending.append(inc)
    for name in DRAWING_INPUTS:
        files[DRAWING / name] = resolve(name)
    return files


def copy_sources(os_tree, files):
    for dest, src in files.items():
        path = os_tree / dest
        path.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(src, path)


def stage_cursor_alpha(os_tree):
    # The pinned stock cursor blends over an opaque back buffer, but only
    # initializes RGB before copying full XRGB/RGBA words to the front.
    # This two-line fix follows desktop-queue and has an exact blob guard.
    rel = DRAWING / "HWInterface.cpp"
    def blob():
        return subprocess.check_output(["git", "hash-object", os_tree / rel], text=True).strip()
    require(blob() == "3da90dbb1fff49f6b587c58b61c8b2ae1b579808", "cursor input drift")
    patch = ["git", "apply", "--unidiff-zero", "--whitespace=error-all", SOURCE / "app_server/cursor-alpha.patch"]
    subprocess.run([*patch, "--check"], cwd=os_tree, check=True)
    subprocess.run(patch, cwd=os_tree, check=True)
    require(blob() == "e1d3dc84780a5eda7bd211a9a9d1126a444ba41a", "cursor output drift")


def stage(os_tree, output):
    files = sources()
    parent = COMPONENTS.parent / "Jamfile"
    require((os_tree / parent).is_file(), "missing generic Jamfile")
    require(not (os_tree / COMPONENTS).exists(), "component target already staged")
    require(not (os_tree / "generated.x86_64").exists(), "requires a fresh checkout")
    require(not any(os_tree.glob(".cp37d*")), "refusing CP37-D staging tree")
    require(not any((os_tree / rel).exists() for rel in files), "staged source collision")
    # Only the component checkout gets the desktop consumer, never the Live.
    patch = ["git", "apply", "--whitespace=error-all", "--include=src/servers/app/drawing/*"]
    subprocess.run([*patch, "--check", PATCH, DESKTOP_PATCH], cwd=os_tree, check=True)
    subprocess.run([*patch, PATCH, DESKTOP_PATCH], cwd=os_tree, check=True)
    stage_cursor_alpha(os_tree)
    # Instrument the actual initialized compositor and accelerated queue in
    # this checkout only. The sampler patch uses the new drawing interface.
    sampler = ["git", "apply", "--whitespace=error-all", "--include=src/servers/app/Compositor.*",
               "--include=src/servers/app/drawing/*"]
    subprocess.run([*sampler, "--check", METRICS_PATCH], cwd=os_tree, check=True)
    subprocess.run([*sampler, METRICS_PATCH], cwd=os_tree, check=True)
    compositor = (os_tree / DRAWING.parent / "Compositor.cpp").read_text()
    require(compositor.count("sample(queued, wake,") == 2
            and "interface->ReportDesktopTraffic();" in compositor
            and "status == B_TIMED_OUT ? Sampler::Wait::Timeout" in compositor,
            "missing timer, retrace or queue telemetry")
    local = DRAWING / "interface/local"
    desktop = (os_tree / local / "AccelerantHWInterface.cpp").read_text()
    require(desktop.count("fDesktopQueue.presentCompleted(") == 1
            and desktop.count("result != Queue::Transfer::Fallback") == 1
            and desktop.count("return HWInterface::_CopyBackToFront(region);") == 1,
            "incomplete desktop queue handoff or CPU fallback")
    producer = (os_tree / DRAWING / "DrawingEngine.cpp").read_text()
    require(desktop.count("AccelerantHWInterface::TryDesktopBlt(") == 1
            and desktop.count("fDesktopQueue.tryBlt(") == 1
            and "fPendingCursorDamage.Include(&frame);" in desktop
            and producer.count("fGraphicsCard->TryDesktopBlt(") == 2
            and "fPainter->FillRect(r, color);" in producer
            and "_CopyRect(bits, width, height, bytesPerRow, xOffset, yOffset);" in producer,
            "incomplete desktop drawing route, CPU fallback or damage retry")
    base = (os_tree / DRAWING / "HWInterface.cpp").read_text()
    require("status_t result = _CopyBackToFront(region);" in base
            and "if (result == B_OK)\n\t\t\t_DrawCursor(area);" in base
            and "fDesktopQueue.canReadCompleted(" in desktop,
            "missing software cursor completion guard")
    engine = (os_tree / DRAWING / "BitmapDrawingEngine.h").read_text()
    require(engine.count("using DrawingEngine::FillRect;") == 1
            and engine.count("FillRect(BRect rect, const rgb_color& color) override;") == 1,
            "incomplete BitmapDrawingEngine overload set")
    body = (os_tree / DRAWING / "BitmapDrawingEngine.cpp").read_text()
    require(engine.count("CopyRect(BRect rect, int32 xOffset,") == 1
            and engine.count("int32 yOffset) const override;") == 1
            and body.count("n150_try_offscreen_copy(") == 1
            and body.count("return DrawingEngine::CopyRect(rect, xOffset, yOffset);") == 1,
            "incomplete offscreen scroll override or CPU fallback")
    drawing_jam = (os_tree / DRAWING / "Jamfile").read_text()
    for name in DRAWING_INPUTS:
        if name.endswith(".cpp"):
            require(drawing_jam.count(name) == 1, f"missing drawing target {name}")
    copy_sources(os_tree, files)
    with (os_tree / parent).open("a") as out:
        out.write("\nSubInclude HAIKU_TOP src add-ons kernel generic n150_components ;\n")
    touched = set(files) | {parent, DRAWING / "Jamfile"}
    touched.update(DRAWING.parent / f"Compositor.{suffix}" for suffix in ("h", "cpp"))
    touched.update(local / f"AccelerantHWInterface.{suffix}" for suffix in ("h", "cpp"))
    touched.update(DRAWING / f"{base}.{suffix}" for base in ("BitmapDrawingEngine", "DrawingEngine", "HWInterface")
                   for suffix in ("h", "cpp"))
    with (output / "STAGED.sha256").open("x") as out:
        for rel in sorted(touched):
            digest = hashlib.sha256((os_tree / rel).read_bytes()).hexdigest()
            out.write(f"{digest}  {rel}\n")
    print(f"Component staging complete. {len(touched)} files inventoried.")


if __name__ == "__main__":
    stage(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
