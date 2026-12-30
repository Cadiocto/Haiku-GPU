# SPDX-License-Identifier: MIT
"""Fixed kernel-only VA layouts and ANV entropy defaults for the desktop."""
from hashlib import sha1
from pathlib import Path
import os
import subprocess

BASE = Path(__file__).resolve().parents[1]
VA = 'intel/libva/217da1c28336d6a7e9c0c4cb8f1c303968a675f1/va/'
MESA = 'airos-works/mesa/236dab66a36e8976c4774f49ebf828bec17f6df1/src/intel/vulkan/'
PINS = {
    'va_dec_av1.h': (VA, 'c19553857cae7ec22cd5049a1ff4c8f847096f86'),
    'va_dec_vp9.h': (VA, '17ab2a71a6142f29d4d7d20dd9cd74daa9aa603f'),
    'av1_tables.h': (MESA, '67f8852dd19e9c46699296c18903f97b6e2bd1d4'),
    'vp9_tables.h': (MESA, '8fe952e92501f0b40fe1a715bb7c737c04484cb4'),
}
# Only constants and types consumed by the two unmodified VA declarations.
# No libva entry points, application headers or host libraries in the kernel.
WIRE = '''#pragma once
#include <stdint.h>
#define VA_PADDING_LOW 4
#define VA_PADDING_MEDIUM 8
#define VA_INVALID_ID 0xffffffffu
#define VA_SLICE_DATA_FLAG_ALL 0
typedef uint32_t VASurfaceID;
enum { VAPictureParameterBufferType=0, VASliceParameterBufferType=4, VASliceDataBufferType=5 };
#define va_deprecated __attribute__((deprecated))
#include "va_dec_av1.h"
#undef va_deprecated
#include "va_dec_vp9.h"
static_assert(sizeof(VADecPictureParameterBufferAV1)==1160 && sizeof(VASliceParameterBufferAV1)==40);
static_assert(sizeof(VADecPictureParameterBufferVP9)==92 && sizeof(VASliceParameterBufferVP9)==316);
'''


def pinned(name):
    prefix, expected = PINS[name]
    folder = os.environ.get('N150_TILE_VA' if prefix == VA else 'N150_MESA_TABLES')
    if folder:
        source = Path(folder)
        if prefix == VA:
            source /= 'va'
        data = (source / name).read_bytes()
    else:
        if os.environ.get('N150_NATIVE_MESA') != '1':
            raise ValueError('supply N150_TILE_VA and N150_MESA_TABLES for offline staging')
        data = subprocess.check_output(['curl', '--fail', '--silent', '--show-error',
                                        '--max-time', '45', '--retry', '3',
                                        'https://raw.githubusercontent.com/' + prefix + name])
    if sha1(b'blob %d\0' % len(data) + data).hexdigest() != expected:
        raise ValueError('tile dependency drift: ' + name)
    # Jam copies go to a disposable tree subject to git diff --check.
    return ''.join(line.rstrip() + '\n' for line in data.decode().splitlines()).rstrip() + '\n'


def headers():
    result = {'media/TileWire.h': WIRE}
    for name in PINS:
        result['media/' + name] = pinned(name)
    for name in ('Gen12Filters', 'Gen12TileBatch', 'Gen12Entropy', 'Gen12AvpTable',
                 'Gen12MesaTables', 'Gen12TilePicture', 'Gen12TileProgram', 'Gen12TileJob',
                 'Gen12TileResources', 'Gen12Av1Wa', 'NativeTileDesktop', 'NativeTileQueue', 'NativeTileFile',
                 'NativeTileSession', 'NativeVp9Probe', 'libva/Run002VldTiles'):
        path = 'media/' + name + '.h'
        body = (BASE / path).read_text()
        wire = '../TileWire.h' if name.startswith('libva/') else 'TileWire.h'
        body = body.replace('<va/va.h>', '"' + wire + '"')
        body = body.replace('"../kernel/NativeVcsPark.h"', '"../NativeVcsPark.h"')
        body = body.replace('"RenderAvcBatch.h"', '"../RenderAvcBatch.h"')
        body = body.replace('"RenderMediaVld.h"', '"../../RenderMediaVld.h"')
        for table in ('av1_tables.h', 'vp9_tables.h'):
            body = body.replace('<' + table + '>', '"' + table + '"')
        result[path] = body
    defaults = (BASE / 'media/NativeTileDefaults.cpp').read_text()
    result['NativeTileDefaults.cpp'] = defaults.replace('#include "Gen12', '#include "media/Gen12')
    return result
