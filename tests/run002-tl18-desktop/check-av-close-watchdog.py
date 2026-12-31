#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Run the actual isolated Session::close methods on blocked host endpoints.
The host wait adapter shortens the wall-time wait; this is not a native timer test.
"""
from pathlib import Path
import subprocess as sp
import tempfile
import sys

path=Path(sys.argv[1])
source=path.read_text()
begin=source.index('\tbool close()\n\t{')
end=source.index('\n};',begin)
methods=source[begin:end]
assert 'spawn_thread(closeEntry,' in methods
assert 'wait_for_thread_etc(cleanup,B_ABSOLUTE_TIMEOUT,end,&result)' in methods
assert 'if (!session.close()) {' in source
failure=source[source.index('if (!session.close()) {'):source.index('if (vld) {',source.index('if (!session.close()) {'))]
assert 'result(1,"close",false);' in failure and '_exit(1);' in failure

fixture=r'''
#include <cassert>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>
using bigtime_t=int64_t;using thread_id=int;using int32=int32_t;using status_t=int;
enum { B_OK=0,B_ERROR=-1,B_TIMED_OUT=-2,B_INTERRUPTED=-3,B_NORMAL_PRIORITY=10,
       B_ABSOLUTE_TIMEOUT=1,B_QUIT_REQUESTED=2 };
static bigtime_t system_time(){
    using namespace std::chrono;
    return duration_cast<microseconds>(steady_clock::now().time_since_epoch()).count();
}
static std::mutex mutex;
static std::condition_variable cv;
static std::thread worker;
static int phase,blocked;
static bool unblock,finished,releaseFail;
static int32(*entry)(void*);
static void* cookie;
static status_t workerResult;
static unsigned callbacks;
void checkpoint(int p){
    std::unique_lock<std::mutex> l(mutex);++callbacks;
    if(p!=phase)return;
    blocked=p;cv.notify_all();cv.wait(l,[]{return unblock;});
}
thread_id spawn_thread(int32(*fn)(void*),const char* name,int priority,void* context){
    assert(!worker.joinable() && !strcmp(name,"N150 suite close") && priority==B_NORMAL_PRIORITY);
    entry=fn;cookie=context;return 17;
}
status_t resume_thread(thread_id id){
    assert(id==17);worker=std::thread([]{
        const status_t rc=entry(cookie);
        std::lock_guard<std::mutex> l(mutex);
        workerResult=rc;finished=true;cv.notify_all();
    });return B_OK;
}
status_t wait_for_thread_etc(thread_id id,int flags,bigtime_t deadline,status_t* result){
    assert(id==17 && flags==B_ABSOLUTE_TIMEOUT);
    // The production timeout is literally 10s, but waiting 10s per blocked
    // host endpoint is unnecessary. Verify the deadline and use a short
    // test wait after the helper enters the designated blocking operation.
    const bigtime_t left=deadline-system_time();assert(left>0 && left<=10000000);
    std::unique_lock<std::mutex> l(mutex);
    if(phase) {
        assert(cv.wait_for(l,std::chrono::seconds(2),[]{return blocked!=0;}));
        assert(!cv.wait_for(l,std::chrono::milliseconds(2),[]{return finished;}));
        return B_TIMED_OUT;
    }
    assert(cv.wait_for(l,std::chrono::seconds(2),[]{return finished;}));
    *result=workerResult;l.unlock();worker.join();return B_OK;
}
status_t wait_for_thread(thread_id id,status_t* result){assert(id==1);checkpoint(4);*result=0;return B_OK;}
struct Controller {
    bool Lock(){checkpoint(1);return true;}
    thread_id Thread(){return 1;}
    void SetVideoTarget(void*){checkpoint(2);}
    void SetVideoView(void*){}
    void Unlock(){}
    status_t PostMessage(int what){assert(what==B_QUIT_REQUESTED);checkpoint(3);return B_OK;}
};
struct Panel {bool Lock(){checkpoint(5);return true;}void Quit(){checkpoint(6);} };
struct Route {bool release(){checkpoint(7);return !releaseFail;} };
struct Session {
    Controller controllerValue;Panel panelValue;Route route;
    Controller* controller=&controllerValue;Panel* panel=&panelValue;bool running=true;
''' + methods + r'''
};
int main(){
    for(int p=0;p<=7;++p){
        phase=p;blocked=0;unblock=false;finished=false;callbacks=0;releaseFail=false;
        Session session;
        const bool ok=session.close();
        if(!p){assert(ok && finished && !worker.joinable() && !session.controller && !session.panel);}
        else {
            assert(!ok && worker.joinable());
            // No freeing or reusing the stack on an in-flight close. The
            // test alone releases its controlled blocker and joins before
            // destruction; run() instead deliberately _exit`s its process.
            {
                std::lock_guard<std::mutex> l(mutex);
                assert(blocked==p && !finished && callbacks==unsigned(p));
                assert((session.controller!=nullptr)==(p<=4));
                assert((session.panel!=nullptr)==(p<=6));
                unblock=true;cv.notify_all();
            }
            worker.join();assert(finished && !session.controller && !session.panel);
        }
    }
    phase=0;blocked=0;unblock=false;finished=false;releaseFail=true;
    Session failed;assert(!failed.close() && finished && !worker.joinable());
    Session unstarted;unstarted.running=false;finished=false;
    assert(!unstarted.close() && !worker.joinable() && !finished && unstarted.panel && unstarted.controller);
    puts("AV_CLOSE_WATCHDOG_HOST=PASS joined=1 blocked=7 helper_error=1 unstarted=1 deadline=ABSOLUTE host_wait=SHORTENED native_ports=NOT_RUN GPU=NOT_RUN");
}
'''
with tempfile.TemporaryDirectory() as d:
    w=Path(d);(w/'close.cpp').write_text(fixture)
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2','-pthread','-fsanitize=undefined','-fno-sanitize-recover=all',str(w/'close.cpp'),'-o',str(w/'close')],check=True)
    sp.run([w/'close'],check=True,timeout=10)
