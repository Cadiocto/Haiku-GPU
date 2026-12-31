#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check the optional storage/route guards in software EGL. No target access.
Usage: python3 check-proposal.py CHECKOUT KHRONOS_INCLUDE
The pinned source uses shared textures and two serially-current GL contexts.
The storage and draw-buffer cases deliberately vary client state; they are
boundary tests, not evidence that the production client performs such writes.
"""
from pathlib import Path
import tempfile
import os
import subprocess as sp
import sys

repo, inc = [Path(s).resolve() for s in sys.argv[1:]]
source=(repo/'tests/run002-iris/exchange-target.cpp').read_text()
if source.count('    bool accepted=false;')!=1:
    raise ValueError('test fixture changed')
body=source[:source.index('    bool accepted=false;')]+r"""
    const bool resizeBefore=!strcmp(mode,"resize-before");
    const bool resizeAfter=!strcmp(mode,"resize-after");
    const bool format=!strcmp(mode,"format-after");
    const bool noDraw=!strcmp(mode,"draw-none");
    const bool control=!strcmp(mode,"control");
    const bool pending=!strcmp(mode,"timeout");
    const bool foreign=!strcmp(mode,"foreign-binding");
    const bool afterPublish=!strcmp(mode,"read-resize");
    const bool heightOnly=!strcmp(mode,"height-only");
    const bool widthOnly=!strcmp(mode,"width-only");
    assert(resizeBefore || resizeAfter || format || noDraw || control || pending ||
           foreign || afterPublish || heightOnly || widthOnly);
    auto close=[&]() {
        use(EGL_NO_CONTEXT);
        assert(eglDestroyContext(d,r) && eglDestroyContext(d,w) && eglTerminate(d) && eglReleaseThread());
        return 0;
    };
    auto drawBuffer=reinterpret_cast<PFNGLDRAWBUFFERPROC>(eglGetProcAddress("glDrawBuffer"));
    auto getLevel=reinterpret_cast<PFNGLGETTEXLEVELPARAMETERIVPROC>(
        eglGetProcAddress("glGetTexLevelParameteriv"));
    assert(drawBuffer && getLevel);
    GLint name=0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&name);
    assert(name>0);
    auto replaceStorage=[&](int size,int fmt) {
        glTexImage2D(GL_TEXTURE_2D,0,fmt,size,size,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        assert(glGetError()==GL_NO_ERROR);
    };
    if (resizeBefore) replaceStorage(8,GL_RGBA8);
    if(resizeBefore) {
        assert(!e.begin() && e.state()==State::Lost);
        printf("case=%s outcome=REFUSED at begin\n",mode);
        return close();
    }
    GLuint unrelated=0;
    if(foreign) {
        glActiveTexture(GL_TEXTURE3);
        glGenTextures(1,&unrelated);
        glBindTexture(GL_TEXTURE_2D,unrelated);
        assert(unrelated && unrelated!=GLuint(name));
    }
    auto checkBinding=[&]() {
        GLint active=0, tex=0;
        glGetIntegerv(GL_ACTIVE_TEXTURE,&active);
        glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex);
        assert(active==GL_TEXTURE3 && GLuint(tex)==unrelated && glGetError()==GL_NO_ERROR);
    };
    assert(e.begin());
    if(foreign) checkBinding();
    glClearColor(1,0,0,1);
    glClear(GL_COLOR_BUFFER_BIT);
    if(resizeAfter || format) replaceStorage(format?16:8,format?GL_RGB8:GL_RGBA8);
    if(heightOnly || widthOnly)
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,widthOnly?8:16,heightOnly?8:16,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
    if(noDraw) drawBuffer(GL_NONE);
    glClearColor(0,0,1,1);
    glClear(GL_COLOR_BUFFER_BIT);
    GLint selected=0;
    glGetIntegerv(GL_DRAW_BUFFER0,&selected);
    assert(selected==(noDraw?GL_NONE:GL_COLOR_ATTACHMENT0));
    assert(glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    assert(glGetError()==GL_NO_ERROR);
    Ticket t{77,1234};
    if(resizeAfter || format || noDraw || widthOnly || heightOnly) {
        assert(!e.publish(t) && e.state()==State::Lost && t.texture==77 && t.serial==1234);
        printf("case=%s outcome=REFUSED at publish\n",mode);
        return close();
    }
    assert(e.publish(t) && t.serial==1 && t.texture==GLuint(name));
    if(foreign) {
        checkBinding();
        glDeleteTextures(1,&unrelated);
        glActiveTexture(GL_TEXTURE0);
    }
    if(afterPublish) {
        replaceStorage(8,GL_RGBA8);
        auto finishGL=reinterpret_cast<PFNGLFINISHPROC>(eglGetProcAddress("glFinish"));
        assert(finishGL);
        finishGL(); // external writer in this test only
        use(r);
        assert(!e.read(t) && e.state()==State::Lost);
        printf("case=%s outcome=REFUSED at read\n",mode);
        return close();
    }
    assert(!e.begin() && !e.destroy() && !e.read(t));
    use(r);
    assert(!e.read({t.texture,t.serial+1}) && e.read(t));
    GLint width=0,fmt=0;
    getLevel(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&width);
    getLevel(GL_TEXTURE_2D,0,GL_TEXTURE_INTERNAL_FORMAT,&fmt);
    assert(width==(resizeAfter || resizeBefore ? 8:16));
    assert(fmt==(format ? GL_RGB8:GL_RGBA8));
    GLuint fbo=0;
    glGenFramebuffers(1,&fbo);
    glBindFramebuffer(GL_READ_FRAMEBUFFER,fbo);
    glFramebufferTexture2D(GL_READ_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,t.texture,0);
    assert(glCheckFramebufferStatus(GL_READ_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE);
    unsigned char pixel[4]{};
    glReadPixels(0,0,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
    assert(glGetError()==GL_NO_ERROR && pixel[1]==0 && pixel[3]==255);
    assert(pixel[0]==(noDraw?255:0) && pixel[2]==(noDraw?0:255));
    assert(!e.finish({t.texture,t.serial-1}) && e.finish(t));
    glDeleteFramebuffers(1,&fbo);
    use(w);
    if(pending) {
        // Inject exactly one timeout in the test dispatch pointer only.
        auto saved=glClientWaitSync;
        glClientWaitSync=[](GLsync sync,GLbitfield flags,GLuint64 ns)->GLenum {
            assert(sync && flags==0 && ns==0);
            return GL_TIMEOUT_EXPIRED;
        };
        assert(!e.reclaim(t) && e.state()==State::Draining);
        assert(!e.begin() && !e.destroy());
        glClientWaitSync=saved;
    }
    const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);
    while(!e.reclaim(t)) {
        assert(e.state()==State::Draining && std::chrono::steady_clock::now()<until);
        std::this_thread::sleep_for(std::chrono::microseconds(100));
    }
    assert(e.state()==State::Idle && e.destroy());
    printf("case=%s publish=YES read=YES same_name=YES width=%d storage=%s pixel=%s timeout_injected=%d returned=YES\n",
           mode,width,fmt==GL_RGB8?"RGB8":"RGBA8",noDraw?"red":"blue",int(pending));
    use(EGL_NO_CONTEXT);
    assert(eglDestroyContext(d,r) && eglDestroyContext(d,w) && eglTerminate(d) && eglReleaseThread());
    return 0;
}
}
int main(int argc,char** argv) { return argc==2 ? n150_gl::exercise(argv[1]):2; }
"""
with tempfile.TemporaryDirectory() as work:
    src=Path(work)/'check.cpp'
    exe=Path(work)/'check'
    src.write_text(body)
    sp.run(['g++','-std=c++17','-Wall','-Wextra','-Werror','-O2','-fno-omit-frame-pointer',
            '-fno-sanitize-recover=all','-no-pie','-fsanitize=address,undefined',
            '-isystem',inc,'-I',repo/'experiments/run002/rcs',src,'-ldl','-o',exe],check=True)
    for driver in ('llvmpipe','softpipe'):
        env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1',GALLIUM_DRIVER=driver,
                 MESA_SHADER_CACHE_DISABLE='true',mesa_glthread='false',ASAN_OPTIONS='detect_leaks=0')
        for mode in ('control','timeout','resize-before','resize-after','format-after','draw-none','width-only','height-only','read-resize','foreign-binding'):
            result=sp.check_output([exe,mode],env=env,text=True,timeout=30)
            print(driver,result.strip())
print('PASS OPTIONAL_GUARD=1 DRIVER=SOFTWARE GPU=NOT_RUN')
