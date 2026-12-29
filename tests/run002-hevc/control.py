# SPDX-License-Identifier: MIT
"""Derive the Gen12 batch envelope from TL18's Mesa genxml."""
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

def command(gen, name, **values):
    xml = ET.parse(Path(sys.argv[1]) / ('gen%d.xml' % gen))
    op = xml.find(f"instruction[@name='{name}']")
    words = [0] * int(op.attrib['length'])
    for field in op.iter('field'):
        a = field.attrib
        value = values.pop(a['name'], int(a.get('default', '0'), 0))
        hi, lo = map(int, a['bits'].split(':'))
        assert 0 <= value < 1 << (hi - lo + 1)
        if value:
            assert hi < 32
            words[int(a['dword'])] |= value << lo
    assert not values, values
    return words

def emit(name, words):
    print('constexpr uint32_t %s[]={%s};' % (name, ','.join(map(hex, words))))

start = command(110, 'MI_FLUSH_DW', **{'Video Pipeline Cache Invalidate': 1})
start += command(120, 'MI_FORCE_WAKEUP', **{'HEVC Power Well Control': 1, 'Mask Bits': 768})
start += command(120, 'VD_CONTROL_STATE', **{'Pipeline Initialization': 1})
wait = command(75, 'MFX_WAIT', **{'MFX Sync Control Flag': 1})
emit('beginPacket', start + wait)
emit('waitPacket', wait)
end = command(120, 'VD_CONTROL_STATE', **{'Memory Implicit Flush': 1})
end += command(120, 'VD_PIPELINE_FLUSH', **{'HEVC Pipeline Done': 1,
    'VD Command/Message Parser Done': 1, 'HEVC Pipeline Command Flush': 1})
end += command(110, 'MI_FLUSH_DW', **{'Video Pipeline Cache Invalidate': 1, 'Post-Sync Operation': 1})
end += command(110, 'MI_BATCH_BUFFER_END')
emit('endPacket', end)
