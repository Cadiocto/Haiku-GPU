#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Relocate the two Live scripts into a disposable Linux tree. No GPU or Haiku."""
import os
from pathlib import Path
import runpy
import shutil
import subprocess as sp
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2] / 'experiments/run002'
APP = ROOT / 'app_server'
VIDEO = ROOT / 'research/tl18-coordination/video-139/run.sh'
BUILD = '0123456789abcdef0123456789abcdef01234567'
SID = '123456789abcdef0abcdef0123456789'
STAGES = 'owner_module pci_reserve n150_open attach desktop_start desktop_bind'.split()
VIEW = runpy.run_path(str(APP / 'view-report.py'))['RGB']
TIMES = ('TL18_VIEW_TIMES screen=1920x1200 sync_us=' + '/'.join(['21']*16)
         + ' read_us=' + '/'.join(['57']*17))
runpy.run_path(str(APP / 'view-report.py'))['parse'](VIEW+'\n'+TIMES+'\n')

# Use the production benchmark writer and the actual report executable.
SAMPLES = r'''
#include "N150DesktopRun.h"
int main(int argc,char** argv) {
    if (argc!=2) return 2;
    n150_run::Sample points[480];
    for (int i=0;i<480;++i) {
        const int64_t t=5000+i*16667;
        points[i]={t,t+100+i%37};
    }
    n150_run::report(n150_run::Scene(true),!strcmp(argv[1],"cpu"),480,16667,
        points,{10,20},{1500010,2500020},0,480);
}
'''

