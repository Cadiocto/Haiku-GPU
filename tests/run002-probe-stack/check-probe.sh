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
bash "$here/prepare-probe-mock.sh" "$old"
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
        private_size=16848
        if [[ $rev == new ]]; then private_size=17688; fi
        g++ "${flags[@]}" "${inc[@]}" -DEXPECTED_PRIVATE_COPY_BYTES=$private_size "$here/mock-io.cpp" "${objects[@]}" -Wl,--gc-sections -o "$o.bin"
        "./$o.bin" >"$o.out"
        head -1 "$o.out"
        if [[ $rev == new ]]; then
            cmp "old-$mod.out" "$o.out"
            echo "PASS: $mod 3 invalid arguments, 6 platform scenarios x 2 display states, v5 report bytes plus CAP/ECAP"
        fi
    done
done
printf 'RUN19_PROBE_STACK_REGRESSION=PASS\n'
