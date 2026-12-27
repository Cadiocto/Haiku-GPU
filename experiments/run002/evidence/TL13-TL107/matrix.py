#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Generate a host-only TL107 cursor matrix in a new scratch directory.
Run at the root of commit f777182. No kernel changes, devices or target boot.
"""
import sys
if not __debug__: raise RuntimeError("Enable assertions")
from pathlib import Path
src=Path('tests/run002-vtd-native')
dest=Path(sys.argv[1]).resolve()
dest.mkdir()
s=(src/'flow.cpp').read_text()
pos=s.index('if (getenv("TL13_WAIT"))')
assert s.count('if (getenv("TL13_WAIT"))')==1
s=s[:pos]+"""if (getenv("TL_MATRIX107")) {
            for (unsigned c=0;c<12;++c) {
                entryCursor=c*0x101;
                printf("TL_CSB %u\\n",c);
                for(auto mode:{LegacyValid,LegacyCleared,InitialStop,InitialStopCleared})
                    for(auto state:{SwitchNormal,EqReset})
                        one(mode,state,nullptr,0);
                for (auto state:{NoAck,EqTimeout})
                    one(LegacyValid,state,nullptr,0);
            }
            assert(count==120);
            return 0;
        }
        """+s[pos:]
(dest/'matrix-flow.cpp').write_text(s)
b=(src/'check.sh').read_text().split('unset TL13_OWNER105')[0]
assert b.count('"$h/flow.cpp"')==1
b=b.replace('"$h/flow.cpp"','"$aux/matrix-flow.cpp"').replace(' -O2 ',' -O0 ')
b=b.replace('set -euo pipefail','set -euo pipefail\naux=$(cd "$(dirname "$0")" && pwd -P)')
b+='build_flow production\nTL_MATRIX107=1 TL13_OWNER105=1 "$tmp/flow" >"$aux/additional.log"\n'
(dest/'matrix.sh').write_text(b)
