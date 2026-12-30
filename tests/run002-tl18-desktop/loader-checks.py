#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux DSOs and Interface Kit fixtures. No target execution, decoder or device."""
from pathlib import Path
import os
import io
from contextlib import redirect_stdout
import shlex
import re
import runpy
import shutil
import subprocess as sp
import sys
import tempfile

base = Path(__file__).resolve().parents[2]/'experiments/run002'
sys.path.insert(0, str(base/'boot/media'))
import guest_probes as checks

staged = Path(sys.argv[1]).resolve()/'src'
app = staged/'apps/mediaplayer'
worker = staged/'apps/n150-va-direct'
kit = staged/'kits/media'
tmp = tempfile.TemporaryDirectory()
root = Path(tmp.name)
player = root/'data/n150-direct'
media = root/'data/n150-va'
for p in (player/'lib', media, root/'EGL', root/'GL'):
    p.mkdir(parents=True, exist_ok=True)
flags = [os.environ.get('CXX', 'g++'), '-std=c++17', '-Wall', '-Wextra', '-Werror', '-O2',
         '-fPIC', '-I'+str(root), '-I'+str(app), '-I'+str(kit),
         '-I'+str(app/'media_node_framework/video'), '-I'+str(worker/'rcs')]


def compile(path, body, *extra):
    sp.run([*flags, '-x', 'c++', '-', *extra, '-o', path], check=True, input=body, text=True)


def dso(path, body, *libs):
    compile(path, body, '-shared', '-Wl,-soname,'+path.name, '-Wl,--no-as-needed',
            '-L'+str(media), *['-l:'+name for name in libs])


# Preserve actual dlsym, dladdr, stat, device and inode comparisons. Only
# substitute the prefix of the expected target paths inside these processes.
(root/'paths.h').write_text(r'''
#pragma once
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/stat.h>
#include <dlfcn.h>
inline std::string file(const char* path) {
    return std::string(getenv("FIXTURE"))+path;
}
#ifndef KIT_BUILD
extern "C" int __real_stat(const char*,struct stat*);
extern "C" int __wrap_stat(const char* name,struct stat* out) {
    if (strncmp(name,"/boot/system/",13)) return __real_stat(name,out);
    if (getenv("OTHER") && strstr(name,getenv("OTHER"))) name="/boot/system/other";
    return __real_stat(file(name+12).c_str(),out);
}
#endif
''')
(root/'other').write_text('different inode')
(root/'image.h').write_text(r'''
#pragma once
#include <stdint.h>
#include <dlfcn.h>
#include <cstdlib>
typedef intptr_t image_id;
enum { B_OK=0, B_SYMBOL_TYPE_TEXT=2 };
extern "C" int get_image_symbol(image_id,const char*,int,void**);
extern "C" int unload_add_on(image_id);
#ifdef KIT_BUILD
int get_image_symbol(image_id id,const char* name,int type,void** out) {
    if (type!=B_SYMBOL_TYPE_TEXT || getenv("NO_FACTORY")) return -1;
    *out=dlsym(reinterpret_cast<void*>(id),name);
    return *out ? 0:-1;
}
int unload_add_on(image_id id) {
    return dlclose(reinterpret_cast<void*>(id)) || getenv("NO_UNLOAD") ? -1:0;
}
#endif
''')
dso(player/'lib/libmedia.so', r'''
#define KIT_BUILD
#include "paths.h"
#include <image.h>
struct entry_ref {
    int id;
    bool operator==(const entry_ref& other) const { return id==other.id; }
};
int get_ref_for_path(const char* path,entry_ref* ref) {
    static int calls=0;
    ref->id=getenv("STALE_ENTRY") ? ++calls:1;
    return getenv("NO_REGISTRY") || strcmp(path,"/boot/system/add-ons/media/plugins/ffmpeg") ? -1:0;
}
image_id load_add_on(const char* path) {
    if (strcmp(path,"/boot/system/data/n150-direct/ffmpeg") || getenv("NO_ADDON")) return -1;
    void* lib=dlopen(file(path+12).c_str(),RTLD_LOCAL|RTLD_NOW);
    return lib ? reinterpret_cast<intptr_t>(lib):-1;
}
#include "N150PrivatePlugin.h"
''')
dso(player/'ffmpeg', 'extern "C" void instantiate_plugin() { __builtin_trap(); }')
main = (app/'MainApp.cpp').read_text()
assert main.count('#include "N150PlayerCheck.h"') == 1
start = main.index('int\nmain(int argc, char** argv)')
body = main[start:main.index('EventQueue::CreateDefault();', start)]+'return 88;\n}\n'
compile(player/'N150Player', '#include "paths.h"\n#define N150_DIRECT_PRODUCER 1\n'
        '#include "N150DirectSlot.h"\n#include "N150PlayerCheck.h"\n'
        'namespace n150_av { int run(unsigned=0,bool=false) { __builtin_trap(); } }\n'
        'namespace n150_player { int run(const char*) { __builtin_trap(); } }\n'+body, '-Wl,--wrap=stat',
        '-Wl,--export-dynamic-symbol=n150_player_claim_v2', '-L'+str(player/'lib'),
        '-Wl,--no-as-needed', '-l:libmedia.so', '-ldl')

