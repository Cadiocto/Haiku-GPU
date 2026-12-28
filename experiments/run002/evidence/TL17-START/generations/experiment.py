#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Build a Linux-only experiment in a disposable copy. No device or target artifacts."""
from pathlib import Path
import subprocess as sp
import shutil,tempfile,os
root=Path.cwd()
here=Path(__file__).resolve().parent
def edit(path, old, new):
    text=path.read_text()
    if text.count(old)!=1: raise RuntimeError(f'not a unique anchor in {path.name}: {old[:32]}')
    path.write_text(text.replace(old,new))
def prototype(run):
    hdr=run/'CopyJob.h'
    src=run/'CopyJob.cpp'
    edit(hdr,'bool fHeld=false;', '''bool fHeld=false;
    // Model only. Consume permission on the next preparation.
    bool fClosedClean=false, fFreshSeries=false;''')
    edit(src,'''if (fLimit && (!blt || fTicket.tag>=fLimit || (fTicket.tag && !fHeld)))
		return JobStatus::Exhausted;''', '''if (fLimit && (!blt || (!fFreshSeries && (fTicket.tag>=fLimit || (fTicket.tag && !fHeld)))))
        return JobStatus::Exhausted;
    const bool starting=fFreshSeries;
    fFreshSeries=false;''')
    edit(src, 'const auto& p = next;', '''const auto& p = next;
    if (starting && (!p.lease.cookie || p.lease.cookie<=fProof.lease.cookie)) {
        return JobStatus::Blocked;
    }''')
    edit(src, 'if (fHasBlt && verify.result==Result::Passed && fBltDestination', '''const bool terminal=fLimit==kBcsMaxTag && fTicket.tag==kBcsMaxTag && fHasBlt
        && fBltDestination && fBltDestinationBytes==kBacking && verify.result==Result::Passed;
    if (fHasBlt && verify.result==Result::Passed && fBltDestination''')
    edit(src, 'return out.result == Result::Passed', '''fClosedClean=terminal;
    return out.result == Result::Passed''')
    edit(src, '''return fLifetime.renewTags(fPlatform.cookie,fPlatform.proveDrained)
		? JobStatus::Ready : JobStatus::Exhausted;''', '''if (fLimit && (!fClosedClean || fReturnLost || fHeld || !fHaveProof || fHasBlt || fBltDestination))
        return JobStatus::Exhausted;
    // One attempt per closed series. A rejected proof ends the series.
    fClosedClean=false;
    if (!fLifetime.renewTags(fPlatform.cookie,fPlatform.proveDrained))
        return JobStatus::Exhausted;
    if (fLimit) fFreshSeries=true;
    return JobStatus::Ready;''')
with tempfile.TemporaryDirectory() as work:
    t=Path(work)
    run=t/'experiments/run002'
    tests=t/'tests'
    run.mkdir(parents=True)
    tests.mkdir()
    sp.run(['sha256sum','--quiet','-c',here/'INPUTS.sha256'],check=True)
    for row in (here/'INPUTS.sha256').read_text().splitlines():
        p=Path(row.split('  ',1)[1])
        if str(p).startswith('experiments/run002/kernel/'): continue
        (t/p).parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(root/p,t/p)
    for mode in ('baseline','prototype'):
        if mode=='prototype': prototype(run)
        sp.run([os.environ.get('CXX','g++'),'-std=c++17','-pthread','-O2','-Wall','-Wextra','-Werror',
                '-fsanitize=undefined','-fno-sanitize-recover=all','-Itests','-Itests/run002-mock',
                '-Iexperiments/run002',here/'rollover.cpp',run/'CopyJob.cpp',run/'PinnedCopyMemory.cpp',
                run/'BcsDispatch.cpp','-o',t/mode],cwd=t,check=True)
        sp.run([t/mode,mode],cwd=t,check=True)
    # Existing public-API test exercises all non-reserved 32-bit generations.
    sp.run([os.environ.get('CXX','g++'),'-std=c++17','-O2','-Wall','-Wextra','-Werror',
            '-fsanitize=undefined','-fno-sanitize-recover=all','-Iexperiments/run002',
            tests/'run002-m2/sequence.cpp','-o',t/'sequence'],cwd=t,check=True)
    sp.run([t/'sequence'],cwd=t,check=True)
