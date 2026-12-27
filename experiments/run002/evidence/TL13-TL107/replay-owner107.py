#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reproduce the observed low 16 bits in TL13's Linux-only fixtures.
No driver edits, PCI access, GPU, target boot or mode switch.
Run at the root of commit f777182339ceba76d58944814a0417a4d15b6550.
"""
import pathlib
import subprocess
import tempfile
root = pathlib.Path.cwd()
base = root/'experiments/run002'
capture = r"""
    {
        static unsigned calls;
        const auto refuse=[](uint64_t) { ++calls; return false; };
        const uint32_t samples[]={0x7007,0x0007,0x0707};
        for (auto raw:samples) {
            reset(); calls=0;
            NativeScanoutInfo sc{}; initScan(sc);
            n150_platform_status st{};
            reg(0x22234)=1; reg(0x2229c)=0; reg(0x223a0)=raw;
            reg(0x22080)=0x24000; reg(0x22098)=0;
            NativeEnginePark park;
            LegacyEntry initial{kEpoch,0,1,0,{}};
            assert(park.request(kEpoch,initial,refuse));
            assert(park.begin(sc,kEpoch,owner,st));
            assert(!park.saveOriginal(kEpoch));
            const auto& orig=park.baseline();
            assert((orig.coldSnapshot&0x7ffff)==(0x30000|raw));
            const bool mismatch=raw!=0x0707;
            assert(calls==unsigned(!mismatch));
            if (mismatch) assert(orig.fault==10*BcsOriginal::Capture+BcsOriginal::Csb);
            else assert(orig.switchFailure==BcsOriginal::Revoked);
            assert(!reg(0x2229c) && !reg(0x22098) && reg(0x223a0)==raw);
            assert(park.finish() && !park.attempted() && !sLiveMappings);
            printf("MOCK capture=%04x csb_refusal=%u admission_callback=%u no_switch=1\n",raw,unsigned(mismatch),calls);
        }
        return 0;
    }
"""
binding = r"""
    {
        const uint32_t samples[]={0x7007,0x0007,0x0707};
        for (auto raw:samples) {
            Fake mock; mock.ptr=raw;
            BcsPollingBinding bind({&mock,idle,read,write});
            const bool ok=bind.bind(0x9000);
            assert(ok==(raw==0x0707));
            if (ok) assert(bind.restore() && mock.ptr==raw && mock.hwsp==0xc000);
            else assert(!mock.writes && !bind.retained());
            printf("MOCK separate_bind=%04x accepted=%u writes=%u\n",raw,unsigned(ok),mock.writes);
        }
        return 0;
    }
"""
with tempfile.TemporaryDirectory() as temp:
    for name,source,body in [('native_engine_park','kernel/NativeEnginePark.cpp',capture),
                             ('bcs_binding','BcsPollingBinding.cpp',binding)]:
        path=root/'tests'/('run002_'+name+'.cpp')
        original=path.read_text()
        anchor='int main()\n{'
        if original.count(anchor)!=1:
            raise RuntimeError('Use the exact source commit')
        tmp=pathlib.Path(temp)
        cpp=tmp/(name+'.cpp')
        cpp.write_text(original.replace(anchor,anchor+'\n'+body))
        exe=tmp/name
        subprocess.run(['g++','-std=c++17','-O1','-Wall','-Wextra','-Werror',
            '-fsanitize=undefined','-fno-sanitize-recover=all','-Itests/run002-mmio-mock',
            '-Itests','-I'+str(base),'-I'+str(base/'owner'),'-I'+str(base/'kernel'),
            str(cpp),str(base/source),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
