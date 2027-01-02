#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Stage and inspect an isolated, opt-in native VA payload. No target execution."""
import argparse
import importlib.util
import io
import json
import mmap
from pathlib import Path
import re
import subprocess as sp
import sys
import tarfile

import probes
import private_mesa as mesa
import tempfile

HERE = Path(__file__).resolve().parent
BOOT = HERE.parent
REPO = BOOT.parents[2]
sys.path.insert(0, str(BOOT))
from anyboot_hpkg import BFS, Package, require, sha
from minimum_live import PACKAGE, STAGED
import direct_live
import suite_live

spec = importlib.util.spec_from_file_location('live_closure', BOOT/'check-live-closure.py')
closure = importlib.util.module_from_spec(spec)
spec.loader.exec_module(closure)

OS_PIN = '1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d'
VA_PIN = '217da1c28336d6a7e9c0c4cb8f1c303968a675f1'
FF_PIN = 'a44ab44236a99ae26594fb3e14fe0c956210673d'
DAV_PIN = '42b2b24fb8819f1ed3643aa9cf2a62f03868e3aa'
DAV_LICENSE = 'dav1d-COPYING'
DAV_HASH = 'b327887de263238deaa80c34cdd2ff3e0ba1d35db585ce14a37ce3e74ee389e9'
IMAGE = 'ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767'
REF17 = 'ef86779c5d4745d4b69f1915fcad26a8b819fe33'
LICENSES = {
    'libva-COPYING': 'c86a782ee845b52472dae9b9d79fb915d333628ac0efe49cdce63644814931de',
    'FFmpeg-COPYING.LGPLv2.1': '246041b6ecf9bc32d718a62c57877c78b5eb397b6467e74ed7ae2626ab189c30',
}
BASE = 'data/n150-va/'
SMOKE, WORKER = 'n150-va-core-smoke', 'n150-va-worker.so'
DRIVER = 'renku_iHD_drv_video.so'
ADDON = 'add-ons/va/' + DRIVER
PLAYER = 'apps/MediaPlayer'
DECODER = 'add-ons/media/plugins/ffmpeg'
MEDIA_PACKAGES = {PLAYER: 'haiku', DECODER: 'haiku_datatranslators'}
STREAM = 'n150_va_decode_stream_v1'
VA, UTIL, CODEC = 'libva.so.2', 'libavutil.so.58', 'libavcodec.so.60'
ROOT, GCC, CPP = 'libroot.so', 'libgcc_s.so.1', 'libstdc++.so.6'
PRIVATE = (VA, UTIL, CODEC)
ALIAS = {BASE+'lib/'+lib: '../'+lib for lib in PRIVATE}
NAMES = {VA: VA, 'libavutil.so': UTIL, 'libavcodec.so': CODEC,
         SMOKE: SMOKE, WORKER: WORKER, DRIVER: DRIVER}
NEEDED = {VA: {ROOT, GCC}, UTIL: {VA, ROOT}, CODEC: {VA, UTIL, ROOT},
          WORKER: {VA, UTIL, CODEC, CPP, ROOT}, DRIVER: {CPP, ROOT}, SMOKE: {VA, ROOT, GCC}}
EXPORTS = {
    VA: 'vaInitialize vaGetDisplayRenkuN150 vaSyncSurface vaSyncSurface2',
    UTIL: 'av_hwdevice_ctx_create av_hwframe_transfer_data av_rescale',
    CODEC: 'avcodec_receive_frame avcodec_send_packet avcodec_is_open',
    DRIVER: '__vaDriverInit_1_22',
    WORKER: ' '.join('n150_va_'+s for s in
        'attach frame stage_bitmap_v1 configure release_probe advance seek pause present close'.split()),
}


def member(name):
    return ADDON if name == DRIVER else BASE + name


def regular(path):
    require(not path.is_symlink() and path.is_file() and 0 < path.stat().st_size <= 64 << 20,
            'missing, linked or unexpected input '+str(path))
    return path.read_bytes()


def checked_files(media, manifest, expected):
    result = {}
    for line in regular(media/manifest).decode().splitlines():
        digest, name = line.split('  ', 1)
        require(name in expected and name not in result, 'wrong manifest member '+name)
        result[name] = regular(media/name)
        require(sha(result[name]) == digest, 'checksum mismatch '+name)
    require(set(result) == set(expected), 'incomplete '+manifest)
    return result


