#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Exercise the real desktop v7 service and render driver. Only the generated
# test client changes. No production source is edited or loaded on a device.
set -euo pipefail
root=$(cd "$(dirname "$0")/../../.." && pwd)
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp -R "$root"/{src,experiments,headers,tests} "$work/"
# Use TL18's standard module loader (B_ENTRY_NOT_FOUND for both policies),
# panel clone and real service::client. Verify the precise denial code and
# lack of an fd after handoff, before any decoder can issue MEDIA_QUERY.
cat >>"$work/tests/run002-tl18/fixture.py" <<'PY'

client = out / 'client.cpp'
client.write_text(splice(client.read_text(), 'void desktopClient()\n{', '''
void desktopClient()
{
    assert(team==53);
    team=55;
    for (unsigned attempt=0;attempt<2;++attempt) {
        lastStatus=B_OK;
        assert(open(RENKU_N150_RENDER_DEVICE,O_RDWR)==-1 && lastStatus==B_NOT_ALLOWED);
        for (auto* session:sessions) assert(!session);
    }
    team=53;
    puts("PASS external team=55 open(/dev/misc/n150_render,O_RDWR) x2 B_NOT_ALLOWED no fd before QUERY VCS=NOT_RUN");
'''))
PY
N150_TEST_LIVE_PORTS=1 N150_TEST_MEDIA=0 N150_TEST_ENGINES=1 N150_TEST_IRIS=0 \
    bash "$work/tests/run002-tl18/check.sh" --desktop | tee "$work/output"
grep -qF 'PASS desktop v7 canary with both authorities absent' "$work/output"
grep -qF 'x2 B_NOT_ALLOWED no fd before QUERY' "$work/output"
