#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile pinned Intel/Mesa code in the disposable test directory only."""
from pathlib import Path
import os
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
                 # PRM 703046 pp.108-111, 703062 p.30. Absolute VD0 addresses.
                 status=0x1C2B04, unitDone=0x1C2B00, active=sum(1 << bit for bit in range(9, 18)),
                 common=value(i['para'], 'AVP_DEC_ERROR_STATUS_ADDR_REG_OFFSET_INIT'),
                 cabac=value(i['g12mm'], 'HCP_CABAC_STATUS_REG_OFFSET_INIT_G12'),
                 decode=value(i['g12mm'], 'HCP_DEC_STATUS_REG_OFFSET_INIT_G12'),
                 tableSize=value(i['g12bh'], 'm_cdfMaxNumBytes'),
                 store=header, first=first, last=last, report=report, stream=stream)
assert constants['common'] == 0x1C2B08 and constants['vd0'] == 0x1C0000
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
print('PASS AVP pins Intel=9 Mesa=6 Gen12_ReadAvpStatus=stub common=1c2b08_unused PRM=703046 fuse=unconfirmed')

# Optional source-chain proof, with git objects pinned independently from
# the 15-file standalone fixture. The device has to use the TGL Gen12
# implementation, including its non-simulation workarounds. The generic
# AVP_DEC_ERROR_STATUS register or a Xe2 error mask proves neither.
def check_adln(tree, revision):
    def read(path):
        return subprocess.check_output(['git', '-C', tree, 'show', revision+':'+path], text=True)

    def scoped(text, function):
        return text.split(function + '(', 1)[1].split('\n}', 1)[0]

    base = 'media_driver/'
    ddi = base+'linux/gen12/ddi/'
    info = read(ddi+'media_sysinfo_g12.cpp')
    assert 'RegisterDevice(0x46D4, &adlnGt1Info)' in info
    assert 'IGFX_ALDERLAKE_N' in info.split('adlnGt1Info = {', 1)[1].split('};', 1)[0]
    hw = base+'media_interface/media_interfaces_m12_'
    adln = read(hw+'adln/media_interfaces_g12_adln.cpp')
    for api in ('MhwInterfacesG12Tgllp', 'CodechalInterfacesG12Tgllp'):
        assert f'Register<{api}>((uint32_t)IGFX_ALDERLAKE_N)' in adln
    tgl = hw+'tgllp/media_interfaces_g12_tgllp'
    header = read(tgl+'.h')
    assert 'using Avp = MhwVdboxAvpInterfaceG12;' in header
    assert 'using Av1 = DecodeAv1PipelineAdapterG12;' in header
    assert 'MOS_New(Decode::Av1,' in read(tgl+'.cpp')
    av1 = base+'media_softlet/agnostic/gen12/codec/hal/dec/av1/'
    pipe = av1+'pipeline/decode_av1_pipeline'
    assert 'make_shared<decode::Av1PipelineG12>' in read(pipe+'_adapter_g12.cpp')
    assert 'MOS_New(Av1DecodePktG12,' in read(pipe+'_g12.cpp')
    packet = av1+'packet/decode_av1_packet_g12.'
    assert 'Av1DecodePktG12 : public Av1DecodePkt_G12_Base' in read(packet+'h')
    api = read(packet+'cpp')
    assert '::ReadAvpStatus(' not in api
    debug = read(intel['g12'][1])
    legacy = method(debug, 'ReadAvpStatus')
    assert 'DECODE_CHK_NULL(statusReport)' in legacy and 'cmdBuffer' not in legacy
    assert 'm_mmioErrorStatusReg' not in method(debug, 'Completed')
    generic = method(read(intel['general'][1]), 'ReadAvpStatus')
    assert 'DecErrorStatusOffset' in generic and 'ADDCMD_MI_STORE_REGISTER_MEM' in generic
    assert value(read(intel['para'][1]), 'AVP_DEC_ERROR_STATUS_ADDR_REG_OFFSET_INIT') == 0x1C2B08
    caps = read(ddi+'media_sku_wa_g12.cpp')
    assert 'RegisterDevice(IGFX_ALDERLAKE_N, &adlnDeviceInit)' in caps
    assert 'InitTglMediaSku(' in scoped(caps, 'InitAdlnMediaSku')
    assert 'InitTglMediaWa(' in scoped(caps, 'InitAdlnMediaWa')
    assert 'Wa_1508208842, 1' in scoped(caps, 'InitTglMediaWa')
    assert 'Wa_1508208842' not in scoped(caps, 'InitAdlnMediaWa')
    sku = scoped(caps, 'InitTglMediaSku')
    assert 'if (drvInfo->hasBsd)' in sku
    assert 'FtrIntelAV1VLDDecoding8bit420, codecInfo->adv0Decoding' in sku
    assert 'FtrIntelAV1VLDDecoding10bit420, codecInfo->adv1Decoding' in sku
    assert re.search(r'devInfo->productFamily == IGFX_TIGERLAKE_LP &&\s*drvInfo->devRev == 0', sku)
    i915 = read('media_softlet/linux/common/os/i915/mos_bufmgr.c')
    assert re.search(r'I915_PARAM_HAS_BSD, &retValue\)\)\s*\{\s*drvInfo->hasBsd = !!retValue;', i915)
    init = method(read(intel['g12basic'][1]), 'Init')
    assert 'Wa_1508208842' in init and '!m_osInterface->bSimIsActive' in init
    assert 'm_destSurfaceForDummyWL' in init
    pack = method(api, 'PackPictureLevelCmds')
    assert 'm_usingDummyWl' in pack and pack.index('InitDummyWL(') < pack.index('m_picturePkt->Execute(')
    preroll = method(api, 'InitDummyWL')
    assert 'UpdatePipeBufAddrForDummyWL' in preroll and 'UpdateIndObjAddrForDummyWL' in preroll
    print(f'PASS ADL-N 46d4 Intel={revision} G12Tgllp AV1=hasBsd+SKU Wa_1508208842=1 '
          'Gen12_ReadAvpStatus=stub AVP_FUSE=unproven VCS=NOT_RUN')