def inspect_elf(data, leaf, temp):
    require(data[:7] == b'\x7fELF\x02\x01\x01' and data[16:20] == b'\x03\0>\0',
            'wrong ELF type or machine '+leaf)
    image = closure.read_image(data, leaf, temp)
    listing = sp.check_output(['readelf', '-Wld', temp], text=True, env={'LC_ALL': 'C'})
    require(not re.search(r'\((TEXTREL|RUNPATH|RPATH|FILTER|AUXILIARY|AUDIT|DEPAUDIT)\)|'
                          r'\bTEXTREL\b|\bRWE\b', listing), 'unsupported dynamic load '+leaf)
    require(set(image.needed) == NEEDED[leaf] and len(image.needed) == len(NEEDED[leaf]),
            (leaf, 'unexpected DT_NEEDED', image.needed))
    soname = leaf if leaf in PRIVATE else '_APP_' if leaf == SMOKE else ''
    require(image.soname == soname, (leaf, 'wrong SONAME', image.soname))
    missing = set(EXPORTS.get(leaf, '').split()) - image.exports
    require(not missing, (leaf, 'missing dynamic exports', missing))
    if leaf == VA:
        for value in (b'/system/add-ons/va\0', b'renku_iHD\0', b'_drv_video.so\0'):
            require(value in data, 'wrong driver path')
    if leaf == UTIL:
        require(b'/dev/misc/n150_render\0' in data and 'vaGetDisplayRenkuN150' in image.imports,
                'wrong VA frontend')
    if leaf == DRIVER:
        require('__ioctl' in image.imports, 'no target transport')
    return image


def check_hcp(frontend, util, bins):
    # Older packages (including #133) have no private HCP ABI. Once any
    # member ships, require all four parts from the same verified payload.
    # An exported symbol alone cannot show that FFmpeg calls the frontend.
    symbol = 'vaGetDisplayRenkuN150HCP'
    indicators = {
        'libva export': symbol in frontend.exports,
        'FFmpeg relocation': symbol in util.imports,
        'FFmpeg selector': b'renku-hcp\0' in bins['libavutil.so'],
        'driver vendor': b'RenkuOS N150 HCP Main/Main10 IP subset\0' in bins[DRIVER],
    }
    present = any(indicators.values())
    require(not present or all(indicators.values()),
            ('incomplete private HCP transport', [key for key, ok in indicators.items() if not ok]))
    return present


def private_edges(tree):
    for leaf in NEEDED:
        path = member(leaf)
        image = tree.images[path]
        exports = set()
        for lib in image.needed:
            if lib in PRIVATE:
                target = tree.provider(path, lib, BASE+SMOKE)
                require(target == BASE+lib, 'private dependency escaped '+target)
                exports |= tree.images[target].exports
        missing = {s for s in image.imports-exports if re.match(r'^(?:av|va[A-Z])', s)}
        require(not missing, (leaf, 'unresolved private imports', missing))


