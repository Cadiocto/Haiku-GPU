#!/bin/bash
# SPDX-License-Identifier: MIT
# Run in the pinned Jam image while all original toolchain links resolve.
# The same g++ can lose its absolute library links after cp -RP to the host.
set -euo pipefail
export LC_ALL=C
cxx=$1
dev=$2
root=$3
out=$4
reader="${cxx%g++}readelf"
test -x "$reader" || reader=readelf
test "$("$cxx" -dumpmachine)" = x86_64-unknown-haiku
mkdir "$out"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cat >"$tmp/probe.cpp" <<'CPP'
#ifndef __HAIKU__
#error wrong target
#endif
extern "C" char* allocate_bytes(unsigned n) { return new char[n]; }
CPP
# Use the client's search order. --trace also covers sysroot linker scripts.
"$cxx" -B"$dev/lib/" -L"$root" -Wl,-rpath-link,"$root" -std=c++17 -fPIC -shared \
    -Wl,--no-undefined,-t "$tmp/probe.cpp" -o "$tmp/probe.so" | tee "$tmp/links"
"$reader" -Wd "$tmp/probe.so" >"$tmp/deps"
grep -F 'Shared library: [libstdc++.so.6]' "$tmp/deps"
export_dso() {
    local name=$1 soname=$2 path
    while IFS= read -r path; do
        [[ "$path" = /* && -s "$path" ]] || continue
        if ! "$reader" -WhdV "$path" >"$tmp/check" 2>/dev/null; then continue; fi
        grep -Fq "Library soname: [$soname]" "$tmp/check" || continue
        grep -Fq 'Advanced Micro Devices X86-64' "$tmp/check" || continue
        if grep -Eq 'GLIBC_|libc\.so|ld-linux' "$tmp/check"; then continue; fi
        cp -L "$path" "$out/$soname"
        ln -s "$soname" "$out/$name"
        sha256sum "$out/$soname"
        return 0
    done < <(
        cat "$tmp/links"
        "$cxx" -B"$dev/lib/" -print-file-name="$name"
        "$cxx" -B"$dev/lib/" -print-file-name="$soname"
        "$cxx" -print-file-name="$name"
        "$cxx" -print-file-name="$soname"
    )
    printf 'Missing target DSO %s in the original toolchain\n' "$soname" >&2
    return 1
}
export_dso libstdc++.so libstdc++.so.6
if grep -Fq '/libgcc_s.so' "$tmp/links" || grep -Fq '[libgcc_s.so.1]' "$tmp/deps"; then
    export_dso libgcc_s.so libgcc_s.so.1
fi
