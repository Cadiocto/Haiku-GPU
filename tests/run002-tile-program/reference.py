#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Extract independent BSD spans from remuxed IVF and CBS trace_headers.

The FFmpeg CLI never sees the VA provider. Only the generated 2x2 streams
are accepted. Offsets in CBS are relative to the OBU including its header.
"""
import hashlib
import pathlib
import re
import struct
import sys


def number(data):
    return int.from_bytes(data, 'little')


def obus(data):
    i = 0
    while i < len(data):
        start = i
        header = data[i]
        assert header & 0x87 == 2  # sized OBU with no extension
        i += 1
        length = 0
        for shift in range(0, 56, 7):
            b = data[i]
            i += 1
            length |= (b & 127) << shift
            if b < 128:
                break
        else:
            raise ValueError('bad OBU length')
        assert length <= len(data) - i
        yield (header >> 3) & 15, data[start:i+length], i-start
        i += length


def extract(packet, trace, av1):
    def fields(name):
        return [(int(a), int(b)) for a, b in re.findall(
            r'\]\s+(\d+)\s+' + name + r'\s+\S+\s+= (\d+)', trace)]

    def one(name):
        result = fields(name)
        assert len(result) == 1, (name, result)
        return result[0]

    for key in ('tile_cols_log2', 'tile_rows_log2'):
        assert one(key)[1] == 1

    if not av1:
        assert len(packet) == int(trace.split()[0])
        pos, first = one('header_size_in_bytes')
        start = (pos + 16 + 7) // 8
        # Independently re-read the unaligned first_partition_size.
        size = int.from_bytes(packet[pos//8:start], 'big')
        assert (size >> (8*start-pos-16)) & 65535 == first
        cursor = start+first
        spans = []
        for i in range(4):
            if i < 3:
                length = int.from_bytes(packet[cursor:cursor+4], 'big')
                cursor += 4
            else:
                length = len(packet)-cursor
            assert 0 < length <= len(packet)-cursor
            spans.append(length)
            cursor += length
        assert cursor == len(packet)
        return [start, first, 4, *spans], packet

    width = one('tile_size_bytes_minus1')[1]+1
    assert 1 <= width <= 4
    offsets = fields('tile_start_and_end_present_flag')
    groups = [(obu, overhead) for kind, obu, overhead in obus(packet) if kind in (4, 6)]
    assert len(offsets) == len(groups) and len(groups) in (1, 2, 4)
    tiles = []
    for group, ((data, overhead), (pos, present)) in enumerate(zip(groups, offsets)):
        assert pos % 8 == 0 and pos//8 >= overhead
        cursor = pos//8
        if present:
            first, last = (data[cursor] >> 5) & 3, (data[cursor] >> 3) & 3
            assert data[cursor] & 0x87 == 0x80
            assert first == fields('tg_start')[group][1] and last == fields('tg_end')[group][1]
        else:
            assert data[cursor] == 0
            first, last = 0, 3
        assert first == len(tiles) and last-first+1 == 4//len(groups)
        cursor += 1
        for index in range(first, last+1):
            if index < last:
                length = number(data[cursor:cursor+width])+1
                cursor += width
            else:
                length = len(data)-cursor
            assert 0 < length <= len(data)-cursor
            tiles.append(data[cursor:cursor+length])
            cursor += length
        assert cursor == len(data)
    assert len(tiles) == 4
    return [0, 0, 4//len(groups), *(len(t) for t in tiles)], b''.join(tiles)


def main():
    codec = sys.argv[1]
    traces = pathlib.Path('source.trace').read_text().split('] Packet: ')[1:]
    assert len(traces) == 6 and codec in ('av1', 'vp9')
    digest = hashlib.sha256()
    with open('source.ivf', 'rb') as src, open('reference.bin', 'wb') as dst:
        header = src.read(32)
        assert header[:4] == b'DKIF' and header[8:12] == (b'AV01' if codec == 'av1' else b'VP90')
        for trace in traces:
            h = src.read(12)
            length = number(h[:4])
            assert len(h) == 12 and 0 < length < 1 << 24
            data = src.read(length)
            assert len(data) == length
            metadata, packed = extract(data, trace, codec == 'av1')
            dst.write(struct.pack('<8I', len(packed), *metadata))
            dst.write(packed)
            digest.update(packed)
            try:
                extract(data[:len(data)//3], trace, codec == 'av1')
            except (AssertionError, IndexError, ValueError):
                pass
            else:
                raise RuntimeError('truncated test payload accepted')
        assert not src.read(1)
    print(f'IVF {codec} packets=6 tiles=24 packed_sha256={digest.hexdigest()}')


if __name__ == '__main__':
    main()
