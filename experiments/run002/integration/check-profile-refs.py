#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux-only lifecycle regression, including overlapping report readers.

The test generates a fixture in a temporary directory. Only the Linux host
program is built. Search, module images, mutex implementation, devices, and
other OS facilities are simulated. The selected init/uninit/get/put routines
are read from the pinned OS sources supplied on the command line.
"""
import hashlib
from pathlib import Path
import argparse
import shutil
import subprocess
import tempfile

cli = argparse.ArgumentParser(description=__doc__)
cli.add_argument('project', type=Path, help='Clean Haiku-GPU tree')
cli.add_argument('source_cpp', type=Path, help='Source/src/system/kernel/module.cpp')
cli.add_argument('source_h', type=Path, help='Source/headers/os/drivers/module.h')
args = cli.parse_args()


def pinned(path,digest):
    raw=Path(path).read_bytes()
    if hashlib.sha256(raw).hexdigest()!=digest:
        raise SystemExit('Expected RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, got a different '+str(path))
    source=raw.decode().splitlines(True)
    return lambda a,b: ''.join(source[a-1:b])
src=pinned(args.source_cpp,'5b60cbbaa4673d2a6ca93345df1f5e8203822d740c4d510090acc8ad8f98c8eb')
hdr=pinned(args.source_h,'32b1f28cca3dec3f1388aca352d42f1ac9b07add3e0370aee0c693ae61c87454')

def once(text, anchor, replacement):
    if text.count(anchor)!=1:
        raise SystemExit('Ambiguous or stale host fixture anchor '+anchor)
    return text.replace(anchor,replacement)

# The file lookup, locks and the images themselves are host stand-ins. Use
# the pinned implementations for all module counters and init/uninit ops.
loader=r"""
#include <mutex>
using image_id=int32;
#define TRACE(x)
#define dprintf(...) fprintf(stderr,__VA_ARGS__)
#define FATAL(x) dprintf x
#define ASSERT(x) assert(x)
#define panic(...) abort()
constexpr int B_NO_ERROR=B_OK, B_FILE_EXISTS=-50;
using RecursiveLocker=std::lock_guard<std::recursive_mutex>;
static std::recursive_mutex sModulesLock;
static void recursive_lock_lock(std::recursive_mutex* m){ m->lock(); }
static void recursive_lock_unlock(std::recursive_mutex* m){ m->unlock(); }
static int32 atomic_add(int32* n,int32 change){ return __atomic_fetch_add(n,change,__ATOMIC_SEQ_CST); }
static int gBootDevice=1;
"""+src(73,114)+r"""
static module_info* testBoot[]={&gN150BootExercise.info,&gN150VendorProfile.info,&gN150BootTrace.info,nullptr};
static module_image bootImage{},platformImage{};
static module* profileModule;
static module* contractModule;
static module* exerciseModule;
static struct TestTable {
    module* entries[6]{};
    unsigned count=0;
    void Insert(module* m){ assert(count<6); entries[count++]=m; }
    module* Lookup(const char* name){
        for(unsigned i=0;i<count;++i)
            if(!strcmp(entries[i]->name,name)) return entries[i];
        return nullptr;
    }
} simulatedTable;
static auto* sModulesHash=&simulatedTable;
static void unload_module_image(module_image*,bool) { abort(); }
"""+src(470,483)+src(512,557)+r"""
static module* search_module(const char* name,module_image** out) {
    auto* entry=sModulesHash->Lookup(name);
    assert(entry && !entry->ref_count && !entry->module_image);
    *out=(entry==profileModule || entry==exerciseModule || !strcmp(name,RENKU_N150_BOOT_TRACE)) ? &bootImage : &platformImage;
    ++(*out)->ref_count;
    entry->state=MODULE_QUERIED;
    return entry;
}
static void setupModules(bool mounted) {
    gBootDevice=mounted ? 1 : -1;
    bootImage.info=testBoot;
    platformImage.info=modules;
    for(auto* image:{&bootImage,&platformImage}) {
        for(int i=0;image->info[i];++i) {
            module* m=nullptr;
            assert(create_module(image->info[i],i,&m)==B_OK);
            if(!mounted) m->module_image=image;
        }
    }
    profileModule=sModulesHash->Lookup(RENKU_N150_BOOT_PROFILE);
    contractModule=sModulesHash->Lookup(RENKU_N150_PLATFORM_CONTRACT);
    exerciseModule=sModulesHash->Lookup(RENKU_N150_BOOT_EXERCISE);
    assert(profileModule && contractModule && exerciseModule);
    assert(!profileModule->flags && contractModule->flags==B_KEEP_LOADED && exerciseModule->flags==B_KEEP_LOADED);
}
"""+src(664,827)+r"""
#define get_module pinned_get_module
#define put_module pinned_put_module
"""+src(2188,2294)+r"""
#undef get_module
#undef put_module
#undef TRACE
#undef dprintf
#undef FATAL
#undef ASSERT
#undef panic
static unsigned nestedPuts,profileFinals;
static bool inProfileFinal;
static unsigned nestedBefore,nestedAfter;
"""
gethook=r"""
    if(sModulesHash->Lookup(name)) {
        const auto status=pinned_get_module(name,out);
        assert(status==B_OK && *out && (*out)->name && !strcmp(name,(*out)->name));
        return status;
    }
