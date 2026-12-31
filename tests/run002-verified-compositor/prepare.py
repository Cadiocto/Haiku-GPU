#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the real optional and stock startup paths with instrumented host fixtures."""
from pathlib import Path
import hashlib
import subprocess
import os
import sys
import shutil

here = Path(__file__).resolve().parent
load = here.parent/'run002-desktop-load'
run = here.parents[1]/'experiments/run002'
up, out = map(Path, sys.argv[1:3])
late = sys.argv[3:] == ['--late']
assert late or not sys.argv[3:]
tree = out/'tree'
manifest = out/'desktop.sha256'
app = tree/'src/servers/app'
draw = app/'drawing'
stage = run/'app_server/stage-verified-compositor.py'
flag = '--enable-verified-compositor'


def launch(script, *args, refuse=False, env=None):
    p = subprocess.run([sys.executable, '-B', script, *args], text=True, capture_output=True, env=env)
    if bool(p.returncode) != refuse:
        raise SystemExit('unexpected stage result '+str(script)+' '+p.stdout+p.stderr)


def reject(*options):
    before = {p: p.read_bytes() for p in app.rglob('*') if p.is_file()}
    listing = manifest.read_bytes()
    launch(stage, tree, manifest, *options, refuse=True)
    assert before == {p: p.read_bytes() for p in app.rglob('*') if p.is_file()}
    assert manifest.read_bytes() == listing


def method(source, name):
    assert source.count(name) == 1, name
    start = source.index(name)
    return source[start:source.index('\n}', start)+2]+'\n\n'


def between(s, start, end):
    at = s.index(start)
    return s[at:s.index(end, at)]


def replace(text, old, new):
    assert text.count(old) == 1, old
    return text.replace(old, new)


# Reuse the stock geometry, fixtures and 15 extra upstream pins from --visible.
launch(here.parent/'run002-tl18-desktop/stage.py', up, out)
for line in (here.parent/'run002-m2-desktop/pinned.git').read_text().splitlines():
    name = line.split(' ', 1)[1]
    (tree/name).parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(up/name, tree/name)
for name in ('Desktop.cpp', 'DesktopSettings.cpp', 'DesktopSettingsPrivate.h', 'ServerConfig.h', 'Jamfile', 'WindowBuffer.cpp', 'WindowBuffer.h'):
    shutil.copyfile(up/'src/servers/app'/name, app/name)
manifest.unlink()
launch(run/'boot/stage-live-desktop.py', tree, manifest)
launch(run/'app_server/stage-desktop-session.py', tree, manifest)
reject(flag)
profile = out/'profile'
listing = out/'profile.sha256'
shutil.copytree(tree, profile)
shutil.copyfile(manifest, listing)
driver = run/'app_server/stage-desktop-run.py'
for allowed, turn in (('0', '1'), ('1', 'invalid')):
    env = dict(os.environ, TL18_PROFILE=allowed, TL18_LATE_ROTATION=turn)
    launch(driver, profile, listing, refuse=True, env=env)
    assert listing.read_bytes() == manifest.read_bytes()
    subprocess.run(['sha256sum', '--quiet', '-c', listing], cwd=profile, check=True)
env = dict(os.environ, TL18_PROFILE='1', TL18_LATE_ROTATION=str(int(late)))
launch(driver, profile, listing, env=env)
launch(driver, tree, manifest)
assert len(manifest.read_text().splitlines()) == 27
original = (app/'Desktop.cpp').read_text()
assert 'VerifyDesktopComposition' not in original and 'TL18 compose_start' not in original
reject()
reject('--enable')
for path in (app/'ServerConfig.h', app/'Desktop.cpp', app/'DesktopSettingsPrivate.h', draw/'N150FrameClient.h',
             draw/'interface/local/AccelerantHWInterface.cpp'):
    saved = path.read_bytes()
    path.write_bytes(saved+b'\n')
    reject(flag)
    path.write_bytes(saved)
turn = '--allow-late-rotation'
if late:
    reject(turn)
    reject(flag, '--allow-late')
