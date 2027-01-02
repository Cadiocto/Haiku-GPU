#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Relocate both staged scripts. Run real Bash, boot hook, ZIP and result writer."""
import os
from pathlib import Path
import re
import runpy
import shutil
import subprocess as sp
import sys
import tempfile
import zipfile


HERE = Path(__file__).resolve().parent
suite = runpy.run_path(str(HERE/'suite-system.py'))
app, sid, build = (suite[k] for k in ('APP', 'SID', 'BUILD'))
stage = runpy.run_path(str(app/'stage-ram-suite.py'))
boot = 'owner_module pci_reserve n150_open attach ram_clone'.split()
route = boot+['ram_start', 'ram_bind', 'ram_stop', 'ram_resume']
exe = suite['executable']

# The existing model covers the window, peers, Iris, media and FINISH.
# Only the two panel operations, their syslog chronology and the report
# utilities are new mocks. The ZIP allowlist is used without modification.
PANEL = r'''
    --retained-active)
        if [[ $FAULT == keep_start ]]; then exit 1; fi
        echo 'N150_RETAINED stage=active team=100 thread=11 x=32 y=1056 w=96 h=64 samples=2 rgb_pixels=12288 bad_rgb=0 old_bgr_fnv64=b007332e45e42725 new_bgr_fnv64=35a3b51d34d7e725 scanout=UNMEASURED' ;;
    --retained-returned)
        row='N150_RETAINED stage=returned team=100 thread=11 x=32 y=1056 w=96 h=64 samples=2 rgb_pixels=12288 bad_rgb=0 old_bgr_fnv64=35a3b51d34d7e725 new_bgr_fnv64=99707f5c8cbd8f25 scanout=UNMEASURED'
        case $FAULT in
            keep_thread) row=${row/thread=11/thread=12} ;;
            keep_team) row=${row/team=100/team=101} ;;
            keep_rgb) row=${row/bad_rgb=0/bad_rgb=1} ;;
            keep_repeated) echo "$row" ;;
            keep_refused) exit 1 ;;
        esac
        echo "$row" ;;
    --start-desktop)
        iris='N150_IRIS authority=absent delegated=0'
        media='N150_MEDIA authority=absent delegated=0 profiles=0'
        pci='N150_BCS_PCI publisher=71 gen=73 bus=0 slot=2 function=0 class=196608 bar0_flags=4 bar2_flags=12'
        if [[ $FAULT == diagnostic_* ]]; then
            # Failed START: no BIND/FINISH. The delayed variant matches
            # the physical chronology, with a split/rotated journal.
            if [[ $FAULT != diagnostic_missing ]]; then
                kernel "$iris"; kernel "$media"; kernel "$pci"
                detail="N150_BCS_FAILED origin=desktop sid=$SID publisher=71 step=pixels rc=-2147483632 job=8 pixels_ok=0"
                if [[ $FAULT == diagnostic_delayed ]]; then
                    printf 'KERN: %s\n' "$detail" "n150_sid=$SID n150_route stage=ram_start status=-2147483633 end" >"$LAB/pending"
                    echo 5 >"$LAB/wake"
                else
                    kernel "$detail"; panel ram_start -2147483633
                fi
            fi
            echo 'TL18_PANEL start ok=0'; exit 75
        elif [[ $FAULT == ram_delayed ]]; then
            echo 5 >"$LAB/wake"
            printf 'KERN: %s\n' "$iris" "$media" "$pci" \
                "n150_sid=$SID n150_route stage=ram_start status=0 end" \
                "n150_sid=$SID n150_route stage=ram_bind status=0 end" >"$LAB/pending"
        else
            if [[ $FAULT != late_service ]]; then kernel "$iris"; fi
            kernel "$media"
            if [[ $FAULT != no_pci ]]; then kernel "$pci"; fi
            if [[ $FAULT == bad_order ]]; then panel ram_bind; fi
            if [[ $FAULT == start_bad_status ]]; then panel ram_start -2
            else panel ram_start; fi
            if [[ $FAULT == start_twice ]]; then panel ram_start; fi
            if [[ $FAULT == before_bind ]]; then bcs 1; fi
            if [[ $FAULT == changed_sid ]]; then SID=aaaaaaaaaaaaaaaa1111111111111111; fi
            case $FAULT in
                bind_refused) panel ram_bind -3; echo 'TL18_PANEL start ok=0'; exit 1 ;;
                no_bind) ;;
                *) panel ram_bind ;;
            esac
            if [[ $FAULT == bind_twice ]]; then panel ram_bind; fi
            if [[ $FAULT == late_service ]]; then kernel "$iris"; fi
            if [[ $FAULT == early_end ]]; then
                kernel 'N150_DESKTOP_END gen=73 client=4 seq=1 status=0 restored=1'
            fi
        fi
        active="N150_RAM_FRAME n150_sid=$SID publisher=71 generation=1 seq=2 stage=active x=0 y=0 w=128 h=400 pixels=51200 CPU=1 end"
        if [[ $FAULT == active_missing ]]; then :
        elif [[ $FAULT == ram_delayed ]]; then printf 'KERN: %s\n' "$active" >>"$LAB/pending"
        else kernel "$active"; fi
        if [[ $FAULT == start_stderr ]]; then echo 'TL18_PANEL start ok=1' >&2; exit 0; fi
        if [[ $FAULT == start_output ]]; then echo 'TL18_PANEL start ok=1'; fi
        if [[ $FAULT == start_partial ]]; then printf 'TL18_PANEL start ok=1'; exit 0; fi
        if [[ $FAULT == start_nul ]]; then printf 'TL18_PANEL start ok=1\0\n'; exit 0; fi
        echo 'TL18_PANEL start ok=1'
        if [[ $FAULT == start_rc ]]; then exit 75; fi ;;
    --stop-desktop)
        if [[ $FAULT == diagnostic_* ]]; then
            resume="n150_sid=$SID n150_route stage=ram_resume status=0 end"
            full="N150_RAM_FRAME n150_sid=$SID publisher=71 generation=2 seq=1 stage=full x=0 y=0 w=1200 h=1920 pixels=2304000 CPU=1 end"
            dirty="N150_RAM_FRAME n150_sid=$SID publisher=71 generation=2 seq=2 stage=dirty x=1069 y=1769 w=131 h=151 pixels=19781 CPU=1 end"
            case $FAULT in
                diagnostic_missing) ;;
                diagnostic_delayed)
                    mv "$LAB/syslog" "$LAB/syslog.1"
                    : >"$LAB/syslog"
                    printf 'KERN: %s\n' "$resume" "$full" "$dirty" >>"$LAB/pending" ;;
                diagnostic_conflict)
                    sed -i 's/step=pixels/step=present/' "$LAB/syslog"
                    kernel "$resume" ;;
                diagnostic_short)
                    : >"$LAB/syslog" ;;
                *) kernel "$resume"; kernel "$full"; kernel "$dirty" ;;
            esac
            echo 'TL18_PANEL stop ok=0'; exit 1
        elif [[ $FAULT == ram_delayed ]]; then
            echo 5 >"$LAB/wake"
            printf 'KERN: %s\n' "n150_sid=$SID n150_route stage=ram_stop status=0 end" \
                "n150_sid=$SID n150_route stage=ram_resume status=0 end" >"$LAB/pending"
        else
            if [[ $FAULT == stop_drop ]]; then : >"$LAB/syslog"; fi
            if [[ $FAULT == returned_rotation ]]; then mv "$LAB/syslog" "$LAB/syslog.1"; fi
            if [[ $FAULT == changed_prefix ]]; then
                sed -i 's/seq=1 fills=1 /seq=1 fills=0 /' "$LAB/syslog"
            fi
            if [[ $FAULT == reversed_return ]]; then panel ram_resume; fi
            if [[ $FAULT == stop_refused ]]; then panel ram_stop -4
            else panel ram_stop; fi
            if [[ $FAULT == stop_twice ]]; then panel ram_stop; fi
            case $FAULT in
                no_resume_row) ;;
                resume_refused) panel ram_resume -7 ;;
                *) panel ram_resume ;;
            esac
            if [[ $FAULT == work_after_stop ]]; then bcs 99; fi
        fi
        touch "$LAB/cpu-after"
        full="N150_RAM_FRAME n150_sid=$SID publisher=71 generation=2 seq=1 stage=full x=0 y=0 w=1200 h=1920 pixels=2304000 CPU=1 end"
        if [[ $FAULT == stale_generation ]]; then full=${full/generation=2/generation=1}; fi
        if [[ $FAULT == wrong_publisher ]]; then full=${full/publisher=71/publisher=17}; fi
        if [[ $FAULT == ram_delayed ]]; then printf 'KERN: %s\n' "$full" >>"$LAB/pending"
        elif [[ $FAULT != reordered ]]; then kernel "$full"; fi
        if [[ $FAULT == late_end ]]; then
            kernel 'N150_DESKTOP_END gen=73 client=4 seq=50 status=0 restored=1'
        fi
        if [[ $FAULT == stop_stderr ]]; then echo 'TL18_PANEL stop ok=1' >&2; exit 0; fi
        if [[ $FAULT == stop_nul ]]; then printf 'TL18_PANEL stop ok=1\0\n'; exit 0; fi
        if [[ $FAULT == stop_output ]]; then echo 'TL18_PANEL stop ok=1'; fi
        if [[ $FAULT == stop_failed ]]; then echo 'TL18_PANEL stop ok=0'; exit 1; fi
        echo 'TL18_PANEL stop ok=1'
        if [[ $FAULT == stop_rc ]]; then exit 75; fi ;;
'''


