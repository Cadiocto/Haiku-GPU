#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Cross-check ADL-N stepping policy against Intel media-driver 24.4.4."""
import subprocess
import sys

rev = 'd3c30f6dddb43bd7b1b0a4d38a0d0ba47dda5726'


def git(*args):
    return subprocess.check_output(['git', '-C', sys.argv[1], *args], text=True)


def source(path, expected):
    target = f'{rev}:media_driver/{path}'
    assert git('rev-parse', target).strip() == expected
    return git('show', target)


def method(text, name):
    return text.split(name + '(', 1)[1].split('\n}', 1)[0]


info = source('linux/gen12/ddi/media_sysinfo_g12.cpp',
              'fc572144c6f2686374e20ed0f44234198ffd4e02')
assert 'RegisterDevice(0x46D4, &adlnGt1Info)' in info
assert 'IGFX_ALDERLAKE_N' in info.split('adlnGt1Info = {', 1)[1].split('};', 1)[0]
wa = source('linux/gen12/ddi/media_sku_wa_g12.cpp',
            '1f6abf643d517a8cd8291e9e7d6de6fdeda0e995')
assert '.InitMediaWa      = InitAdlnMediaWa' in wa
assert 'InitTglMediaWa(' in method(wa, 'InitAdlnMediaWa')
assert 'WaDummyReference, 1' in method(wa, 'InitTglMediaWa')
assert 'WaDummyReference' not in method(wa, 'InitAdlnMediaWa')
assert 'Wa_14012254246' not in wa
long = source('agnostic/gen12/codec/hal/codechal_decode_hevc_long_g12.cpp',
              '032105e16b805933bf47f064c7c64063f63dece8')
ref = method(long, 'HevcDecodeSliceLongG12::SendRefIdxState')
assert 'WaDummyReference' in ref and 'bDummyReference = true' in ref
assert 'AddHcpRefIdxStateCmd(' in ref.split('bDummyReference = true', 1)[1]
common = source('agnostic/common/hw/vdbox/mhw_vdbox_hcp_generic.h',
                'bc9814199a8584a3f1c63940d3dd6051fa197433')
assert 'if (!params->bDummyReference)' in method(common, 'AddHcpRefIdxStateCmd')
hcp = source('agnostic/gen12/hw/vdbox/mhw_vdbox_hcp_g12_X.h',
             'c577b42a8c913f5d7ad5b5c7662fbca842bf67ec')
assert 'm_disableTlbPrefetch = false' in hcp
assert 'Wa_14012254246' in hcp
xe = source('linux/Xe_M/ddi/media_sku_wa_xe.cpp',
            '9198443ecde33477ac800a2b4cfe89ecfe8aac5e')
pvc = method(xe, 'InitPvcMediaWa')
assert 'Wa_14012254246, 1' in pvc and '0x0BD0' in pvc and '0x0BD5' in pvc
writes = git('grep', '-n', '-E', 'MEDIA_WR_WA.*Wa_14012254246', rev).splitlines()
assert len(writes) == 1 and '/Xe_M/ddi/media_sku_wa_xe.cpp:' in writes[0]
print(f'PASS intel/media-driver {rev} 46D4 ADL-N WaDummyReference=1 Wa_14012254246=PVC-only VCS=NOT_RUN')