def inspect(components, candidate):
    require(re.fullmatch('[a-f0-9]{40}', candidate), 'expected a full source SHA')
    media = components/'media'
    require(not media.is_symlink(), 'linked input directory')
    lines = regular(components/'BUILD.txt').decode().splitlines()
    for key, value in {'CANDIDATE_SHA': candidate, 'RENKUOS_REQUIRED': OS_PIN,
                       'RENKUOS_SOURCE_SHA': OS_PIN, 'COMPILER': IMAGE, 'NATIVE_COMPONENTS': 'PASS',
                       'NATIVE_MEDIA_LINK': 'PASS', 'EXIT_CODE': '0', 'TARGET_PROGRAMS_EXECUTED': '0'}.items():
        require([v for v in lines if v.startswith(key+'=')] == [key+'='+value], 'build mismatch '+key)
    # Earlier artifacts had no software AV1 decoder. A partial upgrade
    # (pin, license, decoder registry, static definitions) is never valid.
    upstream = ['intel/libva='+VA_PIN, 'FFmpeg/FFmpeg='+FF_PIN]
    has_dav = (media/DAV_LICENSE).exists()
    if has_dav:
        upstream.append('videolan/dav1d='+DAV_PIN)
    require(regular(media/'inputs.txt').decode().splitlines() == upstream, 'wrong upstream pins')
    if candidate == REF17:
        require(sha(regular(media/'MEDIA.sha256')) ==
                '3ed7e369d98bbc46beb494da7f86a803969197d0d413bdad19734c8d8a5f6bed', 'wrong run 17')
    bins = checked_files(media, 'MEDIA.sha256', NAMES)
    payload = {member(NAMES[k]): v for k, v in bins.items()}
    licenses = dict(LICENSES)
    if has_dav:
        licenses[DAV_LICENSE] = DAV_HASH
    for name, digest in licenses.items():
        data = regular(media/name)
        require(sha(data) == digest, 'license drift '+name)
        payload[BASE+name] = data
    for name in ('config.h', 'config_components.h'):
        payload[BASE+name] = regular(media/name)
    config = payload[BASE+'config.h'].decode().splitlines()
    require('#define FFMPEG_LICENSE "LGPL version 2.1 or later"' in config, 'FFmpeg license')
    codecs = re.findall(rb'(?m)^#define CONFIG_(\w+_(?:ENCODER|DECODER)) 1$',
                        payload[BASE+'config_components.h'])
    expected = [b'AV1_DECODER', b'H264_DECODER', b'HEVC_DECODER', b'VP9_DECODER']
    if has_dav:
        expected.append(b'LIBDAV1D_DECODER')
    require(sorted(codecs) == sorted(expected), 'unexpected private codec registry')
    for flag in ('GPL', 'NONFREE', 'VERSION3', 'NETWORK', 'GPLV3', 'LGPLV3'):
        require([s for s in config if s.startswith('#define CONFIG_'+flag+' ')] ==
                ['#define CONFIG_'+flag+' 0'], 'unexpected FFmpeg build '+flag)
    payload[BASE+'NOTICE.txt'] = regular(HERE/'NOTICE.txt')
    payload[BASE+'versions.txt'] = (f'Haiku-GPU={candidate}\nRenkuOS/Source={OS_PIN}\n'
        + '\n'.join(upstream) + f'\ncompiler={IMAGE}\n').encode()
    if has_dav:
        payload[BASE+'NOTICE.txt'] += (
            b'\nThe private libavcodec includes the dav1d 1.5.1 AV1 software decoder.\n'
            b'See dav1d-COPYING and dav1d.tar.gz here and media/ffmpeg-native/\n'
            b'build-dav1d.sh in Haiku-GPU.tar.gz for the static build.\n')
    tree = closure.Tree()
    with tempfile.TemporaryDirectory() as work:
        tmp = Path(work)
        for name, data in bins.items():
            (tmp/name).write_bytes(data)
        for name in ('config.h', 'config_components.h'):
            (tmp/name).write_bytes(payload[BASE+name])
        # Include the previous native verifier's full-symbol checks for
        # non-exported FFmpeg codec objects. Only temp receives its logs.
        for manifest, files in (
                ('PLAYER.sha256', ('MediaPlayer', 'MediaPlayer-source.tar.gz', 'PLAYER-SOURCES.sha256')),
                ('DECODER.sha256', ('ffmpeg-plugin', 'ffmpeg-plugin-source.tar.gz', 'DECODER-SOURCES.sha256'))):
            data = checked_files(media, manifest, files)
            (tmp/files[0]).write_bytes(data[files[0]])
        sp.run([sys.executable, '-B', BOOT.parent/'integration/verify-media.py', tmp,
                '--player', '--vld', '--decoder', *(['--cpu-fallback'] if has_dav else [])],
               check=True, stdout=sp.DEVNULL)
        for leaf in NEEDED:
            name = member(leaf)
            data = payload[name]
            tree.images[name] = image = inspect_elf(data, leaf, tmp/'member')
            tree.files[name] = 0o755
            print('ELF', sha(data), name, 'SONAME='+image.soname, 'NEEDED='+','.join(image.needed),
                  'RELOCATED_IMPORTS='+str(len(image.imports)))
        check_hcp(tree.images[BASE+VA], tree.images[BASE+UTIL], bins)
        plugin = tree.images[DECODER] = closure.read_image((tmp/'ffmpeg-plugin').read_bytes(),
                                                          DECODER, tmp/'member')
        require({UTIL, CODEC} <= set(plugin.needed), 'system FFmpeg ABI drift')
        if candidate != REF17 and (mesa.enabled() or STREAM.encode() in payload[BASE+WORKER]):
            check_stream(tree, required=True)
            check_copyback((tmp/'MediaPlayer').read_bytes(), (tmp/'ffmpeg-plugin').read_bytes())
    for link, dest in ALIAS.items():
        tree.links['/boot/system/'+link] = dest
        tree.files[link] = 0o777
    private_edges(tree)
    direct = {s for s in plugin.imports if '@LIBAVCODEC_60' in s or '@LIBAVUTIL_58' in s}
    provided = tree.images[BASE+CODEC].exports | tree.images[BASE+UTIL].exports
    print('SYSTEM_PLUGIN_DIRECT_CODEC_IMPORTS=%d SHARED_SYMBOLS=%d PRIVATE_DECODERS=%d PRIVATE_ENCODERS=0'
          % (len(direct), len(direct & provided), len(codecs)))
    require(not any(tree.resolve('/boot/system/lib/'+k) for k in (*PRIVATE, WORKER)),
            'global VA installation')
    print('PRIVATE_ELF=PASS SOURCE='+candidate+' SYSTEM_LIBS=DEFERRED_TO_ISO EXECUTED=0')
    return payload, tree


