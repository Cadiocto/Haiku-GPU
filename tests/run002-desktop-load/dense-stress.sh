#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Run from the checkout with check-dense.sh already present.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
t=tests/run002-desktop-load
sed -e 's@^cd .*@:@' -e 's@-DWINDOW_TEST@-DWINDOW_TEST -U__SSE2__@' \
    -e 's@"$d/dense-window.cpp"@"$INPUT" -I"$d"@' "$t/check-dense.sh" >"$tmp/check.sh"
export INPUT="$tmp/stress.cpp"
python3 - "$t/dense-window.cpp" "$INPUT" <<'PY'
from pathlib import Path
import sys
s=Path(sys.argv[1]).read_text()
a=s.index('\tif (!dropped) printf')
b=s.index('\tsubmit(scroll);',a)
s=s[:a]+'''	(void)shift; (void)paint; (void)variant;
	unsigned seed=0x5EED150u+angle+unsigned(dropped);
	auto random=[&](unsigned bound) {
		seed=1664525u*seed+1013904223u;
		return (seed>>8)%bound;
	};
	for (unsigned i=0;i<52;++i) {
		const unsigned width=880+random(1041),height=712+random(489);
		const unsigned x=random(w-width+1),y=random(h-height+1);
		if (random(5)>1) submit({x,y,width,height,random(w-width+1),random(h-height+1),0,N150_FRAME_COPY});
		else submit({x,y,width,height,0,0,seed,N150_FRAME_FILL});
	}
	printf("PASS scalar stress rows=52 angle=%u dropped=%u GPU=NOT_RUN\\n",angle,unsigned(dropped));
'''+s[b:]
Path(sys.argv[2]).write_text(s)
PY
bash "$tmp/check.sh"
