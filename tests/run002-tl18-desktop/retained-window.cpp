// SPDX-License-Identifier: MIT
// Interface Kit model. The real launcher header is included below.
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <map>
#include <pthread.h>
#include <string>
#include <unistd.h>
#include <vector>

using team_id=int;
using thread_id=int;
using status_t=int;
enum {
    B_OK=0, B_ERROR=-1, B_RGB32=1, B_TRANSPARENT_COLOR=2, B_OP_COPY=3,
    B_FOLLOW_NONE=0, B_WILL_DRAW=1, B_NO_BORDER_WINDOW_LOOK=0, B_NORMAL_WINDOW_FEEL=0,
    B_NOT_MOVABLE=1, B_NOT_CLOSABLE=2, B_NOT_MINIMIZABLE=4, B_NOT_RESIZABLE=8,
    B_NOT_ZOOMABLE=16, B_AVOID_FOCUS=32
};
constexpr int owner=100,shell=200,command=300;
struct team_info { int team,parent; };
static int sender=command,actualParent=shell;
static int get_team_info(int id,team_info* info)
{
    if (id==command) *info={command,actualParent};
    else if (id==shell) *info={shell,owner};
    else return B_ERROR;
    return B_OK;
}
static void snooze(int us) { assert(us>0); }
enum Fault { Good, MissingDraw, BadArea, Portrait, BadSize, NoWindow, LostTeam, Invalid,
    ForeignShell, NoMessenger, ReadError, ShortRead, BlueMismatch, WrongReply, Busy, NewThread,
    WrongPhase, Repeated, Cancel, AfterActive, NoReturnDraw, BadReturn, LostReply, OldFrame,
    ReplyCorruption, FailBound, BeforeAttach };
static Fault fault=Good;
struct BRect {
    int l,t,r,b;
    BRect(int x,int y,int u,int v):l(x),t(y),r(u),b(v) {}
    bool operator!=(const BRect& a) const { return l!=a.l || t!=a.t || r!=a.r || b!=a.b; }
};
static std::vector<uint32_t> output(96*64);
static int windows,shows,samples;
static bool visible;
struct BWindow;
static BWindow* instance;
struct BView {
    uint32_t color=0;
    explicit BView(BRect rect,const char*,int,int) { assert(!(rect!=BRect(0,0,95,63))); }
    virtual ~BView()=default;
    virtual void Draw(BRect)=0;
    BWindow* Window() { return fault==NoWindow ? nullptr:instance; }
    void SetViewColor(int c) { assert(c==B_TRANSPARENT_COLOR); }
    void SetDrawingMode(int c) { assert(c==B_OP_COPY); }
    void SetHighColor(uint8_t r,uint8_t g,uint8_t b,uint8_t a) {
        assert(a==255);
        color=(unsigned(r)<<16)|(unsigned(g)<<8)|b;
    }
    void FillRect(BRect r) {
        assert(visible && r.l>=0 && r.r<96 && r.t>=0 && r.b<64);
        for (int y=r.t;y<=r.b;++y)
            for (int x=r.l;x<=r.r;++x) output[y*96+x]=color;
    }
    void Sync() {}
    void Invalidate() { if (fault!=NoReturnDraw) Draw({0,0,95,63}); }
};
struct BWindow {
    BView* view=nullptr;
    BWindow(BRect r,const char*,int,int,int flags) {
        assert(!(r!=BRect(32,1056,127,1119)) && flags==63 && !instance);
        instance=this;
        ++windows;
    }
    virtual ~BWindow() { --windows; visible=false; instance=nullptr; delete view; }
    virtual bool QuitRequested() { return true; }
    int Thread() { return fault==NewThread && samples>=1 ? 12:11; }
    BRect Frame() const { return fault==BadArea ? BRect(33,1056,128,1119):BRect(32,1056,127,1119); }
    void AddChild(BView* child) { if (fault!=NoWindow) view=child; }
    void Show() {
        assert(!visible && !QuitRequested());
        visible=true;
        ++shows;
        // A kept buffer on Show #2 produces no implicit Draw.
        if (shows==1 && fault!=MissingDraw) view->Draw({0,0,95,63});
    }
    void Hide() { assert(visible); visible=false; std::fill(output.begin(),output.end(),0); }
    bool IsHidden() const { return !visible; }
    void Sync() {}
    bool Lock() { return true; }
    int LockWithTimeout(int t) { assert(t>0); return fault==Busy && samples ? B_ERROR:B_OK; }
    void Unlock() {}
    void Quit() { delete this; }
};
struct BBitmap {
    std::vector<uint32_t> data;
    BBitmap(BRect rect,int format):data(96*64) {
        assert(format==B_RGB32 && !(rect!=BRect(0,0,95,63)));
    }
    int InitCheck() { return B_OK; }
    void* Bits() { return data.data(); }
    size_t BitsLength() { return data.size()*4; }
    int BytesPerRow() { return fault==BadSize ? 95*4:96*4; }
};
struct BScreen {
    explicit BScreen(BWindow* target) { assert(target==instance); }
    bool IsValid() const { return fault!=Invalid; }
    BRect Frame() const { return fault==Portrait ? BRect(0,0,1199,1919):BRect(0,0,1919,1199); }
    int ReadBitmap(BBitmap* capture,bool cursor,BRect* rect) {
        assert(visible && !cursor && !(*rect!=BRect(32,1056,127,1119)));
        ++samples;
        if (fault==ReadError) return B_ERROR;
        for (size_t i=0;i<output.size()-unsigned(fault==ShortRead);++i)
            capture->data[i]=output[i]|(unsigned(i%256)<<24);
        if (fault==BlueMismatch || (fault==BadReturn && samples==5)
            || (fault==OldFrame && samples==2) || (fault==FailBound && samples==3))
            capture->data[2048]^=1;
        return B_OK;
    }
};
struct BHandler {};
struct BMessage;
static bool relay(BMessage*);
static BMessage* answer;
struct BMessenger {
    int target;
    explicit BMessenger(int id):target(id) {}
    explicit BMessenger(const char* signature,int id,int* rc):target(id) {
        assert(std::string(signature)=="application/x-vnd.RenkuOS-N150GPUTest");
        *rc=fault==NoMessenger ? B_ERROR:B_OK;
    }
    bool IsValid() const { return target>0; }
    int Team() const { return target; }
    int SendMessage(BMessage*,BMessage*,int,int);
};
struct BMessage {
    uint32_t what;
    std::map<std::string,uint64_t> fields;
    explicit BMessage(uint32_t id=0):what(id) {}
    BMessenger ReturnAddress() const { return BMessenger(sender); }
    bool IsSourceWaiting() const { return answer!=nullptr; }
    int SendReply(BMessage* message,BHandler*,int deadline) {
        assert(answer && deadline>0);
        if (fault==LostReply) return B_ERROR;
        *answer=*message;
        return B_OK;
    }
    int AddInt32(const char* key,int value) { fields[key]=value; return B_OK; }
    int AddUInt64(const char* key,uint64_t value) { fields[key]=value; return B_OK; }
    int GetInt32(const char* key,int other) {
        return fields.count(key) ? static_cast<int>(fields[key]):other;
    }
    uint64_t GetUInt64(const char* key,uint64_t other) {
        return fields.count(key) ? fields[key]:other;
    }
};
int BMessenger::SendMessage(BMessage* m,BMessage* reply,int send,int receive)
{
    assert(target==owner && send>0 && receive>send);
    answer=reply;
    assert(relay(m));
    answer=nullptr;
    if (fault==WrongReply) reply->what=0;
    if (fault==ReplyCorruption) reply->fields["old"]^=1;
    return B_OK;
}
#define getpid() owner
#define getppid() 200
#include "N150RetainedWindow.h"
#undef getppid
#undef getpid

