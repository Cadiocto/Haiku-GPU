#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Request-local BO index collision from Iris #10."""
from contextlib import redirect_stdout
from pathlib import Path
import tempfile
import io
import struct
import layout

rows = [
    'XREQ 1 0 448 0xc1800 4 1',
    'XBO 2 1 2097152 0x7effe00000 0xd8 0 0 0 0',
    'XEND',
    'XREQ 1 0 768 0xc1801 9 1',
    'XBO 2 5 524288 0x13f780000 0xd8 0 0 0 0',
    'XBO 4 6 65536 0x1ff7ef000 0xd8 0 0 0 0',
    'XBO 5 13 65536 0xfffef000 0xd8 0 0 0 0',
    'XBO 6 15 65536 0x27fff0000 0xd8 0 0 0 0',
    'XBO 7 1 2097152 0x7effe00000 0xd8 0 0 0 0',
    'XEND',
]
batch = {
    'STATE_BASE_ADDRESS': (0,0,0,0,0x41,1,0x41,2,0,0,0x41,0),
    '3DSTATE_BINDING_TABLE_POOL_ALLOC': (0,0x3f780804,1),
    'MEDIA_CURBE_LOAD': (0,0,0,0x7fff0040),
    'MEDIA_INTERFACE_DESCRIPTOR_LOAD': (0,0,0,0x7fff0080),
}
with tempfile.TemporaryDirectory() as work:
    folder = Path(work)
    states = folder/'state'
    states.mkdir()
    for i, size in [(2,524288), (4,65536), (5,65536), (6,65536), (7,2097152)]:
        data = bytearray(size)
        if i == 2:
            struct.pack_into('<I', data, 256, 0xff7ef040)
        if i == 5:
            data[0] = 0x5a  # Non-executable stand-in
        if i == 6:
            struct.pack_into('<8I', data, 128, 0xfffef000, 0, 0x100000, 0, 0x21, 0x10000, 1, 0)
        (states/str(i)).write_bytes(data)
    with redirect_stdout(io.StringIO()) as events:
        layout.resources(folder, rows, batch)
    result = events.getvalue()
    assert result.count('STATE_HASH ') == 5 and 'STATE_UNRESOLVED' not in result
    assert 'PROGRAM_OBJECT 0xfffef000 0 65536 ' in result
    assert 'STATE SURFACE0 0x1ff7ef040 ' in result
    for i, data, error in [(5,bytes(65536),'empty instruction'), (2,b'','state object size')]:
        path = states/str(i)
        original = path.read_bytes()
        path.write_bytes(data)
        try:
            with redirect_stdout(io.StringIO()):
                layout.resources(folder, rows, batch)
        except ValueError as exc:
            assert error in str(exc)
        else:
            raise AssertionError('changed state accepted')
        path.write_bytes(original)
print('PASS per-request BO indices, AUX, program, missing prefix, wrong size')
