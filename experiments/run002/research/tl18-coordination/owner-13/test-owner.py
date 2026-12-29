#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Model-only regressions. Use a disposable directory and current project parsers."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import runpy
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
assert __debug__
api = runpy.run_path(str(HERE/'review.py'))
secret = 'personal.path+private@example.invalid'
counter = 0


def scene(start, cpu):
    lines = [f'TL18_RUN route={"cpu_bitmap" if cpu else "view"} w=1920 h=1200 count=720 period_us=16667']
    hooks = []
    sizes = {'copy': 1919*1199, 'fill': 256*128, 'batch': 379*32+(1920-37)*48}
    p = 0
    for i in range(720):
        op = ('copy', 'fill', 'copy', 'batch')[i % 4]
        at = start + i*16667
        lines.append(f'TL18_STEP n={i} op={op} pixels={sizes[op]} start_us={at} end_us={at+500}')
        if not cpu:
            p += sizes[op]
        if (i+1) % 120 or i >= 600:
            continue
        n = 0 if cpu else i+1
        t = at + 2000
        us = 420 if n else 0
        hooks += [
            f'TL16 batches=120 return_us={t-20} main_cpu_total_us=10 mode_us=16667 '
            'wake_to_return_us=100/900/950/1000 damage_n=120 damage_to_return95_us=950 gap95_us=16667 '
            'work_us=13000 wait_us=30000 retrace=120 timeout=0 other=0 over=0 long_gaps=0',
            'TL16 queue_total ioctl=0 blt=0 verified_px=0 cpu_px=0 failed=0 upload_B=0 read_B=0 reused_B=0 '
            'scrolls=0 cached_px=0 cpu_scroll_px=0 dropped_scrolls=0',
            f'TL18 frame_total gen=5 client=3 src=7 dst=8 submit={n} complete={n} ctl={n+1} exec={n} verified={n} '
            f'fill={n//4} copy={n//2} batch={n//4} pixels={p} upload_B={n*9216000} read_B={n*9216000} '
            f'commit_B={p*4} requests={n} declined=0 invalid=0 offline=0 failed=0',
            f'TL18 frame_timing sampled={n} total_us={n*us} n={min(n,120)} p50_us={us} p95_us={us} '
            f'p99_us={us} max_us={us}',
            f'TL18 frame_clock at_us={t} angle=90 requests={n} complete={n}',
            f'TL18 frame_layers requests={n} verified={n} pixels={p} gather_B={p*4} complete={n}',
            f'TL18 frame_front at_us={t} epoch=3 angle=90 accepted={i+1} failed=0 empty=0 fallback=0 '
            f'pixels={(i+1)*32} partial={i+1} n=120 first_us={t-119*16667} last_us={t-10} '
            'cost_us=50/100/125 gap_us=16667/16667/16667',
        ]
    lines += ['TL18_DONE app_cpu_us=1300 server_cpu_us=1700 bad_rgb=0 moves=0 scanout=UNMEASURED']
    return '\n'.join(lines)+'\n', ''.join('KERN: app_server '+row+'\n' for row in hooks)