def host_capture(script, work):
    # Only the relocated Linux fixture uses GNU options. Leave Haiku and
    # the staged checksums intact. Some coreutils warn on every cp -n.
    if script.count('/bin/cp -n ') != 2:
        raise AssertionError('unexpected boot copy sites')
    with tempfile.TemporaryDirectory(dir=work) as probe:
        src, dst = Path(probe)/'src', Path(probe)/'dst'
        src.write_bytes(b'first')
        option = '--update=none'
        result = sp.run(['/bin/cp', option, src, dst], capture_output=True)
        if result.returncode and not dst.exists():
            option = '-n'  # Older hosts without --update=none.
            result = sp.run(['/bin/cp', option, src, dst], capture_output=True)
        assert not result.returncode and not result.stderr and dst.read_bytes() == b'first', result
        src.write_bytes(b'second')
        result = sp.run(['/bin/cp', option, src, dst], capture_output=True)
        assert not result.returncode and not result.stderr and dst.read_bytes() == b'first', result
    return script.replace('/bin/cp -n ', '/bin/cp '+option+' ')


def prepare(work):
    src = stage['SOURCES']
    original = {name: p.read_bytes() for name, p in src.items()}
    staged = work/'staged'
    stage['stage'](staged)
    assert set(src) == {p.name for p in staged.iterdir()}
    checks = {name: p.read_bytes() for name, p in src.items()}
    assert checks == original
    for name in src:
        temp = work/name
        temp.write_bytes(original[name]+b'\n')
        old = src[name]
        try:
            src[name] = temp
            stage['stage'](work/'drift')
            raise AssertionError('drift accepted '+name)
        except ValueError as exc:
            assert 'source drift' in str(exc) and not (work/'drift').exists()
        finally:
            src[name] = old
    try:
        stage['stage'](staged)
        raise AssertionError('overwrote a staged pair')
    except ValueError:
        pass

    installer = app.parent/'boot/media/stage-ram-data.py'
    out = work/'ram-data'
    sp.run([sys.executable, '-B', installer, out, staged, build],
           stdout=sp.DEVNULL, check=True)
    manifest = (out/'BUILD.txt').read_text().splitlines()
    assert len(manifest) == 19 and manifest[:2] == [build, '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d']
    assert (out/'N150-Run.sh').read_bytes() == (staged/'N150-Run.sh').read_bytes()
    sp.run(['sha256sum', '-c', '--quiet', '-'], input='\n'.join(manifest[2:])+'\n',
           text=True, cwd=out, check=True)
    for name in src:
        swapped = work/('wrong-'+name)
        shutil.copytree(staged, swapped)
        (swapped/name).write_bytes(original[name])
        rc = sp.run([sys.executable, '-B', installer, work/'refused', swapped, build],
                    capture_output=True)
        assert rc.returncode != 0 and b'mismatched pair' in rc.stderr and not (work/'refused').exists()
    suite['prepare'](work)
    b = work/'boot/system/bin'
    data = work/'boot/system/data/n150-test'
    shutil.copyfile(out/'BUILD.txt', data/'BUILD.txt')
    (work/'boot/home/config/settings').mkdir(parents=True)
    (b/'finddir').symlink_to(work/'mock/finddir')
    exe(b/'n150-report', "#!/bin/bash\ncat <<'EOF'\n"+suite['PROBE']+'\nEOF\n')
    exe(b/'n150-candidate-report', r'''#!/bin/bash
set -eu
[[ $N150_CAPTURE_DESKTOP == 1 && $N150_EARLY_FD == 3 ]]
tag() { echo "candidate_telemetry=15 build=$BUILD sid=$SID"; echo "candidate_session_v1=$SID"; }
tag >&3
echo candidate_early=NOT_RUN >&3
tag
echo candidate_execution=NOT_RUN
echo "candidate_m2_v3=NOT_RUN build=$BUILD"
profile=active
if [[ $FAULT == passive ]]; then profile=passive; fi
echo "desktop_profile_v1=$profile build=$BUILD sid=$SID"
''')
    before = 'case "$*" in\n'
    assert suite['MODEL'].count(before) == 1
    code = suite['MODEL'].replace(before, '''panel() {
    kernel "n150_sid=$SID n150_route stage=$1 status=${2:-0} end"
}
'''+before+PANEL)
    resume = '        elif [[ $MODE != no_resume ]]; then'
    assert code.count(resume) == 1
    code = code.replace(resume, r'''        elif [[ -e $LAB/cpu-after ]]; then
            if [[ $FAULT == view_failed ]]; then exit 1; fi
            if [[ $FAULT == late_bcs ]]; then bcs 99; fi
            dirty="N150_RAM_FRAME n150_sid=$SID publisher=71 generation=2 seq=2 stage=dirty x=4 y=1 w=400 h=256 pixels=102400 CPU=1 end"
            case $FAULT in
                bad_area) dirty=${dirty/w=400/w=401} ;;
                off_screen) dirty=${dirty/x=4/x=911} ;;
                stale_seq) dirty=${dirty/seq=2/seq=1} ;;
                wrong_session) dirty=${dirty/$SID/aaaaaaaaaaaaaaaa1111111111111111} ;;
                dirty_twice) kernel "$dirty" ;;
            esac
            if [[ $FAULT != no_dirty ]]; then kernel "$dirty"; fi
            if [[ $FAULT == reordered ]]; then
                kernel "N150_RAM_FRAME n150_sid=$SID publisher=71 generation=2 seq=1 stage=full x=0 y=0 w=1200 h=1920 pixels=2304000 CPU=1 end"
            fi
'''+resume)
    exe(b/'n150_desktop_run', code)
    capture = (staged/'live-capture-bcs0.sh').read_text()
    capture = host_capture(capture, work)
    capture = capture.replace('/boot/', str(work)+'/boot/')
    capture = re.sub(r'(?<!/boot)/system/bin/', str(b)+'/', capture)
    # The production hook puts the observation in a background subshell.
    # Wait only in the relocated host test to assert the child's result.
    (work/'capture').write_text(capture+'\nwait $!\n')
    run = (staged/'N150-Run.sh').read_text().replace('/boot/', str(work)+'/boot/')
    run = run.replace('export PATH=', 'export PATH='+str(work)+'/mock:').replace(
        '/bin/sleep 1', '/bin/sleep 0.01')
    (data/'N150-Run.sh').write_text(run)


