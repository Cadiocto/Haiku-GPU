set -euo pipefail
export TMPDIR="$PWD/tmp"
here=experiments/run002/rcs
lab=tests/run002-buffer-lab
build() {
  "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined \
    -fno-sanitize-recover=all -isystem tmp/api -I"$here" -I"$lab" -I"$lab/../run002-mock" \
    -I"$here/../render" -Dgeteuid=lab_test_euid "$here"/RcsStage.cpp \
    "$here"/../render/BufferLabDriver.cpp "$@"
}
for f in tmp/api/{EGL,GL,KHR}/*.h; do echo "$(git hash-object "$f") ${f#tmp/}"; done
build "$lab"/rcs-upload.cpp -o tmp/upload
./tmp/upload
build "$here"/egl-reference.cpp -l:libEGL.so.1 -l:libGL.so.1 -o tmp/reference
LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe MESA_SHADER_CACHE_DISABLE=true ./tmp/reference
