#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reproduce the build's native frame audit locally and check ELF exports."""
import argparse
import runpy
import subprocess
import sys
import tempfile
import zipfile
from pathlib import Path

here = Path(__file__).parent
checks = runpy.run_path(str(here/'verify-live-extra.py'))
require = checks['require']
driver = 'api_version init_hardware init_driver uninit_driver publish_devices find_device'.split()
exports = {
    'intel_extreme_n150_candidate': driver,
    'n150_run002': driver,
    'n150_offscreen_review': ['modules'],
    'n150_platform_46d4_contract': ['modules'],
    'n150_display_owner': ['modules'],
    'intel_extreme.accelerant': ['get_accelerant_hook'],
    'intel_extreme_n150.accelerant': ['get_accelerant_hook'],
    'n150-report': ['main'],
    'n150-candidate-report': ['main'],
}
required = {'n150-report': 'libbe.so', 'n150-candidate-report': 'libroot.so'}
args = argparse.ArgumentParser(description=__doc__)
args.add_argument('evidence', type=Path)
opts = args.parse_args()
with tempfile.TemporaryDirectory() as work, zipfile.ZipFile(opts.evidence) as z:
    for name, symbols in exports.items():
        path = Path(work)/name
        path.write_bytes(z.read('native/'+name))
        output = subprocess.check_output(['readelf', '-Ws', path], text=True)
        defined = set()
        for row in output.splitlines():
            fields = row.split()
            if len(fields) >= 8 and fields[4] in ('GLOBAL', 'WEAK') and fields[6] != 'UND':
                defined.add(fields[7])
        require(set(symbols) <= defined, 'missing definitions '+name+' '+str(set(symbols)-defined))
        if name in required:
            dyn = subprocess.check_output(['readelf', '-d', path], text=True)
            require(any('(NEEDED)' in row and '['+required[name]+']' in row for row in dyn.splitlines()),
                    'DT_NEEDED '+name)
        print('ELF_DEFINITIONS_OK', name, *symbols)
    log = subprocess.check_output([sys.executable, '-B', here/'run002_native_stack.py', work])
    print(log.decode(), end='')
    require(log == z.read('native/BCS0-NATIVE-STACK.txt'), 'local vs GitHub stack audit')
    print('ELF_AND_STACK_REPLAY=PASS')
