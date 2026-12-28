"""Static check only. Run after applying the experimental patch, from project root."""
from pathlib import Path
import mmap
import runpy
import sys
import tempfile

boot = Path('experiments/run002/boot').resolve()
sys.path.insert(0, str(boot))
check = runpy.run_path(str(boot / 'check-live-closure.py'))
with Path(sys.argv[1]).open('rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as raw:
    digest = check['sha'](raw)
    if digest != 'b5ab1fe4653cc5a080d175dd5fdac7bed9e57953abc53d79ce82b16d3547afd7':
        raise ValueError('Expected the verified Live 118 baseline')
    print('ISO_SHA256=' + digest)
    bfs = check['BFS'](raw)
    active, _ = check['inspect_bfs'](bfs)
    tree = check['Tree']()
    with tempfile.TemporaryDirectory() as work:
        for key, ino in active.items():
            package = check['Package'](bfs.stream(ino))
            tree.add(key, package, Path(work) / 'guest.elf')
            package.chunk.cache_clear()
    if len(tree.packages) != 26 or 'libass' in tree.packages or 'ffmpeg6' in tree.packages:
        raise ValueError('Expected the pre-media Live 118 package set')
    if not tree.isc or tree.isc[0] != 'haiku' or tree.isc[2] != '2915aea920b00c0b5103613d0ea55b133ee08329d4c300d187d2f444f424833e':
        raise ValueError('Unexpected ISC provider or text')
    edges, errors = tree.closure()
    if errors:
        raise ValueError(sorted(errors))
    print('CHECKED_118_PACKAGES=%d USER_ELF=%d EDGES=%d' %
          (len(tree.packages), len(tree.images), len(edges)))
    print('118_TREE_AND_CLOSURE=PASS NO_LIVE_119_CLAIM')
