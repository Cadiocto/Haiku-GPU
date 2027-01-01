// SPDX-License-Identifier: MIT
#pragma once
#include <Application.h>
#include <Bitmap.h>
#include <Message.h>
#include <Messenger.h>
#include <OS.h>
#include <Screen.h>
#include <View.h>
#include <Window.h>
#include <new>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <unistd.h>

// Optional RAM launcher only. A plain Interface Kit window. The two
// messages can only ask to compare pixels in this process's own window.
namespace n150_retained {
constexpr char signature[]="application/x-vnd.RenkuOS-N150GPUTest";
constexpr uint32_t active=0x4e575231, returned=0x4e575232, rejected=0x4e575230;
constexpr unsigned width=96,height=64,pixels=width*height;
inline BRect bounds() { return BRect(0,0,width-1,height-1); }
inline BRect frame() { return BRect(32,1056,32+width-1,1056+height-1); }

// 24 opaque tiles. Every RGB channel changes at each transition.
inline uint32_t tile(unsigned stage,unsigned index)
{
    return (((index*19+stage*71+17)&255)<<16)
        | (((index*43+stage*83+55)&255)<<8) | ((index*67+stage*97+11)&255);
}

inline uint64_t mix(uint64_t digest,uint32_t color)
{
    for (unsigned shift=0;shift<24;shift+=8)
        digest=(digest^((color>>shift)&255))*UINT64_C(1099511628211);
    return digest;
}

inline uint32_t reference(unsigned stage,unsigned i)
{
    return tile(stage,6*(i/width/16)+i%width/16);
}

inline uint64_t expected(unsigned stage)
{
    uint64_t digest=UINT64_C(14695981039346656037);
    for (unsigned i=0;i<pixels;++i) digest=mix(digest,reference(stage,i));
    return digest;
}

class Tiles final : public BView {
public:
    Tiles():BView(bounds(),"N150 retained tiles",B_FOLLOW_NONE,B_WILL_DRAW)
    {
        SetViewColor(B_TRANSPARENT_COLOR);
    }
    void Draw(BRect) override { paint(); drawn=true; }
    void paint()
    {
        SetDrawingMode(B_OP_COPY);
        unsigned i=0;
        for (unsigned y=0;y<height;y+=16) for (unsigned x=0;x<width;x+=16) {
            const auto rgb=tile(stage,i++);
            SetHighColor((rgb>>16)&255,(rgb>>8)&255,rgb&255,255);
            FillRect(BRect(x,y,x+15,y+15));
        }
    }
    unsigned stage=0;
    bool drawn=false;
};

class Window final : public BWindow {
public:
    Window():BWindow(frame(),"N150 retained window",B_NO_BORDER_WINDOW_LOOK,
        B_NORMAL_WINDOW_FEEL,B_NOT_MOVABLE|B_NOT_CLOSABLE|B_NOT_MINIMIZABLE|
        B_NOT_RESIZABLE|B_NOT_ZOOMABLE|B_AVOID_FOCUS) {}
    bool QuitRequested() override { return false; }
};

// Called only while holding the window lock. A short read can't match
// stale pixels. Ignore alpha, exclude the cursor, preserve screen mode.
inline bool sample(Window& window,Tiles& tiles,uint64_t& digest)
{
    tiles.Sync();
    BScreen screen(&window);
    BRect area=window.Frame();
    if (window.IsHidden() || area!=frame() || !screen.IsValid()
        || screen.Frame()!=BRect(0,0,1919,1199) || tiles.Window()!=&window) return false;
    BBitmap capture(bounds(),B_RGB32);
    if (capture.InitCheck()!=B_OK || !capture.Bits() || capture.BytesPerRow()!=int(width*4)
        || capture.BitsLength()<pixels*4) return false;
    auto* out=static_cast<uint32_t*>(capture.Bits());
    for (unsigned i=0;i<pixels;++i) out[i]=~reference(tiles.stage,i);
    if (screen.ReadBitmap(&capture,false,&area)!=B_OK || area!=frame()) return false;
    digest=UINT64_C(14695981039346656037);
    for (unsigned i=0;i<pixels;++i) {
        if ((out[i]&0xffffff)!=reference(tiles.stage,i)) return false;
        digest=mix(digest,out[i]);
    }
    return true;
}

class Session {
    Window* window=nullptr;
    Tiles* tiles=nullptr;
    thread_id thread=-1;
    pid_t shell=-1;
    uint64_t last=0;
    unsigned next=0;
    pthread_mutex_t gate=PTHREAD_MUTEX_INITIALIZER;

