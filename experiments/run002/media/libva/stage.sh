#!/bin/bash
# SPDX-License-Identifier: MIT
# Stage the actual upstream portable VA core, not the Linux DRM frontend.
# Only in the disposable native RenkuOS build, no system installation.
set -euo pipefail
self=$(cd "$(dirname "$0")" && pwd)
os=$(cd "${1:?pass pinned disposable RenkuOS source}" && pwd)
up=$(cd "${2:?pass a checkout of Intel libva 2.22.0}" && pwd)
test "$(git -C "$os" rev-parse HEAD)" = 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
test "$(git -C "$up" rev-parse HEAD)" = 217da1c28336d6a7e9c0c4cb8f1c303968a675f1
test -z "$(git -C "$up" status --porcelain --untracked-files=all)"
dst="$os/src/libs/n150_va"
test ! -e "$dst"
mkdir -p "$dst/va"
cp "$self"/{Jamfile,config.h,n150-va-core-smoke.cpp,va_renku.c,va_renku.h} "$dst/"
cp "$self/../../render/RenderMediaAbi.h" "$dst/"
cp "$dst"/{va_renku.h,RenderMediaAbi.h} "$dst/va/"
cp "$up/va/"*.h "$up"/va/{va_version.h.in,libva.syms} "$dst/va/"
cp "$up"/va/{va.c,va_compat.c,va_str.c,va_trace.c} "$dst/"
python3 - "$dst/va_trace.c" <<'PYCODE'
from pathlib import Path
import sys
p=Path(sys.argv[1])
s=p.read_text()
a='#if defined(__linux__)\n#include <sys/syscall.h>'
b='#elif defined(__linux__)\n    return syscall(__NR_gettid);'
assert s.count(a)==s.count(b)==1
p.write_text(s.replace(a,'#if defined(__HAIKU__)\n#include <OS.h>\n#elif defined(__linux__)\n#include <sys/syscall.h>')
              .replace(b,'#elif defined(__HAIKU__)\n    return (pid_t)find_thread(NULL);\n'+b))
PYCODE
python3 "$self/native-loader.py" "$dst/va.c"
cp "$up/COPYING" "$dst/"
sed 's/@VA_API_MAJOR_VERSION@/1/g;s/@VA_API_MINOR_VERSION@/22/g;s/@VA_API_MICRO_VERSION@/0/g;s/@VA_API_VERSION@/1.22.0/g' \
	"$dst/va/va_version.h.in" >"$dst/va/va_version.h"
printf '\nSubInclude HAIKU_TOP src libs n150_va ;\n' >>"$os/src/libs/Jamfile"
