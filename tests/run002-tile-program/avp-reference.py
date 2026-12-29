#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile pinned Intel/Mesa code in the disposable test directory only."""
from pathlib import Path
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

# Intel media-driver 24.4.4 d3c30f6dddb43bd7b1b0a4d38a0d0ba47dda5726.
intel = {
    'defaults': ('c2194e9328e526e316bce3c9dcc600ea82426b97',
        'media_common/agnostic/common/codec/shared/codec_def_common_av1.h'),
    'g12basic': ('dcef9729989cc04ef83590dcc103ad5490539961',
        'media_driver/media_softlet/agnostic/gen12/codec/hal/dec/av1/features/decode_av1_basic_feature_g12.cpp'),
    'g12bh': ('b2a742dd9fec0023d69b0c20b9db9e280000bc42',
        'media_driver/media_softlet/agnostic/gen12/codec/hal/dec/av1/features/decode_av1_basic_feature_g12.h'),
    'g12av': ('dada32275c8901ef84b4b866f586a98d1ffe3311',
        'media_driver/media_softlet/agnostic/gen12_base/codec/hal/dec/av1/packet/decode_av1_picture_packet_g12_base.cpp'),
    'g12': ('6a2e95d8258e9253c6fff8b5fb2807258d5b6492',
        'media_driver/media_softlet/agnostic/gen12_base/codec/hal/dec/av1/packet/decode_av1_packet_g12_base.cpp'),
    'g12cmd': ('9209f5ec484e5732d5b3506424fd91d00f0093bd',
        'media_driver/agnostic/gen12/hw/vdbox/mhw_vdbox_avp_g12_X.cpp'),
    'g12mm': ('8bd6879f8a1d8b540f66585524f63095b59b6b9c',
        'media_driver/agnostic/gen12/hw/mhw_mmio_g12.h'),
    'general': ('f6e439942640df926718a1201cb4f2be4f2ab8a4',
        'media_softlet/agnostic/common/codec/hal/dec/av1/packet/decode_av1_packet.cpp'),
    'para': ('6051f157fb09b7e90cab7e26c2f4ebcd96e4cb87',
        'media_softlet/agnostic/common/hw/vdbox/mhw_vdbox_avp_impl.h'),
}
mesa = {
    'table': ('67f8852dd19e9c46699296c18903f97b6e2bd1d4', 'vulkan/av1_tables.h'),
    'anv': ('704bf44c91b79bd4f60482195fca2756ce30994d', 'vulkan/anv_video.c'),
    'video': ('80c011e3695d032696b7512a64516a158c1d6a73', 'vulkan/genX_cmd_video.c'),
    'isl': ('afcc25f65302096a8f2a5d2b54fa44c6991a1076', 'isl/isl.c'),
    'g12': ('ec9746ea970eebec861d638fe197357c33e1237c', 'genxml/gen120.xml'),
    'g11': ('3d7d0ae47d22b781d1a1807159783d9e6a34ccb7', 'genxml/gen110.xml'),
}


def pinned(root, manifest):
    out = {}
    for key, (sha, location) in manifest.items():
        path = root / location
        if not path.is_file():
            path = root / path.name
        actual = subprocess.check_output(['git', 'hash-object', path], text=True).strip()
        if sha != actual:
            raise ValueError(f'wrong blob for {location}: {actual}')
        out[key] = path.read_text()
    return out


def lines(src, begin, end):
    return '\n'.join(src.splitlines()[begin-1:end]) + '\n'


def method(src, name):
    start = src.index('{', src.index('::' + name + '('))
    close = '\n' + src[src.rindex('\n', 0, start)+1:start] + '}'
    return src[start:src.index(close, start)+len(close)]


def value(src, name):
    return int(re.search(r'\b' + name + r'\s*(?:=\s*)?(0x[\dA-Fa-f]+|\d+)', src)[1], 0)


i = pinned(Path(sys.argv[1]), intel)
m = pinned(Path(sys.argv[2]).parent, mesa)
# The actual legacy function never accesses the command buffer. The
# newer, generic softlet stores the MMIO value but supplies no Gen12 mask.
legacy = method(i['g12'], 'ReadAvpStatus')
assert 'DECODE_CHK_NULL(statusReport)' in legacy and 'return eStatus;' in legacy
assert 'cmdBuffer' not in legacy and 'STORE_REGISTER_MEM' not in legacy
current = method(i['general'], 'ReadAvpStatus')
assert 'avpAv1DecErrorStatusAddrRegOffset' in current and 'ADDCMD_MI_STORE_REGISTER_MEM' in current
assert 'DecErrorStatusOffset' in current
for name in ('general', 'g12'):
    assert 'm_mmioErrorStatusReg' not in method(i[name], 'Completed')
assert 'AVP_DEC_ERROR_STATUS' not in i['g12mm']
assert 'avpAv1DecErrorStatusAddrRegOffset' in i['para']
assert 'if (!m_av1PicParams->m_picInfoFlags.m_fields.m_disableFrameEndUpdateCdf)' in i['g12av']
assert 'if (!std_pic_info->flags.disable_frame_end_update_cdf)' in m['video']
assert 'anv_image_av1_table_address(ref_iv, ref_layer)' in m['video']
assert 'anv_image_av1_table_address(ref_info[0].iv, ref_info[0].array_layer)' in m['video']

