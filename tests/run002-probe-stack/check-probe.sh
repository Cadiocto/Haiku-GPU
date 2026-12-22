#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Linux x86_64, GCC. Compiles original and fixed units against host stubs.
# Exercises the real module probe callback; no device nodes, firmware or DMA.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
old=$(realpath "$1")
new=$(realpath "$2")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
g++ --version | head -1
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
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -fno-omit-frame-pointer -fno-strict-aliasing
       -fstack-usage -ffunction-sections -fdata-sections -mno-red-zone -fno-exceptions -fno-rtti)
for rev in old new; do
    root=$old
    if [[ $rev == new ]]; then root=$new; fi
    run=$root/experiments/run002
    inc=(-Imock -I"$run" -I"$run"/{kernel,owner,acpi,pci,render} -I"$root/headers/private/graphics/intel_extreme")
    kernel=(-ffreestanding -fno-delete-null-pointer-checks -finline -fno-semantic-interposition
            -fno-tree-vectorize -fno-use-cxa-atexit)
    for mod in Run002Module.bcs0 Run002Module; do
        o="$rev-$mod"
        g++ "${flags[@]}" "${inc[@]}" "${kernel[@]}" -c "$run/kernel/$mod.cpp" -o "$o.o"
        grep -F 'probe(n150_probe_snapshot*' "$o.su" | sed 's@.*/Run002Module@Run002Module@' | sed "s/^/$rev /"
        if [[ $rev == old ]]; then
            sed -n '/^#if defined(__GNUC__) && !defined(__clang__)/,/^#endif/p' "$new/experiments/run002/kernel/$mod.cpp" >limit.h
            grep -q 'frame-larger-than=4096' limit.h
            sed '/^using namespace n150_copy;$/r limit.h' "$run/kernel/$mod.cpp" >"guarded-$mod.cpp"
            if g++ "${flags[@]}" "${inc[@]}" "${kernel[@]}" -c "guarded-$mod.cpp" -o rejected.o 2>"$o.reject"; then
                echo "FAIL: old oversize frame accepted"; exit 1
            fi
            grep -F 'frame size' "$o.reject" | grep -F 'larger than 4096' | sed 's@.*/Run002Module@Run002Module@'
        else
            awk -F '\t' '/probe\(n150_probe_snapshot\*/ {seen++; if ($2 > 4096 || ($3 != "static" && $3 != "dynamic,bounded")) exit 1} END{if (seen!=1) exit 1}' "$o.su"
            if nm -C -u "$o.o" | grep -F 'CopyJob::'; then exit 1; fi
        fi
        objects=("$o.o")
        if [[ $rev == old ]]; then objects+=("$run/CopyJob.cpp"); fi
        g++ "${flags[@]}" "${inc[@]}" "$here/mock-io.cpp" "${objects[@]}" -Wl,--gc-sections -o "$o.bin"
        "./$o.bin" >"$o.out"
        head -1 "$o.out"
        if [[ $rev == new ]]; then
            cmp "old-$mod.out" "$o.out"
            echo "PASS: $mod 3 invalid arguments, 6 platform scenarios x 2 display states, v5 report bytes plus CAP/ECAP"
        fi
    done
done
printf 'RUN19_PROBE_STACK_REGRESSION=PASS\n'
