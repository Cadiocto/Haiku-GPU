#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL06 production grant flow. Only device and VM services are emulated."""
from pathlib import Path
import sys

assert __debug__
events = Path(sys.argv[1]).read_text().split('TL06_CASE ')[1:]
statuses = ('none issued no_owner reserved reserved reserved no_context no_context '
            'no_aux no_context unavailable budget unavailable issued issued issued').split()
order = [(page, mode) for page in [16, 80, 120] for mode in range(1, 16)] + [(83, 1)]
assert len(events) == len(order)
sid = 'n150_sid=0102030405060708090a0b0c0d0e0f10 '
for block, (page, mode) in zip(events, order):
    assert block.splitlines()[0] == f'{page} {mode}'

    def row(prefix, driver=True):
        key = (sid if driver else '') + prefix + ' '
        lines = [line for line in block.splitlines() if line.startswith(key)]
        assert len(lines) == 1, (page, mode, prefix, lines)
        if driver:
            assert lines[0].endswith(' end')
        return dict(pair.split('=', 1) for pair in lines[0][len(key):].split() if '=' in pair)

    grant, window = row('n150_grant'), row('n150_windows')
    final = row('n150_final')
    selected = mode in (1, 14, 15)
    event = row('n150_submission')
    cli = row('submission_v1=valid', False)
    assert cli.pop('sid') == sid[9:-1] and cli == event
    assert int(event['words']) == selected * 4 and event['pte'] == ('7/7' if selected else '0/0')
    assert all(int(event[k]) == selected for k in ('attempt', 'posted', 'retired', 'sq_restored'))
    assert not int(event['cancel'])
    if selected:
        assert event['mode'] == 'execlists' and event['ring'] == event['binding'] == '1'
        assert event['sampled'] == event['stop'] == event['idle'] == '1'
    issued = selected or mode == 13
    assert grant['source'] == 'kernel' and grant['allocation'] == statuses[mode], (mode, grant)
    assert int(grant['pages']) == 7 * issued and int(grant['ranges']) == int(issued)
    assert int(grant['inventory']) >= int(grant['eligible'])
    assert int(window['allowed']) == int(window['tried']) == int(issued)
    assert window['selected'] == (str(page) if selected else 'none')
    if issued:
        reread = row('n150_range')
        assert int(reread['index']) == page and int(reread['checked']) == 512
        assert int(reread['zero']) == (512 if mode == 14 else 6 if mode == 13 else 7)
        assert int(grant['eligible']) == (511 if mode == 14 else 7)
        assert int(grant['inventory']) == (page - 7) * 512
    else:
        assert 'n150_range ' not in block
    if mode == 15:
        assert 'TL06_RETAINED' in block and window['reserve'] == 'retained'
        continue
    result = row('TL06_RESULT', False)
    proof = row('platform_v3=valid', False)
    picture = row('platform_v1=valid', False)
    assert picture['engine_mask'] == ('1f' if page == 83 else '17')
    assert result['picture'] == picture['picture'] == 'equal' and proof['cleanup_status'] == 'OK'
    assert int(result['returned']) == issued and int(result['loads']) == selected
    assert int(result['restored']) == 7 * selected
    assert int(final['submitted']) == int(final['verified']) == 3 * selected
    if selected:
        assert final['copy'] == final['fill'] == '8/0' and window['reserve'] == 'released'
        assert proof['dma_transition'] == 'RESTORED' and proof['verification'] == 'COMPLETE'
    else:
        assert proof['dma_transition'] == 'NOT_STARTED' and proof['gpu_submission'] == 'NONE'
    assert 'candidate CLI rc=0' in block
print('PASS TL06 46/46 host routes. Kernel first fit, masks 17/1f, 8 old pages occupied, '
      'no-owner twins, alias, guard, non-present, deadline, conflict, retention, one LOAD, Copy + Fill.')
