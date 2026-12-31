#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""CPU-only exact method/failure injection against pinned staged source.
Usage: check-rotation-transaction.py BEFORE.cpp AFTER.cpp
No device, no panel access and no GPU commands.
"""
from pathlib import Path
import subprocess as sp
import tempfile
import sys

PREFIX = r'''
#include <cassert>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>
using uint32=uint32_t; using int32=int32_t;using uint64=uint64_t;using status_t=int;
using std::nothrow;
constexpr status_t B_OK=0, B_BUSY=-1, B_BAD_VALUE=-2, B_NOT_SUPPORTED=-3, B_NO_MEMORY=-4;
constexpr uint32 B_RGB32=1,B_RGBA32=2,B_RGB15=3;
static unsigned failures, objectFailures, allocations, destroyed;
struct RenderingBuffer {
    uint32 w,h,space;
    status_t status;
    std::vector<uint8_t> data;
    RenderingBuffer(uint32 width,uint32 height,uint32 color, bool failure=false)
      :w(width),h(height),space(color),status(failure?B_NO_MEMORY:B_OK),data(failure?0:size_t(w)*h*4,0x52){}
    virtual ~RenderingBuffer(){++destroyed;}
    uint32 Width()const{return w;} uint32 Height()const{return h;}
    uint32 ColorSpace()const{return space;} status_t InitCheck()const{return status;}
    void* Bits(){return data.data();}size_t BitsLength()const{return data.size();}
};
struct MallocBuffer : RenderingBuffer {
    static void* operator new(size_t n,const std::nothrow_t&) noexcept {
        ++allocations;
        if(objectFailures){--objectFailures;return nullptr;}
        return ::operator new(n,std::nothrow);
    }
    static void operator delete(void* p) noexcept {::operator delete(p);}
    static void operator delete(void* p,const std::nothrow_t&) noexcept {::operator delete(p);}
    MallocBuffer(uint32 w,uint32 h):RenderingBuffer(w,h,B_RGBA32,failures!=0){if(failures)--failures;}
};
template<typename T>class ObjectDeleter {
    T* p=nullptr;
public:
    ObjectDeleter()=default; explicit ObjectDeleter(T* v):p(v){}
    ~ObjectDeleter(){delete p;} bool IsSet()const{return p!=nullptr;}T* operator->()const{return p;}T* Get()const{return p;}
    void SetTo(T* v){if(v!=p){delete p;p=v;}}void Unset(){SetTo(nullptr);}T* Detach(){auto* v=p;p=nullptr;return v;}
};
struct ServerCursorReference { bool IsSet()const{return true;}void* Get()const{return nullptr;} };
struct AccelerantHWInterface {
    int32 fRotation=0;
    uint64 fDesktopGeneration=10,fVerifiedDesktop=10,fPendingDesktop=0;
    bool deny=false,inLock=false;
    unsigned notifications=0,cursorChanges=0;
    ObjectDeleter<RenderingBuffer> fFrontBuffer,fBackBuffer;
    AccelerantHWInterface():fFrontBuffer(new RenderingBuffer(1200,1920,B_RGB32)),fBackBuffer(new RenderingBuffer(1200,1920,B_RGBA32)){}
    status_t SetRotation(int32);
    #if FIXED
    status_t _UpdateBackBuffer(bool keepOld=false);
    #else
    status_t _UpdateBackBuffer();
    #endif
    bool IsValidRotation(int32 d){return d==0||d==90||d==180||d==270;}
    void _NotifyFrameBufferChanged(){++notifications;}
    ServerCursorReference Cursor(){return {};}
    void SetCursor(void*){++cursorChanges;}
};
struct AutoWriteLocker {
    AccelerantHWInterface* owner;
    AutoWriteLocker(AccelerantHWInterface* p):owner(p){p->inLock=!p->deny;}
    ~AutoWriteLocker(){owner->inLock=false;}
    bool IsLocked() const{return owner->inLock;}
};
'''
SUFFIX=r'''
static void failRotation(bool objectFailure, bool oneFailure){
    AccelerantHWInterface i; auto* old=i.fBackBuffer.Get();
    auto oldData=old->data;unsigned n=allocations;[[maybe_unused]] unsigned dead=destroyed;
    failures=objectFailure?0:(oneFailure?1:2);objectFailures=objectFailure?(oneFailure?1:2):0;
    assert(i.SetRotation(90)==B_NO_MEMORY&&i.fRotation==0);
    #if FIXED
    assert(i.fBackBuffer.Get()==old&&i.fBackBuffer->data==oldData&&i.fDesktopGeneration==11);
    assert(i.fPendingDesktop==0&&i.notifications==1&&i.cursorChanges==0);
    assert(allocations==n+1&&destroyed==dead+(objectFailure?0:1));
    #else
    assert(i.fDesktopGeneration==12&&i.notifications==1&&allocations==n+2);
    if(oneFailure){assert(i.fBackBuffer.IsSet()&&i.fBackBuffer->data!=oldData);}
    else assert(!i.fBackBuffer.IsSet());
    #endif
    failures=objectFailures=0;
}
int main(){
    for(bool objectFailure:{false,true})for(bool oneFailure:{false,true})failRotation(objectFailure,oneFailure);
    printf("allocation_failure_cases=4 old_contents_%s\n",FIXED?"preserved":"LOST");
    {AccelerantHWInterface i; i.deny=true;unsigned n=allocations;
     #if FIXED
     assert(i.SetRotation(90)==B_BUSY&&i.fRotation==0&&i.fDesktopGeneration==10&&allocations==n);
     assert(i.notifications==0&&i.cursorChanges==0);
     #else
     assert(i.SetRotation(90)==B_OK&&i.fRotation==90&&i.fDesktopGeneration==11&&allocations==n+1);
     #endif
    }printf("denied_write_lock=%s\n",FIXED?"refused":"OLD_MUTATION");
    {AccelerantHWInterface i;unsigned n=allocations;
     assert(i.SetRotation(90)==B_OK&&i.fRotation==90&&i.fDesktopGeneration==11&&i.fPendingDesktop==11);
     assert(i.fBackBuffer->Width()==1920&&i.fBackBuffer->Height()==1200&&allocations==n+1);
     assert(i.fBackBuffer->data.front()==255&&i.fBackBuffer->data.back()==255);
     assert(i.notifications==1&&i.cursorChanges==1);
     assert(i.SetRotation(90)==B_OK&&i.fDesktopGeneration==11&&allocations==n+1&&i.notifications==1);
     assert(i.SetRotation(270)==B_OK&&i.fDesktopGeneration==12&&i.fPendingDesktop==12&&allocations==n+2);
     assert(i.SetRotation(0)==B_OK&&i.fBackBuffer->Width()==1200&&i.fBackBuffer->Height()==1920&&i.fPendingDesktop==13);
    }
    {AccelerantHWInterface i; i.fFrontBuffer->space=B_RGBA32; i.fRotation=90;assert(i._UpdateBackBuffer()==B_OK); unsigned n=allocations;
     auto* old=i.fBackBuffer.Get();auto gen=i.fDesktopGeneration;
     assert(i.SetRotation(270)==B_OK&&i.fDesktopGeneration==gen+1&&i.fBackBuffer.Get()==old&&allocations==n);}
    {AccelerantHWInterface i; i.fFrontBuffer->w=1280;i.fFrontBuffer->h=720;failures=1;
     assert(i._UpdateBackBuffer()==B_NO_MEMORY&&!i.fBackBuffer.IsSet()&&i.fDesktopGeneration==11);}
    {AccelerantHWInterface i;i.fDesktopGeneration=UINT64_MAX;assert(i.SetRotation(90)==B_OK&&i.fDesktopGeneration==UINT64_MAX&&i.fPendingDesktop==0);}
    {AccelerantHWInterface i; i.fFrontBuffer->space=B_RGB15;assert(i.SetRotation(90)==B_NOT_SUPPORTED);assert(i.SetRotation(42)==B_BAD_VALUE);}
    puts("rotation_success_and_mode_controls=PASS GPU=NOT_RUN PANEL=NOT_RUN");
}
'''

def method(source, name):
    sig='status_t\nAccelerantHWInterface::'+name+'('
    assert source.count(sig)==1
    start=source.index(sig)
    return source[start:source.index('\n}',start)+2]+'\n'

assert len(sys.argv)==3
with tempfile.TemporaryDirectory() as work:
    for fixed,p in enumerate(sys.argv[1:]):
        src=Path(p).read_text()
        program=Path(work)/'probe.cpp'
        program.write_text(PREFIX+method(src,'SetRotation')+method(src,'_UpdateBackBuffer')+SUFFIX)
        exe=Path(work)/'test'
        sp.run(['g++','-std=c++17','-O1','-Wall','-Wextra','-Werror','-fsanitize=undefined','-fno-sanitize-recover=all',f'-DFIXED={fixed}',str(program),'-o',str(exe)],check=True)
        print('after' if fixed else 'before',flush=True)
        sp.run([str(exe)],check=True)
