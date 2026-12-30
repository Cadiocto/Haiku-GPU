#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the pinned Mesa texture-allocation guard without a GPU."""
from pathlib import Path
import runpy
import subprocess as sp
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
if len(sys.argv) != 2:
    raise SystemExit('usage: check-image-storage.py PINNED_IRIS_RESOURCE_C')
source = Path(sys.argv[1])
api = runpy.run_path(str(ROOT/'experiments/run002/rcs/stage-iris.py'))
original = api['checked'](source, '5ee545963479c0687370fd85179f66752bf11e8c')
patched = api['image_storage'](source)
guard = api['IMAGE_STORAGE_GUARD']
assert patched.count(guard) == 1 and patched.replace(guard, '') == original
program = '''
enum { PIPE_TEXTURE_2D, PIPE_TEXTURE_3D, PIPE_BUFFER, PIPE_TEXTURE_RECT };
enum { PIPE_BIND_PROTECTED = 4, BO_ALLOC_NO_SUBALLOC = 8, BO_ALLOC_ZEROED = 16 };
struct device_info { unsigned pci_device_id; };
struct iris_screen { const struct device_info *devinfo; };
struct pipe_resource { unsigned target, bind; };
static unsigned flags_for(const struct iris_screen *screen,
                          const struct pipe_resource *templ, unsigned flags) {
   (void)screen; (void)templ;
''' + guard + '''
   return flags;
}
int main(void) {
   const unsigned ids[] = {0x46d4, 0x46d1, 0x1234};
   for (unsigned i = 0; i < sizeof(ids)/sizeof(ids[0]); ++i) {
      struct device_info d = { ids[i] };
      struct iris_screen s = { &d };
      for (unsigned target = 0; target < 4; ++target)
         for (unsigned bind = 0; bind < 8; ++bind)
            for (unsigned flags = 0; flags < 32; ++flags) {
               struct pipe_resource r = { target, bind };
               unsigned expected = flags;
#ifdef __HAIKU__
               if (i == 0 && target == PIPE_TEXTURE_2D && !(bind & PIPE_BIND_PROTECTED))
                  expected |= BO_ALLOC_NO_SUBALLOC | BO_ALLOC_ZEROED;
#endif
               if (flags_for(&s, &r, flags) != expected) return 1;
            }
   }
   return 0;
}
'''
with tempfile.TemporaryDirectory() as work:
    folder = Path(work)
    changed = folder/'wrong.c'
    changed.write_bytes(source.read_bytes()+b'\n')
    try:
        api['image_storage'](changed)
    except ValueError:
        pass
    else:
        raise AssertionError('modified Mesa input accepted')
    unit = folder/'guard.c'
    unit.write_text(program)
    for options in ([], ['-D__HAIKU__']):
        binary = folder/'guard'
        sp.run(['cc','-std=c11','-Wall','-Wextra','-Werror',*options, str(unit),'-o',str(binary)], check=True)
        sp.run([str(binary)], check=True)
print('IMAGE_STORAGE_PINNED_REPLAY=PASS 6144 allocation flag combinations source_drift_refused=1 GPU=NOT_RUN')
