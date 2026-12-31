#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the actual deferral branches with a synthetic owner. No engine access."""
from pathlib import Path
import tempfile,subprocess as sp,sys
run=Path(sys.argv[1]).resolve()/'experiments/run002'
kernel=(run/'kernel/NativeRenderService.cpp').read_text()
client=(run/'app_server/N150FrameClient.cpp').read_text()
media=(run/'kernel/NativeMediaPort.inc').read_text()
suite=(run/'app_server/N150-Run.sh').read_text()
def extract(body,start,stop):
    assert body.count(start)==1
    i=body.index(start)
    return body[i:body.index(stop,i)]
gate=extract(kernel,'// Never queue behind a lent engine','// The retained source is never used')
reply=extract(client,'if (cmd.operation==N150_FRAME_DEFERRED) {','t.uploaded+=upload;')
assert 'sOwner->pausePeer(offer.epoch,2)' in extract(media,'status_t claimMedia(','bool enterMedia(')
assert 'sOwner->resumePeer(sEpoch,2,proof)' in media.split('status_t giveMedia(')[1]
assert 'N150_BCS_WORK*) ((!step || receipt)) || return 1' in extract(suite,'vld_evidence() {','vld_turn() {')
cpp=r'''
#include "RenderFrameAbi.h"
#include <cassert>
#include <algorithm>
#include <cstdio>
#include <cstring>
constexpr int B_BUSY=-1, B_OK=0, nextStage=9;
struct Owner {
    bool pause=false;
    int peer=0;
    bool paused()const{return pause;}
    bool peerHeld(int gen,int n)const{return gen==42 && peer==n;}
} owner,*sOwner=&owner;
const int sEpoch=42;
int submit(n150_frame_command& q) {
    const bool regions=q.operation==N150_FRAME_REGIONS;
''' + gate + r'''
    return nextStage;
}
struct Traffic{
    uint64_t completed=9,submitted=10,issued=1,deferred=0,unavailable=0,deferredPixels=0,
        deferredUs=0,deferredMaxUs=0,deferredSparse=0;
} t;
bool fScratchClear=false;
int clears=0,errors=0;
bool fail(){++errors;return false;}
int64_t sampleTime(){return 2;}
template<class T> void clearProjection(int,int,const T&){++clears;}
bool consume(n150_frame_command cmd,n150_frame_command expected) {
    const bool sparse=true;
    const int in=1,out=2,download=1024,start=1;
    expected.completed=expected.submitted;
    expected.verified=1;
''' + reply + r'''
    return true;
}
int main(){
    n150_frame_command request{};
    request.generation=42;
    request.completed=9;
    request.submitted=10;
    request.operation=N150_FRAME_REGIONS;
    auto q=request;
    assert(submit(q)==nextStage);
    for(int peer:{1,2}) {
        owner={true,peer};
        q=request;
        assert(submit(q)==B_OK && q.operation==N150_FRAME_DEFERRED && !q.submitted && !q.verified);
        t={}; clears=0; fScratchClear=false;
        assert(!consume(q,request) && t.deferred==1 && t.issued==0 && t.completed==9
            && t.unavailable==1 && t.submitted==9 && clears==1 && fScratchClear);
        int e=errors;
        q.verified=1;
        assert(!consume(q,request) && errors==e+1 && clears==1);
        q=request;
        q.operation=N150_FRAME_EXEC;
        assert(submit(q)==B_BUSY);
        printf("peer=%d REGIONS=DEFERRED submitted=0 completed=9 issued=0 client=false EXEC=BUSY tamper=refused\n",peer);
    }
    owner={true,0}; q=request;
    assert(submit(q)==B_BUSY);
    owner={false,0}; q=request;
    assert(submit(q)==nextStage);
    puts("DEFER_GATE=PASS owner=MODEL preconditions=ASSUMED media_claim=SOURCE_ONLY GPU=NOT_RUN");
}
'''
with tempfile.TemporaryDirectory() as work:
    app=Path(work)/'probe'
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2','-fsanitize=undefined',
            '-fno-sanitize-recover=all','-I'+str(run/'render'),'-x','c++','-o',app,'-'],input=cpp,text=True,check=True)
    sp.run([app],check=True)
