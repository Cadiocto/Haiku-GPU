#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Audit native BCS0 ELF stack frames and the direct in-module probe call chain.

This is a static estimate. It counts fixed RSP decrements and prologue pushes.
It deliberately excludes indirect calls, kernel imports, interrupt frames and
stack consumed by callers outside the module. A 4 KiB reserve is kept unused.
"""
from pathlib import Path
import re
import subprocess
import sys

NAMES = (
    "n150_offscreen_review",
    "n150_run002",
    "n150_display_owner",
    "n150_platform_46d4_contract",
    "intel_extreme_n150_candidate",
)
FRAME_LIMIT = 4096
CHAIN_LIMIT = 12 * 1024

def inspect(path):
    out = subprocess.check_output(
        ["objdump", "-dC", "-M", "intel", "--no-show-raw-insn", str(path)],
        text=True,
    )
    if "file format elf64-x86-64" not in out:
        raise ValueError(f"{path.name}: not ELF64 x86-64")
    funcs = {}
    current = None
    saw_call = False
    for line in out.splitlines():
        label = re.match(r"^\s*[0-9a-f]+ <(.+)>:$", line)
        if label:
            current = label.group(1)
            funcs.setdefault(current, {"sub": 0, "pushes": 0, "calls": [], "dynamic": False})
            saw_call = False
            continue
        if current is None:
            continue
        ins = re.match(r"^\s*[0-9a-f]+:\s+(.*)$", line)
        if not ins:
            continue
        instruction = ins.group(1)
        sub = re.search(r"\bsub\s+rsp,0x([0-9a-f]+)\b", instruction)
        if sub:
            funcs[current]["sub"] += int(sub.group(1), 16)
        elif re.search(r"\bsub\s+rsp,", instruction):
            funcs[current]["dynamic"] = True
        if re.search(r"\bpush\s+", instruction) and not saw_call:
            funcs[current]["pushes"] += 1
        call = re.search(r"\bcall\s+.*<([^>]+)>", instruction)
        if call:
            saw_call = True
            target = re.sub(r"\+0x[0-9a-f]+$", "", call.group(1))
            funcs[current]["calls"].append(target)
        elif re.search(r"\bcall\s+", instruction):
            saw_call = True
    for data in funcs.values():
        data["frame"] = data["sub"] + data["pushes"] * 8
    return funcs

def probe_symbol(funcs):
    matches = [name for name in funcs if "::probe(n150_probe_snapshot*" in name]
    if len(matches) != 1:
        raise ValueError(f"expected exactly one probe(n150_probe_snapshot*) symbol, found {len(matches)}")
    return matches[0]

def chain_size(funcs, root):
    memo = {}
    active = set()
    def visit(name):
        if name in memo:
            return memo[name]
        if name in active:
            raise ValueError(f"recursive in-module call chain at {name}")
        if name not in funcs:
            return 0
        data = funcs[name]
        if data["dynamic"]:
            raise ValueError(f"unbounded RSP adjustment in probe call path: {name}")
        active.add(name)
        child = 0
        for target in data["calls"]:
            if target in funcs:
                child = max(child, 8 + visit(target))
        active.remove(name)
        memo[name] = data["frame"] + child
        return memo[name]
    return visit(root)

def main(root):
    root = Path(root)
    total_large = 0
    probe_seen = False
    open_probe_seen = False
    probe_chain_estimate = None
    for name in NAMES:
        path = root / name
        if not path.is_file():
            raise ValueError(f"missing native ELF: {path}")
        funcs = inspect(path)
        large = [(data["frame"], fn) for fn, data in funcs.items()
                 if data["frame"] > FRAME_LIMIT]
        total_large += len(large)
        max_frame = max((data["frame"] for data in funcs.values()), default=0)
        print(f"{name}: functions={len(funcs)} max_fixed_frame={max_frame} bytes")
        for size, fn in sorted(large, reverse=True)[:5]:
            print(f"  FRAME_LIMIT_FAIL {size} {fn}")
        if name == "n150_offscreen_review":
            probe = probe_symbol(funcs)
            probe_seen = True
            if funcs[probe]["frame"] > FRAME_LIMIT:
                raise ValueError(f"probe frame exceeds {FRAME_LIMIT}: {funcs[probe]['frame']}")
            estimate = chain_size(funcs, probe)
            probe_chain_estimate = estimate
            print(f"  probe_symbol={probe}")
            print(f"  probe_frame={funcs[probe]['frame']} bytes")
            print(f"  probe_direct_in_module_chain_estimate={estimate} bytes")
            print("  kernel_usable_stack=16384 bytes reserve=4096 bytes")
            if estimate > CHAIN_LIMIT:
                raise ValueError(f"probe in-module call-chain estimate exceeds {CHAIN_LIMIT}: {estimate}")
        if name == "n150_run002":
            matches = [symbol for symbol in funcs if "openProbe(" in symbol]
            if len(matches) != 1:
                raise ValueError(f"expected exactly one openProbe() symbol, found {len(matches)}")
            open_probe = matches[0]
            open_probe_seen = True
            if funcs[open_probe]["dynamic"]:
                raise ValueError(f"unbounded RSP adjustment in openProbe: {open_probe}")
            open_frame = funcs[open_probe]["frame"]
            if open_frame > FRAME_LIMIT:
                raise ValueError(f"openProbe frame exceeds {FRAME_LIMIT}: {open_frame}")
            if probe_chain_estimate is None:
                raise ValueError("probe chain must be measured before openProbe")
            # openProbe invokes the module callback indirectly; explicitly add
            # that one return address, then the native probe's direct chain.
            complete = open_frame + 8 + probe_chain_estimate
            print(f"  openProbe_symbol={open_probe}")
            print(f"  openProbe_frame={open_frame} bytes")
            print(f"  open_to_probe_chain_estimate={complete} bytes")
            if complete > CHAIN_LIMIT:
                raise ValueError(f"open-to-probe stack estimate exceeds {CHAIN_LIMIT}: {complete}")
        if large:
            raise ValueError(f"{name} contains a fixed frame larger than {FRAME_LIMIT}")
    if not probe_seen or not open_probe_seen or total_large:
        raise ValueError("native stack audit incomplete")
    print("NATIVE_BCS0_STACK_AUDIT=PASS")
    print("SCOPE=direct in-module probe chain plus openProbe frame and one indirect-call return address; kernel imports, syscall callers and interrupt stack are excluded")
    return 0

if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1]))
    except Exception as exc:
        print(f"NATIVE_BCS0_STACK_AUDIT=FAIL: {exc}", file=sys.stderr)
        sys.exit(2)
