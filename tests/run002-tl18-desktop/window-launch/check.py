#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Run the retained-window launcher with actual Bash children on Linux."""
from hashlib import sha256
import os
from pathlib import Path
import runpy
import subprocess as sp
import sys
import tempfile


HERE = Path(__file__).resolve().parent
APP = HERE.parents[2]/'experiments/run002/app_server'


def once(text, fragment):
    if text.count(fragment) != 1:
        raise ValueError('source changed near '+fragment)
    return text.index(fragment)


def launcher(tmp):
    # Reconstruct the client-only input to launcher(). Its pinned SHA-256
    # covers the complete intermediate file, including the control commands.
    control = runpy.run_path(str(APP/'stage-ram-control.py'))
    replace = control['replace']
    raw = (APP/'N150DesktopRun.cpp').read_bytes()
    if sha256(raw).hexdigest() != control['PINS']['N150DesktopRun.cpp']:
        raise ValueError('desktop tool changed')
    include = '#include "N150Qualification.h"\n'
    manual = 'int manual(uint32_t op)'
    entry = 'if (suite::requested(argc,argv))'
    text = replace(raw.decode(), include, include+'#include "drawing/N150PanelCommand.h"\n')
    text = replace(text, manual, control['TOOL']+'\n'+manual)
    text = replace(text, entry, '''if (argc==2 && !strcmp(argv[1],"--start-desktop")) return panelCommand(true);
    if (argc==2 && !strcmp(argv[1],"--stop-desktop")) return panelCommand(false);
    if (suite::requested(argc,argv))''')
    text = control['launcher'](text)
    begin = once(text, 'int launch(n150_retained::Session& retained)')
    end = once(text, '// BAlert owns')
    (tmp/'launch.inc').write_text(text[begin:end])
    once(text, 'if (!retained.dispatch(message)) BApplication::MessageReceived(message);')
    begin = once(text, 'if (argc==2 && !strcmp(argv[1],"--retained-active"))')
    end = once(text, entry)
    (tmp/'commands.inc').write_text(text[begin:end].rstrip()+'\n')


def script(tmp):
    stage = runpy.run_path(str(APP/'stage-ram-suite.py'))
    stage['stage'](tmp/'staged')
    source = (tmp/'staged/N150-Run.sh').read_text()

    def function(name):
        start = once(source, name+'() {')
        stop = source.index('\n', start) if name == 'log' else source.index('\n}', start)+2
        return source[start:stop]

    # Ask through the production run() directly. A pipeline or $(...)
    # would change the team relationship under test.
    start = once(source, 'retained_view keepactive ')
    back = once(source, 'retained_view keepback ')
    if start >= back:
        raise ValueError('out-of-order retained commands')
    active = source[start:source.index('; then\n', start)]
    returned = source[back:source.index(' || return 1\n', back)]
    lines = ['#!/bin/bash', 'set -u', 'set -f', 'export LC_ALL=C', 'bin=./probe',
             'retained_team= retained_thread=', function('log'), function('run'),
             function('retained_view'), 'echo started >>state',
             active+' || { echo active_error >>state; exit 23; }',
             returned+' || { echo return_error >>state; exit 24; }',
             'echo accepted >>state', 'echo "BASH=accepted same=$retained_team/$retained_thread"']
    (tmp/'run.sh').write_text('\n'.join(lines)+'\n')


def kit(tmp):
    # Share the Interface Kit model with check-retained-window.sh. The
    # launcher test supplies its own process lookup, request and reply.
    source = (HERE.parent/'retained-window.cpp').read_text()
    before = once(source, 'constexpr int owner=')
    after = once(source, 'static void snooze(int us)')
    end = once(source, 'int BMessenger::SendMessage(')
    model = source[:before]+source[after:end]
    for old, new in [
        ('static bool relay(BMessage*);', ''),
        ('static void snooze(int us) { assert(us>0); }',
         'static void snooze(int); static bool pendingDraw=false;'),
        ('if (fault!=NoReturnDraw) Draw({0,0,95,63});',
         'if (fault!=NoReturnDraw) pendingDraw=true;'),
        ('if (shows==1 && fault!=MissingDraw) view->Draw({0,0,95,63});',
         'if (shows==1 && fault!=MissingDraw) pendingDraw=true;'),
    ]:
        once(model, old)
        model = model.replace(old, new)
    (tmp/'kit.inc').write_text(model)
    for name in 'Application Bitmap Message Messenger OS Screen View Window'.split():
        (tmp/(name+'.h')).touch()


def main():
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work).resolve()
        launcher(tmp)
        script(tmp)
        kit(tmp)
        sp.run([os.environ.get('CXX', 'g++'), '-std=gnu++17', '-Wall', '-Wextra', '-Wshadow',
                '-Werror', '-fno-rtti', '-fno-exceptions', '-g', '-O1', '-fsanitize=address,undefined',
                '-fno-sanitize-recover=all', '-fno-pie', '-no-pie', '-I', tmp, '-I', APP,
                HERE/'probe.cpp', '-pthread', '-o', 'probe'], cwd=tmp, check=True)
        env = os.environ.copy()
        env.pop('BASH_ENV', None)
        sys.stdout.flush()
        sp.run(['./probe'], cwd=tmp, check=True, env=env, timeout=30)
        # Neither cancelled dialog may have launched the script. Check
        # Bash independently of the launcher's own Session::close verdict.
        if (tmp/'state').read_text().splitlines() != [
                'started', 'accepted', 'started', 'return_error', 'started', 'active_error']:
            raise ValueError('Bash started unexpectedly or accepted a failed comparison')
        print('HOST_USER_PATH=PASS cases=5 shell=real parent=real BMessenger=model '
              'BScreen=model exposures=deferred GPU=NOT_RUN')


if __name__ == '__main__':
    main()
