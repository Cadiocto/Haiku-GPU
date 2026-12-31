# SPDX-License-Identifier: MIT
"""Compile the native screen/rotation chain without a live device or app_server."""
from pathlib import Path
import subprocess


def add(kit, up, desktop, accel, interface, method, between, replace):
    source = up/'src/servers/app'

    def pinned(name, digest):
        path = source/name
        assert subprocess.check_output(['git', 'hash-object', path], text=True).strip() == digest
        return path.read_text()

    screen = pinned('Screen.cpp', '537969696db103e303f9f80c84388287560a26ab')
    config = pinned('ScreenConfigurations.cpp', 'f0b94500b4009e43d8fc87ad7b2e7207ca837958')
    server = pinned('ServerApp.cpp', '4e67a9934e518e5b0c429700b674da61040e21a7')
    windows = pinned('ServerWindow.cpp', 'fc2cfb00e853b0d2f09da53d8bc18b3bfe65a14f')
    malloc = pinned('drawing/MallocBuffer.cpp', 'f72ef26bd9c092232ff28d58c4aec7e92b0eaa7e')
    assert 'status_t status = fDesktop->SetScreenRotation(id, degrees);' in server
    create = method(windows, 'Window*\nServerWindow::MakeWindow(')
    assert 'fDesktop->HWInterface()->CreateDrawingEngine()' in create
    assert 'WindowBufferHWInterface(compositor)' in create and 'SetBufferInterface' in create
    assert 'screenSettings.AddInt32("rotation", configuration->rotation)' in config
    assert 'stored.FindInt32("rotation", &configuration->rotation)' in config
    assert 'fWidth > 0 && fHeight > 0' in malloc and 'return B_RGBA32;' in malloc

    kit = replace(kit, 'struct RenderingBuffer {', '''
#include <utility>
static int failAllocation=0;
using std::nothrow;
struct RenderingBuffer {
    status_t InitCheck() const {
        return failAllocation && --failAllocation==0 ? B_NO_MEMORY : B_OK;
    }''')
    kit = replace(kit, 'struct Lock {', '''struct MallocBuffer : RenderingBuffer {
    MallocBuffer(uint32 w,uint32 h):RenderingBuffer(w,h,w) {}
};
// Only MallocBuffer allocations enter this local RAII fixture. The
// production ObjectDeleter has the same SetTo/Detach ownership contract.
template<class T> struct ObjectDeleter {
    MallocBuffer* p;
    explicit ObjectDeleter(MallocBuffer* v):p(v) {}
    ~ObjectDeleter() { delete p; }
    bool IsSet() const { return p!=nullptr; }
    T* operator->() const { return p; }
    MallocBuffer* Detach() { auto* v=p; p=nullptr; return v; }
};
struct BackSlot {
    RenderingBuffer& ref;
    bool valid=true;
    RenderingBuffer* operator->() { return &ref; }
    bool IsSet() { return valid; }
    void Unset() { valid=false; }
    void SetTo(MallocBuffer* p) {
        if (p) { ref=std::move(*p); valid=true; }
        delete p;
    }
};
struct ServerCursorReference {
    bool IsSet() const { return true; }
    void* Get() { return this; }
};
struct Lock {''')
    kit = replace(kit, 'explicit AutoWriteLocker(void*) {}', '''explicit AutoWriteLocker(void*) {}
    explicit AutoWriteLocker(Lock&) {}
    void Unlock() { active=false; }''')
    kit = replace(kit, 'struct HWInterface {', '''struct HWInterface {
    static bool IsValidRotation(int32);''')
    kit = replace(kit, 'unsigned fRotation=90;', '''int32 fRotation=90;
    uint64 fPendingDesktop=0;
    int notifications=0,cursorUpdates=0;
    RenderingBuffer* fFrontBuffer=&front;
    BackSlot fBackBuffer{back};
    status_t SetRotation(int32 degrees);
    int32 Rotation() const { return fRotation; }
    status_t _UpdateBackBuffer(bool keepOld = false);
    void _NotifyFrameBufferChanged() { ++notifications; }
    ServerCursorReference Cursor() { return {}; }
    void SetCursor(void*) { ++cursorUpdates; }''')
    kit = replace(kit, '#include "accelerant.inc"',
                  method(interface, 'bool\nHWInterface::IsValidRotation(')
                  +method(accel, 'status_t\nAccelerantHWInterface::_UpdateBackBuffer(bool keepOld)')
                  +method(accel, 'status_t\nAccelerantHWInterface::SetRotation(')
                  +'#include "accelerant.inc"')
    kit = replace(kit, 'struct Desktop {', '''struct BitmapManager {
    bool paused=false;
    void SuspendOverlays() { assert(!paused); paused=true; }
    void ResumeOverlays() { assert(paused); paused=false; }
};
static BitmapManager bitmap;
static BitmapManager* gBitmapManager=&bitmap;
struct Screen {
    AccelerantHWInterface* fHWInterface;
    int32 ID() const { return 0; }
    int32 Rotation() const;
    status_t SetRotation(int32 degrees);
    void GetMode(display_mode& mode) { mode={}; mode.virtual_width=H; mode.virtual_height=W; }
    status_t GetMonitorInfo(monitor_info&) { return B_ERROR; }
    BRect Frame() const { return fHWInterface->back.Bounds(); }
};
struct VirtualScreen {
    Screen screen;
    unsigned updates=0;
    Screen* ScreenAt(int32 i) { return i==0 ? &screen:nullptr; }
    Screen* ScreenByID(int32 i) { return ScreenAt(i); }
    void UpdateFrame() { ++updates; }
};
// One fixed panel. Persistence is an in-memory copy, no BMessage or file IO.
struct screen_configuration {
    int32 rotation=0;
    display_mode mode{};
    float brightness=1;
    BRect frame;
};
struct ScreenConfigurations {
    screen_configuration value;
    bool saved=false;
    screen_configuration* BestFit(int32 id,const monitor_info*) { return GetByID(id); }
    screen_configuration* GetByID(int32 id) { return id==0 && saved ? &value:nullptr; }
    status_t Set(int32 id,const monitor_info*,BRect frame,display_mode mode,float brightness) {
        assert(id==0);
        saved=true; value.frame=frame; value.mode=mode; value.brightness=brightness;
        return B_OK;
    }
};
constexpr int kMaxWorkspaces=2;
struct Workspace {
    ScreenConfigurations stored,current;
    ScreenConfigurations& StoredScreenConfiguration() { return stored; }
    ScreenConfigurations& CurrentScreenConfiguration() { return current; }
};
struct Desktop {''')
    kit = replace(kit, 'AccelerantHWInterface card;', '''    AccelerantHWInterface card;
    VirtualScreen fVirtualScreen{{&card}};
    Workspace fWorkspaces[kMaxWorkspaces];
    Lock fWindowLock,fScreenLock;
    unsigned saved=0,changed=0;
    bool suspended=false;
    void Restore();
    status_t SetScreenRotation(int32,int32);
    void _SuspendDirectFrameBufferAccess() { assert(!suspended); suspended=true; }
    void _ResumeDirectFrameBufferAccess() { assert(suspended); suspended=false; }
    void _ScreenChanged(Screen*) { assert(suspended); ++changed; fVirtualScreen.UpdateFrame(); }
    void StoreWorkspaceConfiguration(int32 i) { assert(i==0 && suspended); ++saved; }''')
    kit += method(screen, 'status_t\nScreen::SetRotation(')
    kit += method(screen, 'int32\nScreen::Rotation() const')
    kit += method(desktop, 'static BRect\nrotated_screen_frame(')
    kit += method(desktop, 'status_t\nDesktop::SetScreenRotation(')
    kit += 'void Desktop::Restore()\n{\n'+between(
        desktop, '// Restore the rotation', 'HWInterface()->SetDPMSMode(')+'\n}\n'
    return '#include <Accelerant.h>\n'+kit
