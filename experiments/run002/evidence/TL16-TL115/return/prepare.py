from pathlib import Path
import sys
d=Path(sys.argv[1])
def sub(filename,pattern,after):
    p=d/filename
    s=p.read_text()
    assert s.count(pattern)==1,(pattern,s.count(pattern))
    p.write_text(s.replace(pattern,after))
sub('model.cpp','static unsigned badJob=0;', 'static unsigned badJob=0, at16=0; static bool tl16Changed=false;')
sub('model.cpp','if (publications==2) {\n        auto* csb','if (publications==at16) {\n        auto* csb')
sub('model.cpp','csb[2]^=3ULL<<47;', 'csb[2]^=uint64_t(at16^(at16-1))<<47;')
sub('model.cpp','publications==3 && scenario16==Case16::Restore','publications==at16 && scenario16==Case16::Restore')
sub('model.cpp','scenario16==Case16::NoCursor ? 2:0','scenario16==Case16::NoCursor && publications+1==at16 ? 2:0')
sub('tl11-submission.inc','publications==1 && port==ports[4] && scenario16==Case16::BeforeLoad','publications+1==at16 && port==ports[4] && scenario16==Case16::BeforeLoad')
sub('tl11-submission.inc','loads==2 && scenario16==Case16::AfterLoad', 'loads==at16 && scenario16==Case16::AfterLoad')
sub('model.cpp','''case Case16::BadPixels:
                reinterpret_cast<uint8_t*>(f.data[kDestinationPage])[608]^=1; break;''', '''case Case16::StaleTable: job.evidence[0]^=1; break;
            case Case16::LateReceipt: job.hwsp[0x100/4]--; break;
            case Case16::BadPixels: break;''')
# A clock call occurs after the data comparison and before the next request.
# Change the Linux device fixture only, while the first or second receipt is held.
sub('model.cpp','int64_t system_time() {','''int64_t system_time() {
    if (unsigned(scenario16)>=21 && !tl16Changed && gN150M2.verified+1==at16 && at16>=2) {
        tl16Changed=true;
        assert(publications+1==at16 && loads==publications && f.active && f.slLive && f.dataLive && ggttSet==7 && ggttClear==0);
        auto* const hwsp=reinterpret_cast<uint32_t*>(f.data[kPageCount+1]);
        switch (unsigned(scenario16)) {
        case 21: f.data[3][6]^=0x1000; break; // private page-table copy
        case 22: f.data[kPageCount+2][0]^=1; break; // previous completion
        case 23: hwsp[0x100/4]--; break; // sequence
        case 24: hwsp[kCsbTailOffset/4]=0; break;
        case 25: reinterpret_cast<uint8_t*>(f.data[kDestinationPage])[at16==2 ? 288:608]^=1; break;
        case 26: reinterpret_cast<uint8_t*>(f.data[kSourcePage])[288]^=1; break;
        case 27: reg(0x22510)^=1; break; // descriptor
        case 28: reg(0x22034)^=8; break; // ring head
        case 29: reg(0x22080)^=4096; break; // HWSP binding
        case 30: reg(0x223a0)^=256; break; // cursor
        default: assert(false);
        }
    }''')
s=Path('tests/run002-m2-live/live-entry.inc').read_text()
s=s.replace('scenario16=Case16::Live;', '''scenario16=Case16(atoi(getenv("TL_FAULT")));
            at16=atoi(getenv("TL_AT"));
''')
s=s.replace('badJob=fault;', 'badJob=scenario16==Case16::BadPixels ? at16 : 0;')
s=s.replace('for (unsigned at=1;at<=3;at++) run(LegacyValid,at);','')
s=s.replace('puts("PASS M2 boot model: 4 sessions, 12 ordered BLTs, one release per session");','')
(d/'live-entry.inc').write_text(s)
s=Path('tests/run002-m2-live/live-verdict.inc').read_text()
start=s.index('if (badJob) {')
s=s[:start]+'''
printf("TLR trial=%u fault=%u at=%u rc=%d verdict=%u reason=%s attempts=%u submitted=%u proved=%u verified=%u loads=%u pubs=%u pte=%u/%u released=%u active=%u data=%u sl=%u panel=%u dma=%u\\n",
    unsigned(ringTest::trial),unsigned(scenario16),at16,rc,ledger.outcome,n150_failure_name(proof.firstFailure),first.data.attempted,first.data.submitted,
    first.data.proved,first.data.verified,loads,publications,ggttSet,ggttClear,unsigned(f.released),unsigned(f.active),unsigned(f.dataLive),unsigned(f.slLive),
    unsigned(panelReturned()),proof.dmaTransition);
fflush(stdout);
if (quarantineCase(scenario16) || unsigned(scenario16)>=21) {
    if (unsigned(scenario16)>=21) {
        assert(tl16Changed && loads+1==at16 && publications==loads);
        assert(first.data.verified==loads && first.data.submitted==loads);
    }
    assert(proof.dmaTransition==N150_DMA_QUARANTINED && proof.firstFailure);
    assert(!ringTest::detachedTooEarly && !ringTest::clearedTooEarly && !ringTest::resumedTooEarly);
    assert(ledger.outcome!=N150_HARDWARE_PASSED && rc!=B_OK);
    assert(!f.released && f.dataLive && f.slLive && f.active && !panelReturned() && ggttSet==7 && ggttClear==0);
    assert(ledger.outcome==N150_QUARANTINED);
    assert(first.data.attempted<=at16 && first.data.submitted<=at16 && first.data.verified<=at16);
    assert(loads<=at16 && publications<=at16 && !references && acquisitions==1);
    panelClose(true);
    return true;
}
''' + s[start:]
(d/'live-verdict.inc').write_text(s)