# Use the actual video EGL table. A first call to initialize EGL, create
# a context, show the window, or run the worker is a test failure.
api = (worker/'rcs/IrisClientApi.h').read_text()
names = set(re.findall(r'X\((egl\w+)\)', api))
gl = set(re.findall(r'X\((gl\w+)\)', api))
assert 'eglSwapBuffers' in names and 'eglGetCurrentDisplay' in names
(root/'EGL/egl.h').write_text('#define EGL_NO_CONTEXT nullptr\n#define EGL_NO_DISPLAY nullptr\n'
    + '\n'.join('void* '+s+('(const char*);' if s=='eglGetProcAddress' else '();') for s in sorted(names)))
(root/'EGL/eglext.h').touch()
(root/'GL/glcorearb.h').write_text('\n'.join('void* '+s+'();' for s in sorted(gl)))
dso(media/'libdrm.so.2', 'extern "C" void drmIoctl() { __builtin_trap(); }')
egl = r'''
#include <cstdlib>
#include <cstring>
extern "C" {
static void device() { __builtin_trap(); }
void* eglGetProcAddress(const char* symbol) {
    return getenv("NO_DEVICE_ENTRY") || strcmp(symbol,"eglRenkuIrisCurrentDeviceV1")
        ? nullptr:reinterpret_cast<void*>(device);
}
void* eglGetCurrentContext() { return getenv("CONTEXT"); }
void* eglGetCurrentDisplay() { return getenv("DISPLAY_ACTIVE"); }
}
'''
for s in sorted(names-{'eglGetCurrentContext', 'eglGetCurrentDisplay', 'eglGetProcAddress'}):
    egl += 'extern "C" void* '+s+'() { __builtin_trap(); }\n'
dso(media/'libEGL_n150.so.1', egl, 'libdrm.so.2')
libs = {'libavcodec.so.60': 'avcodec_version', 'libavutil.so.58': 'avutil_version', 'libva.so.2': 'vaGetImage'}
for name, symbol in libs.items():
    dso(media/name, 'extern "C" void '+symbol+'() { __builtin_trap(); }')
for name in ('Application.h', 'View.h', 'Bitmap.h', 'Window.h'):
    (root/name).touch()
