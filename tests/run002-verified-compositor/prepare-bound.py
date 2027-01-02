#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the bound-window patch with the same RenkuOS fixtures as --late."""
from pathlib import Path
import shutil
import subprocess as sp
import sys

here = Path(__file__).resolve().parent
script = here.parents[1]/'experiments/run002/app_server/stage-bound-compositor.py'
up, out = map(Path, sys.argv[1:3])
extra = sys.argv[3:]
assert extra in ([], ['--ram-panel'])
tree = out/'tree'
manifest = out/'desktop.sha256'
app = tree/'src/servers/app'
draw = app/'drawing'
acc = draw/'interface/local/AccelerantHWInterface.cpp'
header = app/'Desktop.h'
shutil.copyfile(up/'src/servers/app/Desktop.h', header)
flag = '--stage-bound-windows'


def reject(*args):
    original = {p: p.read_bytes() for p in app.rglob('*') if p.is_file()}
    before = manifest.read_bytes()
    result = sp.run([sys.executable, '-B', script, tree, manifest, *args], capture_output=True)
    assert result.returncode and manifest.read_bytes() == before
    assert {p: p.read_bytes() for p in app.rglob('*') if p.is_file()} == original


def change(text, old, new):
    assert text.count(old) == 1, old[:80]
    return text.replace(old, new)


def method(text, name):
    assert text.count(name) == 1, name
    start = text.index(name)
    return text[start:text.index('\n}', start)+2]


def block(text, start, end):
    a = text.index(start)
    return text[a:text.index(end, a)]


reject()
reject('--stage-bound')
for path in (header, app/'Desktop.cpp', acc, draw/'N150FrameClient.h', app/'ServerConfig.h'):
    before = path.read_bytes()
    path.write_bytes(before+b'\n')
    reject(flag)
    path.write_bytes(before)

if extra:
    reject(*extra)
    forbidden = draw/'RamPanelAbi.h'
    forbidden.write_text('existing')
    reject(flag, *extra)
    forbidden.unlink()
sp.run([sys.executable, '-B', script, tree, manifest, flag, *extra], check=True)
sp.run(['sha256sum', '--quiet', '-c', manifest], cwd=tree, check=True)
assert len(manifest.read_text().splitlines()) == 33+len(extra)
reject(flag, *extra)
print(f'HOST_BOUND_STAGE=PASS old_files=32 new_files={33+len(extra)} '
      f'refused={8+2*len(extra)} input_unchanged=1')

kit = (out/'probe-kit.h').read_text()
hw = (out/'hw.inc').read_text()
interface = (draw/'HWInterface.h').read_text()
accel = acc.read_text()
desktop = (app/'Desktop.cpp').read_text()
settings = (app/'DesktopSettings.cpp').read_text()

hw = change(hw, 'virtual\tbool\t\t\t\tVerifyDesktopComposition() { return false; }',
            block(interface, 'virtual\tuint64\t\t\t\tPendingDesktopEpoch()', '\n\n'))
(out/'hw.inc').write_text(hw)
kit = change(kit, 'bool VerifyDesktopComposition() override;', '''uint64 PendingDesktopEpoch() override;
    bool VerifyDesktopComposition(uint64) override;
    bool StopDesktopSubmissions() override;
    bool TryDesktopMove(RenderingBuffer*,const BRegion&,int32,int32,bool&) override;
    bool fDesktopClosing=false;
    bool _CanPrepareDesktop();
    bool _DesktopSubmissionAllowed();''')

# The old fixture contains a ClippingRegion parser and mock painting
# primitives. Re-extract every dispatch decision from the bound stage.
dispatch = (out/'accelerant.inc').read_text()
for method_name in ('TryDesktopBatch', 'TryDesktopLayers', 'TryDesktopBlt'):
    sig = 'bool\nAccelerantHWInterface::'+method_name+'('
    dispatch = change(dispatch, method(dispatch, sig), method(accel, sig))
