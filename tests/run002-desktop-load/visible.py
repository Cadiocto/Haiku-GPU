#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the pinned view dispatch, actual TL18 patches and stock CPU bands."""
from pathlib import Path
import subprocess
import sys

up, out = map(Path, sys.argv[1:])
pins = {}
for line in Path(__file__).with_suffix('.git').read_text().splitlines():
    blob, name = line.split(' ', 1)
    if subprocess.check_output(['git', 'hash-object', up/name], text=True).strip() != blob:
        raise SystemExit('upstream drift ' + name)
    pins[name] = (up/name).read_text()


def app(name):
    return pins['src/servers/app/'+name]


def method(source, name, indent=''):
    if source.count(name) != 1:
        raise SystemExit('missing/ambiguous '+name)
    start = source.index(name)
    return source[start:source.index('\n'+indent+'}', start)+2+len(indent)]+'\n\n'


def emit(name, source):
    (out/name).write_text(source)


def between(source, a, b):
    start = source.index(a)
    return source[start:source.index(b, start)]


assert '#define COMPOSITED_DESKTOP_DEFAULT false' in app('ServerConfig.h')
assert 'fSettings->CompositedDesktop() && HWInterface()->IsDoubleBuffered()' in app('Desktop.cpp')
# stage.py authenticated every input and output blob of the Live patch set.
comp = (out/'compositor.cpp').read_text()
hdr = (out/'compositor.h').read_text()
eng = (out/'engine.cpp').read_text()
hw = (out/'interface.h').read_text()
drawing = (out/'drawing.inc').read_text()
win = app('WindowBuffer.cpp')
painter = app('drawing/Painter/Painter.cpp')
emit('geometry.inc', between(comp, 'static const int32 kBandsPerThread', '// How long to wait'))
emit('layer.inc', between(hdr, 'struct Layer {', '\n\t\t\t};')+"""
    static void* operator new(size_t size, const std::nothrow_t& tag) noexcept {
        if (failLayer > 0 && !--failLayer) return nullptr;
        return ::operator new(size,tag);
    }
    static void operator delete(void* p) noexcept { ::operator delete(p); }
    static void operator delete(void* p,const std::nothrow_t&) noexcept { ::operator delete(p); }
};
""")
emit('Decorator.h', 'struct Decorator {\n'+between(app('decorator/Decorator.h'),
     'struct ShapeRect {', '\n\t};')+'\n};\n};\n')
emit('WindowShape.h', app('WindowShape.h'))
emit('shape.inc', app('WindowShape.cpp'))
# Stock CPU reference goes through its own pinned _Composite, _DrawBands and
# original _DrawBand without splitOpaque. Same OS fixtures and window memory.
stock = (up/'src/servers/app/Compositor.cpp').read_text()
emit('stock.inc', method(stock, 'void\nCompositor::_Composite(').replace('::_Composite(', '::_Stock(')
     .replace('_DrawBands(screenDamage);', '_DrawStock(screenDamage);')
     + method(stock, 'void\nCompositor::_DrawBands(').replace('::_DrawBands(', '::_DrawStock(')
     .replace('_DrawNextBands(', '_NextStock(').replace('_DrawBand(', '_StockBand(')
     + method(stock, 'void\nCompositor::_DrawNextBands(').replace('::_DrawNextBands(', '::_NextStock(')
     .replace('_DrawBand(', '_StockBand(')
     + method(stock, 'void\nCompositor::_DrawBand(').replace('::_DrawBand(', '::_StockBand('))
emit('composition.inc', ''.join(method(comp, name) for name in (
    'void\nCompositor::_Composite(', 'bool\nCompositor::_ComposeDesktop(',
    'bool\nCompositor::_TryDesktopLayers(', 'void\nCompositor::_DrawBands(',
    'void\nCompositor::_DrawNextBands(', 'void\nCompositor::_DrawBand(',
    'void\nCompositor::_DrawShadow(', 'void\nCompositor::_BlendEdges(',
    'void\nCompositor::_BlendPixels(', 'void\nCompositor::_Blend(',
    'void\nCompositor::_Copy(', 'void\nCompositor::_Fill(')))
emit('hw.inc', between(hw, 'virtual\tbool\t\t\t\tTryDesktopBlt(', '// Invalidate is used'))
emit('accelerant.inc', method((out/'interface.cpp').read_text(), 'RenderingBuffer*\nHWInterface::DrawingBuffer(')
     + method(drawing, 'static n150_render::Surface\ndesktop_view(')
     + ''.join(method(drawing, 'bool\nAccelerantHWInterface::'+name+'(')
               for name in ('TryDesktopBatch', 'TryDesktopLayers', 'TryDesktopBlt')))
emit('window.inc', ''.join(method(win, name) for name in (
    'const uint8*\nWindowBuffer::PixelAt(', 'BRect\nWindowBuffer::Frame(',
    'uint32\nWindowBuffer::BytesPerRow(', 'RenderingBuffer*\nWindowBufferHWInterface::FrontBuffer(',
    'RenderingBuffer*\nWindowBufferHWInterface::BackBuffer(',
    'bool\nWindowBufferHWInterface::IsDoubleBuffered(',
    'status_t\nWindowBufferHWInterface::InvalidateRegion(',
    'void\nWindowBufferHWInterface::_Damaged(')))
emit('drawing-methods.inc', between(eng, 'class DrawTransaction {', '\n};')+'\n};\n'
     + method(eng, 'static inline void\nmake_rect_valid(')
     + ''.join(method(eng, name) for name in ('void\nDrawingEngine::SetDrawState(',
        'bool\nDrawingEngine::GetSingleClippedFillRect(', 'void\nDrawingEngine::FillRect(BRect r)',
        'void\nDrawingEngine::FillRegion(BRegion& r)')))
emit('painter.inc', method(app('drawing/Painter/Painter.h'), 'inline BRect\nPainter::AlignRect(')
     + method(painter, 'BRect\nPainter::_Clipped(')
     + method(painter, 'void\nPainter::FillRect(const BRect& r, const rgb_color& c)'))
emit('simple.inc', ''.join(method(app('SimpleTransform.h'), '\tvoid '+name, '\t')
     for name in ('AddOffset(', 'SetScale(', 'Apply(BRect* rect)', 'Apply(BRegion* region)',
                  '_Apply(float& x, float& y)')))
emit('server.inc', method(app('DrawState.cpp'), 'void\nDrawState::Transform(')
     + method(app('Canvas.cpp'), 'SimpleTransform\nCanvas::PenToScreenTransform(')
     + method(app('View.cpp'), 'void\nView::_LocalToScreenTransform('))
server = app('ServerWindow.cpp')
emit('dispatch.inc', between(server, 'case AS_FILL_RECT:', 'case AS_STROKE_RECT_GRADIENT:')
     + between(server, 'case AS_FILL_REGION:', 'case AS_FILL_REGION_GRADIENT:'))
emit('bview.inc', ''.join(method(pins['src/kits/interface/View.cpp'], 'void\nBView::'+name)
     for name in ('FillRect(BRect rect, ::pattern pattern)', 'FillRegion(BRegion* region, ::pattern pattern)')))
emit('solid.inc', 'alignas(8) '+next(line for line in pins['src/kits/interface/GraphicsDefs.cpp'].splitlines()
                                    if line.startswith('const pattern B_SOLID_HIGH ='))+'\n')
