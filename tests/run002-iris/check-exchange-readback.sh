#!/bin/bash
# SPDX-License-Identifier: MIT
# Paired offscreen test with the actual client. No connection to a render node.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=experiments/run002/rcs
t=tests/run002-iris
w=$(mktemp -d)
trap 'rm -rf "$w"' EXIT
export LIBGL_ALWAYS_SOFTWARE=1 MESA_SHADER_CACHE_DISABLE=true mesa_glthread=false
unset N150_WINDOW_OUTPUT
flags=(-std=c++17 -O2 -Wall -Wextra -Werror -I"$w" -I"$d")
if [[ -n ${KHRONOS_HEADERS:-} ]]; then flags+=(-isystem "$KHRONOS_HEADERS"); fi
if [[ -n ${SANITIZE:-} ]]; then
    flags+=(-fno-omit-frame-pointer -fno-sanitize-recover=all -no-pie -fsanitize="$SANITIZE")
fi
python3 -B - "$d" "$w" <<'PY'
from pathlib import Path
import sys
src, out = map(Path, sys.argv[1:])
h = (src/'RcsGlExchange.h').read_text()
old = '''const auto result=glClientWaitSync(fConsumed,0,0);
		if (glGetError()!=GL_NO_ERROR) return lost();
		if (result==GL_TIMEOUT_EXPIRED) return false;
		if (result!=GL_ALREADY_SIGNALED && result!=GL_CONDITION_SATISFIED) return lost();'''
new = '''glWaitSync(fConsumed,0,GL_TIMEOUT_IGNORED);
		if (glGetError()!=GL_NO_ERROR) return lost();'''
if h.count(old) != 1 or '#ifndef RENKU_RUN002_RCS_GL_EXCHANGE_H' not in h:
    raise ValueError('reclaim method changed')
(out/'PrivateExchange.h').write_text(h.replace(old, new))
client = (src/'iris-client.cpp').read_text()
if not client.endswith('\n}\n') or client.count('int main(int argc,char** argv)') != 1:
    raise ValueError('main changed')
# C++ implicit success applies only to main, not the renamed test function.
(out/'iris-client.cpp').write_text(client[:-2]+'\treturn 0;\n}\n')
PY
for method in client server; do
    defs=()
    if [[ $method == server ]]; then defs=(-DSERVER_RECLAIM); fi
    "${CXX:-g++}" "${flags[@]}" "${defs[@]}" "$t/exchange-readback.cpp" -ldl -o "$w/$method"
done
for driver in llvmpipe softpipe; do
    export GALLIUM_DRIVER=$driver
    for workload in draw texture; do
        mode=--software
        pixels=35840
        if [[ $workload == texture ]]; then mode=--texture-software; pixels=9740288; fi
        for method in client server; do
            echo "PROBE driver=$driver workload=$workload reclaim=$method"
            timeout 300 "$w/$method" "$mode" "$w/$method.rgba" > "$w/answer"
            grep -E '^PASS adapter=|^EXCHANGE ' "$w/answer"
            grep -q "^PASS adapter=$driver cycles=2 contexts=4 .* scanout=NOT_RUN$" "$w/answer"
            grep -q '^EXCHANGE .* GPU=NOT_RUN$' "$w/answer"
            test "$(wc -c <"$w/$method.rgba")" -eq "$((4*pixels))"
        done
        cmp "$w/client.rgba" "$w/server.rgba"
        echo "MATCH driver=$driver workload=$workload pixels=$pixels sha256=$(sha256sum "$w/client.rgba"|cut -d' ' -f1)"
    done
    for method in client server; do
        for fault in timeout map stale unmap reclaim; do
            case $fault in
                timeout) failure='PBO completion' ;;
                map) failure='PBO map' ;;
                stale) failure='pixels and stale frame' ;;
                unmap) failure='PBO unmap' ;;
                reclaim) failure='texture return' ;;
            esac
            rc=0
            timeout 45 "$w/$method" --software "$w/partial" "$fault" >"$w/err" 2>&1 || rc=$?
            test "$rc" = 1
            grep -Fxq "INJECT $fault completed=1" "$w/err"
            grep -Fq "FAIL $failure EGL=" "$w/err"
            if grep -Eq '^PASS|^EXCHANGE|^BAD_EXCHANGE' "$w/err"; then exit 1; fi
        done
        echo "NEGATIVE driver=$driver reclaim=$method refused=5"
    done
done
echo 'PASS two-context software EGL, original CPU readback, client/server reclaim, fault_injections=20 GPU=NOT_RUN'
