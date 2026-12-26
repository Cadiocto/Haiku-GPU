# SPDX-License-Identifier: MIT
"""TL07: validate a complete host session, then alter copies only."""
import re


def check_bundle(classify, main, early, route, rows):
    validate = classify['validate_session_bundle']
    log = ''.join(f'KERN: {r}\n' for r in rows)
    state = re.search(r'^candidate_execution=(\w+)', main, re.M)[1]
    sid = re.search(r'^candidate_session_v1=(\w+)', main, re.M)[1]
    assert validate(main, early, route, log) == state
    other = log.replace(sid, '00112233445566778899aabbccddeeff')
    assert validate(main, early, route, other + log) == state

    count = 0

    def reject(report=main, begin=early, trace=route, raw=None):
        nonlocal count
        try:
            validate(report, begin, trace, raw)
        except ValueError:
            count += 1
            return
        raise AssertionError('TL07 accepted contradictory ' + state + ' evidence')

    def change(text, pattern, replacement):
        out, n = re.subn(pattern, replacement, text, count=1)
        assert n and out != text, pattern
        return out

    # A missing SID, overlapping frames or incomplete last line must
    # never let the prior boot substitute for the current one.
    reject(raw=other + log[:-1])
    reject(raw=other)
    reject(raw=log + log)
    reject(raw=log.replace('n150_final ', 'n150_final extra=1 '))
    reject(raw=change(log, r'n150_sid=', 'n150_sid='+sid+' n150_sid='))
    reject(begin=early.replace(sid, 'f'*32))
    reject(trace=route.replace('platform_marker=seen\n', ''))
    reject(trace=route.replace('cache_marker=seen', 'cache_marker=missing'))
    reject(trace=route.replace('route_polls=1', 'route_polls=0'))
    reject(trace=route.replace('route_context=end', 'route_context=end\nroute_context=end'))
    reject(trace=route.replace('grant source=', 'grant extra=1 source='))
    reject(trace=change(route, 'checked=[0-9]+', 'checked=513'))
    reject(trace=change(route, 'return_us=[0-9]+', 'return_us=18446744073709551615'))
    reject(trace=route.replace('route_capture=complete', 'route_capture=incomplete'))
    if state != 'HARDWARE_PASSED':
        reject(trace=route.replace('windows allowed=',
                                   'proof load=1 restored=7 index=16 limit=127 proved_us=282\nwindows allowed='))
        reject(trace=route.replace('exercise_return_marker=nonzero', 'exercise_return_marker=ok'))
        if state == 'BLOCKED':
            reject(report=main.replace('copy_status=1', 'copy_status=8'), trace=route.replace('copy=1/', 'copy=8/'))
        if state == 'QUARANTINED':
            reject(report=main.replace('cleanup_status=FAILED', 'cleanup_status=OK'))
        return count

    # Change every replica, including syslog. A matching SID and byte
    # comparison alone cannot establish that firstFit could issue the grant.
    def placement(text, blocks, eligible, clear, longest):
        # Keep the independent synthetic v3 placement family. v4 audits
        # describe one actual inventory and may not be transplanted.
        text = re.sub(r'^(?:KERN: n150_sid=\w+ n150_)?scan4 .*\n', '', text, flags=re.M)
        text = text.replace(' v=4 end', ' end').replace(' v=4\n', '\n')
        text = re.sub(r'inventory=\d+ eligible=\d+', f'inventory={512*blocks} eligible={eligible}', text)
        return re.sub(r'zero=\d+ occupied=\d+ unstable=0 unavailable=0 longest=\d+ metadata=\d+',
                      f'zero={clear} occupied={512-clear} unstable=0 unavailable=0 longest={longest} metadata=0', text)

    if 'scan4 ' in route:
        for key in ('guard','same','run','free','span','saved','change','miss','last','tail'):
            pattern=rf'(?<!\S){key}=\d+'
            reject(trace=change(route,pattern,key+'=999999'), raw=change(log,pattern,key+'=999999'))
        reject(trace=re.sub(r'^scan4 .*\n','',route,flags=re.M))
    for counts in ((1,511,512,512), (2,391,7,7), (2,895,512,512)):
        assert validate(main, early, placement(route,*counts), placement(log,*counts)) == state
    for counts in ((1,511,512,7), (1,511,7,7), (1,510,512,512), (2,392,7,7), (2,896,512,512)):
        reject(trace=placement(route,*counts), raw=placement(log,*counts))

    submit = int(re.search(r'submit_us=(\d+)', route)[1])
    selected = int(re.search(r'selected=(\d+)', route)[1])
    for pattern, replacement in (
            ('reserve=released', 'reserve=retained'),
            ('submit_us=[0-9]+', 'submit_us=0'),
            ('index=[0-9]+', 'index=1'),
            ('return_us=[0-9]+', 'return_us=9123456'),
            ('route=exercise_enter', 'route=attach status=-3\nroute=exercise_enter'),
            ('route=exercise_enter', 'route=clone_rollback retained=1\nroute=exercise_enter'),
            ('windows allowed=1 tried=1', 'windows allowed=2 tried=1'),
            ('proof .*\n', ''), ('load=1 ', 'load=2 '), ('restored=7 ', 'restored=6 '),
            ('limit=[0-9]+', f'limit={selected}'), ('limit=[0-9]+', 'limit=512'),
            ('proved_us=[0-9]+', f'proved_us={submit}'), ('proved_us=[0-9]+', 'proved_us=0'),
            ('inventory=[0-9]+', 'inventory=511'), ('eligible=[0-9]+', 'eligible=6'),
            ('zero=[0-9]+', 'zero=6'), ('longest=[0-9]+', 'longest=3'),
            ('metadata=[0-9]+', 'metadata=512'), ('ordinal=1 index=[0-9]+', 'ordinal=1 index=1'),
            ('timing ', 'timing extra=0 '), ('grant ', 'capture read=-1 put=-1 failed_puts=01\ngrant ')):
        reject(trace=change(route, pattern, replacement))
    wrong = re.sub(r'first=\d+ selected=\d+', 'first=1 selected=1', route)
    reject(trace=re.sub(r'index=\d+', 'index=1', wrong))
    reject(report=main.replace('copy_status=8', 'copy_status=9'), trace=route.replace('copy=8/0', 'copy=9/0'))
    reject(report=main.replace('color_fill_result=0', 'color_fill_result=3'), trace=route.replace('fill=8/0', 'fill=8/3'))
    for old, new in (('domain_restored=1', 'domain_restored=0'), ('parked=1', 'parked=0'),
                     ('phase=complete', 'phase=engine_restore'), ('picture=equal', 'picture=not_checked'),
                     ('live_usb=1', 'live_usb=0'), ('sample1_mocs3=00000005', 'sample1_mocs3=00000000'),
                     ('valid_flags=0001ffff', 'valid_flags=00019fff'), ('owner_state=1', 'owner_state=0'),
                     ('format_known=1', 'format_known=0'), ('sample_stability=1', 'sample_stability=2'),
                     ('selected_pat=3', 'selected_pat=1'), ('sample0_l3_pair=00100030', 'sample0_l3_pair=00000000')):
        reject(report=change(main, old, new) if old.startswith('sample') else main.replace(old, new))
    # Keep the timeline otherwise consistent: a long cleanup is legal,
    # whereas the execution proof exactly at the deadline is late.
    start = int(re.search(r'start_us=(\d+)', route)[1])
    elapsed = submit + 120000 - start
    late = re.sub('return_us=[0-9]+', f'return_us={submit+100000}', route)
    late = re.sub('elapsed_us=[0-9]+', f'elapsed_us={elapsed}', late)
    report = re.sub('elapsed_us=[0-9]+', f'elapsed_us={elapsed}', main)
    for delta in (89999, 90000, 90001):
        trace = re.sub('proved_us=[0-9]+', f'proved_us={submit+delta}', late)
        if delta < 90000:
            assert validate(report, early, trace) == state
            reject(report=report, trace=trace, raw=log)
        else:
            reject(report=report, trace=trace)
    return count
