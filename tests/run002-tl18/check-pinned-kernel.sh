#!/bin/bash
# SPDX-License-Identifier: MIT
# Extra Linux x86_64 compile check. No Haiku linkage or runtime claim.
set -euo pipefail
m=$(realpath "${1:?pass staged module}")
os=$(realpath "${2:?pass clean pinned RenkuOS Source}")
b=$(cd "$(dirname "$0")/../../experiments/run002" && pwd -P)
sha=1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test "$(git -C "$os" rev-parse HEAD)" = "$sha"
git -C "$os" diff --quiet HEAD -- headers build/config_headers src/system/kernel/vm/vm_page.cpp
grep -Fxq '#define N150_DESKTOP_LIVE_PORTS 1' "$m/NativeRenderService.cpp"
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
git clone --quiet --shared --no-checkout "$os" overlay
git -C overlay checkout --quiet --detach "$sha"
python3 -B "$b/boot/apply-renku-vm-page-claim.py" overlay
(cd overlay && git apply --include=headers/private/kernel/boot/n150_efi_reservations.h - <"$b/boot/renku-efi-inventory.patch")
h=$tmp/overlay/headers
# Haiku supplies C and kernel declarations. Only use host GCC for builtin
# headers and C++ <new>. Its Linux bits/os_defines.h expects a glibc probe.
compiler=${CXX:-g++}
v=$("$compiler" -dumpversion)
triplet=$("$compiler" -dumpmachine)
test "$triplet" = x86_64-linux-gnu
flags=('-D__GLIBC_PREREQ(x,y)=0' -D__HAIKU__ -U__linux__ -D_KERNEL_MODE -D_KERNEL
    -DHAIKU_TARGET_PLATFORM_HAIKU -nostdinc -std=c++17 -fno-exceptions -fno-rtti
    -Wno-multichar -fno-strict-aliasing -mno-red-zone -fPIC -O2 -Wall -Wextra
    -Wno-unused-parameter -fstack-usage -Wframe-larger-than=4096 -Werror -I"$m")
for d in ../build/config_headers private/system/arch/x86_64 private/system/arch/x86 \
        private/kernel/boot/platform/efi private/kernel/platform/efi private/kernel/platform/pc \
        private/kernel private/kernel/arch/x86/64 private/kernel/arch/x86 private/shared \
        private/support private private/system os/arch/x86_64 os/arch/x86 os/drivers os/kernel \
        os/support os/storage os os/add-ons/graphics os/add-ons/file_systems os/add-ons/input_server \
        os/add-ons/device_manager private/drivers private/kernel/util posix arch/x86_64 arch/x86 .; do
    flags+=(-isystem "$h/$d")
done
flags+=(-isystem "$("$compiler" -print-file-name=include)" -isystem "/usr/include/c++/$v"
    -isystem "/usr/include/$triplet/c++/$v")
mapfile -t units < <(grep -Eo '[a-zA-Z0-9_+-]+\.cpp' "$m/Jamfile" | grep -v '^n150-' | sort -u)
test "${#units[@]}" -ge 43
for name in "${units[@]}"; do
    "$compiler" "${flags[@]}" -c "$m/$name" -o "${name%.cpp}.o"
    printf 'PINNED_HEADER_COMPILE=%s rc=0\n' "$name"
done
for name in NativeRenderService Platform46d4 NativeVcsEngine NativeFrameArena; do
    test -s "$name.o"
done
grep -aFq 'N150_BOARD_BIND gen=' NativeRenderService.o
grep -aFq 'N150_IRIS_RETURN gen=' NativeRenderService.o
grep -aFq 'N150_VCS_SAMPLE gen=' NativeVcsEngine.o
echo "HOST_COMPILER=$triplet-$v UNITS=${#units[@]} OS=$sha TARGET_LINK=NOT_RUN GPU=NOT_RUN"