def check_linux(tree):
    # Linux v6.16 038d61fd642278bab63ee8ef722c50d10ab01e8f. Confirm
    # precisely what I915_PARAM_HAS_BSD means. It is an engine check.
    root = 'drivers/gpu/drm/i915/'
    src = pinned(Path(tree), {
        'pci': ('a7ce9523c50d375608026e63aac9c991e18a3cec', 'include/drm/intel/pciids.h'),
        'platform': ('21006c7f615c208ca13e6d9e9c8768a97aad71a0', root+'i915_pci.c'),
        'feature': ('be8149e4628179bc683a854d02ccc16113e367bb', root+'i915_getparam.c'),
        'reg': ('7421ed18d8d1daf389bdb3545551e67acb635ef5', root+'gt/intel_gt_regs.h'),
        'engine': ('b721bbd2335674791f237be30eddd0393d092049', root+'gt/intel_engine_cs.c'),
    })
    assert '0x46D4' in src['pci'].split('#define INTEL_ADLN_IDS(', 1)[1].split('\n\n', 1)[0]
    assert 'INTEL_ADLN_IDS(INTEL_VGA_DEVICE, &adl_p_info)' in src['platform']
    platform = src['platform'].split('adl_p_info = {', 1)[1].split('};', 1)[0]
    assert 'GEN12_FEATURES' in platform and 'BIT(VCS0) | BIT(VCS2)' in platform
    assert re.search(r'GEN11_GT_VEBOX_VDBOX_DISABLE\s+_MMIO\(0x9140\)', src['reg'])
    assert re.search(r'GEN11_GT_VDBOX_DISABLE_MASK\s+REG_GENMASK\(7, 0\)', src['reg'])
    engines = src['engine'].split('static void engine_mask_apply_media_fuses(', 1)[1].split('\n}', 1)[0]
    assert 'GEN11_GT_VEBOX_VDBOX_DISABLE' in engines and 'GEN11_GT_VDBOX_DISABLE_MASK' in engines
    assert re.search(r'MEDIA_VER_FULL\(i915\) < IP_VER\(12, 55\)\)\s*media_fuse = ~media_fuse;', engines)
    assert 'if (!(BIT(i) & vdbox_mask))' in engines and 'engine_mask &= ~BIT(_VCS(i))' in engines
    param = src['feature'].split('case I915_PARAM_HAS_BSD:', 1)[1].split('break;', 1)[0]
    assert re.search(r'intel_engine_lookup_user\(i915,\s*I915_ENGINE_CLASS_VIDEO, 0\)', param)
    print('PASS i915 v6.16 46d4 ADLP VIDEO[0] VDBOX_DISABLE=0x9140[7:0] AVP_FUSE=unproven VCS=NOT_RUN')


for key, revision in [('N150_AVP_INTEL_GIT', 'd3c30f6dddb43bd7b1b0a4d38a0d0ba47dda5726'),
                      ('N150_AVP_INTEL_LATEST', 'e3c1faa5148e9979f53da09d1c15f69bdae193a4')]:
    if os.environ.get(key):
        check_adln(os.environ[key], revision)
if os.environ.get('N150_AVP_LINUX'):
    check_linux(os.environ['N150_AVP_LINUX'])
