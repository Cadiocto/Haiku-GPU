#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Summarize measured frame timing in one verified N150-Results.zip."""
import argparse
from itertools import groupby
import json
from pathlib import Path
import runpy
import struct
import sys
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
SUITE = runpy.run_path(str(HERE/'review-suite.py'))
CAD = runpy.run_path(str(ROOT/'app_server/review-cadence.py'))
DESK = runpy.run_path(str(ROOT/'app_server/compare-desktop.py'))
PLAYER = runpy.run_path(str(ROOT/'integration/review-av.py'))['playback']
require = SUITE['require']


def measured(pairs, late):
    """IDs count observations (not frame labels). A missing interval breaks a run."""
    items = list(pairs)
    values = [value for _, value in items]
    missed = [(key, value) for key, value in items if late(value)]
    longest = total = 0
    worst = None
    for _, series in groupby(enumerate(missed), key=lambda item: item[1][0]-item[0]):
        run = [pair for _, pair in series]
        total += 1
        if len(run) > longest:
            longest = len(run)
            worst = [run[0][0], run[-1][0]]
    return dict(us=PLAYER.stats(values), late=len(missed), runs=total, longest=longest,
                longest_range=worst, fraction=len(missed)/len(values) if values else None)


def phase(steps, period):
    durations = [(s['n'], s['end_us']-s['start_us']) for s in steps]
    gaps = [(b['n'], b['end_us']-a['end_us']) for a, b in zip(steps, steps[1:])]
    elapsed = steps[-1]['end_us']-steps[0]['start_us']
    return dict(start_us=steps[0]['start_us'], end_us=steps[-1]['end_us'], span_us=elapsed,
                sync=measured(durations, lambda t: t > period),
                gaps=measured(gaps, lambda t: 2*t > 3*period),
                op_us={kind: PLAYER.stats([t for (_, t), s in zip(durations, steps) if s['op'] == kind])
                       for kind in ('copy', 'fill', 'batch')})


def command(files, route, rich):
    name = 'server.log' if route == 'view' else 'cpu.log'
    steps, source = DESK['run'](files[name].decode(), route)
    period = source['period_us']
    warm, steady = phase(steps[:32], period), phase(steps[32:], period)
    # The first gap after warm-up straddles both phases and is in neither.
    border = steps[32]['end_us']-steps[31]['end_us']
    require(len(steps) == 480 and source['over_period'] == warm['sync']['late']+steady['sync']['late']
            and rich['late_gaps'] == warm['gaps']['late']+steady['gaps']['late']+int(2*border > 3*period),
            'phase totals disagree')
    for block, key in ((warm, 'first_32_us'), (steady, 'steady_448_us')):
        require([block['sync']['us'][k] for k in ('p50','p95','p99','max')] == rich[key],
                'step ranks disagree')
    return dict(period_us=period, warm=warm, steady=steady, boundary_gap_us=border,
                steady_minute=steady['span_us'] >= 60000000,
                app_cpu_pct_one_core=source['app_cpu_pct_one_core'],
                server_cpu_pct_one_core=source['server_cpu_pct_one_core'])


def store_series(rows, start, end, mode):
    """Apply only after review-cadence checks the complete snapshot chain."""
    tag = CAD['FRAME']
    relevant = [s[len(tag):] for s in rows if s.startswith((tag+'front ', tag+'mode ', tag+'intervals '))]
    windows, samples, duplicates = [], {}, 0
    for row in relevant:
        if row.startswith('front '):
            windows.append([])
        require(windows, 'orphan CPU store')
        windows[-1].append(row)
    for window in windows:
        at = int(window[0].split()[1].split('=')[1])
        if not start <= at <= end:
            continue
        epoch, seq, _, _, _, _, _, count, stamp, _, _, h, v, khz, gaps = CAD['front_window'](
            iter(window), at, mode['angle'])
        require(epoch == mode['epoch'] and [h,v] == mode['totals'] and khz == mode['pixel_kHz'],
                'mode changed')
        for index in range(count):
            if index:
                stamp += gaps[index-1]
            if start <= stamp <= end:
                key = seq-count+index+1
                require(samples.get(key, stamp) == stamp, 'replaced CPU store')
                duplicates += int(key in samples)
                samples[key] = stamp
    # Sorting observed sequence IDs avoids allocating space for missing IDs.
    keys = sorted(samples)
    if not keys:
        return dict(status='NOT_OBSERVED')
    require(all(samples[b] >= samples[a] for a, b in zip(keys, keys[1:])), 'backward CPU stores')
    gaps = [(b, samples[b]-samples[a]) for a, b in zip(keys, keys[1:]) if b == a+1]
    expected = keys[-1]-keys[0]
    complete = expected == len(gaps)
    return dict(status='CPU_ROTATED_STORES', first_seq=keys[0], last_seq=keys[-1],
                first_us=samples[keys[0]], last_us=samples[keys[-1]], observed=len(keys),
                duplicate_observations=duplicates, missing_observations=expected+1-len(keys),
                unobserved_intervals=expected-len(gaps), between_endpoints=expected,
                coverage=len(gaps)/expected if expected else None,
                continuous_minute=complete and samples[keys[-1]]-samples[keys[0]] >= 60000000,
                gaps=measured(gaps, lambda t: 2*t > 3*mode['period_us']))