dispatch += '\n'+method(accel, 'bool\nAccelerantHWInterface::TryDesktopMove(')+'\n'
(out/'accelerant.inc').write_text(dispatch)
sig = 'bool\nAccelerantHWInterface::TryWindowBatch('
kit = change(kit, method(kit, sig), method(accel, sig))
sig = 'bool\nAccelerantHWInterface::VerifyDesktopComposition('
kit = change(kit, method(kit, sig), block(accel, 'bool\nAccelerantHWInterface::_CanPrepareDesktop()',
             'bool\nAccelerantHWInterface::TryWindowBatch('))
kit = change(kit, method(kit, 'bool\nAccelerantHWInterface::WithoutProfile()'),
             method(accel, 'uint64\nAccelerantHWInterface::PendingDesktopEpoch()').replace(
                 'uint64\nAccelerantHWInterface::PendingDesktopEpoch()', 'bool\nAccelerantHWInterface::WithoutProfile()'))

# Model the existing MultiLocker write exclusion with a host mutex.
kit = '#include <mutex>\n'+kit
kit = change(kit, 'struct AutoWriteLocker {', '''struct AutoWriteLocker {
    std::unique_lock<std::recursive_mutex> windows;
    explicit AutoWriteLocker(std::recursive_mutex& lock):windows(lock) {}''')
kit = change(kit, 'Lock fWindowLock,fScreenLock;', '''std::recursive_mutex fWindowLock;
    Lock fScreenLock,fDirectScreenLock;
    ::HWInterface* fWindowInterface=nullptr;
    bool fCompositionClosed=false;
    uint64 PendingCompositionEpoch();
    bool VerifyBoundComposition(uint64);
    bool StopBoundComposition();''')
start = kit.index('void Desktop::Optional()')
part = block(kit[start:], '// The compositor builds the screen', '\n}')
kit = change(kit, part, block(desktop, '// The compositor builds the screen', '// Restore brightness'))
assert 'VerifyDesktopComposition' not in block(desktop, 'Desktop::Init()', '// Restore brightness')
for sig in ('uint64\nDesktop::PendingCompositionEpoch()', 'bool\nDesktop::VerifyBoundComposition(',
            'bool\nDesktop::StopBoundComposition()'):
    kit += '\n'+method(desktop, sig)+'\n'
assert 'StopBoundComposition()' in method(desktop, 'void\nDesktop::_PrepareQuit()')
assert 'StopBoundComposition()' in block(desktop, 'case B_QUIT_REQUESTED:', 'fQuitting = true;')
state = block(settings, '\t\t\tif (!fNoCompositorSetting)', '\t\t\tsettings.AddBool("composited shadows"')
kit = change(kit, 'int writes=0;', '''int writes=0;
    template<class Message> void profile(Message& settings) {
'''+state+'    }')
kit += '''
struct LockedDesktopSettings {
    Desktop* fDesktop;
    DesktopSettingsPrivate* fSettings;
    void SetCompositedDesktop(bool);
};
'''+method(settings, 'void\nLockedDesktopSettings::SetCompositedDesktop(')+'\n'

# These independent bitmaps do not carry the display lease. In the
# bound-window profile neither wrapper may open a second service.
bitmap = (draw/'BitmapDrawingEngine.cpp').read_text()
assert 'n150_try_offscreen_' not in bitmap and 'DrawingEngine::FillRect(rect, color);' in bitmap
assert 'return DrawingEngine::CopyRect(rect, xOffset, yOffset);' in bitmap
service = (out/'service.cpp').read_text()
service = change(service, 'if (cmd.operation==N150_FRAME_ACQUIRE) {', '''if (cmd.operation==N150_FRAME_FINISH) {
        assert(model.sequence && cmd.completed==model.sequence);
        assert(cmd.generation==7 && cmd.client==3 && cmd.source==17 && cmd.destination==18);
        cmd.verified=1;
        return 0;
    }
    if (cmd.operation==N150_FRAME_ACQUIRE) {''')
(out/'service.cpp').write_text(service)

