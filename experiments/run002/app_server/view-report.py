# SPDX-License-Identifier: MIT
"""Fixed size TL18 check-view output. No captured pixel data is stored."""
import re

# Independent whole-image reference calculation in tests/run002-bview/check.py.
RGB = ('TL18_VIEW_CHECK w=400 h=256 commands=16 samples=17 rgb_pixels=1740800 '
       'bad_rgb=0 bgr_fnv64=971b60326d5a6d41 scanout=UNMEASURED')


def parse(text):
    def require(ok):
        if not ok:
            raise ValueError('incomplete or inconsistent BView pixel/timing report')

    records = text.split('\n')
    require(len(records) == 3 and not records[2] and records[0] == RGB)
    fields = re.fullmatch(r'TL18_VIEW_TIMES screen=([1-9][0-9]{2,4})x([1-9][0-9]{2,4}) '
                          r'sync_us=([0-9/]{31,143}) read_us=([0-9/]{33,152})', records[1])
    require(fields)
    w, h = map(int, fields.group(1, 2))
    require(640 <= w <= 65535 and 480 <= h <= 65535)

    def series(field, count):
        raw = field.split('/')
        require(len(raw) == count and all(re.fullmatch('0|[1-9][0-9]{0,7}', n) for n in raw))
        values = sorted(map(int, raw))
        require(sum(values) <= 60000000)
        return {'p'+str(q): values[(count*q+99)//100-1] for q in (50, 95, 99)}

    return dict(width=w, height=h, sync_us=series(fields[3], 16), read_us=series(fields[4], 17))