LINK = 'n150-va-link-check'
BIN_JAM_SHA = 'cd8b8fbb2a7a4c2855432a13af036e8ab912be9302d5e3ae14dc7a78b96e259b'
SOURCES = {
    'dav1d': ('videolan/dav1d', DAV_PIN, ('COPYING', 'meson.build', 'src/meson.build',
        'include/dav1d/dav1d.h', 'src/lib.c', 'src/decode.c')),
    'libva': ('intel/libva', VA_PIN, ('COPYING', 'va/va.c', 'va/va_trace.c')),
    'FFmpeg': ('FFmpeg/FFmpeg', FF_PIN, ('COPYING.LGPLv2.1', 'configure', 'libavutil/hwcontext_vaapi.c',
        'libavcodec/vaapi_h264.c', 'libavcodec/vaapi_hevc.c', 'libavcodec/vaapi_vp9.c',
        'libavcodec/vaapi_av1.c', 'libavcodec/libdav1d.c')),
    'Haiku-GPU': ('Cadiocto/Haiku-GPU', None, tuple('experiments/run002/'+s for s in (
        'integration/build-media.sh', 'integration/NativeVaWorker.cpp', 'media/ffmpeg-native/stage.sh',
        'media/ffmpeg-native/build-objects.sh', 'media/ffmpeg-native/renku-vaapi.patch',
        'media/ffmpeg-native/av1-minimal.patch', 'media/libva/stage.sh', 'media/libva/renku_iHD.cpp',
        'media/libva/Run002VldTiles.h',
        'media/libva/va_renku.c', 'media/libva/native-loader.py', 'render/RenderMediaVld.h'))),
}


def verify_archive(data, name, candidate, with_dav=False):
    _, pin, required = SOURCES[name]
    if with_dav and name == 'Haiku-GPU':
        required += ('experiments/run002/media/ffmpeg-native/build-dav1d.sh',)
    require(0 < len(data) <= 64 << 20, 'source size '+name)
    with tarfile.open(fileobj=io.BytesIO(data), mode='r:gz') as archive:
        require(archive.pax_headers.get('comment') == (pin or candidate), 'source commit '+name)
        for file in required:
            info = archive.getmember(name+'/'+file)
            require(info.isfile() and info.size, 'source missing '+file)
        if name != 'Haiku-GPU':
            copyright_text = archive.extractfile(name+'/'+required[0]).read()
            digest = DAV_HASH if name == 'dav1d' else LICENSES[name+'-'+required[0]]
            require(sha(copyright_text) == digest, 'source license '+name)


def archive(repo, name, commit, with_dav=False):
    command = ['git', '-C', repo, 'archive', '--format=tar.gz', '--prefix='+name+'/', commit]
    if name == 'Haiku-GPU':
        command += ['experiments/run002/'+s for s in ('media', 'render', 'integration', 'boot/media')]
        command += ['tests']
    data = sp.check_output(command)
    verify_archive(data, name, commit, with_dav)
    return data


