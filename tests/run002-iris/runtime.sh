#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise DSO selection, symlink relocation and host rejection with small
# ELF fixtures. Only the GitHub target build tests actual Haiku linking.
set -euo pipefail
cd "$(dirname "$0")/../.."
script=$PWD/experiments/run002/rcs/export-runtime.sh
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
mkdir original sdk target
echo 'void *_Znam(unsigned long n) { return (void *)n; }' | cc -shared -fPIC -nostdlib -Wl,-soname,libstdc++.so.6 -x c - -o original/libstdc++.so.6
echo 'void gcc_fixture(void) {}' | cc -shared -fPIC -nostdlib -Wl,-soname,libgcc_s.so.1 -x c - -o original/libgcc_s.so.1
for dso in libstdc++.so.6 libgcc_s.so.1; do
    ln -s "$PWD/original/$dso" "original/${dso%.*}"
done
cat >fixture-g++ <<'MOCK'
#!/bin/bash
case $1 in
    -dumpmachine) echo x86_64-unknown-haiku ;;
    -print-file-name=*) echo "$PWD/original/${1#*=}" ;;
    *) if [[ "$*" != *'-print-file-name='* ]]; then
           exec g++ -D__HAIKU__ -nostdlib "$@" -Wl,--no-as-needed -L"$PWD/original" -lstdc++ -lgcc_s
       fi ;;
esac
MOCK
chmod +x fixture-g++
bash "$script" "$PWD/fixture-g++" "$PWD/sdk" "$PWD/target" runtime >export.log
mv original retired
for dso in libstdc++.so.6 libgcc_s.so.1; do
    test "runtime/${dso%.*}" -ef "runtime/$dso"
    cmp "runtime/$dso" "retired/$dso"
done
mkdir original
ln -s "$(g++ -print-file-name=libstdc++.so)" original/libstdc++.so
if bash "$script" "$PWD/fixture-g++" "$PWD/sdk" "$PWD/target" wrong >negative.log 2>&1; then exit 1; fi
grep -q 'Missing target DSO libstdc++.so.6' negative.log
test ! -e wrong/libstdc++.so.6
echo 'PASS runtime fixtures, two relative links survive relocation, Linux DSO rejected'
