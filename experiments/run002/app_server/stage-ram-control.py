#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Add the explicit app_server session command to a verified RAM profile."""
import argparse
from hashlib import sha256
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
APP = Path('src/servers/app')
PINS = {
    'Desktop.cpp': 'c2bbbb1f8debb7ffa265177aff7282f5b238097e3b0ee07dc6c7c1ed309529b3',
    'Desktop.h': 'fe058ddd04cc0803020a003950ee3df03290eb876c949051ea75694890eb299c',
    'N150DesktopRun.cpp': 'e29634e91dd72f3578454214fac6e2f43f13c9a6ec7b6577de4ed108e596b0dd',
    'drawing/N150Qualification.h': '5776f842ae37a2544eaac326b5b312bbfe24f82680877656eff8e80eb40c2ed3',
}
TOOL = '''
int panelCommand(bool start)
{
    n150_command::Call call;
    bool ok=false;
    if (call.open(start ? n150_command::Start:n150_command::Stop)) {
        status_t init=B_ERROR;
        BApplication app(n150_command::signature,&init);
        if (init==B_OK && app.InitCheck()==B_OK) {
            int status;
            while (!(status=call.poll())) snooze(10000);
            ok=status==1;
        }
    }
    printf("TL18_PANEL %s ok=%u\\n",start ? "start":"stop",unsigned(ok));
    return ok ? 0:1;
}
'''


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def replace(text, old, new):
    require(text.count(old) == 1, 'source changed ' + old)
    return text.replace(old, new)


def stage(tree, manifest):
    entries = {}
    before = manifest.read_bytes()
    for line in before.decode().splitlines():
        code, name = line.split('  ', 1)
        rel = Path(name)
        p = tree / rel
        require(rel not in entries and APP in rel.parents and name == str(rel)
                and '..' not in rel.parts and not rel.is_absolute() and p.resolve() == p
                and p.is_file() and p != manifest and sha256(p.read_bytes()).hexdigest() == code,
                'input drift ' + name)
        entries[rel] = code
    require(len(entries) == 34, 'need RAM profile')
    for name, code in PINS.items():
        require(entries.get(APP / name) == code, 'unexpected input ' + name)
    require(entries.get(APP / 'drawing/RamPanelAbi.h') ==
            sha256((HERE.parent/'owner/RamPanelAbi.h').read_bytes()).hexdigest(), 'wrong ABI')
    extra = APP / 'drawing/N150PanelCommand.h'
    require(not (tree / extra).exists() and (tree / extra).resolve() == tree / extra,
            'command output exists')
    header, server, tool = [APP / p for p in ('Desktop.h', 'Desktop.cpp', 'N150DesktopRun.cpp')]
    old = {rel: (tree / rel).read_text() for rel in (header, server, tool)}
    inc = '#include "drawing/N150PanelCommand.h"\n'
    key = 'fCompositionClosed = false;'
    hook = '\t\t\t\tfApplications.AddItem(app.Detach());\n\t\t\t\tfApplicationsLock.Unlock();'
    output = {
        header: replace(old[header], key, key + '\n\t\t\tuint32\t\t\t\tfPanelCommandState = 0;'),
        server: replace(replace(old[server], '#include "Desktop.h"\n', '#include "Desktop.h"\n' + inc),
            hook, hook + '''
                n150_command::dispatch(*this, fPanelCommandState, appSignature,
                    clientTeamID, clientReplyPort, clientLooperPort);'''),
        tool: replace(replace(replace(old[tool], '#include "N150Qualification.h"\n',
            '#include "N150Qualification.h"\n' + inc), 'int manual(uint32_t op)',
            TOOL + '\nint manual(uint32_t op)'), 'if (suite::requested(argc,argv))',
            '''if (argc==2 && !strcmp(argv[1],"--start-desktop")) return panelCommand(true);
    if (argc==2 && !strcmp(argv[1],"--stop-desktop")) return panelCommand(false);
    if (suite::requested(argc,argv))''')
    }
    created = False
    try:
        with (tree / extra).open('xb') as f:
            created = True
            f.write((HERE / extra.name).read_bytes())
        for rel, text in output.items():
            (tree / rel).write_text(text)
        for rel in (*output, extra):
            entries[rel] = sha256((tree / rel).read_bytes()).hexdigest()
        manifest.write_text(''.join(f'{entries[p]}  {p}\n' for p in sorted(entries)))
        subprocess.run(['sha256sum', '--quiet', '-c', manifest], cwd=tree, check=True)
    except BaseException:
        for rel, text in old.items():
            (tree / rel).write_text(text)
        if created:
            (tree / extra).unlink()
        manifest.write_bytes(before)
        raise
    print('RAM_CONTROL_STAGED files=35 endpoint=AS_CREATE_APP hardware=NOT_RUN')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('tree', type=Path)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('--stage-ram-control', action='store_true', required=True)
    args = parser.parse_args()
    require(args.tree.is_dir() and args.manifest.is_file() and not args.manifest.is_symlink(),
            'need a disposable tree and RAM manifest')
    stage(args.tree.resolve(), args.manifest.resolve())
