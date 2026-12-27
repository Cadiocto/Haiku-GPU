#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Instantiate a TL13-only copy of the pinned TL12 readers in a clean scratch dir."""
from pathlib import Path
import hashlib, re, shutil, subprocess, sys

BASE = '005e82426864bd64243557f0d1f12cc075d9b703'
PKG = 'experiments/run002/evidence/TL12-REPLAY/offline'
TREE = '57ea91ce40a3d1d104f348c242d818cedceb3cbf'
OLD_ISO = '43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab'


def replace(body, old, new, n=1):
    if body.count(old) != n:
        raise ValueError('baseline reader changed: '+old)
    return body.replace(old, new)


def adapt(repo, source, out):
    def git(*args):
        return subprocess.check_output(['git', '-C', repo, *args])
    if git('rev-parse', BASE+':'+PKG).decode().strip() != TREE:
        raise ValueError('TL12 reader tree mismatch')
    out.mkdir()
    names = ('verify-live verify-live-extra test-verify-live-extra check-loader verify-native closure '
             'check-run check-gop-kernel inspect-image seal abi07 linkage literals boot-edges return-proof')
    for file in [f+'.py' for f in names.split()]+['layout.cpp','layout.sh']:
        body = git('show', BASE+':'+PKG+'/'+file).decode()
        body = body.replace('candidate_46d4_profile/v5','candidate_46d4_profile/v6')
        body = body.replace('n150_platform_46d4_contract/v6','n150_platform_46d4_contract/v7')
        body = body.replace('n150_display_owner/v6','n150_display_owner/v7')
        if file == 'verify-live-extra.py':
            body = replace(body, "for prefix, version in ((", "for prefix, version in ((b'n150_display_owner/v', b'7'), (")
            body = replace(body, 'OLD = {', f"OLD = {{\n    '{OLD_ISO}',\n    '273aa3ce1edf2a1692bb6b5a0b148abff5e27da195e136596ab2a68853d19181',")
            body = replace(body, "n150_platform_46d4_contract/v', b'6'", "n150_platform_46d4_contract/v', b'7'")
            body = replace(body, "candidate_46d4_profile/v', b'5'", "candidate_46d4_profile/v', b'6'")
        elif file == 'inspect-image.py':
            new = hashlib.sha256((source/'experiments/run002/kernel/live-capture-bcs0.sh').read_bytes()).hexdigest()
            body = replace(body, '3b8df8a609b2a1b5b5231f5efb3f5da84a6668f73030d3ddf8749c2b3a412aa9', new)
            body = replace(body, "and b'legacy_unsupported' in capture", """and b'legacy_unsupported' in capture
                    and all(k in capture for k in (b'leg_init',b'leg_exec',b'leg_ok0',b'leg_ok1'))""")
            body = body.replace('TL12','TL13')
            # Execute adapted boot checks and TL13 negatives as separate logged stages.
            body = replace(body, """        runpy.run_path(str(here/'boot-edges.py'))['verify'](Path(work))
        subprocess.run([sys.executable, '-B', here/'test-boot-edges.py', work], check=True)""",
                           "        require(keep is not None, 'extracted files required for TL13')")
        elif file == 'check-run.py':
            proof = (source/'tests/run002-probe-stack/test-route-tl13.py').read_text()
            sessions, = re.findall(r'assert len\(keys\) == ([0-9]+)', proof)
            mutations, = re.findall(r'assert negative == ([0-9]+)', proof)
            if int(sessions)<41 or int(mutations)<13:
                raise ValueError('incomplete TL13 model checks')
            body = replace(body,'PASS TL10 8 returns at CTL=1/0','PASS TL10 10 returns at CTL=1/0')
            body = replace(body,'PASS TL10 27 refusals, ownership',
                           'PASS TL10 26 refusals and LegacyValid retirement, ownership')
            body = replace(body, "        for marker in ('PASS TL12", """        import re
        counts = [int(m[1]) for row in rows if (m:=re.fullmatch(r'PASS TL13 ([0-9]+) owner105 synthetic inventory [+] cold Execlists sessions',row))]
        assert counts==[SESSION_COUNT], (log,'TL13',counts)
        joined = [r for r in rows if r.startswith('PASS TL13 SESSION_COUNT sessions + TL12 control, 8 returns, 10 cancellations, ')
                  and r.endswith('MUTATION_COUNT contradictions rejected')]
        assert len(joined)==1, (log,'TL13 combined',joined)
        print('TL13_LINKED_HOST_SESSIONS',log,counts[0],joined[0])
        for gate in ('PASS TL13 45 final permission and state checks, all 5 guarded stores withheld, no LOAD or release',
                     'PASS TL13 EQ stayed pending, no LOAD or release',
                     'PASS TL13 clock revocation before HWSTAM and GFX_MODE, no work',
                     'PASS TL13 cold CSB 5 sessions, 2 invalid cursors left untouched, 98 contradictions rejected'):
            assert rows.count(gate)==1, (log,'TL13-K',gate)
            print('TL13_K',log,gate)
        for marker in ('PASS TL12""".replace('SESSION_COUNT',sessions).replace('MUTATION_COUNT',mutations))
        elif file == 'closure.py':
            body = replace(body, "            assert not names", """            assert not names
            player = z.read(prefix+'media/MediaPlayer')
            assert z.read(prefix+'media/PLAYER.sha256').decode().splitlines().count(
                hashlib.sha256(player).hexdigest()+'  MediaPlayer') == 1
            external['external/MediaPlayer'] = player""")
        elif file == 'boot-edges.py':
            body = replace(body, 'def gate_client(e, caller, offset):',
                           Path(__file__).with_name('screen-jump.py').read_text() + 'def gate_client(e, caller, offset):')
            body = replace(body, '    inline = list(e.lookups(rows, GATE))',
                           "    if caller == 'screenLocked': screen_dispatch(t)\n    inline = list(e.lookups(rows, GATE))")
            i, j = body.index('def check_display('), body.index('def session_client(')
            body = body[:i]+Path(__file__).with_name('panel.py').read_text()+'\n\n'+body[j:]
            # Only kernel and stable client sites from TL12. Relocated provider,
            # handoff and mode-write sites are checked by route.py instead.
            i, j = body.index("    yield 'provider',provider"), body.index('def verify_v4(')
            body = body[:i]+"""    yield 'takeover',live_takeover,(k,)
    yield 'issued_clock',live_issued_clock,(k,)
    yield 'ticket_proof',live_ticket_proof,(k,)


"""+body[j:]
        elif file == 'seal.py':
            body = replace(body, "'+0x60]'", "'+0x68]'")
        elif file == 'return-proof.py':
            # fEntry moves these six handoff calls in NativeTranslatedDma by one pointer.
            body = re.sub(r'slot\(g,(start|held|restore),0x(50|60|68),',
                          lambda m: f'slot(g,{m[1]},0x{int(m[2],16)+8:x},',body)
        elif file == 'layout.cpp':
            body = replace(body, '#include <stddef.h>', '#include <stddef.h>\n#include "NativeDisplayOwner.h"')
            body = replace(body, ' CHECK(sizeof(void*));', """ CHECK(sizeof(void*));
 static_assert(offsetof(NativeGpuMmio,fProvider)==0x3b0);
 static_assert(offsetof(NativeGpuMmio,fEpoch)==0x2a0);
 static_assert(offsetof(NativeGpuMmio,fInstalled)==0x3e9);
 static_assert(offsetof(NativeGpuMmio,fRetiring)==0x3eb);
 static_assert(offsetof(NativeGpuMmio,fParkCursor)==0x520);
 static_assert(offsetof(NativeGpuMmio,fSqSaved)==0x518);
 static_assert(offsetof(NativeGpuMmio,fObservedRetired)==0x3ec);
 static_assert(offsetof(GgttProvider,neighbours)==0x28);
 static_assert(N150_SCREEN_KEEP_PCI==6);
 static_assert(sizeof(n150_panel_record)==48);
 static_assert(offsetof(n150_panel_record,nativeBcs)==45);
 static_assert(sizeof(n150_display_owner_info)==120);
 static_assert(offsetof(n150_display_owner_info,screen)==112);
 CHECK(offsetof(n150_panel_record,nativeBcs));
 CHECK(offsetof(n150_display_owner_info,screen));
 static_assert(sizeof(NativeTranslatedHandoff)==0x88);
 static_assert(offsetof(NativeTranslatedDma,fHandoff.park)==0x68);
 static_assert(offsetof(NativeTranslatedDma,fHandoff.requestLegacy)==0xc8);
 CHECK(sizeof(NativeTranslatedHandoff));
 CHECK(offsetof(NativeTranslatedDma,fHandoff.park));
 CHECK(offsetof(NativeTranslatedDma,fHandoff.requestLegacy));""")
        (out/file).write_text(body)
    shutil.copyfile(source/'tests/run002_native_stack.py',out/'run002_native_stack.py')
    for path in sorted(out.iterdir()):
        print(hashlib.sha256(path.read_bytes()).hexdigest(), path.name)


if __name__ == '__main__':
    adapt(*map(Path,sys.argv[1:]))