# Exercise the real front copy and software cursor. The RAM-only
# candidate additionally handles the initial 0-degree CPU surface.
for path, expected in ((up/'src/servers/app/drawing/ScreenRotation.h',
                        '7ae455c69aa34f43c7bf8e3921166e41c5212a05'),
                       (up/'src/servers/app/IntRect.cpp', '7c9a53d4c0c1830052a975ac7cfec2f42fb7f423')):
    assert sp.check_output(['git', 'hash-object', path], text=True).strip() == expected
shutil.copyfile(up/'src/servers/app/drawing/ScreenRotation.h', out/'ScreenRotation.h')
body = (draw/'HWInterface.cpp').read_text()
local = acc.with_suffix('.h').read_text()
kit = change(kit, 'struct Lock {', '''struct FixtureLock {
    bool nested=false;
    bool Lock() {
        if (!held) return take();
        assert(!nested);
        return nested=true;
    }''')
kit = change(kit, 'void Unlock() { put(); }', 'void Unlock() { if (nested) nested=false; else put(); }')
kit = change(kit, 'struct BAutolock {', 'using Lock=FixtureLock;\nstruct BAutolock {')
kit = change(kit, 'Lock fFloatingOverlaysLock,parallel;', 'mutable Lock fFloatingOverlaysLock,parallel;')
kit = change(kit, 'int32 fRotation=90;', '')
kit = change(kit, 'struct HWInterface {', '''#include "IntRect.h"
#include "ScreenRotation.h"
struct HWInterface {
    int32 fRotation=90;
    bool fFramePending=false,fHardwareCursorEnabled=false;
    mutable BRegion fPendingCursorDamage;
    IntRect cursor;
    IntRect _CursorFrame() const { return cursor; }
    RenderingBuffer* fCursorAndDragBitmap=nullptr;
    struct NoBackup {
        bool IsSet() const { return false; }
        NoBackup* operator->() const { abort(); }
        uint8* buffer;
        int32 left,top,right,bottom,bpr;
        bool cursor_hidden;
    };
    mutable NoBackup fCursorAreaBackup{};
    virtual status_t CopyBackToFront(const BRect&);
    virtual status_t _CopyBackToFront(BRegion&) { abort(); }
    virtual void _DrawCursor(IntRect) const;
    void _CopyToFront(uint8*,uint32,int32,int32,int32,int32) const;
    void _CopyToFrontRotated(const uint8*,uint32,int32,int32,int32,int32) const;
'''+block(interface,'// Publish only after the software cursor','// Adds where the cursor'))
kit = change(kit, 'struct AccelerantHWInterface:HWInterface {', '''struct AccelerantHWInterface:HWInterface {
    uint64 fFrontStores=0,fFrontFallbacks=0;
    status_t _CopyBackToFront(BRegion&) override;
    void _DrawCursor(IntRect) const override;
'''+block(local,'// Trusted owner only.', '\n\n')
    +'\n'+block(local,'virtual\tstatus_t\t\t\t_FinishRamCopy', '\n\n')
    +'\n'+block(local,'struct RamOutput {','fRamOutput{};')+'fRamOutput{};')
kit += '\n'+method((up/'src/servers/app/IntRect.cpp').read_text(), 'bool\nIntRect::Intersects(')
kit += '\n'+block(body, 'void\nHWInterface::_CopyToFront(', '\n\tRenderingBuffer* frontBuffer')+'\n abort();\n}\n'
for sig in ('void\nHWInterface::_CopyToFrontRotated(', 'void\nHWInterface::_DrawCursor(',
            'status_t\nHWInterface::CopyBackToFront('):
    kit += '\n'+method(body, sig)+'\n'
for sig in ('status_t\nAccelerantHWInterface::StartRamOutput(', 'bool\nAccelerantHWInterface::StopRamOutput(',
            'status_t\nAccelerantHWInterface::_CheckRamOutput(',
            'status_t\nAccelerantHWInterface::_FinishRamCopy(',
            'status_t\nAccelerantHWInterface::_CopyBackToFront(',
            'void\nAccelerantHWInterface::_DrawCursor('):
    kit += '\n'+method(accel, sig)+'\n'