using namespace n150_retained;
static Session* live;
static bool relay(BMessage* msg) { return live->dispatch(msg); }

static void run(Fault mode)
{
    Session session;
    live=&session;
    fault=mode;
    sender=mode==LostTeam ? 500:command;
    actualParent=mode==ForeignShell ? 999:shell;
    shows=samples=0;
    assert(!instance && !windows && !visible);
    BMessage unrelated;
    assert(!session.dispatch(&unrelated));
    const bool opened=session.open();
    if (mode==MissingDraw || mode==BadArea || mode==Portrait || mode==BadSize
        || mode==NoWindow || mode==Invalid || mode==ReadError || mode==ShortRead
        || mode==BlueMismatch) { assert(!opened); return; }
    assert(opened && visible && shows==1 && samples==1);
    auto* const initial=instance;
    if (mode==Cancel) return;
    if (mode==BeforeAttach) { assert(request(false)==1); return; }
    session.attach(shell);
    if (mode==WrongPhase) { assert(request(true)==1 && request(false)==1); return; }
    const int first=request(false);
    if (mode!=Good && mode!=Repeated && mode!=AfterActive && mode!=NoReturnDraw
        && mode!=BadReturn) { assert(first==1 && !session.close()); return; }
    assert(!first && !visible && windows==1 && instance==initial && samples==3);
    if (mode==Repeated) { assert(request(false)==1 && request(true)==1); return; }
    if (mode==AfterActive) { assert(!session.close()); return; }
    assert(std::all_of(output.begin(),output.end(),[](uint32_t p) { return !p; }));
    const int second=request(true);
    if (mode!=Good) { assert(second==1 && !session.close()); return; }
    assert(!second && !visible && instance==initial && shows==2 && windows==1 && samples==5);
    assert(session.close() && !session.close() && !instance && request(true)==1);
}

int main()
{
    assert(expected(0)==UINT64_C(0xb007332e45e42725));
    assert(expected(1)==UINT64_C(0x35a3b51d34d7e725));
    assert(expected(2)==UINT64_C(0x99707f5c8cbd8f25));
    for (int i=0;i<=BeforeAttach;++i) {
        run(Fault(i));
        assert(!windows && !instance && !visible);
    }
    printf("HOST_RETAINED_MODEL=PASS cases=%d same_window=1 samples=5 rgb_pixels=30720 "
        "physical_scanout=UNMEASURED hardware=NOT_RUN\n",BeforeAttach+1);
}
