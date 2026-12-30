#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""TL06 disposable minimum-anyboot composition, RenkuOS/Source 1bc93cc8."""
from hashlib import sha256
from pathlib import Path
import os
import re
import sys


LIBS = ('libgame.so', 'libmail.so', 'libmedia.so', 'libscreensaver.so')
MINIMUM = 'build/jam/images/definitions/minimum'
PACKAGE = 'build/jam/packages/Haiku'
BLANKER = 'src/bin/screen_blanker/Jamfile'
SYSTEM = 'data/launch/system'
USER = 'data/launch/user'
DESKBAR = 'data/system/boot/first_login/default_deskbar_items.sh'
BOOTSCRIPT = 'data/config/boot/UserBootscript'

# Refuse drift before touching any of the disposable checkout's files.
INPUTS = {
    MINIMUM: 'b526f4cdfd73307b67bc89bd5e0b4ca71cbe72e19c68b3816992ab6fb3ce7971',
    PACKAGE: '88253f32d125b6a78174b9d0aa775e4c7cb40dcd4591fd3823e4a66f4065a435',
    BLANKER: '6cff47264ad8dbb831525dbf20cd58e5e7fc8f55e5c6ff8dd044b5629b26eb17',
    SYSTEM: '9e1b356077639df19d7a13e0f5e4bffc6de4cb2cdd5ea7b172e613b6cd210b72',
    USER: '0051818fb6fdbd2713d2c3b3e538f758a84e6275f734ee31ee6c49f57b29e673',
    DESKBAR: 'df8f6d9c8bdfeaa1bc2e3f215effddc433f1c2c455cf8034b868fb6605497d58',
    BOOTSCRIPT: '77506ec3e3711f29b8433dd31442ad128b0e511cd4bb3c39b5a957ea00c1dd4b',
}


# Fingerprints at the end of stage-image-bcs0, before the stock graphics
# placeholder is replaced by select-candidate-bcs0-live.
STAGED = {
    MINIMUM: '3ec2b4ad5c4c3814fa6a8045d300e96e3b4da303faa0e1f957ff80065d30ce55',
    PACKAGE: 'd77ff1c91e8e494a959a34c5f48a7fd20ab96b07c0c8ebb375da2afb84d4d989',
    BLANKER: '6332a6d46c5da998d9b8be344ba094517e5029c93c64e0ee677d2e67f6179b36',
    SYSTEM: '8464767592e90aeba266ca42f9a2467ba2dcc3a9bbdec134898fafbec1380d90',
    USER: '5fad3ccb13ae45e3d22f48d90fba342acba1bf199a5d9bbe5b8b66019d3c2504',
    DESKBAR: 'f7051c834cfadcfbabb2e9be099b9509f64fad537cb7f4530bc0db125c2b4607',
}


# The minimum image already installs this file under home/config/settings.
# Preserve a single history segment. The larger file limits the chance of
# losing the early owner ledger during a long desktop session. EFI can
# supply its own debug ring, in which case the fallback buffer is unused.
KERNEL = 'data/settings/kernel/drivers/kernel'
LOG_SETTINGS = ('\n# TL18 Live log retention. Defaults for other driver settings are unchanged.\n'
                'syslog_max_size 8388608\nsyslog_buffer_size 262144\n')
if os.environ.get('TL18_PROFILE') == '1':
    INPUTS[KERNEL] = '2caa8947b6373f1cd86192b42dd821d9af6c5c1ed454518408663cb9713608f6'
    STAGED[KERNEL] = '57c679f72096738f2bd3a4d55df442c349b42fef5f7641262c212eccd7b2a542'


def once(text, anchor, replacement):
    if text.count(anchor) != 1:
        raise ValueError('unexpected minimum anchor: ' + anchor)
    return text.replace(anchor, replacement)


def omit_job(text, target):
    # These pinned, optional jobs are leaf stanzas with a single launch.
    pattern = (r'(?m)^([ \t]*)(?:service|job) [^ \n]+ \{\n'
               r'\1\tlaunch /system/' + re.escape(target) + r'\n[^{}]*?^\1\}\n\n')
    text, count = re.subn(pattern, '', text)
    if count != 1:
        raise ValueError('unexpected launch stanza: ' + target)
    return text


def stage(root):
    data = {}
    for name, digest in INPUTS.items():
        path = root / name
        raw = path.read_bytes()
        if path.is_symlink() or sha256(raw).hexdigest() != digest:
            raise ValueError('unexpected minimum input: ' + name)
        data[name] = raw.decode()

    # Stock runtime kits needed even on the stripped desktop. No test
    # renderer or GPU media service is part of this dependency closure.
    anchor = '\t\t\tlibdevice.so\n'
    data[MINIMUM] = once(data[MINIMUM], anchor,
                         anchor + ''.join('\t\t\t' + name + '\n' for name in LIBS))
    # minimum has no less package. Do not ship a broken executable alias.
    data[PACKAGE] = once(data[PACKAGE], 'AddSymlinkToPackage bin : less : more ;\n', '')
    # Keep both the input filter and screen_blanker. The stock executable
    # imports no GL symbols, and minimum ships no GL screen savers.
    data[BLANKER] = once(data[BLANKER], '\t[ BuildFeatureAttribute mesa : library ]\n', '')

    # Include the desktop consumer, the media kit services and the
    # ffmpeg plugin in the data-translator package. No automatic playback.
    image = data[MINIMUM]
    image = once(image, '\tAboutSystem\n', '\tAboutSystem\n\tMediaPlayer\n')
    image = once(image, '\tlaunch_daemon\n',
                 '\tlaunch_daemon\n\tmedia_addon_server\n\tmedia_server\n')
    image = once(image, 'SYSTEM_ADD_ONS_MEDIA = ;',
                 'SYSTEM_ADD_ONS_MEDIA = mixer.media_addon ;')
    data[MINIMUM] = once(image, 'SYSTEM_ADD_ONS_MEDIA_PLUGINS =  ;',
                         'SYSTEM_ADD_ONS_MEDIA_PLUGINS = [ FFilterByBuildFeatures ffmpeg@ffmpeg ] ;')
    for target in ('servers/midi_server',
                   'servers/print_server', 'bin/cddb_lookup'):
        data[SYSTEM] = omit_job(data[SYSTEM], target)
    for target in ('apps/LaunchBox', 'servers/mail_daemon'):
        data[USER] = omit_job(data[USER], target)
    # FirstBootPrompt is absent, so preserve the original desktop branch.
    # SettingsParser::RunConverter accepts the direct target form.
    user, marker, _ = data[USER].partition('target first_boot {')
    if not marker:
        raise ValueError('no first_boot in pinned launch configuration')
    data[USER] = user + 'target installer {\n\tjob x-vnd.Haiku-Installer\n}\n\nrun desktop\n'
    # Preserve the two previously qualified deskbar items.
    data[DESKBAR] = ('#!/bin/sh\n\n/boot/system/apps/ProcessController -deskbar\n'
                     '/boot/system/apps/NetworkStatus --deskbar\n')
    if KERNEL in data:
        data[KERNEL] += LOG_SETTINGS
    for name, text in data.items():
        if name != BOOTSCRIPT:
            (root / name).write_text(text)


if __name__ == '__main__':
    stage(Path(sys.argv[1]))
