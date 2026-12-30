#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the 142 platform predicates with a mock display. No device I/O."""
from pathlib import Path
import argparse
import re
import subprocess as sp
import tempfile

cli = argparse.ArgumentParser(description=__doc__)
cli.add_argument("--root", type=Path, default=Path(__file__).resolve().parent/"source")
root = cli.parse_args().root
src = (root/"experiments/run002/kernel/Platform46d4.cpp").read_text()
parts = []
for name in ("raw","admissible","enter","leave"):
    matches = re.findall(r"^bool "+name+r"\([^\n]*\)\n\{.*?^\}", src, re.M | re.S)
    if len(matches) != 1:
        raise RuntimeError("expected one platform definition of "+name)
    parts += matches
stub = """
#include <cstdio>
#include <cstdint>
enum { N150_SCREEN_AUDIT, N150_SCREEN_RECOVERY_ONLY, N150_GATE_LOST,
       N150_SCREEN_CHECK, N150_SCREEN_ENTER, N150_SCREEN_LEAVE, OK };
unsigned sRecovery=0, sWork=0, gates=0, attempts=0;
bool sGated=true, sConfirmed=true, sGranted=true, sPoison=false, gKernelShutdown=false;
uint64_t sEpoch=17;
struct {bool formatKnown=true;} sStatus;
struct {int firstFailure=0;} sStatusV2;
struct Screen {
 int screen(uint64_t,int op,bool) { if (op==N150_SCREEN_ENTER) ++attempts; return OK; }
 bool check_display(uint64_t) {return true;}
 bool exclusive(uint64_t) {return true;}
} display;
Screen *sDisplay=&display;
bool gateResult(int event) { if(event==N150_GATE_LOST) ++gates; return event==OK; }
int sLock=0;
struct MutexLocker { explicit MutexLocker(int) {} };
"""
exercise = """
int main() {
 if (enter(nullptr,16,true)) return 1;
 if (!enter(nullptr,17,true) || sRecovery!=1 || !leave(nullptr,17,true)) return 2;
 if (sRecovery || gates || attempts!=1) return 3;
 puts("HOST active display: recovery enter+leave succeeded, stale epoch refused");
 gKernelShutdown=true;
 if (enter(nullptr,17,true) || attempts!=1 || sRecovery || gates!=1) return 4;
 puts("HOST gKernelShutdown set before recovery: enter refused before screen enter");
 gKernelShutdown=false;
 if (!enter(nullptr,17,true)) return 5;
 gKernelShutdown=true;
 if (leave(nullptr,17,true)) return 6;
 puts("HOST gKernelShutdown set between enter and leave: leave refused");
 puts("PREDICATE_ONLY=1 DEVICE_TEARDOWN=NOT_RUN GPU=NOT_RUN");
}
"""
with tempfile.TemporaryDirectory() as td:
    out=Path(td)/"predicates"
    sp.run(["g++","-x","c++","-std=c++17","-Wall","-Wextra","-Werror",
            "-fsanitize=undefined","-fno-sanitize-recover=all","-","-o",out],
           check=True,text=True,input="\n".join([stub]+parts+[exercise]))
    sp.run([out],check=True)