def source_names(payload):
    return [s for s in SOURCES if s != 'dav1d' or BASE+DAV_LICENSE in payload]


def collect_sources(candidate, payload):
    # Fetch the exact upstream trees used by build-media.sh. Include all
    # sources and the corresponding patches in the installed payload.
    source = {}
    require(sp.check_output(['git', '-C', REPO, 'rev-parse', 'HEAD'], text=True).strip()
            == candidate, 'component source does not match Live checkout')
    with tempfile.TemporaryDirectory() as work:
        for name in source_names(payload):
            remote, pin, _ = SOURCES[name]
            repo = REPO
            if pin:
                repo = Path(work)/name
                sp.run(['git', 'init', '--bare', '-q', repo], check=True)
                sp.run(['git', '-C', repo, 'fetch', '-q', '--no-tags', '--depth=1',
                        'https://github.com/'+remote+'.git', pin], check=True)
            source[BASE+name+'.tar.gz'] = archive(repo, name, pin or candidate,
                                                     BASE+DAV_LICENSE in payload)
    return source


def libraries(payload):
    extra = [name for name in mesa.LIBS if BASE+name in payload]
    require(not extra or len(extra) == len(mesa.LIBS), 'partial private Mesa')
    return PRIVATE + tuple(extra)


def aliases(payload):
    return {BASE+'lib/'+lib: '../'+lib for lib in libraries(payload)}


def package_jam(payload):
    files = sorted(Path(k).name for k in payload if k.startswith(BASE))
    direct = direct_live.present(payload)
    extra = direct_live.LOCAL if direct else set()
    require(len({Path(k).name for k in payload}) == len(payload), 'duplicate staged basename')
    require(set(payload) == {ADDON} | {BASE+f for f in files} | extra
            and all(re.fullmatch(r'[A-Za-z0-9._-]+', f) for f in files), 'unsafe package member')
    # Distinct Jam grist prevents selecting a same-named system build target.
    # The aliases implement the pinned loader's %A/lib lookup in one process.
    return ('# Private VA component binaries, no registration in lib/ or apps/.\n'
            'local n150VaPayload =\n\t' + '\n\t'.join(files) + '\n\t;\n'
            'n150VaPayload = $(n150VaPayload:G=tl17-va-files) ;\n'
            'local n150VaDriver = <tl17-va-files>'+DRIVER+' ;\n'
            'SEARCH on $(n150VaPayload) $(n150VaDriver)\n'
            '\t= [ FDirName $(HAIKU_TOP) data system data n150-va-files ] ;\n'
            'AddFilesToPackage data n150-va : $(n150VaPayload) '+LINK+' ;\n'
            'AddFilesToPackage add-ons va : $(n150VaDriver) ;\n'
            + ''.join('AddSymlinkToPackage data n150-va lib : ../'+lib+' : '+lib+' ;\n'
                      for lib in libraries(payload)) + '\n' + (direct_live.jam() if direct else ''))


def inventory(payload, candidate, ram=False):
    record = {'candidate': candidate, 'target': OS_PIN, 'aliases': aliases(payload),
              'sha256': {name: sha(data) for name, data in payload.items()}}
    if ram:
        record['ram_profile'] = True
    return record


def install(root, payload, candidate=None, ram=False):
    require(not ram or (candidate is not None and direct_live.present(payload)),
            "RAM profile needs Direct and exact candidate")
    if ram:
        suite_live.ram_boot(root, sys.modules[__name__], suite_live.ram_pair())
    pkg = root/PACKAGE
    bin_jam = root/'src/bin/Jamfile'
    directory = root/'data/system/data/n150-va-files'
    check = root/'src/bin/n150_va_check'
    require(sha(regular(pkg)) == STAGED[PACKAGE] and sha(regular(bin_jam)) == BIN_JAM_SHA,
            'expected staged BCS0 package before stage-live-service.py')
    for path in (directory, check):
        require(not path.exists() and not path.is_symlink() and path.resolve() == path,
                'staging collision '+str(path))
    block = package_jam(payload)
    anchor = 'BuildHaikuPackage $(haikuPackage) : haiku ;'
    original = pkg.read_text()
    require(original.count(anchor) == 1, 'missing package anchor')
    directory.mkdir()
    for name, data in payload.items():
        dest = directory/Path(name).name
        dest.write_bytes(data)
        executable = name in direct_live.app.FILES or dest.name in (*NEEDED, *probes.PROGRAMS, *mesa.LIBS)
        dest.chmod(0o755 if executable else 0o644)
    check.mkdir()
    (check/(LINK+'.cpp')).write_bytes(regular(HERE/(LINK+'.cpp')))
    (check/'Jamfile').write_text('SubDir HAIKU_TOP src bin n150_va_check ;\n'
        'Application '+LINK+' : '+LINK+'.cpp : libroot.so ;\n')
    with bin_jam.open('a') as out:
        out.write('\nSubInclude HAIKU_TOP src bin n150_va_check ;\n')
    if candidate is not None and direct_live.present(payload):
        block += suite_live.install(root, candidate, check, sys.modules[__name__], ram=ram)
    pkg.write_text(original.replace(anchor, block+anchor))


