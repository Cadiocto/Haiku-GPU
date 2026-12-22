#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Audit native BCS0 ELF stack frames and the openProbe -> probe call path.

The disassembly parser follows signed x86-64 RSP adjustments. It reports
maximum measured stack-pointer depth per function, not the sum of all SUBs.
The direct in-module call-chain estimate excludes kernel imports, syscall
callers, interrupt frames and any stack owned by those external callers.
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
MASK64 = (1 << 64) - 1


def signed_hex(value):
    """Decode an objdump hexadecimal immediate as a signed x86 operand."""
    number = int(value, 16)
    width = 64 if len(value) > 8 else 32
    sign = 1 << (width - 1)
    return number - (1 << width) if number & sign else number


def self_test():
    assert signed_hex("ffffffffffffff80") == -128
    assert signed_hex("ffffff80") == -128
    assert signed_hex("00000080") == 128
    assert signed_hex("80") == 128


def inspect(path):
    output = subprocess.check_output(
        ["objdump", "-dC", "-M", "intel", "--no-show-raw-insn", str(path)],
        text=True,
    )
    if "file format elf64-x86-64" not in output:
        raise ValueError(f"{path.name}: not ELF64 x86-64")

    functions = {}
    current = None
    depth = 0
    maximum = 0
    rbp_depth = None

    for line in output.splitlines():
        label = re.match(r"^\s*[0-9a-f]+ <(.+)>:$", line)
        if label:
            if current is not None:
                functions[current]["frame"] = maximum
            current = label.group(1)
            functions.setdefault(current, {"frame": 0, "calls": [], "dynamic": False})
            depth = 0
            maximum = 0
            rbp_depth = None
            continue

        if current is None:
            continue
        match = re.match(r"^\s*[0-9a-f]+:\s+(.*)$", line)
        if not match:
            continue
        instruction = match.group(1).strip()

        # Direct calls form the in-module call graph.
        call = re.search(r"\bcall\s+.*<([^>]+)>", instruction)
        if call:
            target = re.sub(r"\+0x[0-9a-f]+$", "", call.group(1))
            functions[current]["calls"].append(target)

        # Follow actual stack-pointer depth through prologues, temporary
        # outgoing argument areas, and epilogues. In particular,
        # "add rsp, -0x80" allocates 128 bytes; it is not a huge allocation.
        if re.search(r"\bpush\s+", instruction):
            depth += 8
        elif re.search(r"\bpop\s+", instruction):
            depth -= 8
        elif re.search(r"\bmov\s+rbp,rsp\b", instruction):
            rbp_depth = depth
        elif re.search(r"\bmov\s+rsp,rbp\b", instruction):
            if rbp_depth is None:
                functions[current]["dynamic"] = True
            else:
                depth = rbp_depth
        elif re.search(r"\bleave\b", instruction):
            if rbp_depth is None:
                functions[current]["dynamic"] = True
            else:
                depth = rbp_depth - 8
        else:
            adjustment = re.search(
                r"\b(sub|add)\s+rsp,0x([0-9a-f]+)\b", instruction
            )
            if adjustment:
                value = signed_hex(adjustment.group(2))
                depth += value if adjustment.group(1) == "sub" else -value
            else:
                adjustment = re.search(
                    r"\blea\s+rsp,\[rsp([+-])0x([0-9a-f]+)\]", instruction
                )
                if adjustment:
                    displacement = int(adjustment.group(2), 16)
                    displacement *= 1 if adjustment.group(1) == "+" else -1
                    depth -= displacement
                else:
                    adjustment = re.search(
                        r"\blea\s+rsp,\[rbp([+-])0x([0-9a-f]+)\]", instruction
                    )
                    if adjustment:
                        if rbp_depth is None:
                            functions[current]["dynamic"] = True
                        else:
                            displacement = int(adjustment.group(2), 16)
                            displacement *= 1 if adjustment.group(1) == "+" else -1
                            depth = rbp_depth - displacement
                    elif re.search(r"\b(and|or|xor|mov|lea)\s+rsp,", instruction):
                        alignment = re.search(r"\band\s+rsp,0x([0-9a-f]+)", instruction)
                        if alignment:
                            mask = int(alignment.group(1), 16)
                            boundary = (~mask + 1) & MASK64
                            if boundary and boundary & (boundary - 1) == 0:
                                maximum = max(maximum, depth + boundary - 1)
                            else:
                                functions[current]["dynamic"] = True
                        elif re.search(r"\b(?:sub|add)\s+rsp,[a-z]", instruction):
                            functions[current]["dynamic"] = True

        maximum = max(maximum, depth)

    if current is not None:
        functions[current]["frame"] = maximum
    return functions


