#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Read the pristine anyboot ISO. Never mount, execute or ldd guest code.

Static checks for the pinned x86_64 minimum layout. See RenkuOS/Source
1bc93cc8 packagefs/volume/Volume.cpp, src/system/runtime_loader/{runtime_loader,
elf_load_image,elf}.cpp and data/system/boot/SetupEnvironment. Extra package
states, deployment overlays or unmodelled loader inputs require review.
"""
import argparse
from dataclasses import dataclass, field
import mmap
import os
from pathlib import Path
import posixpath
import re
import subprocess
import sys
import tempfile

from anyboot_hpkg import BFS, Package, require, sha
from minimum_live import BOOTSCRIPT, DESKBAR, INPUTS, KERNEL, LIBS, STAGED, SYSTEM, USER


CONFIG = {
    'data/launch/system': STAGED[SYSTEM],
    'data/user_launch/user': STAGED[USER],
    'boot/first-login/default_deskbar_items.sh': STAGED[DESKBAR],
    'boot/SetupEnvironment': '28683168a734a3cf4fda505927f3ee496834df66aba4dc5acf4534c520f9aa6b',
    'boot/PostInstallScript': 'abdfb2753047a18903941e95876369cd09962de65d3560553d6bdf980085d4fa',
}
ROOTS = (
    'runtime_loader', 'servers/launch_daemon', 'servers/input_server', 'servers/app_server',
    'apps/MediaPlayer', 'servers/media_server', 'servers/media_addon_server',
    'Deskbar', 'Tracker', 'apps/Installer', 'apps/ProcessController', 'apps/NetworkStatus',
    'add-ons/input_server/devices/keyboard', 'add-ons/input_server/devices/mouse',
    'add-ons/input_server/filters/screen_saver', 'bin/screen_blanker',
    'add-ons/accelerants/intel_extreme.accelerant',
    'add-ons/accelerants/intel_extreme_n150.accelerant',
    'bin/sh', 'bin/open', 'bin/ln', 'bin/mv', 'bin/rm', 'bin/sync', 'bin/sleep',
    'bin/locale', 'bin/id', 'bin/uname', 'bin/finddir', 'bin/listimage',
    'bin/n150-report', 'bin/n150-candidate-report',
)


def active_packages(installed, activation):
    # Volume::_AddInitialPackages falls back to all packages if the file is
    # absent. An ambiguous/corrupt state is not acceptable on a fresh Live.
    if activation is None:
        return sorted(installed)
    require(len(activation) <= 10 * 1024 * 1024, 'oversize activation file')
    names = [name for name in activation.decode().split('\n') if name]
    require(names and len(set(names)) == len(names)
            and all(len(n.encode()) < 256 and n in installed for n in names),
            'invalid activation file')
    return names


def inspect_bfs(bfs):
    def directory(path):
        inode = bfs.root
        for part in path.split('/'):
            inode = bfs.directory(inode)[part]
        return {k: v for k, v in bfs.directory(inode).items() if k not in ('.', '..')}

    home = directory('home')
    require('Desktop' in home, 'no Desktop for capture')
    directory('home/Desktop')
    boot = directory('home/config/settings/boot')
    require('UserSetupEnvironment' not in boot and 'launch' not in boot,
            'unexpected user environment or additional startup jobs')
    for base in ('system', 'home/config'):
        # No shadows ahead of /boot/system/lib, no package or user overrides.
        require(not {'bin', 'lib', 'add-ons', 'data', 'apps', 'servers'} & directory(base).keys(),
                'unexpected overlay in ' + base)
        require(not {'launch', 'user_launch', 'packages'} & directory(base + '/settings').keys(),
                'startup or activation overrides')
        pending = [base + '/non-packaged/add-ons']
        seen = set()
        while pending:
            subdir = pending.pop()
            for item, ino in directory(subdir).items():
                require(ino not in seen, 'invalid add-on subtree')
                seen.add(ino)
                # Stock Live has only empty directory skeletons here.
                pending.append(subdir + '/' + item)
        for sub in ('bin', 'lib'):
            require(not directory(base + '/non-packaged/' + sub), 'non-packaged ' + sub)
        require(not {'launch', 'user_launch'} & directory(base + '/non-packaged/data').keys(),
                'non-packaged launch configuration')
    require(not directory('home/config/packages'), 'additional user packages')
    pkgs = directory('system/packages')
    installed = {name for name in pkgs if name.endswith('.hpkg')}
    require(installed and pkgs.keys() - installed <= {'administrative'}, 'unknown package state')
    activation = None
    if 'administrative' in pkgs:
        admin = directory('system/packages/administrative')
        require(admin.keys() <= {'activated-packages'}, 'unexpected saved packages state')
        if admin:
            activation = bfs.stream(admin['activated-packages'])
    active = active_packages(installed, activation)
    print('ACTIVATION=%s ACTIVE=%d INSTALLED=%d' %
          ('list' if activation is not None else 'all', len(active), len(installed)))
    return {name: pkgs[name] for name in active}, bytes(bfs.stream(boot['UserBootscript']))


@dataclass
class Image:
    needed: tuple = ()
    soname: str = ''
    search: str = ''
    versions: dict = field(default_factory=dict)
    provides: set = field(default_factory=set)
    imports: set = field(default_factory=set)
    exports: set = field(default_factory=set)


def read_image(data, path, temp):
    temp.write_bytes(data)
    result = subprocess.run(['readelf', '-WldrV', '--dyn-syms', str(temp)], check=True,
                            capture_output=True, env={**os.environ, 'LC_ALL': 'C'}, text=True)
    require(not result.stderr, 'readelf ' + path + ': ' + result.stderr)
    out = result.stdout
    require(' LOAD ' in out and ' DYNAMIC ' in out and ' INTERP ' not in out
            and '(STRTAB)' in out and '(SYMTAB)' in out, 'unexpected user ELF ' + path)

    def tags(name):
        values = re.findall(r'\(' + name + r'\).*?\[([^\]]+)\]', out)
        require(len(values) == out.count('(' + name + ')'), 'malformed ' + name)
        return values

    def single(name):
        values = tags(name)
        require(len(values) <= 1, 'duplicate ' + name)
        return values[0] if values else ''

    image = Image(tuple(tags('NEEDED')), single('SONAME'), single('RUNPATH') or single('RPATH'))
    require("Symbol table '.dynsym'" in out, 'missing dynamic symbols ' + path)
    # A linker can retain unreferenced UND labels (e.g. libnetwork).
    # Only relocations actually require a symbol at load time.
    strong, relocated = {}, set()
    for line in out.splitlines():
        fields = line.split()
        if len(fields) >= 3 and fields[2].startswith('R_X86_64_'):
            relocated.add(int(fields[1], 16) >> 32)
        if len(fields) >= 8 and fields[4] in ('GLOBAL', 'WEAK', 'UNIQUE'):
            symbol = fields[7]
            if fields[6] == 'UND':
                if fields[4] != 'WEAK':
                    strong[int(fields[0].rstrip(':'))] = symbol
            elif fields[5] in ('DEFAULT', 'PROTECTED'):
                image.exports.add(symbol.replace('@@', '@'))
                if '@@' in symbol:
                    image.exports.add(symbol.split('@@')[0])
        if 'Rev:' in line and 'Index:' in line:
            image.provides.add(line.split('Name: ', 1)[1].strip())
        elif 'File:' in line and 'Cnt:' in line:
            lib = line.split('File: ', 1)[1].split()[0]
            require(lib in image.needed, 'version reference outside DT_NEEDED ' + path)
            image.versions[lib] = set()
        elif 'Name:' in line and 'Version:' in line:
            image.versions[lib].add(line.split('Name: ', 1)[1].split()[0])
    image.imports = {strong[index] for index in relocated & strong.keys()}
    return image


ISC = 'data/licenses/ISC'
SPEEX = 'data/licenses/Speex'
NOTICE_PATHS = {
    ISC: {'haiku': None, 'libass': 'libass-0.17.5-2-x86_64.hpkg'},
    SPEEX: {'speex': 'speex-1.2.1-2-x86_64.hpkg',
            'speexdsp': 'speexdsp-1.2.1-1-x86_64.hpkg'},
}


class Tree:
    def __init__(self):
        self.files = {}
        self.file_owner = {}
        self.notices = {path: {} for path in NOTICE_PATHS}
        self.links = {}
        self.packages = set()
        self.images = {}
        self.config = {}
        self.kernel_count = 0
        self.kernel_images = {}
        self.development_alias = None

    def record_notice(self, path, package_name, key, meta, package):
        # Limit the exception to exact data files and their known owners.
        group = self.notices[path]
        expected = NOTICE_PATHS[path]
        label = path.rsplit('/', 1)[1]
        require(package_name in expected and package_name not in group and
                expected[package_name] in (None, key), 'ambiguous overlay ' + path + ' ' + key)
        require(meta.get(1, 0) == 0 and meta.get(2, 0o644) == 0o644
                and 13 in meta and 14 not in meta, 'invalid notice ' + key)
        data = package.file(path)
        require(0 < len(data) <= 65536 and not data.startswith(b'#!')
                and data.strip() and all(c.isprintable() or c in '\t\r\n'
                                         for c in data.decode('utf-8')),
                'invalid notice text ' + key)
        digest = sha(data)
        print(label + '_MEMBER=' + key, 'SHA256=' + digest, 'PATH=' + path,
              'TYPE=file MODE=0644 BYTES=' + str(len(data)))
        if group:
            owner, prior = next(iter(group.values()))
            print(label + '_OVERLAY=' + ('SAME' if prior == data else 'DIFFERENT'),
                  owner, sha(prior), key, digest)
        group[package_name] = (key, data)
        return len(group) == 2

    def verify_notices(self, output=None):
        for path, group in self.notices.items():
            label = path.rsplit('/', 1)[1]
            if path == ISC or group or self.packages.intersection(NOTICE_PATHS[path]):
                require(group.keys() == NOTICE_PATHS[path].keys(), 'missing ' + label + ' notice')
        if output is not None:
            output.mkdir()
            for path, group in self.notices.items():
                for owner, (_, data) in group.items():
                    target = output / (path.rsplit('/', 1)[1] + '.' + owner)
                    with target.open('xb') as f:
                        f.write(data)
                    require(target.read_bytes() == data, 'notice copy differs ' + owner)

    def add(self, key, package, temp):
        info = package.file('.PackageInfo').decode()
        package_name = re.search(r'(?m)^name\s+(\S+)', info).group(1)
        version = re.search(r'(?m)^version\s+(\S+)', info).group(1)
        ident = package_name + '-' + version
        require(package_name not in self.packages and
                key in (ident + '-x86_64.hpkg', ident + '-any.hpkg'), 'unexpected package ' + key)
        self.packages.add(package_name)
        # /packages/<versioned-name>/.self points back to the installation.
        self.links['/packages/' + ident + '/.self'] = '/boot/system'
        for name, meta in package.entries.items():
            original = name
            kind = meta.get(1, 0)
            require(kind in (0, 1, 2), 'unknown HPKG file type')
            require(not any(name.startswith(p + '/') for p in NOTICE_PATHS)
                    and (name not in ('data', 'data/licenses') or kind == 1),
                    'invalid license path ' + name)
            if name in NOTICE_PATHS and self.record_notice(name, package_name, key, meta, package):
                continue
            if kind == 1:
                continue
            if name in self.files:
                # The stock clear command ships twice. Check both ELF closures
                # independently. It is not a loader, provider or boot target.
                if name == 'bin/clear':
                    name = name + '@' + package_name
                elif name in ('.PackageInfo', 'data/licenses/Zlib', 'documentation/info/dir'):
                    continue
                else:
                    raise ValueError('ambiguous overlay ' + name + ' '
                                     + self.file_owner.get(name, '?') + ' ' + key)
            require(not name.startswith(('settings/launch/', 'settings/user_launch/', 'settings/packages/')),
                    'package startup override ' + name)
            self.files[name] = meta.get(2, 0o644)
            self.file_owner[name] = key
            if kind == 2:
                require(not name.startswith(('data/launch/', 'data/user_launch/', 'boot/first-login/')),
                        'symlinked launch configuration ' + name)
                link = '/boot/system/' + name
                self.links[link] = meta[14]
                if (package_name == 'gcc_syslibs' and name == 'lib/libsupc++.so'
                        and meta[14] == '/packages/gcc-' + version + '/.self/lib/libstdc++.so'):
                    self.development_alias = link
                continue
            if 13 not in meta:
                require(not name.startswith(('data/launch/', 'data/user_launch/', 'boot/first-login/')),
                        'empty launch configuration ' + name)
                continue
            data = package.file(original)
            if name in CONFIG or name.startswith(('data/launch/', 'data/user_launch/', 'boot/first-login/')):
                self.config[name] = data
            if name in ('apps/MediaPlayer', 'add-ons/media/plugins/ffmpeg'):
                print('MEDIA_SHA256=' + sha(data), name)
                if name == 'apps/MediaPlayer':
                    require(b'n150_va_stage_bitmap_v1\0' in data, 'wrong MediaPlayer build')
            if not data.startswith(b'\x7fELF'):
                continue
            require(data[4:7] == b'\x02\x01\x01' and data[16:20] in
                    (b'\x02\0>\0', b'\x03\0>\0'), 'wrong ELF class or architecture ' + name)
            if name.startswith('add-ons/kernel/') or name == 'kernel_x86_64':
                self.kernel_count += 1
                self.kernel_images[name] = sha(data)
            else:
                self.images[name] = read_image(data, name, temp)

    def resolve(self, path):
        require(path.startswith('/'), 'relative search path ' + path)
        pending = path.split('/')
        here = []
        hops = 0
        while pending:
            part = pending.pop(0)
            if part in ('', '.'):
                continue
            if part == '..':
                if here:
                    here.pop()
                continue
            full = '/' + '/'.join(here + [part])
            target = {'/system': '/boot/system', '/bin': '/boot/system/bin'}.get(full)
            target = self.links.get(full, target)
            if target is None:
                here.append(part)
                continue
            hops += 1
            require(hops <= 16 and target, 'invalid symlink chain ' + path)
            if target.startswith('/'):
                here.clear()
            pending = target.split('/') + pending
        member = '/'.join(here[2:])
        if here[:2] == ['boot', 'system'] and member in self.files:
            return member
        return None

    def provider(self, requester, dependency, program):
        if dependency == '_APP_':
            host = None
            if requester.startswith('add-ons/input_server/'):
                host = 'servers/input_server'
            elif requester.startswith('add-ons/Network Settings/'):
                host = 'preferences/Network'
            require(host in self.images and self.images[host].soname == '_APP_',
                    'no matching host for ' + requester)
            return host
        options = []
        if '/' in dependency:
            require(dependency.startswith('/'), 'cwd-relative dependency ' + dependency)
            options.append(dependency)
        leaf = posixpath.basename(dependency)
        origin = '/boot/system/' + posixpath.dirname(requester)
        app = '/boot/system/' + posixpath.dirname(program)
        search = self.images[requester].search
        # The verified Live has no user or non-packaged library providers.
        # These are the remaining paths in both initial and desktop modes.
        paths = re.split('[:;]', search) if search else []
        for directory in paths + ['%A/lib', '/boot/system/lib']:
            if directory.startswith('$ORIGIN'):
                directory = origin + directory[7:]
            elif directory.startswith('%A'):
                directory = app + directory[2:]
            require(directory.startswith('/'), 'unsupported DT_RPATH ' + directory)
            options.append(directory + '/' + leaf)
        for option in options:
            provider = self.resolve(option)
            if provider is None:
                continue
            require(provider in self.images, 'non-ELF shadow ' + provider)
            lib = self.images[provider]
            # ncurses6 ships an intentional compatibility symlink.
            expected = {'libncurses.so.6': 'libncursesw.so.6'}.get(leaf, leaf)
            require(lib.soname in (leaf, expected), 'wrong SONAME for ' + leaf + ': ' + provider)
            missing = self.images[requester].versions.get(dependency, set()) - lib.provides
            require(not missing, 'missing versions ' + provider + ' ' + str(sorted(missing)))
            return provider
        raise ValueError('unresolved ' + dependency + ' <- ' + requester)

    def closure(self):
        edges = set()
        errors = set()
        for root in sorted(self.images):
            program = root
            if root.startswith('add-ons/input_server/'):
                program = 'servers/input_server'
            elif root.startswith('add-ons/Network Settings/'):
                program = 'preferences/Network'
            elif root.startswith('add-ons/accelerants/'):
                program = 'servers/app_server'
            pending, done = [root], set()
            complete = True
            while pending:
                node = pending.pop()
                if node in done:
                    continue
                done.add(node)
                for lib in self.images[node].needed:
                    try:
                        provider = self.provider(node, lib, program)
                        edges.add((node, lib, provider))
                        pending.append(provider)
                    except ValueError as error:
                        complete = False
                        errors.add(str(error))
            # Shared libraries are loaded into an application scope, never
            # executed as independent processes. Check all their strong
            # relocations in each executable/add-on closure using them.
            if complete and not root.startswith('lib/'):
                unmatched = set().union(*(self.images[member].imports for member in done))
                for member in done:
                    unmatched.difference_update(self.images[member].exports)
                if unmatched:
                    errors.add('unresolved symbols ' + root + ': ' + str(sorted(unmatched)[:4]))
        return edges, errors


def verify_boot(tree, script, capture):
    errors = set()
    for path in tree.config.keys() | CONFIG.keys():
        if path not in tree.config or sha(tree.config[path]) != CONFIG.get(path):
            errors.add('startup configuration drift ' + path)
    targets = set(ROOTS)
    for name in ('data/launch/system', 'data/user_launch/user'):
        for target in re.findall(r'(?m)^\s*launch\s+(\S+)', tree.config.get(name, b'').decode()):
            member = tree.resolve(target)
            if member is None:
                errors.add('missing launch ' + target)
            else:
                targets.add(member)
    for name in sorted(targets):
        member = tree.resolve('/boot/system/' + name)
        if member not in tree.images or not tree.files[member] & 0o111:
            errors.add('missing executable ' + name)
    for name in LIBS + ('libroot.so',):
        if 'lib/' + name not in tree.images or tree.images['lib/' + name].soname != name:
            errors.add('missing stock library ' + name)
    if not tree.files.get('boot/first-login/default_deskbar_items.sh', 0) & 0o111:
        errors.add('first-login setup is not executable')
    blanker = tree.images.get('bin/screen_blanker')
    if blanker and any(lib.startswith('libGL') for lib in blanker.needed):
        errors.add('unexpected screen_blanker graphics dependency')
    loader = tree.images.get('runtime_loader')
    if not loader or loader.soname != 'runtime_loader' or loader.needed:
        errors.add('invalid runtime_loader')
    prefix, marker, tail = script.partition(b'# CP37D_BCS0_CAPTURE_BEGIN')
    if (sha(prefix) != INPUTS[BOOTSCRIPT] or marker + tail != capture.rstrip() + b'\n'
            or script.count(marker) != 1):
        errors.add('unexpected UserBootscript or capture')
    return errors


def check_log_settings(bfs):
    if KERNEL not in STAGED:
        return
    ino = bfs.root
    for part in ('home', 'config', 'settings', 'kernel', 'drivers', 'kernel'):
        directory = bfs.directory(ino)
        require(part in directory, 'missing TL18 kernel driver settings')
        ino = directory[part]
    digest = sha(bfs.stream(ino))
    require(digest == STAGED[KERNEL], 'unexpected TL18 kernel driver settings')
    print('TL18_LOG_SETTINGS_SHA256=' + digest)


def audit(raw, capture, notices=None):
    print('ISO_SHA256=' + sha(raw))
    bfs = BFS(raw)
    active, script = inspect_bfs(bfs)
    check_log_settings(bfs)
    tree = Tree()
    with tempfile.TemporaryDirectory() as work:
        for key, ino in active.items():
            package = Package(bfs.stream(ino))
            print('ACTIVE_PACKAGE=' + key, 'SHA256=' + sha(package.data))
            tree.add(key, package, Path(work) / 'guest.elf')
            package.chunk.cache_clear()
    require({'haiku', 'haiku_loader', 'haiku_datatranslators', 'noto', 'fontconfig',
             'freetype', 'harfbuzz', 'bash', 'coreutils'} <= tree.packages,
            'incomplete active minimum desktop packages')
    require('ffmpeg6' in tree.packages, 'no active FFmpeg runtime')
    tree.verify_notices(notices)
    for member in ('apps/MediaPlayer', 'servers/media_server', 'servers/media_addon_server',
                   'add-ons/media/mixer.media_addon', 'add-ons/media/plugins/ffmpeg'):
        require(member in tree.images, 'missing media ELF ' + member)
        print('MEDIA_ELF=' + member, 'DT_NEEDED=' + ','.join(tree.images[member].needed))
    decoder = tree.images['add-ons/media/plugins/ffmpeg']
    require({'avcodec_receive_frame', 'av_frame_get_plane_buffer',
             'sws_scale_frame', 'sws_scale'} <= {name.partition('@')[0] for name in decoder.imports},
            'incomplete video decoder')
    edges, errors = tree.closure()
    errors |= verify_boot(tree, script, capture)
    for link, dest in sorted(tree.links.items()):
        if link.startswith('/boot/system/') and not link.startswith('/boot/system/settings/'):
            if not tree.resolve(link):
                # The gcc_syslibs development-only alias refers to a full GCC
                # install. It must never satisfy or be needed by a runtime edge.
                if link == tree.development_alias and all(
                        posixpath.basename(dep) != 'libsupc++.so'
                        for img in tree.images.values() for dep in img.needed):
                    print('UNUSED_DEVELOPMENT_ALIAS=' + link + ' -> ' + dest)
                else:
                    errors.add('broken link ' + link)
    for name in ('runtime_loader', 'bin/screen_blanker', 'servers/app_server', 'servers/input_server',
                 'bin/n150-report', 'bin/n150-candidate-report', *('lib/' + name for name in LIBS)):
        if name in tree.images:
            print('ELF', name, 'DT_NEEDED=' + ','.join(tree.images[name].needed))
    print('STRONG_RELOCATION_IMPORTS=%d' % sum(len(elf.imports) for elf in tree.images.values()))
    print('USER_ELF=%d KERNEL_ELF=%d RESOLVED_EDGES=%d' %
          (len(tree.images), tree.kernel_count, len(edges)))
    for error in sorted(errors):
        print('ERROR', error)
    require(not errors, 'minimum Live dependency or startup failure')
    print('STARTUP_AND_CAPTURE=STATIC_MATCH')
    print('RUNTIME_CLOSURE=PASS')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('iso', type=Path)
    parser.add_argument('--notices', type=Path, help='extract both originals to a new directory')
    args = parser.parse_args()
    sys.path.insert(0,str(Path(__file__).resolve().parent/'media'))
    from suite_live import capture
    from os import environ
    try:
        ram = environ.get('N150_RAM_PROFILE','0')
        require(ram in ('0','1'), 'bad RAM profile')
        with args.iso.open('rb') as handle, mmap.mmap(handle.fileno(), 0, access=mmap.ACCESS_READ) as raw:
            audit(raw, capture(ram=ram == '1'), args.notices)
    except ValueError as error:
        print('RUNTIME_CLOSURE=FAIL', error)
        sys.exit(2)
