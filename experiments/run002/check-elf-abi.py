#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compare cross-built baseline/candidate dynamic ABI without running either."""
from pathlib import Path
import re
import subprocess
import sys

def readelf(path, flag):
    return subprocess.check_output(['readelf', flag, '--wide', str(path)], text=True)

def deps(path):
    return set(re.findall(r"Shared library: \[([^\]]+)\]", readelf(path, '-d')))

def syms(path, wants_undefined):
    records = (line.split() for line in readelf(path, '--dyn-syms').splitlines())
    return {
        row[7] for row in records if len(row) >= 8 and row[0].endswith(':')
        and row[4] in ('GLOBAL', 'WEAK') and (row[6] == 'UND') == wants_undefined
    }

if len(sys.argv) < 3:
    raise SystemExit('usage: check-elf-abi.py BASELINE CANDIDATE [ALLOWED_NEW_EXPORT ...]')
old, new = map(Path, sys.argv[1:3])
before, after = syms(old, False), syms(new, False)
assert deps(old) == deps(new), 'DT_NEEDED divergence'
assert before <= after, 'removed dynamic exports: ' + str(sorted(before - after))
assert after - before == set(sys.argv[3:]), 'unexpected exports'
print(f'{new.name}: PASS unchanged DT_NEEDED, preserved exports; added imports: '
      f'{sorted(syms(new, True) - syms(old, True))}')
