#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the private image methods against the generated Mesa interfaces."""
import json
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
tree = Path(sys.argv[1]).resolve()
build = Path(sys.argv[2]).resolve()
if subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=tree, text=True).strip() != \
        '236dab66a36e8976c4774f49ebf828bec17f6df1':
    raise ValueError('unexpected Mesa revision')
db = json.loads((build/'compile_commands.json').read_text())
flags = ['-I' + str(here)]
for unit in ('egl/main/eglapi.c', 'mesa/main/texobj.c', 'mesa/state_tracker/st_cb_eglimage.c'):
    row = next(item for item in db if item['file'].endswith('/src/'+unit))
    if Path(row['directory']).resolve() != build:
        raise ValueError(row['directory'])
    argv = row.get('arguments') or shlex.split(row['command'])
    for item in argv:
        if item.startswith(('-I', '-D', '-U')) and item not in flags:
            flags.append(item)
source = r"""
#include <cstdint>
#include <new>
#include "eglconfig.h"
#include "eglcontext.h"
#include "eglcurrent.h"
#include "egldevice.h"
#include "egldisplay.h"
#include "egldriver.h"
#include "eglimage.h"
#include "egllog.h"
#include "eglsurface.h"
#include "egltypedefs.h"
#include "pipe/p_context.h"
#include "pipe/p_defines.h"
#include "state_tracker/st_context.h"
#include "util/u_inlines.h"
static struct st_context *n150_context_for_image(_EGLContext *) { return nullptr; }
#include "texture-image.inc"
void check_image_types(_EGLDriver &driver, _EGLDisplay *disp, struct pipe_frontend_screen *screen)
{
   driver.CreateImageKHR = n150_create_image;
   driver.DestroyImageKHR = n150_destroy_image;
   n150_install_images(disp, screen);
}
"""
with tempfile.TemporaryDirectory() as work:
    src = Path(work)/'image.cpp'
    src.write_text(source)
    subprocess.run(['g++', '-std=c++17', '-fno-exceptions', '-fno-rtti', *flags,
                    '-fsyntax-only', str(src)], cwd=build, check=True)
    obj = Path(work)/'model'
    subprocess.run(['g++', '-std=c++17', '-O1', '-Wall', '-Wextra', '-Werror',
                    '-pthread', '-fsanitize=address,undefined', '-fno-sanitize-recover=all',
                    '-no-pie', str(here/'image-model.cpp'), '-o', str(obj)], check=True)
    subprocess.run([str(obj)], check=True)
print('IMAGE_INTERFACE=PASS VERSION=25.3.6 EGL_DRIVER=1 ST_FRONTEND=1 HAIKU_LINK=0 GPU=NOT_RUN')
