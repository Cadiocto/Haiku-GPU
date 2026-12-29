#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Use the production stdout writer, compare-desktop oracle and real host files."""
import os
from pathlib import Path
import re
import runpy
import subprocess
import tempfile

app = Path(__file__).resolve().parents[2]/'experiments/run002/app_server'
reference = runpy.run_path(str(app/'compare-desktop.py'))['run']
fixture = r'''
#include "N150SuiteStats.h"
#include "N150DesktopRun.h"
#include <stdlib.h>

int main(int argc,char** argv) {
    if (argc==2) return n150SuiteStats(argv[1]);
    if (argc>2 && !strcmp(argv[1],"reject")) {
        if (n150SuiteStats(nullptr)!=1 || n150SuiteStats("")!=1) return 2;
        for (int i=2;i<argc;++i) {
            if (n150SuiteStats(argv[i])!=1) {
                fprintf(stderr,"accepted %s\n",argv[i]);
                return 2;
            }
        }
        return 0;
    }
    if (argc!=4) return 2;
    const unsigned n=unsigned(atoi(argv[2]));
    if (n>4096 || n<1) return 2;
    const unsigned period=unsigned(atoi(argv[3]));
    const bool cpu=!strcmp(argv[1],"cpu_bitmap");
    n150_run::Sample stamps[4096];
    int64_t tick=777;
    for (unsigned i=0;i<n;++i) {
        const unsigned work=i%41==0 ? period+1:i%43==0 ? period:10+i%113;
        stamps[i].start=tick;
        stamps[i].end=tick+work;
        tick+=period+(i%13==0 ? period:0);
        if (tick<stamps[i].end) tick=stamps[i].end;
    }
    n150_run::report(n150_run::Scene(true),cpu,n,period,stamps,
        {10,20},{123466,9876563},0,n);
}
'''