(root/'N150WindowWorker.h').write_text(r'''
#include "paths.h"
#include <unistd.h>
#include <vector>
extern "C" void avcodec_version(), avutil_version(), vaGetImage();
enum { B_OK=0, B_ERROR=-1, B_FOLLOW_ALL=1, B_WILL_DRAW, B_RGB32, B_TITLED_WINDOW,
    B_NOT_CLOSABLE, B_NOT_ZOOMABLE, B_NOT_RESIZABLE, B_AVOID_FOCUS };
typedef int status_t;
struct BRect {
    int l,t,r,b;
    BRect(int x=0,int y=0,int xx=959,int yy=599):l(x),t(y),r(xx),b(yy) {}
    bool operator==(BRect a) const { return l==a.l && t==a.t && r==a.r && b==a.b; }
};
struct BApplication {
    BApplication(const char*,int* rc) { *rc=getenv("NO_APP") ? -1:0; }
    int InitCheck() { return 0; }
};
struct BBitmap {
    std::vector<unsigned> pixels;
    BBitmap(BRect,int):pixels(960*600) {}
    int InitCheck() { return 0; }
    unsigned BytesPerRow() { return getenv("PITCH") ? 1:960*4; }
    size_t BitsLength() { return 960*600*4; }
    void* Bits() { return getenv("ALIAS") ? static_cast<void*>(getenv("ALIAS")):pixels.data(); }
    BRect Bounds() { return {}; }
};
struct BWindow;
#ifdef CHECK_PUBLISH
struct BView;
static BView* attached=nullptr;
static BRect bounds,src,dst;
static unsigned draws=0,shows=0;
static std::vector<unsigned> screen(960*600);
#endif
struct BView {
    BWindow* parent=nullptr;
    BView(BRect,const char*,int,int) {}
    virtual ~BView()=default;
    BWindow* Window() { return parent; }
    virtual void Draw(BRect) {}
#ifdef CHECK_PUBLISH
    void DrawBitmap(BBitmap* image,BRect from,BRect to) {
        ++draws;
        src=from;
        dst=to;
        if (!(src==dst)) return;
        for (int j=src.t;j<=src.b;++j) for (int i=src.l;i<=src.r;++i)
            screen.at(j*960+i)=image->pixels.at(j*960+i);
    }
    BRect Bounds() { return bounds; }
#else
    void DrawBitmap(BBitmap*,BRect,BRect) { abort(); }
    BRect Bounds() { return {}; }
#endif
};
struct BWindow {
    BView* view=nullptr;
    BWindow(BRect,const char*,int,int) {}
    virtual ~BWindow() { delete view; }
    virtual bool QuitRequested() { return true; }
    BRect Bounds() { return {}; }
    void AddChild(BView* v) {
        view=v; v->parent=this;
#ifdef CHECK_PUBLISH
        attached=v;
#endif
    }
    int Run() { return getenv("NO_LOOP") ? -1:1; }
    int LockWithTimeout(int) { return getenv("BUSY") ? -1:0; }
    void Unlock() {}
#ifdef CHECK_PUBLISH
    void Show() { ++shows; }
#else
    void Show() { abort(); }
#endif
    bool IsHidden() { return !getenv("VISIBLE"); }
    void Quit() { delete this; }
};
namespace n150_ipc { struct Tag {}; }
namespace n150_gl {
constexpr int windowWidth=960, windowHeight=600;
struct Box { int x,y,w,h; };
template<class Sink> struct WindowWorker {
    struct Stats { int windowCopies,downloadBytes,uploadBytes,bitmapBytes,vaReads,vaReadBytes,
        vaUploadBytes,vaNewPairs,vaUpdatedPairs; };
    explicit WindowWorker(Sink&) { abort(); }
    int run(int,char**) { abort(); }
    Stats traffic() { abort(); }
};
}
''')
compile(media/'n150-va-direct', (worker/'integration/NativeDirectWorker.cpp').read_text(),
        '-D__HAIKU__', '-Wl,--wrap=stat', '-L'+str(media), *['-l:'+s for s in libs], '-ldl')


# Exercise the exact staged BView and synchronous WindowSink separately.
# The hidden loader probe above still aborts on every show or draw.
native = (worker/'integration/NativeDirectWorker.cpp').read_text()
readback = (worker/'app_server/N150WindowWorker.h').read_text()
readback = readback[readback.index('class WindowReadback {'):readback.index('template<class Sink>')]
publish = (Path(__file__).parent/'window-publish.inc').read_text()
compile(root/'publish', native.replace('int main(', 'int workerMain(')
        + '\nnamespace n150_gl {\n'+readback+'}\n'+publish,
        '-D__HAIKU__', '-DCHECK_PUBLISH', '-Wl,--wrap=stat', '-L'+str(media),
        *['-l:'+s for s in libs], '-ldl')
pub = sp.run([root/'publish'], check=True, env=dict(LD_LIBRARY_PATH=str(media)),
             stderr=sp.PIPE, text=True)
assert pub.stderr == ('N150_BVIEW published=123 retained=2 source_px=121 n=120 '
                      'publish_p95_us=114 publish_p99_us=119 scanout=UNTESTED\n'), pub.stderr

symbols = runpy.run_path(str(base/'integration/verify-direct.py'))['verify_loaders']
images = root/'images'
images.mkdir()
for src, dst in ((player/'N150Player', 'MediaPlayer'), (player/'ffmpeg', 'ffmpeg-plugin'),
                 (player/'lib/libmedia.so', 'libmedia.so'), (media/'n150-va-direct', 'n150-va-direct')):
    shutil.copyfile(src, images/dst)
symbols(images)
for name, token in (('MediaPlayer', b'--verify-private-loader'), ('ffmpeg-plugin', b'instantiate_plugin'),
                    ('libmedia.so', b'n150_direct_probe_plugin_v1'), ('n150-va-direct', b'--verify-window-loader')):
    path = images/name
    original = path.read_bytes()
    path.write_bytes(original.replace(token, b'X'+token[1:]))
    try:
        symbols(images)
    except ValueError:
        pass
    else:
        raise AssertionError('missing symbol allowed in '+name)
    path.write_bytes(original)


