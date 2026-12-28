# SPDX-License-Identifier: MIT
"""Only these user programs may cross the components -> Live boundary."""
import io
import re
import tarfile
import tempfile
from pathlib import Path

JAM = 'objects/haiku/x86_64/release/add-ons/kernel/generic/n150_components/'
AREA = 'n150-area-check'
SURFACE = 'n150-surface-check'
IRIS = 'iris-client'
PROGRAMS = (AREA, SURFACE, IRIS)
COMPONENTS = ('OUTPUTS.sha256', JAM+AREA, JAM+SURFACE)
CLIENT = ('IRIS.sha256', 'inputs.txt', 'client-source.tar.gz', IRIS, 'result.txt')


def files(root, manifest, selected, va):
    entries = {}
    for line in va.regular(root/manifest).decode().splitlines():
        digest, member = line.split('  ', 1)
        va.require(re.fullmatch('[a-f0-9]{64}', digest) and member not in entries, 'manifest '+member)
        entries[member] = digest
    result = {}
    for member in selected:
        data = va.regular(root/member)
        va.require(va.sha(data) == entries.get(member), 'bad probe digest '+member)
        result[Path(member).name] = data
    return result


def verify(name, data, tmp, va):
    va.require(data[:7] == b'\x7fELF\x02\x01\x01' and data[16:20] == b'\x03\0>\0', 'probe ABI '+name)
    elf = va.closure.read_image(data, name, tmp)
    deps = {va.CPP, va.ROOT} if name == IRIS else {va.ROOT, va.CPP, va.GCC}
    va.require(not elf.search and set(elf.needed) == deps and len(elf.needed) == len(deps)
               and elf.soname == ('' if name == IRIS else '_APP_'), 'probe dependency '+name)
    imports = {s.partition('@')[0] for s in elf.imports}
    if name == IRIS:
        va.require({'dlopen', 'dlsym'} <= imports and all(x+b'\0' in data for x in
                   (b'libEGL_n150.so.1', b'--require-iris', b'eglRenkuIrisCurrentDeviceV1', b'eglRenkuIrisRcsReceiptV1')),
                   'Iris ABI')
    elif name == AREA:
        va.require({'clone_area', 'set_area_protection', 'create_area', 'fork', 'read_port_etc',
                    'write_port_etc'} <= imports and b'PASS N150 area IPC' in data, 'area IPC')
    else:
        va.require(name == SURFACE and b'PASS CPU only: synthetic RCS images' in data, 'surface test')
        # libasdrawing carries both CPU and device backends, even in this
        # CPU-only test. The test checks its live control counters separately.
        va.require({'__ioctl', 'open'} <= imports and b'/dev/misc/n150_render\0' in data,
                   'missing linked renderer')
    if name != SURFACE:
        va.require(not (imports & {'__ioctl', 'ioctl', 'open', 'openat'}) and b'/dev/' not in data,
                   'unexpected direct transport '+name)
    print('LIVE_CHECK', name, va.sha(data), 'TARGET_EXECUTED=0')


def collect(components, candidate, va):
    # A fully unpacked components artifact keeps native-iris next to native-components.
    # A selective fetch keeps it under components to own just one private directory.
    iris = components/'native-iris'
    if not iris.exists() and components.name == 'native-components':
        iris = components.parent/'native-iris'
    va.require(iris.is_dir() and not iris.is_symlink(), 'missing Iris candidate')
    jam = files(components, COMPONENTS[0], COMPONENTS[1:], va)
    client = files(iris, CLIENT[0], CLIENT[1:], va)
    va.require(client['inputs.txt'].decode().splitlines()[:5] == ['CANDIDATE='+candidate,
               'MESA=236dab66a36e8976c4774f49ebf828bec17f6df1',
               'LIBDRM=9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6',
               'SYSTEM='+va.OS_PIN, 'COMPILER='+va.IMAGE], 'client provenance')
    va.require(client['result.txt'].splitlines() == [b'NATIVE_IRIS_CLIENT=PASS',
               b'NATIVE_MESA=NOT_RUN', b'IRIS_HW=NOT_RUN'], 'client build')
    src = client['client-source.tar.gz']
    with tarfile.open(fileobj=io.BytesIO(src), mode='r:gz') as archive:
        for member in ('iris-client.cpp', 'IrisClientApi.h', 'IrisReceipts.h', 'RcsGlExchange.h'):
            name = 'client/'+member
            va.require(archive.getnames().count(name) == 1 and archive.getmember(name).isfile()
                       and archive.extractfile(name).read() == va.regular(va.BOOT.parent/'rcs'/member),
                       'client source '+member)
    jam[IRIS] = client[IRIS]
    with tempfile.TemporaryDirectory() as work:
        for name in PROGRAMS:
            verify(name, jam[name], Path(work)/'check.elf', va)
    jam['iris-client-source.tar.gz'] = src
    jam['iris-inputs.txt'] = client['inputs.txt']
    return {va.BASE+name: data for name, data in jam.items()}
