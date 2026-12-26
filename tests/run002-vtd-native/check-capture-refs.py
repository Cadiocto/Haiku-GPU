#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux host model for the final report, including synthetic put failures.

Run from any directory. Only a temporary copy of the Linux fixture changes.
Actual production methods, CLI, report modules and panel bridge are linked by
check.sh. A put failure here means unknown consumption, never permission to
retry. The pinned kernel also masks an uninit failure at the outer put.
"""
from pathlib import Path
import shutil
import subprocess
import tempfile


def once(text, anchor, replacement):
    if text.count(anchor) != 1:
        raise SystemExit("Stale or ambiguous fixture anchor " + anchor)
    return text.replace(anchor, replacement)


hooks = r"""
enum { V4=1, V3=2, Detail=4, Again=8, Nested=32 };
struct Fault {
    unsigned absent, unreadable, denied;
    ProviderCase kind=Joined;
};
static Fault inject{};
static bool capturing, nested;
static unsigned gets[9], putsTried[9], failures;
static int firstRelease;
static unsigned calls;
static unsigned slot(const char* name) {
    if (!strcmp(name,RENKU_N150_PLATFORM_REPORT_V4)) return V4;
    if (!strcmp(name,RENKU_N150_PLATFORM_REPORT_V3)) return V3;
    if (!strcmp(name,RENKU_N150_PLATFORM_CONTRACT)) return nested ? 0u
        : putsTried[Detail] ? unsigned(Again) : unsigned(Detail);
    return 0;
}
static status_t captureGet(unsigned id,module_info** out) {
    if (inject.absent&id) return B_ENTRY_NOT_FOUND;
    assert(++gets[id]==1);
    if (id==V4) {
        static auto module=*reinterpret_cast<n150_platform_report_v4_info*>(modules[2]);
        if (inject.unreadable&V4) module.snapshot=nullptr;
        if (inject.unreadable&(8|16)) module.snapshot=[](n150_platform_status_v4* x)->status_t {
            assert(reinterpret_cast<n150_platform_report_v4_info*>(modules[2])->snapshot(x)==B_OK);
            if (inject.unreadable&16) x->snapshot.snapshot.v1.cap^=1; else x->reserved=1;
            return B_OK;
        };
        *out=&module.info;
    } else if (id==V3) {
        static auto module=*reinterpret_cast<n150_platform_report_info*>(modules[1]);
        if (inject.unreadable&V3) module.snapshot=[](n150_platform_status_v3*)->status_t {return B_ERROR;};
        *out=&module.info;
    } else {
        static auto module=*reinterpret_cast<n150_platform_contract_info*>(modules[0]);
        if (inject.unreadable&Detail) module.scanoutDetail=nullptr;
        if (inject.unreadable&32) module.scanoutDetail=[](n150_scanout_detail* out)->status_t {
            *out={1,sizeof(*out),5,0}; return B_OK;
        };
        *out=&module.info;
    }
    if ((inject.denied&Nested) && (id==V3 || id==V4)) {
        nested=true;
        assert((*out)->ops(B_MODULE_INIT)==B_OK);
        nested=false;
    }
    return B_OK;
}
static status_t capturePut(unsigned id) {
    assert(gets[id] && ++putsTried[id]==1);
    if ((inject.denied&Nested) && (id==V3 || id==V4)) {
        nested=true;
        assert(modules[id==V3 ? 1:2]->ops(B_MODULE_UNINIT)==B_BAD_VALUE);
        nested=false;
        failures|=Nested;
        firstRelease=B_BAD_VALUE;
        return B_OK; // Loader quarantines the view and hides its UNINIT error.
    }
    if (!(inject.denied&id)) return B_OK;
    failures|=id;
    const auto status=-100-int(id);
    if (!firstRelease) firstRelease=status;
    return status;
}
"""
check = r"""
    capturing=false;
    assert(summaries==1 && diagnostics==1 && publications==1 && copies==1 && fills==1);
    assert(gN150BootExercise.report(&ledger)==B_OK && gN150BootExercise.start_once()==B_NOT_ALLOWED);
    assert(n150_valid_outcome(ledger) && failures==inject.denied);
    for (unsigned id: {V4,V3,Detail,Again}) assert(gets[id]==putsTried[id]);
    const bool lost=inject.denied!=0;
    const bool invalid=inject.unreadable || (inject.absent&Detail) || ((inject.absent&3)==3);
    const bool unreliable=lost || invalid;
    assert((ledger.outcome==N150_HARDWARE_PASSED)==!unreliable);
    assert((rc==B_OK)==!unreliable);
    assert(captureLines==unsigned(unreliable) && loggedPuts==failures && loggedFirst==firstRelease);
    assert(!invalid || loggedRead);
    if (inject.unreadable&32) assert(missingScanout==1);
    assert(missingCache==unsigned(unreliable || (inject.absent&V4)));
    assert(ledger.verified==(kind==BadCopy ? 2u : kind==BadFill ? 1u
        : kind==NoCsb || kind==Uncertain || (!lost && invalid) ? 0u : 3u));
    n150_platform_status_v2 proof{};
    assert(c->diagnosticsV2(&proof)==B_OK);
    if (lost) {
        assert(ledger.outcome==N150_QUARANTINED && ledger.teardown && rc==B_BUSY);
        assert(gN150BootExercise.info.ops(B_MODULE_UNINIT)==B_BUSY);
        if (kind==BadCopy || kind==BadFill) assert(proof.firstFailure==N150_FAIL_GPU_DATA_MISMATCH);
        else if (kind==NoCsb) assert(proof.firstFailure==N150_FAIL_GPU_RETIREMENT_UNCERTAIN);
        else if (kind==Uncertain) assert(proof.firstFailure==N150_FAIL_ROUTE_LEASE_LOST);
        else if (kind==LatePixel) assert(proof.firstFailure==N150_FAIL_SCANOUT_REVALIDATION);
        else assert(proof.firstFailure==N150_FAIL_PLATFORM_RELEASE_FAILED);
        if (kind!=NoCsb && kind!=Uncertain) assert(proof.cleanupStatus==firstRelease);
    } else if (invalid) {
        assert(ledger.outcome==N150_FAILED && !ledger.teardown);
        if (inject.absent&Detail) assert(!proof.firstFailure && !n150_merge_candidate_report(proof,ledger));
        else assert(proof.firstFailure);
    }
    assert(merges==unsigned(!(inject.denied&Again) && !(inject.absent&Detail)));
    if (!(inject.absent&Detail)) assert(runReport(0)==0);
    printf("CAPTURE absent=%u unreadable=%u denied=%u kind=%u first=%s cleanup=%d outcome=%u mask=%u\n",
        inject.absent,inject.unreadable,inject.denied,unsigned(kind),n150_failure_name(proof.firstFailure),
        proof.cleanupStatus,ledger.outcome,ledger.verified);
    panelClose(kind==NoCsb || kind==Uncertain);
    return true;