def stage(root, candidate, payload, manifest, ram=False):
    require(not manifest.exists() and (root/'.cp37d-bcs0-stage').is_file()
            and not (root/'generated.x86_64').exists()
            and sp.check_output(['git', '-C', root, 'rev-parse', 'HEAD'], text=True).strip() == OS_PIN,
            'requires a fresh staged Live checkout and new manifest')
    payload.update(collect_sources(candidate, payload))
    install(root, payload, candidate, ram=ram)
    with manifest.open('x') as out:
        json.dump(inventory(payload, candidate, ram=ram), out, sort_keys=True, indent=2)
        out.write('\n')
    print('PRIVATE_VA_STAGED=1 GLOBAL_LIBRARY_CHANGES=0 AUTOSTART=0')


def check_copyback(player, plugin):
    # The stock pair must always use v1, even on a Live with the private Direct player.
    require(b'n150_va_stage_bitmap_v1\0' in player, 'wrong Live MediaPlayer')
    for data in (player, plugin):
        require(b'n150_player_claim_v2\0' not in data and b'/n150-va-direct\0' not in data,
                'direct-video API without a packaged direct worker')
    # The pinned compiler materializes the eight-byte --decode argument
    # as a MOV immediate and writes its terminator separately.
    for marker in (b'RENKU_N150_PRIVATE_VA\0', b'--decode', ('/boot/system/'+BASE+LINK+'\0').encode()):
        require(marker in plugin, ('missing Media Kit copyback marker', marker))
    print('PRIVATE_VA_PLAYER_ROUTE=PASS HELPER='+LINK+' COPYBACK=RAM EXECUTED=0')


def check_packaged_media(tree, owners, media):
    # Player and plugin are built again by Live in different packages.
    # Inspect the actual active copies, not just the components artifact.
    for path, package in MEDIA_PACKAGES.items():
        require(owners.get(path) == package and path in media and path in tree.images
                and tree.files.get(path) == 0o755, 'wrong Live media member '+path)
    check_copyback(media[PLAYER], media[DECODER])


def check_stream(tree, *, required):
    # The historical control has no decode endpoint. New components must
    # supply all three sides of the isolated process boundary in the ISO.
    worker = tree.images[BASE+WORKER]
    if STREAM not in worker.exports:
        require(not required, 'missing private decode export')
        return
    need = {'avcodec_open2', 'avcodec_send_packet', 'avcodec_receive_frame',
            'av_hwdevice_ctx_create', 'av_hwframe_transfer_data', 'vaSyncSurface2'}
    require(need <= {s.split('@')[0] for s in worker.imports}, 'private decoder incomplete')
    plugin = tree.images[DECODER]
    need = {'posix_spawn', 'socketpair', 'send', 'waitpid'}
    require(need <= {s.split('@')[0] for s in plugin.imports}, 'missing Media Kit IPC')
    print('PRIVATE_VA_DECODE_ELF=PASS COPYBACK=RAM EXECUTED=0')


