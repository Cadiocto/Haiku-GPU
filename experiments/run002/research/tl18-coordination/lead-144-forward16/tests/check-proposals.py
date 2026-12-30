#!/usr/bin/env python3
"""Compare the actual method bodies using host fixtures. No graphics devices."""
import os, re, subprocess as sp, tempfile
from pathlib import Path
from hashlib import sha256
root=Path(__file__).resolve().parents[1]
def run(*a,**kw):
    return sp.run(a,check=True,**kw)
def build(base,source,name):
    f=base/(name+'.cpp')
    f.write_text(source)
    binary=base/name
    run(os.environ.get('CXX','g++'),'-std=c++17','-Wall','-Wextra','-Werror','-O2',
        '-fno-exceptions','-fno-rtti','-fno-omit-frame-pointer',f,'-o',binary)
    return binary
def wa_text(header,name):
    a=header.index('static constexpr uint32_t section1')
    b=header.index('static bool valid(',a)
    i=header.index('template<class Put>')
    j=header.index('\n};',i)
    return 'struct '+name+' {\n'+header[a:b]+header[i:j]+'\n};\n'
wa_prologue=r"""
#include <cstdint>
#include <cstdio>
#include <cstdlib>
struct R {
    struct Span {unsigned va,id,offset,bytes; bool write;};
    Span spans[64]{};
    uint32_t pipe[188]{};
    unsigned count=0,words=0,tables=0,slot=0,entropy=0;
    static constexpr unsigned page=4096;
};
struct Capture {
    uint32_t a[317]{};
    unsigned n=0;
    void put(uint32_t v) {if(n>=317) std::abort(); a[n++]=v;}
};
"""
wa_main=r"""
__attribute__((noinline)) void proposed(const R& plan, Capture& c) {
    After::emit(plan,[&](uint32_t v){c.put(v);});
}
int main(){
    static_assert(Before::words==317 && After::words==317);
    unsigned seed=0x46d4;
    auto randval=[&](){seed=1664525u*seed+1013904223u;return seed;};
    for (unsigned k=0;k<4096;++k) {
        R p{};
        p.entropy=10+k%52;
        for(auto& s:p.spans) s.va=(randval()&0x3ffff000u)|0x40000000u;
        for(auto& w:p.pipe) w=randval();
        p.pipe[0]=0x718200ba;
        Capture x{},y{};
        Before::emit(p,[&](uint32_t v){x.put(v);});
        proposed(p,y);
        if (x.n!=317 || y.n!=317) return 2;
        for (unsigned i=0;i<317;++i) if(x.a[i]!=y.a[i]) return 3;
        if(std::fwrite(x.a,sizeof(x.a),1,stdout)!=1) return 4;
    }
}
"""
def fdtest(base,client,old):
    i=client.index('static uint8_t windowImages')
    j=client.index('// Offscreen RGBA8UI layers.',i)
    start=client.index('if (layers || depth) exportViews();' if old else 'if ((layers || depth) && !exportViews())')
    end=client.index('const char* renderer=',start)
    text='#include <cstdio>\n#include <cstring>\n#include <cstdlib>\n#include <cstdint>\n'+client[i:j]+r'''
int main(){
    uint8_t view[65536];
    std::memset(view,0x24,sizeof(view)); rememberView(view,1);
    std::memset(view,0x46,sizeof(view)); rememberView(view,17);
    bool layers=true,depth=false;
    '''+client[start:end]+'std::puts("AFTER_EXPORT"); return 0;\n}\n'
    exe=build(base,text,'oldfd' if old else 'newfd')
    for scenario,value,redirection in [('off',None,'3>&-'),('ok','3','3>views.bin'),
                ('bad','4','3>&-'),('closed','3','3>&-'),('full','3','3>/dev/full')]:
        env=os.environ.copy()
        env.pop('N150_WINDOW_OUTPUT',None)
        if value is not None: env['N150_WINDOW_OUTPUT']=value
        p=sp.run(['bash','-c','exec "$1" '+redirection,'--',exe],env=env,cwd=base,capture_output=True)
        passed=old or scenario in ('off','ok')
        if p.returncode!=(0 if passed else 1) or (b'AFTER_EXPORT' in p.stdout)!=passed:
            raise RuntimeError((scenario,p))
        if not passed and b'FAIL picture transport' not in p.stderr: raise RuntimeError('missing failure')
        if scenario=='ok':
            if (base/'views.bin').read_bytes()!=b'\x24'*65536+b'\x46'*65536: raise ValueError('RGBA order')
    print('FD3', 'baseline reproduced permissive errors' if old else 'proposal rejects wrong/closed/full',
          'normal+disabled OK, ordered 131072 bytes')
with tempfile.TemporaryDirectory() as d:
    base=Path(d)
    run('cp','-R',root/'baseline',base/'work')
    edited=base/'work'
    for patch in sorted((root/'proposals').glob('*.patch')):
        run('git','apply','--check',patch,cwd=edited)
        run('git','apply',patch,cwd=edited)
    def pair(file):
        return [(p/'experiments/run002'/file).read_text() for p in (root/'baseline',edited)]
    a,b=pair('media/Gen12Av1Wa.h')
    binary=build(base,wa_prologue+wa_text(a,'Before')+wa_text(b,'After')+wa_main,'equivalence')
    body=run(binary,stdout=sp.PIPE).stdout
    if len(body)!=4096*317*4: raise ValueError('count')
    print('AV1 CPU equivalence 4096 x 317 DWORD, sha256='+sha256(body).hexdigest())
    # Examine an isolated object compiled without the original reference switch.
    new=wa_prologue+wa_text(b,'After')+wa_main.split('int main()')[0]
    (base/'proposed.cpp').write_text(new)
    for level in ('-O2','-Os'):
        obj=base/'proposed.o'
        run(os.environ.get('CXX','g++'),'-std=c++17',level,'-fPIC','-fno-exceptions','-fno-rtti',
            '-c',base/'proposed.cpp','-o',obj)
        asm=run('objdump','-dwC','-M','intel','--no-show-raw-insn',obj,stdout=sp.PIPE,text=True).stdout
        if 'proposed(' not in asm or re.search(r'\bjmpq?[ \t]+(?![ \t0-9a-f]*[0-9a-f]+\s+<)(?=\S)',asm):
            raise RuntimeError('review host disassembly')
        print('HOST',level,'proposal indirect JMP absent')
    for i,client in enumerate(pair('rcs/iris-client.cpp')): fdtest(base,client,i==0)
print('HOST_METHODS=PASS FULL_CLIENT=NOT_RUN NEW_NATIVE_ELF=NOT_RUN GPU=NOT_RUN')
