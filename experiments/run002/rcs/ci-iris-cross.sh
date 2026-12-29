#!/bin/bash
# SPDX-License-Identifier: MIT
# Run after build-native.sh in its isolated components job. Host executables
# stay on Linux. Only Haiku outputs go into the private GL staging directory.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
if [[ $# != 2 && ( $# != 3 || $3 != --ubuntu-deps ) ]]; then
    echo "usage: $0 BUILT_RENKU_CHECKOUT NEW_OUTPUT [--ubuntu-deps]" >&2
    exit 2
fi
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(cd "$here/../../.." && pwd -P)
# Catch missing private ABI inputs before installing packages or fetching Mesa.
headers=(IrisNode.h IrisReceipts.h)
for h in "${headers[@]}"; do
    if [[ ! -s "$here/$h" || -L "$here/$h" ]]; then
        echo "Missing Iris input: $h" >&2
        exit 1
    fi
done
os=$(cd "$1" && pwd -P)
pin=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
image=ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767
test "$(git -C "$os" rev-parse HEAD)" = "$pin"
base=$os/generated.x86_64/objects/haiku/x86_64
sdk=$base/packaging/packages/haiku_devel.hpkg
test -s "$sdk"
mkdir "$2"
out=$(cd "$2" && pwd -P)
scratch=$(mktemp -d)
cd "$scratch"
finish() {
    local rc=$?
    trap - EXIT
    cd "$scratch" || exit 1
    for b in build-clc build-drm build-mesa; do
        if test -f "$b/meson-logs/meson-log.txt"; then
            cp "$b/meson-logs/meson-log.txt" "$out/$b.log" || rc=1
        fi
    done
    if (( rc )); then
        printf 'NATIVE_MESA_BUILD=FAIL\nEXIT_CODE=%d\nIRIS_HW=NOT_RUN\n' "$rc" >"$out/result.txt"
    fi
    rm -rf "$scratch"
    exit "$rc"
}
trap finish EXIT
trap 'printf "NATIVE_MESA_FAILURE_LINE=%s\n" "$LINENO" >&2' ERR
printf 'CANDIDATE=%s\nRENKUOS=%s\nCOMPILER=%s\n' "$(git -C "$repo" rev-parse HEAD)" \
    "$pin" "$image" >"$out/inputs.txt"
sha256sum "$sdk" >>"$out/inputs.txt"
if [[ ${3:-} == --ubuntu-deps ]]; then
    test "$(. /etc/os-release && echo "$ID-$VERSION_ID")" = ubuntu-24.04
    sudo apt-get -o Acquire::Retries=3 update -qq
    sudo apt-get -o Acquire::Retries=3 install -y --no-install-recommends \
        pkg-config python3-venv ninja-build patchelf flex bison libisl23 libmpc3 zlib1g-dev \
        llvm-18-dev clang-18 libclang-18-dev libclang-cpp18-dev libclc-18 libclc-18-dev \
        libllvmspirvlib-18-dev spirv-tools spirv-headers libexpat1-dev libzstd-dev
    python3 -m venv "$scratch/host"
    export PATH="$scratch/host/bin:/usr/lib/llvm-18/bin:$PATH"
    python3 -m pip install --disable-pip-version-check meson==1.8.5 mako==1.3.10 \
        packaging==25.0 pyyaml==6.0.2
fi
for tool in meson ninja python3 pkg-config c++ readelf sha256sum docker; do
    command -v "$tool"
done
meson --version
# Meson scans every suffixed llvm-config and picks the highest version,
# even if the unsuffixed executable comes first on PATH. The LLVM translator
# used by Mesa CLC must match the selected LLVM major *and* minor version.
llvm=$(command -v llvm-config)
printf "[binaries]\nllvm-config = '%s'\n" "$llvm" >host.ini
"$llvm" --version
pkg-config --modversion LLVMSPIRVLib libclc SPIRV-Tools
test "$("$llvm" --version | cut -d. -f1-2)" = "$(pkg-config --modversion LLVMSPIRVLib | cut -d. -f1-2)"
pkg-config --atleast-version=2024.1 SPIRV-Tools
source_at() {
    local project=$1 commit=$2
    git init -q "$project"
    git -C "$project" fetch --no-tags --depth=1 "https://github.com/airos-works/$project.git" "$commit"
    git -C "$project" checkout -q --detach FETCH_HEAD
    test "$(git -C "$project" rev-parse HEAD)" = "$commit"
    printf '%s=%s\n' "$project" "$commit" >>"$out/inputs.txt"
}
source_at libdrm 9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6
source_at mesa 236dab66a36e8976c4774f49ebf828bec17f6df1
while read -r hash file; do test "$(git hash-object "mesa/$file")" = "$hash"; done < "$here/mesa.git"
python3 -B "$here/stage-iris.py" "$PWD/mesa"
git -C mesa diff --check
git -C mesa diff >"$out/haiku-egl.patch"
for h in "${headers[@]}"; do
    cmp "$here/$h" "mesa/src/egl/drivers/haiku/$h"
    cp "$here/$h" "$out/"
done
# Use GCC and binutils from the same Debian-based Jam image. The development
# HPKG stores links to system libraries. Resolve *only* the needed libraries
# from the outputs of the exact components checkout.
# The package utility writes SYS:* attributes and needs its own writable
# container filesystem, as in build-iris-client.sh. Export only plain files,
# directories and symlinks. No HPKG xattrs are needed by the host tools.
mkdir sdk
if [[ ${GITHUB_ACTIONS:-} == true ]]; then
    export_dir="${RUNNER_TEMP:?}/iris-sdk-${GITHUB_RUN_ID:?}-${GITHUB_RUN_ATTEMPT:?}"
else
    export_dir=''
fi
# If the client job stopped before its export, unpack the verified HPKG
# from this same build. Never fall back on a *present* but invalid export.
if [[ -n "$export_dir" && ( -e "$export_dir" || -L "$export_dir" ) ]]; then
    test -d "$export_dir" && test ! -L "$export_dir" || exit 1
    test -d "$export_dir/develop" && test ! -L "$export_dir/develop" || exit 1
    sha256sum "$sdk" | cmp - "$export_dir/source.sha256"
    (cd "$export_dir" && sha256sum --quiet -c headers.sha256)
    cp -RP "$export_dir/develop" sdk/
    printf 'IRIS_SDK_REUSE=PASS\n'
else
    printf 'IRIS_SDK_SOURCE=same-build-hpkg\n'
    docker run --rm --network=none -e HOME=/tmp -v "$sdk:/input.hpkg:ro" \
        -v "$scratch/sdk:/result" "$image" bash -euc '
            mkdir /tmp/current-sdk
            package extract -C /tmp/current-sdk /input.hpkg
            cp -RP /tmp/current-sdk/develop /result/develop
            chown -hR "$1:$2" /result/develop' -- "$(id -u)" "$(id -g)"
fi
docker run --rm --network=none -e HOME=/tmp -v "$scratch/sdk:/result" \
    -v "$here/export-runtime.sh:/export-runtime.sh:ro" \
    -v "$os:/src:ro" "$image" bash -euc '
        cp -RP /tools/cross-tools-x86_64 /result/tools
        bash /export-runtime.sh /tools/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++ \
            /result/develop "/src/$3/release/system/libroot" /result/runtime
        chown -hR "$1:$2" /result/tools /result/runtime' -- "$(id -u)" "$(id -g)" "${base#"$os/"}" | tee "$out/runtime-export.log"
dev=$scratch/sdk/develop
test -s "$dev/lib/start_dyn.o"
mkdir libs
cp -RP sdk/runtime/. libs/
test "$PWD/libs/libstdc++.so" -ef "$PWD/libs/libstdc++.so.6"
for path in system/libroot/libroot.so kits/libbe.so system/libnetwork/libnetwork.so \
    libs/posix_error_mapper/libposix_error_mapper.a; do
    test -s "$base/release/$path" || { echo "Missing target library: $path" >&2; exit 1; }
    ln -s "$base/release/$path" libs/
    sha256sum "$base/release/$path" >>"$out/inputs.txt"
done
cross=$scratch/sdk/tools/bin/x86_64-unknown-haiku-
"${cross}gcc" --version
test "$("${cross}gcc" -dumpmachine)" = x86_64-unknown-haiku
# Explicit static lookup in libdrm 2.4.134 uses the compiler search dirs,
# which include -B but omit -L. The HPKG development links may be dangling.
mapper=$("${cross}gcc" -B"$PWD/libs/" -B"$dev/lib/" -print-file-name=libposix_error_mapper.a)
test "$mapper" -ef "$PWD/libs/libposix_error_mapper.a"
prefix=$scratch/prefix
python3 - "$cross" "$dev" "$PWD/libs" "$prefix" <<'PY' >haiku.ini
import sys
tool,dev,libs,prefix=sys.argv[1:]
headers=['','/glibc','/posix','/os','/os/kernel','/os/support','/os/app','/os/device',
         '/os/game','/os/interface','/os/locale','/os/media','/os/midi','/os/midi2',
         '/os/net','/os/opengl','/os/storage','/os/translation','/os/add-ons/graphics',
         '/os/drivers','/os/add-ons','/os/services','/os/mail','/os/kit']
opts=['-B'+libs+'/','-B'+dev+'/lib/','-L'+libs,'-L'+dev+'/lib','-Wl,-rpath-link,'+libs,'-Wno-multichar']
# GCC searches -isystem before libstdc++. Its <cstdlib> and <cmath>
# wrappers use include_next, so the target libc must follow those wrappers.
def options(role):
    if role not in ('c','cpp'):
        return []
    flag = '-idirafter' if role == 'cpp' else '-isystem'
    return opts + [arg for h in headers for arg in (flag,dev+'/headers'+h)]
print('[binaries]')
for role,cmd in [('c','gcc'),('cpp','g++'),('ar','ar'),('strip','strip'),('ranlib','ranlib')]:
    print(role,'=',repr([tool+cmd]+options(role)))
print("pkg-config = 'pkg-config'")
print('[properties]\nneeds_exe_wrapper = true\npkg_config_libdir =',repr(prefix+'/develop/lib/pkgconfig'))
print("""[host_machine]
system = 'haiku'
cpu_family = 'x86_64'
cpu = 'x86_64'
endian = 'little'""")
PY
cp haiku.ini "$out/"
# Exercise the exact executable and implicit arguments handed to Meson.
# Record the include trace even on failure. Do not use the build host libc.
test -s "$dev/headers/posix/stdlib.h"
python3 - "$dev" "$out" "$repo/tests/run002-iris/sync-uapi.c" <<'PROBE'
from pathlib import Path
import ast, subprocess, sys
dev, out, abi = map(Path, sys.argv[1:])
cpp, = [ast.literal_eval(line.split('=', 1)[1]) for line in
        Path('haiku.ini').read_text().splitlines() if line.startswith('cpp =')]
source = """#include <algorithm>
#include <cstdlib>
#include <cmath>
#ifndef __HAIKU__
#error wrong target
#endif
int f(int x) { return std::max(std::abs(x), 2); }
"""
trace = out / 'headers-cpp.log'
with trace.open('w') as stream:
    run = subprocess.run(cpp + ['-std=c++17','-D_GNU_SOURCE','-DB_USE_POSITIVE_POSIX_ERRORS',
        '-O3','-fPIC','-v','-H','-x','c++','-fsyntax-only','-'],
        text=True, input=source, stderr=stream)
log = trace.read_text()
includes = [line.split(' ',1)[1] for line in log.splitlines() if line.startswith('.') and ' ' in line]
if (run.returncode or str(dev / 'headers/posix/stdlib.h') not in includes
        or any(p.startswith(('/usr/include/', '/usr/local/include/')) for p in includes)):
    print(log, file=sys.stderr)
    sys.exit('Haiku libstdc++/libc header probe failed')
print('HAIKU_CXX_HEADERS=PASS', dev / 'headers/posix/stdlib.h')
cc, = [ast.literal_eval(line.split('=', 1)[1]) for line in
       Path('haiku.ini').read_text().splitlines() if line.startswith('c =')]
for compiler, lang in [(cc, 'c'), (cpp, 'c++')]:
    for order in ['0', '1']:
        subprocess.run(compiler + ['-D_GNU_SOURCE','-DB_USE_POSITIVE_POSIX_ERRORS',
            '-DREVERSE=' + order, '-Imesa/include', '-fsyntax-only', '-x', lang, str(abi)], check=True)
print('HAIKU_SYNC_UAPI=PASS C=2 CXX=2 FD_EXPORT=disabled')
PROBE
# Repeat after relocation using the Meson search order, before compiling
# any generators. Keep the target C++ runtime outside the ISO payload.
"${cross}g++" -B"$PWD/libs/" -B"$dev/lib/" -L"$PWD/libs" -L"$dev/lib" \
    -Wl,-rpath-link,"$PWD/libs" -Wl,--no-undefined,-t -std=c++17 -shared -fPIC \
    -x c++ - -o relocated.so <<'CPP' >"$out/runtime-link.log"
extern "C" char* allocate_bytes(unsigned n) { return new char[n]; }
CPP
readelf -WdV relocated.so >>"$out/runtime-link.log"
grep -Fq 'Shared library: [libstdc++.so.6]' "$out/runtime-link.log"
if grep -Eq 'GLIBC_|libc\.so|ld-linux' "$out/runtime-link.log"; then exit 1; fi
printf 'HAIKU_CXX_RUNTIME=PASS SONAME=libstdc++.so.6\n'
common=(--prefix "$prefix" --libdir lib --buildtype release --wrap-mode nodownload --cross-file "$scratch/haiku.ini" -Dpkg_config_path=)
jobs=${JOBS:-4}
# Fail fast on a broken target sysroot before building host CLC.
meson setup build-drm libdrm "${common[@]}" -Dauto_features=disabled -Dintel=enabled -Dtests=false
meson compile -C build-drm -j "$jobs"
meson install -C build-drm --no-rebuild
(
    # Haiku defaults to develop/lib/pkgconfig even with --libdir lib.
    export PKG_CONFIG_PATH= PKG_CONFIG_LIBDIR="$prefix/develop/lib/pkgconfig"
    test -s "$PKG_CONFIG_LIBDIR/libdrm.pc"
    test "$(pkg-config --modversion libdrm)" = 2.4.134
    test "$(pkg-config --variable=prefix libdrm)" = "$prefix"
    pkg-config --cflags --libs libdrm
)
while read -r hash path; do
    test "$(git hash-object "$prefix/include/libdrm/$path")" = "$hash"
done < "$repo/tests/run002-iris/libdrm.git"
# Build host generators from exactly the same tree. No host LLVM, Mesa,
# libdrm or C runtime is linked into a target object.
meson setup build-clc mesa --native-file "$scratch/host.ini" --buildtype release -Doptimization=1 --wrap-mode nodownload \
    -Dplatforms= -Dgallium-drivers= -Dvulkan-drivers= -Dopengl=false \
    -Dgles1=disabled -Dgles2=disabled -Dglx=disabled -Degl=disabled -Dgbm=disabled \
    -Dllvm=enabled -Dshared-llvm=enabled -Dmesa-clc=enabled -Dinstall-mesa-clc=true
meson compile -C build-clc -j "$jobs" mesa_clc vtn_bindgen2
test -x build-clc/src/compiler/clc/mesa_clc
test -x build-clc/src/compiler/spirv/vtn_bindgen2
export PATH="$PWD/build-clc/src/compiler/clc:$PWD/build-clc/src/compiler/spirv:$PATH"
sha256sum "$(command -v mesa_clc)" "$(command -v vtn_bindgen2)" >>"$out/inputs.txt"
# Iris returns -errno after a failed i915 submission and tests ret < 0.
# Use the same error ABI as libdrm in Mesa too. libdrm's mapper is hidden.
meson setup build-mesa mesa "${common[@]}" -Dplatforms=haiku -Degl=enabled \
    -Dc_args=-DB_USE_POSITIVE_POSIX_ERRORS -Dcpp_args=-DB_USE_POSITIVE_POSIX_ERRORS \
    -Dc_link_args=-lposix_error_mapper -Dcpp_link_args=-lposix_error_mapper \
    -Degl-lib-suffix=_n150 -Dglvnd=disabled -Dglx=disabled -Dopengl=true \
    -Dgles1=disabled -Dgles2=disabled -Dgallium-drivers=iris,softpipe \
    -Dgallium-va=disabled -Dvulkan-drivers= -Dgbm=disabled -Dllvm=disabled -Dmesa-clc=system -Dspirv-tools=disabled \
    -Dexpat=disabled -Dxmlconfig=disabled -Dzlib=disabled -Dzstd=disabled -Dshader-cache=disabled
# Collect independent target diagnostics on the same runner before failing.
meson compile -C build-mesa -j "$jobs" --ninja-args=-k0 EGL_n150
mkdir "$out/lib"
cp -L build-mesa/src/egl/libEGL_n150.so.1.0.0 "$out/lib/libEGL_n150.so.1"
cp -L "$prefix/lib/libdrm.so.2" "$out/lib/"
git -C mesa archive --format=tar.gz --prefix=mesa/ HEAD licenses docs/license.rst >"$out/mesa-licenses.tar.gz"
git -C libdrm archive --format=tar.gz --prefix=libdrm/ HEAD >"$out/libdrm-source.tar.gz"
cd "$out"
# Do not install Meson's temporary build-tree library paths in a Live image.
for lib in lib/libEGL_n150.so.1 lib/libdrm.so.2; do
    readelf -Wd "$lib" >"$lib.dynamic"
    if grep -Eq '\((RPATH|RUNPATH)\)' "$lib.dynamic"; then
        patchelf --remove-rpath "$lib"
    fi
    rm "$lib.dynamic"
done
readelf -W -h -d --dyn-syms lib/libEGL_n150.so.1 lib/libdrm.so.2 >elf.txt
nm -C lib/libEGL_n150.so.1 >symbols.txt
for sym in _errnop iris_haiku_screen_create iris_screen_create renku_iris_current_device_v1 renku_iris_rcs_receipt_v1; do
    grep -Eq " [tT] $sym$" symbols.txt
done
grep -aFq 'eglRenkuIrisCurrentDeviceV1' lib/libEGL_n150.so.1
grep -aFq 'eglRenkuIrisRcsReceiptV1' lib/libEGL_n150.so.1
# Haiku uses libstdc++.so.6 too. Check the target runtime on each library
# separately, including version references and program interpreter.
for lib in lib/libEGL_n150.so.1 lib/libdrm.so.2; do
    readelf -W -h -l -V -d "$lib" >"$lib.abi"
    grep -Fq 'Advanced Micro Devices X86-64' "$lib.abi"
    grep -Fq '[libroot.so]' "$lib.abi"
    if grep -E '\((RUNPATH|RPATH|TEXTREL)\)|NEEDED.*\[lib(c\.so|LLVM|pthread\.so|dl\.so|m\.so)|/ld-linux|GLIBC_' "$lib.abi"; then exit 1; fi
    mv "$lib.abi" .
done
python3 -B "$repo/tests/run002-iris/check-native.py" libraries lib
printf 'NATIVE_MESA_BUILD=PASS\nTARGET=Haiku-x86_64\nIRIS_LOAD=NOT_RUN\nIRIS_HW=NOT_RUN\n' | tee result.txt
sha256sum lib/* lib*.abi mesa-licenses.tar.gz libdrm-source.tar.gz elf.txt symbols.txt haiku.ini headers-cpp.log runtime-export.log runtime-link.log inputs.txt haiku-egl.patch IrisNode.h IrisReceipts.h result.txt >MESA.sha256
sha256sum --quiet -c MESA.sha256
