#!/bin/bash
# SPDX-License-Identifier: MIT
# Host GCC compile only, no target binaries or native execution.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
os=$(realpath -e "${1:?pass unmodified RenkuOS checkout}")
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
git -C "$os" diff --quiet HEAD -- src/apps/mediaplayer src/add-ons/media/plugins/ffmpeg src/kits/media headers build/config_headers
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$(dirname "$0")/../.."
work=$tmp/stage
for tree in src/apps/mediaplayer src/add-ons/media/plugins/ffmpeg src/kits/media; do
    mkdir -p "$work/$(dirname "$tree")"
    cp -R "$os/$tree" "$work/$tree"
done
b=experiments/run002/boot
bash "$b/stage-live-media.sh" "$work" >"$tmp/stage.log"
python3 -B "$b/media/stage-direct-video.py" "$work" >>"$tmp/stage.log"
python3 -B "$b/media/stage-direct-app.py" "$work" >>"$tmp/stage.log"
app=$work/src/apps/mediaplayer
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
flags=('-D__GLIBC_PREREQ(x,y)=0' -D__HAIKU__ -U__linux__ -DHAIKU_TARGET_PLATFORM_HAIKU
    -nostdinc -std=c++17 -Wno-multichar -fno-strict-aliasing -fPIC -O2 -Wall -Wextra -Werror
    -Wno-missing-field-initializers -Wno-empty-body -Wno-unused-parameter -fno-exceptions -include "$tmp/cxx.h")

for part in . interface media_node_framework media_node_framework/audio media_node_framework/video playlist supplier support settings; do
    flags+=(-iquote "$app/$part")
done
flags+=(-isystem "$os/src/apps/tracker" -isystem "$os/headers/os/add-ons/media")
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

# The app-local Media Kit uses a different Notifications.h from the kernel.
for file in "$work"/src/kits/media/{MediaRoster,PluginManager}.cpp; do
    "$cxx" -isystem "$os/headers/private/media" -isystem "$os/headers/private/media/experimental" \
        "${flags[@]}" -c "$file" -o "$tmp/$(basename "$file").o"
done
objects=()

for unit in MainApp Controller VideoView playlist/PlaylistItem playlist/FilePlaylistItem supplier/ProxyAudioSupplier supplier/MediaTrackAudioSupplier supplier/MediaFileTrackSupplier supplier/MediaTrackVideoSupplier media_node_framework/{NodeManager,PlaybackManager,audio/AudioProducer,audio/AudioReader,audio/AudioFormatConverter,audio/AudioAdapter,audio/AudioResampler,audio/AudioVolumeConverter,video/VideoProducer,video/VideoConsumer}; do
    obj="$tmp/${unit##*/}.o"
    "$cxx" "${flags[@]}" -c "$app/$unit.cpp" -o "$obj"
    objects+=("$obj")
done
ld -r "${objects[@]}" -o "$tmp/app.rel"
nm -g "$tmp/app.rel" > "$tmp/playback.exports"
grep -Eq ' T n150_capture_av_v1$' "$tmp/playback.exports"
grep -Fq -- '--export-dynamic-symbol=n150_capture_av_v1' "$app/Jamfile"
echo "HOST_MEDIA_HEADERS=PASS gcc=$arch-$version units=${#objects[@]} TARGET_LINK=NOT_RUN GPU=NOT_RUN"