# These programs only produce process output and append modeled syslog rows.
# The reader, boot gate, join of counters/IDs, metrics and archive are real.
MODEL = r'''#!/bin/bash
set -eu
printf '%s\n' "$*" >>"$LAB/commands"
kernel() { printf '2026-12-29 12:00:00 KERN: %s\n' "$*" >>"$LAB/syslog"; }
bcs() {
    local seq=$1 client=4
    if [[ $MODE == change_owner && $seq == 48 ]]; then client=5; fi
    if [[ $MODE == no_bcs ]]; then return; fi
    kernel "N150_BCS_WORK gen=73 client=$client seq=$seq fills=$seq copies=$seq regions=$((seq/4)) verified=1"
}
layers() {
    local seq=$1 owner=$2
    kernel "app_server TL18 frame_total gen=73 client=$owner src=21474836478 dst=21474836479 submit=$seq complete=$seq ctl=0 exec=$seq verified=$seq fill=48 copy=48 batch=12 pixels=49152 upload_B=4096 read_B=4096 commit_B=4096 requests=48 declined=0 invalid=0 offline=0 failed=0"
    kernel "app_server TL18 frame_layers requests=5 verified=3 pixels=3072 gather_B=12288 complete=$seq"
}
case "$*" in
    '--cpu window 480')
        bcs 1
        bcs 16
        if [[ $MODE == early_layers ]]; then layers 19 4; fi
        "$LAB/samples" cpu ;;
    '--server window 480')
        if [[ $MODE == between_layers ]]; then layers 41 4; fi
        bcs 48
        if [[ $MODE == stale_bcs ]]; then bcs 48; fi
        if [[ $MODE == lost_server ]]; then kernel 'N150_BCS_FAILED result=1'; fi
        case $MODE in
            foreign_layers) layers 48 5 ;;
            early_layers|between_layers) ;;
            future_layers) layers 49 4 ;;
            *) layers 48 4 ;;
        esac
        if [[ $MODE == wrong_route ]]; then "$LAB/samples" cpu
        else "$LAB/samples" server; fi ;;
    --check-view)
        if [[ ! -e $LAB/first ]]; then
            touch "$LAB/first"
            bcs 32
        elif [[ $MODE != no_resume ]]; then
            bcs "$(<"$LAB/next")"
        fi
        if [[ $MODE == wrong_screen ]]; then sed s/1920x1200/1200x1920/ "$LAB/view"
        elif [[ $MODE == wrong_digest ]]; then sed s/971b60326d5a6d41/971b60326d5a6d40/ "$LAB/view"
        else cat "$LAB/view"; fi ;;
    --qualify-rcs|--qualify-vcs-ip)
        ret=1 paused=0
        if [[ $1 == --qualify-rcs ]]; then
            op=65538 seq=48
            if [[ $MODE == lost_peer ]]; then ret=0 paused=1; fi
            proof="N150_RCS_DRAW rc=0 loaded=1 pixels=1024 returned=$ret"
        else
            op=65539 seq=49
            proof='N150_VCS_IP rc=0 loaded=1 verified=3 y_errors=0 uv_errors=0 stop=0 returned=1'
        fi
        binding="gen=73 client=4 completed_before=$seq"
        kernel "$proof $binding"
        if [[ $MODE == twice && $op == 65538 ]]; then kernel "$proof $binding"; fi
        kernel "N150_PEER op=$op rc=0 paused=$paused $binding"
        printf '%d\n' "$((seq+1))" >"$LAB/next"
        echo "TL18_QUAL op=$op ok=1 completed=$seq elapsed_us=723 $binding" ;;
    --verify-loader)
        echo 'N150_MESA_LINK=PASS EGL=private DRM=private CONTEXT=none GPU=NOT_RUN' ;;
    --texture-software)
        echo 'PASS adapter=softpipe cycles=2 contexts=4 texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2 rcs_receipts=0 scanout=NOT_RUN' ;;
    --compute-iris|--require-iris|--texture-iris)
        if [[ $IRIS == absent ]]; then echo 'UNSUPPORTED stage=software-renderer'; exit 77; fi
        if [[ $1 == --compute-iris ]]; then
            for value in 9e377c46 9e367c46; do
                echo "SSBO_XOR word=1535 value=0x$value unchanged=3071 guards=2048"
                echo 'IRIS_RCS_COMPUTE new_requests=1 completed=1'
            done
            echo 'PASS adapter=iris-46d4 cycles=2 compute=2 checked_words=6144 rcs_receipts=2 scanout=NOT_RUN'
            if [[ $MODE == lost_gl ]]; then kernel 'N150_BCS_FAILED result=1'; fi
            exit 0
        fi
        limit=32
        if [[ $1 == --texture-iris ]]; then limit=36; fi
        for ((i=1;i<=limit;++i)); do
            n=$(((i-1)%(limit/2)+1))
            if [[ $1 == --require-iris ]]; then
                case $n in
                    [5-8]) pixels=1280 ;; 9|1[0-2]) pixels=1152 ;; *) pixels=1024 ;;
                esac
                if [[ $MODE == missing_gl && $i == 32 ]]; then continue; fi
                if [[ $MODE == stale_gl ]]; then n=1; fi
                echo "IRIS_RCS_FRAME=$i completed=$n submitted=$n pixels=$pixels"
            else
                echo "IRIS_RCS_TEXTURE=$i completed=$n submitted=$n pixels=$((n>16?2304000:16384)) new_requests=1"
            fi
        done
        if [[ $1 == --require-iris ]]; then
            row='frames=32 exact_pixels=35840 resizes=6 stale_refused=32'
        else
            echo 'IRIS_TEXTURE_METRICS frames=32 fps=78.00 cpu_pct=34.00 p95_us=4000 p99_us=4200 over_16667us=0 repeated=0'
            row='texture_frames=32 exact_pixels=524288 panel_frames=4 panel_pixels=9216000 nv12=2 p010=2'
        fi
        echo "PASS adapter=iris-46d4 cycles=2 contexts=4 $row rcs_receipts=$limit scanout=NOT_RUN" ;;
    --verify-private-loader)
        echo 'N150_PLAYER_LINK=PASS claim=idle kit=private ffmpeg=private factory=resolved unloaded=1 decoder=NOT_RUN GPU=NOT_RUN' ;;
    --verify-window-loader)
        echo 'N150_WINDOW_LINK=PASS EGL=private DRM=private VA=private FFmpeg=private context=none hidden_view=1 bitmaps=2 VCS=NOT_RUN GPU=NOT_RUN' ;;
    '--verify-stream '*)
        id=$2 n=8 fmt=NV12
        case $id in vp9-*|av1-*) n=9 ;; esac
        case $id in *10) fmt=P010 ;; esac
        if [[ $MODE == video_lost ]]; then echo "VIDEO $id FAIL reason=VA_pixels"; exit 2; fi
        if [[ $MODE == fake_video ]]; then echo "VIDEO $id PASS"; exit 0; fi
        if [[ $MEDIA == ready && $id == $CLIP ]]; then
            result='BLOCKED reason=VCS_receipt_missing path=VA'
            synced=$n
            team=$$
            if [[ $MODE == wrong_pid ]]; then ((++team)); fi
            kernel "N150_MEDIA_RETURN gen=73 profile=$PROFILE team=$team file=90 last=$LAST stop=8 returned=1"
            if [[ $MODE == two_returns ]]; then
                kernel "N150_MEDIA_RETURN gen=73 profile=$PROFILE team=$team file=90 last=5 stop=8 returned=1"
            fi
        else
            result='SOFTWARE reason=VA_unavailable path=CPU'
            synced=0
        fi
        echo "VIDEO $id $result format=$fmt decoded=$n synced=$synced retired=$synced pixels=OK close=OK drops=0 repeats=$((n-8)) check_fps=89.00 cpu_pct=43.00 p95_us=40 p99_us=51" ;;
    *) exit 99 ;;
esac
'''


