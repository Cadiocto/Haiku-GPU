# SPDX-License-Identifier: MIT
"""Export only the complete fixed compute program from the no-op runs."""
from hashlib import sha256
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[4]
MESA = '236dab66a36e8976c4774f49ebf828bec17f6df1'
DRM = '9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6'
# Full instruction object, including padding. Same pin in CPU runs 12 and 17.
PIN = 'd2c1208dfc44aa2fa03b622e23b222755f9cef5447b384938b9bacb854ef6a96'
NAME = 'iris-control.bin'


def require(ok, why):
    if not ok:
        raise ValueError(why)


def metadata(out):
    pins = (out/'inputs.txt').read_text().splitlines()
    require(pins[:2] == ['libdrm='+DRM, 'mesa='+MESA], 'different Mesa or libdrm')
    client = (ROOT/'experiments/run002/rcs/iris-client.cpp').read_bytes()
    require((out/'client-source.txt').read_text().splitlines()[0] ==
            'CLIENT_SHA256='+sha256(client).hexdigest(), 'different Iris client')
    layout = (ROOT/'tests/run002-iris/cold-layout.txt').read_bytes()
    require(layout.splitlines().count(('PROGRAM_OBJECT 0xfffef000 0 65536 '+PIN).encode()) == 1,
            'unexpected control pin')
    for prefix in ('compute-layout', 'repeat-layout', 'client-layout-1', 'client-layout-17'):
        require((out/(prefix+'.txt')).read_bytes() == layout, 'layout differs in '+prefix)
    for prefix, marker in [('compute-iris', 'XCASE desktop=1 pbuffer=0 seed=0'),
                           ('repeat-iris', 'XCASE desktop=1 pbuffer=0 seed=65536'),
                           ('client-repeat-1', 'CLIENT_SOURCE workload=repeat first=1 fence=issued wait=0 gpu=NOT_RUN')]:
        lines = (out/(prefix+'.txt')).read_text().splitlines()
        require(lines.count(marker) == 1 and lines.count('XBO 5 13 65536 0xfffef000 0xd8 0 0 0 0') == 1
                and sum(line.startswith('XGL ') and 'ADL-N' in line and 'Mesa 25.3.6 ' in line
                        and line.endswith('| iris') for line in lines) == 1, 'unexpected trace in '+prefix)


def compare_native(data):
    header = (ROOT/'experiments/run002/kernel/NativeIrisControl.h').read_text()
    prefix = header.split('static constexpr uint8_t bytes[]={', 1)[1].split('};', 1)[0]
    require(re.fullmatch(r'(?:\s*0x[0-9a-f]{2},)+\s*', prefix), 'invalid native control table')
    code = bytes(int(x, 16) for x in prefix.strip().rstrip(',').split(','))
    require(len(code) == 496 and code.ljust(65536, b'\0') == data, 'native program or padding differs')


def checked(path):
    require(path.is_file() and not path.is_symlink() and path.stat().st_size == 65536,
            'expected a regular 65536-byte program')
    data = path.read_bytes()
    require(len(data) == 65536 and sha256(data).hexdigest() == PIN, 'wrong program or padding')
    compare_native(data)
    return data


def export(out):
    # Two distinct glCompileShader processes with shader cache disabled.
    # seed0/5 is from probe.c, repeat/15 is batch 1, object 5 from iris-client.cpp.
    probe, client = Path('seed0/5'), Path('repeat/15')
    require(not probe.samefile(client), 'aliased program snapshots')
    data = checked(probe)
    require(data == checked(client) == checked(Path('reference')), 'compiler mismatch')
    with (out/NAME).open('xb') as f:
        f.write(data)
    require(checked(out/NAME) == data, 'program export mismatch')


def main():
    if len(sys.argv) != 3:
        sys.exit('usage: control-reference.py OUT --metadata|--export|EXPECTED_COMMIT')
    out, action = Path(sys.argv[1]), sys.argv[2]
    metadata(out)
    if action == '--metadata':
        print('IRIS_METADATA=PASS GPU=NOT_RUN')
        return
    if action == '--export':
        export(out)
        with (out/'iris-control.sha256.txt').open('x') as f:
            print(PIN+'  '+NAME, file=f)
    else:
        require(re.fullmatch('[a-f0-9]{40}', action) and
                (out/'source.txt').read_text().splitlines()[0] == 'SHA='+action, 'wrong source commit')
        require((out/'iris-control.sha256.txt').read_text().splitlines() == [PIN+'  '+NAME],
                'missing control digest')
        checked(out/NAME)
    print(f'IRIS_CONTROL=PASS BYTES=65536 SHA256={PIN} GPU=NOT_RUN')


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, IndexError) as error:
        sys.exit('IRIS_CONTROL=FAIL '+str(error))
