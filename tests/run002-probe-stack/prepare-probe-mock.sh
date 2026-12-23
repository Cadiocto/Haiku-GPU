#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run only inside the empty host test work directory.
set -euo pipefail
old=$1
test ! -e mock
cp -R "$old/tests/run002-mmio-mock" mock
python3 - <<'PY'
from pathlib import Path
def adjust(file, needle, replacement):
    p=Path("mock")/file
    s=p.read_text()
    assert s.count(needle) == 1
    p.write_text(s.replace(needle,replacement))
adjust("KernelExport.h","struct module_info { int unused; };", """
using uint8=uint8_t;
using uint32=uint32_t;
using uint64=uint64_t;
using int32=int32_t;
#if !__STDC_HOSTED__
extern "C" void* malloc(size_t) noexcept;
extern "C" void free(void*) noexcept;
#endif
constexpr int B_BAD_VALUE=-6, B_NOT_SUPPORTED=-7, B_NO_MEMORY=-8, B_ENTRY_NOT_FOUND=-9,
 B_NAME_IN_USE=-10, B_BUFFER_OVERFLOW=-11, B_MODULE_INIT=1, B_MODULE_UNINIT=2;
struct module_info { const char* name; uint32 flags; status_t (*ops)(int32,...); };
void dprintf(const char*,...);
""")
Path("mock/module.h").write_text('#pragma once\n#include <KernelExport.h>\n')
adjust("PCI.h","bus,device,function,header_type;","bus,device,function,header_type,revision,class_base; uint16_t vendor_id,device_id;")
adjust("PCI.h","uint32_t base_registers","uint16_t subsystem_vendor_id,subsystem_id; uint32_t base_registers")
adjust("frame_buffer_console.h","int32_t area;","int32_t area; uintptr_t frame_buffer;")
PY