def scaled(value, factor, duration):
    milli = (value*factor + duration//2)//duration
    return f'{milli//1000}.{milli%1000:03d}'


def oracle(text, route):
    _, meta = reference(text.decode('ascii'), route)
    span, count = meta['duration_us'], meta['count']
    sync, gaps = meta['sync_us'], meta['return_gap_us']
    fields = dict(route=route, count=count, period_us=meta['period_us'], duration_us=span,
                  fps=scaled(count, 10**9, span), p95_us=sync['p95'], p99_us=sync['p99'],
                  app_cpu_us=123456, server_cpu_us=9876543, app_cpu_pct=scaled(123456, 100000, span),
                  server_cpu_pct=scaled(9876543, 100000, span), deadline_misses=meta['over_period'],
                  late_gaps=meta['gaps_over_1_5_periods'], gap_p95_us=gaps['p95'], gap_p99_us=gaps['p99'],
                  moves=count, bad_rgb=0)
    for op in ('copy', 'fill', 'batch'):
        fields[op+'_n'] = count//(2 if op == 'copy' else 4)
        for pct in ('p95', 'p99'):
            fields[op+'_'+pct+'_us'] = meta['op_us'][op][pct]
    return ('N150_STATS '+' '.join(f'{key}={value}' for key, value in fields.items())+'\n').encode('ascii')


with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    unit, tool, log = root/'main.cpp', root/'stats', root/'window.log'
    unit.write_text(fixture)
    subprocess.run([os.environ.get('CXX', 'g++'), '-std=gnu++17', '-Wall', '-Wextra', '-Werror',
                    '-Wshadow', '-fno-exceptions', '-fno-rtti', '-O2', '-no-pie',
                    '-fsanitize='+os.environ.get('SANITIZE', 'undefined'), '-fno-sanitize-recover=all',
                    '-I'+str(app), str(unit), '-o', str(tool)], check=True)

    def invoke(*args):
        return subprocess.check_output([tool, *args], timeout=20)

    for name in ('cpu_bitmap', 'view'):
        for size, period in ((480, 1000), (488, 16667), (4096, 100000)):
            data = invoke(name, str(size), str(period))
            log.write_bytes(data)
            assert invoke(log) == oracle(data, name)
    data = invoke('view', '480', '16667')
    log.write_bytes(data)
    assert invoke(log) == oracle(data, 'view')
    # The last timestamp can reach INT64_MAX without changing any delta.
    stamp = re.compile(rb'((?:start|end)_us=)([0-9]+)')
    shift = (2**63-1) - int(stamp.findall(data)[-1][1])
    shifted = stamp.sub(lambda m: m[1]+str(int(m[2])+shift).encode(), data)
    log.write_bytes(shifted)
    assert invoke(log) == oracle(data, 'view')
    rows = data.splitlines(keepends=True)
    assert len(rows) == 482
    # Structural failures, integer overflow, signs, operation ordering,
    # non-monotone clocks, unexpected output and missing team CPU usage.
    bad = [b'', b'prefix\n'+data, data+b'\n', data+data, data+b'TL18_ABORT\n', data+b'\0',
           data.replace(b'\n', b'\r\n'), data.replace(b'\n', b'\0', 1),
           b''.join(rows[:3]+rows[4:]), b''.join(rows[:2]+rows[1:]),
           b''.join(rows[:1]+rows[2:3]+rows[1:2]+rows[3:]),
           invoke('view', '60', '16667'), invoke('view', '481', '16667'),
           invoke('view', '480', '999'), invoke('view', '480', '100001')]
    for token, changes in (
            (b'route=view', [b'route=server', b'route=view2', b'route=']),
            (b'w=960 h=640', [b'w=1920 h=1200', b'w=960 h=641']),
            (b'count=480', [b'count=0480', b'count=488', b'count=4104', b'count=+480']),
            (b'n=0 ', [b'n=-0 ', b'n=1 ', b'n=00 ', b'n= 0 ']),
            (b'op=copy', [b'op=fill', b'op=batch', b'op=Copy']),
            (b'op=batch', [b'op=copy', b'op=fill']),
            (b'op=fill', [b'op=batch']),
            (b'pixels=612801', [b'pixels=612800', b'pixels=-1']),
            (b'pixels=32768', [b'pixels=32767']),
            (b'pixels=56432', [b'pixels=56433']),
            (b'start_us=777 ', [b'start_us=99999 ', b'start_us=9223372036854775808 ']),
            (b'end_us=17445', [b'end_us=776', b'end_us=999999']),
            (b'app_cpu_us=123456', [b'app_cpu_us=-1', b'app_cpu_us=18446744073709551616']),
            (b'server_cpu_us=9876543', [b'server_cpu_us=-1', b'server_cpu_us=+1']),
            (b'bad_rgb=0', [b'bad_rgb=1', b'bad_rgb=00']),
            (b'moves=480', [b'moves=479', b'moves=0']),
            (b'scanout=UNMEASURED', [b'completed', b'scanout=UNMEASURED '])):
        assert token in data, token
        bad.extend(data.replace(token, change, 1) for change in changes)
    empty_span = stamp.sub(lambda m: m[1]+b'0', data)
    tiny_span = empty_span.replace(b'end_us=0\nTL18_DONE', b'end_us=1\nTL18_DONE')
    bad.extend([empty_span, tiny_span.replace(b'app_cpu_us=123456',
                                               b'app_cpu_us=9223372036854775807')])
    # Every possible truncated final record, including only a missing LF.
    bad.extend(data[:-n] for n in range(1, len(rows[-1])+1))
    for k in (0, 1, 200, 480):
        bad.extend([b''.join(rows[:k]), b''.join(rows[:k])+rows[k][:-1]])
    paths = [root/'nonexistent', root]
    for index, blob in enumerate(bad):
        path = root/f'bad-{index}'
        path.write_bytes(blob)
        paths.append(path)
    assert not invoke('reject', *paths)
    print(f'PASS suite stats routes=2 window=480,488,4096 negatives={len(paths)+2} '
          f'trailer_cuts={len(rows[-1])} stdout=ASCII')