# Derive the register-store opcode/flags from Mesa genxml rather than
# duplicating the driver's magic number. Gen12 imports Gen11's definition.
g12, g11 = ET.fromstring(m['g12']), ET.fromstring(m['g11'])
imports = g12.find("import[@name='gen110.xml']")
assert imports is not None and imports.find("exclude[@name='MI_STORE_REGISTER_MEM']") is None
store = g11.find("instruction[@name='MI_STORE_REGISTER_MEM']")
assert store is not None and g12.find("instruction[@name='MI_STORE_REGISTER_MEM']") is None
header = 0
for field in store.findall('field'):
    if int(field.attrib['dword']) == 0:
        active = field.attrib['name'] in ('Add CS MMIO Start Offset', 'Use Global GTT')
        shift = int(field.attrib['bits'].split(':')[1])
        header |= int(field.get('default', int(active))) << shift
buf = g12.find("instruction[@name='AVP_PIPE_BUF_ADDR_STATE']")
mode = g12.find("instruction[@name='AVP_PIPE_MODE_SELECT']")
enable = mode.find("field[@name='Pic Status/Error Report Enable']")
identifier = mode.find("field[@name='Pic Status/Error Report ID']")
assert (enable.get('dword'), enable.get('bits')) == ('1', '3:3')
assert (identifier.get('dword'), identifier.get('bits')) == ('3', '31:0')
report = int(buf.find("field[@name='Decoded Frame Status Error Buffer Address']").get('dword'))
stream = int(buf.find("field[@name='Decoded Block Data Streamout Buffer Address']").get('dword'))
assert (report, stream) == (176, 179)
assert re.search(r'case frameStatusErrBuf:\s*case dbdStreamoutBuf:\s*bufferSize = 1;', i['g12cmd'])
assert 'm_bufferSize = bufferSize * MHW_CACHELINE_SIZE;' in i['g12cmd']
first = int(buf.find("field[@name='CDF Tables Initialization Buffer Address']").get('dword'))
last = int(buf.find("field[@name='CDF Tables Backward Adaptation Buffer Address - Attributes']").get('dword'))
constants = dict(vd0=value(i['g12mm'], 'M_MMIO_MEDIA_LOW_OFFSET'),
                 mmio=value(i['para'], 'AVP_DEC_ERROR_STATUS_ADDR_REG_OFFSET_INIT'),
                 cabac=value(i['g12mm'], 'HCP_CABAC_STATUS_REG_OFFSET_INIT_G12'),
                 decode=value(i['g12mm'], 'HCP_DEC_STATUS_REG_OFFSET_INIT_G12'),
                 tableSize=value(i['g12bh'], 'm_cdfMaxNumBytes'),
                 store=header, first=first, last=last, report=report, stream=stream)
Path('avp-values.inc').write_text(''.join(f'constexpr unsigned {k}={v};\n' for k,v in constants.items()))

# Independently recover the number of ordered words per probability
# group from Mesa's AOM_CDFn invocations, including all four Q contexts.
groups = [0] * (constants['tableSize'] // 64)
table = m['table']
layout = table[table.index('av1_cdf_intra_part1'):]
pattern = r'\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*\(const uint16_t\s*\*\)&?(\w+)'
for n, total, row, name in re.findall(pattern, layout):
    data = re.search(r'static const uint16_t\s+' + name + r'\b(.*?);', table, re.S)[1]
    widths = {int(x)-1 for x in re.findall(r'AOM_CDF(\d+)\(', data)}
    assert len(widths) == 1
    width = widths.pop()
    n, total, row = map(int, (n, total, row))
    assert n % width == 0 and total % width == 0
    while total:
        assert groups[row] in (0, width)
        groups[row] = width
        total -= min(total, n)
        row += 1
assert all(groups)
with Path('avp-values.inc').open('a') as dst:
    dst.write('constexpr unsigned char groups[]={' + ','.join(map(str, groups)) + '};\n')

# Verbatim constructor bodies and table data. The harness supplies only
# dependency shims. No production table values enter either initializer.
cdf = lines(i['defaults'], 32, 75) + lines(i['defaults'], 347, 4801)
cdf += lines(i['defaults'], 4842, 4956)
cdf += 'int SyntaxElementCdfTableInit(uint16_t* ctxBuffer, SyntaxElementCdfTableLayout SyntaxElement)\n'
cdf += method(i['g12basic'], 'SyntaxElementCdfTableInit')
cdf += '\nint defaults(uint16_t* ctxBuffer, uint8_t index)\n'
cdf += method(i['g12basic'], 'InitDefaultFrameContextBuffer')
cdf += '\n#undef AOM_ICDF\n' + ''.join(f'#undef AOM_CDF{k}\n' for k in range(2,17))
Path('avp-intel.inc').write_text(cdf)
Path('avp-mesa.inc').write_text(m['table'] + '\n' + lines(m['anv'],1121,1172)
                                  + lines(m['isl'],109,266))
Path('avp-mode.inc').write_text(lines(i['g12cmd'],545,553))
Path('avp-address.inc').write_text(lines(i['g12cmd'],727,758))
Path('avp-report.inc').write_text(lines(i['g12cmd'],1404,1436))
print('PASS AVP pins Intel=9 Mesa=6 Gen12_ReadAvpStatus=stub common=register_store mask=unconfirmed')
