#!/usr/bin/env python3
"""Exercise the real cross-file generator with an isolated GCC header search."""
import ast
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

script = Path(__file__).resolve().parents[2] / 'experiments/run002/rcs/ci-iris-cross.sh'
generator = script.read_text().split("<<'PY' >haiku.ini\n", 1)[1].split('\nPY\n', 1)[0]
with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    headers = root / 'headers/posix'
    headers.mkdir(parents=True)
    wrapper = root / 'cpp'
    wrapper.mkdir()
    (wrapper / 'cstdlib').write_text('#include_next <stdlib.h>\n')
    libc = headers / 'stdlib.h'
    libc.write_text('#define FROM_TARGET 1\n')
    config = subprocess.check_output(
        [sys.executable, '-', '/unused/', work, work, work], text=True, input=generator)
    cpp, = [ast.literal_eval(line.split('=', 1)[1]) for line in config.splitlines()
            if line.startswith('cpp =')]
    client = script.with_name('build-iris-client.sh').read_text()
    options = shlex.split(client.split('"$cxx" -std=c++17', 1)[1].split('-B"$dev/lib/"', 1)[0]
                          .replace('\\\n', ' ').replace('$dev', work))
    assert options[options.index('-isystem')+1] == '/client/include'
    # Model GCC's built-in C++ directory after user -isystem directories.
    # No host include directory is visible even if a fixture file disappears.
    def probe(options, valid):
        run = subprocess.run(['g++', *options, '-nostdinc', '-isystem', str(wrapper),
            '-std=c++17', '-DB_USE_POSITIVE_POSIX_ERRORS', '-x', 'c++', '-fsyntax-only', '-'],
            input='#include <cstdlib>\n#ifndef FROM_TARGET\n#error bad libc\n#endif\n',
            text=True, capture_output=True)
        if (run.returncode == 0) != valid or (not valid and 'stdlib.h' not in run.stderr):
            sys.exit('Unexpected header lookup result: ' + run.stderr)
    probe(['-isystem' if arg == '-idirafter' else arg for arg in cpp[1:]], False)
    probe(cpp[1:], True)
    probe(options, True)
    libc.unlink()
    probe(cpp[1:], False)
    probe(options, False)
    print('PASS #126 old search fails, Mesa and client find the target after C++ wrappers, absent libc refused')
