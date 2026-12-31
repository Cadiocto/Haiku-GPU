#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read only host regression. Reproduce the distinct return values of clone and bind."""
import tempfile
from pathlib import Path
import subprocess as sp
import sys
src=Path(sys.argv[1] if len(sys.argv)>1 else '.')/'experiments/run002'
def method(path,sig):
    raw=(src/path).read_text()
    start=raw.index('status_t '+sig+'(')
    return raw[start:raw.index('\n}',start)+2]+'\n'
cpp=r'''
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <cstddef>
#define N150_DESKTOP_SESSION 1
using status_t = int;
constexpr int B_OK=0, B_NOT_ALLOWED=-1, B_BAD_VALUE=-2;
enum class Phase { Published, Online, Lost };
Phase sPhase=Phase::Published;
int sTeam=-1,sCurrent=1;
uint64_t sPublisher=11;
bool sRetained=false,sClosing=false,sLive=true;
struct SessionGuard {};
bool closing(){return sClosing;}
bool live(){return sLive;}
int team_get_current_team_id(){return sCurrent;}
int gLock=0;
void mutex_lock(int* lock){assert(*lock==0);*lock=1;}
void mutex_unlock(int* lock){assert(*lock==1);*lock=0;}
struct intel_info { int open_count=1,panel_area=8; };
struct Panel { int area=8; bool retained=false; } panel,*sPanel=&panel;
bool ready(uint64_t p){return p==sPublisher;}
struct Owner { bool (*clone_ready)(uint64_t)=ready; } owner,*sBoundOwner=&owner;
int last=99,attempts=0,cloneRc=0;
status_t n150_clone(intel_info*,void*,size_t){return cloneRc;}
status_t panelTrace(const char*,status_t rc){last=rc;++attempts;return rc;}
'''
cpp+=method('kernel/NativeRenderService.cpp','cloned')
cpp+='''
struct Desktop { status_t (*cloned)(uint64_t); } service{cloned},*sDesktop=&service;
'''
cpp+=method('owner/DisplayPublisher.inc','cloneOwnedPanel')
cpp+=r'''
int main(){
    intel_info info{};
    auto call=[&](){int rc=cloneOwnedPanel(&info,nullptr,0); assert(gLock==0);return rc;};
    cloneRc=B_BAD_VALUE; assert(call()==B_BAD_VALUE && attempts==0);
    cloneRc=B_OK; sClosing=true;
    assert(call()==B_OK && attempts==1 && last==B_NOT_ALLOWED && sTeam==-1);
    puts("PUBLISHED closing=1 clone_result=B_OK bind=B_NOT_ALLOWED online=0");
    sClosing=false;sLive=false;
    assert(call()==B_OK && attempts==2 && last==B_NOT_ALLOWED && sTeam==-1);
    puts("PUBLISHED live=0 clone_result=B_OK bind=B_NOT_ALLOWED online=0");
    sLive=true;
    assert(call()==B_OK && attempts==3 && last==B_OK && sTeam==1 && sPhase==Phase::Online);
    sCurrent=2;
    assert(call()==B_OK && attempts==4 && last==B_NOT_ALLOWED && sTeam==1);
    puts("ONLINE other_team=1 clone_result=B_OK bind=B_NOT_ALLOWED original_team_kept=1");
    sRetained=true; assert(call()==B_NOT_ALLOWED && attempts==4);
    puts("HOST_BIND cases=6 mixed_status=3 hardware=NOT_RUN");
}
'''
with tempfile.TemporaryDirectory() as work:
    c=Path(work)/'bind.cpp'
    exe=Path(work)/'bind'
    c.write_text(cpp)
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-Wno-unused-variable','-fsanitize=undefined','-fno-sanitize-recover=all',str(c),'-o',str(exe)],check=True)
    sp.run([str(exe)],check=True)