launch(stage, tree, manifest, flag, *([turn] if late else []))
assert len(manifest.read_text().splitlines()) == (32 if late else 30)
assert ('TryWindowBatch' in (app/'WindowBuffer.cpp').read_text()) == late
assert listing.read_bytes() == manifest.read_bytes()
subprocess.run(['sha256sum', '--quiet', '-c', listing], cwd=profile, check=True)
print('HOST_VERIFIED_PROFILE=PASS CLI_MATCH=1 INVALID_ENV=2 LATE_ROTATION='+str(int(late)))
subprocess.run(['sha256sum', '--quiet', '-c', manifest], cwd=tree, check=True)
# The production cursor fix must survive both the explicit optional stage
# and the automatic TL18 profile, including late/window overlays.
cursor = Path('src/servers/app/drawing/HWInterface.cpp')
expected = '2e2cb0aa38e64bf5e9e27c78e0cd9d526f97eecb87b3b15a93ded8430e53731a'
for src, hashes in ((tree, manifest), (profile, listing)):
    assert hashlib.sha256((src/cursor).read_bytes()).hexdigest() == expected
    assert hashes.read_text().splitlines().count(expected+'  '+str(cursor)) == 1
print('HOST_CURSOR_ALPHA_LIVE=PASS explicit=1 profile=1 sha256='+expected)
reject(flag)
print(f'HOST_VERIFIED_STAGE=PASS original_files=27 optional_files={32 if late else 30} refused='
      +str(11 if late else 9)+' input_unchanged=1')

for name in ('Compositor.cpp', 'Compositor.h'):
    shutil.copyfile(app/name, out/name.lower())
shutil.copyfile(draw/'HWInterface.h', out/'interface.h')
accel = (draw/'interface/local/AccelerantHWInterface.cpp').read_text()
sig = 'bool\nAccelerantHWInterface::TryDesktopLayers('
drawing = (out/'drawing.inc').read_text()
(out/'drawing.inc').write_text(replace(drawing, method(drawing, sig), method(accel, sig)))
launch(load/'visible.py', up, out)
comp = (app/'Compositor.cpp').read_text()
header = (app/'Compositor.h').read_text()
desktop = (app/'Desktop.cpp').read_text()
settings = (app/'DesktopSettings.cpp').read_text()
private = (app/'DesktopSettingsPrivate.h').read_text()
kit = (load/'visible-kit.h').read_text()
kit = replace(kit, 'struct HWInterface {', '''static bool failWrite=false,failVideo=false,safe=false;
static int flipRequests=0,compositorError=0;
struct AutoWriteLocker {
    bool active=!failWrite;
    explicit AutoWriteLocker(void*) {}
    bool IsLocked() const { return active; }
};
#include <StorageDefs.h>
#define B_SAFEMODE_FAIL_SAFE_VIDEO_MODE 1
#define B_SAFEMODE_SAFE_MODE 2
static status_t _kern_get_safemode_option(int name,char* output,size_t* n) {
    if (!(name==1 ? failVideo:safe)) return B_NAME_NOT_FOUND;
    assert(*n>8); strcpy(output,"enabled"); *n=7; return B_OK;
}
#define debug_printf std::printf
struct HWInterface {
    void SetPageFlipping(bool enable) { flipRequests+=enable; }''')
kit = replace(kit, 'bool fFlipping=false;', '''bool fFlipping=false,fPageFlippingWanted=false,doubleBuffer=true;
    uint64 fVerifiedDesktop=0;
    bool WithoutProfile();
    bool VerifyDesktopComposition() override;''')
kit = replace(kit, 'bool IsDoubleBuffered() const override { return true; }',
              'bool IsDoubleBuffered() const override { return doubleBuffer; }')
verify = method(accel, 'bool\nAccelerantHWInterface::VerifyDesktopComposition()')
negative = ('#undef N150_DESKTOP_QUALIFY\n'+verify.replace('VerifyDesktopComposition', 'WithoutProfile')
            +'#define N150_DESKTOP_QUALIFY 1\n')
kit = replace(kit, '#undef system_time', method(accel, 'bool\nuse_fail_safe_video_mode()')
              +verify+negative+'#undef system_time')
file_flag = next(line for line in settings.splitlines() if 'status == B_ENTRY_NOT_FOUND;' in line
                 and 'fNoCompositorSetting' in line)
