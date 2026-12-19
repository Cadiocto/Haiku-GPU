#!/bin/bash
# SPDX-License-Identifier: MIT
set -euo pipefail
if [[ $# != 2 ]]; then
	echo "usage: $0 PINNED_MESA_TARBALL NEW_BUILD_DIRECTORY" >&2
	exit 2
fi
archive=$(realpath "$1")
build=$(realpath -m "$2")
here=$(cd "$(dirname "$0")" && pwd)
[[ ! -e "$build" ]]
echo "91d729aa68bb89e4ec857841300bbe922bcb3e52b1f97566ca83930d3b28343a  $archive" | sha256sum -c
mkdir -p "$build"
tar -xf "$archive" -C "$build"
python3 "$here/integrate.py" "$build/mesa-26.3.0"
meson setup "$build/build" "$build/mesa-26.3.0" \
	-Dgallium-drivers= -Dvulkan-drivers= -Dplatforms= -Dglx=disabled \
	-Degl=disabled -Dgbm=disabled -Dopengl=false -Dgles1=disabled \
	-Dgles2=disabled -Dllvm=disabled -Dintel-elk=false -Dbuild-tests=false \
	-Dexpat=disabled -Dzstd=disabled -Dzlib=enabled -Dshader-cache=disabled
ninja -C "$build/build" -j "${JOBS:-4}" src/intel/compiler/brw/native-rcs-shaders
exe="$build/build/src/intel/compiler/brw/native-rcs-shaders"
env -i PATH="$PATH" LD_LIBRARY_PATH="${LD_LIBRARY_PATH:-}" "$exe" "$build/first"
env -i PATH="$PATH" LD_LIBRARY_PATH="${LD_LIBRARY_PATH:-}" "$exe" "$build/second"
for artifact in vs.bin fs.bin vs.nir fs.nir metadata.json; do
	cmp "$build/first/$artifact" "$build/second/$artifact"
done
python3 - "$build/first" <<'PY'
import json, pathlib, sys
p=pathlib.Path(sys.argv[1])
m=json.loads((p/'metadata.json').read_text())
assert m['pci_device_id']==0x46d4 and m['graphics_verx10']==120
for stage in ('vs', 'fs'):
    assert (p/(stage+'.bin')).stat().st_size==m[stage]['program_size'] > 0
    assert m[stage]['total_scratch']==m[stage]['num_relocs']==0
PY
(cd "$build/first" && sha256sum vs.bin fs.bin vs.nir fs.nir metadata.json > SHA256SUMS)