PRE = ('passive', 'boot_frame_missing', 'boot_frame_bad', 'old_route', 'boot_dup', 'boot_tail', 'boot_missing', 'boot_wrong',
       'boot_error', 'ledger_truncated', 'ledger_nul', 'ledger_replayed', 'before_click', 'early_service', 'prior_refusal')
START = ('bind_refused', 'no_bind', 'start_bad_status', 'start_twice', 'bind_twice', 'start_partial', 'start_output', 'start_nul',
         'start_rc', 'before_bind', 'changed_sid', 'bad_order', 'no_pci', 'late_service',
         'early_end', 'start_stderr', 'duplicate_activate', 'diagnostic_delayed', 'diagnostic_conflict', 'diagnostic_short', 'diagnostic_missing', 'diagnostic_immediate')
WORK = ('keep_start', 'no_gui', 'no_bcs', 'lost_server', 'change_owner')
FINISH = ('finish_wrong', 'finish_failed', 'finish_lost', 'finish_stale', 'duplicate_finish')
STOP = ('stop_output', 'stop_rc', 'stop_failed', 'stop_refused', 'no_resume_row', 'resume_refused',
        'stop_twice', 'reversed_return', 'work_after_stop', 'changed_prefix', 'stop_drop',
        'stop_stderr', 'stop_nul', 'late_end', 'duplicate_restore')
