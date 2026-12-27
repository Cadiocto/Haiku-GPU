#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Exercise deliberate omissions in a private Linux model export only.
# Each intervention has a normal twin. A generic process error never counts.
set -euo pipefail
ulimit -c 0
repo=$(realpath "${1:?git checkout required}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
git -C "$repo" archive "${2:-HEAD}" | tar -xf - -C "$work"
cd "$work"
python3 -B - <<'PY'
from pathlib import Path
d = Path("tests/run002-vtd-native")
p = Path("experiments/run002/kernel/NativeGpuMmio.cpp")
s = '#include <cstdlib>\n' + p.read_text()
# No production option is added. Only this disposable translation unit
# sees the environment selector.
def alter(before, after):
    global s
    assert s.count(before) == 1, before
    s = s.replace(before, after)
alter('if (!checkSubmission(where)) return false;',
      'if (!getenv("DROP_CHECK") && !checkSubmission(where)) return false;')
alter('if (fWriteDeadline && sampleClock()>=fWriteDeadline)',
      'if (!getenv("DROP_TIME") && fWriteDeadline && sampleClock()>=fWriteDeadline)')
alter('if (fExpectedSq[i]==fInitialSq[i]) continue;',
      'if (getenv("DROP_RESTORE") || fExpectedSq[i]==fInitialSq[i]) continue;')
alter('if (fManaged && (!(state.graphicsMode&8) || fSubmit.mode==Trace::Legacy))',
      'if (!getenv("DROP_LEGACY") && fManaged && (!(state.graphicsMode&8) || fSubmit.mode==Trace::Legacy))')
p.write_text(s)
p = d/'tl11-submission.inc'
s = p.read_text()
start = s.index('for (auto route:{vaTest::Inherited')
end = s.index('printf("PASS TL11', start)
s = s[:start]+'''const char* chosen=getenv("MUTATE_CASE");
	if (!strcmp(chosen,"legacy")) one(vaTest::Inherited,LegacyValid,0,legacy);
	else if (!strcmp(chosen,"control")) one(vaTest::Mixed,InitialStop,4,control);
	else for (const auto& d:faults) if (!strcmp(chosen,d.name))
		one(vaTest::Mixed,InitialStop,unsigned(atoi(getenv("AT_STEP"))),d);
	assert(cases==1);
	'''+s[end:]
p.write_text(s)
p=d/'check.sh'
s=p.read_text()
p.write_text(s[:s.index('unset TL11_SUBMIT')]+'build_flow production\ncp "$tmp/flow" ./flow\nbash mutants.sh\n')
PY
cat >mutants.sh <<'TEST'
set -euo pipefail
unset DROP_CHECK DROP_TIME DROP_RESTORE DROP_LEGACY
export TL11_SUBMIT=1
trial() {
    export MUTATE_CASE="$1" AT_STEP="$2"
    ./flow >control 2>&1
    grep -q '^PASS TL11 1 model' control
    rc=0
    env "$3=1" ./flow >negative 2>&1 || rc=$?
    [[ $rc == 134 ]] || { tail -5 negative; exit 1; }
    grep -q 'Assertion .* failed' negative
    grep -q "step=$2 check=$1" negative
    grep -Eq "$4" negative
    echo "PASS Linux model detected $3 for $1 at $2"
}
trial hwsp 0 DROP_CHECK 'check=hwsp wrote=1'
trial eir 1 DROP_CHECK 'check=eir wrote=1'
trial mode 2 DROP_CHECK 'check=mode wrote=1'
trial head 3 DROP_CHECK 'check=head wrote=1'
trial pending_load 4 DROP_CHECK 'check=pending_load wrote=1'
trial clock 4 DROP_TIME 'check=clock wrote=1'
trial clock 3 DROP_RESTORE 'Assertion .*teardown'
trial control 4 DROP_RESTORE 'Assertion .*outcome'
trial legacy 0 DROP_LEGACY 'Assertion .*outcome'
TEST
bash tests/run002-vtd-native/check.sh
