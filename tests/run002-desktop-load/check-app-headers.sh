#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux GCC smoke check of complete staged translation units. Two clean
# source trees are needed: pinned RenkuOS and freetype/freetype VER-2-13-3.
# No target linking, application execution, boot or hardware tests.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
os=$(realpath -e "${1:?RenkuOS Source}")
ft=$(realpath -e "${2:?FreeType source}")
cd "$(dirname "$0")/../.."
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test "$(git -C "$ft" rev-parse HEAD)" = 42608f77f20749dd6ddc9e0536788eaad70ea4b5
git -C "$os" diff --quiet HEAD -- src/servers/app headers build/config_headers
git -C "$ft" diff --quiet HEAD -- include

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
work=$tmp/stage
r=experiments/run002
while read -r hash file; do
    test "$(git hash-object "$os/$file")" = "$hash"
    mkdir -p "$work/$(dirname "$file")"
    cp "$os/$file" "$work/$file"
done <tests/run002-m2-desktop/pinned.git
cp "$os"/src/servers/app/{ServerConfig.h,Desktop.cpp,DesktopSettings.cpp,DesktopSettingsPrivate.h,WindowBuffer.cpp,WindowBuffer.h,Jamfile} "$work/src/servers/app/"
python3 -B "$r/boot/stage-live-desktop.py" "$work" "$work.sha"
python3 -B "$r/app_server/stage-desktop-session.py" "$work" "$work.sha"
TL18_PROFILE=1 TL18_LATE_ROTATION=1 python3 -B "$r/app_server/stage-desktop-run.py" "$work" "$work.sha"
(cd "$work" && sha256sum --quiet -c "$work.sha")

# Use RenkuOS C and Kit headers with GCC's built-ins and libstdc++.
# The GNU/Linux configuration enables two glibc calls absent in libroot.
cat >"$tmp/cxx.h" <<'CPP'
#include <bits/c++config.h>
#undef _GLIBCXX_HAVE_AT_QUICK_EXIT
#undef _GLIBCXX_HAVE_QUICK_EXIT
CPP
cxx=${CXX:-g++}
version=$("$cxx" -dumpversion)
arch=$("$cxx" -dumpmachine)
test "$arch" = x86_64-linux-gnu
app=$work/src/servers/app
flags=('-D__GLIBC_PREREQ(x,y)=0' -D__HAIKU__ -U__linux__ -DHAIKU_TARGET_PLATFORM_HAIKU
    -nostdinc -std=c++17 -Wno-multichar -fno-strict-aliasing -fPIC -O2 -Wall -Wextra -Werror
    -Wno-unused-parameter -fno-exceptions -fno-rtti -include "$tmp/cxx.h" -I"$ft/include")
# app_server's private "Window.h" must not shadow the Kit's <Window.h>.
for tree in "$app" "$os/src/servers/app"; do
    for part in drawing/interface/local drawing/interface/remote drawing drawing/Painter \
        drawing/Painter/drawing_modes font decorator stackandtile .; do
        flags+=(-iquote "$tree/$part")
    done
done
flags+=(-isystem "$("$cxx" -print-file-name=include)" -isystem "/usr/include/c++/$version"
    -isystem "/usr/include/$arch/c++/$version")
for part in ../build/config_headers private/system/arch/x86_64 private/system/arch/x86 \
        private/kernel/boot/platform/efi private/kernel/platform/efi private/kernel/platform/pc \
        private/kernel private/kernel/arch/x86/64 private/kernel/arch/x86 private/shared \
        private/support private private/system os/arch/x86_64 os/arch/x86 os/drivers os/kernel \
        os/support os/storage os os/add-ons/graphics os/add-ons/file_systems os/add-ons/input_server \
        os/add-ons/device_manager private/drivers posix arch/x86_64 arch/x86 . \
        private/app private/graphics private/graphics/common private/input private/interface \
        private/storage os/app os/interface os/media os/device os/game os/locale os/translation \
        libs/agg private/kernel/util; do
    flags+=(-isystem "$os/headers/$part")
done

objects=()
for unit in WindowBuffer Compositor Desktop DesktopSettings drawing/HWInterface drawing/DrawingEngine \
        drawing/interface/local/AccelerantHWInterface drawing/N150FrameClient drawing/N150ScreenDamage \
        drawing/N150RenderAdapter drawing/N150TiledRenderer; do
    obj="$tmp/${unit##*/}.o"
    "$cxx" "${flags[@]}" -c "$app/$unit.cpp" -o "$obj"
    objects+=("$obj")
done
"$cxx" "${flags[@]}" -c "$app/N150DesktopRun.cpp" -o "$tmp/tool.o"
ld -r "${objects[@]}" -o "$tmp/app.rel"
nm -uC "$tmp/app.rel" > "$tmp/imports"
grep -q ' U __ioctl$' "$tmp/imports"
if grep -E 'n150_render::|TryWindowBatch|_WaitForFrame|__wrap_' "$tmp/imports"; then exit 1; fi
nm -C "$tmp/app.rel" > "$tmp/symbols"
for method in 'WindowBufferHWInterface::_TryWindow(' 'Compositor::TryWindowBatch(' \
        'AccelerantHWInterface::TryWindowBatch(' 'n150_render::FrameClient::submit('; do
    grep -Fq " T $method" "$tmp/symbols"
done
echo "HOST_APP_HEADERS=PASS gcc=$arch-$version server_units=${#objects[@]} tool=1 TARGET_LINK=NOT_RUN GPU=NOT_RUN"