def player(files, key, report):
    record = report.get(key)
    if not record or record['state'] != 'RECORDED':
        return dict(status='NOT_OBSERVED' if not record else 'BLOCKED',
                    phase=record.get('phase') if record else None)
    vld = key == 'avc60'
    name = {'audio24': 'av24.log', 'audio30': 'av30.log', 'audio60': 'av60.log', 'avc60': 'vld60.log'}[key]
    fields = PLAYER.EVENTS | ({'VLD_OPEN','VLD_FRAME','VLD_CLOSE'} if vld else set())
    traces = PLAYER.traces(files[name].decode(errors='replace').splitlines(), 65536, events=fields)
    rows = traces[record['pid'], record['controller']]
    start, = (r.pts for r in rows if r.type == 'RATE_START')
    views = [r for r in rows if r.type == 'VIEW_SYNC' and start <= r.pts < start+60000000]
    fps, verified, analysis = record['fps'], record['metrics'], record['analysis']
    # Compare rational periods directly. A 60 Hz source does not have a
    # constant rounded duration of 16667 us in the player's PTS domain.
    offsets = measured(enumerate(max(0, v.observed-v.pts) for v in views),
                       lambda t: t*fps >= 1000000)
    gaps = measured(enumerate((b.observed-a.observed for a, b in zip(views, views[1:])), 1),
                    lambda t: t*fps > 1500000)
    require(len(views) == verified['views'] and verified['window_us'] == 60000000
            and offsets['late'] == verified['late_syncs'] and offsets['longest'] == verified['longest_late_sync_run']
            and offsets['us']['max'] == analysis['max_sync_late_us']
            and gaps['late'] == verified['long_intervals'] and gaps['longest'] == verified['longest_run'],
            'player cadence disagreement')
    return dict(status='VIEW_SYNC', fps=fps, decode=record['decode'], warmup_us=verified['warmup_us'],
                span_us=verified['window_us'], frames=analysis['frames'], offset=offsets, gaps=gaps,
                av=analysis['av'], av_at_sync=analysis['av_at_sync'], repeated_ids=verified['repeated_ids'],
                player_milli_cores=verified['player_milli_cores'], audio_misses=verified['audio_misses'],
                worker_frames=record.get('worker', {}).get('frames'))


def analyze(path, source):
    review = SUITE['review'](path, source)
    require(review['status'] == 'CONSISTENT' and review.get('result_index') and '2D' in review['evidence'],
            'incomplete or inconsistent suite, inspect review-suite.py')
    files, digest = SUITE['read_zip'](path)
    require(digest == review['archive_sha256'], 'archive changed during review')
    cadence = review['cadence']
    result = dict(source=source, archive_sha256=digest, scope='ARCHIVE_TIMING_ONLY', hardware_verdict=None,
                  scanout='UNMEASURED', refresh='UNMEASURED', input_latency='UNMEASURED',
                  speaker='UNMEASURED', panel_drops=None, mode=cadence['mode'], sync={},
                  stores=dict(status='NOT_OBSERVED'), reported=review['reported'])
    if cadence['sync']['status'] == 'SYNC_RETURNS':
        result['sync'] = {route: command(files, route, cadence['sync'][route]) for route in ('cpu_bitmap','view')}
        if cadence['delivery']['status'] == 'CPU_ROTATED_STORES':
            steady = result['sync']['view']['steady']
            result['stores'] = store_series(CAD['rows'](files, 'desktop.log'), steady['start_us'],
                                             steady['end_us'], result['mode'])
            result['all_app_server'] = cadence['delivery']['app_server']
    result['players'] = {key: player(files, key, review) for key in ('audio24', 'audio30', 'audio60', 'avc60')}
    result['status'] = 'RECORDED' if result['sync'] or any(p['status'] == 'VIEW_SYNC'
                                  for p in result['players'].values()) else 'NOT_OBSERVED'
    return result


