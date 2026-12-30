#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
trap 'printf "IRIS_CPU_BUILD_FAILURE_LINE=%s\n" "$LINENO" >&2' ERR
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd -P)
mkdir "$1"
out=$(realpath -e "$2")
cd "$1"
test ! -e /dev/dri && test ! -L /dev/dri || exit 77
sudo apt-get -o Acquire::Retries=3 update -qq
sudo apt-get -o Acquire::Retries=3 install -y --no-install-recommends \
    pkg-config python3-venv python3-dev libelf-dev file libunwind-dev ninja-build flex bison zlib1g-dev libexpat1-dev libzstd-dev \
    libvulkan-dev libpciaccess-dev libx11-xcb-dev libxcb-dri3-dev libxcb-present-dev libxcb-sync-dev libxshmfence-dev llvm-18-dev clang-18 libclang-18-dev libclang-cpp18-dev \
    libclc-18 libclc-18-dev libllvmspirvlib-18-dev spirv-tools spirv-headers \
    libegl-dev libgles-dev libegl-mesa0 libgl1-mesa-dri
python3 -m venv host
export PATH="$PWD/host/bin:/usr/lib/llvm-18/bin:$PATH"
python3 -m pip install --disable-pip-version-check meson==1.8.5 mako==1.3.10 packaging==25.0 pyyaml==6.0.2
printf "[binaries]\nllvm-config = '%s'\n" "$(command -v llvm-config)" >host.ini
for pair in libdrm:9f0c5d5f31e45fe6e41f219dee4e6b399b8877f6 mesa:236dab66a36e8976c4774f49ebf828bec17f6df1; do
    project=${pair%:*}
    commit=${pair#*:}
    git init -q "$project"
    git -C "$project" fetch --no-tags --depth=1 "https://github.com/airos-works/$project.git" "$commit"
    git -C "$project" checkout -q --detach FETCH_HEAD
    test "$(git -C "$project" rev-parse HEAD)" = "$commit"
    printf '%s=%s\n' "$project" "$commit" >>"$out/inputs.txt"
done
python3 -B "$here/../../../../tests/run002-iris/check-image-storage.py" mesa/src/gallium/drivers/iris/iris_resource.c
python3 -B "$here/prepare.py" mesa
python3 -B "$here/test-lifetime.py" mesa
git -C mesa diff --check
prefix="$PWD/host-mesa"
export PKG_CONFIG_PATH="$prefix/lib/pkgconfig"
common=(--prefix "$prefix" --libdir lib --wrap-mode nodownload --buildtype release -Doptimization=1 --native-file "$PWD/host.ini")
meson setup build-drm libdrm "${common[@]}" -Dauto_features=disabled -Dintel=enabled -Dtests=false
meson compile -C build-drm -j 4
meson install -C build-drm --no-rebuild
test "$(pkg-config --variable=prefix libdrm)" = "$prefix"
pkg-config --modversion libdrm
meson setup build mesa "${common[@]}" -Dplatforms= -Degl=enabled -Degl-native-platform=surfaceless \
    -Dglvnd=disabled -Dglx=disabled -Dopengl=true -Dgles1=disabled -Dgles2=enabled \
    -Dgallium-drivers=iris,softpipe -Dgallium-va=disabled -Dvulkan-drivers= \
    -Dgbm=enabled -Dllvm=enabled -Dshared-llvm=enabled -Dtools=intel,drm-shim \
    -Ddraw-use-llvm=false -Dshader-cache=disabled -Dxmlconfig=disabled
meson compile -C build --ninja-args=-k0 -j 4
python3 -B "$here/image-abi.py" mesa build | tee "$out/image-interface.txt"
meson install -C build --no-rebuild
test -f build/src/intel/tools/libintel_noop_drm_shim.so
# No X11 or GLX frontend. Mesa links EGL to Gallium directly.
test -f "$prefix/lib/libgallium-25.3.6.so"
readelf -Wd "$prefix/lib/libEGL.so.1" | grep -F 'libgallium-25.3.6.so'
gcc -Wall -Werror -O2 -Imesa/include "$here/probe.c" -lEGL -lGLESv2 -o probe
sha256sum probe "$prefix"/lib/{libdrm.so.2,libEGL.so.1,libGLESv2.so.2,libgallium-25.3.6.so} \
    build/src/intel/tools/libintel_noop_drm_shim.so >>"$out/inputs.txt"
