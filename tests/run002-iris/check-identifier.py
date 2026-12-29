#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check the private WA range against Mesa's pinned C writer."""
from pathlib import Path
import subprocess as sp
import sys
import tempfile

source = Path(sys.argv[1]).resolve()
root = Path(__file__).resolve().parents[2]
files = ['intel_debug_identifier.c', 'intel_debug_identifier.h']
for name, blob in zip(files, ['2757508f752365e366479dd377a1b047e224ec36',
                              '7371cb489fe2dd30db62b4a4eab4bc8f440f0c2a']):
    if sp.check_output(['git', 'hash-object', source/name], text=True).strip() != blob:
        raise ValueError(f'not the pinned Mesa input: {name}')
body = (source/files[0]).read_text()
body = body[body.index('static uint64_t debug_identifier'):body.index('void *\nintel_debug_get_identifier_block')]
prefix = """
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "intel_debug_identifier.h"
#define PACKAGE_VERSION "25.3.6"
#define UNREACHABLE(s) abort()
#define align(x,b) (((x)+(b)-1)&~((b)-1))
"""
probe = """
#include "RcsContext.cpp"
#include "intel_debug_identifier.h"
#include <cassert>
int main() {
    using namespace n150_copy;
    alignas(4096) unsigned char page[4096]{};
    const auto used=intel_debug_write_identifiers(page,4096,"Iris");
    const auto expect=(used+31u)&~31u;
    rcs_file::Binding b{13,4096,0x7effdff000,true,page};
    assert(scratchOffset(b)==expect);
    b.writable=false;
    assert(!scratchOffset(b));
    b.writable=true;
    for (unsigned byte=0;byte<32;++byte) {
        page[byte]^=1;
        assert(!scratchOffset(b));
        page[byte]^=1;
    }
    unsigned len; __builtin_memcpy(&len,page+36,4);
    for (unsigned n=0;n<4097;++n) {
        if (n==len) continue;
        __builtin_memcpy(page+36,&n,4);
        assert(!scratchOffset(b));
    }
}
"""
with tempfile.TemporaryDirectory() as work:
    run = root/'experiments/run002'
    options = ['-no-pie', '-O2', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
               '-I'+str(source)]
    sp.run(['g++', '-DN150_DESKTOP_IRIS', '-std=c++17', '-Wall', '-Wextra', '-Werror',
            *options, *['-I'+str(path) for path in [run,run/'kernel',run/'rcs',
                          root/'tests/run002-buffer-lab',root/'tests/run002-mock']],
            '-x','c++','-','-c','-o','probe.o'],cwd=work,input=probe,text=True,check=True)
    for suffix in ('','git-236dab66a3','X'*48,'X'*157):
        sp.run(['cc',*options,'-DMESA_GIT_SHA1="'+suffix+'"','-x','c','-','-c','-o','writer.o'],
               cwd=work,input=prefix+body,text=True,check=True)
        sp.run(['g++',*options,'probe.o','writer.o','-o','probe'],cwd=work,check=True)
        sp.run(['./probe'],cwd=work,check=True)
print('PASS Mesa WA writer, 4 build tags, 16384 length defects, 128 magic edits, readonly denied')
