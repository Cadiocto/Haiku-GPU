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