def run(source, work, joined):
    global counter
    module = runpy.run_path(str(source/'tests/run002-tl17/session-test.py'))
    model = module['BUILD']
    records = module['load'](joined)
    ok, fault = next(records)
    assert fault == 0
    failed = next(bundle for bundle, fault in records if fault)
    desktop = work/'Desktop'
    logs = work/'input.log'
    tests = desktop/'N150-MEASURES'
    tests.mkdir(parents=True)
    collection = ['bash', str(HERE/'collect.sh'), '--saved', str(desktop), str(logs)]
    verify = [sys.executable, '-B', str(HERE/'review.py'), '--source', str(source), '--build', model]

    def original(bundle=ok):
        for name, body in zip(api['BOOT'], bundle):
            (logs if name == 'syslog' else desktop/name).write_text(body)
        for f in tests.iterdir():
            f.unlink()
        (tests/'boot.sha256').write_text(''.join(hashlib.sha256((desktop/n).read_bytes()).hexdigest()+'  '+n+'\n'
                                               for n in (api['BOOT'][1],api['BOOT'][0],api['BOOT'][2])))

    def status(cmd, rc):
        global counter
        p = subprocess.run(cmd, capture_output=True, timeout=60, text=True)
        assert p.returncode == rc, (p.returncode, rc, p.stderr)
        assert secret not in p.stdout+p.stderr and '0102030405060708090a0b0c0d0e0f10' not in p.stdout
        counter += 1
        return p.stdout

    def save(rc=0):
        dest = work/f'report {counter}'
        status(collection+[str(dest)], rc)
        assert all(secret.encode() not in f.read_bytes() for f in dest.iterdir())
        return dest

    def review(dest, rc=0, *extra):
        data = status(verify+[str(dest), *extra], rc)
        if rc == 2:
            assert not data
            return
        result = json.loads(data)
        assert result['scope'] == 'MODEL' and result['hardware_verdict'] == 'NOT_DETERMINED'
        return result

    def test(name, data, rc=0):
        (tests/(name+'.txt')).write_text(data)
        (tests/(name+'.rc')).write_text(f'{rc}\n')

    original()
    logs.write_text('USER: '+secret+'\n'+ok[3])
    (desktop/'unrelated.log').write_text(secret)
    (tests/'unexpected.txt').write_text(secret)
    base = save()
    assert review(base, 0, '--raw-log', str(logs))['boot']['counters']['verified'] == 4
    review(base, 1, '--require-receipts')
    status(collection+[str(base)], 2)
    status(verify[:-1]+[model[::-1], str(base)], 2)
    (base/'syslog').write_text('KERN: changed\n')
    review(base, 2)
    original(failed)
    assert review(save(), 1)['boot']['offscreen_BCS0'] == 'FAILED'

    # Desktop has no M2 start hook. Match the exact passive route and bind
    # every transcript to the same build + session before inspecting metrics.
    sid = '0102030405060708090a0b0c0d0e0f10'
    probe = ok[0].split('candidate_telemetry=')[0]
    tag = f'candidate_telemetry=15 build={model} sid={sid}\ncandidate_session_v1={sid}\n'
    ledger = (tag + 'candidate_execution=NOT_RUN\n' + f'candidate_m2_v3=NOT_RUN build={model}\n'
              + f'desktop_profile_v1=active build={model} sid={sid}\n')
    pre = tag + 'candidate_early=NOT_RUN\n'
    early = 'capture_stage=early\nn150_report_exit=0\n'+probe+pre
    run_v1 = (probe+ledger+'capture_stage=final early=recorded session=v1\nn150_report_exit=0\n'
              'candidate_report_exit=0\ncapture=complete\n')
    route = ('format=renku_desktop_1\n'+tag+''.join(f'route={x} status=0\n' for x in api['DESKTOP_STAGES'])
             +'route_capture=complete\nroute_context=end\n')
    record = lambda x: f'KERN: n150_sid={sid} n150_route stage={x} status=0 end\n'
    rows = ''.join(record(x) for x in api['DESKTOP_STAGES'])
    ready = [run_v1, early, route, rows]
    original(ready)
    (tests/'boot.sha256').unlink()
    tests.rmdir()
    status(collection+['--prepare'], 0)
    status(collection+['--prepare'], 2)
    passed = review(save(), 0, '--raw-log', str(logs))['boot']
    assert passed['probe']['inventory'] == 'MODEL_SHORT'
    assert review(save(), 1, '--require-suite')['suite_missing']
    assert passed['authorities']['media'] == passed['authorities']['iris'] == 'NOT_OBSERVED'
    iris = 'KERN: N150_IRIS authority=absent delegated=0\n'
    absent = 'KERN: N150_MEDIA authority=absent delegated=0 profiles=0\n'
    media_ref = '2026-12-29 10:11:12 KERN: N150_MEDIA authority=ready reference_profiles=1536 delegated=0\n'
    def at_start(body):
        return rows.replace(record('desktop_start'), body+record('desktop_start'))
    logs.write_text(at_start(iris+absent))
    both = save()
    auth = review(both, 0, '--raw-log', str(logs))['boot']['authorities']
    assert auth == dict(iris='ABSENT', media='ABSENT', reference_profiles=0,
                        delegated_at_reservation=0, client_authorized=None)
    logs.write_text(at_start(media_ref))
    review(both, 2, '--raw-log', str(logs))
    for mask in (8, 16, 32, 64, 96, 1536, 1656):
        logs.write_text(at_start(iris+media_ref.replace('1536', str(mask))))
        auth = review(save())['boot']['authorities']
        assert auth['media']=='REFERENCE_READY' and auth['reference_profiles']==mask
        assert auth['client_authorized'] is None and auth['delegated_at_reservation']==0
    for body in (iris+iris, absent+iris, absent+media_ref, media_ref*2,
                 *(media_ref.replace('1536', mask) for mask in ('1', '128', '256', '512', '1024'))):
        logs.write_text(at_start(body))
        review(save(), 2)
    for body in (iris+rows, rows+absent):
        logs.write_text(body)
        review(save(), 2)
    for body in (iris.replace('KERN:', 'USER:'), iris.replace('absent','ready'),
                 absent.replace('delegated=0','delegated=1'), media_ref.replace('1536','0'),
                 media_ref.rstrip()+' client='+secret+'\n'):
        logs.write_text(at_start(body))
        review(save(1), 2)
    logs.write_text(rows)
    print('PASS startup ordering, reference masks, absent and unobserved, no client grant')
    # A complete marker for the wrong session cannot bind saved measurements.
    test("mesa-loader", api['LOAD']['mesa-loader'] + '\n')
    (tests/'boot.sha256').write_text('0'*64 + '  '+api['BOOT'][0]+'\n')
    review(save(1), 2)
    status(collection+['--snapshot', 'qual-ip.before'], 2)
    # Exercise the actual N150 v5 probe schema, including an active
    # remapper. A snapshot grants neither exclusive DMA nor GPU success.
    inventory = [
        'RENKU-N150 RUN002 read-only report v5',
        'efi_boot_inventory=valid records=26 bytes=4096 authority=none', api['BOARD'],
        'dmar=confirmed source=ACPICA stage=parsed status=0',
        'table_bytes=136 revision=2 flags=05 header_checksum=2d',
        'DRHD=2 RMRR=1 address_bits=39',
        'firmware_scope_0000_00_02_0=confirmed source=DMAR (not an OS attachment)',
        'drhd[0]: segment=0 endpoint=1 include_all=0 vtd_sample=confirmed VER=00000010 GSTS=80000000',
        'drhd[1]: segment=0 endpoint=0 include_all=1 vtd_sample=confirmed VER=00000010 GSTS=00000000',
        'vtd_snapshot=confirmed identity_dma_candidate=rejected',
        'boot_layout=confirmed boot_area=confirmed stride=4800 active_scanout=confirmed',
        'protected_dma_ranges=unknown dma_owner=unknown ggtt_owner=unknown bcs_owner=unknown bcs_context_46d4=unknown',
        'ggtt_scanout_sample=no_identity_snapshot_or_scanout table_kib=0 pages=0 runs=0 (not ownership)',
        'native_pin_selftest=1 display_owner_module=1 display_owner_state=1 (no GPU DMA)',
        'probe_only submission_enabled=0 see_candidate_execution=1 blocker_code=6']
    full = '\n'.join(inventory)+'\n'
    synth = 'c5d6e7f8'*5
    def physical(text):
        original([row.replace(probe, text).replace(model, synth) for row in ready])
        return verify[:-1]+[synth, str(save())]
    nominal = json.loads(status(physical(full), 0))
    assert nominal['boot']['probe']['translation_candidate'] == 'rejected'
    assert nominal['physical_acceptance'] == 'UNVERIFIED'
    status(physical(probe), 2)
    for old, new in (('stride=4800', 'stride=7680'), ('GSTS=80000000','GSTS=00000000'),
                     ('DRHD=2', 'DRHD=3'), ('blocker_code=6','blocker_code=5'),
                     ('dma_owner=unknown', 'dma_owner=confirmed')):
        status(physical(full.replace(old, new)), 2)
    assert 'probe' in json.loads(status(physical(full.replace('pin_selftest=1','pin_selftest=2')), 1))['issues']
    original(ready)
    assert passed['M2'] == 'NOT_RUN' and passed['route_complete'] and len(passed['desktop_route']) == 6
    logs.write_text(rows + record('desktop_bind') + 'KERN: tl17_owner audits=17 inclusive_us=333\n')
    assert review(save(), 0, '--raw-log', str(logs))['boot'] == passed
    for i, bad in [
            (0, run_v1.replace('candidate_execution=NOT_RUN', 'candidate_execution=HARDWARE_PASSED')),
            (0, run_v1.replace('candidate_m2_v3=NOT_RUN', 'candidate_m2_v3=valid')),
            (0, run_v1.replace('desktop_profile_v1=active', 'desktop_profile_v1=missing')),
            (1, early.replace(model, model[::-1])),
            (2, route.replace('route=desktop_bind status=0\n', '')),
            (2, route.replace(sid, '5'*32)),
            (3, rows.replace(record('desktop_bind'), '')),
            (3, rows.replace(sid, '5'*32, 1)),
            (3, record('owner_module')+rows),
            (3, rows.replace('status=0', 'status=-1', 1)),
            (3, rows+record('desktop_bind').replace('status=0', 'status=-1')),
            (3, rows+'KERN: tl17_scope begin build='+model+' session='+sid+'\n')]:
        changed = list(ready)
        changed[i] = bad
        original(changed)
        review(save(), 2)
    incomplete = route.replace('route=desktop_bind status=0\n', '').replace('capture=complete', 'capture=incomplete')
    without_bind = rows.replace(record('desktop_bind'), '')
    original([run_v1, early, incomplete, without_bind])
    assert review(save(), 1)['issues'] == ['boot']
    original([run_v1, early, incomplete, rows])
    assert not review(save(), 1)['boot']['route_complete']
    old = api['PRE_DESKTOP']
    original([(probe+tag+'candidate_report=INVALID reason=incomplete field=platform\n'
               'capture_stage=final early=unavailable session=v1\nn150_report_exit=0\n'
               'candidate_report_exit=2\ncapture=failed\n').replace(model, old),
              early.replace(model, old),
              'format=renku_route_3\nscope=observations_only\nroute_capture=incomplete\nroute_context=end\n', rows])
    result = json.loads(status(verify[:-1]+[old, str(save())], 1))
    assert result['boot']['profile'] == 'desktop-136' and result['issues'] == ['boot']
    # Check the shipped passive hook with fake binaries and a fake syslog.
    hook = (source/'experiments/run002/kernel/live-capture-bcs0.sh').read_text()
    if 'format=renku_desktop_1' in hook:
        staging = work/'host-fixture'
        staging.mkdir()
        def fake(name, body):
            path = staging/name
            path.write_text('#!/bin/sh\nset -eu\n'+body+'\n')
            path.chmod(0o700)
        fake('n150-report', "cat <<'EOF'\n"+probe+'EOF')
        fake('n150-candidate-report', '[ "$N150_CAPTURE_DESKTOP:$N150_EARLY_FD" = 1:3 ]\n'
             "cat >&3 <<'EOF'\n"+pre+"EOF\ncat <<'EOF'\n"+ledger+'EOF')
        fake('n150_desktop_run', 'exit 1')
        fake('finddir', 'pwd')
        hook = hook.replace('/boot/home/Desktop', str(desktop)).replace('/system/bin/', str(staging)+'/')
        for fixture, rc in ((rows, 0), (without_bind, 1), (rows.replace('status=0', 'status=-2', 1), 1)):
            for name in api['BOOT'][:3]:
                (desktop/name).unlink()
            (staging/'syslog').write_text(fixture)
            logs.write_text(fixture)
            subprocess.run(['/bin/sh'], cwd=staging, text=True, timeout=15, check=True,
                           input='sleep(){ :; }\n'+hook+'\nwait\n')
            result = review(save(), rc, '--raw-log', str(logs))
            assert result['boot']['route_complete'] == (rc == 0)
        print('PASS desktop Live hook with fake report, ledger, syslog, clone and error')
    print('PASS desktop-v1 status sequence + old incomplete report + historical M2 handling')
    original(ready)
    for name in ('cpu-full', 'view-full'):
        text, markers = scene(1_000_000 if name == 'cpu-full' else 20_000_000, name == 'cpu-full')
        test(name, text)
        with logs.open('a') as f:
            f.write(markers)
    rgb = runpy.run_path(str(source/'experiments/run002/app_server/view-report.py'))['RGB']
    test('view-check', rgb+'\nTL18_VIEW_TIMES screen=1920x1200 sync_us='+'1/'*15+'1 read_us='+'2/'*16+'2\n')
    for key, value in api['LOAD'].items():
        test(key, value+'\n')
    test('mesa-sw', 'PASS adapter=softpipe '+api['DRAW']+' rcs_receipts=NOT_RUN scanout=NOT_RUN\n')
    test('mesa-compute-sw', '\n'.join(api['XOR'])+'\nPASS adapter=softpipe '+api['COMPUTE']
         +' rcs_receipts=NOT_RUN scanout=NOT_RUN\n')
    video = ('N150_WINDOW result=0 frames=240 VA_bytes=752025600 GL_bytes=497664000 bitmap_bytes=498124800 '
             'VA_reads=240 VA_read_bytes=752025600 VA_upload_bytes=497664000 new_pairs=1 updated_pairs=239 scanout=UNTESTED\n')
    close = 'N150_MEDIAKIT source=private-va frames=246 ram_bytes=0 close=OK\n'
    video += close
    for label in api['MEDIA']:
        test(label, 'warning '+secret+'\n'+video)
    sample = logs.read_text()
    assert review(save(), 1, '--require-composition')['issues'] == ['composition']
    start = 'KERN: app_server TL18 compose_start verified=1 enabled=1\n'
    proof = ('KERN: app_server TL18 compose_probe angle=90 epoch=3 gen=5 client=3 '
             'completed=1 verified_px=256 restored_B=1024 panel_B=0\n')
    late = ('KERN: app_server TL18 compose_wait angle=0 epoch=2 gen=5 client=3 '
            'completed=1 offscreen_px=256 back_B=0 panel_B=0\n' + start
            + 'KERN: app_server TL18 compose_turn angle=90 epoch=3 gen=5 client=3 completed=2\n')
    fallback = 'KERN: app_server TL18 compose_cpu stream_lost=1\n'
    def activate(body):
        logs.write_text(sample.replace(rows, rows+body))
    for marker in (proof.replace('gen=5', 'gen=4') + start, proof+start+fallback, late.replace('epoch=3', 'epoch=2')):
        activate(marker)
        assert 'composition' in review(save(), 1, '--require-composition')['issues']
    activate(late)
    assert review(save(), 0, '--require-composition')['activation']['matched_sequence']
    activate(proof+start)
    result = review(save(), 0, '--require-receipts', '--require-composition')
    assert result['pairs']['full']['matched_composition']
    assert result['pairs']['full']['view_server']['frame_control']['verified'] == 480
    assert result['pairs']['full']['front']['layers_delta']['verified'] == 480
    assert result['measured']['view-full']['sync_us']['p95'] == 500
    assert result['measured']['view-check']['read_us']['p50'] == 2
    assert len(api['MEDIA']) == 15 and all(result['measured'][n]['VCS'] == 'NOT_VERIFIED' for n in api['MEDIA'])
    original()
    test('h264-60', video*2)
    seen = review(save())['measured']['h264-60']
    assert seen['source'] == 'DIRECT_COUNTERS' and seen['window_sessions'] == 2
    assert seen['frames'] == 480 and seen['decoded_by_client'] == 492
    assert seen['bview_sessions']==[]
    view = ('N150_BVIEW published=240 retained=30 source_px=100000000 n=120 '
            'publish_p95_us=512 publish_p99_us=817 scanout=UNTESTED\n')
    original(ready)
    logs.write_text(at_start(media_ref))
    test('h264-60', view+video+view.replace('817','1000')+video)
    seen = review(save())['measured']['h264-60']
    assert seen['source']=='DIRECT_COUNTERS' and seen['VCS']=='NOT_VERIFIED'
    assert [s['publish_p99_us'] for s in seen['bview_sessions']]==[817, 1000]
    assert seen['bview_sessions'][0]['retained']==30 and seen['bview_sessions'][0]['source_px']==100000000
    logs.write_text(at_start(iris+absent))
    assert review(save(), 1)['issues']==['media-authority-absent']
    original()
    for attempt in (view+view+video, video+view, view+close, view+video+video,
                    *(view.replace(old, new)+video for old, new in [
                        ('published=240','published=239'),('published=240','published=241'),
                        ('retained=30','retained=239'),('source_px=100000000','source_px=600'),
                        ('source_px=100000000','source_px=130000000'),('n=120','n=121'),
                        ('n=120','n=0'),('n=120','n=1'),('817','511'),('817','18446744073709551616')])):
        test('h264-60', attempt)
        review(save(), 2)
    for malformed in (view.replace('UNTESTED','PASS'), view.rstrip()+' '+secret+'\n'):
        test('h264-60', malformed+video)
        review(save(1), 2)
    print('PASS per-worker BView timing, redaction, repeated sessions, legacy and corrupt counters')
    for attempt in (video.replace('new_pairs=1', 'new_pairs=2'), video.replace('reads=240','reads=239'),
                    video.replace('frames=246','frames=238'), video.replace('GL_bytes=497664000', 'GL_bytes=10'),
                    video.replace('ram_bytes=0', 'ram_bytes=8'), video.replace('bitmap_bytes=498124800', 'bitmap_bytes=1')):
        test('h264-60', attempt)
        review(save(), 2)
    for text,kind in [('', 'UNKNOWN'), ('warning '+secret+'\n','UNKNOWN'),
                      (video.partition('\n')[0]+'\n', 'WINDOW_COUNTERS_ONLY'),
                      (close, 'METADATA_ONLY'), (close.replace('ram_bytes=0','ram_bytes=1024'), 'PRIVATE_VA_RAM'),
                      (video.replace('close=OK', 'close=FAIL'), 'WORKER_FAILED'),
                      (video+'N150_MEDIAKIT source=cpu reason=unsupported-format codec=h264\n','CPU_FALLBACK')]:
        test('h264-60', text)
        assert review(save(),1)['measured']['h264-60']['source'] == kind
    # Negotiation failure before receiving a packet can produce both an
    # unsuccessful private close and a normal CPU playback with exit 0.
    zero = ('N150_WINDOW result=1 frames=0 VA_bytes=0 GL_bytes=0 bitmap_bytes=0 VA_reads=0 '
            'VA_read_bytes=0 VA_upload_bytes=0 new_pairs=0 updated_pairs=0 scanout=UNTESTED\n'
            'N150_MEDIAKIT source=private-va frames=0 ram_bytes=0 close=FAIL\n'
            'N150_MEDIAKIT source=cpu reason=direct-unavailable codec=hevc\n')
    empty_view = ('N150_BVIEW published=0 retained=0 source_px=0 n=0 '
                  'publish_p95_us=0 publish_p99_us=0 scanout=UNTESTED\n')
    test('h264-60', empty_view+zero)
    seen = review(save(),1)['measured']['h264-60']
    assert seen['source'] == 'CPU_FALLBACK' and seen['failed_closes'] == seen['failed_workers'] == 1
    original()
    test('av1-60', 'N150_MEDIAKIT source=cpu reason=direct-unavailable codec=av1\n')
    test('iris-draw', 'UNSUPPORTED stage=egl-load\n', 77)
    assert set(review(save(), 1)['issues']) == {'av1-60', 'iris-draw'}
    test('iris-draw', 'PASS adapter=softpipe '+api['DRAW']+' rcs_receipts=NOT_RUN scanout=NOT_RUN\n')
    review(save(), 2)

    original()
    draw = ''.join(f'IRIS_RCS_FRAME={i+1} completed={i%16+1} submitted={i%16+1} '
                   f'pixels={(1024, 1280, 1152, 1024)[i%16//4]}\n' for i in range(32))
    test('iris-draw', draw+'PASS adapter=iris-46d4 '+api['DRAW']+' rcs_receipts=32 scanout=NOT_RUN\n')
    compute = ''.join(row+'\nIRIS_RCS_COMPUTE new_requests=2 completed=2\n' for row in api['XOR'])
    test('iris-compute', compute+'PASS adapter=iris-46d4 '+api['COMPUTE']+' rcs_receipts=2 scanout=NOT_RUN\n')
    original(ready)
    logs.write_text(at_start(iris+absent))
    test('iris-compute', compute+'PASS adapter=iris-46d4 '+api['COMPUTE']+' rcs_receipts=2 scanout=NOT_RUN\n')
    assert review(save(), 1)['issues']==['iris-authority-absent']
    original()
    test('iris-draw', draw+'PASS adapter=iris-46d4 '+api['DRAW']+' rcs_receipts=32 scanout=NOT_RUN\n')
    test('iris-compute', compute+'PASS adapter=iris-46d4 '+api['COMPUTE']+' rcs_receipts=2 scanout=NOT_RUN\n')
    def job(name, signal):
        return (f'N150_REQ {name} 2 0 64 0xc1801 3 1 0\n'
                'N150_INPUT 1 4096 0x1000 0\nN150_INPUT 2 4096 0x2000 0\nN150_INPUT 3 4096 0x3000 1\n'
                'N150_BO 1 0x1000 0xd8\nN150_BO 2 0x2000 0xdc\nN150_BO 3 0x3000 0xdc\n'
                f'N150_SYNC {signal} 2\nN150_SCRATCH 2 0x2080\nN150_FINE 3 0x3008 1\nN150_END\n')
    trace = work/'private-trace'
    pair = job('render', 1)+job('compute', 2)
    trace.write_text(pair*2)
    capture = save()
    assert review(capture, 0, '--compute-trace', str(trace))['measured']['iris-compute']['metadata_pairs'] == 2
    trace.write_text(pair)
    review(capture, 2, '--compute-trace', str(trace))

    original()
    log = logs.read_text()
    def snap(n, t, extra):
        src = (33 << 32) + 0xfffffffe
        return (f'KERN: app_server TL18 frame_total gen=81 client=33 src={src} dst={src+1} '
                f'submit={n} complete={n} ctl={n+extra+1} exec={n} verified={n} fill={n} copy=0 batch=0 '
                f'pixels={n*12} upload_B={n*9216000} read_B={n*9216000} commit_B={48*n} '
                f'requests={n+3} declined=3 invalid=0 offline=3 failed=0\n'
                f'KERN: app_server TL18 frame_clock at_us={t} angle=90 requests={n+3} complete={n}\n')
    for engine, (op, _, row) in runpy.run_path(str(source/'experiments/run002/media/check-vcs-idr.py'))['OPERATIONS'].items():
        original()
        binding = ' gen=81 client=33 completed_before=66\n'
        before = log+snap(50, 1000000, 0)
        after = before+'KERN: '+row.decode()+binding+snap(100, 1100000, 1)
        logs.write_text(after)
        label = 'qual-'+engine
        test(label, f'TL18_QUAL op={op} ok=1 completed=66 elapsed_us=4030'+binding)
        for suffix, data in [('before', before), ('after', after)]:
            logs.write_text(data)
            status(collection+['--snapshot', label+'.'+suffix], 0)
            status(collection+['--snapshot', label+'.'+suffix], 2)
            assert (tests/(label+'.'+suffix)).read_text() == data
        assert review(save())['measured'][label]['capture'] == 'consistent'
        (tests/(label+'.after')).write_text(after.replace('completed_before=66', 'completed_before=65'))
        review(save(), 2)

    original()
    for line in ['KERN: app_server TL18 frame_total '+secret, 'KERN: N150_SESSION_REFUSED', 'KERN: DMAR FAULT',
                 'KERN: n150_render: final drain incomplete, device resources retained',
                 'USER: N150_VCS_IP fake', 'Last message repeated 5 times', 'KERN: <DROP>']:
        logs.write_text(ok[3]+line+'\n')
        review(save(1), 2)
    original()
    logs.write_text(ok[3][:-1])
    save(1)
    original()
    (tests/'view-full.txt').symlink_to(logs)
    save(1)
    original()
    logs.write_bytes(ok[3].encode()+b'\0\n')
    save(1)
    original()
    reports = save()
    (reports/'unexpected.txt').write_text(secret)
    review(reports, 2)
    print(f'PASS owner collection, {counter} CLI checks, BCS model, CPU/desktop, 3 engine records, 15 labelled '
          'video reports, redaction and refusal tests. GPU=NOT_RUN')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('source', type=Path)
    cli.add_argument('--joined-log', type=Path)
    args = cli.parse_args()
    source = args.source.resolve()
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        joined = args.joined_log.resolve() if args.joined_log else root/'joined.log'
        os.chdir(source)
        if not args.joined_log:
            with joined.open('wb') as f:
                subprocess.run(['bash', 'tests/run002-m2-live/check.sh', '--joined'],
                               check=True, stdout=f, stderr=subprocess.STDOUT)
        run(source, root, joined)