    // Wait only for the initial exposure on Show. Never redraw or retry
    // a mismatch. A BWindow looper owns all Draw callbacks.
    bool exposed()
    {
        for (unsigned i=0;i<150;++i) {
            if (window->LockWithTimeout(250000)!=B_OK) return false;
            const bool valid=window->Thread()==thread && !window->IsHidden();
            const bool drawn=tiles->drawn;
            window->Unlock();
            if (!valid || drawn) return valid && drawn;
            snooze(10000);
        }
        return false;
    }
    bool advance(unsigned phase,BMessage& reply)
    {
        if (phase!=next || !window || window->Thread()!=thread) return false;
        next=0; // A failed operation is never retried.
        if (phase==2) {
            if (window->LockWithTimeout(500000)!=B_OK) return false;
            const bool hidden=window->IsHidden();
            tiles->drawn=false;
            if (hidden) {
                window->Show();
                // A retained buffer can be shown without an exposure.
                // Request a redraw of the same view at its prior stage.
                tiles->Invalidate();
            }
            window->Unlock();
            if (!hidden || !exposed()) return false;
        }
        if (window->LockWithTimeout(500000)!=B_OK) return false;
        uint64_t old=0,current=0;
        bool ok=window->Thread()==thread && tiles->stage+1==phase
            && sample(*window,*tiles,old) && old==last;
        if (ok) {
            tiles->stage=phase;
            tiles->paint();
            ok=sample(*window,*tiles,current) && current!=old;
        }
        // Keep this exact object and looper. No visible window, pulses
        // or ongoing draws during the benchmark, playback or readbacks.
        if (!window->IsHidden()) window->Hide();
        window->Sync();
        ok=ok && window->IsHidden();
        window->Unlock();
        if (!ok || reply.AddInt32("team",getpid())!=B_OK
            || reply.AddInt32("thread",thread)!=B_OK || reply.AddUInt64("old",old)!=B_OK
            || reply.AddUInt64("new",current)!=B_OK) return false;
        last=current;
        next=phase+1;
        return true;
    }

public:
    Session()=default;
    Session(const Session&)=delete;
    Session& operator=(const Session&)=delete;
    ~Session() { close(); pthread_mutex_destroy(&gate); }

    // One worker creates the window before Go(). No requests are
    // accepted until the confirmed launch publishes the Bash team.
    bool open()
    {
        if (window || next) return false;
        window=new(std::nothrow) Window;
        if (!window) return false;
        tiles=new(std::nothrow) Tiles;
        if (!tiles) { window->Quit(); window=nullptr; return false; }
        window->AddChild(tiles);
        if (tiles->Window()!=window) {
            delete tiles;
            window->Quit();
            window=nullptr;
            return false;
        }
        window->Show();
        thread=window->Thread();
        if (thread<0 || !exposed() || window->LockWithTimeout(500000)!=B_OK) return false;
        const bool ok=sample(*window,*tiles,last);
        window->Unlock();
        if (ok) next=1;
        return ok;
    }
    void attach(pid_t child)
    {
        pthread_mutex_lock(&gate);
        if (next==1 && shell<0 && child>0) shell=child;
        pthread_mutex_unlock(&gate);
    }
    bool close()
    {
        pthread_mutex_lock(&gate);
        shell=-1;
        const bool complete=next==3;
        next=0;
        Window* const old=window;
        window=nullptr;
        tiles=nullptr;
        pthread_mutex_unlock(&gate);
        if (!old || !old->Lock()) return false;
        old->Quit();
        return complete;
    }
    // Application looper, never the child, performs both pixel checks.
    bool dispatch(BMessage* message)
    {
        if (message->what!=active && message->what!=returned) return false;
        BMessage reply(message->what);
        const auto sender=message->ReturnAddress().Team();
        team_info info{};
        pthread_mutex_lock(&gate);
        const bool child=shell>0 && message->IsSourceWaiting() && sender>0
            && get_team_info(sender,&info)==B_OK && info.team==sender && info.parent==shell;
        if (!child || !advance(message->what==active ? 1:2,reply)) reply.what=rejected;
        if (child && reply.what==rejected) next=0;
        if (message->IsSourceWaiting()
            && message->SendReply(&reply,static_cast<BHandler*>(nullptr),250000)!=B_OK && child)
            next=0;
        pthread_mutex_unlock(&gate);
        return true;
    }
};

// Direct child of N150-Run.sh. No new window, mode switch or app_server
// command. Fail if the launcher's exact team or signature is unavailable.
inline int request(bool after)
{
    team_info shell{};
    const auto parent=getppid();
    if (parent<=0 || get_team_info(parent,&shell)!=B_OK || shell.team!=parent
        || shell.parent<=0) return 1;
    status_t status=B_ERROR;
    BMessenger launcher(signature,shell.parent,&status);
    BMessage query(after ? returned:active),reply;
    if (status!=B_OK || !launcher.IsValid() || launcher.Team()!=shell.parent
        || launcher.SendMessage(&query,&reply,500000,5000000)!=B_OK
        || reply.what!=query.what || reply.GetInt32("team",-1)!=shell.parent
        || reply.GetInt32("thread",-1)<=0) return 1;
    const auto old=reply.GetUInt64("old",0),current=reply.GetUInt64("new",0);
    if (old!=expected(after ? 1:0) || current!=expected(after ? 2:1)) return 1;
    return printf("N150_RETAINED stage=%s team=%d thread=%d x=32 y=1056 w=96 h=64 "
        "samples=2 rgb_pixels=12288 bad_rgb=0 old_bgr_fnv64=%016llx "
        "new_bgr_fnv64=%016llx scanout=UNMEASURED\n",after ? "returned":"active",
        int(shell.parent),int(reply.GetInt32("thread",-1)),(unsigned long long)old,
        (unsigned long long)current)>0 && !fflush(stdout) ? 0:1;
}
} // namespace n150_retained
