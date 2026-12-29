#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile Mesa's actual Gen120 AUX selector with CPU-only recording hooks."""
from pathlib import Path
import runpy
import subprocess as sp
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
stage = runpy.run_path(str(root/'experiments/run002/rcs/stage-iris.py'))
source = stage['aux_engine'](Path(sys.argv[1]))
pos = source.index('static void\ninvalidate_aux_map_state_per_engine(')
body = source[pos:source.index('\n}', pos)+2]

hooks = """
#include <stdint.h>
#include <assert.h>
#include <stdlib.h>
#include <stdbool.h>
enum iris_batch_name { IRIS_BATCH_RENDER, IRIS_BATCH_COMPUTE, IRIS_BATCH_BLITTER };
struct device { unsigned pci_device_id; };
struct screen { struct device *devinfo; bool bufmgr; };
struct iris_batch { enum iris_batch_name name; struct screen *screen; };
#define GFX_VERx10 120
#define GENX(x) x
#define GFX_CCS_AUX_INV_num 0x4208
#define COMPCS0_CCS_AUX_INV_num 0x42c8
#define PIPE_CONTROL_DATA_CACHE_FLUSH 1
#define PIPE_CONTROL_L3_FABRIC_FLUSH 2
#define PIPE_CONTROL_CS_STALL 4
#define PIPE_CONTROL_RENDER_TARGET_FLUSH 8
#define PIPE_CONTROL_DEPTH_CACHE_FLUSH 16
#define PIPE_CONTROL_CCS_CACHE_FLUSH 32
#define COMPARE_SAD_EQUAL_SDD 4
#define PollingMode 1
#define UNREACHABLE(s) abort()
#define ro_bo(bo,reg) (reg)
#define iris_bufmgr_compute_engine_supported(mgr) (mgr)
struct poll { unsigned CompareOperation,WaitMode,RegisterPollMode,SemaphoreDataDword,SemaphoreAddress; };
static struct poll wait;
static unsigned count, address, flush;
static void record_sync(unsigned bits) {assert(++count==1); flush=bits;}
static void record_lri(unsigned reg,unsigned data) {assert(++count==2 && data==1); address=reg;}
#define iris_emit_end_of_pipe_sync(batch,reason,bits) record_sync(bits)
#define iris_load_register_imm32(batch,reg,data) record_lri(reg,data)
#define iris_emit_cmd(batch,cmd,sem) for(struct poll sem={0};count==2;wait=sem,++count)
"""
test = """
int main(void)
{
    for(unsigned other=0;other<2;++other) for(unsigned ccs=0;ccs<2;++ccs)
    for(unsigned logical=0;logical<3;++logical) {
        struct device d={other?0x46d1:0x46d4};
        struct screen screen={&d,ccs};
        struct iris_batch b={logical,&screen};
        count=flush=address=0;
        wait=(struct poll){0};
        invalidate_aux_map_state_per_engine(&b);
        assert(b.name==logical);
        if(logical==IRIS_BATCH_BLITTER) {
            assert(!count && !flush && !address);
            continue;
        }
        const bool rcs=logical==IRIS_BATCH_RENDER || (EXPECT_N150 && !ccs && !other);
        assert(count==3 && flush==(rcs?31:7) && address==(rcs?0x4208:0x42c8));
        assert(wait.CompareOperation==4 && wait.WaitMode && wait.RegisterPollMode);
        assert(!wait.SemaphoreDataDword && wait.SemaphoreAddress==address);
    }
}
"""
with tempfile.TemporaryDirectory() as work:
    for mode in (0, 1):
        flags = ['-D__HAIKU__'] if mode else ['-U__HAIKU__']
        sp.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2', '-x', 'c',
                '-DEXPECT_N150='+str(mode), *flags, '-', '-o', 'aux'], cwd=work,
               input=hooks+body+test, text=True, check=True)
        sp.run(['./aux'], cwd=work, check=True)
print('PASS Mesa 236dab66 Gen120 AUX selector, 24 CPU cases, flush/LRI/poll, GPU=NOT_RUN')

# Separate packet observer. This fixture has no dependency on byte offsets.
check = runpy.run_path(str(root/'experiments/run002/research/tl18-iris/layout.py'))['rcs_aux']
base = (0x11000003, 0x4200, 0xffe00000, 0x4204, 0x7e)
write = (0x11000001, 0x4208, 1)
wait = (0xe01c002, 0, 0x4208, 0)
example = [base, write, wait]
check(example)


def reject(packets):
    try:
        check(packets)
    except ValueError:
        return
    raise AssertionError(packets)


for i, word in [(0, 1), (0, 3), (1, 0), (1, 1), (1, 2), (2, 0), (2, 1), (2, 2), (2, 3)]:
    for bit in range(32):
        packets = example[:]
        q = list(packets[i])
        q[word] ^= 1 << bit
        packets[i] = tuple(q)
        reject(packets)
for bad in ([base, (0x11000001, 0x42c8, 1), (0xe01c002, 0, 0x42c8, 0)],
            [base, write, (0,), wait], [write, wait, base], [base, write, wait, write, wait],
            [base, wait], [base, write], [write, wait], []):
    reject(bad)
print('PASS AUX observer, 288 bit edits, 8 missing/order/engine fixtures refused')
