#!/bin/bash
# SPDX-License-Identifier: MIT
# Private build prefix on an x86_64 Haiku builder. No kernel module,
# system install, application launch, device lookup or hardware test.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd -P)
if [[ $# != 1 ]]; then echo "usage: $0 NEW_DIRECTORY" >&2; exit 2; fi
if [[ $(uname -s) != Haiku || $(uname -m) != x86_64 ]]; then
    echo "UNSUPPORTED native Haiku x86_64 builder required" >&2
    exit 77
fi
for tool in git meson ninja python3 pkg-config c++ readelf sha256sum mesa_clc vtn_bindgen2; do
    command -v "$tool"
done
mkdir "$1"
cd "$1"
prefix="$PWD/prefix"
source_at() {
    local project=$1 commit=$2
    git init -q "$project"
    git -C "$project" fetch --no-tags --depth=1 "https://github.com/airos-works/$project.git" "$commit"
    git -C "$project" checkout -q --detach FETCH_HEAD
    test "$(git -C "$project" rev-parse HEAD)" = "$commit"
    printf '%s=%s\n' "$project" "$commit" >>inputs.txt
}
source_at libdrm 9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6
source_at mesa 236dab66a36e8976c4774f49ebf828bec17f6df1
sha256sum "$(command -v mesa_clc)" "$(command -v vtn_bindgen2)" >>inputs.txt
python3 -B "$here/stage-iris.py" "$PWD/mesa"
common=(--prefix "$prefix" --libdir lib --buildtype release --wrap-mode nodownload)
meson setup build-drm libdrm "${common[@]}" -Dauto_features=disabled -Dintel=enabled -Dtests=false
meson compile -C build-drm -j "${JOBS:-2}"
meson install -C build-drm --no-rebuild
test -s "$prefix/develop/lib/pkgconfig/libdrm.pc"
export PKG_CONFIG_PATH="$prefix/develop/lib/pkgconfig${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
test "$(pkg-config --modversion libdrm)" = 2.4.134
test "$(pkg-config --variable=prefix libdrm)" = "$prefix"
while read -r hash path; do
    test "$(git hash-object "$prefix/include/libdrm/$path")" = "$hash"
done < "$here/../../../tests/run002-iris/libdrm.git"
meson setup build-mesa mesa "${common[@]}" -Dplatforms=haiku -Degl=enabled \
    -Dc_args=-DB_USE_POSITIVE_POSIX_ERRORS -Dcpp_args=-DB_USE_POSITIVE_POSIX_ERRORS \
    -Dc_link_args=-lposix_error_mapper -Dcpp_link_args=-lposix_error_mapper \
    -Degl-lib-suffix=_n150 -Dglvnd=disabled -Dglx=disabled -Dopengl=true \
    -Dgles1=disabled -Dgles2=disabled -Dgallium-drivers=iris,softpipe \
    -Dgallium-va=disabled -Dvulkan-drivers= -Dgbm=disabled -Dllvm=disabled -Dmesa-clc=system
meson compile -C build-mesa -j "${JOBS:-2}"
meson install -C build-mesa --no-rebuild
lib="$prefix/lib/libEGL_n150.so.1"
readelf -Wd "$lib" >egl.txt
grep -q 'NEEDED.*\[libdrm.so' egl.txt
grep -aFq 'eglRenkuIrisCurrentDeviceV1' "$lib"
mkdir -p "$prefix/bin"
libdir=$(python3 -c 'import json, sys; print(json.dumps(sys.argv[1], ensure_ascii=False))' "$prefix/lib/")
c++ -std=c++17 -O2 -Wall -Wextra -Werror -isystem "$PWD/mesa/include" \
    "-DN150_IRIS_LIBDIR=$libdir" "$here/iris-client.cpp" -o "$prefix/bin/iris-client"
(cd "$prefix" && sha256sum lib/libEGL_n150.so.1 lib/libdrm.so.2 bin/iris-client >IRIS.sha256)
echo "NATIVE_MESA_BUILD=PASS HARDWARE=NOT_RUN"
