#!/bin/bash
# SPDX-License-Identifier: MIT
# Exercise the assembly verifier on a linked host DSO, never loading it.
set -euo pipefail
export LC_ALL=C
cd "$(dirname "$0")/../../.."
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
base=experiments/run002
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -fPIC -shared \
    -Itests/run002-mock -I"$base/render" -I"$base/app_server" \
    "$base"/app_server/{N150TiledRenderer,N150ScreenDamage}.cpp -o "$work/desktop.so"
python3 -B - "$work/desktop.so" <<'PY'
import runpy
import subprocess
import sys
routes = runpy.run_path("experiments/run002/integration/verify.py")["desktop_routes"]
listing = subprocess.check_output(["objdump", "-dC", sys.argv[1]], text=True)
method = routes(listing)
for name in ("batch", "draw", "copy", "fill"):
    marker = "TiledRenderer::" + name + "("
    altered = listing.replace(method, method.replace(marker, "TiledRenderer::other("))
    try:
        routes(altered)
    except SystemExit as error:
        if str(error) != "missing desktop route " + name:
            raise
    else:
        raise SystemExit("accepted detached callee " + name)
print("PASS desktop_routes, linked Linux DSO and 4 detached callees rejected")
PY
