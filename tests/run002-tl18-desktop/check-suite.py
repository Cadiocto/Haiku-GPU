#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux host model of Tracker and BAlert. Use a real child and file system."""
import os
from pathlib import Path
import subprocess
import tempfile
import time

app = Path(__file__).resolve().parents[2]/'experiments/run002/app_server'
src = (app/'N150DesktopRun.cpp').read_text()
assert 'if (suite::requested(argc,argv)) return suite::run();' in src
assert src.count('application/x-vnd.RenkuOS-N150GPUTest') == 1
assert src.count('application/x-vnd.RenkuOS-N150DesktopRun') == 2
start = src.index('namespace suite {')
body = src[start:src.index('} // namespace suite', start)+1]
# Relocate only the fixed filesystem in the temporary copy. Keep the
# absolute image name for the no-argument Tracker launch check.
body = body.replace('"/boot/home/config/settings/', '"./settings/')
body = body.replace('"/boot/home/Desktop/N150-Results', '"./Desktop/N150-Results')
for path in ('/bin/bash', '/system/bin/bash', '/boot/system/bin/bash'):
    body = body.replace('"'+path+'"', '".'+path+'"')

fixture = r'''
#include <atomic>
#include <cassert>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <new>
#include <pthread.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
using status_t=int;
using int32=int;
enum { B_OK, B_CURRENT_TEAM, B_APP_IMAGE, B_ESCAPE, B_WIDTH_AS_USUAL, B_STOP_ALERT, B_INFO_ALERT };
struct image_info { int type; const char* name; };
int get_next_image_info(int team,int* pos,image_info* image) {
    assert(team==B_CURRENT_TEAM);
    if ((*pos)++==0) { *image={0,"library"}; return B_OK; }
    *image={B_APP_IMAGE,getenv("SUITE_IMAGE")};
    return B_OK;
}
const pthread_t mainThread=pthread_self();
struct BRect {
    int l,t,r,b;
    BRect(int x,int y,int xx,int yy):l(x),t(y),r(xx),b(yy) {}
    bool operator==(const BRect& other) const {
        return l==other.l && t==other.t && r==other.r && b==other.b;
    }
};
struct BScreen {
    bool IsValid() const { return !getenv("NO_SCREEN"); }
    BRect Frame() const {
        if (getenv("PORTRAIT")) return {0,0,1199,1919};
        if (getenv("OTHER_DISPLAY")) return {0,0,1023,767};
        return {0,0,1919,1199};
    }
};
struct BApplication {
    bool quit=false;
    BApplication(const char* signature,status_t* init) {
        assert(!strcmp(signature,"application/x-vnd.RenkuOS-N150GPUTest"));
        *init=getenv("NO_APP") ? -1:B_OK;
    }
    int InitCheck() { return B_OK; }
    virtual void ReadyToRun()=0;
    virtual void Pulse()=0;
    virtual bool QuitRequested()=0;
    void Quit() { quit=true; }
    void SetPulseRate(int rate) { assert(rate>0); }
    void Run() {
        assert(!QuitRequested());
        ReadyToRun();
        ReadyToRun();
        unsigned pulses=0;
        while (!quit) {
            assert(++pulses<10000);
            usleep(1000);
            Pulse();
        }
        assert(QuitRequested());
        printf("pulses=%u\n",pulses);
    }
};
struct BAlert {
    bool prompt;
    BAlert(const char* title,const char* text,const char* first,const char* second,
        const char* third,int,int style):prompt(second!=nullptr) {
        assert(!pthread_equal(mainThread,pthread_self()));
        assert(!strcmp(title,"N150 GPU Test") && first && !third);
        printf("%s style=%d\n%s\n",prompt ? "CONFIRM":"RESULT",style,text);
    }
    void SetShortcut(int button,int key) { assert(button==0 && key==B_ESCAPE); }
    int Go() {
        if (prompt && getenv("TURN")) setenv("PORTRAIT","1",1);
        if (prompt && getenv("RACE")) assert(!mkdir("./Desktop/N150-Results",0700));
        const int reply=prompt && !getenv("CANCEL") ? 1:0;
        delete this;
        return reply;
    }
};
'''
main = r'''
int main(int argc,char** argv) {
    return suite::requested(argc,argv) ? suite::run():2;
}
'''
script = r'''set -eu
test -n "$BASH_VERSION"
echo started >> calls
if [[ -n ${HOLD:-} ]]; then
    for ((i=0;i<500;i++)); do [[ ! -e release ]] || break; sleep 0.02; done
fi
mkdir Desktop/N150-Results
printf '%s' "$SAMPLE" > Desktop/N150-Results/SUMMARY.txt
if [[ -z ${NO_ZIP:-} ]]; then
    printf 'fixture build\n' > Desktop/N150-Results/BUILD.txt
    if [[ ${ZIP_MODE:-} != missing_index ]]; then
        printf 'fixture index\n' > Desktop/N150-Results/RESULTS.tsv
    fi
    printf 'fixture\n' > Desktop/N150-Results/desktop.log
    "$WRITER" "$PWD/Desktop/N150-Results" "$PWD/Desktop/N150-Results.zip"
    python3 - <<'PYTHON'
import os, struct
from pathlib import Path
path = Path('Desktop/N150-Results.zip')
mode = os.environ.get('ZIP_MODE','valid')
raw = bytearray(path.read_bytes())
if mode == 'literal': raw = bytearray(b'fixture')
if mode == 'truncated': raw = raw[:-1]
if mode == 'central_count': raw[-12] ^= 1
if mode == 'local_offset':
    start = struct.unpack_from('<I', raw, len(raw)-6)[0]
    raw[start+42] ^= 1
if mode == 'bad_summary_crc':
    start = struct.unpack_from('<I',raw,len(raw)-6)[0]
    raw[14] ^= 1
    raw[start+16] ^= 1
if mode == 'duplicate_summary':
    # The real writer produced a last desktop.log member. Change its
    # two matching names (both the same length) to duplicate SUMMARY.
    start = struct.unpack_from('<I',raw,len(raw)-6)[0]
    pos = start
    while pos < len(raw)-22:
        n = struct.unpack_from('<H',raw,pos+28)[0]
        if raw[pos+46:pos+46+n] == b'desktop.log':
            at = struct.unpack_from('<I',raw,pos+42)[0]
            assert raw[at+30:at+30+n] == b'desktop.log'
            raw[pos+46:pos+46+n] = b'SUMMARY.txt'
            raw[at+30:at+30+n] = b'SUMMARY.txt'
            break
        pos += 46+n
    else: raise AssertionError('missing desktop.log')
if mode == 'summary_mismatch':
    summary=Path('Desktop/N150-Results/SUMMARY.txt')
    summary.write_bytes(summary.read_bytes().replace(b'test0 PASS  ',b'test0 FAIL  ',1))
path.write_bytes(raw)
PYTHON
fi
if [[ -n ${SIGNAL:-} ]]; then kill -TERM "$$"; fi
exit "${EXIT:-0}"
'''
launcher = '/boot/home/Desktop/N150 GPU Test'
sample = ('N150 0123456789  |  scanout timing unmeasured\n'
          + ''.join('test'+str(i)+' PASS  '+'р'*88+' FAIL  words in detail\n' for i in range(17))
          + 'CPU   SOFTWARE  эталонная программа\n')