def check_routes(tree, owners):
    private_edges(tree)
    require(BASE+LINK in tree.images and tree.images[BASE+LINK].soname == '_APP_'
            and {'dlopen', 'dlsym', 'dladdr', 'dlclose'} <=
               {s.split('@')[0] for s in tree.images[BASE+LINK].imports}
            and ROOT in tree.images[BASE+LINK].needed
            and set(tree.images[BASE+LINK].needed) <= {ROOT, GCC, CPP}, 'invalid isolated link check')
    for check in probes.PROGRAMS:
        path = BASE+check
        require(owners.get(path) == 'haiku' and path in tree.images
                and tree.files.get(path, 0) == 0o755, 'private check '+check)
    for key in (BASE+SMOKE, BASE+LINK):
        require(tree.files.get(key, 0) & 0o111, 'not executable '+key)
    for name in tree.files:
        if not name.startswith(BASE):
            require(Path(name).name not in (WORKER, LINK, SMOKE, *probes.PROGRAMS), 'global VA consumer '+name)
            require(Path(name).name != DRIVER or name == ADDON, 'duplicate driver '+name)
    for link in tree.links:
        if link.startswith('/boot/system/') and not link.startswith('/boot/system/'+BASE):
            require(not (tree.resolve(link) or '').startswith(BASE), 'global link to private media '+link)
    for name, dependency, target in sorted_edges(tree):
        require(name.startswith(BASE) or not target.startswith(BASE),
                ('system ELF depends on private media', name, dependency, target))
        if dependency in (UTIL, CODEC) and not name.startswith(BASE):
            require(owners.get(target) == 'ffmpeg6' and target.startswith('lib/'),
                    'wrong Media Kit provider '+target)
            if name == DECODER:
                print('SYSTEM_DECODER', dependency, target, owners[target])
    require({UTIL, CODEC} <= set(tree.images[DECODER].needed), 'system FFmpeg missing')
    for k in (BASE+SMOKE, BASE+WORKER):
        require(owners.get(k) == 'haiku', 'wrong source package '+k)


def sorted_edges(tree):
    edges, errors = tree.closure()
    require(not errors, ('unresolved ELF closure', sorted(errors)[:8]))
    return sorted(edges)


