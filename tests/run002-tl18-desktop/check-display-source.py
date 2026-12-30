#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Replay pinned BScreen retrace and read-buffer selection with a host IPC fixture."""
from hashlib import sha256
import os
from pathlib import Path
import subprocess as sp
import sys
import tempfile

if len(sys.argv) != 2 or not __debug__:
    raise SystemExit("usage: python3 -B check-display-source.py PINNED_RENKUOS")
root = Path(__file__).resolve().parents[2]
upstream = Path(sys.argv[1]).resolve()
pin = '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
assert sp.check_output(['git', '-C', upstream, 'rev-parse', 'HEAD'], text=True).strip() == pin
rc2 = root/'src/add-ons/accelerants/intel_extreme/N150.cpp'
assert sha256(rc2.read_bytes()).hexdigest() == '98da72b808a6f0f2b9927a1d467e3ebc3400ddb15300449c1beaaad22fa5a822'
driver = (root/'src/add-ons/kernel/drivers/graphics/intel_extreme/device.cpp').read_text()
start = driver.index('if (is_n150_panel(info))', driver.index('device_ioctl(void* data'))
branch = driver[start:driver.index('switch (op)', start)]
assert 'N150_CLONE_PANEL' in branch and 'B_GET_ACCELERANT_SIGNATURE' in branch
assert 'if (op != INTEL_GET_DEVICE_NAME)\n\t\t\treturn B_DEV_INVALID_IOCTL;' in branch
panel = rc2.read_text()
assert 'compute_display_timing(1200, 1920, 60, false' in panel
assert 'B_ACCELERANT_RETRACE_SEMAPHORE: return (void*)panel_retrace;' in panel
hook = next(line for line in panel.splitlines() if line.startswith('static sem_id panel_retrace()'))


def pinned(path):
    sp.run(['git', '-C', upstream, 'diff', '--quiet', 'HEAD', '--', path], check=True)
    return (upstream/path).read_text()


def body(text, name):
    offset = text.index('\n'+name)+1
    return text[text.rindex('\n', 0, offset-1)+1:text.index('\n}', offset)+2]


api = pinned('src/kits/interface/Screen.cpp')
screen = pinned('src/kits/interface/PrivateScreen.cpp')
app = pinned('src/servers/app/ServerApp.cpp')
engine = pinned('src/servers/app/drawing/DrawingEngine.cpp')
accel = pinned('src/servers/app/drawing/interface/local/AccelerantHWInterface.cpp')
assert 'fLink.Attach<sem_id>(fDesktop->HWInterface()->RetraceSemaphore());' in app
read = app[app.index('case AS_READ_BITMAP:'):app.index('case AS_BEGIN_WINDOW_DRAG:')]
assert read.index('compositor->Flush()') < read.index('->ReadBitmap(')
assert 'RenderingBuffer* buffer = interface->DrawingBuffer();' in app[app.index('case AS_SCREEN_OBSERVER_READ:'):]
copy = body(engine, 'DrawingEngine::ReadBitmap(')
selector = copy[copy.index('RenderingBuffer* buffer ='):copy.index('if (buffer == NULL)')]
definitions = [hook, body(accel, 'AccelerantHWInterface::RetraceSemaphore('),
               body(screen, 'BPrivateScreen::_RetraceSemaphore('),
               body(screen, 'BPrivateScreen::WaitForRetrace('),
               body(api, 'BScreen::WaitForRetrace(bigtime_t timeout)')]
with tempfile.TemporaryDirectory() as work:
    folder = Path(work)
    unit = folder/'panel.cpp'
    unit.write_text('''
#include <cassert>
#include <cstddef>
#include <cstdint>
using int32=int;
using sem_id=int;
using status_t=int;
using bigtime_t=int64_t;
using accelerant_retrace_semaphore=sem_id(*)();
enum { AS_GET_RETRACE_SEMAPHORE, B_ACCELERANT_RETRACE_SEMAPHORE,
       B_RELATIVE_TIMEOUT, B_OK=0, B_ERROR=-1, B_BAD_SEM_ID=-2,
       B_UNSUPPORTED=-3, B_INTERRUPTED=-4, B_TIMED_OUT=-5 };
static unsigned lookups=0, waited=0;
static bool positive=false;
static sem_id panel_retrace();
static sem_id valid() { return 73; }
struct AutoWriteLocker { explicit AutoWriteLocker(void*) {} };
struct AccelerantHWInterface {
    sem_id fRetraceSemaphore=-1;
    sem_id RetraceSemaphore();
    accelerant_retrace_semaphore fAccelerantHook(int feature,void*) {
        assert(feature==B_ACCELERANT_RETRACE_SEMAPHORE);
        ++lookups;
        return positive ? valid : panel_retrace;
    }
} device;
namespace BPrivate {
struct AppServerLink {
    void StartMessage(int msg) { assert(msg==AS_GET_RETRACE_SEMAPHORE); }
    template<class T> void Attach(T id) { assert(id==0); }
    int FlushWithReply(status_t& result) { return result=B_OK; }
    template<class T> void Read(T* value) { *value=device.RetraceSemaphore(); }
};
}
status_t acquire_sem_etc(sem_id sem,int n,int flags,bigtime_t timeout) {
    assert(sem==73 && n==1 && flags==B_RELATIVE_TIMEOUT && timeout==16667);
    return ++waited==1 ? B_INTERRUPTED : B_TIMED_OUT;
}
struct BPrivateScreen {
    int ID() { return 0; }
    bool fRetraceSemValid=false;
    sem_id fRetraceSem=-1;
    sem_id _RetraceSemaphore();
    status_t WaitForRetrace(bigtime_t);
};
struct BScreen {
    BPrivateScreen* fScreen;
    status_t WaitForRetrace(bigtime_t);
};
'''+'\n'.join(definitions)+'''
struct RenderingBuffer {};
struct Card {
    int rotation;
    bool buffered;
    RenderingBuffer cache, front;
    int Rotation() { return rotation; }
    bool IsDoubleBuffered() { return buffered; }
    RenderingBuffer* DrawingBuffer() { return &cache; }
    RenderingBuffer* FrontBuffer() { return &front; }
};
RenderingBuffer* readBuffer(Card* fGraphicsCard, bool preferBackBuffer) {
''' + selector + '''
    return buffer;
}
int main() {
    BPrivateScreen privateScreen;
    BScreen client{&privateScreen};
    for (unsigned i=0;i<120;++i) assert(client.WaitForRetrace(16667)==-1);
    assert(lookups==1 && waited==0);
    positive=true;
    BPrivateScreen control;
    client.fScreen=&control;
    assert(client.WaitForRetrace(16667)==B_TIMED_OUT && waited==2);
    Card card{};
    assert(readBuffer(&card,false)==&card.front);
    for (int angle=90;angle<=270;angle+=180) {
        card.rotation=angle;
        for (int i=0;i<4;++i) {
            card.buffered=i&1;
            assert(readBuffer(&card,i&2)==&card.cache);
        }
    }
}
''')
    binary = folder/'panel'
    sp.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-Wall', '-Wextra', '-Werror',
            '-O2', '-fsanitize=undefined', '-fno-sanitize-recover=all', unit, '-o', binary], check=True)
    sp.run([binary], check=True)
print('HOST_PANEL_API=PASS pinned_rc2=1 waits=0 attempts=120 rotated_read=LOGICAL scanout=UNMEASURED')
