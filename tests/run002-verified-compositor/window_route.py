# SPDX-License-Identifier: MIT
"""Compile the staged window vtable and the real client/server drawing methods."""
import subprocess


def bind(kit, up, app, out, accel, comp, method, between, replace):
    # visible.py already verified View.cpp, ServerWindow, BView and the
    # clipping and drawing sources. Bind the additional pinned inputs too.
    src = up/'src/servers/app'

    def pinned(name, digest):
        path = src/name
        assert subprocess.check_output(['git', 'hash-object', path], text=True).strip() == digest
        return path.read_text()

    for name, digest in [('IntPoint.h', '6ec0c334f291ac12bb97bfa6724ef7e7ae1bfb17'),
                         ('IntRect.h', 'f273bb8172d55078c7c41bb8ead62c78c0b2b638')]:
        (out/name).write_text(pinned(name, digest))
    rect = pinned('IntRect.cpp', '7c9a53d4c0c1830052a975ac7cfec2f42fb7f423')
    window = pinned('Window.cpp', 'e70b82366170054a2850faace4cea8f5e77abfb7')
    wb = (app/'WindowBuffer.cpp').read_text()
    hdr = (app/'WindowBuffer.h').read_text()
    view = (src/'View.cpp').read_text()
    server = (src/'ServerWindow.cpp').read_text()
    client = (up/'src/kits/interface/View.cpp').read_text()
    engine = (app/'drawing/DrawingEngine.cpp').read_text()

    def insert(marker, extra):
        nonlocal kit
        kit = replace(kit, marker, marker+extra)

    insert('struct Lock {', '''
    status_t LockWithTimeout(int n) { assert(!n); return take() ? B_OK:B_BUSY; }
    void Unlock() { put(); }''')
    insert('struct HWInterface {', '''
    virtual status_t Invalidate(const BRect& r) { return InvalidateRegion(BRegion(r)); }''')
    kit = replace(kit, 'bool HideFloatingOverlays(BRect)', 'bool HideFloatingOverlays(BRect = {})')
    insert('struct AccelerantHWInterface:HWInterface {', '''
    bool TryWindowBatch(const n150_render::WindowBatch&) override;''')
    insert('#include "accelerant.inc"', '\n'+method(accel, 'bool\nAccelerantHWInterface::TryWindowBatch('))
    insert('struct Compositor {', '''
    bool TryWindowBatch(const n150_render::WindowBatch&);''')
    kit = replace(kit, 'struct WindowBufferHWInterface:HWInterface {',
                  'struct Window;\nstruct DrawingEngine;\nstruct WindowBufferHWInterface:HWInterface {\n'
                  + between(hdr, 'virtual\tbool\t\t\t\tTryDesktopBlt(', '\tvirtual\tstatus_t\t\t\tInvalidateRegion')
                  + between(hdr, 'uint32\t\t\t\tfWindowSamples', '\t\t\tvoid\t\t\t\t_Damaged(')
                  + '''    Window* fWindow=nullptr;
    status_t Invalidate(const BRect&) override;
''')
    # No actual team, worker threads, or user clipping protocol. For CopyBits
    # the fixture owns the complete window, except for the chosen holes.
    insert('struct Window {', '''
    int32 ClientTeam() const { return 73; }
    struct Pool {
        BRegion* GetRegion(const BRegion& r) { return new BRegion(r); }
        void Recycle(BRegion* p) { delete p; }
    } fRegionPool;
    struct Update {
        bool IsUsed() const { return false; }
        BRegion& DirtyRegion() { abort(); }
    } idle;
    Update *fPendingUpdateSession=&idle,*fCurrentUpdateSession=&idle;
    BRegion fVisibleContentRegion,fDirtyRegion,repaint;
    DrawingEngine* fDrawingEngine=nullptr;
    BRegion* GetRegion() { return new BRegion; }
    void RecycleRegion(BRegion* p) { delete p; }
    bool IsVisible() const { return !hidden; }
    BRegion& VisibleContentRegion() { return fVisibleContentRegion; }
    void GetContentRegion(BRegion* r) { *r=fVisibleContentRegion; }
    void CopyContents(BRegion*,int32,int32);
    void MarkContentDirty(BRegion& r,BRegion&) { repaint.Include(&r); }
    void ProcessDirtyRegion(BRegion& r) { repaint.Include(&r); }''')
    insert('#include "window.inc"', '\n#define system_time() 1\n'+method(comp, 'bool\nCompositor::TryWindowBatch(')
           +method(wb, 'status_t\nWindowBufferHWInterface::Invalidate(')
           +''.join(method(wb, 'bool\nWindowBufferHWInterface::'+m+'(')
                    for m in ['TryDesktopBlt', 'TryDesktopBatch', 'TryDesktopMove', '_TryWindow'])+'\n#undef system_time\n')
    kit = replace(kit, 'struct DrawState {', '''
#include "IntRect.h"
'''+method(rect, 'void\nIntRect::OffsetBy(int32 dx, int32 dy)')
        +method(rect, 'IntRect\nIntRect::operator&(')+'''
struct BAffineTransform {
    bool IsIdentity() { return true; }
    bool IsDilation() { return false; }
    void Apply(BPoint*,int) { abort(); }
};
struct DrawState {
    BAffineTransform CombinedTransform() { return {}; }''')
    insert('struct View:Canvas {', '''
    Window* fWindow=nullptr;
    bool fVisible=true;
    BRegion clip;
    BRegion& ScreenAndUserClipping(BRegion*) { return clip; }
    DrawState* CurrentState() { return fDrawState; }
    IntRect Bounds() const;
    void ConvertToVisibleInTopView(IntRect*) const;
    void CopyBits(IntRect,IntRect,BRegion&);''')
    insert('struct DrawingEngine {', '''
    bool LockParallelAccess() { return fGraphicsCard->LockParallelAccess(); }
    void UnlockParallelAccess() { fGraphicsCard->UnlockParallelAccess(); }
    void CopyRegion(BRegion*,int32,int32);
    BRect CopyRect(BRect,int32,int32) const;
    void _CopyRect(uint8*,uint32,uint32,uint32,int32,int32) const;''')
    insert('#include "drawing-methods.inc"', '''
#include <stack>
template<class T, int> using BStackOrHeapArray=std::vector<T>;
'''+between(engine, 'class AutoFloatingOverlaysHider {', 'class DrawTransaction {')
        +between(engine, 'struct node {', 'void\nDrawingEngine::CopyRegion(')
        +method(engine, 'void\nDrawingEngine::CopyRegion(')
        +method(engine, 'BRect\nDrawingEngine::CopyRect(')
        +method(engine, 'void\nDrawingEngine::_CopyRect(')
        +method(window, 'void\nWindow::CopyContents(')
        +method(view, 'IntRect\nView::Bounds() const')
        +method(view, 'void\nView::ConvertToVisibleInTopView(')
        +method(view, 'void\nView::CopyBits('))
    kit = replace(kit, 'AS_FILL_REGION=2', 'AS_FILL_REGION=2,AS_VIEW_COPY_BITS=3')
    kit = replace(kit, 'BRect rect;', 'BRect rect[2]; unsigned next=0,used=0;')
    kit = replace(kit, 'code=what;', 'code=what; next=used=0;')
    kit = replace(kit, 'rect=r;', 'assert(used<2); rect[used++]=r;')
    kit = replace(kit, '*r=rect;', 'assert(next<used); *r=rect[next++];')
    insert('struct BView {', '''
    Window* fWindow;
    void CopyBits(BRect,BRect);''')
    insert('#include "dispatch.inc"', '\n'+between(server, 'case AS_VIEW_COPY_BITS:', 'case AS_VIEW_DELETE:'))
    return kit+method(client, 'void\nBView::CopyBits(')