with tempfile.TemporaryDirectory() as work:
    root = Path(work)
    unit = root/'suite.cpp'
    unit.write_text(fixture+body+main)
    binary = root/'suite'
    subprocess.run([os.environ.get('CXX', 'g++'), '-std=c++17', '-Wall', '-Wextra', '-Werror',
                    '-fno-exceptions', '-fno-rtti', '-O2', '-pthread', '-no-pie',
                    '-fsanitize='+os.environ.get('SANITIZE', 'undefined'),
                    '-fno-sanitize-recover=all', str(unit), '-o', str(binary)], check=True)
    writer_unit=root/'writer.cpp'
    writer_unit.write_text('#include "N150SuiteArchive.h"\nint main(int argc,char** argv) '
                           '{return argc==3 ? n150_archive::save(argv[1],argv[2]):2;}\n')
    writer=root/'writer'
    subprocess.run([os.environ.get('CXX','g++'),'-std=c++17','-Wall','-Wextra','-Werror','-O2',
                    '-I'+str(app),str(writer_unit),'-o',str(writer)],check=True)

    def home(name, bash='bin/bash'):
        path = root/name
        path.mkdir()
        (path/'settings').mkdir()
        (path/'Desktop').mkdir()
        if bash:
            (path/bash).parent.mkdir(parents=True)
            (path/bash).symlink_to('/bin/bash')
        (path/'settings/N150-Run.sh').write_text(script)
        return path

    def process(path, args, image=launcher, **values):
        env = dict(os.environ, SUITE_IMAGE=image, SAMPLE=sample, WRITER=str(writer))
        env.update(values)
        return subprocess.Popen([binary, *args], cwd=path, env=env, stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE, text=True, encoding='utf-8')

    def check(child, code):
        out, err = child.communicate(timeout=10)
        assert not err and child.returncode == code, (child.returncode, code, out, err)
        return out

    path = home('user')
    for args in (('--qualify-rcs',), ('--server', 'window', '480'), ('--check-view',),
                 ('--suite', 'bad'), ('--suite-archive',)):
        assert not check(process(path, args), 2)
    for wrong in ('N150 GPU Test', launcher+'.bak', '/boot/system/bin/n150_desktop_run'):
        assert not check(process(path, [], wrong), 2)
    assert not check(process(path, [], NO_APP='1'), 1)
    assert 'CONFIRM' in check(process(path, [], CANCEL='1'), 130)
    assert not (path/'calls').exists()
    # Do not consume this boot's single attempt. Retry on the same desktop.
    for kind in ('NO_SCREEN', 'PORTRAIT', 'OTHER_DISPLAY', 'TURN'):
        out = check(process(path, [], **{kind: '1'}), 75)
        assert ('CONFIRM' in out) == (kind == 'TURN')
        if kind in ('PORTRAIT', 'TURN'):
            assert 'Preferences' in out and '1920×1200' in out
        assert not (path/'Desktop/N150-Results').exists()
        assert not (path/'Desktop/N150-Results.zip').exists()
        assert not (path/'settings/.N150-GPU-Test.lock').exists()
        assert not (path/'calls').exists()
    pending = process(path, [], HOLD='1')
    for i in range(500):
        if (path/'calls').exists():
            break
        time.sleep(0.01)
    assert (path/'calls').exists()
    assert 'CONFIRM' not in check(process(path, ['--suite']), 75)
    time.sleep(0.04)
    (path/'release').touch()
    out = check(pending, 0)
    assert out.count('CONFIRM') == 1 and sample in out and 'N150-Results.zip' in out
    assert 'PASS=17 FAIL=0 BLOCKED=0 SOFTWARE=1 NOT TESTED=0' in out
    assert 'структура и сводка совпадают' in out and 'не подтверждает полное аппаратное ускорение' in out
    assert int(out.split('pulses=')[-1]) >= 2
    out = check(process(path, [], PORTRAIT='1'), 73)
    assert 'CONFIRM' not in out and sample in out
    assert (path/'calls').read_text() == 'started\n'
    assert not (path/'settings/.N150-GPU-Test.lock').exists()
    for shell in ('system/bin/bash', 'boot/system/bin/bash'):
        alt = home(shell.split('/')[0], shell)
        assert sample in check(process(alt, ['--suite'], '/boot/system/bin/n150_desktop_run'), 0)
    assert 'Bash' in check(process(home('missing', None), []), 127)
    path = home('archive')
    (path/'Desktop/N150-Results.zip').write_text('previous')
    assert 'CONFIRM' not in check(process(path, []), 73)
    assert not (path/'calls').exists()
    path = home('race')
    assert 'CONFIRM' in check(process(path, [], RACE='1'), 73)
    assert not (path/'calls').exists()
    for i, (code, options) in enumerate([(37, dict(EXIT='37')), (143, dict(SIGNAL='1')),
                                         (1, dict(NO_ZIP='1')), (1, dict(SAMPLE='')),
                                         (1, dict(SAMPLE='X'*8192))]):
        out = check(process(home('failure'+str(i)), [], **options), code)
        assert 'RESULT' in out
        if code > 1:
            assert sample in out and str(code) in out
    for i, (state, code) in enumerate((('FAIL',1),('BLOCKED',2),('NOT TESTED',2))):
        summary=sample.replace('test0 PASS  ', 'test0 '+state+'  ',1)
        out=check(process(home('status'+str(i)), [], SAMPLE=summary), code)
        assert summary in out and state+'=1' in out and 'структура и сводка совпадают' in out
        assert 'RESULT style=5' in out
    for i, bad in enumerate(('literal','truncated','central_count','local_offset',
                              'bad_summary_crc','duplicate_summary','summary_mismatch','missing_index')):
        out=check(process(home('zip-fault'+str(i)),[], ZIP_MODE=bad),1)
        assert 'не является проверенным готовым отчётом' in out
        assert 'структура и сводка совпадают' not in out
    for i, malformed in enumerate((sample[:-1],sample.splitlines()[0]+'\n',
                                   sample.replace('test0 PASS  ', 'test0 MAYBE  ',1))):
        out=check(process(home('summary-fault'+str(i)), [], SAMPLE=malformed),1)
        assert 'статусы не распознаны' in out
    print('PASS suite Tracker, CLI, unique signature, concurrent launch, 18 UTF-8 result lines, '
          'failed or cancelled child, retained results, real bash and ZIP32 structural/summary checks; '
          '3 result states, 8 broken archives, 3 malformed summaries rejected. GUI=MODEL GPU=NOT_RUN')
