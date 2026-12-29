#!/bin/bash
# SPDX-License-Identifier: MIT
# Syntax/API and import checks only, using the pinned RenkuOS headers on
# Linux. The Haiku linker and executable check belong to build-direct.sh.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
headers=$(realpath -e "${1:?RenkuOS pin}/headers")
app=$(realpath -e "${2:?staged OS}/src/apps/n150-va-direct")
sdk=$(realpath -e "${3:?FFmpeg headers}")
va=$(realpath -e "${4:?libva headers}")
gl=$(realpath -e "${5:?Mesa include directory}")
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
h="$tmp/include"
while read -r digest file; do
    test "$(git hash-object "$headers/$file")" = "$digest" || { echo "header drift $file" >&2; exit 1; }
    mkdir -p "$h/$(dirname "$file")"
    cp "$headers/$file" "$h/$file"
done < "$here/../run002-bview/renku-headers.git"
test "$(git hash-object "$headers/posix/dlfcn.h")" = ba7406fec5da608d4d14ecca74447d13e0fe8eab
mkdir -p "$h/posix"
cp "$headers/posix/dlfcn.h" "$h/posix/"
cat > "$tmp/types.h" <<'CPP'
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <config/types.h>
typedef __haiku_addr_t addr_t;
CPP
flags=(-Wall -Wextra -Werror -Wno-multichar -fPIC -O2 -std=gnu++17
    -fno-exceptions -fno-rtti -D__HAIKU__ -include "$tmp/types.h"
    -isystem "$h" -isystem "$h/posix" -I"$app/app_server" -I"$app/rcs" -I"$app/media"
    -isystem "$sdk" -isystem "$va" -isystem "$gl")
for dir in "$h/os" "$h/os/"{app,kernel,support,interface,storage,add-ons/graphics}; do
    flags+=(-isystem "$dir")
done
# Validate the actual application-local registry shim against the pinned
# entry_ref, get_ref_for_path and image_id signatures, without a target link.
cat > "$tmp/kit.cpp" <<'CPP'
#include <image.h>
#include <Entry.h>
#include "N150PrivatePlugin.h"
image_id checkLoader(const entry_ref& ref, const char* original)
{
    return n150LoadRegisteredPlugin(ref, original);
}
CPP
"${CXX:-g++}" "${flags[@]}" -I"$here/../../experiments/run002/integration" \
    -c "$tmp/kit.cpp" -o "$tmp/kit.o"
nm -C "$tmp/kit.o" > "$tmp/kit.symbols"
grep -Fq ' T n150_direct_plugin_path_v1' "$tmp/kit.symbols"
grep -Fq ' U load_add_on' "$tmp/kit.symbols"
grep -Fq ' U get_ref_for_path' "$tmp/kit.symbols"
grep -Fq ' T n150_direct_probe_plugin_v1' "$tmp/kit.symbols"
cat > "$tmp/player.cpp" <<'CPP'
#include "N150PlayerCheck.h"
int checkPlayer() { return n150CheckPlayer(); }
CPP
"${CXX:-g++}" "${flags[@]}" -I"$here/../../experiments/run002/integration" \
    -c "$tmp/player.cpp" -o "$tmp/player.o"
nm -uC "$tmp/player.o" > "$tmp/player.imports"
for symbol in dladdr dlsym get_image_symbol unload_add_on; do
    grep -Fq " U $symbol" "$tmp/player.imports"
done
echo 'HOST_DIRECT_PLAYER_HEADERS=PASS PRIVATE_KIT=1 TARGET_LINK=NOT_RUN'
"${CXX:-g++}" "${flags[@]}" -c "$app/integration/NativeDirectWorker.cpp" -o "$tmp/worker.o"
nm -uC "$tmp/worker.o" > "$tmp/imports"
for symbol in 'BView::DrawBitmap(' 'BWindow::BWindow(' 'BBitmap::BBitmap(' 'BApplication::BApplication(' \
    avcodec_receive_frame av_hwdevice_ctx_create vaGetImage vaMapBuffer vaUnmapBuffer vaDestroyImage; do
    grep -Fq " U $symbol" "$tmp/imports" || { echo "missing worker import $symbol" >&2; exit 1; }
done
if grep -Eq ' U (gl[A-Z]|egl[A-Z]|__wrap_|__vaDriverInit)' "$tmp/imports"; then exit 1; fi
# Compile the optional fixed-pool provider with the exact staged
# VideoImport headers. It stays out of the default transfer executable.
cp "$here/../../experiments/run002/app_server/N150VideoImages.h" "$tmp/"
cat > "$tmp/provider.cpp" <<'CPP'
#define N150_VIDEO_API 1
#include "IrisClientApi.h"
#include "N150VideoImages.h"
namespace n150_gl {
bool checkProvider(VideoImages& source, VADisplay d, AVFrame& f, GLuint y, GLuint uv,
    VASurfaceID id, n150_ipc::Tag tag)
{
    ImageLease lease{};
    return source.bind(d, f.hw_frames_ctx, id, y, uv) && source.acquire(d, f, tag, lease)
        && source.release(lease) && source.close();
}
}
CPP
"${CXX:-g++}" "${flags[@]}" -c "$tmp/provider.cpp" -o "$tmp/provider.o"
nm -uC "$tmp/provider.o" > "$tmp/provider.imports"
if grep -Eq ' U (gl[A-Z]|egl[A-Z]|__wrap_|__vaDriverInit)' "$tmp/provider.imports"; then exit 1; fi
echo 'HOST_VIDEO_IMAGE_HEADERS=PASS PRIVATE_TABLE=1 PROVIDER_REGISTERED=0'
if [[ -n ${N150_DIRECT_BASELINE:-} ]]; then
    # Match the generated host object's actual C imports to the Haiku
    # FFmpeg/VA exports. C++ and system ABI checks require a target link.
    media=$(realpath -e "$N150_DIRECT_BASELINE")
    (cd "$media" && sha256sum --quiet -c MEDIA.sha256)
    nm -u "$tmp/worker.o" | awk '$NF ~ /^(av|va[A-Z])/ { print $NF }' | sort -u >"$tmp/required"
    nm -D --defined-only "$media"/{libavcodec.so,libavutil.so,libva.so.2} \
        | awk '{ print $NF }' | cut -d@ -f1 | sort -u >"$tmp/available"
    comm -23 "$tmp/required" "$tmp/available" >"$tmp/missing"
    test -s "$tmp/required"
    if [[ -s $tmp/missing ]]; then cat "$tmp/missing" >&2; exit 1; fi
    echo "DIRECT_WORKER_C_IMPORTS=$(wc -l < "$tmp/required") MISSING=0"
fi
echo 'HOST_WINDOW_WORKER_HEADERS=PASS PRIVATE_VA_TRANSFER=COMPILED TARGET_LINK=NOT_RUN'
