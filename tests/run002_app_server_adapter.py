#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Source-linked checks for the pinned app_server offscreen BCS fill consumer."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
patch=(root/"experiments/run002/boot/n150-render-appserver.patch").read_text()
adapter=(root/"experiments/run002/app_server/N150RenderAdapter.cpp").read_text()
assert "BitmapDrawingEngine::FillRect(BRect rect, const rgb_color& color)" in patch
assert "n150_try_offscreen_solid_fill" in patch
assert "DrawingEngine::FillRect(rect, color);" in patch
assert "using DrawingEngine::FillRect;" in patch and "FillRect(BRect rect, const rgb_color& color) override;" in patch
assert "GetSingleClippedFillRect" in patch
assert "!fPainter->IsIdentityTransform()" in patch
drawing_engine_cpp="diff --git a/src/servers/app/drawing/DrawingEngine.cpp"
header_part=patch.split(drawing_engine_cpp,1)[0]
cpp_part=patch.split(drawing_engine_cpp,1)[1]
assert "DrawingEngine::GetSingleClippedFillRect" not in header_part
assert "DrawingEngine::GetSingleClippedFillRect" in cpp_part
assert "!fPainter->IsIdentityTransform()" in cpp_part
assert "format!=B_RGB32" in adapter
assert "width>N150_RENDER_MAX_WIDTH || height>N150_RENDER_MAX_HEIGHT" in adapter
assert "N150_RENDER_FILL" in adapter and "N150_RENDER_READ" in adapter
assert "N150_RENDER_BACKEND_NOT_STARTED" in adapter
assert "N150_RENDER_BACKEND_READY" in adapter
assert "allocate.blt={" in adapter
assert "(left&7)" in adapter
assert "memcmp(surface,expected,sizeof(surface))!=0" in adapter
assert "N150_RENDER_FREE" in adapter
print("PASS: pinned BitmapDrawingEngine offscreen fill, current clipping, verified readback and CPU fallback source contract")
assert "BitmapDrawingEngine::CopyRect(BRect rect, int32 xOffset, int32 yOffset) const" in patch
assert "int32 yOffset) const override;" in patch
assert "n150_try_offscreen_copy(" in patch and "DrawingEngine::CopyRect(rect, xOffset, yOffset)" in patch
assert "fBitmap->BitsLength()" in patch and "renderer.copy(" in adapter
assert "renderer.close() && copied" in adapter
print("PASS: BitmapDrawingEngine offscreen copy route and CPU fallback")

# Exercise the patched method itself, including the distinction between an
# unsafe read (hold) and unsupported CPU layout (stock copy).
import os
import runpy
import subprocess
import sys
import tempfile
base=root/"experiments/run002"
desktop=(base/"app_server/desktop-queue.patch").read_text()
assert "++fDesktopGeneration;" in desktop
assert "desktop-queue.patch" in (base/"integration/stage.py").read_text()
producer=runpy.run_path(str(base/"integration/verify.py"))["desktop_producer"]
marker="100 <AccelerantHWInterface::TryDesktopBlt(RenderingBuffer*, BRect const&, int, int, rgb_color const*)>:"
targets=("prepareScroll", "advanceScroll", "tryBlt")
branch="\n".join(f"  123: call 211 <n150_render::DesktopQueue::{name}(...)>" for name in targets)
listing=marker+"\n"+branch+"\n\n"
assert branch in producer(listing)
assert producer(listing.replace("call", "jmp"))
for stripped in (branch, marker+"\n ret\n\n200 <other()>:\n"+branch, listing+marker,
                 listing.replace("call", "syscall"), listing.replace(")>", ")+0x12>"),
                 *(listing.replace(name+"(", "other(") for name in targets)):
    try:
        producer(stripped)
    except SystemExit:
        continue
    raise AssertionError("missing, detached or ambiguous route accepted")
# Compile the actual caller, the override, and both cursor routes together.
# The base copy target and cursor read are counted by the fixture.
patched="\n".join(line[1:] for line in desktop.splitlines()
                  if not line or line[0] in (" ", "+"))
def method(signature):
    assert patched.count(signature)==1, signature
    start=patched.index(signature)
    return patched[start:patched.index("\n}",start)+2]+"\n"
if len(sys.argv)==3 and sys.argv[1]=="--emit-drawing":
    patched+="\n"+"\n".join(line[1:] for line in patch.splitlines()
                            if not line or line[0] in (" ", "+"))
    drawing="".join(map(method,(
        "static n150_render::Surface\ndesktop_view(",
        "bool\nAccelerantHWInterface::TryDesktopBlt(",
        "bool\nDrawingEngine::GetSingleClippedFillRect(",
        "void\nDrawingEngine::FillRect(BRect r, const rgb_color& color)",
        "BRect\nDrawingEngine::CopyRect(",
        "void\nDrawingEngine::SetRendererOffset(",
    )))
    Path(sys.argv[2]).write_text(drawing)
    sys.exit(0)
implementation="".join(map(method,(
    "status_t\nHWInterface::CopyBackToFront(",
    "static n150_render::Surface\ndesktop_view(",
    "status_t\nAccelerantHWInterface::_CopyBackToFront(",
    "void\nAccelerantHWInterface::_DrawCursor(",
)))
# Compile the exact non-flipping branch of PresentRegion. The fixture
# deliberately provides no page-flipping accelerant.
start=patched.index("status_t\nAccelerantHWInterface::PresentRegion(")
end=patched.index("\n\t}\n",patched.index("if (!fFlipping) {",start))+4
implementation+=patched[start:end]+"\treturn B_BAD_VALUE;\n}\n"
with tempfile.TemporaryDirectory() as temp:
    work=Path(temp)
    (work/"desktop-method.inc").write_text(implementation)
    subprocess.run([os.environ.get("CXX","g++"),"-std=c++17","-O2","-Wall","-Wextra","-Werror",
        "-fsanitize=undefined","-fno-sanitize-recover=all",
        "-I"+temp,"-I"+str(base/"app_server"),"-I"+str(base/"render"),
        root/"tests/run002-tiled/interface.cpp",base/"app_server/N150TiledRenderer.cpp",
        base/"app_server/N150ScreenDamage.cpp","-o",work/"desktop"],check=True)
    subprocess.run([work/"desktop"],check=True)