def executable(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)
    path.chmod(0o700)


def prepare(work):
    system = work / 'boot/system'
    data = system / 'data/n150-test'
    data.mkdir(parents=True)
    (data / 'BUILD.txt').write_text(BUILD+'\n')
    (work / 'view').write_text(VIEW+'\n'+TIMES+'\n')
    executable(work / 'mock/finddir', '#!/bin/bash\n[[ $1 == B_SYSTEM_LOG_DIRECTORY ]] && echo "$LAB"\n')
    executable(work / 'mock/sleep', '#!/bin/bash\nexit 0\n')
    for name in ('bin/n150_desktop_run', 'data/n150-va/iris-client',
                 'data/n150-va/n150-va-direct', 'data/n150-direct/N150Player'):
        executable(system / name, MODEL)

    def relocate(path):
        return path.read_text().replace('/boot/', str(work)+'/boot/')

    # Shorten polling only for the fixture. The worker and parent remain
    # different real processes, so suite_pid must come from the right one.
    (data / 'run.sh').write_text(relocate(VIDEO).replace('/bin/sleep 1', '/bin/sleep 0.01'))
    (work / 'live.sh').write_text(relocate(APP / 'N150-Run.sh').replace(
        'export PATH=', 'export PATH='+str(work)+'/mock:'))
    for src, binary in ((relocate(APP / 'N150SuiteReport.cpp'), data / 'n150_suite_report'),
                        (SAMPLES, work / 'samples')):
        sp.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                '-fno-exceptions', '-fno-rtti', '-fsanitize=undefined', '-fno-sanitize-recover=all',
                '-I'+str(APP), '-x', 'c++', '-', '-o', binary], input=src, text=True, check=True)


# clip, kernel profile, published reference mask, nextMedia count, accepted
MEDIA = {
    'media': ('hevc-main10', 16, 16, 8, True),
    'wrong_pid': ('hevc-main10', 16, 16, 8, False),
    'wrong_mask': ('hevc-main10', 16, 8, 8, False),
    'two_returns': ('hevc-main10', 16, 16, 8, False),
    'hcp_last': ('hevc-main', 8, 24, 0, False),
    'avc_ok': ('h264-ip', 1024, 1536, 0, True),
    'avc_last': ('h264-ip', 1024, 1536, 8, False),
    'avc_incomplete': ('h264-ip', 1024, 1024, 0, False),
    'vp9_ok': ('vp9-10', 64, 96, 8, True),
    'av1_unqualified': ('av1-8', 128, 128, 8, False),
}


