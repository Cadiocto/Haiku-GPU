// SPDX-License-Identifier: MIT
// Test-only minimal Xlib interfaces. No Xlib macros in the BufferLab fixtures.
struct _XDisplay;
struct _XImage;
extern "C" {
_XDisplay* XOpenDisplay(const char*);
int XDefaultScreen(_XDisplay*);
int XDefaultDepth(_XDisplay*,int);
unsigned long XDefaultRootWindow(_XDisplay*);
void* XDefaultVisual(_XDisplay*,int);
unsigned long XVisualIDFromVisual(void*);
unsigned long XCreateSimpleWindow(_XDisplay*,unsigned long,int,int,
    unsigned,unsigned,unsigned,unsigned long,unsigned long);
int XMapRaised(_XDisplay*,unsigned long);
int XSync(_XDisplay*,int);
_XImage* XGetImage(_XDisplay*,unsigned long,int,int,unsigned,unsigned,unsigned long,int);
unsigned long XGetPixel(_XImage*,int,int);
int XDestroyImage(_XImage*);
int XDestroyWindow(_XDisplay*,unsigned long);
int XCloseDisplay(_XDisplay*);
}

namespace {
_XDisplay* x11=nullptr;
unsigned long window=0;
uint32_t expectedWindow[64][96];
unsigned long visual=0;

inline void openWindow()
{
    x11=XOpenDisplay(nullptr);
    require(x11,"XOpenDisplay");
    const auto screen=XDefaultScreen(x11);
    require(XDefaultDepth(x11,screen)==24,"24-bit Xvfb screen");
    visual=XVisualIDFromVisual(XDefaultVisual(x11,screen));
    window=XCreateSimpleWindow(x11,XDefaultRootWindow(x11),12,16,96,64,0,0,0);
    require(window && XMapRaised(x11,window),"map window");
    XSync(x11,0);
}

inline void checkWindow()
{
    require(eglWaitClient(),"finish before X read");
    XSync(x11,0);
    auto* image=XGetImage(x11,window,0,0,96,64,0xffffffUL,2); // ZPixmap
    require(image,"image after swap");
    for (int y=0;y<64;++y) for (int x=0;x<96;++x) {
        const auto seen=XGetPixel(image,x,y);
        const auto expected=expectedWindow[63-y][x]&0xffffff;
        if (seen!=expected) {
            std::fprintf(stderr,"window mismatch (%d,%d) actual=%lx expected=%x\n",
                x,y,seen,expected);
            std::exit(EXIT_FAILURE);
        }
    }
    XDestroyImage(image);
}
}
