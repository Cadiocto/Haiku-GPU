# SPDX-License-Identifier: MIT
"""Recheck the downloaded component manifests without running any target ELF."""
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
import re
import tarfile


def require(ok, why):
    if not ok:
        raise ValueError(why)


def entries(path):
    out = {}
    for line in path.read_text().splitlines():
        code, name = line.split('  ', 1)
        rel = Path(name)
        require(re.fullmatch('[a-f0-9]{64}', code) and name and name == str(rel)
                and '..' not in rel.parts and not rel.is_absolute() and name not in out, line)
        out[name] = code
    require(out, str(path))
    return out


def verify(folder, manifest):
    lines = entries(manifest)
    for name, hexdigest in lines.items():
        src = folder / name
        require(src.resolve() == src and src.is_file()
                and sha256(src.read_bytes()).hexdigest() == hexdigest, name)
    print(f'{manifest.parent.name}/{manifest.name} entries={len(lines)} OK')
    return len(lines)


def archive(root):
    listing = entries(root / 'DIRECT-SOURCES.sha256')
    n = len(listing)
    with tarfile.open(root / 'direct-source.tar.gz', 'r:gz') as tar:
        seen = set()
        for item in tar:
            if item.isdir():
                continue
            require(item.isfile() and item.name not in seen, item.name)
            seen.add(item.name)
            if item.name in listing:
                digest = sha256(tar.extractfile(item).read()).hexdigest()
                require(digest == listing.pop(item.name), item.name)
    require(not listing and n >= 328, f'unverified Direct files {list(listing)[:3]}')
    print(f'DIRECT_ARCHIVE sources={n} matched=1 extra_unqualified={len(seen)-n}')


def main():
    parser = ArgumentParser()
    parser.add_argument('artifact', type=Path)
    parser.add_argument('--profile', choices=('bound', 'ram', 'control'), required=True)
    opt = parser.parse_args()
    base = opt.artifact.resolve()
    checks = {
        'native-components': ['HOST', 'OUTPUTS'],
        'native-components/media': ['DECODER', 'MEDIA', 'PLAYER', 'STREAMS', 'DIRECT-HEADERS'],
        'native-desktop': ['desktop-elf', 'bound-elf', 'console-elf', 'private-object'],
        'native-direct': ['DIRECT'], 'native-iris': ['IRIS'], 'native-mesa': ['MESA']
    }
    if opt.profile != 'bound':
        checks['native-desktop'].append('ram-elf')
    if opt.profile == 'control':
        checks['native-desktop'].append('control-elf')
        folder = base / 'native-desktop'
        require(set(entries(folder/'control-elf.sha256')) ==
                {'app_server.control', 'n150_desktop_run.control', 'n150_suite_report.control'},
                'incomplete desktop control set')
        require(set(entries(folder/'ram-suite.sha256')) ==
                {'live-capture-bcs0.sh', 'N150-Run.sh'}, 'incomplete RAM scripts')
        verify(folder/'ram-suite', folder/'ram-suite.sha256')
        data = folder/'ram-data'
        require(verify(data, folder/'ram-data.sha256') == 18, 'incomplete RAM payload')
        require((data/'N150-Run.sh').read_bytes() == (folder/'ram-suite/N150-Run.sh').read_bytes(),
                'payload launcher differs')
        candidate = (base/'source.txt').read_text().splitlines()[0].removeprefix('CANDIDATE=')
        origin, _, tail = (data/'BUILD.txt').read_bytes().partition(b'\n')
        require(origin.decode() == candidate and sha256(tail).hexdigest() ==
                '1dd4481a0c7e0a023bbcd4584a9073c03673e3ba2acec2398f2a110f0d7c67a9',
                'unexpected RAM manifest')
    n = sum(verify(base / sub, base / sub / (prefix + '.sha256'))
            for sub, names in checks.items() for prefix in names)
    verify(base / 'native-components/media', base / 'native-direct/baseline.sha256')
    archive(base / 'native-direct')
    print(f'ARTIFACT_CONTENTS=PASS manifest_entries={n} baseline_refs=4 profile={opt.profile} GPU=NOT_RUN')


if __name__ == '__main__':
    main()
