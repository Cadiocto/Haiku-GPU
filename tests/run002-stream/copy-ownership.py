#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Exercise the v3 visible-plane publication against a synchronized frame mutation.
The worker is a Linux FFmpeg/libva fixture with a synthetic ioctl transport.
"""
import argparse
import json
import socket
import struct
import subprocess
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('fixture', type=Path)
parser.add_argument('--baseline', action='store_true')
args = parser.parse_args()
worker = './old-ownership' if args.baseline else './ownership'
probe = json.loads(subprocess.check_output([
    'ffprobe', '-v', 'error', '-select_streams', 'v:0', '-show_packets',
    '-show_streams', '-show_data', '-of', 'json', str(args.fixture)]))
s = probe['streams'][0]
assert (s['codec_name'], s['width'], s['height'], s['pix_fmt'], s['time_base']) == (
    'vp9', 128, 80, 'yuv420p', '1/1000')


def payload(rows):
    return bytes.fromhex(''.join(line.split(': ', 1)[1].split('  ', 1)[0].replace(' ', '')
                               for line in rows.strip().splitlines()))


for mutated in ([True] if args.baseline else [False, True]):
    va, client = socket.socketpair()
    client.settimeout(8)
    child = subprocess.Popen([worker, '--copyback-mutate' if mutated else '--copyback'],
                             stdin=va, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    va.close()
    serial = 0
    abi = 0x18415603

    def receive_exact(n):
        data = bytearray()
        while len(data) < n:
            part = client.recv(n-len(data))
            assert part
            data.extend(part)
        return data

    def request(op, pts=0, dts=0, duration=0, codec=0, width=0, height=0, data=b'', key=0):
        global serial
        serial += 1
        client.sendall(struct.pack('<IIQqqqIIIIII', abi, op, serial, pts, dts, duration,
                                   codec, width, height, len(data), key, 0) + data)
        r = struct.unpack('<IIQqIIIIIIIIII', receive_exact(64))
        assert r[0] == abi and r[2] == serial, r
        return r

    try:
        extra = payload(s.get('extradata', ''))
        assert request(1, codec=4, width=128, height=80, data=extra)[1] == 1
        p = probe['packets'][0]
        assert request(2, pts=int(p['pts'])*1000,
                       dts=int(p['dts'])*1000, duration=int(p['duration'])*1000,
                       data=payload(p['data']), key=int('K' in p['flags']))[1] == 1
        r = request(3)
        assert r[1] == 5 and (r[4], r[5], r[6], r[7]) == (128, 80, 8, 15360), r
        if mutated:
            # Header already arrived, but a failed map identity must not
            # emit either plane or CopyDone; client must treat it as failed.
            result = bytearray()
            while (chunk := client.recv(4096)):
                result.extend(chunk)
            assert len(result) == (r[7] if args.baseline else 0), len(result)
        else:
            assert len(receive_exact(r[7])) == r[7]
            assert struct.unpack('<QII', receive_exact(16)) == (serial, abi, r[7])
            assert request(5)[1] == 1
    finally:
        client.close()
        out, err = child.communicate(timeout=10)
        assert child.returncode == int(mutated), (out, err, child.returncode)
        assert (b'FRAME_IDENTITY_MAP_MUTATION' in err) == mutated
    print(f'COPYBACK_IDENTITY {"BASELINE_WRONG_BYTES" if args.baseline else "PASS"} mutated={int(mutated)} '
          f'payload={len(result) if mutated else r[7]} completion={int(not mutated)} SYNTHETIC=1 VCS=NOT_RUN')
