# SPDX-License-Identifier: MIT
"""Compile verbatim staged device hooks, excluding unrelated legacy ioctls."""
from pathlib import Path
import subprocess
import sys

script = Path(sys.argv[1]).read_text()
marker = """python3 - "$dst" <<'PY'\n"""
assert script.count(marker) == 1
body, tail = script.split(marker)[1].split("\nPY\n")
assert not tail.strip()
subprocess.run([sys.executable, "-B", "-", "candidate"], input=body, text=True, check=True)
device = Path("candidate/device.cpp").read_text()
hooks = device[device.index('static status_t\ndevice_open('):]
hooks = hooks[:hooks.index('\n\tswitch (op) {')]
assert 'openOwnedPanel(info)' in hooks and ('n150_clone(' in hooks or 'cloneOwnedPanel(' in hooks)
Path("candidate/hooks.inc").write_text(hooks + '\n\treturn B_DEV_INVALID_IOCTL;\n}\n')
p = Path("mock/KernelExport.h")
s = p.read_text().replace("B_ANY_KERNEL_ADDRESS=1,B_UNCACHED_MEMORY=2",
                          "B_ANY_KERNEL_ADDRESS=4,B_UNCACHED_MEMORY=1<<28")
s = s.replace("B_KERNEL_READ_AREA=4,B_KERNEL_WRITE_AREA=8",
              "B_KERNEL_READ_AREA=16,B_KERNEL_WRITE_AREA=32")
s = s.replace("void* address; size_t size;", """void* address; size_t size;
    int32_t area,team; uint32_t protection,lock;""")
# Use the same error codes as the VT-d host when linked at the module ABI.
for a,b in [('B_NOT_ALLOWED=-2','B_NOT_ALLOWED=-6'),('B_BAD_DATA=-3','B_BAD_DATA=-4'),
            ('B_BAD_VALUE=-6','B_BAD_VALUE=-3'),('B_NOT_SUPPORTED=-7','B_NOT_SUPPORTED=-2'),
            ('B_NO_MEMORY=-8','B_NO_MEMORY=-5'),('B_TIMED_OUT=-4','B_TIMED_OUT=-11')]:
    assert a in s
    s=s.replace(a,b)
p.write_text(s + """
using addr_t=uintptr_t; constexpr int B_BAD_ADDRESS=-14;
enum { B_ANY_ADDRESS=0,B_CURRENT_TEAM=0,B_SYSTEM_TEAM=1,B_FULL_LOCK=2,
    B_READ_AREA=1,B_WRITE_AREA=2,B_EXECUTE_AREA=4,B_STACK_AREA=8,
    B_WRITE_COMBINING_MEMORY=2<<28,B_KEEP_LOADED=1,B_UNSUPPORTED=-12,
    B_NO_INIT=-13,B_DEV_INVALID_IOCTL=-15 };
""")
Path("mock/vm/vm.h").write_text("""#pragma once
enum { B_KERNEL_AREA=1<<14,B_SHARED_AREA=1<<13,B_USER_PROTECTION=15,B_CLONEABLE_AREA=256,
    B_KERNEL_PROTECTION=240 };
""")
Path("mock/lock.h").write_text("""#pragma once
#include <mutex>
using mutex=std::mutex;
inline void mutex_init(mutex*,const char*) {}
inline void mutex_destroy(mutex*) {}
inline void mutex_lock(mutex* m) { m->lock(); }
inline void mutex_unlock(mutex* m) { m->unlock(); }
""")
with Path("mock/PCI.h").open("a") as f: f.write("\nenum { PCI_display=3 };\n")
