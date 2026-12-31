#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Compile the private client's GL work up to its first wait on Mesa's test driver."""
from hashlib import sha256
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
client = here.parents[1] / 'rcs' / 'iris-client.cpp'
s = client.read_text()


def section(start, end):
    if s.count(start) != 1:
        raise ValueError('client drift at '+start)
    pos = s.index(start)
    return s[pos:s.index(end, pos)]


# Do not call the client's event loop or manufacture any RCS receipt.
# The workflow checks for an empty /dev/dri namespace before loading the
# CPU shim (the shim itself simulates a render node). No pixel readback.
prefix = section('// SPDX-License-Identifier: MIT', 'void compute(GLuint seed)')
compute = section('void compute(GLuint seed)', '\tconst auto arrived=glClientWaitSync')
program = section('GLuint program()', 'bool match(')
setup = section('\tconst auto display=eglGetPlatformDisplay(', '\tif (!loadGl()')
triangle = section('void triangle(unsigned seq)', '\tconst auto wait=glClientWaitSync(ready,0,')+'}\n'
draw = section('\tGLuint sink=0,pbo=0;', '\t\tuse(reader);')
# The live client excludes setup submissions from each frame receipt.
# The no-op observer cannot query actual completion; omit that one block.
draw = draw[:draw.index('\t\t// Resize and buffer updates')] + draw[draw.index('\t\tglClear(GL_COLOR_BUFFER_BIT);',draw.index('\t\t// Resize and buffer updates')):]
texture_program = section('struct TextureStats {', 'void blend(unsigned seq)')
blend = section('void blend(unsigned seq)', '\tconst auto wait=glClientWaitSync(ready,0,')+'}\n'
depth = section('void depthScene(unsigned first)', '\tconst auto wait=glClientWaitSync(ready,0,')+'}\n'
# Use exactly the client's first texture upload, draw and publication.
# Omit the RCS receipt query. A no-op test has no hardware completion.
texture_upload = section('\tGLuint readFbo=0,pack=0;', '\t\t// Exclude submissions')
texture_draw = section('\t\tglDrawArrays(GL_TRIANGLES,0,3);\n\t\tTicket t{};\n\t\tcheck(exchange.publish(t),"texture producer fence");',
                       '\t\tuse(reader);')
texture = texture_upload + texture_draw
read = section('\tcheck(!exchange.read({t.texture,t.serial-1})', '\tconst auto result=glClientWaitSync(ready,')
if 'glReadPixels(' not in read or 'exchange.finish(t)' not in read:
    raise ValueError('reader drift')
removed = 'const auto start=stats.now(CLOCK_MONOTONIC),cpuStart=stats.now(CLOCK_PROCESS_CPUTIME_ID);'
if texture.count(removed) != 1:
    raise ValueError('texture timer drift')
texture = texture.replace(removed, '(void)stats;')
# Preserve old no-op controls; only the cold-renew reference selects the
# production upload renewal policy. The production waits remain unchanged.
renew = 'if (seq!=first) {'
if texture.count(renew) != 1:
    raise ValueError('texture renewal drift')
texture = texture.replace(renew, 'if (seq!=first && std::getenv("N150_RENEW_UPLOADS")) {')
if 'check(exchange.publish(t)' not in draw or 'check(fence && glGetError()' not in compute:
    raise ValueError('lost first fence')
