#!/bin/bash
# SPDX-License-Identifier: MIT
# Linux/GCC compile of the real RenkuOS Interface Kit API and staged desktop
# units. Host libc supplies system typedefs. No target execution or linkage.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
headers=$(realpath -e "${1:?RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d}/headers")
app=$(realpath -e "${2:?staged src/servers/app}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
h="$tmp/include"
while read -r digest file; do
    test "$(git hash-object "$headers/$file")" = "$digest" || { echo "header drift $file" >&2; exit 1; }
    mkdir -p "$h/$(dirname "$file")"
    cp "$headers/$file" "$h/$file"
done < "$here/renku-headers.git"
cat > "$tmp/types.h" <<'CPP'
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <config/types.h>
typedef __haiku_addr_t addr_t;
CPP
flags=(-Wall -Wextra -Wshadow -Werror -Wno-multichar -fPIC -O2 -std=gnu++17
    -D__HAIKU__ -include "$tmp/types.h" -isystem "$h" -isystem "$h/posix" -I"$app/drawing")
for dir in "$h/os" "$h/os/"{app,kernel,support,interface,storage,add-ons/graphics}; do
    flags+=(-isystem "$dir")
done
for unit in N150DesktopRun drawing/{N150FrameClient,N150TiledRenderer,N150ScreenDamage,N150RenderAdapter}; do
    obj="$tmp/${unit##*/}"
    "${CXX:-g++}" "${flags[@]}" -c "$app/$unit.cpp" -o "$obj.o"
    nm -uC "$obj.o" > "$obj.imports"
done
tool="$tmp/N150DesktopRun.imports"
for symbol in 'BApplication::BApplication(char const*, int*)' 'BScreen::ReadBitmap(BBitmap*, bool, BRect*)' \
        'BAlert::Go()' posix_spawn waitpid pthread_create pthread_join \
        'BScreen::Frame()' 'BScreen::IsValid()' 'BScreen::BScreen(BWindow*)' 'BView::Sync() const' \
        'BView::CopyBits(BRect, BRect)' 'BView::FillRegion(BRegion*, pattern)' '_get_next_team_info'; do
    grep -Fq " U $symbol" "$tool" || { echo "missing BView import $symbol" >&2; exit 1; }
done
if grep -Eq ' U (open|ioctl|__ioctl|_kern_open|_kern_ioctl)$' "$tool"; then exit 1; fi
for symbol in __ioctl system_time read_port_etc write_port_etc; do
    grep -Eq " U ${symbol}$" "$tmp/N150FrameClient.imports"
done
echo "HOST_RENKU_DESKTOP_HEADERS=PASS HEADERS=$(wc -l < "$here/renku-headers.git") CLIENT=1 SERVER_UNITS=4 TARGET_LINK=NOT_RUN"
