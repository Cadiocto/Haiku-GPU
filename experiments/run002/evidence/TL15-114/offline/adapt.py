#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Instantiate a TL15-only copy of the pinned TL12 readers in a clean scratch dir."""
from pathlib import Path
import hashlib, re, shutil, subprocess, sys

BASE = '005e82426864bd64243557f0d1f12cc075d9b703'
PKG = 'experiments/run002/evidence/TL12-REPLAY/offline'
TREE = '57ea91ce40a3d1d104f348c242d818cedceb3cbf'
OLD_ISO = '43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab'
PRE_GT = 'f351d1ef3adeb68572a29c44babb371f40ce6e3d291c70fe2fe3ec6d825f76cf'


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
        body = body.replace('candidate_46d4_profile/v5','candidate_46d4_profile/v8')
        body = body.replace('n150_platform_46d4_contract/v6','n150_platform_46d4_contract/v9')
        body = body.replace('n150_display_owner/v6','n150_display_owner/v7')
        if file == 'verify-live-extra.py':
            body = replace(body, "b'n150_proof load=', b'n150_session_refused stage=launch'",
                           "b'n150_origin tl=15 build=', b' gt=%u%02u%08x ctl=%u%02u%08x end', b'gt_fault', b'n150_csb raw=', b'n150_proof load=', b'n150_session_refused stage=launch'")
            body = replace(body, "b'candidate_session_v1=', b'candidate_early='",
                           "b'candidate_telemetry=15 build=', b'gt_fault', b'candidate_session_v1=', b'candidate_early='")
            body = replace(body, "for prefix, version in ((", "for prefix, version in ((b'n150_display_owner/v', b'7'), (")
            body = replace(body, 'OLD = {', f"OLD = {{\n    'ffea62f1776dcf78ce17def33ab5ae309adf9eddd197de98e21bf1e99c89f1a1',\n    '{OLD_ISO}',\n    '273aa3ce1edf2a1692bb6b5a0b148abff5e27da195e136596ab2a68853d19181',")
            body = replace(body, "n150_platform_46d4_contract/v', b'6'", "n150_platform_46d4_contract/v', b'9'")
            body = replace(body, "candidate_46d4_profile/v', b'5'", "candidate_46d4_profile/v', b'8'")
            body = replace(body, 'OLD = {', f"OLD = {{\n    '84c04493202a714cc9add8dfff1a363f8d0b64f630c6a8447a772b863a5e692f',\n    '{PRE_GT}',")
        elif file == 'test-verify-live-extra.py':
            body = replace(body, '        controls = [', '''        controls = [
            ('native/'+v.MODULE, b'n150_origin tl=15', b'n150_origin tl=13', 'markers'),
            ('native/'+v.MODULE, b' gt=%u%02u%08x ctl=%u%02u%08x end', b' gt=%u%02u%04x ctl=%u%02u%08x end', 'markers'),
            ('native/'+v.MODULE, b' ctl=%u%02u%08x end', b' ctl=%u%02u%04x end', 'markers'),
            ('native/'+v.MODULE, b'gt_fault', b'no_fault', 'markers'),
            ('native/n150-candidate-report', b'gt_fault', b'no_fault', 'markers'),
            ('native/'+v.MODULE, b'n150_csb raw=', b'n150_csb old=', 'markers'),
            ('native/n150-candidate-report', b'candidate_telemetry=15', b'candidate_telemetry=13', 'markers'),''')
        elif file == 'inspect-image.py':
            new = hashlib.sha256((source/'experiments/run002/kernel/live-capture-bcs0.sh').read_bytes()).hexdigest()
            body = replace(body, '3b8df8a609b2a1b5b5231f5efb3f5da84a6668f73030d3ddf8749c2b3a412aa9', new)
            body = replace(body, "and b'legacy_unsupported' in capture", """and b'legacy_unsupported' in capture
                    and all(k in capture for k in (b'leg_init',b'leg_exec',b'leg_ok0',b'leg_ok1',b'n150_csb ',b' v=15',b'reset=9',
                                                   b'n150_origin ',b'candidate_telemetry=15 build=',b'park=$park gt=$gt ctl=$ctl',b'gt_fault'))""")
            body = body.replace('TL12','TL15')
            # Execute adapted boot checks and TL13 negatives as separate logged stages.
            body = replace(body, """        runpy.run_path(str(here/'boot-edges.py'))['verify'](Path(work))
        subprocess.run([sys.executable, '-B', here/'test-boot-edges.py', work], check=True)""",
                           "        require(keep is not None, 'extracted files required for TL15')")
        elif file == 'check-run.py':
            body = replace(body, 'PASS TL06 121 session checks', 'PASS TL06 123 session checks', 2)
            proof = (source/'tests/run002-probe-stack/test-route-tl13.py').read_text()
            check = (source/'tests/run002-vtd-native/check.sh').read_text()
            gt_count, = re.findall(r'grep "\^PASS TL14 GT ([0-9]+) "',check)
            sessions, = re.findall(r'assert len\(keys\) == ([0-9]+)', proof)
            mutations, = re.findall(r'assert negative == ([0-9]+)', proof)
            if int(sessions)<41 or int(mutations)<13:
                raise ValueError('incomplete TL13 model checks')
            body = replace(body,'PASS TL10 8 returns at CTL=1/0','PASS TL10 10 returns at CTL=1/0')
            body = replace(body,'PASS TL10 27 refusals, ownership',
                           'PASS TL10 26 refusals and LegacyValid retirement, ownership')
            body = replace(body, "    for log in ('BCS0-host-tests.log'", "    prior_gt = None\n    for log in ('BCS0-host-tests.log'")
            body = replace(body, "        for marker in ('PASS TL12", """        import re
        counts = [int(m[1]) for row in rows if (m:=re.fullmatch(r'PASS TL13 ([0-9]+) owner105 synthetic inventory [+] cold Execlists sessions',row))]
        assert counts==[SESSION_COUNT], (log,'TL13',counts)
        joined = [r for r in rows if r.startswith('PASS TL13 SESSION_COUNT sessions + TL12 control, 8 returns, 10 cancellations, ')
                  and r.endswith('MUTATION_COUNT contradictions rejected')]
        assert len(joined)==1, (log,'TL13 combined',joined)
        print('TL13_LINKED_HOST_SESSIONS',log,counts[0],joined[0])
        signatures = [re.fullmatch(r'PASS TL14 ([0-9]+) sessions, ([0-9]+) positive, ([0-9]+) clean cancellations, ([0-9]+) retained, ([0-9]+) post-seed failures, ([0-9]+) corrupt reports rejected, Linux model only', r) for r in rows]
        metrics, = [tuple(map(int,m.groups())) for m in signatures if m]
        assert metrics==(75,12,5,51,10,28), (log,'TL14 coverage',metrics)
        assert rows.count(f'PASS TL14 {metrics[0]} owner107 and control sessions')==1, (log,'TL14 sessions')
        strict, = [r for r in rows if re.fullmatch(r'PASS TL15 version, build and SID, model only, 3 positive, [1-9][0-9]* negative controls and [1-9][0-9]* loss/mixing checks',r)]
        assert strict.endswith(', 1 negative controls and 124 loss/mixing checks')
        assert rows.count('PASS TL14 unversioned warm execution refused, explicit archive mode preserved')==1
        print('TL14_CSB_HOST',log,*metrics,strict)
        for s in ('PASS TL15 CTL 134 Linux model sessions, no target execution',
                  'PASS TL15 RESET_CTL 134 model sessions, 17 controls, 117 refusals with raw evidence',
                  'PASS TL15 shell and Python RESET_CTL, 4 additional valid controls, 112 damaged, historical or mixed records rejected in live mode'):
            assert rows.count(s)==1, (log,'TL15',s)
            print('TL15_RESET_HOST',log,s)
        gt = [s for s in rows if s.startswith('PASS TL14 GT ')]
        assert GT_COUNT>=23 and len(gt)==3, (log,'GT coverage',gt)
        assert gt[0]=='PASS TL14 GT GT_COUNT Linux model sessions, no target execution', (log,gt)
        assert gt[1]=='PASS TL14 GT GT_COUNT joined Linux fault and control sessions', (log,gt)
        result=re.fullmatch(r'PASS TL14 GT shell, bundle and kernel-only controls, ([0-9]+) accepted, ([0-9]+) damaged or contradictory samples rejected, Linux model only',gt[2])
        assert result and int(result[1])>=17 and int(result[2])>=137, (log,'GT controls',gt)
        assert prior_gt is None or prior_gt==gt, (log,'different GT results',prior_gt,gt)
        prior_gt=gt
        print('TL14_GT_HOST',log,GT_COUNT,*result.groups())
        for gate in ('PASS TL13 45 final permission and state checks, all 5 guarded stores withheld, no LOAD or release',
                     'PASS TL13 EQ stayed pending, no LOAD or release',
                     'PASS TL13 clock revocation before HWSTAM and GFX_MODE, no work',
                     'PASS TL13 cold CSB 5 sessions, 2 invalid cursors left untouched, 98 contradictions rejected'):
            assert rows.count(gate)==1, (log,'TL13-K',gate)
            print('TL13_K',log,gate)
        for marker in ('PASS TL12""".replace('SESSION_COUNT',sessions).replace('MUTATION_COUNT',mutations).replace('GT_COUNT',gt_count))
        elif file == 'closure.py':
            body = replace(body, "            assert not names", """            assert not names
            player = z.read(prefix+'media/MediaPlayer')
            assert z.read(prefix+'media/PLAYER.sha256').decode().splitlines().count(
                hashlib.sha256(player).hexdigest()+'  MediaPlayer') == 1
            external['external/MediaPlayer'] = player""")
        elif file == 'boot-edges.py':
            old = body[body.index("    ledger = user.dis('inspectLedger')"):body.index("    print('SID_IOCTL=")]
            body = replace(body, old, "    check_cli_sessions(user)\n")
            body = replace(body, 'def verify_ioctl(report, site, user):',
                           Path(__file__).with_name('session-cli.py').read_text()+'\n\ndef verify_ioctl(report, site, user):')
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
            body = replace(body, '#include <stddef.h>', '#include <stddef.h>\n#include "NativeDisplayOwner.h"\n#include "NativeEnginePark.h"')
            body = replace(body, ' CHECK(sizeof(void*));', """ CHECK(sizeof(void*));
 static_assert(sizeof(GtFault)==0x18 && offsetof(GtFault,finalAck)==0x14);
 static_assert(sizeof(BcsOriginal)==0xf8);
 static_assert(sizeof(ResetGuard)==0x14 && offsetof(ResetGuard,finalAck)==0x10);
 static_assert(offsetof(BcsOriginal,ctl)==0x88);
 CHECK(offsetof(BcsOriginal,ctl));
 static_assert(offsetof(NativeGpuMmio,fWatch)==0x508);
 static_assert(offsetof(NativeGpuMmio,fDomain)==0x510);
 static_assert(offsetof(NativeGpuMmio,fGuc)==0x520);
 CHECK(offsetof(NativeGpuMmio,fWatch));
 CHECK(offsetof(NativeGpuMmio,fDomain));
 CHECK(offsetof(NativeGpuMmio,fGuc));
 static_assert(offsetof(BcsOriginal,gt)==0x70);
 static_assert(offsetof(BcsOriginal,entry)==0xa0);
 static_assert(offsetof(NativeEnginePark,fImage)==0x1a0);
 static_assert(offsetof(NativeEnginePark,fGtPhase)==0x394);
 static_assert(offsetof(NativeGpuMmio,fImage)==0);
 static_assert(offsetof(NativeGpuMmio,fManaged)==0x398);
 static_assert(offsetof(NativeGpuMmio,fGtPhase)==0x480);
 CHECK(sizeof(GtFault));
 CHECK(offsetof(GtFault,finalAck));
 CHECK(offsetof(BcsOriginal,gt));
 CHECK(offsetof(NativeEnginePark,fGtPhase));
 CHECK(offsetof(NativeGpuMmio,fGtPhase));
 static_assert(offsetof(BcsOriginal,cursor)==0xc);
 static_assert(offsetof(BcsOriginal,entryMask)==0xc8);
 static_assert(offsetof(BcsOriginal,workingMask)==0xcc);
 static_assert(offsetof(BcsOriginal,coldSnapshot)==0xd0);
 static_assert(offsetof(BcsOriginal,adoption)==0xec);
 static_assert(offsetof(NativeGpuMmio,fProvider)==0x3b0);
 static_assert(offsetof(NativeGpuMmio,fEpoch)==0x2a0);
 static_assert(offsetof(NativeGpuMmio,fInstalled)==0x3e9);
 static_assert(offsetof(NativeGpuMmio,fRetiring)==0x3eb);
 static_assert(offsetof(NativeGpuMmio,fParkCursor)==0x538);
 static_assert(offsetof(NativeGpuMmio,fSqSaved)==0x530);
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