src = prefix + compute + r"""
    glFlush();
    if (std::getenv("N150_REPEAT_DISPATCH")) {
        // Keep this SSBO, program and context. Each dispatch has an
        // independent fence. No completion is injected by the test.
        for (unsigned i=1;i<4;i++) {
            dispatch(1,1,1);
            barrier(GL_BUFFER_UPDATE_BARRIER_BIT);
            check(glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE,0)!=nullptr,"repeat fence");
            glFlush();
            check(glGetError()==GL_NO_ERROR,"repeat dispatch");
        }
    }
}
""" + program + triangle + texture_program + blend + depth + r"""
static void submitReader(Exchange& exchange, Ticket t, int width, int height) {
""" + read + r"""
    // Flush the final marker explicitly, without a CPU wait or PBO map.
    glFlush();
}
static bool capture(bool dispatch, bool texture, unsigned first, bool single, bool layers, bool depth) {
    constexpr bool images = false;
    constexpr bool software = false;
""" + setup + r"""
    check(loadGl() && coreContext(dispatch), "GL client");
    auto adapter=[](bool) {
        const auto display=eglGetCurrentDisplay();
        const auto query=reinterpret_cast<PFNEGLGETDISPLAYDRIVERNAMEPROC>(
            eglGetProcAddress("eglGetDisplayDriverName"));
        const char* driver=query ? query(display):nullptr;
        const auto* renderer=reinterpret_cast<const char*>(glGetString(GL_RENDERER));
        if (!driver || std::strcmp(driver,"iris") || !renderer || !std::strstr(renderer,"ADL-N"))
            return false;
        std::fprintf(stderr,"XGL %s | %s | %s\n", renderer, glGetString(GL_VERSION), driver);
        return true;
    };
    check(adapter(software), "Mesa Intel shim");
    if (single) { if (depth) depthScene(first); else if (layers) blend(first); else triangle(first); return glGetError()==GL_NO_ERROR; }
    if (dispatch) {
        compute(first==1?0u:0x10000u);
        return glGetError()==GL_NO_ERROR;
    }
    if (texture) {
        TextureStats stats{};
""" + texture + r"""
            if (std::getenv("N150_CAPTURE_READER")) {
                use(reader);
                submitReader(exchange, t, 128, 128);
            }
            return glGetError()==GL_NO_ERROR;
        }
        return false;
    }
""" + draw + r"""
        if (std::getenv("N150_CAPTURE_READER")) {
            use(reader);
            submitReader(exchange, t, width, height);
        }
        return glGetError()==GL_NO_ERROR;
    }
    return false;
}
}
}
#ifdef __HAIKU__
#error Linux CPU test driver only
#endif
int main(int argc, char** argv) {
    const char* gpu=std::getenv("INTEL_STUB_GPU_DEVICE_ID");
    const char* shim=std::getenv("LD_PRELOAD");
    if (argc!=2 || !gpu || std::strcmp(gpu,"46d4") || !shim ||
            !std::strstr(shim,"/libintel_noop_drm_shim.so") ||
            !std::getenv("N150_IRIS_TRACE")) return 77;
    const bool layers=!std::strcmp(argv[1],"blend");
    const bool depth=!std::strcmp(argv[1],"depth");
    const bool single=depth || layers || !std::strcmp(argv[1],"triangle");
    const bool draw=!std::strcmp(argv[1],"draw");
    const bool texture=!std::strcmp(argv[1],"texture");
    const bool repeat=!std::strcmp(argv[1],"repeat");
    if (repeat!=(std::getenv("N150_REPEAT_DISPATCH")!=nullptr)) return 2;
    if (!single && !draw && !texture && !repeat && std::strcmp(argv[1],"compute")) return 2;
    const unsigned first=std::getenv("N150_SECOND_CONTEXT")?17:1;
    if (!n150_gl::loadClient() || !n150_gl::capture(!single && !draw && !texture,texture,first,single,layers,depth)) return 1;
    std::fprintf(stderr,"CLIENT_SOURCE workload=%s first=%u fence=issued wait=0 gpu=NOT_RUN\n",
        argv[1],first);
    std::fflush(stderr);
    std::_Exit(0);
}
"""
Path(sys.argv[1]).write_text(src)
print('CLIENT_SHA256='+sha256(s.encode()).hexdigest())
for name, text in [('COMPUTE', compute), ('PROGRAM', program), ('TRIANGLE', triangle), ('BLEND', blend), ('DEPTH', depth), ('SETUP', setup), ('DRAW', draw),
                   ('TEXTURE', texture_upload+texture_draw), ('TEXTURE_PROGRAM', texture_program), ('READ', read)]:
    print(name+'_SHA256='+sha256(text.encode()).hexdigest())