saved = between(settings, '\t\t\tbool composited;', '\n\t\t\tbool shadows;')
getter = next(line for line in private.splitlines() if 'NoCompositorSetting()' in line)
setting = next(line for line in private.splitlines() if 'fNoCompositorSetting = false;' in line)
kit = replace(kit, 'struct Desktop {', '''struct Saved {
    status_t status;
    bool value;
    status_t FindBool(const char*,bool* p) { if (status==B_OK) *p=value; return status; }
};
struct DesktopSettingsPrivate {
    bool fCompositedDesktop=false;
    int writes=0;
    enum { kAppearanceSettings=1 };
    void Save(int) { ++writes; }
    bool CompositedDesktop() const;
    void SetCompositedDesktop(bool);
    uint8 CompositedGlass() const { return 0; }
    uint8 CompositedGlassOpacity() const { return 93; }
    '''+setting+getter+'''
    void load(status_t status,Saved settings) {
        '''+file_flag+'''
        if (status==B_OK) {
            '''+saved+'''
        }
    }
};
'''+method(settings, 'bool\nDesktopSettingsPrivate::CompositedDesktop()')
    +method(settings, 'void\nDesktopSettingsPrivate::SetCompositedDesktop(')+'''
template<class T> struct Holder {
    T* p=nullptr;
    ~Holder() { Unset(); }
    void Unset() { delete p; p=nullptr; }
    bool IsSet() const { return p!=nullptr; }
    void SetTo(T* v) { p=v; }
    T* operator->() { return p; }
};
struct Desktop {
    DesktopSettingsPrivate setting;
    DesktopSettingsPrivate* fSettings=&setting;
    Holder<Compositor> fCompositor;
    bool _IsSafeMode() const;
    void Original();
    void Optional();''')
keep = next(line for line in header.splitlines() if 'KeepDesktopPages()' in line)
member = next(line for line in header.splitlines() if 'fKeepDesktopPages = false;' in line)
kit = replace(kit, 'struct Compositor {', '''struct Compositor {
    status_t InitCheck() const { return compositorError; }
    void SetGlass(uint8 glass,uint8 opacity) { assert(!glass && opacity==93); }
    void ScreenReleased();
    '''+member+keep)
kit += method(desktop, 'bool\nDesktop::_IsSafeMode() const')
kit += method(comp, 'void\nCompositor::ScreenReleased()')
for src, name in [(original, 'Original'), (desktop, 'Optional')]:
    block = between(src, '// The compositor builds the screen', '// Restore brightness')
    kit += 'void Desktop::'+name+'()\n{\n'+block+'\n}\n'
assert ('TL18 compose_wait' in accel) == late
if late:
    from rotation import add
    kit = add(kit, up, desktop, accel, (draw/'HWInterface.cpp').read_text(), method, between, replace)
    from window_route import bind
    kit = bind(kit, up, app, out, accel, comp, method, between, replace)
    kit = '#define HAVE_LATE_ROTATION 1\n'+kit
(out/'probe-kit.h').write_text(kit)
service = (load/'service.cpp').read_text()
service = replace(service, 'Model model;', '#include "fault.h"\nModel model;')
service = replace(service, '++model.opens;', '''++model.opens;
    if (fault==FailOpen) return -1;''')
service = replace(service, 'cmd.client=3;', '''if (fault==FailAcquire) return -1;
        cmd.client=3;''')
service = replace(service, 'cmd.destination=18;', '''cmd.destination=fault==Alias ? 17:18;''')
service = replace(service, 'FrameList list', '''if (fault==BackendLost) return -1;
#ifdef HAVE_DEFERRED
        if (fault==Deferred) {
            cmd.operation=N150_FRAME_DEFERRED;
            cmd.submitted=0;
            return 0;
        }
#endif
        FrameList list''')
service = replace(service, 'if (!model.drop) assert(transferRegions(cmd,dst,false)==B_OK);',
'''if (fault!=NoWrite) assert(transferRegions(cmd,dst,false)==B_OK);
        if (fault==LostAfter) return -1;
        if (fault==NoProof) cmd.verified=0;
        if (fault==Stale) --cmd.completed;
        if (fault==BadPixel) reinterpret_cast<uint8_t*>(cmd.output)[0]^=1;''')
(out/'service.cpp').write_text(service)
