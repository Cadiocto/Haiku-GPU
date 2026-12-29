#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the exact haiku.ini generator and target pkg-config checks, CPU only.
# Requires Linux, bash, Meson, ninja, pkg-config, python3.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
root=$(realpath "${1:?RenkuOS repository export}")
home=$(cd "$(dirname "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
d=experiments/run002/rcs
mkdir -p "$d" stub consumer host
cp "$root/$d"/{ci-iris-cross,build-iris-native}.sh "$d/"
for f in "$d"/*.sh; do bash -n "$f"; done
echo "Meson $(meson --version), ninja $(ninja --version), pkg-config $(pkg-config --version)"
prefix=$work/prefix
export prefix
python3 - "$d" "$prefix" <<'PY'
from pathlib import Path
import sys, subprocess
p, prefix=Path(sys.argv[1]),sys.argv[2]
src=(p/'ci-iris-cross.sh').read_text()
gen=src.split("<<'PY' >haiku.ini\n",1)[1].split('\nPY\n',1)[0]
with open('haiku.ini','wb') as out:
    subprocess.run([sys.executable,'-','/not-used/','/sdk','/libs',prefix],input=gen.encode(),stdout=out,check=True)
for path,file in [('ci-iris-cross.sh','cross.sh'),('build-iris-native.sh','native.sh')]:
    block=(p/path).read_text().split('meson install -C build-drm --no-rebuild\n',1)[1].split('while read -r hash path;',1)[0]
    assert 'pkg-config --modversion libdrm' in block and 'pkg-config --variable=prefix libdrm' in block
    Path(file).write_text('set -euo pipefail\n'+block)
PY
cat >stub/meson.build <<'MESON'
project('fixture-drm',version:'2.4.134')
import('pkgconfig').generate(name:'libdrm', description:'target metadata', subdirs:'libdrm', libraries:['-ldrm'])
MESON
cat >consumer/meson.build <<'MESON'
project('fixture-iris')
drm=dependency('libdrm',method:'pkg-config',version:'=2.4.134')
assert(drm.get_variable(pkgconfig:'prefix')==get_option('prefix'),'wrong prefix')
MESON
cat >host/libdrm.pc <<'PC'
prefix=/host/should/not/leak
Name: libdrm
Description: wrong host copy
Version: 2.4.134
Libs: -ldrm
PC
unset PKG_CONFIG_PATH PKG_CONFIG_LIBDIR PKG_CONFIG_SYSROOT_DIR
common=(--prefix "$prefix" --libdir lib --wrap-mode nodownload -Dpkg_config_path= --cross-file "$work/haiku.ini")
meson setup build-stub stub "${common[@]}" >setup.log 2>&1 || { tail -12 setup.log; exit 1; }
meson install -C build-stub --no-rebuild >install.log
pc="$prefix/develop/lib/pkgconfig/libdrm.pc"
test -s "$pc"
test ! -e "$prefix/lib/pkgconfig/libdrm.pc"
grep -q 'develop/lib/pkgconfig' install.log
if PKG_CONFIG_LIBDIR="$prefix/lib/pkgconfig" pkg-config --exists libdrm; then exit 1; fi
echo 'PASS reproduced #125 target libdrm.pc under develop/lib/pkgconfig, prior path rejected'
export PKG_CONFIG_PATH="$work/host"
test "$(pkg-config --variable=prefix libdrm)" = /host/should/not/leak
bash cross.sh >cross.log
bash native.sh >native.log
meson setup build-consumer consumer "${common[@]}" >consumer.log 2>&1 || { tail -12 consumer.log; exit 1; }
grep -q 'Run-time dependency libdrm found: YES 2.4.134' consumer.log
echo 'PASS target selected by both shell checks and cross Meson consumer with equal-version host present'
mv "$pc" "$pc.bak"
if bash cross.sh >missing-cross.log 2>&1 || bash native.sh >missing-native.log 2>&1; then exit 1; fi
sed 's/^Version: .*/Version: 2.4.133/' "$pc.bak" > "$pc"
if bash cross.sh >version-cross.log 2>&1 || bash native.sh >version-native.log 2>&1; then exit 1; fi
echo 'PASS missing or wrong target refused by both checks, metadata only, Haiku compile NOT RUN'