def run(index, args=None, rc=0, **extra):
    name, argv, _, expected = checks.DIRECT[index]
    env = dict(FIXTURE=str(root), LD_LIBRARY_PATH=str(player/'lib')+':'+str(media), **extra)
    proc = sp.run([(media if index else player)/name, *(args or argv)], env=env,
                  text=True, capture_output=True, timeout=5)
    assert proc.returncode == rc and not proc.stderr, (rc, proc, extra)
    assert proc.stdout == ('' if rc else expected[0]+'\n'), (proc, extra)


for i in (0, 1):
    run(i)
    run(i, [*checks.DIRECT[i][1], 'extra'], 1 if i else 2)
for path in ('N150Player', 'libmedia.so', 'ffmpeg'):
    run(0, rc=1, OTHER=path)
for fault in ('NO_FACTORY', 'NO_UNLOAD', 'STALE_ENTRY', 'NO_REGISTRY', 'NO_ADDON'):
    run(0, rc=1, **{fault: '1'})
for path in (*libs, 'libEGL_n150', 'libdrm'):
    run(1, rc=1, OTHER=path)
for fault in ('NO_APP', 'CONTEXT', 'DISPLAY_ACTIVE', 'NO_DEVICE_ENTRY', 'VISIBLE',
              'PITCH', 'ALIAS', 'BUSY', 'NO_LOOP'):
    run(1, rc=1, **{fault: '1'})
run(1, ['--direct'], 1)
print('HOST_DIRECT_LOADERS=PASS STAGED_SOURCE=1 RUNTIME=Linux WINDOW=fixture NEGATIVE=25 ELF_REFUSALS=4 GPU=NOT_RUN')

# Run the generated shell unchanged apart from its isolated paths and waits.
# Only the earlier probes are stand-ins. Both new programs are the same
# binaries just tested above, and their stdout must satisfy the host parser.
with redirect_stdout(io.StringIO()):
    review = runpy.run_path(str(Path(__file__).resolve().parents[1]/'run002_guest_report_bcs0.py'))
tag = review['build']
(root/checks.PRIMARY).write_text(review['stamped'])
view = media/checks.VIEW[0]
rows = checks.checks(True, True)
assert rows[-3:] == (checks.VIEW, *checks.DIRECT)
for name in {row[0] for row in rows[:-2]}:
    body = ['#!/bin/sh', 'case "$*" in']
    for target, args, status, output in rows[:-2]:
        if target != name:
            continue
        if name == checks.VIEW[0]:
            output += ('TL18_VIEW_TIMES screen=640x480 sync_us='+'/'.join(['1']*16)
                       +' read_us='+'/'.join(['1']*17),)
        body += [shlex.quote(' '.join(args))+')',
                 "printf '%s\\n' "+' '.join(map(shlex.quote, output)), f'exit {status} ;;']
    (media/name).write_text('\n'.join(body+['*) exit 92 ;;', 'esac', '']))
    (media/name).chmod(0o700)
script = (checks.block(tag, True, True).decode()
          .replace('/boot/home/Desktop', str(root)).replace(checks.BASE, str(media)+'/')
          .replace('/boot/system/bin/n150_desktop_run', str(view))
          .replace(checks.PLAYER, str(player/'N150Player'))
          .replace('/bin/sleep 1', '/bin/sleep 0.02').replace('/bin/sync', ':'))
report = root/checks.REPORT
for fault in ({}, {'NO_REGISTRY': '1'}, {'CONTEXT': '1'}):
    report.unlink(missing_ok=True)
    sp.run(['/bin/bash', '--posix'], input=script+'\nwait\n', text=True, timeout=8, cwd=root,
           env=dict(FIXTURE=str(root), LD_LIBRARY_PATH=str(player/'lib')+':'+str(media), **fault),
           check=True)
    data = report.read_bytes()
    if not fault:
        assert checks.validate(data, tag, True, True)['attempts'] == 1
        assert data.count(b'probe=') == len(rows)
        continue
    assert (b'probe=n150-va-direct' in data) == ('NO_REGISTRY' not in fault)
    try:
        checks.validate(data, tag, True, True)
    except ValueError:
        continue
    raise AssertionError('loader error accepted')
print('HOST_DIRECT_HOOK=PASS STAGED_PROGRAMS=2 FAILURES_REJECTED=2 QEMU=NOT_RUN')
