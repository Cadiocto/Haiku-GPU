#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux/GCC compatibility check only. Use the actual Renku ioctl, open and
# dlfcn headers, with host libc types. No target linker or target execution.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
source_file="$here/../../experiments/run002/boot/media/n150-va-link-check.cpp"
headers=$(realpath -e "${1:?RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d}/headers")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/include/sys" "$work/include/config"
for spec in \
    posix/unistd.h:5a2ef1a9053403311fed73efe915b4839ebfa556 \
    posix/fcntl.h:072aa0d793611a85924321f67d1cf7689809def8 \
    posix/sys/ioctl.h:fbf34aabf5a65e98c00280da5bef1cd31dd44e80 \
    posix/dlfcn.h:ba7406fec5da608d4d14ecca74447d13e0fe8eab \
    config/HaikuConfig.h:ffeec8ea71742592677083b760517bce01cd032d; do
    file=${spec%:*}
    test "$(git hash-object "$headers/$file")" = "${spec#*:}"
    cp "$headers/$file" "$work/include/${file#posix/}"
done
for std in c++11 gnu++17; do
    "${CXX:-g++}" -std="$std" -Wall -Wextra -Wshadow -Werror -O2 -fPIC \
        -isystem "$work/include" -c "$source_file" -o "$work/check.o"
    nm -u "$work/check.o" | awk '{print $NF}' > "$work/imports"
    for symbol in open close __ioctl dlopen dlsym dladdr dlclose; do
        grep -Fxq "$symbol" "$work/imports" || { echo "missing import $symbol" >&2; exit 1; }
    done
    if grep -Fxq ioctl "$work/imports"; then echo 'wrong ioctl ABI' >&2; exit 1; fi
    echo "HOST_RENKU_HEADERS=PASS STD=$std IOCTL=__ioctl TARGET_LINK=NOT_RUN"
done
