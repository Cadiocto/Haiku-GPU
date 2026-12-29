#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Static stack audit for the native BCS0 x86-64 kernel add-ons.

Track reachable stack states by instruction address. At a call the caller
contributes only the depth at that site and the return address. Intra-ELF
PLT destinations come from the corresponding relocation. The only assumed
cross-module edges are identified separately in the report.
"""
from pathlib import Path
import hashlib
import re
import struct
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
WALK = "n150_copy::(anonymous namespace)::Walk::node(unsigned long, unsigned int)"
WALK_SOURCE = "cfa43895fd889421b71a910370750ac84525800d028b8ba8419e4ce7f6a939cd"


def signed_hex(value):
    """Objdump may print a sign-extended immediate in 32 or 64 bits."""
    number = int(value, 16)
    width = 64 if len(value) > 8 else 32
    return number - (1 << width) if number & (1 << (width - 1)) else number


def adjust(op, args, depth, base):
    """Return post-instruction RSP depth and known RBP depth."""
    dst = args.partition(",")[0]
    if op in ("push", "pushf", "pushfq", "pop", "popf", "popfq"):
        if dst in ("rsp", "sp") or dst.startswith("WORD PTR ") or re.fullmatch(
                r"(?:[a-d]x|[bs]p|[sd]i|r\d+w)", dst):
            raise ValueError("unsupported stack operand")
        depth += -8 if op.startswith("pop") else 8
        if op == "pop" and dst == "rbp":
            base = None
    elif op == "leave":
        if base is None:
            raise ValueError("leave without a known RBP")
        depth, base = base - 8, None
    elif op == "mov" and args == "rbp,rsp":
        base = depth
    elif op in ("sub", "add") and dst == "rsp":
        m = re.fullmatch(r"rsp,0x([0-9a-f]+)", args)
        if not m:
            raise ValueError("unbounded RSP adjustment")
        depth += (1 if op == "sub" else -1) * signed_hex(m[1])
    elif op == "mov" and args == "rsp,rbp":
        if base is None:
            raise ValueError("restore without a known RBP")
        depth = base
    elif op == "lea" and dst == "rsp":
        m = re.fullmatch(r"rsp,\[(rbp|rsp)([+-]0x[0-9a-f]+)?\]", args)
        if not m or (m[1] == "rbp" and base is None):
            raise ValueError("unknown RSP offset")
        depth = (depth if m[1] == "rsp" else base) - int(m[2] or "0", 0)
    elif op == "and" and dst == "rsp":
        # Bound alignment loss and carry it through subsequent allocations.
        # A restore through a known frame pointer is required at the exit.
        m = re.fullmatch(r"rsp,0x([0-9a-f]+)", args)
        boundary = -signed_hex(m[1]) if m else 0
        if base is None or boundary <= 0 or boundary & (boundary - 1):
            raise ValueError("unknown RSP alignment")
        depth += boundary - 1
    elif op in ("enter", "iret", "iretq", "retf", "bad", "(bad)", ".byte") or (
            op not in ("cmp", "test", "bt") and dst in ("rsp", "esp", "sp", "spl")) or (
            op in ("xchg", "xadd") and args.endswith((",rsp", ",esp", ",sp", ",spl"))):
        raise ValueError("unmodelled stack instruction")
    elif dst in ("rbp", "ebp", "bp", "bpl") and op not in ("cmp", "test", "bt", "call", "jmp"):
        base = None
    if depth < 0:
        raise ValueError("negative stack depth")
    return depth, base


def read_image(path):
    """Relocation slot -> local target VA (zero for import), plus read-only data."""
    raw = path.read_bytes()
    h = struct.unpack_from("<16sHHIQQQIHHHHHH", raw)
    if h[0][:7] != b"\x7fELF\x02\x01\x01" or h[1] not in (2, 3) or h[2] != 62:
        raise ValueError("expected x86-64 native ELF")
    regions = []
    for i in range(h[10]):
        kind, flags, off, va, _, size, _, _ = struct.unpack_from(
            "<IIQQQQQQ", raw, h[5] + i*h[9])
        if kind == 1 and (flags & 6) == 4 and off + size <= len(raw):
            regions.append((va, va+size, off))

    def words(addr, n):
        offsets = [off+addr-lo for lo, hi, off in regions
                   if lo <= addr and addr+4*n <= hi]
        if len(offsets) != 1 or not 1 <= n <= 4096:
            raise ValueError("invalid jump table range")
        return struct.unpack_from(f"<{n}i", raw, offsets[0])

    reloc = {}
    for line in subprocess.check_output(["readelf", "-Wr", path], text=True).splitlines():
        p = line.split()
        if len(p) > 2 and p[2] in ("R_X86_64_JUMP_SLOT", "R_X86_64_GLOB_DAT"):
            slot = int(p[0], 16)
            if len(p) != 7 or slot in reloc or p[-2:] != ["+", "0"]:
                raise ValueError("ambiguous PLT relocation")
            reloc[slot] = (int(p[3], 16), p[4])
    return reloc, words


def parse(text):
    """Keep distinct local functions even if demangling yields equal names."""
    section = current = None
    labels, instructions, slots = {}, {}, {}
    for line in text.splitlines():
        if line.startswith("Disassembly of section "):
            section = line.split()[-1].rstrip(":")
            current = None
            continue
        label = re.match(r"^([0-9a-f]+) <(.+)>:$", line)
        if label:
            current = int(label[1], 16)
            if section and section.startswith(".text"):
                if current in labels:
                    raise ValueError("ambiguous function entry")
                labels[current] = label[2]
                instructions[current] = {}
            continue
        row = re.match(r"^\s*([0-9a-f]+):\s+(.+)$", line)
        if current is None or not row:
            continue
        pc = int(row[1], 16)
        body, _, comment = row[2].partition("#")
        fields = body.split()
        while fields and fields[0] in ("bnd", "notrack", "rep", "repz", "repne", "rex.W"):
            fields.pop(0)
        if not fields:
            raise ValueError(f"unrecognised instruction at {pc:x}")
        op, args = fields[0], " ".join(fields[1:])
        rip = int(comment.split()[0], 16) if "[rip" in args and comment else None
        if current in instructions:
            instructions[current][pc] = (op, args, rip)
        elif section and section.startswith(".plt") and op == "jmp" and rip is not None:
            slots[current] = rip
    if not labels:
        raise ValueError("no text symbols")

    # Compiler cold fragments can rejoin a live parent midway through its frame.
    for va, name in list(labels.items()):
        hot = re.sub(r" \[clone \.cold(?:\.\d+)?\]$", "", name)
        if hot != name:
            parents = [pc for pc, symbol in labels.items() if symbol == hot]
            if len(parents) != 1:
                raise ValueError("no unique cold fragment parent: " + name)
            instructions[parents[0]].update(instructions.pop(va))
            del labels[va]
    seen = set()
    for addr, name in labels.items():
        if name in seen:
            labels[addr] = f"{name} [address {addr:x}]"
        seen.add(name)
    return labels, instructions, slots


def register32(reg):
    return reg + "d" if reg[1:].isdigit() else "e" + reg[1:]


def switch_targets(code, before, pc, reg, words):
    """GCC PIC switch: cmp/ja, table base, signed 32-bit delta and add."""
    if not re.fullmatch(r"r\w+", reg):
        return None
    i = before.get(pc)
    if i is not None and code[i][0] == "mov" and re.fullmatch(
            r"(?:e\w+|r\d+d),0x[0-9a-f]+", code[i][1]):
        # A separate result register can be initialised before the dispatch.
        if code[i][1].partition(",")[0] == register32(reg):
            raise ValueError("clobbered branch destination")
        i = before.get(i)
    if i is None or code[i][0] != "add":
        return None
    m = re.fullmatch(reg + r",(r\w+)", code[i][1])
    if not m:
        return None
    base = m[1]
    i = before.get(i)
    if i is None or code[i][0] != "movsxd":
        raise ValueError("unrecognised computed branch")
    load = re.fullmatch(reg + r",DWORD PTR \[" + base + r"\+(r\w+)\*4\]", code[i][1])
    if not load or base in (reg, load[1]):
        raise ValueError("unrecognised table address")
    addr, idx = None, register32(load[1])
    copied = False
    qword = False
    for _ in range(3):
        i = before.get(i)
        if i is None:
            break
        op, args, rip = code[i]
        if op == "lea" and args.startswith(base + ",[rip") and rip is not None and addr is None:
            addr = rip
        elif op == "mov" and not copied and args.startswith(idx + ","):
            # GCC may have compared a different register, or a memory
            # operand later copied into the index. Match the actual source.
            idx, copied = args.partition(",")[2], True
        elif op == "mov" and not copied and addr is not None and re.fullmatch(
                load[1] + r",QWORD PTR \[" + load[1] + r"\+0x[0-9a-f]+\]", args):
            # A 64-bit switch index reloaded through its own address register.
            idx, copied, qword = args.partition(",")[2], True, True
        elif op == "ja" and addr is not None and before.get(i) is not None:
            compare = before[i]
            cmp_op, cmp_args, _ = code[compare]
            if qword and cmp_op == "mov" and compare in before:
                # A single unrelated load may be scheduled between cmp and
                # ja. It must preserve flags and the index address register.
                other = re.fullmatch(r"(r(?:[89]|1[0-5])d),DWORD PTR \[" +
                                     load[1] + r"\+0x[0-9a-f]+\]", cmp_args)
                if other and other[1] != register32(load[1]):
                    cmp_op, cmp_args, _ = code[before[compare]]
            bound = re.fullmatch(re.escape(idx) + r",0x([0-9a-f]+)", cmp_args)
            # GCC may compare a size_t directly, using the full 64-bit
            # index for the table load (TL18 build 130). A prior 32-bit
            # copy changes the source and disables this exact match.
            if not bound and not copied:
                bound = re.fullmatch(re.escape(load[1]) + r",0x([0-9a-f]+)", cmp_args)
            if cmp_op == "cmp" and bound:
                return [addr + d for d in words(addr, int(bound[1], 16)+1)]
            break
        else:
            break
    raise ValueError("unbounded computed branch")


def analyse(entry, code, labels, slots, reloc, words):
    name = labels[entry]
    ordered = sorted(code)
    nxt = dict(zip(ordered, ordered[1:]))
    before = {b: a for a, b in nxt.items()}
    todo, seen = [(entry, 0, None)], {}
    maximum = switches = outbound = 0
    imports = []
    calls, indirect = [], []

    def edge(address, tail, kind):
        nonlocal outbound
        if kind == "got" or address in slots:
            if kind != "got":
                kind, address = "plt", slots[address]
            address, symbol_name = reloc[address]
            if not address:
                if first_visit:
                    imports.append(symbol_name)
                outbound = max(outbound, depth + (0 if tail else 8))
                # GCC host stack-protector emits a final, non-returning
                # libc call followed by alignment padding. Require its
                # exact versioned dynamic relocation, never the PLT label.
                return not tail and symbol_name == "__stack_chk_fail@GLIBC_2.4"
        if address in labels:
            if first_visit:
                calls.append((pc, labels[address], depth, tail, kind))
        else:
            raise ValueError(f"unknown direct target {address:x} at {name}+{pc-entry:#x}")

    while todo:
        pc, depth, base = todo.pop()
        first_visit = pc not in seen
        if not first_visit:
            old_depth, old_base = seen[pc]
            if old_depth != depth:
                raise ValueError(f"conflicting stack states at {name} {pc:x}")
            # GCC may set RBP to the address of a local only on the
            # nonempty branch of a loop. A shared epilogue may not rely
            # on that fact. Forget a disputed base and propagate unknown
            # through every successor, including those already visited.
            # adjust() rejects any restore or alignment needing a known
            # base. Each PC can lose its base once. Count its edges once.
            if old_base is None or old_base == base:
                continue
            base = None
        if pc not in code:
            raise ValueError(f"bad branch target in {name}: {pc:x}")
        seen[pc] = (depth, base)
        op, args, rip = code[pc]
        try:
            depth, base = adjust(op, args, depth, base)
        except ValueError as exc:
            raise ValueError(f"{name} {pc:x}: {op} {args}: {exc}") from exc
        maximum = max(maximum, depth)
        if op in ("ret", "retq"):
            if depth or args:
                raise ValueError(f"unbalanced return in {name} at {pc:x} depth={depth}")
            continue
        if op in ("hlt", "ud2", "int3"):
            continue
        if op == "call" or op.startswith(("j", "loop")):
            branch = op != "call"
            direct = re.match(r"^([0-9a-f]+)(?: |$)", args)
            if direct:
                dest = int(direct[1], 16)
                if branch and dest in code:
                    todo.append((dest, depth, base))
                else:
                    if branch and depth:
                        raise ValueError(f"tail transfer with live frame in {name} at {pc:x}")
                    if edge(dest, branch, "direct"):
                        continue
            elif rip in reloc:
                if branch and depth:
                    raise ValueError(f"unbalanced tail call in {name}")
                if edge(rip, branch, "got"):
                    continue
            else:
                targets = switch_targets(code, before, pc, args, words) if op == "jmp" else None
                if targets:
                    if first_visit:
                        switches += 1
                    todo.extend((dest, depth, base) for dest in targets)
                else:
                    if branch and (op != "jmp" or depth):
                        raise ValueError(f"unresolved branch with live frame in {name} at {pc:x}")
                    if first_visit:
                        indirect.append((pc, depth, branch, args))
                    outbound = max(outbound, depth + (0 if branch else 8))
            if op == "jmp":
                continue
        if pc not in nxt:
            raise ValueError(f"unexpected fall-through in {name} at {pc:x}")
        todo.append((nxt[pc], depth, base))
    return dict(frame=maximum, calls=calls, indirect=indirect, imports=len(imports),
                external=set(imports), outbound=outbound,
                switches=switches, depths={pc: d for pc, (d, _) in seen.items()})


def inspect(path):
    reloc, words = read_image(path)
    text = subprocess.check_output(
        ["objdump", "-dzwC", "-M", "intel", "--no-show-raw-insn", path], text=True)
    labels, groups, slots = parse(text)
    return {labels[pc]: analyse(pc, code, labels, slots, reloc, words)
            for pc, code in groups.items()}


def verify_walk():
    root = Path(__file__).resolve().parents[1]
    for base in (root, root / "source"):
        source = base / "experiments/run002/VtdPredecessor.cpp"
        if source.is_file() and hashlib.sha256(source.read_bytes()).hexdigest() == WALK_SOURCE:
            return
    raise ValueError("unverified VT-d recursion bound")


def chain_sizes(functions):
    memo, active = {}, set()

    def visit(name):
        if name in memo:
            return memo[name]
        if name in active:
            raise ValueError(f"recursive in-module call chain at {name}")
        active.add(name)
        data = functions[name]
        # Include the return-address push even for a callee with unknown cost.
        peak, path = max(data["frame"], data.get("outbound", 0)), [name]
        recursive_cost = 0
        for pc, target, depth, tail, _ in data["calls"]:
            if target == name == WALK:
                # The sole bounded cycle in the five add-ons. Walk::node
                # starts at level 3/4 and only calls the next lower level.
                # A changed implementation requires revisiting this bound.
                verify_walk()
                recursive_cost = max(recursive_cost, depth + (0 if tail else 8))
                continue
            child, steps = visit(target)
            cost = depth + (0 if tail else 8) + child
            if cost > peak:
                peak, path = cost, [f"{name} @{pc:x}"] + steps
        if recursive_cost:
            peak += 3 * recursive_cost
            path.insert(0, "VT-d walk (max four levels)")
        active.remove(name)
        memo[name] = (peak, path)
        return memo[name]

    for name in functions:
        visit(name)
    return memo


def chain_size(functions, root):
    return chain_sizes(functions)[root][0]


def symbol(functions, needle, optional=False, request=None):
    matches = [name for name in functions if needle + "(" in name and "[clone" not in name and "{lambda" not in name]
    if request and needle.endswith("::prepareBlt"):
        # Keep the actual ELF symbol as the graph key. Never credit an
        # edge to the other overload or silently pick the first match.
        if request not in ("BltRequest", "BltBatch", "FrameList"):
            raise ValueError(f"unknown BLT route type {request}")
        signature = f"{needle}(unsigned long, n150_copy::{request} const&, void const*, void*"
        signature += ", n150_copy::JobTrace const&)" if needle == "CopyJob::prepareBlt" else ")"
        matches = [fn for fn in matches if fn.split(" [address ")[0] == "n150_copy::" + signature]
    if not matches and optional:
        return None
    if len(matches) != 1:
        raise ValueError(f"expected a unique {needle} symbol, found {len(matches)}")
    return matches[0]


def route(modules, names, callbacks, inline=(), request=None):
    """Maximum compiled path, permitting a missing wrapper only on a real edge.

    A compiler may inline a wrapper even when an out-of-line copy exists.
    Require evidence of a direct transfer to its successor. Never skip
    the route endpoints, a callback or its destination. At a callback use
    the deepest qualifying site, since more than one can use the same slot.
    """
    for index, (_, name) in enumerate(names):
        if name in inline and (index == 0 or index == len(names)-1
                or name in callbacks or names[index-1][1] in callbacks):
            raise ValueError(f"mandatory stack route point {name}")
    symbols = [symbol(modules[m], name, name in inline, request) for m, name in names]
    paths = {len(names)-1: (modules[names[-1][0]][symbols[-1]]["frame"], [])}
    for i in reversed(range(len(names)-1)):
        a, frm = names[i]
        if symbols[i] is None:
            continue
        source = modules[a][symbols[i]]
        choices = []
        for j in range(i+1, len(names)):
            b, to = names[j]
            if j in paths:
                if frm in callbacks:
                    edges = [(depth + 8, pc, "callback") for pc, depth, tail, args
                             in source["indirect"] if not tail and callbacks[frm] in args]
                else:
                    edges = [(depth + (0 if tail else 8), pc, kind + ("-tail" if tail else ""))
                             for pc, target, depth, tail, kind in source["calls"]
                             if a == b and target == symbols[j]]
                if edges:
                    cost, pc, kind = max(edges)
                    detail = f"  edge={frm} -> {to} site={pc:x} kind={kind} caller_bytes={cost}"
                    if j > i+1:
                        detail += " no_separate_frame=" + ",".join(n for _, n in names[i+1:j])
                    rest, steps = paths[j]
                    choices.append((cost + rest, [detail] + steps))
            if to not in inline:
                break
        if choices:
            paths[i] = max(choices)
        elif frm not in inline:
            raise ValueError(f"missing stack route from {frm} through {names[-1][1]}")
    cost, steps = paths[0]
    for step in steps:
        print(step)
    return cost


def check_limit(label, size, limit=CHAIN_LIMIT):
    if size > limit:
        raise ValueError(f"{label} exceeds {limit}: {size}")


def return_entries(review, platform):
    """Check linked code, not just module names. Each entry must have a body."""
    functions = []
    for module, name, suffix in (
            (review, "NativeGpuMmio::returnProof", ", n150_copy::BcsReturn&)"),
            (review, "NativeGpuMmio::confirmPark", "(n150_copy::BcsReturn const&)"),
            (review, "NativeGpuMmio::returnStopped", "() const"),
            (review, "NativeTranslatedDma::beginReturn", "(n150_copy::BcsReturn const&)"),
            (review, "NativeTranslatedDma::returnHeld", ")"),
            (platform, "NativeEnginePark::begin", ", n150_copy::BcsReturn const*)")):
        fn = symbol(module, "n150_copy::" + name)
        if not fn.endswith(suffix):
            raise ValueError(f"wrong return ABI for {fn}")
        functions.append(fn)
    return functions


PLATFORM = b"generic/n150_platform_46d4_contract/v"
PROFILE = b"generic/n150_offscreen_review/candidate_46d4_profile/v"


def private_versions(review, platform):
    """Match both ends. A valid marker alongside a stale fallback is a failure."""
    for module, data, prefix, version in (
            ("provider", platform, PLATFORM, b"9"),
            ("consumer", review, PLATFORM, b"9"),
            ("profile", review, PROFILE, b"8")):
        found = data.split(prefix)[1:]
        if not found or not all(s.startswith(version + b"\0") for s in found):
            raise ValueError(f"{module}: missing or mixed private ABI")


def preimage_edges(platform):
    """Prove reachable calls in park(), instead of accepting unused methods."""
    park = symbol(platform, "(anonymous namespace)::park")
    if not park.endswith("(void*, unsigned long, n150_copy::ParkPurpose, n150_copy::BcsReturn const*)"):
        raise ValueError("unexpected park callback ABI")
    result = []
    for method in ("saveOriginal", "sealReturn"):
        target = symbol(platform, "n150_copy::NativeEnginePark::" + method)
        if not target.endswith("(unsigned long)"):
            raise ValueError("unexpected epoch ABI " + method)
        sites = [pc for pc, name, *_ in platform[park]["calls"] if name == target]
        if len(sites) != 1:
            raise ValueError("expected one reachable call to " + method)
        result.append((method, sites[0]))
    return result


def m2_version(image):
    marker = b"generic/n150_offscreen_review/candidate_m2/v"
    records = image.split(marker)[1:]
    if not records:
        return 0
    versions = {s[:2] for s in records}
    if len(versions) != 1 or not versions <= {b"1\0", b"2\0"}:
        raise ValueError("mixed or unknown candidate_m2 ABI")
    return int(versions.pop()[:1])


def m2_direct_chain(functions, request="BltRequest"):
    """Count all intervening wrappers, including compiler-generated lambdas.

    Only direct, relocation-resolved paths from the sole boot launcher count.
    Finding a string or the unused entry point elsewhere is insufficient.
    """
    from functools import lru_cache

    launch = symbol(functions, "::launch")
    target = symbol(functions, "CandidateEngineOwner::prepareBlt", request=request)
    seal = symbol(functions, "n150_seal_m2")

    @lru_cache(maxsize=None)
    def visit(name, terminal):
        if name == terminal:
            return 0, []
        edges = []
        for pc, dest, depth, tail, kind in functions[name]["calls"]:
            # chain_sizes() above already rejected any unbounded recursion.
            if dest == name == WALK:
                continue
            path = visit(dest, terminal)
            if path is not None:
                caller = depth + (0 if tail else 8)
                row = f"  direct={name} -> {dest} site={pc:x} kind={kind} caller_bytes={caller}"
                edges.append((caller + path[0], [row] + path[1]))
        return max(edges) if edges else None

    for fn in functions:
        if "CandidateEngineOwner::prepare(" in fn and visit(launch, fn) is not None:
            raise ValueError("M1 submission reachable from M2 boot")
    for endpoint in (seal, target):
        path = visit(launch, endpoint)
        if path is None:
            raise ValueError("no direct M2 route to " + endpoint)
        for detail in path[1]:
            print(detail)
    return path[0]


def kernel_targets(root):
    """Include the render driver exactly when both ends use the joined ABI."""
    prefix = b"generic/n150_offscreen_review/render_service/v"
    driver = Path(root) / "n150_render"
    review = (Path(root) / NAMES[0]).read_bytes()
    if prefix not in review and not driver.exists():
        return NAMES
    if not driver.is_file() or driver.is_symlink():
        raise ValueError("joined render driver required")
    version = b"7\0" if prefix + b"7\0" in review else b"3\0"
    for data in (review, driver.read_bytes()):
        records = data.split(prefix)[1:]
        if not records or any(not item.startswith(version) for item in records):
            raise ValueError("missing or mixed render service ABI")
    return NAMES + (driver.name,)


def main(root):
    modules = []
    for name in kernel_targets(root):
        functions = inspect(Path(root) / name)
        modules.append(functions)
        maximum = max(d["frame"] for d in functions.values())
        print(f"{name}: functions={len(functions)} max_fixed_frame={maximum} bytes")
        for fn, data in functions.items():
            check_limit(f"FRAME_LIMIT_FAIL {fn}", data["frame"], FRAME_LIMIT)
        largest, path = max(chain_sizes(functions).values())
        print(f"  max_internal_chain={largest} bytes")
        print("  path=" + " -> ".join(path))
        print("  local_plt_edges=%d switch_tables=%d imported_edges=%d indirect_edges=%d" % (
            sum(edge[-1] == "plt" for f in functions.values() for edge in f["calls"]),
            sum(f["switches"] for f in functions.values()),
            sum(f["imports"] for f in functions.values()),
            sum(len(f["indirect"]) for f in functions.values())))
        external = {symbol for f in functions.values() for symbol in f["external"]}
        print("  excluded_imports=" + ",".join(sorted(external)))
        check_limit(name, largest)

    platform = (Path(root) / NAMES[3]).read_bytes()
    for consumer in NAMES[:2]:
        private_versions((Path(root) / consumer).read_bytes(), platform)
        print(f"  TL14_PRIVATE_ABI={consumer} PASS")
    for name, pc in preimage_edges(modules[3]):
        print(f"  TL12_PREIMAGE_EDGE=park -> {name} pc={pc:#x}")
    for fn in return_entries(modules[0], modules[3]):
        print(f"  TL10_RETURN_ENTRY={fn}")
    probe = symbol(modules[0], "::probe")
    opened = symbol(modules[1], "::openProbe")
    peak = chain_size(modules[0], probe)
    through_decode = route(modules, [(1, "::openProbe"), (0, "::probe"),
                          (0, "::decodeProbeDmar"), (0, "::decodeLayout")],
                          {"::openProbe": ""}, {"::decodeProbeDmar"})
    # Preserve the previous conservative upper estimate for the open caller.
    total = modules[1][opened]["frame"] + 8 + peak
    print(f"  probe_symbol={probe}")
    print(f"  probe_frame={modules[0][probe]['frame']} bytes")
    print(f"  probe_direct_in_module_chain_estimate={peak} bytes")
    print("  kernel_usable_stack=16384 bytes reserve=4096 bytes")
    print(f"  openProbe_symbol={opened}")
    print(f"  openProbe_frame={modules[1][opened]['frame']} bytes")
    print(f"  open_to_probe_chain_estimate={total} bytes")
    print(f"  open_to_decodeLayout_path={through_decode} bytes")
    check_limit("decodeLayout route", through_decode, total)
    check_limit("openProbe -> probe", total)
    m2 = m2_version((Path(root) / NAMES[0]).read_bytes())
    method = "prepareBlt" if m2 else "prepare"
    prepare = ["CandidateEngineOwner::" + method, "NativeCopySession::" + method, "CopyJob::" + method]
    names = [(0, fn) for fn in prepare] + [
             (0, "CopyJob::prepareInternal"), (0, "CopyJob::preflight"),
             (0, "NativeCopyController::inspect"), (0, "NativeGpuMmio::chooseWindow"),
             (0, "NativeGpuMmio::discover")]
    prefix = [(4, "device_open"), (0, "::launch")]
    desktop = b"generic/n150_offscreen_review/render_service/v7\0" in (Path(root)/NAMES[0]).read_bytes()
    if desktop:
        # Descriptor callbacks cross ELF boundaries. Charge a conservative
        # complete internal chain at each end of the edge. Include the
        # preflight/inspect indirect edge and all overloads of prepareBlt.
        arms = [(4,"device_open","::startDesktop","BltRequest"),
                (len(modules)-1,"::renderControl","::runFrame","FrameList")]
        maxima = []
        leaf = symbol(modules[0], names[-1][1])
        downstream = chain_size(modules[0],leaf) - modules[0][leaf]["frame"]
        for index, caller, endpoint, request in arms:
            opened = chain_size(modules[index],symbol(modules[index],caller))
            entry = symbol(modules[0],endpoint)
            internal = chain_size(modules[0],entry)
            check_limit(caller+" -> "+endpoint,opened+8+internal)
            size = route(modules, names, {"CopyJob::preflight": ""},
                         {*prepare[1:], "CopyJob::prepareInternal", "NativeGpuMmio::chooseWindow"},
                         request=request)
            size += opened + 8 + modules[0][entry]["frame"] + 8
            check_limit(endpoint+" -> discover",size+downstream)
            maxima.append(size)
            print(f"  TL18_DESKTOP_ROUTE={request} caller={caller} via={endpoint} estimated={size+downstream}")
        through_discover=max(maxima)
    elif m2:
        opened = route(modules, prefix, {"device_open": "+0x18]"})
        entry = modules[0][symbol(modules[0], "::launch")]["frame"]
        requests = ("BltRequest", "BltBatch") if m2 == 2 else ("BltRequest",)
        sizes = []
        leaf = symbol(modules[0], names[-1][1])
        downstream = chain_size(modules[0], leaf) - modules[0][leaf]["frame"]
        for request in requests:
            # Pair prefix and suffix of the same overload. A large caller
            # on one path and a large callee on the other are independent.
            size = opened - entry + m2_direct_chain(modules[0], request)
            size += route(modules, names, {"CopyJob::preflight": ""},
                {*prepare[1:], "CopyJob::prepareInternal", "NativeGpuMmio::chooseWindow"},
                request=request)
            if m2 == 2:
                print(f"  TL17_M2_ROUTE={request} open_to_discover={size} "
                      f"with_internal_callees={size + downstream} bytes")
            check_limit(f"device_open -> {request} -> discover", size + downstream)
            sizes.append(size)
        through_discover = max(sizes)
        print("  M2_LAUNCH_TO_PREPARE_BLT=PASS M1_REACHABLE=no")
    else:
        through_discover = route(
            modules, prefix + names, {"device_open": "+0x18]", "CopyJob::preflight": ""},
            {*prepare, "CopyJob::prepareInternal", "NativeGpuMmio::chooseWindow"})
    leaf = symbol(modules[0], names[-1][1])
    with_descendants = through_discover - modules[0][leaf]["frame"] + chain_size(modules[0], leaf)
    print(f"  open_to_discover_path={through_discover} bytes")
    print(f"  discover_with_internal_callees={with_descendants} bytes")
    check_limit("device_open -> discover", with_descendants)
    print("SCOPE=.text reachable RSP changes, local PLT/GOT and explicit callback routes; "
          "other indirect callees, imports, resolver, entry and interrupt frames excluded; "
          "VT-d predecessor walk bounded to four levels")
    print("NATIVE_BCS0_STACK_AUDIT=PASS")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1]))
    except Exception as error:
        print(f"NATIVE_BCS0_STACK_AUDIT=FAIL: {error}", file=sys.stderr)
        sys.exit(2)
