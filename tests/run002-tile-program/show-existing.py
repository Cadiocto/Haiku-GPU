# SPDX-License-Identifier: MIT
"""Append one display-only packet to the six-frame independent CPU reference."""
from pathlib import Path
import re
import struct
import subprocess
import sys

codec, depth, width, height = sys.argv[1:]
assert codec in ('vp9', 'av1') and depth in ('8', '10')
trace = Path('source.trace').read_text()
masks = [int(x) for x in re.findall(r'\brefresh_frame_flags\s+[01]+ = (\d+)', trace)]
# The first intra frame populates every slot. Select a retained frame, not
# the most recent reconstruction. Refuse an encoder that changes this GOP.
assert len(masks) == 5 and all(0 <= m <= 255 for m in masks), masks
slots = [1] * 8
for frame, mask in enumerate(masks, 2):
    for i in range(8):
        if mask & (1 << i):
            slots[i] = frame
seq = max(x for x in slots if x < 6)
slot = slots.index(seq)
if codec == 'vp9':
    # frame_marker, profile 0 or 2, show_existing_frame, frame_to_show_map_idx
    packet = bytes([(0x88 if depth == '8' else 0x98) | slot])
else:
    # Temporal delimiter followed by a one-byte OBU_FRAME_HEADER and trailing bit.
    assert not re.search(r'(?:decoder_model_info_present_flag|frame_id_numbers_present_flag|'
                         r'reduced_still_picture_header)\s+1 = 1', trace)
    packet = bytes((0x12, 0, 0x1a, 1, 0x88 | (slot << 4)))

data = bytearray(Path('source.ivf').read_bytes())
assert data[:4] == b'DKIF' and data[8:12] == (b'VP90' if codec == 'vp9' else b'AV01')
assert struct.unpack_from('<HH', data, 12) == (int(width), int(height))
offset, pts = 32, []
while offset < len(data):
    size, stamp = struct.unpack_from('<IQ', data, offset)
    assert size and (not pts or stamp > pts[-1])
    offset += size + 12
    pts.append(stamp)
assert offset == len(data) and len(pts) == 6 and pts[0] == 0
struct.pack_into('<I', data, 24, 7)
data += struct.pack('<IQ', len(packet), pts[-1] + pts[1]) + packet
Path('show.ivf').write_bytes(data)
base = ['ffmpeg', '-nostdin', '-loglevel', 'error', '-xerror', '-threads', '1', '-y']
subprocess.run(base + ['-i', 'show.ivf', '-c', 'copy', 'show.mkv'], check=True)
subprocess.run(base + ['-filter_threads', '1', '-i', 'show.mkv', '-fps_mode', 'passthrough',
                       '-pix_fmt', 'nv12' if depth == '8' else 'p010le', '-threads', '1',
                       '-f', 'rawvideo', 'show.raw'], check=True)
n = int(width)*int(height)*3//(2 if depth == '8' else 1)
with open('pixels.raw', 'rb') as original, open('show.raw', 'rb') as replay:
    for frame in range(1, 7):
        decoded = original.read(n)
        assert len(decoded) == n and decoded == replay.read(n)
        if frame == seq:
            expected = decoded
    assert expected != decoded and replay.read(n) == expected
    assert not replay.read(1) and not original.read(1)
print(seq)
