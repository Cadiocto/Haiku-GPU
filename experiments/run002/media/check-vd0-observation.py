#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read VD0 handoffs in N150-Results.zip. Never issue or recommend profile bits."""
import argparse
import json
from pathlib import Path
import re
import zipfile

PREFIX = 'N150_BCS_VD0_'
BIND = 'N150_BOARD_BIND'
N = '(0|[1-9][0-9]{0,19})'
X = '([0-9a-f]{8})'
LIMIT = 8 * 1024 * 1024


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def _observe(lines, previous=None):
    require(lines, 'VD0 not sampled')
    require(len(lines) == 7, 'missing, repeated or unavailable VD0 samples')

    def match(i, pattern, reason):
        result = re.fullmatch(PREFIX + pattern, lines[i])
        require(result, reason)
        return result.groups()

    def ring(i, phase):
        epoch, mi, gfx, el, ctl, serial, ident = match(
            i, f'RING gen={N} phase={phase} mi={X} gfx={X} el={X} ctl={X} serial={N} id={N}',
            'incomplete STOP sample')
        vals = [int(s, 16) for s in (mi, gfx, el, ctl)]
        require(0xffffffff not in vals, 'VD0 MMIO unavailable')
        require(vals[0] & 0x300 == 0x300 and not vals[3], 'VD0 STOP, idle or disabled ring missing')
        require(vals[1] & 8, 'VD0 graphics mode lacks execlists')
        status = vals[2]
        busy = (1 << 30) | (1 << 7) | (15 << 1) | (15 << 17)
        require(not status & busy, 'VD0 pending or busy')
        require(0 < int(epoch) < 1 << 64, 'invalid epoch')
        return int(epoch), int(serial), int(ident), status

    gen, serial, ident, before = ring(0, 0)
    if previous is None:
        require(not (serial or ident or before & 0xc000), 'unexpected previous VD0 submission')
    else:
        # NativeEnginePark::quiescent checks EL_STATUS against the retained
        # VcsParkReturn before publishing phase 0 of the next VD0 turn.
        require((gen, serial, ident, before) == (previous['epoch'], previous['serial'],
                previous['csb_id'], previous['el_after']), 'VD0 receipt discontinuity')
    for i in range(4):
        mocs, l3, a, b, c, d, pat, aux, ok = match(
            i + 1, f'CACHE gen={gen} phase={i // 2} sample={i % 2} mocs3={X} l3={X} '
                   f'pat={X}/{X}/{X}/{X} index={N} aux={X} pair_ok={N}',
            'missing cache sample, wrong order or epoch')
        require(int(mocs, 16) == 5 and int(l3, 16) == 0x00100030, 'MOCS3 or L3CC mismatch')
        require([int(v, 16) for v in (a, b, c, d)] == [3, 1, 2, 0] and pat == '3', 'PAT mismatch')
        require(not int(aux, 16), 'VD0 AUX_INV not idle')
        require(ok == '1', 'cache pair rejected')
    end, serial, ident, after = ring(5, 1)
    require(end == gen, 'epoch changed')
    require(0 < serial < 0xffffffff and ident == (serial-1) % 2046+1, 'no valid terminal CSB tag or serial')
    require(after & 1 and (not (after & 0xc000) or (not after & 0x3000 and after & 0x8000)),
            'invalid terminal EL_STATUS')
    match(6, f'BACK gen={gen} proof=1 serial={serial} id={ident}', 'BCS return or STOP receipt missing')
    return dict(epoch=gen, serial=serial, csb_id=ident, samples=4,
                mocs3=mocs, l3_pair=l3, pat=[a, b, c, d], selected_pat=int(pat),
                vd0_aux_inv=aux, el_before=before, el_after=after)


def observe(rows):
    """One cold handoff only. Never infer a pair from a repeated sample."""
    return _observe([s for s in rows if PREFIX in s])


def observe_pair(rows):
    """Fixed three-frame probe, board publication, then eight AVC frames."""
    lines = [s for s in rows if PREFIX in s or BIND in s]
    require(len(lines) == 15, 'expected two VD0 handoffs and one board publication')
    probe = _observe(lines[:7])
    require(probe['serial'] == probe['csb_id'] == 3, 'unexpected VD0 probe receipt')
    bind = re.fullmatch(f"{BIND} gen={probe['epoch']} client={N} seq={N} iris=[01] profiles=1536",
                        lines[7])
    require(bind, 'missing, misplaced or invalid VD0 board publication')
    client, seq = map(int, bind.groups())
    # LiveQualification::begin requires a nonzero BCS counter. Publication
    # follows resume on the very next verified BCS frame of this client.
    require(0 < client < 1 << 32 and 1 < seq < 1 << 64, 'invalid board client or BCS sequence')
    avc = _observe(lines[8:], probe)
    require(avc['serial'] == avc['csb_id'] == 11, 'unexpected VD0 AVC receipt')
    return probe, avc


def read(path, pair=False):
    with zipfile.ZipFile(path) as archive:
        files = [info for info in archive.infolist() if info.filename == 'kernel.log']
        require(len(files) == 1 and 0 < files[0].file_size <= LIMIT, 'kernel.log absent, ambiguous or oversized')
        with archive.open(files[0]) as stream:
            data = stream.read(LIMIT + 1)
        require(len(data) == files[0].file_size and data.endswith(b'\n'), 'truncated kernel.log')
        rows = data.decode('ascii').split('\n')
        return observe_pair(rows) if pair else observe(rows)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--pair', action='store_true', help='require the fixed probe and AVC sequence')
    args = parser.parse_args()
    try:
        values = read(args.archive, args.pair)
        if args.pair:
            values = dict(probe=values[0], avc=values[1])
    except (OSError, RuntimeError, ValueError, zipfile.BadZipFile) as exc:
        print(json.dumps(dict(observations='BLOCKED', reason=str(exc), hardware_verdict='NONE')))
        raise SystemExit(2)
    print(json.dumps(dict(observations='consistent', hardware_verdict='NONE', **values)))
