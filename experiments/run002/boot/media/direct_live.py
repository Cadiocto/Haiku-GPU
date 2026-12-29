# SPDX-License-Identifier: MIT
"""Same-revision Direct application for desktop Live. No global installation."""
import os
from pathlib import Path
import runpy
import sys
import tempfile

import probes

INTEGRATION = Path(__file__).resolve().parents[2] / 'integration'
sys.path.insert(0, str(INTEGRATION))
import direct_payload as app

BASE = 'data/n150-direct/'
NOTICE = BASE + 'Direct-NOTICE.txt'
SOURCE = BASE + 'direct-source.tar.gz'
LOCAL = {app.PLAYER, app.KIT, app.PLUGIN, NOTICE, SOURCE}
ALL = LOCAL | {app.WORKER}
FILES = ('DIRECT.sha256', 'inputs.txt', 'baseline.sha256', 'DIRECT-SOURCES.sha256',
         'direct-source.tar.gz', app.HPKG, *app.FILES.values())
HEADERS = ('DIRECT-HEADERS.sha256', 'direct-ffmpeg-headers.tar.gz')


def enabled():
    flag = os.environ.get('TL18_PROFILE', '0')
    if flag not in ('0', '1'):
        raise ValueError('bad TL18_PROFILE')
    return flag == '1'


def collect(components, candidate, va):
    folder = components/'native-direct'
    if not folder.exists() and components.name == 'native-components':
        folder = components.parent/'native-direct'
    va.require(not folder.is_symlink() and folder.is_dir(), 'missing Direct component')
    parts = probes.files(folder, FILES[0], FILES[1:], va)
    va.require(parts['inputs.txt'].decode().splitlines()[:3] == [
        'CANDIDATE='+candidate, 'RENKUOS_SOURCE='+va.OS_PIN, 'COMPILER='+va.IMAGE],
        'Direct Live provenance')
    baseline = components/'media'
    contents = app.payload(folder, baseline)
    app.verify(contents, parts[app.HPKG])
    with tempfile.TemporaryDirectory() as work:
        for name, leaf in app.FILES.items():
            va.require(parts[leaf] == contents[name], 'Direct member mismatch '+name)
            (Path(work)/leaf).write_bytes(parts[leaf])
        runpy.run_path(str(INTEGRATION/'verify-direct.py'))['verify'](Path(work), baseline)
    print('DIRECT_LIVE_INPUT=PASS SOURCE='+candidate+' PRIVATE_ELF=4 AUTOSTART=0')
    return members(contents, parts["direct-source.tar.gz"])


def members(contents, sources):
    data = {name: contents[name] for name in app.FILES}
    data[NOTICE] = contents[app.LICENSE]
    data[SOURCE] = sources
    return data


def present(payload):
    names = {path for path in payload if path.startswith(BASE) or path == app.WORKER}
    if not names:
        return False
    if names != ALL:
        raise ValueError('incomplete or unexpected Direct Live members')
    return True


def jam():
    # Keep libmedia in the application's own loader scope. The worker instead
    # lives beside the VA, FFmpeg and EGL aliases in data/n150-va.
    groups = {}
    for path in sorted(LOCAL):
        groups.setdefault(str(Path(path).parent).replace('/', ' '), []).append(Path(path).name)
    lines = ['# Manual Direct player, separate from apps/MediaPlayer.']
    for directory, files in sorted(groups.items()):
        targets = ' '.join('<tl18-direct-files>'+name for name in files)
        lines.append('SEARCH on '+targets+' = [ FDirName $(HAIKU_TOP) data system data n150-va-files ] ;')
        lines.append('AddFilesToPackage '+directory+' : '+targets+' ;')
    return '\n'.join(lines)+'\n'


def routes(tree, owners, va):
    """Check actual providers in the active package set, without replacing tree entries."""
    for name in ALL:
        mode = 0o755 if name in app.FILES else 0o644
        va.require(owners.get(name) == 'haiku' and tree.files.get(name) == mode,
                   'wrong Direct owner or mode '+name)
        va.require((name in tree.images) == (name in app.FILES), 'wrong Direct file type '+name)
    for name in (app.PLAYER, app.PLUGIN):
        va.require('libmedia.so' in tree.images[name].needed and
                   tree.provider(name, 'libmedia.so', app.PLAYER) == app.KIT,
                   'wrong app-local Media Kit '+name)
    va.require(tree.provider(va.PLAYER, 'libmedia.so', va.PLAYER) == 'lib/libmedia.so',
               'stock Media Kit changed')
    for lib in (va.UTIL, va.CODEC, 'libavfilter.so.9', 'libavformat.so.60',
                'libswscale.so.7', 'libswresample.so.4'):
        provider = tree.provider(app.PLUGIN, lib, app.PLAYER)
        va.require(lib in tree.images[app.PLUGIN].needed and provider.startswith('lib/')
                   and owners.get(provider) == 'ffmpeg6', 'Direct plugin needs system '+lib)
    for lib in (*va.PRIVATE, *va.mesa.LIBS):
        va.require(tree.provider(app.WORKER, lib, app.WORKER) == va.BASE+lib,
                   'worker resolved outside private runtime '+lib)
    for lib in va.PRIVATE:
        va.require(lib in tree.images[app.WORKER].needed, 'worker missing '+lib)
    for script in tree.config.values():
        va.require(b'n150-direct/' not in script and b'n150-va-direct' not in script,
                   'unexpected Direct startup')
    print('DIRECT_LIVE_ROUTES=PASS STOCK_MEDIAKIT=UNCHANGED DIRECT_ELF=4 AUTOSTART=0 GPU=NOT_RUN')