def owner(result):
    rows = ['# N150 · ритм обработки кадров', '', 'Сборка `'+result['source']+'`',
            '', 'SHA-256 архива `'+result['archive_sha256']+'`', '',
            'Фактическая частота, показ на панели, задержка ввода и звук на динамике не измерены.']
    if result['mode']['status'] == 'NOMINAL':
        m = result['mode']
        rows += ['', f"Номинальный режим {m['nominal_mHz']/1000:.3f} Гц, период {m['period_us']} мкс, "
                 f"поворот {m['angle']}°."]

    def table():
        rows.extend(['', '| Измерение | p50 / p95 / p99 / макс., мкс | Поздние / всего | Доля | Серий | Длиннейшая |',
                     '| --- | ---: | ---: | ---: | ---: | ---: |'])

    def row(name, value):
        x = value['us']
        if x['n']:
            vals = '/'.join(str(x[k]) for k in ('p50','p95','p99','max'))
            rows.append(f"| {name} | {vals} | {value['late']}/{x['n']} | {value['fraction']:.2%} "
                        f"| {value['runs']} | {value['longest']} |")

    rows += ['', '## Окно 960×640', '',
             'Шаг опоздал, если работа до Sync длилась дольше периода режима. '
             'Длинный интервал превышает полтора периода. Прогрев занимает первые 32 шага.']
    if result['sync']:
        table()
        for route, label in [('cpu_bitmap', 'CPU'), ('view', 'BView')]:
            data = result['sync'][route]
            row(label+' · прогрев', data['warm']['sync'])
            row(label+' · после прогрева', data['steady']['sync'])
            row(label+' · интервалы после прогрева', data['steady']['gaps'])
        view = result['sync']['view']
        rows += ['', f"После прогрева BView наблюдался {view['steady']['span_us']/1e6:.3f} с. "
                 'CPU и BView измерены в одном Live. Сравнение с установленным RC2 не проводилось.']
    else:
        rows += ['', 'Нет проверенного ряда шагов Sync.']
    stores = result['stores']
    if stores['status'] == 'CPU_ROTATED_STORES':
        rows += ['', '## Переносы CPU с поворотом', '',
                 f"В интервале после прогрева между первой и последней метками восстановлено "
                 f"{stores['gaps']['us']['n']} из {stores['between_endpoints']} интервалов. "
                 'Разрыв наблюдения прерывает серию. Установить потери показа на панели по нему нельзя.']
        table()
        row('Весь рабочий стол', stores['gaps'])
        a = result['all_app_server']
        rows += ['', f"Во всех снимках app_server в окне BView, включая прогрев, зафиксировано "
                 f"{a['completed']} завершений из {a['requests']} запросов и {a['declined']} отказов. "
                 f"Передано {a['upload_B']} байт, прочитано {a['read_B']} байт. "
                 'Доля завершённых запросов не характеризует долю всех пикселей, отрисованных GPU.']
    else:
        rows += ['', 'Нет проверенных меток переноса с поворотом после прогрева.']
    rows += ['', '## Минутные отрезки MediaPlayer', '',
             'Поздним считается возврат Sync на период ролика или больше после PTS. '
             'Учитываются метки кадров в окне воспроизведения.']
    for key, name in [('audio24','CPU 24'), ('audio30','CPU 30'), ('audio60','CPU 60'), ('avc60','AVC 60')]:
        p = result['players'][key]
        rows += ['', f'### {name}']
        if p['status'] != 'VIEW_SYNC':
            rows += ['', 'Нет полной записи. '+str(p.get('phase') or p['status'])]
            continue
        table()
        row('Опоздание Sync', p['offset'])
        row('Интервал Sync', p['gaps'])
        f = p['frames']
        if f['status'] == 'COUNTED':
            rows += ['', f"Нет меток {f['missing_ids']} из {f['expected']} ({f['missing_fraction']:.2%}). "
                     f"Самый длинный пропуск составляет {f['longest_missing_run']} кадров. "
                     f"Соседних повторов метки {p['repeated_ids']}."]
        else:
            rows += ['', 'Положение первого кадра или порядок меток не установлены. Доля пропусков неизвестна.']
        av = p['av']
        delta = 'не определён' if av['drift_us'] is None else str(av['drift_us'])+' мкс'
        rows += ['', f"Расхождение метки видео и PCM на PTS в {av['pairs']} парах, мкс. "
                 f"p95 {av['abs_p95_us']}, максимум {av['abs_max_us']}. Дрейф {delta}."]
    return '\n'.join(rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('--build', required=True, help='expected 40-digit source revision')
    parser.add_argument('--json', action='store_true', help='include per-operation ranks and measurement scope')
    args = parser.parse_args()
    try:
        report = analyze(args.archive, args.build)
    except (OSError, ValueError, zipfile.BadZipFile, struct.error, EOFError, NotImplementedError) as exc:
        print(json.dumps(dict(status='REJECTED', hardware_verdict=None, error=str(exc)), ensure_ascii=False))
        return 2
    print(json.dumps(report, indent=2, sort_keys=True) if args.json else owner(report))
    return 0 if report['status'] == 'RECORDED' else 1


if __name__ == '__main__':
    sys.exit(main())
