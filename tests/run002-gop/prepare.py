# SPDX-License-Identifier: MIT
"""Compile pinned console and VM bodies on the host. No simulated Git HEAD."""
import hashlib
from pathlib import Path
import runpy
import sys
import tarfile

here = Path(__file__).resolve().parent
boot = here.parents[1] / 'experiments/run002/boot'
transform = runpy.run_path(str(boot / 'apply-renku-gop.py'))
stage = transform['stage']
root = Path(sys.argv[1])
kernel = root / 'src/system/kernel'
headers = root / 'headers/private/kernel'
headers.mkdir(parents=True)
with tarfile.open(here / 'pin/1bc93cc.tar.xz', 'r:xz') as tar:
    tar.extractall(root, filter='data')
files = [root / line.split()[1] for line in (boot / 'renku-gop-inputs.sha256').read_text().splitlines()]
assert len(files) == 8
pinned = {f: f.read_bytes() for f in files}
for f in files:
    f.write_bytes(pinned[f] + b'\n')
    try:
        stage(root)
    except SystemExit as error:
        assert 'GOP input drift' in str(error)
    else:
        raise AssertionError('drift accepted ' + str(f))
    f.write_bytes(pinned[f])
    assert all(f.read_bytes() == p for f, p in pinned.items())
assert not list(headers.iterdir())
print('GOP input drift 8/8 rejected before writes')


def body(s, name, return_type):
    start = s.index(return_type + '\n' + name + '(')
    return s[start:s.index('\n}', start) + 2] + '\n'


def put(name, s):
    (root / name).write_text(s)


def source(name):
    return (kernel / name).read_text()


def without_headers(s):
    return '\n'.join(line for line in s.splitlines() if not line.startswith('#include ')) + '\n'


def emit(prefix):
    s = source('vm/vm.cpp')
    start = s.index('static area_id\nmap_device_pages(' if not prefix else 'area_id\nvm_map_physical_memory(')
    vm = (body(s, 'fix_protection', 'static void')
          + body(s, 'check_protection', 'static status_t')
          + s[start:s.index('area_id\nvm_create_null_area(', start)]
          + body(s, 'vm_clone_area', 'area_id')
          + body(s, 'vm_change_cache_of_clones', 'status_t')
          + body(s, 'vm_change_clones_to_null_areas', 'status_t')
          + body(s, 'vm_delete_area', 'status_t')
          + body(s, 'vm_set_area_memory_type', 'status_t')
          + body(s, 'vm_get_physical_page', 'status_t')
          + body(s, 'vm_get_physical_page_current_cpu', 'status_t')
          + body(s, 'vm_get_physical_page_debug', 'status_t')
          + body(s, 'vm_memset_physical', 'status_t')
          + body(s, 'vm_memcpy_to_physical', 'status_t')
          + body(s, 'vm_memcpy_physical_page', 'void'))
    put(prefix + 'vm.inc', vm)
    con = without_headers(source('debug/frame_buffer_console.cpp'))
    put(prefix + 'console.inc', con)
    put(prefix + 'splash.inc', without_headers(source('boot_splash.cpp')))
    kdl = body(source('debug/debug.cpp'), 'kernel_debugger_internal', 'static void')
    put(prefix + 'kdl.inc', kdl)
    blue = source('debug/blue_screen.cpp')
    put(prefix + 'blue.inc', body(blue, 'blue_screen_putchar', 'void')
        + body(blue, 'blue_screen_puts', 'void'))
    if prefix:
        return
    assert vm.count('!n150_gate::canClone(sourceID)') == 2
    assert s.count('n150_gate::known(') >= 6
    assert s.count('n150_gate::observePhysical(') == 9
    assert vm.index('AreaCacheLocker cacheLocker(sourceArea);') < vm.rindex('!n150_gate::canClone(sourceID)')
    assert vm.index('cacheChainLocker.LockAllSourceCaches()') < vm.index('n150_gate::closeClones(')
    assert vm.index('n150_gate::closeClones(') < vm.index('area = cache->areas.First()')
    assert s.index('gate.commit(area->id)') < s.index('area_id\nvm_map_physical_memory(')
    assert con.count('arch_cpu_enable_user_access();') == 5
    assert con.count('arch_cpu_disable_user_access();') == 5
    assert con.count('n150_gate::StoreSpan stores;') == 5
    main = source('main.cpp')
    assert main.index('n150_gate::init(') < main.index('arch_platform_init(') < main.index('vm_init(')
    for name in ('framebuffer', 'vesa'):
        driver = (root / 'src/add-ons/kernel/drivers/graphics' / name / (name + '.cpp')).read_text()
        d = body(driver, name + '_init', 'status_t')
        assert d.index('return B_NOT_ALLOWED;') < d.index('create_area(')
    # Mutations only affect one disposable generated translation unit each.
    glyph = body(con, 'console_put_glyph', 'static void')
    guard = '\tif (!writer.active())\n\t\treturn;'
    assert glyph.count(guard) == 1
    put('bad-glyph.inc', con.replace(glyph, glyph.replace(guard, '')))
    guard = 'if (!gate.allow(console,'
    assert vm.count(guard) == 1
    put('bad-scalar.inc', vm.replace(guard, 'if (size != 4096 && !gate.allow(console,'))
    put('bad-clone.inc', vm.replace('!n150_gate::canClone(sourceID)', 'false'))
    put('bad-vector.inc', vm.replace('!n150_gate::observePhysical(vecs[i].base, vecs[i].length)', 'false')
        .replace('!n150_gate::observePhysical(pageAddress, B_PAGE_SIZE)', 'false'))
    put('bad-revoke.inc', vm.replace('n150_gate::closeClones(areaId);', ''))
    put('bad-map.inc', vm.replace('status = map->Map(', 'map->Map('))
    guard = 'if (!__atomic_load_n(&state.overflow,__ATOMIC_SEQ_CST)) history(pa,bytes,true);'
    core = (headers / 'N150GateCore.h').read_text()
    assert core.count(guard) == 1
    put('bad-core.h', core.replace(guard, ''))
    put('bad-kdl.inc', kdl.replace('n150_gate::emergency();', ''))


emit('old-')
stage(root)
emit('')
try:
    stage(root)
except SystemExit as error:
    assert 'GOP input drift' in str(error)
else:
    raise AssertionError('duplicate staging accepted')
for name in ('KernelExport.h', 'kernel.h', 'interrupts.h', 'thread.h'):
    (headers / name).touch()
assert b'sfence' in (headers / 'N150GateCore.h').read_bytes()
assert b'sfence' in (headers / 'N150GateKernel.h').read_bytes()
for name in ('N150GateCore.h', 'N150GateKernel.h', 'ScanoutGate.h'):
    src = (boot.parent / 'owner' if name == 'ScanoutGate.h' else boot) / name
    assert hashlib.sha256((headers / name).read_bytes()).digest() == hashlib.sha256(src.read_bytes()).digest()
print('GOP source staging and kernel header identity OK')