KEPT = ('keep_thread', 'keep_team', 'keep_rgb', 'keep_repeated', 'keep_refused')
PROOF = ('active_missing', 'stale_generation', 'wrong_publisher', 'reordered',
         'view_failed', 'late_bcs', 'bad_area', 'off_screen', 'stale_seq',
         'wrong_session', 'dirty_twice', 'no_dirty')
GOOD = ('normal', 'rotated', 'returned_rotation', 'ram_delayed', 'split', 'measured')


def run(work, fault, launcher_fault=None):
    desk = work/'boot/home/Desktop'
    settings = work/'boot/home/config/settings/N150-Run.sh'
    if desk.exists():
        shutil.rmtree(desk)
    desk.mkdir()
    settings.unlink(missing_ok=True)
    for name in ('next', 'first', 'syslog.1', 'pending', 'wake', 'window', 'skipped', 'cpu-after'):
        (work/name).unlink(missing_ok=True)
    commands = work/'commands'
    commands.write_text('')
    stages = list(boot)
    if fault == 'old_route':
        stages = suite['STAGES']
    if fault == 'boot_dup':
        stages += ['ram_clone']
    if fault == 'boot_missing':
        stages.pop()
    lines = [f'KERN: n150_sid={sid} n150_route stage={s} status=0 end\n' for s in stages]
    if fault == 'boot_wrong':
        lines[-1] = lines[-1].replace(sid, sid[::-1])
    if fault == 'boot_error':
        lines[-1] = lines[-1].replace('status=0', 'status=-1')
    if fault == 'split':
        lines[0] = lines[0][:22]+'KERN: '+lines[0][22:]
    if fault == 'boot_tail':
        lines.append(lines[-1].rstrip('\n'))
    if fault not in ('boot_tail', 'boot_frame_missing'):
        lines.append(f'KERN: N150_RAM_FRAME n150_sid={sid} publisher=71 generation=1 seq=1 '
                     'stage=boot x=0 y=0 w=1200 h=1920 pixels=2304000 CPU=1 end\n')
    if fault == 'boot_frame_bad':
        lines[-1] = lines[-1].replace('w=1200', 'w=1199')
    log = work/'syslog'
    log.write_text(''.join(lines))
    ready = fault == 'measured'
    env = dict(PATH=str(work/'mock')+':/bin:/usr/bin', BUILD=build, SID=sid, LAB=str(work),
               MODE=fault, FAULT=fault, IRIS='ready' if ready else 'absent',
               MEDIA='ready' if ready else 'absent', CLIP='h264-ip' if ready else '',
               PROFILE='1024' if ready else '0', LAST='11' if ready else '0', N150_WINDOW_OUTPUT='7')

    def launch(which, shell='/bin/bash', code=0):
        p = sp.run([shell, which], cwd=work, text=True, capture_output=True, timeout=30, env=env)
        assert p.returncode == code and not p.stderr, (fault, p)

    if launcher_fault:
        icon = desk/'N150 GPU Test'
        ready_file = desk/'RENKU-N150-LAUNCHER.txt'
        report = desk/'RENKU-N150-RUN002.txt'
        early = desk/'RENKU-N150-EARLY.txt'
        route_report = desk/'RENKU-N150-ROUTE.txt'
        src = work/'boot/system/data/n150-test/N150-Run.sh'
        program = work/'boot/system/bin/n150_desktop_run'
        capture = work/'capture'
        if launcher_fault == 'second_copy':
            mock = work/'cp-once'
            exe(mock, '#!/bin/sh\nfor last do :; done\ncase "$last" in *"N150 GPU Test") exit 23;; esac\nexec /bin/cp "$@"\n')
            injected = work/'copy-fail'
            injected.write_text(capture.read_text().replace('/bin/cp ', str(mock)+' '))
            launch(injected, '/bin/sh', code=1)
            assert settings.read_bytes() == src.read_bytes() and not icon.exists()
        elif launcher_fault == 'missing_cmp':
            injected = work/'cmp-missing'
            injected.write_text(capture.read_text().replace('/bin/cmp', str(work/'absent-cmp')))
            launch(injected, '/bin/sh', code=1)
            assert not settings.exists() and not icon.exists()
        elif launcher_fault == 'missing_marker':
            launch(capture, '/bin/sh')
            ready_file.unlink()
            assert settings.read_bytes() == src.read_bytes() and icon.read_bytes() == program.read_bytes()
        elif launcher_fault == 'wrong_settings':
            settings.write_bytes(b'owner file')
            launch(capture, '/bin/sh', code=1)
            assert settings.read_bytes() == b'owner file' and not icon.exists()
        elif launcher_fault == 'wrong_icon':
            icon.write_bytes(b'owner icon')
            launch(capture, '/bin/sh', code=1)
            assert not settings.exists() and icon.read_bytes() == b'owner icon'
        elif launcher_fault == 'symlink_icon':
            icon.symlink_to(work/'not-present')
            launch(capture, '/bin/sh', code=1)
            assert not settings.exists() and icon.is_symlink() and not icon.exists()
        else:
            raise AssertionError(launcher_fault)
        assert 'capture=complete' in report.read_text() and not commands.read_text()
        assert not ready_file.exists() and not ready_file.is_symlink()
        frozen = {p: p.read_bytes() for p in (report, early, route_report)}
        if launcher_fault in ('second_copy', 'missing_marker'):
            stamp = settings.stat().st_mtime_ns
            launch(capture, '/bin/sh')
            assert settings.stat().st_mtime_ns == stamp
            assert settings.read_bytes() == src.read_bytes() and icon.read_bytes() == program.read_bytes()
            assert ready_file.read_text() == 'launcher=ready\n'
            launch(capture, '/bin/sh', code=1)
        elif launcher_fault == 'missing_cmp':
            launch(capture, '/bin/sh')
            assert settings.read_bytes() == src.read_bytes() and icon.read_bytes() == program.read_bytes()
            assert ready_file.read_text() == 'launcher=ready\n'
        else:
            launch(capture, '/bin/sh', code=1)
            if launcher_fault == 'wrong_settings':
                assert settings.read_bytes() == b'owner file' and not icon.exists()
            elif launcher_fault == 'wrong_icon':
                assert not settings.exists() and icon.read_bytes() == b'owner icon'
            else:
                assert not settings.exists() and icon.is_symlink() and not icon.exists()
        assert all(p.read_bytes() == data for p, data in frozen.items()) and not commands.read_text()
        return

    launch(work/'capture', '/bin/sh')
    assert settings.exists() and (desk/'N150 GPU Test').is_file() and not commands.read_text()
    assert (desk/'RENKU-N150-LAUNCHER.txt').read_text() == 'launcher=ready\n'
    ledger = desk/'RENKU-N150-ROUTE.txt'
    if fault not in PRE:
        assert ledger.read_text().splitlines()[3:] == [f'route={s} status=0' for s in boot]+[
            'route_capture=complete', 'route_context=end'], (fault, ledger.read_text())
    if fault == 'ledger_truncated':
        ledger.write_bytes(ledger.read_bytes()[:-1])
    if fault == 'ledger_nul':
        ledger.write_bytes(ledger.read_bytes().replace(b'ram_clone', b'ram_\0clone'))
    if fault == 'ledger_replayed':
        ledger.write_text(ledger.read_text().replace(sid, sid[::-1]))
    if fault == 'before_click':
        log.write_text(log.read_text()+f'KERN: n150_sid={sid} n150_route stage=ram_start status=0 end\n')
    if fault == 'prior_refusal':
        log.write_text(log.read_text()+f'KERN: N150_IRIS authority=absent delegated=0\n'
            f'KERN: N150_MEDIA authority=absent delegated=0 profiles=0\n'
            f'KERN: N150_BCS_PCI publisher=71 gen=73 bus=0 slot=2 function=0 class=196608 bar0_flags=4 bar2_flags=12\n'
            f'KERN: n150_sid={sid} n150_route stage=ram_start status=-2147483633 end\n'
            f'KERN: n150_sid={sid} n150_route stage=ram_resume status=0 end\n')
    if fault == 'early_service':
        log.write_text(log.read_text()+'KERN: N150_IRIS authority=absent delegated=0\n')
    if fault.startswith('duplicate_'):
        action = fault.split('_')[1]
        script = settings.read_text()
        target = next(x for x in script.splitlines() if x.strip().startswith('run '+action+' '))
        settings.write_text(script.replace(target,target+'\n'+target,1))

    if fault == 'abort_after_click':
        start = '    run activate "$bin" --start-desktop'
        settings.write_text(settings.read_text().replace(start, start+'\n    exit 82'))
        launch(settings, code=82)
        assert commands.read_text().splitlines() == ['--start-desktop', '--stop-desktop']
        assert not (desk/'N150-Results.zip').exists()
        return
    launch(settings)
    calls = commands.read_text().splitlines()
    archive = desk/'N150-Results.zip'
    with zipfile.ZipFile(archive) as z:
        assert not z.testzip() and len(z.namelist()) == len(set(z.namelist()))
        assert z.read('BUILD.txt') == (work/'ram-data/BUILD.txt').read_bytes()
        rows = [r.split('\t') for r in z.read('RESULTS.tsv').decode().splitlines()[1:]]
        assert len(rows)==len(z.read('SUMMARY.txt').splitlines())-1
        assert all(r[0]==build and r[5] in z.namelist() for r in rows)
        release, = [r for r in rows if r[1]=='Release']
        protocol = z.read('protocol.txt').decode()
        kernel = z.read('kernel.log').decode()
        # The independent software loader/reference can run even on
        # blocked media. It opens neither a panel nor a GPU session.
        allowed = {'--verify-loader', '--texture-software'}
        if fault=='bind_refused':
            assert 'TL18_PANEL start ok=0\n' in protocol
        if fault=='stop_failed':
            assert 'TL18_PANEL stop ok=0\n' in protocol
        if fault in ('before_click', 'prior_refusal'):
            assert 'panel_prior_attempt sid='+sid in protocol
            assert 'В этой загрузке запуск уже был. Сохраните первый отчёт.' in z.read('SUMMARY.txt').decode()
        elif fault in PRE:
            assert 'panel_prior_attempt ' not in protocol
        if fault.startswith('diagnostic_'):
            assert f'panel_first_failure sid={sid} command_rc=75 reason=panel_start_failed' in protocol
            assert 'panel_cleanup_reply failed=1 command_rc=1 prior=panel_start_failed' in protocol
            assert 'release=UNCONFIRMED' in protocol and 'stop=panel_start_failed' in protocol
            assert protocol.count('panel_observe phase=return_') == 7
            if fault == 'diagnostic_missing':
                assert 'missing_or_ambiguous=1' in protocol and 'first_start_status=unknown' in protocol
            else:
                assert 'step=pixels' in kernel and 'status=-2147483633 end' in kernel
                assert 'first_start_status=-2147483633' in protocol
            if fault in ('diagnostic_immediate', 'diagnostic_delayed'):
                assert 'first_resume_status=0 missing_or_ambiguous=0' in protocol
                assert 'stage=full ' in kernel and 'stage=dirty ' in kernel
            if fault == 'diagnostic_conflict':
                assert 'history_conflict=1' in protocol and 'step=present' not in kernel
            if fault == 'diagnostic_short':
                assert 'history_gap=1' in protocol and 'first_resume_status=unknown' in protocol
        if fault in PRE:
            assert set(calls)<=allowed and release[4]=='NOT_RUN', (fault, calls, release)
        else:
            assert calls[0]=='--start-desktop' and calls.count('--start-desktop')==1, (fault, calls)
            assert calls.count('--stop-desktop')==1, (fault, calls)
            before = calls.index('--stop-desktop')
            assert calls.count('--finish-session')==int(fault not in START+WORK), (fault, calls, protocol)
            if '--finish-session' in calls:
                assert calls.index('--finish-session')<before
            if fault in START:
                assert set(calls[1:before])<=allowed, (fault, calls)
            if fault not in GOOD:
                assert release[4:6]==['FAIL', 'protocol.txt'], (fault, calls, release, protocol[-1600:])
                after = ['--retained-returned'] if fault in PROOF+KEPT else []
                if fault in PROOF:
                    after.append('--check-view')
                assert calls[before+1:]==after, (fault, calls)
            else:
                assert release[4:6]==['PASS', 'finish.log'] and calls[1]=='--retained-active' and calls[before+1:before+4]==['--retained-returned', '--check-view', '--suite-av'], (fault, release, calls, protocol[-1600:])
                assert [l.split('stage=')[1].split()[0] for l in kernel.splitlines()
                        if l.startswith('n150_sid=')] == route
                assert kernel.count('N150_RAM_FRAME ') == 4
                assert 'panel_frames publisher=71 returned_generation=2 full=2304000 dirty=1 CPU=1 scanout=UNMEASURED' in protocol
                for name in ('activate.log', 'restore.log', 'returnview.log', 'keepactive.log', 'keepback.log'):
                    assert z.read(name), (fault, name)
                assert kernel.index('N150_DESKTOP_END ')<kernel.index('stage=ram_stop ')
                assert z.read('final.log') in z.read('kernel.log')
                for verb in ('start','stop'):
                    assert protocol.count(f'TL18_PANEL {verb} ok=1\n')==1
                for title in ('2D','Window','Layers'):
                    assert any(r[1]==title and r[4]=='PASS' for r in rows), (fault, title)
    frozen = archive.read_bytes()
    launch(settings, code=73)
    assert frozen==archive.read_bytes() and calls==commands.read_text().splitlines()


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        work = Path(tmp)
        prepare(work)
        for group in (GOOD, PRE, START, WORK, FINISH, STOP, KEPT, PROOF):
            for fault in group:
                run(work, fault)
            print('PASS RAM-SUITE', *group, flush=True)
        run(work, 'abort_after_click')
        for fault in ('second_copy', 'missing_marker', 'missing_cmp', 'wrong_settings', 'wrong_icon', 'symlink_icon'):
            run(work, 'normal', launcher_fault=fault)
        print('HOST_RAM_LAUNCHER=PASS partial_retry=2 collisions_refused=3 missing_cmp_refused=1 boot_activation=0', flush=True)
        count = sum(map(len, (GOOD, PRE, START, WORK, FINISH, STOP, KEPT, PROOF)))
        print(f'HOST_RAM_SUITE=PASS archives={count} early_exit_cleanup=1 '
              'boot=sh launch=bash ZIP=production GPU=NOT_RUN')