def run(work, mode):
    desk = work / 'boot/home/Desktop'
    if desk.exists():
        shutil.rmtree(desk)
    desk.mkdir(parents=True)
    for name in ('commands', 'next', 'first'):
        (work / name).unlink(missing_ok=True)
    tag = f'candidate_telemetry=15 build={BUILD} sid={SID}\ncandidate_session_v1={SID}\n'
    pci = 'pci_8086_46d4_1e50_8039=confirmed source=pci.bus_manager matches=1 revision=0\n'
    early = 'capture_stage=early\nn150_report_exit=0\n'+pci+tag+'candidate_early=NOT_RUN\n'
    final = (pci+tag+'candidate_execution=NOT_RUN\n'+f'candidate_m2_v3=NOT_RUN build={BUILD}\n'
             +f'desktop_profile_v1=active build={BUILD} sid={SID}\n'
             +'capture_stage=final early=recorded session=v1\nn150_report_exit=0\n'
             +'candidate_report_exit=0\ncapture=complete\n')
    route = ('format=renku_desktop_1\n'+tag+''.join(f'route={s} status=0\n' for s in STAGES)
             +'route_capture=complete\nroute_context=end\n')
    if mode == 'bad_sid':
        early = early.replace(SID, SID[::-1])
    if mode == 'bad_ledger':
        final = final.replace('candidate_report_exit=0', 'candidate_report_exit=1')
    for key, text in [('EARLY', early), ('RUN002', final), ('ROUTE', route)]:
        (desk / f'RENKU-N150-{key}.txt').write_text(text)
    media = 'ready' if mode in MEDIA else 'absent'
    clip, profile, mask, last, _ = MEDIA.get(mode, ('', 0, 0, 0, False))
    iris = 'ready' if mode in ('iris', 'missing_gl', 'stale_gl', 'lost_gl') else 'absent'
    rows = [f'n150_sid={SID} n150_route stage={s} status=0 end' for s in STAGES]
    rows.append(f'N150_IRIS authority={iris} delegated=0')
    rows.append(f'N150_MEDIA authority=ready reference_profiles={mask} delegated=0' if media == 'ready'
                else 'N150_MEDIA authority=absent delegated=0 profiles=0')
    if mode == 'drop':
        rows.append('<DROP>')
    (work / 'syslog').write_text(''.join(f'KERN: {row}\n' for row in rows))
    env = dict(LAB=str(work), MODE=mode, IRIS=iris, MEDIA=media, CLIP=clip,
               PROFILE=str(profile), LAST=str(last), PATH='/bin:/usr/bin')

    def launch(expected):
        p = sp.run(['/bin/bash', work / 'live.sh'], cwd=work, stdout=sp.PIPE, stderr=sp.PIPE,
                   text=True, timeout=15, env=env)
        assert p.returncode == expected and not p.stderr, (mode, p)

    launch(0)
    archive = desk / 'N150-Results.zip'
    with zipfile.ZipFile(archive) as z:
        assert z.testzip() is None
        assert z.read('BUILD.txt').decode() == BUILD+'\n'
        summary = z.read('SUMMARY.txt').decode().splitlines()
        assert z.read('protocol.txt') and 'kernel.log' in z.namelist()
        metrics = z.read('metrics.txt').decode() if 'metrics.txt' in z.namelist() else ''
    data = archive.read_bytes()
    calls = (work / 'commands').read_text()
    launch(73)
    assert archive.read_bytes() == data and (work / 'commands').read_text() == calls
    return [' '.join(line.split()) for line in summary], calls, metrics


