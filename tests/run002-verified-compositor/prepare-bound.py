#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the bound-window patch with the same RenkuOS fixtures as --late."""
from pathlib import Path
import shutil
import subprocess as sp
import sys

here = Path(__file__).resolve().parent
script = here.parents[1]/'experiments/run002/app_server/stage-bound-compositor.py'
up, out = map(Path, sys.argv[1:])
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

sp.run([sys.executable, '-B', script, tree, manifest, flag], check=True)
sp.run(['sha256sum', '--quiet', '-c', manifest], cwd=tree, check=True)
assert len(manifest.read_text().splitlines()) == 33
reject(flag)
print('HOST_BOUND_STAGE=PASS old_files=32 new_files=33 refused=8 input_unchanged=1')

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
(out/'probe-kit.h').write_text(kit)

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