"""

main = r"""
int main() {
    setvbuf(stdout,nullptr,_IONBF,0);
    const Fault cases[]={
        {0,0,0},{V4,0,0},{0,0,V4},{V4,0,V3},{0,0,Detail},
        {V4|V3,0,0},{Detail,0,0},{0,16,0},{0,32,0},
        {0,V4,0},{0,8,0},{V4,V3,0},{0,Detail,0},
        {0,V4,V4},{V4,V3,V3},{0,Detail,Detail},
        {0,V4|V3|Detail,V4|V3|Detail},{0,0,Detail|Again},
        {0,0,V4,BadCopy},{V4,0,V3,BadFill},{0,0,Detail,NoCsb},{0,0,Detail,Uncertain},
        {0,0,Nested},{V4,0,Nested},{0,0,Nested,BadCopy},{0,0,V4,LatePixel}
    };
    unsigned total=0;
    for (auto item:cases) {
        const auto child=fork();
        assert(child>=0);
        if (!child) { inject=item; _exit(bootOwner(inject.kind) ? 0 : 1); }
        int status=0;
        assert(waitpid(child,&status,0)==child);
        if (!WIFEXITED(status) || WEXITSTATUS(status)) {
            fprintf(stderr,"FAIL capture absent=%u unreadable=%u denied=%u kind=%u\n",
                item.absent,item.unreadable,item.denied,unsigned(item.kind));
            return 1;
        }
        ++total;
    }
    printf("PASS %u final capture Linux host cases\n",total);
}
"""

with tempfile.TemporaryDirectory() as work:
    src = Path(__file__).resolve().parents[2]
    repo = Path(work)
    for tree in ('experiments/run002', 'tests', 'src', 'headers'):
        shutil.copytree(src / tree, repo / tree)
    fixture = repo / 'tests/run002-vtd-native/flow.cpp'
    body = fixture.read_text()
    anchor = 'static bool omitTraceV4;'
    body = once(body, anchor, anchor + '''
static unsigned captureLines,loggedPuts,missingScanout;
static int loggedRead,loggedFirst;''')
    anchor = 'fputs(line,stdout);'
    body = once(body, anchor, r'''
    if (strstr(line,"n150_scanout_final cause=unavailable")) ++missingScanout;
    if (sscanf(line,"n150_capture read=%d put=%d failed_puts=%x",&loggedRead,&loggedFirst,&loggedPuts)==3)
        ++captureLines;
    ''' + anchor)
    anchor = 'status_t get_module(const char* name,module_info** out)\n{'
    body = once(body, anchor, hooks + anchor + '''
    if (actual && publications && slot(name)==V4 && !calls++) capturing=true;
    if (capturing && slot(name)) return captureGet(slot(name),out);''')
    anchor = 'status_t put_module(const char* name)\n{'
    body = once(body, anchor, anchor + '''
    if (nested && !strcmp(name,RENKU_N150_PLATFORM_CONTRACT)) return B_BAD_VALUE;
    if (capturing && slot(name)) return capturePut(slot(name));''')
    anchor = 'assert(put_module(RENKU_N150_BOOT_TRACE)==B_OK);'
    body = once(body, anchor, anchor + '\n    if (capturing) {\n' + check + '    }')
    fixture.write_text(once(body, 'int main()\n{', 'int baseline_main()\n{') + main)
    subprocess.run(['bash','tests/run002-vtd-native/check.sh'], cwd=repo, check=True)