def chain_size(functions, root):
    memo = {}
    active = set()

    def visit(name):
        if name in memo:
            return memo[name]
        if name in active:
            raise ValueError(f"recursive in-module call chain at {name}")
        if name not in functions:
            return 0
        data = functions[name]
        if data["dynamic"]:
            raise ValueError(f"dynamic/unbounded stack adjustment in call path: {name}")

        active.add(name)
        child = 0
        for target in data["calls"]:
            if target in functions:
                child = max(child, 8 + visit(target))
        active.remove(name)
        memo[name] = data["frame"] + child
        return memo[name]

    return visit(root)


def main(root):
    self_test()
    root = Path(root)
    large_total = 0
    probe_chain = None
    probe_seen = False
    open_seen = False

    for name in NAMES:
        path = root / name
        if not path.is_file():
            raise ValueError(f"missing native ELF: {path}")

        functions = inspect(path)
        large = [
            (data["frame"], function)
            for function, data in functions.items()
            if data["frame"] > FRAME_LIMIT
        ]
        large_total += len(large)
        maximum = max((data["frame"] for data in functions.values()), default=0)
        print(f"{name}: functions={len(functions)} max_fixed_frame={maximum} bytes")
        for size, function in sorted(large, reverse=True)[:10]:
            print(f"  FRAME_LIMIT_FAIL {size} {function}")

        if name == "n150_offscreen_review":
            matches = [
                function for function in functions
                if "::probe(n150_probe_snapshot*" in function
            ]
            if len(matches) != 1:
                raise ValueError(f"expected exactly one probe symbol, found {len(matches)}")
            probe = matches[0]
            probe_seen = True
            probe_chain = chain_size(functions, probe)
            print(f"  probe_symbol={probe}")
            print(f"  probe_frame={functions[probe]['frame']} bytes")
            print(f"  probe_direct_in_module_chain_estimate={probe_chain} bytes")
            print("  kernel_usable_stack=16384 bytes reserve=4096 bytes")
            if probe_chain > CHAIN_LIMIT:
                raise ValueError(f"probe chain exceeds {CHAIN_LIMIT}: {probe_chain}")

        if name == "n150_run002":
            matches = [function for function in functions if "openProbe(" in function]
            if len(matches) != 1:
                raise ValueError(f"expected exactly one openProbe symbol, found {len(matches)}")
            open_probe = matches[0]
            open_seen = True
            if functions[open_probe]["dynamic"]:
                raise ValueError(f"dynamic stack adjustment in openProbe: {open_probe}")
            if probe_chain is None:
                raise ValueError("probe must be scanned before openProbe")

            total = functions[open_probe]["frame"] + 8 + probe_chain
            print(f"  openProbe_symbol={open_probe}")
            print(f"  openProbe_frame={functions[open_probe]['frame']} bytes")
            print(f"  open_to_probe_chain_estimate={total} bytes")
            if total > CHAIN_LIMIT:
                raise ValueError(f"open→probe chain exceeds {CHAIN_LIMIT}: {total}")

        if large:
            raise ValueError(f"{name} contains a frame larger than {FRAME_LIMIT}")

    if not probe_seen or not open_seen or large_total:
        raise ValueError("native stack audit incomplete")

    print("NATIVE_BCS0_STACK_AUDIT=PASS")
    print(
        "SCOPE=measured stack-pointer depth in ELF functions; "
        "imports/syscall callers/interrupt stack excluded"
    )
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1]))
    except Exception as error:
        print(f"NATIVE_BCS0_STACK_AUDIT=FAIL: {error}", file=sys.stderr)
        sys.exit(2)
