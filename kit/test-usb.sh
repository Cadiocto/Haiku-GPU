#!/bin/bash
# Run from RenkuOS, targeting a separate, mounted, writable test installation.
set -eu
cd "$(dirname "$0")"
usage() { echo 'bash test-usb.sh install|rollback /RenkuTest' >&2; exit 2; }
[ "$#" = 2 ] || usage
case "$1" in install|rollback) ;; *) usage;; esac
[ -n "$2" ] || usage
root=$(cd "$2" && pwd -P)
[ -n "$root" ] && [ "$root" != / ] && [ "$root" != /boot ] || usage
[ -d "$root/system/packages" ] && [ -d "$root/system/non-packaged" ] || usage
[ ! "$root/system/non-packaged" -ef /boot/system/non-packaged ] || usage
base="$root/system/non-packaged/add-ons"
bin="$base/kernel/drivers/bin"
dev="$base/kernel/drivers/dev/graphics"
acc="$base/accelerants"
kernel="$bin/intel_extreme"
panel="$acc/intel_extreme_n150.accelerant"
node="$dev/intel_extreme"
for dir in "$root/system" "$root/system/non-packaged" "$base" "$base/kernel" "$base/kernel/drivers" "$bin" "$base/kernel/drivers/dev" "$dev" "$acc"; do
  [ ! -L "$dir" ] || usage
done
sha256sum -c SHA256SUMS
if [ "$1" = install ]; then
  for dest in "$kernel" "$panel" "$node"; do
    if [ -e "$dest" ] || [ -L "$dest" ]; then echo "Already exists: $dest"; exit 1; fi
  done
  mkdir -p "$bin" "$dev" "$acc"
  cp intel_extreme_n150.accelerant "$panel"
  cp intel_extreme "$kernel"
  chmod 755 "$kernel" "$panel"
  cmp intel_extreme "$kernel"
  cmp intel_extreme_n150.accelerant "$panel"
  ln -s ../../bin/intel_extreme "$node"
else
  if [ -L "$node" ]; then [ "$(readlink "$node")" = ../../bin/intel_extreme ] || usage; elif [ -e "$node" ]; then usage; fi
  for file in "$kernel" "$panel"; do
    [ ! -L "$file" ] || usage
    if [ -e "$file" ]; then cmp "$(basename "$file")" "$file"; fi
  done
  rm -f "$node" "$kernel" "$panel"
fi
sync
echo "N150 $1 OK: $root"
