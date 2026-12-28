#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Reproduce the #122 post-boot service rejection in the joined host model.
Usage: python3 -B probe122.py /path/to/BUILD
Exit 0 confirms the baseline rejection. This is neither a GPU qualification
nor a test of a future implementation. Only run with a trusted source tree.
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

PROBE = r"""
if (!fault) {
    constexpr auto bytes=N150_RENDER_SURFACE_BYTES;
    alignas(64) uint8_t input[bytes]={0x77},output[bytes]={0};
    n150_render_blt fillReq{1,N150_RENDER_BLT_FILL,1,64,32,0,256,0,0,0,bytes,0xff55abcd,0};
    n150_render_blt copyReq{1,N150_RENDER_BLT_COPY,1,64,32,256,256,0,0,bytes,bytes,0,0};
    n150_render_batch batchReq{2,{fillReq,copyReq}};
    batchReq.jobs[0].height=batchReq.jobs[1].height=16;
    batchReq.jobs[1].destinationOffset=4096;
    const auto a=service.execute(77,&fillReq,nullptr,output);
    const auto b=service.execute(77,&copyReq,input,output);
    const auto c=service.executeBatch(77,&batchReq,input,output);
    fprintf(stderr,"PROBE query=%u status=%d fill=%d copy=%d batch=%d B_NOT_ALLOWED=%d first=%d\n",state,status,a,b,c,int(B_NOT_ALLOWED),output[0]);
    assert(a==B_NOT_ALLOWED && b==B_NOT_ALLOWED && c==B_NOT_ALLOWED && output[0]==0);
    for (auto v : output) assert(v==0);
}
"""
EXPECTED = "PROBE query=2 status=-6 fill=-6 copy=-6 batch=-6 B_NOT_ALLOWED=-6 first=0"


def replace_one(src, old, new):
    if src.count(old) != 1:
        raise SystemExit("Unexpected #122 fixture, missing unique line " + old)
    return src.replace(old, new)


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage: python3 -B probe122.py /path/to/BUILD")
    root = Path(sys.argv[1]).resolve(strict=True)
    test = root / "tests" / "run002-m2-live"
    # The compiler searches the directory holding generated model.cpp first.
    # Place only a modified copy of live-entry.inc there. Neither the service
    # nor the model generation and fault-injection code is changed.
    entry = (test / "live-entry.inc").read_text()
    anchor = "const bool ok=bootOwner(Joined);"
    entry = replace_one(entry, anchor, anchor + "\n#ifdef N150_JOINED_LIVE\n" +
                        "assert(service.query(&state,&status)==B_OK);\n" + PROBE + "#endif\n")
    check = (test / "check.sh").read_text()
    check = replace_one(check, 'cd "$(dirname "$0")/../.."', 'ulimit -c 0')
    check = replace_one(check, 'work=$(mktemp -d)', 'work="$PROBE122_WORK"')
    check = replace_one(check, """trap 'rm -rf "$work"' EXIT""", "")
    with tempfile.TemporaryDirectory(prefix="tl122-") as work:
        (Path(work) / "live-entry.inc").write_text(entry)
        log = Path(work) / "log"
        with log.open("wb") as out:
            result = subprocess.run(
                ["bash", "-s", "--", "--joined"], input=check.encode(),
                cwd=root, env=dict(os.environ, PROBE122_WORK=work, PYTHONDONTWRITEBYTECODE="1"),
                stdout=out, stderr=subprocess.STDOUT)
        lines = log.read_text(errors="replace").splitlines()
        for line in lines:
            if line.startswith(("PROBE ", "PASS M2 ")):
                print(line)
        if result.returncode or lines.count(EXPECTED) != 4:
            print("\n".join(lines[-18:]), file=sys.stderr)
            raise SystemExit("Baseline not reproduced. Inspect logs and service state.")
        print("BASELINE #122 reproduced: 4/4 modeled sessions BLOCKED, 12/12 service calls denied.")


if __name__ == "__main__":
    main()