"""
puthook=r"""
    if(auto* m=sModulesHash->Lookup(name)) {
        const bool lastProfile=m==profileModule && m->ref_count==1;
        const bool nested=m==contractModule && inProfileFinal;
        assert(m->ref_count>int((m->flags&B_KEEP_LOADED)!=0));
        if(lastProfile){ assert(!inProfileFinal); ++profileFinals; inProfileFinal=true; }
        if(nested){ ++nestedPuts; nestedBefore=m->ref_count; }
        const int before=m->ref_count;
        const auto status=pinned_put_module(name);
        assert(status==B_OK && m->ref_count==before-1 && m->state!=MODULE_ERROR);
        if(nested) nestedAfter=m->ref_count;
        if(lastProfile){ assert(m->state==MODULE_LOADED); inProfileFinal=false; }
        return status;
    }
"""
tests=r"""
static void checkRefs(ProviderCase kind,bool mounted,bool reader,bool views,int area) {
    setupModules(mounted);
    const int viewRefs=views ? 2 : 0;
    rejectCleanup=area;
    module_info* client=nullptr;
    assert(get_module(RENKU_N150_BOOT_EXERCISE,&client)==B_OK && client==&gN150BootExercise.info);
    if(views) {
        module_info* held3=nullptr;
        module_info* held4=nullptr;
        assert(get_module(RENKU_N150_PLATFORM_REPORT_V3,&held3)==B_OK && held3==modules[1]);
        assert(get_module(RENKU_N150_PLATFORM_REPORT_V4,&held4)==B_OK && held4==modules[2]);
        assert(contractModule->ref_count==3);
    }
    module_info* other=nullptr;
    if(reader) assert(get_module(RENKU_N150_BOOT_PROFILE,&other)==B_OK && other==&gN150VendorProfile.info);
    if(kind==Installed){
        boot=kind;
        module_info* profile=nullptr;
        assert(get_module(RENKU_N150_BOOT_PROFILE,&profile)==B_OK);
        CandidateBootProfile out{};
        assert(reinterpret_cast<n150_candidate_boot_profile*>(profile)->qualified(out)==B_NOT_ALLOWED);
        assert(put_module(RENKU_N150_BOOT_PROFILE)==B_OK);
    } else {
        assert(bootOwner(kind));
    }
    assert(put_module(RENKU_N150_BOOT_EXERCISE)==B_OK);
    const bool quarantine=area>=0 || kind==LostInPair || kind==NoCsb || kind==MidRoot || kind==Uncertain
        || kind==BootCleanup || kind==BootPrior || kind==BootResume;
    if(kind!=Installed) assert((ledger.outcome==N150_QUARANTINED)==quarantine);
    assert(!sModulesHash->Lookup(RENKU_N150_BOOT_TRACE)->ref_count);
    assert(!deniedRefs && exerciseModule->ref_count==1 && exerciseModule->state==MODULE_READY);
    assert(profileModule->ref_count==int(quarantine)+int(reader));
    assert(contractModule->ref_count==1+viewRefs+int((reader || quarantine) && kind!=Installed));
    if(reader) {
        assert(!nestedPuts && !profileFinals);
        assert(put_module(RENKU_N150_BOOT_PROFILE)==B_OK);
    }
    if(views) {
        assert(contractModule->ref_count==3+int(quarantine));
        assert(put_module(RENKU_N150_PLATFORM_REPORT_V4)==B_OK);
        assert(contractModule->ref_count==2+int(quarantine));
        assert(put_module(RENKU_N150_PLATFORM_REPORT_V3)==B_OK);
    }
    assert(contractModule->ref_count==1+int(quarantine) && contractModule->state==MODULE_READY);
    assert(profileModule->ref_count==int(quarantine));
    assert(profileModule->state==(quarantine ? MODULE_READY : MODULE_LOADED));
    assert(nestedPuts==unsigned(!quarantine && kind!=Installed));
    if(nestedPuts) assert(nestedBefore==2u+viewRefs && nestedAfter==1u+viewRefs);
    assert(bootImage.ref_count==1+int(quarantine) && platformImage.ref_count==1);
    assert(!sModulesHash->Lookup(RENKU_N150_PLATFORM_REPORT_V3)->ref_count);
    assert(!sModulesHash->Lookup(RENKU_N150_PLATFORM_REPORT_V4)->ref_count);
    printf("REF case=%d area=%d mounted=%d reader=%d views=%d held=%d profile=%d contract=%d nested=%u %u->%u profileFinals=%u\n",
        int(kind),area,int(mounted),int(reader),int(views),int(quarantine),profileModule->ref_count,contractModule->ref_count,
        nestedPuts,nestedBefore,nestedAfter,profileFinals);
}
int main(){
    setvbuf(stdout,nullptr,_IONBF,0);
    unsigned total=0;
    for(bool views:{false,true}) for(bool mounted:{false,true}) for(bool readerHeld:{false,true}) {
        auto check=[&](ProviderCase kind,int area=-1) {
            const pid_t child=fork(); assert(child>=0);
            if(!child){ checkRefs(kind,mounted,readerHeld,views,area); _exit(0); }
            int status=0;
            assert(waitpid(child,&status,0)==child);
            if(!WIFEXITED(status) || WEXITSTATUS(status)) {
                fprintf(stderr,"FAIL REF case=%d area=%d mounted=%d reader=%d views=%d\n",int(kind),area,int(mounted),int(readerHeld),int(views));
                exit(1);
            }
            ++total;
        };
        check(Installed);
        for(unsigned i=BootRefuse;i<=Mirror;++i) check(ProviderCase(i));
        for(int id:{104,30}) for(auto kind:{Joined,BadCopy,BadFill,InPair,LatePixel}) check(kind,id);
    }
    assert(total==248);
    printf("PASS %u pinned module reference checks (Linux host model)\n",total);
}
"""

with tempfile.TemporaryDirectory() as work:
    repo=Path(work)/'project'
    for tree in ('experiments/run002', 'tests', 'src', 'headers'):
        shutil.copytree(args.project / tree, repo / tree)
    fixture=repo/'tests/run002-vtd-native'
    mock=fixture/'mock.h'
    before=mock.read_text()
    start=before.index('struct module_info {')
    end=before.index('extern bool gKernelShutdown;',start)
    mock.write_text(before[:start]+'using uint32=uint32_t;\n#define std_ops ops\n'+hdr(17,39)
        +'enum {B_ENTRY_NOT_FOUND=-10};\n'+before[end:])
    flow=fixture/'flow.cpp'
    body=flow.read_text()
    for start,hook,pre in [
        ('status_t get_module(const char* name,module_info** out)\n{',gethook,loader),
        ('status_t put_module(const char* name)\n{',puthook,'')]:
        body=once(body,start,pre+start+hook)
    for mark in [
        'assert(!strcmp(c->info.name,RENKU_N150_PLATFORM_CONTRACT) && c->info.ops(B_MODULE_INIT)==B_OK);',
        'assert(gN150VendorProfile.info.ops(B_MODULE_INIT)==B_OK);',
        'assert(gN150BootExercise.info.ops(B_MODULE_INIT)==B_OK);',
        'assert(c->info.ops(B_MODULE_UNINIT)==B_BUSY);',
        'assert(c->info.ops(B_MODULE_UNINIT)==(retain || ringTest::legacy() ? B_BUSY:B_OK));',
        'assert(gN150BootExercise.info.ops(B_MODULE_UNINIT)==(retain ? B_BUSY:B_OK));']:
        body=once(body,mark,'// The pinned loader owns init/uninit here.')
    check='assert(gN150BootExercise.info.ops(B_MODULE_UNINIT)==B_BUSY);'
    if body.count(check)!=3:
        raise SystemExit('Expected three direct uninit probes in this host fixture')
    body=body.replace(check,'// B_KEEP_LOADED')
    flow.write_text(once(body,'int main()\n{','int baseline_main()\n{')+tests)
    subprocess.run(['bash','tests/run002-vtd-native/check.sh'],cwd=repo,check=True)