def verify(work):
    prepare(work)
    cases = ('normal', 'iris', *MEDIA, 'video_lost', 'fake_video', 'bad_sid',
             'drop', 'wrong_screen', 'no_bcs', 'change_owner', 'stale_bcs', 'lost_server',
             'lost_peer', 'no_resume', 'twice', 'missing_gl', 'wrong_digest', 'wrong_route',
             'bad_ledger', 'stale_gl', 'lost_gl', 'between_layers', 'early_layers',
             'future_layers', 'foreign_layers')
    errors = []

    for mode in cases:
        rows, calls, metrics = run(work, mode)

        def require(condition, why):
            if not condition:
                errors.append(f'{mode}: {why}')

        def has(prefix):
            return sum(row.startswith(prefix+' ') for row in rows) == 1

        def no_calls(*choices):
            for choice in choices:
                require(choice not in calls, f'unexpected command {choice}')

        if mode == 'normal':
            for field in ('CPU SOFTWARE', '2D PASS', 'Layers PASS', 'RCS0 PASS', 'VCS0 IP PASS',
                          'EGL reference SOFTWARE', 'GL compute BLOCKED', 'GL draw BLOCKED',
                          'GL texture BLOCKED', 'av1-10 SOFTWARE'):
                require(has(field), 'missing '+field)
            for route in ('cpu_bitmap', 'view'):
                require(f'N150_STATS route={route} count=480 ' in metrics, 'missing '+route)
            require(metrics.count(' moves=480 bad_rgb=0 ') == 2, 'missing real benchmark output')
            require(calls.count('--verify-stream ') == 7, 'missing video runs')
        elif mode.endswith('_layers'):
            require(has('2D PASS'), 'lost valid 2D receipts')
            require(has('Layers PASS') == (mode == 'between_layers'), 'wrong layer attribution')
        elif mode == 'iris':
            require(has('RCS0 BLOCKED'), 'RCS0 reservation ignored')
            no_calls('--qualify-rcs')
            for stage in ('compute', 'draw', 'texture'):
                require(has('GL '+stage+' PASS'), 'missing GL '+stage)
            require('IRIS_TEXTURE_METRICS frames=32' in metrics, 'lost texture stats')
        elif mode in MEDIA:
            no_calls('--qualify-vcs-ip')
            require(has('VCS0 IP BLOCKED'), 'VD0 reservation ignored')
            clip, _, _, _, accepted = MEDIA[mode]
            require(has(clip + (' PASS' if accepted else ' BLOCKED')), 'wrong video receipt attribution')
        elif mode in ('video_lost', 'fake_video'):
            require(has('h264-ip FAIL') and has('hevc-main NOT TESTED'), 'unsafe video status')
            require(calls.count('--verify-stream ') == 1, 'submitted another clip')
        elif mode in ('lost_peer', 'no_resume'):
            require(not has('RCS0 PASS'), 'RCS0 passed despite missing return')
            no_calls('--qualify-vcs-ip', '--compute-iris', '--require-iris', '--texture-iris', '--verify-stream')
        elif mode == 'twice':
            require(not has('RCS0 PASS'), 'duplicate kernel proof accepted')
        elif mode in ('stale_gl', 'missing_gl'):
            require(not has('GL draw PASS'), 'invalid draw counters accepted')
            no_calls('--texture-iris', '--verify-stream')
        elif mode == 'lost_gl':
            no_calls('--require-iris', '--texture-iris', '--verify-stream')
        else:
            require(not any(' PASS ' in row for row in rows), 'false hardware PASS')
            no_calls('--qualify-', '--compute-iris', '--require-iris', '--texture-iris', '--verify-stream')
            if mode in ('bad_sid', 'bad_ledger', 'drop'):
                no_calls('--cpu', '--server', '--check-view')

    if errors:
        raise AssertionError('\n'.join(errors))
    print(f'PASS system suite scenarios={len(cases)} archive_crc=OK repeat=73 HOST_FIXTURE=1 GPU=NOT_RUN')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        verify(Path(tmp).resolve())