def verify_iso(raw, candidate, payload, manifest, ram=False):
    require(not ram or direct_live.present(payload), "RAM profile needs Direct")
    # Inspect the final active package set directly. No host ldd or guest execution.
    bfs = BFS(raw)
    active, script = closure.inspect_bfs(bfs)
    tree = closure.Tree()
    owners, received, links, suite = {}, {}, {}, {}
    av, ram_programs = {}, {}
    cmp_seen = False
    copyback = BASE+mesa.EGL in payload or STREAM.encode() in payload[BASE+WORKER]
    media = {}
    with tempfile.TemporaryDirectory() as work:
        for key, ino in active.items():
            raw_package = bfs.stream(ino)
            package = Package(raw_package)
            pkg = re.search(rb'(?m)^name\s+(\S+)', package.file('.PackageInfo')).group(1).decode()
            if ram and pkg == 'diffutils':
                require(not cmp_seen and key == suite_live.CMP_PACKAGE
                        and sha(raw_package) == suite_live.CMP_PACKAGE_SHA
                        and sha(package.file('bin/cmp')) == suite_live.CMP_SHA,
                        'unexpected RAM cmp package')
                cmp_seen = True
                print('RAM_CMP_PACKAGE=PASS SHA256='+sha(raw_package)+' CMP_SHA256='+suite_live.CMP_SHA)
            tree.add(key, package, Path(work)/'guest.elf')
            for name, meta in package.entries.items():
                if meta.get(1, 0) == 1:
                    continue
                owners[name] = pkg
                if name in suite_live.AV_ASSETS:
                    require(name not in av and meta.get(1, 0) == 0, 'unexpected A/V asset')
                    data = package.file(name)
                    av[name] = (len(data), sha(data))
                    del data
                if name.startswith(suite_live.BASE):
                    leaf = name[len(suite_live.BASE):]
                    require(pkg == 'haiku' and meta.get(1, 0) == 0 and leaf not in suite,
                            'unexpected test asset '+name)
                    suite[leaf] = bytes(package.file(name))
                if ram and name in suite_live.RAM_PROGRAMS:
                    require(pkg == 'haiku' and meta.get(1, 0) == 0 and name not in ram_programs,
                            'unexpected RAM native member '+name)
                    ram_programs[name] = bytes(package.file(name))
                if copyback and name in MEDIA_PACKAGES and meta.get(1, 0) == 0:
                    media[name] = bytes(package.file(name))
                if not name.startswith((BASE, 'add-ons/va/', direct_live.BASE)):
                    continue
                require(pkg == 'haiku', 'unexpected VA package '+pkg)
                if meta.get(1, 0) == 2:
                    links[name] = meta[14]
                elif name == BASE+LINK:
                    binary = package.file(name)
                    for token in (b'N150_VA_LINK=', b'n150_va_stage_bitmap_v1', b'__vaDriverInit_1_22',
                                  b'/boot/system/data/n150-va/n150-va-worker.so'):
                        require(token in binary, 'link-check executable mismatch')
                    if copyback:
                        require(b'--decode' in binary and STREAM.encode()+b'\0' in binary,
                                'missing private decode helper')
                    print('LINK_CHECK_SHA256='+sha(binary))
                else:
                    received[name] = bytes(package.file(name))
            package.chunk.cache_clear()
    for name in source_names(payload):
        path = BASE+name+'.tar.gz'
        require(path in received, 'absent source '+path)
        verify_archive(received[path], name, candidate, BASE+DAV_LICENSE in payload)
        payload[path] = received[path]
    require(received == payload and links == aliases(payload), 'unexpected VA contents')
    require(json.loads(regular(manifest)) == inventory(payload, candidate, ram=ram), 'stage/ISO mismatch')
    require(not closure.verify_boot(tree, script, suite_live.capture(ram=ram)),
            'launch configuration or capture changed')
    check_routes(tree, owners)
    require(not ram or cmp_seen, 'missing pinned RAM cmp package')
    if direct_live.present(payload):
        direct_live.routes(tree, owners, sys.modules[__name__])
        suite_live.verify_av(av, tree, owners, sys.modules[__name__])
        suite_live.verify(suite, candidate, tree, sys.modules[__name__], received | ram_programs, ram=ram)
    else:
        require(not suite and not av, 'test suite in non-desktop ISO')
    check_stream(tree, required=copyback)
    if copyback:
        check_packaged_media(tree, owners, media)
    if BASE+mesa.EGL in payload:
        mesa.routes(tree, owners, sys.modules[__name__])
    print('PRIVATE_VA_ISO=PASS ISO_SHA256='+sha(raw)+' AUTOSTART=0 TARGET_EXECUTION=0 VCS=UNTESTED')


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('action', choices=['inspect', 'stage', 'verify'])
    parser.add_argument('components', type=Path)
    parser.add_argument('candidate', help='trusted exact full component and Live source SHA')
    parser.add_argument('target', type=Path, nargs='?', help='staged OS tree, or final Live ISO')
    parser.add_argument('manifest', type=Path, nargs='?', help='external per-file manifest from stage')
    parser.add_argument('--ram-profile', action='store_true', help='verify matching RAM capture, assets and native controls')
    args = parser.parse_args()
    require(not args.ram_profile or (args.action != 'inspect' and direct_live.enabled() and mesa.enabled()),
            'RAM profile requires native desktop staging and verification')
    if args.action != 'inspect' and (not args.target or not args.manifest):
        parser.error('stage/verify requires target and manifest')
    data, _ = inspect(args.components.resolve(), args.candidate)
    if args.action != 'inspect':
        data.update(probes.collect(args.components.resolve(), args.candidate, sys.modules[__name__]))
    if mesa.enabled():
        if args.action == 'inspect':
            data.update(probes.collect(args.components.resolve(), args.candidate, sys.modules[__name__]))
        data.update(mesa.collect(args.components.resolve(), args.candidate, data, sys.modules[__name__]))
    if direct_live.enabled():
        require(mesa.enabled(), 'Direct Live requires native Mesa')
        extra = direct_live.collect(args.components.resolve(), args.candidate, sys.modules[__name__])
        require(not extra.keys() & data.keys(), 'Direct payload collision')
        data.update(extra)
    if args.action == 'stage':
        stage(args.target.resolve(), args.candidate, data, args.manifest, ram=args.ram_profile)
    if args.action == 'verify':
        with args.target.open('rb') as handle, mmap.mmap(handle.fileno(), 0, access=mmap.ACCESS_READ) as raw:
            verify_iso(raw, args.candidate, data, args.manifest, ram=args.ram_profile)
