#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Observe start/stop after the private streamFailure in the #152 source.
Host model only. The controller's delivery of an actual stop is not inferred."""
from pathlib import Path
import tempfile
import tarfile
import subprocess as sp
import sys
import hashlib

direct=Path(sys.argv[1]).resolve()/'native-direct'
prefix='src/apps/mediaplayer/media_node_framework/video/'
with tarfile.open(direct/'direct-source.tar.gz','r:gz') as archive:
    body=archive.extractfile(prefix+'VideoProducer.cpp').read()
    slot=archive.extractfile(prefix+'N150DirectSlot.h').read()
for name, data in [('VideoProducer.cpp',body),('N150DirectSlot.h',slot)]:
    digest=hashlib.sha256(data).hexdigest()
    assert digest+'  '+prefix+name in (direct/'DIRECT-SOURCES.sha256').read_text().splitlines()
src=body.decode()
start=src.index('void\nVideoProducer::_HandleStart(')
methods=src[start:src.index('void\nVideoProducer::_HandleTimeWarp(',start)]
i=src.index('if (err == n150_direct::streamFailure) {')
fault=src[i:src.index('// Only if everything went fine',i)]
tail=src[src.index('fManager->SetCurrentVideoTime(INT64_MAX);',i):]
assert 'fRunning =' not in src[i:]
assert tail.rstrip().endswith('return result;\n}')
cpp=r'''
#include <cassert>
#include <cstdio>
#include "N150DirectSlot.h"
#define TRACE(...) ((void)0)
using bigtime_t=int64_t;
enum { B_NORMAL_PRIORITY=1, B_OK=0 };
static int sem=0, spawned=0, resumed=0, joined=0, rc=0;
static int create_sem(int,const char*) { assert(!sem); return sem=1; }
static void delete_sem(int id) { assert(id==1 && sem); sem=0; }
static int spawn_thread(int(*)(void*),const char*,int,void*) { return ++spawned; }
static void resume_thread(int id) { assert(id==spawned); ++resumed; }
static void wait_for_thread(int id,int* result) {
    assert(!sem && id==spawned);
    ++joined; *result=rc;
}
struct Manager {
    int calls=0;
    void SetCurrentVideoTime(int64_t t) { assert(t==INT64_MAX); ++calls; }
};
struct VideoProducer {
    Manager* fManager;
    bool fRunning=false;
    int64_t fFrame=0,fFrameBase=0,fPerformanceTimeBase=0;
    int fThread=-1,fFrameSync=-1;
    void _HandleStart(bigtime_t);
    void _HandleStop();
    static int _FrameGeneratorThreadEntry(void*) { assert(false); }
    // Use the original private-error branch and return block only.
    int finishError() {
        int result=B_OK,err=n150_direct::streamFailure;
        bool running=true;
        do {
''' + fault + r'''
            assert(false);
        } while(running);
        assert(!running);
''' + tail + r'''
};
''' + methods + r'''
int main() {
    Manager m;
    VideoProducer p{&m};
    p._HandleStart(5);
    assert(p.fRunning && sem==1 && spawned==1 && resumed==1);
    rc=p.finishError();
    assert(rc==n150_direct::streamFailure && p.fRunning && m.calls==1);
    // No STOP event between worker exit and a new START.
    p._HandleStart(6);
    assert(p.fRunning && p.fPerformanceTimeBase==5 && spawned==1 && resumed==1 && !joined);
    p._HandleStop();
    assert(!p.fRunning && !sem && joined==1);
    p._HandleStart(7);
    assert(p.fRunning && p.fPerformanceTimeBase==7 && spawned==2 && resumed==2);
    rc=B_OK;
    p._HandleStop();
    assert(!p.fRunning && !sem && joined==2);
    puts("PASS 152 source model: producer thread returned streamFailure, fRunning=1, START without STOP ignored, STOP then START spawns second thread");
    puts("Controller events, real wait_for_thread, decoder renewal, audio and target device NOT_RUN");
}
'''
with tempfile.TemporaryDirectory() as work:
    w=Path(work)
    (w/'N150DirectSlot.h').write_bytes(slot)
    cmd=['g++','-std=c++17','-O2','-Wall','-Wextra','-Werror','-fsanitize=undefined',
         '-fno-sanitize-recover=all','-I'+work,'-x','c++','-','-o',str(w/'probe')]
    sp.run(cmd,input=cpp,text=True,check=True)
    sp.run([w/'probe'],check=True)
