#!/bin/bash
# SPDX-License-Identifier: MIT
# Standalone companion to integration/build-native.sh. Never boot or install.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd -P)
repo=$(cd "$here/../../.." && pwd -P)
tests=$repo/tests/run002-iris
mesa=236dab66a36e8976c4774f49ebf828bec17f6df1
drm=9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6
system=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
image=ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767
if (( $# != 2 )); then
    echo "usage: $0 BUILT_RENKU_CHECKOUT NEW_OUTPUT" >&2
    exit 2
fi
os=$(cd "$1" && pwd -P)
test "$(git -C "$os" rev-parse HEAD)" = "$system"
base=generated.x86_64/objects/haiku/x86_64
test -f "$os/$base/packaging/packages/haiku_devel.hpkg"
test -d "$os/$base/release/system/libroot"
mkdir "$2"
out=$(cd "$2" && pwd -P)
scratch=$(mktemp -d)
trap 'rm -rf "$scratch"' EXIT
cd "$scratch"
printf 'CANDIDATE=%s\nMESA=%s\nLIBDRM=%s\nSYSTEM=%s\nCOMPILER=%s\n' \
    "$(git -C "$repo" rev-parse HEAD)" "$mesa" "$drm" "$system" "$image" > "$out/inputs.txt"
get_source() {
    local project=$1 commit=$2 prefix=$3 list=$4 hash path file
    while read -r hash path; do
        file="$project/$prefix$path"
        mkdir -p "$(dirname "$file")"
        curl -fsSL --retry 4 --max-time 60 \
            "https://raw.githubusercontent.com/airos-works/$project/$commit/$prefix$path" -o "$file"
        test "$(git hash-object "$file")" = "$hash"
        printf '%s %s\n' "$hash" "$file" >> "$out/inputs.txt"
    done < "$list"
}
get_source mesa "$mesa" '' "$here/mesa.git"
get_source libdrm "$drm" include/drm/ "$tests/libdrm.git"
KHRONOS_HEADERS="$scratch/mesa/include" bash "$tests/check.sh" \
    "$scratch/libdrm/include/drm" "$scratch/mesa" 2>&1 | tee "$out/host.log"
mkdir client
cp "$here"/{iris-client.cpp,IrisClientApi.h,IrisReceipts.h,RcsGlExchange.h} client/
cp -r mesa/include client/
tar -czf "$out/client-source.tar.gz" client
# Same-job handoff only. The HPKG is unpacked once in the private
# container filesystem, not onto a host mount that lacks SYS:* attributes.
export_dir="$scratch/sdk"
if [[ ${GITHUB_ACTIONS:-} == true ]]; then
    export_dir="${RUNNER_TEMP:?}/iris-sdk-${GITHUB_RUN_ID:?}-${GITHUB_RUN_ATTEMPT:?}"
fi
mkdir "$export_dir"
docker run --rm -i --network=none -e HOME=/tmp -e TERM=dumb \
    -v "$os:/src:ro" -v "$scratch/client:/client:ro" -v "$out:/result" \
    -v "$export_dir:/sdk-export" "$image" bash -euo pipefail -s -- "/src/$base" "$(id -u)" "$(id -g)" <<'BUILD' 2>&1 | tee "$out/container.log"
mkdir /tmp/current-sdk
package extract -C /tmp/current-sdk "$1/packaging/packages/haiku_devel.hpkg"
dev=/tmp/current-sdk/develop
test -f "$dev/lib/start_dyn.o"
root="$1/release/system/libroot"
cxx=/tools/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++
"$cxx" --version
"$cxx" -std=c++17 -fno-exceptions -fno-rtti -O2 -Wall -Wextra -Werror \
    -isystem /client/include -isystem "$dev/headers" -isystem "$dev/headers/glibc" \
    -isystem "$dev/headers/posix" -isystem "$dev/headers/os" \
    -isystem "$dev/headers/os/kernel" -isystem "$dev/headers/os/support" \
    -B"$dev/lib/" -L"$root" -Wl,-rpath-link,"$root" -Wl,--no-undefined \
    /client/iris-client.cpp -o /result/iris-client
cp -RP "$dev" /sdk-export/develop
chown -hR "$2:$3" /sdk-export/develop
BUILD
test -s "$export_dir/develop/lib/start_dyn.o"
sha256sum "$os/$base/packaging/packages/haiku_devel.hpkg" >"$export_dir/source.sha256"
(cd "$export_dir" && find develop -type f -print0 | sort -z | xargs -0 sha256sum >headers.sha256)
printf 'IRIS_SDK_EXPORT=PASS\n'
cd "$out"
readelf -W -h -l -d --dyn-syms iris-client >elf.txt
grep -q 'Advanced Micro Devices X86-64' elf.txt
grep -q 'NEEDED.*\[libroot.so\]' elf.txt
grep -q 'UND .*dlopen' elf.txt
grep -q 'UND .*dlsym' elf.txt
grep -aFq 'libEGL_n150.so.1' iris-client
grep -aFq 'eglRenkuIrisCurrentDeviceV1' iris-client
if grep -E 'NEEDED.*\[lib(EGL|GL|c\.so)|/ld-linux|GLIBC_' elf.txt; then exit 1; fi
printf 'NATIVE_IRIS_CLIENT=PASS\nNATIVE_MESA=NOT_RUN\nIRIS_HW=NOT_RUN\n' | tee result.txt
sha256sum iris-client client-source.tar.gz inputs.txt host.log container.log elf.txt result.txt >IRIS.sha256
