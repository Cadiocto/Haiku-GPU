#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reproduce the fixed 46D4 AVP preparation bytes against Intel 24.4.4."""
from pathlib import Path
import re
import subprocess
import sys

rev = 'd3c30f6dddb43bd7b1b0a4d38a0d0ba47dda5726'
base = 'media_softlet/agnostic/'
codec = '/codec/hal/dec/av1/'
header = (Path(__file__).resolve().parents[2] /
          'experiments/run002/media/Gen12Av1Wa.h').read_text()


def source(path, expected):
    target = f'{rev}:media_driver/{path}'
    git = ['git', '-C', sys.argv[1]]
    assert subprocess.check_output(git + ['rev-parse', target], text=True).strip() == expected
    return subprocess.check_output(git + ['show', target], text=True)


def array(src, name):
    parts = src.split(name + '[]')
    assert len(parts) == 2
    body = parts[1].split('};', 1)[0].split('{', 1)[1]
    return [int(word.strip(), 0) for word in body.split(',')]


wa = source('linux/gen12/ddi/media_sku_wa_g12.cpp',
            '1f6abf643d517a8cd8291e9e7d6de6fdeda0e995')
basic = source(base + 'gen12' + codec + 'features/decode_av1_basic_feature_g12.cpp',
               'dcef9729989cc04ef83590dcc103ad5490539961')
packet = source(base + 'gen12' + codec + 'packet/decode_av1_packet_g12.cpp',
                '995145a6782b3f9a55d04b0554bc6a7e1aec31ce')
pic = source(base + 'gen12_base' + codec + 'packet/decode_av1_picture_packet_g12_base.cpp',
             'dada32275c8901ef84b4b866f586a98d1ffe3311')
assert 'Wa_1508208842, 1' in wa.split('InitTglMediaWa(', 1)[1].split('\n}', 1)[0]
assert 'InitTglMediaWa(' in wa.split('InitAdlnMediaWa(', 1)[1].split('\n}', 1)[0]
assert 'MEDIA_IS_WA(waTable, Wa_1508208842)' in basic and '!m_osInterface->bSimIsActive' in basic
assert re.search(r'AllocateSurface\(\s*16,\s*16,\s*"Dummy Decode Output Frame Buffer",\s*Format_NV12', basic)
assert 'm_isFirstTileInPartialFrm' in packet.split('m_usingDummyWl', 1)[1].split('InitDummyWL(', 1)[0]
emit = packet.split('::InitDummyWL(', 1)[1]
order = [emit.index(token) for token in ('section1, sizeof', 'UpdatePipeBufAddrForDummyWL',
                                         'UpdateIndObjAddrForDummyWL', 'section2, sizeof')]
assert order == sorted(order)
pins = pic.split('::SetAvpPipeBufAddrParamsForDummyWL(', 1)[1].split('return MOS_STATUS_SUCCESS;', 1)[0]
for item in ('m_destSurfaceForDummyWL', 'm_curMvBufferForDummyWL', 'm_defaultCdfBuffers[3]',
             'm_bwdAdaptCdfBufForDummyWL', 'm_decodedFrameStatusErrorBuffer',
             'm_decodedBlockDataStreamoutBuffer'):
    assert item in pins
for key, src, count in (('section1', packet, 16), ('section2', packet, 99), ('bsBuffer', pic, 35)):
    words = array(src, key)
    assert len(words) == count and words == array(header, key)
assert packet.split('*/', 1)[0] + '*/' in header
print(f'PASS Intel {rev} 46D4 Wa_1508208842 16+99 fixed words, CDF3, 140 B bitstream, VCS=NOT_RUN')
