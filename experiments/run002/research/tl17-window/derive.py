# SPDX-License-Identifier: MIT
"""Compile a second copy of the exact RCS/BufferLab EGL test on an X window."""
import sys
from pathlib import Path
src=Path(sys.argv[1]).read_text()
def replace(a,b):
    global src
    if src.count(a)!=1:
        raise ValueError('recheck EGL test integration at '+a)
    src=src.replace(a,b)
replace('bool extension(const char* list,','''} // anonymous namespace
#include "WindowTest.h"
namespace {
bool extension(const char* list,''')
replace('EGLDisplay display=eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA,EGL_DEFAULT_DISPLAY,nullptr);',
        'openWindow();\n\tEGLDisplay display=eglGetDisplay(x11);')
replace('EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,','EGL_SURFACE_TYPE,EGL_PBUFFER_BIT|EGL_WINDOW_BIT,')
replace('EGLConfig config{};', 'EGLConfig config{},configs[256]{};')
replace('eglChooseConfig(display,spec,&config,1,&count) && count==1,"config");',
        '''eglChooseConfig(display,spec,configs,256,&count) && count>0,"config");
    for (EGLint i=0;i<count && !config;++i) {
        EGLint id=0;
        require(eglGetConfigAttrib(display,configs[i],EGL_NATIVE_VISUAL_ID,&id),"visual");
        if (static_cast<unsigned long>(id)==visual) config=configs[i];
    }
    require(config,"matching X11 visual");''')
replace('const EGLint outputSize[]={EGL_WIDTH,96,EGL_HEIGHT,64,EGL_NONE};',
        'const EGLint outputSize[]={EGL_NONE};')
replace('eglCreatePbufferSurface(display,config,outputSize)','eglCreateWindowSurface(display,config,window,outputSize)')
replace('require(canvas[y][x]==expected,"presentation pixel or margin");',
        '''require((canvas[y][x]&0xffffff)==(expected&0xffffff),"presentation RGB or margin");
        expectedWindow[y][x]=expected;''')
replace('require(eglSwapBuffers(display,output),"pbuffer swap");',
        'require(eglSwapBuffers(display,output),"window swap");\n\t\tcheckWindow();')
replace('std::puts("PASS TL17 software EGL: 64 independent context refusals, 64 shared PBO texture "',
        '''XDestroyWindow(x11,window);
    XCloseDisplay(x11);
    std::puts("PASS TL17 X11 software EGL 64 swaps, 393216 RGB checks after swap, "''')
replace('blits to 96x64 pbuffer with flips and margin checks, no window or GPU',
        '96x64 Xvfb window, CPU llvmpipe, no GPU')
Path(sys.argv[2]).write_text(src)