kit = change(kit, 'void* Bits() { return data.data(); }', '''void* mapped=nullptr;
    void* Bits() { return mapped ? mapped:data.data(); }''')
sig = 'status_t\nAccelerantHWInterface::SetRotation('
kit = change(kit, method(kit, sig), method(accel, sig))
if extra:
    assert (draw/'RamPanelAbi.h').read_bytes() == (script.parent.parent/'owner/RamPanelAbi.h').read_bytes()
    for name, sha in (('Drivers.h', '1282e6f3404c9a7cfe2d3ae13b3433d8d48d0507'),
                      ('Select.h', '6aaf6b8183d9c2a19a45b6a881c1205aab824ab1')):
        path = up/'headers/os/drivers'/name
        assert sp.check_output(['git', 'hash-object', path], text=True).strip() == sha
        shutil.copyfile(path, out/name)
    mode = method(accel, 'status_t\nAccelerantHWInterface::SetMode(')
    assert 'if (fRamPanelSelected) {\n\t\tstatus = _InitRamPanel();\n\t\tif (status != B_OK)\n\t\t\treturn status;' in mode
    assert 'if (!fRamPanelSelected) {' in mode and '_kern_frame_buffer_update(' in mode
    open_card = method(accel, 'status_t\nAccelerantHWInterface::_OpenAccelerant(')
    assert 'fRamPanelSelected = false;' in open_card
    assert open_card.index('B_INIT_ACCELERANT') < open_card.index('fRamPanelSelected = strcmp(signature, "intel_extreme_n150.accelerant") == 0;') < open_card.index('_SetupDefaultHooks()')
    assert 'fRamPanelSelected ? NULL' in method(accel, 'status_t\nAccelerantHWInterface::_SetupDefaultHooks(')
    assert 'if (fRamPanelSelected)\n\t\treturn;' in method(accel, 'void\nAccelerantHWInterface::SetPageFlipping(')
    assert 'StopRamOutput' in method(accel, 'status_t\nAccelerantHWInterface::Shutdown(')
    kit = change(kit, 'struct AccelerantHWInterface:HWInterface {',
                 '''#include "RamPanelAbi.h"
struct AccelerantHWInterface:HWInterface {
    int fCardFD=77;
''')
    kit = change(kit, 'fRamOutput{};', 'fRamOutput{};\n'+block(local,'n150_panel::State\tfRamPanel', '\n\t\t\tbool\t\t\t\t_CanPrepareDesktop();'))
    kit = change(kit, 'virtual status_t _CopyBackToFront(BRegion&) { abort(); }',
                 'virtual status_t _CopyBackToFront(BRegion&);')
    kit += '\n'+method(body, 'status_t\nHWInterface::_CopyBackToFront(')+'\n'
    kit = change(kit, method(kit, 'void\nHWInterface::_CopyToFront('),
                 block(body, 'struct RowCopy {', '\n}\t// namespace')+'''
// Run the stock row routine synchronously in one host worker.
static bool parallel_rows(int n,size_t,void (*worker)(void*,int32,int32),void* data)
{
    if (n<16) return false;
    worker(data,0,n);
    return true;
}
'''+block(body, 'void\nHWInterface::_CopyToFront(', '\n\t\tcase B_RGB30:')
                 +'\n default: abort();\n }\n}\n')
    kit += '''
int fixtureControl(int,unsigned long,void*,size_t);
#define ioctl fixtureControl
'''+block(accel,'bool\nAccelerantHWInterface::_QueryRamPanel(',
           '// The owner has installed its anonymous RAM clone')+'\n#undef ioctl\n'
    kit += method(accel, 'status_t\nAccelerantHWInterface::_OpenRamOutputLocked(')+'\n'
(out/'probe-kit.h').write_text(kit)
