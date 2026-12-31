#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the actual owner-stop handlers with a CPU-only dependency double.
No device calls, no real restoration proof and no changes to admission.
"""
from pathlib import Path
import subprocess as sp
import tempfile

root = Path(__file__).resolve().parents[4]
source = (root/'experiments/run002/kernel/NativeRenderService.cpp').read_text()
start = 'status_t stopLocked(uint64_t publisher)\n{'
end = 'status_t shutdownDesktop(int32 op)\n{'
assert source.count(start) == source.count(end) == 1
handler = source[source.index(start):source.index(end)]
assert 'if (!q.completed) return B_BUSY;' in source
prefix = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
using status_t = int;
constexpr status_t B_OK=0, B_BUSY=-1, B_NOT_ALLOWED=-2;
enum class Phase { Cold, Starting, Published, Online, Closing, Closed, Lost };
struct Early {
    unsigned completed=0; bool succeeds=true;
    bool complete() { ++completed; return succeeds; }
};
Early early;
Early* sEarly;
uint64_t sPublisher;
Phase sPhase;
int owner, *sOwner, sTeam;
bool sQuarantined,gKernelShutdown,sDraining,sFinished;
struct Client { unsigned id; bool delegated; } sClients[2];
struct Peer { bool held=false; bool retained() const { return held; } };
struct Port { bool ok=true; unsigned calls=0; bool withdraw() { ++calls; return ok; } };
struct Iris { bool issuer=false; unsigned serial=0; bool policyHeld=false; Peer peer; Port port; } sIris;
struct Media { bool claimed=false,uncertain=false; } sMedia;
bool sIrisRecipient, lookupHit, irisOK, ownerOK, leaveOwner;
unsigned detachCalls,irisCalls,ownerCalls,guardDepth;
struct SessionGuard { SessionGuard(){assert(!guardDepth++);} ~SessionGuard(){assert(guardDepth--==1);} };
void detachIris(){++detachCalls;}
bool lookup(unsigned){return lookupHit;}
bool releaseIris(){++irisCalls;return irisOK;}
status_t releaseOwner(){++ownerCalls;if(ownerOK && !leaveOwner)sOwner=nullptr;return ownerOK?B_OK:B_BUSY;}
void reset(){
    early={};sEarly=&early;sPublisher=19;sPhase=Phase::Published;sOwner=&owner;sTeam=-1;
    sQuarantined=gKernelShutdown=sDraining=sFinished=false;
    sClients[0]={};sClients[1]={};sIris={};sMedia={};
    sIrisRecipient=lookupHit=leaveOwner=false;irisOK=ownerOK=true;
    detachCalls=irisCalls=ownerCalls=guardDepth=0;
}
void untouched(){assert(sPhase==Phase::Published && sOwner && !sDraining && !sFinished && !sQuarantined && !ownerCalls && !early.completed);}
'''
suffix = r'''
int main(){
    unsigned cases=0;
    reset(); assert(stopDesktop(0)==B_NOT_ALLOWED);untouched();++cases;
    reset(); assert(stopDesktop(99)==B_NOT_ALLOWED);untouched();++cases;
    reset(); sEarly=nullptr;assert(stopDesktop(19)==B_NOT_ALLOWED);untouched();++cases;
    reset(); gKernelShutdown=true;assert(stopDesktop(19)==B_BUSY);untouched();++cases;
    reset(); sClients[1]={7,true};assert(stopDesktop(19)==B_BUSY);untouched();++cases;
    reset(); sIrisRecipient=true;assert(stopDesktop(19)==B_BUSY);untouched();++cases;
    reset(); sMedia.claimed=true;assert(stopDesktop(19)==B_BUSY);untouched();++cases;
    reset(); sMedia.uncertain=true;assert(stopDesktop(19)==B_BUSY);untouched();++cases;
    reset(); sIris.policyHeld=true;sIris.serial=6;lookupHit=true;assert(stopDesktop(19)==B_BUSY);untouched();assert(!sIris.port.calls);++cases;
    reset(); sIris.policyHeld=true;sIris.peer.held=true;assert(stopDesktop(19)==B_BUSY);untouched();assert(!sIris.port.calls);++cases;
    reset(); sIris.policyHeld=true;sIris.port.ok=false;assert(stopDesktop(19)==B_BUSY);untouched();assert(sIris.port.calls==1);++cases;
    reset(); irisOK=false;assert(stopDesktop(19)==B_BUSY);assert(sPhase==Phase::Lost && sQuarantined && sOwner && !ownerCalls && !early.completed);++cases;
    reset(); ownerOK=false;assert(stopDesktop(19)==B_BUSY);assert(sPhase==Phase::Lost && sQuarantined && ownerCalls==1 && !early.completed);++cases;
    reset(); leaveOwner=true;assert(stopDesktop(19)==B_BUSY);assert(sPhase==Phase::Lost && sQuarantined && ownerCalls==1 && !early.completed);++cases;
    reset(); early.succeeds=false;assert(stopDesktop(19)==B_BUSY);assert(sPhase==Phase::Lost && sQuarantined && !sOwner && ownerCalls==1 && early.completed==1);++cases;
    // Published, no bound app team, no client frame or client FINISH.
    reset(); sIris.policyHeld=true;assert(stopDesktop(19)==B_OK);assert(sPhase==Phase::Closed && !sOwner && sDraining && sFinished && sTeam==-1 && !sQuarantined && irisCalls==1 && ownerCalls==1 && early.completed==1);++cases;
    // Repeated closed result must never be treated as a fresh receipt.
    assert(stopDesktop(19)==B_OK);assert(ownerCalls==1 && early.completed==1 && irisCalls==1);++cases;
    assert(!guardDepth);
    printf("OWNER_STOP=%u/%u PASS, zero-client return is modeled; client FINISH guard unchanged; repeated closed no new completion; GPU=NOT_RUN\n",cases,cases);
}
'''
with tempfile.TemporaryDirectory() as work:
    cpp=Path(work)/'stop.cpp'
    exe=Path(work)/'stop'
    cpp.write_text(prefix+handler+suffix)
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined',
            '-fno-sanitize-recover=all','-DN150_DESKTOP_LIVE_PORTS','-DN150_DESKTOP_MEDIA_FILE',
            '-DN150_DESKTOP_IRIS','-DN150_DESKTOP_IRIS_PORT',str(cpp),'-o',str(exe)],check=True)
    sp.run([str(exe)],check=True)
