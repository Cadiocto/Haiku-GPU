#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Run the TL150 session harness on a trusted tree with iris-history.patch."""
from pathlib import Path
import tempfile
import subprocess as sp
import sys
repo, traces=map(lambda p:Path(p).resolve(),sys.argv[1:])
src=(repo/'experiments/run002/evidence/TL18-LEAD150/check-session.py').read_text()
needle='        auto event=api->submit(api->cookie,job,t);'
assert src.count(needle)==1
src=src.replace(needle,r'''
        if (seq==6) {
            assert(count==12 && writerFine==1 && b[11].writable);
            RcsIrisLane signal{b[11].gpuVa,b[11].handle,uint32_t(writerFine)};
            unsigned reader=2;
            auto same=[&] { return owner.matchesSecondWriter(job,done,reader,signal); };
            assert(same());
            unsigned refused=0;
            auto bad=[&](auto& field) {
                auto old=field;
                field++;
                assert(!same());
                field=old;
                assert(same());
                ++refused;
            };
            bad(job.generation);bad(job.sequence);bad(job.context);bad(job.vm);
            bad(job.slot);bad(job.previousCookie);bad(done.generation);bad(done.sequence);
            bad(done.cookie);bad(reader);bad(signal.fence);bad(signal.bo);bad(signal.value);
            assert(refused==13 && win::sets==sets && !ctl::paused && !win::held);
            printf("writer_history=match wrong_metadata_refused=%u ",refused);
        }
'''+needle)
with tempfile.TemporaryDirectory() as work:
    app=Path(work)/'history.py'
    app.write_text(src)
    out=sp.check_output([sys.executable,'-B',app,repo,traces],text=True)
    print(out,end='')
    if out.count('writer_history=match wrong_metadata_refused=13 retired=5 first_refused=6 rejection=before_lease release=1')!=4:
        raise SystemExit('unexpected session outcome')
    print('HISTORY=4/4 CHANGES_REFUSED=52/52 WRITER6=NOT_SUBMITTED GPU=NOT_RUN')
