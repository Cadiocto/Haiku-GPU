#!/usr/bin/env python3
"""Read only. Extract b76af168 transition predicates and replay Iris #40 orders.
Usage: python3 check-iris-transitions.py REPO/experiments/run002 IRIS40
Status 0 confirms the known refusal on this revision only. No driver execution.
"""
import subprocess as sp
import sys
import tempfile
from pathlib import Path
src, trace=map(Path,sys.argv[1:])
def excerpt(path,a,b):
    s=(src/path).read_text()
    i=s.index(a)
    return s[i:s.index(b,i)]
slot=excerpt('rcs/RcsContext.h','inline bool irisControlSlot(','// Routing never')
transitions=excerpt('kernel/NativeRcsIrisBacking.h','bool writerTransition(','// The owner must retain')
profile=excerpt('kernel/NativeRcsIrisSession.h','if (fSerial==UINT64_MAX','const auto at=time();')
code=r'''
#include <cstdint>
#include <cstdio>
#include <cinttypes>
namespace rcs_file {
struct Job {uint32_t context,slot,sequence,vm=1,generation=1,previousCookie=0;};
struct Ticket {uint32_t sequence=0, generation=1, cookie=1;};
}
'''+slot+r'''
// Optimistic stand-ins: prior completion, correct VM, known fence, stable resources.
// Isolate the profile guard. Do not model memory, execute commands or insert signals.
struct Fixture {
  struct Retired {
    uint32_t sequence=0,reader=0,context=0,vm=1,generation=1,cookie=1,root=1,
      fineSequence=1,fineBo=1,scratchBo=1,auxBo=1,programBo=0,targetBo=0,
      readerBo=1,readerFence=1,sharedScene=1,sharedBo=1;
    struct {uint32_t aux=1,buffer=0;} state;
  } fRetired;
  struct {struct {struct {uint32_t start=1;} device;} tables;} fPool;
  bool fCheckFine=false, fContradiction=false, fHaveSetup=false;
  struct {uint32_t cookie=0;} fPendingStep;
  bool releasable()const{return true;}
  struct {bool lastCompleted(const rcs_file::Ticket&)const{return true;}} fVm;
  '''+transitions+r'''
};
enum class Event {Refused};
bool report(Event,const char*){return false;}
bool admits(const rcs_file::Job& j,const rcs_file::Ticket& fDone,uint32_t fContext,Fixture* fPool){
  uint64_t fSerial=1;
  uint32_t fVm=1;
  '''+profile+r'''
  return true;
}
int main(){
  Fixture pool;
  unsigned first=0,previous=0,n=0,ctx=0,slot=0,first_refusal=0;
  while (scanf("%u %u",&ctx,&slot)==2) {
    if(!first) first=ctx;
    auto& r=pool.fRetired;
    r.reader=first; r.context=previous; r.sequence=n;
    rcs_file::Ticket prior{n};
    ++n;
    rcs_file::Job job{ctx,slot,n};
    if(n>=5) job.previousCookie=prior.cookie;
    if(!admits(job,prior,previous,&pool) && !first_refusal) first_refusal=n;
    previous=ctx;
  }
  printf("requests=%u first_profile_refusal=%u\n",n,first_refusal);
  return n==35 && first_refusal==6 ? 0:1;
}
'''
with tempfile.TemporaryDirectory() as work:
    cpp=Path(work)/'fixture.cpp'
    exe=Path(work)/'fixture'
    cpp.write_text(code)
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2',cpp,'-o',exe],check=True)
    for mode in ('uncompressed','cold-renew'):
        for scene in ('draw','texture'):
            for start in [1,17]:
                tag=f'server16-{mode}-{scene}-{start}'
                rows=[l.split() for l in (trace/(tag+'.txt')).read_text().splitlines() if l.startswith('XREQ ')]
                data=''.join(f'{r[1]} {int(r[4],0)&63}\n' for r in rows)
                res=sp.run([exe],input=data,stdout=sp.PIPE,text=True)
                print(tag, res.stdout.strip(),'seq5_reader_bytes='+rows[4][3])
                res.check_returncode()
print('KNOWN_LIMIT_REPRODUCED=YES SCOPE=PROFILE_GUARD_ONLY COMMAND_VALIDATION=NOT_RUN GPU=NOT_RUN')
