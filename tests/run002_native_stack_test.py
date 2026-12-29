#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Linux host regression tests. Disassemble the test ELF, never load it."""
import contextlib
import io
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

import run002_native_stack as audit


def graph(lines):
    """Instructions in binutils Intel syntax, one per mock address."""
    text = "Disassembly of section .text:\n0000 <fixture>:\n"
    text += "".join(f" {i:x}: {ins}\n" for i, ins in enumerate(lines))
    labels, groups, slots = audit.parse(text)
    return audit.analyse(0, groups[0], labels, slots, {}, None)


class NativeStack(unittest.TestCase):
    def test_joined_kernel_modules(self):
        prefix = b"generic/n150_offscreen_review/render_service/v"
        marker = prefix + b"3\0"
        with tempfile.TemporaryDirectory() as work:
            review, driver = (Path(work) / name for name in (audit.NAMES[0], "n150_render"))
            review.write_bytes(b"control")
            self.assertEqual(audit.kernel_targets(work), audit.NAMES)
            review.write_bytes(marker)
            with self.assertRaises(ValueError):
                audit.kernel_targets(work)
            driver.write_bytes(marker)
            self.assertEqual(audit.kernel_targets(work), audit.NAMES + ("n150_render",))
            for file in (driver, review):
                for bad in (b"", prefix + b"30\0", marker + prefix + b"2\0", prefix + b"4\0"):
                    file.write_bytes(bad)
                    with self.assertRaises(ValueError):
                        audit.kernel_targets(work)
                    file.write_bytes(marker)

    def test_desktop_service_pair(self):
        prefix = b"generic/n150_offscreen_review/render_service/v"
        with tempfile.TemporaryDirectory() as work:
            review, driver = (Path(work) / name for name in (audit.NAMES[0], "n150_render"))
            for left,right in [(7,7),(6,6),(6,7),(7,6),(5,5),(7,3),(3,7),(7,70),(4,7)]:
                review.write_bytes(prefix+str(left).encode()+b"\0")
                driver.write_bytes(prefix+str(right).encode()+b"\0")
                if left==right==7:
                    self.assertIn('n150_render',audit.kernel_targets(work))
                else:
                    with self.assertRaises(ValueError):
                        audit.kernel_targets(work)

    def test_both_private_endpoints(self):
        # Pin the endpoints independently, and also exercise the production
        # declarations. Matching stale versions in two tests must not pass.
        kernel = Path(__file__).resolve().parents[1] / "experiments/run002/kernel"
        def declaration(header, name):
            prefix = '#define ' + name + ' "'
            value, = [line[len(prefix):-1] for line in (kernel / header).read_text().splitlines()
                      if line.startswith(prefix) and line.endswith('"')]
            return value.encode("ascii") + b"\0"
        provider = declaration("CandidatePlatformContract.h", "RENKU_N150_PLATFORM_CONTRACT")
        profile = declaration("CandidateBootProfile.h", "RENKU_N150_BOOT_PROFILE")
        self.assertEqual(provider, audit.PLATFORM + b"9\0")
        self.assertEqual(profile, audit.PROFILE + b"8\0")
        audit.private_versions(provider + profile, provider)
        for index, value in enumerate((provider, profile, provider)):
            previous = value[:-2] + bytes([value[-2] - 1, 0])
            for bad in (b"", value[:-2] + b"4\0", value + value[:-2] + b"4\0",
                        value[:-1] + b"0\0", value[:-1], previous, value + previous,
                        previous + value, value + value[:-1]):
                with self.subTest(index=index, bad=bad), self.assertRaises(ValueError):
                    parts = [provider, profile, provider]
                    parts[index] = bad
                    audit.private_versions(parts[0] + parts[1], parts[2])

    def test_capture_and_seal_edges(self):
        park = "(anonymous namespace)::park(void*, unsigned long, n150_copy::ParkPurpose, n150_copy::BcsReturn const*)"
        targets = ["n150_copy::NativeEnginePark::" + x + "(unsigned long)"
                   for x in ("saveOriginal", "sealReturn")]
        calls = [(n, symbol, 8, False, "local") for n, symbol in enumerate(targets)]
        graph = {name: {} for name in targets}
        graph[park] = {"calls": calls}
        self.assertEqual(audit.preimage_edges(graph), [("saveOriginal", 0), ("sealReturn", 1)])
        for i in range(2):
            for bad in (calls[i:i+1], calls + [calls[i]]):
                graph[park] = {"calls": bad}
                with self.assertRaises(ValueError):
                    audit.preimage_edges(graph)

    def test_return_abi(self):
        review = {"n150_copy::" + name: {} for name in (
            "NativeGpuMmio::returnProof(unsigned long, n150_copy::BcsReturn&)",
            "NativeGpuMmio::confirmPark(n150_copy::BcsReturn const&)",
            "NativeGpuMmio::returnStopped() const",
            "NativeTranslatedDma::beginReturn(n150_copy::BcsReturn const&)",
            "NativeTranslatedDma::returnHeld(unsigned long)")}
        park = "n150_copy::NativeEnginePark::begin(int, n150_copy::BcsReturn const*)"
        self.assertEqual(len(audit.return_entries(review, {park: {}})), 6)
        for missing in review:
            with self.assertRaises(ValueError):
                audit.return_entries(set(review) - {missing}, {park: {}})
        for wrong in ("", "n150_copy::NativeEnginePark::begin(int)",
                      park.replace("const*", "*")):
            with self.assertRaises(ValueError):
                audit.return_entries(review, {wrong: {}})

    def test_signed(self):
        for text, value in (("ffffffffffffff80", -128), ("ffffff80", -128),
                            ("00000080", 128), ("80", 128)):
            self.assertEqual(audit.signed_hex(text), value)
        f = graph(["add rsp,0xffffffffffffff80", "sub rsp,0xffffffffffffff80", "ret"])
        self.assertEqual(f["frame"], 128)

    def test_cfg(self):
        # The second branch executes with the original 8-byte frame,
        # even though its predecessor in the listing returned earlier.
        f = graph(["push rbp", "mov rbp,rsp", "je 5", "leave", "ret",
                   "sub rsp,0x100", "leave", "ret", "sub rsp,0x8000"])
        self.assertEqual(f["frame"], 264)
        self.assertEqual(f["depths"][6], 264)
        self.assertNotIn(8, f["depths"])

    def test_join(self):
        f = graph(["push rbp", "mov rbp,rsp", "jne 4", "jmp 4", "jne 2", "leave", "ret"])
        self.assertEqual(f["frame"], 8)
        with self.assertRaisesRegex(ValueError, "conflicting"):
            graph(["je 2", "push rcx", "jmp 0"])

    def test_drain_files_stack_guard(self):
        # Build 138. With -fstack-protector-strong GCC passes the
        # address of a stack local in RBP only for a nonempty list.
        # Both paths reach the canary check at RSP depth 40.
        lines = ["push rbp", "push rbx", "sub rsp,0x18", "test rbx,rbx",
                 "je 9", "mov rbp,rsp", "mov rdi,rbp", "call 100", "jne 6",
                 "mov rax,QWORD PTR [rsp+0x8]", "sub rax,QWORD PTR fs:0x28",
                 "jne 10", "add rsp,0x18", "pop rbx", "pop rbp", "ret",
                 "call 80"]
        code = {i: (*ins.partition(" ")[::2], None) for i, ins in enumerate(lines)}
        guard = "__stack_chk_fail@GLIBC_2.4"
        result = audit.analyse(0, code, {0: "drain", 256: "retire"}, {128: 512},
                               {512: (0, guard)}, None)
        self.assertEqual((result["frame"], result["depths"][9]), (40, 40))
        self.assertEqual(result["calls"], [(7, "retire", 40, False, "direct")])
        self.assertEqual((result["outbound"], result["imports"]), (48, 1))
        self.assertEqual(result["external"], {guard})
        self.assertEqual(set(result["depths"]), set(range(len(lines))))

    def test_ambiguous_frame_pointer(self):
        # Visit the path with known RBP first. Rechecking must reach
        # restores beyond the join, through calls and conditional edges.
        prefix = ["push rbp", "je 3", "mov rbp,rsp", "call rdi", "jne 5"]
        result = graph(prefix + ["mov rbp,rsp", "leave", "ret"])
        self.assertEqual(result["indirect"], [(3, 8, False, "rdi")])
        for tail, reason in [
                (["leave", "ret"], "leave"),
                (["mov rsp,rbp", "pop rbp", "ret"], "restore"),
                (["lea rsp,[rbp]", "pop rbp", "ret"], "offset"),
                (["and rsp,0xffffffffffffffe0", "leave", "ret"], "alignment"),
                (["jmp rax"], "unresolved"),
                (["je 77", "pop rbp", "ret"], "live frame")]:
            with self.subTest(tail=tail), self.assertRaisesRegex(ValueError, reason):
                graph(prefix + tail)
        # Different known bases must not pick either incoming fact.
        with self.assertRaisesRegex(ValueError, "leave"):
            graph(["push rbp", "mov rbp,rsp", "push rbx", "je 5",
                   "mov rbp,rsp", "call rcx", "leave", "pop rbx", "ret"])
        with self.assertRaisesRegex(ValueError, "conflicting"):
            graph(["push rbp", "je 4", "mov rbp,rsp", "push rbx",
                   "leave", "ret"])

    def test_join_before_switch(self):
        # Revisit both the direct edge and the entire bounded dispatch,
        # without counting a second call or a second switch at the same PC.
        lines = ["push rbp", "je 3", "mov rbp,rsp", "call 100",
                 "cmp ecx,0x1", "ja b", "lea rdx,[rip+0x100]",
                 "movsxd rax,DWORD PTR [rdx+rcx*4]", "add rax,rdx",
                 "jmp rax", "nop", "pop rbp", "ret"]
        code = {i: (*ins.partition(" ")[::2], 512 if i == 6 else None)
                for i, ins in enumerate(lines)}

        def check(target=10):
            def words(address, count):
                self.assertEqual((address, count), (512, 2))
                return [target-512, 11-512]
            return audit.analyse(0, code, {0: "caller", 256: "local"}, {}, {}, words)
        result = check()
        self.assertEqual(result["switches"], 1)
        self.assertEqual(result["calls"], [(3, "local", 8, False, "direct")])
        with self.assertRaisesRegex(ValueError, "bad branch target"):
            check(13)
        code[10] = ("mov", "rsp,rbp", None)
        with self.assertRaisesRegex(ValueError, "restore"):
            check()

    def test_restore(self):
        f = graph(["push rbp", "mov rbp,rsp", "push rbx", "sub rsp,0x50",
                   "lea rsp,[rbp-0x8]", "pop rbx", "pop rbp", "ret"])
        self.assertEqual(f["frame"], 96)
        f = graph(["push rbp", "mov rbp,rsp", "and rsp,0xffffffffffffffe0",
                   "sub rsp,0x20", "mov rsp,rbp", "pop rbp", "ret"])
        self.assertEqual(f["frame"], 8 + 31 + 32)

    def test_stack_protector_no_return(self):
        # objdump on an Ubuntu-style hardened host DSO. The last call
        # terminates only this path. Padding has no implied return.
        symbol = "__stack_chk_fail@GLIBC_2.4"
        for plt in (True, False):
            last = ("call", "80 <__stack_chk_fail@plt>", None) if plt else (
                "call", "QWORD PTR [rip+0x100]", 512)
            code = {0: ("push", "rbp", None), 1: ("jne", "4", None),
                    2: ("pop", "rbp", None), 3: ("ret", "", None),
                    4: last, 5: ("nop", "", None)}
            def check(sym=symbol, target=0):
                return audit.analyse(0, code, {0: "caller", 300: "local"},
                                     {128: 512}, {512: (target, sym)}, None)
            f = check()
            self.assertEqual((f["frame"], f["outbound"], f["imports"]), (8, 16, 1))
            self.assertEqual(f["external"], {symbol})
            self.assertEqual(set(f["depths"]), set(range(5)))
            for other in ("returning", "__stack_chk_fail", symbol+"0", "alias_"+symbol):
                with self.assertRaisesRegex(ValueError, "fall-through"):
                    check(other)
            with self.assertRaisesRegex(ValueError, "fall-through"):
                check(target=300)
            code[1] = ("jne", "5", None)
            with self.assertRaisesRegex(ValueError, "fall-through"):
                check()

    def test_reject(self):
        for i in ("mov rsp,rax", "add rsp,rdx", "sub rsp,rcx",
                  "lea rsp,[rbp-0x8]", "and rsp,0xff", "pop rdi", "pop rsp",
                  "inc rsp", "jmp 7", "leave", "mov esp,eax", "enter 0x80,0x0",
                  "push rbx", "xchg rax,rsp"):
            with self.subTest(op=i), self.assertRaises(ValueError):
                graph([i, "ret"])
        with self.assertRaisesRegex(ValueError, "unresolved"):
            graph(["push rbx", "jmp rax"])
        with self.assertRaisesRegex(ValueError, "unrecognised"):
            graph(["add rax,rdx", "jmp rax"])

    def test_dispatch_and_indirect_push(self):
        code = {
            0: ("cmp", "ecx,0x2", None), 1: ("ja", "9", None),
            2: ("lea", "rdx,[rip+0x100]", 0x200),
            3: ("movsxd", "rax,DWORD PTR [rdx+rcx*4]", None),
            4: ("add", "rax,rdx", None), 5: ("jmp", "rax", None),
        }
        before = {i: i-1 for i in range(1, len(code))}

        def targets(_, count):
            self.assertEqual(count, 3)
            return [-1, -2, -3]
        self.assertEqual(audit.switch_targets(code, before, 5, "rax", targets), [511, 510, 509])
        code[0] = ("cmp", "eax,0x2", None)
        with self.assertRaisesRegex(ValueError, "unbounded"):
            audit.switch_targets(code, before, 5, "rax", targets)
        f = graph(["push rbp", "call rax", "pop rbp", "ret"])
        self.assertEqual(f["frame"], 8)
        self.assertEqual(audit.chain_size({"fixture": f}, "fixture"), 16)

    def test_tl18_wide_switches(self):
        # Build 130 n150_offscreen_review, NativeVcsPicture (0x3bf9b)
        # and AvcIdrQueue (0x3c6f0). Keep widths, displacements and order.
        suffix = [
            ("lea", "rsi,[rip+0x100]", 512),
            ("movsxd", "rdx,DWORD PTR [rsi+rdx*4]", None),
            ("add", "rdx,rsi", None), ("jmp", "rdx", None),
        ]
        direct = [("cmp", "rdx,0x5", None), ("ja", "100", None)]
        reload = [
            ("cmp", "QWORD PTR [rdx+0x778],0x5", None),
            ("mov", "r8d,DWORD PTR [rdx+0x784]", None),
            ("ja", "100", None), ("mov", "rdx,QWORD PTR [rdx+0x778]", None),
        ]

        def dispatch(prefix):
            def words(addr, count):
                self.assertEqual((addr, count), (512, 6))
                return range(-6, 0)
            code = dict(enumerate(prefix + suffix))
            before = {i: i-1 for i in range(1, len(code))}
            return audit.switch_targets(code, before, len(code)-1, "rdx", words)

        for prefix in (direct, reload):
            self.assertEqual(dispatch(prefix), list(range(506, 512)))
        for prefix, i, op, args in (
                (direct, 0, "cmp", "rcx,0x5"),
                (direct, 1, "jb", "100"),
                (reload, 0, "cmp", "QWORD PTR [rdx+0x780],0x5"),
                (reload, 0, "cmp", "DWORD PTR [rdx+0x778],0x5"),
                (reload, 1, "mov", "edx,DWORD PTR [rdx+0x784]"),
                (reload, 1, "add", "r8d,DWORD PTR [rdx+0x784]"),
                (reload, 1, "mov", "DWORD PTR [rdx+0x778],r8d"),
                (reload, 2, "jbe", "100"),
                (reload, 3, "mov", "rdx,QWORD PTR [rcx+0x778]")):
            with self.subTest(op=op, args=args), self.assertRaisesRegex(ValueError, "unbounded"):
                dispatch(prefix[:i] + [(op, args, None)] + prefix[i+1:])

    def test_cold_and_duplicate_symbols(self):
        text = """
Disassembly of section .text:
0001 <worker [clone .cold]>:
 1: push rbx
 2: pop rbx
 3: jmp a <worker+0x3>
0007 <worker>:
 7: push rbp
 8: jne 1 <worker [clone .cold]>
 9: nop
 a: pop rbp
 b: ret
000c <local>:
 c: ret
000d <local>:
 d: ret
"""
        labels, groups, slots = audit.parse(text)
        self.assertEqual(len(set(labels.values())), 3)
        f = audit.analyse(7, groups[7], labels, slots, {}, None)
        self.assertEqual(f["frame"], 16)

    def test_limits_and_recursion(self):
        audit.check_limit("frame", 4096, audit.FRAME_LIMIT)
        audit.check_limit("chain", 12288)
        with self.assertRaises(ValueError):
            audit.check_limit("chain", 12289)
        with self.assertRaises(ValueError):
            audit.check_limit("frame", 4097, audit.FRAME_LIMIT)
        funcs = {"root": {"frame": 32, "calls": [(10, "root", 32, False, "direct")]}}
        with self.assertRaisesRegex(ValueError, "recursive"):
            audit.chain_sizes(funcs)
        walk = {audit.WALK: {"frame": 32, "calls": [(10, audit.WALK, 32, False, "direct")]}}
        self.assertEqual(audit.chain_size(walk, audit.WALK), 32*4 + 8*3)

    def test_route_wrapper(self):
        names = [(0, "root"), (0, "helper"), (0, "leaf")]
        mod = {"root()": {"calls": [(1, "leaf()", 48, False, "direct")]},
               "leaf()": {"frame": 32}}
        with contextlib.redirect_stdout(io.StringIO()) as out:
            self.assertEqual(audit.route([mod], names, {}, {"helper"}), 88)
            self.assertIn("no_separate_frame=helper", out.getvalue())
            mod["helper()"] = {"calls": [(3, "leaf()", 64, False, "plt")]}
            mod["root()"]["calls"].append((2, "helper()", 24, False, "direct"))
            self.assertEqual(audit.route([mod], names, {}, {"helper"}), 136)
            mod["root()"]["calls"].clear()
            with self.assertRaisesRegex(ValueError, "missing stack route"):
                audit.route([mod], names, {}, {"helper"})
            with self.assertRaisesRegex(ValueError, "mandatory"):
                audit.route([mod], names, {"helper": ""}, {"helper"})
            with self.assertRaisesRegex(ValueError, "mandatory"):
                audit.route([mod], names, {}, {"leaf"})

    def test_elf(self):
        # A local edge via PLT, a tail transfer, an import and a bounded
        # switch dispatch to three executable blocks. Deepest local use is
        # on the branch that returns without calling another function.
        source = """
.text
.globl root, subordinate, tail, select_case, got_leaf, got_caller
.type root, @function
root:
    push %rbp
    mov %rsp,%rbp
    test %edi,%edi
    jnz .Lother
    call subordinate@PLT
    leave
    ret
.Lother:
    sub $128,%rsp
    leave
    ret
.type subordinate, @function
subordinate:
    sub $64,%rsp
    add $64,%rsp
    ret
.type tail, @function
tail:
    jmp subordinate@PLT
.type got_leaf, @function
got_leaf:
    push %rbp
    pop %rbp
    ret
.type got_caller, @function
got_caller:
    sub $8,%rsp
    call *got_leaf@GOTPCREL(%rip)
    add $8,%rsp
    ret
.type select_case, @function
select_case:
    cmp $2,%edi
    ja .Ldefault
    lea .Ltargets(%rip),%rdx
    movslq (%rdx,%rdi,4),%rax
    add %rdx,%rax
    jmp *%rax
.Lbig:
    sub $192,%rsp
    add $192,%rsp
    ret
.Lsmall:
    jmp subordinate@PLT
.Ldefault:
    ret
.Lexternal:
    jmp imported@PLT
.section .rodata
.Ltargets:
    .long .Lsmall-.Ltargets,.Lbig-.Ltargets,.Lexternal-.Ltargets
.section .note.GNU-stack,"",@progbits
"""
        with tempfile.TemporaryDirectory() as w:
            p = Path(w) / "fixture.so"
            subprocess.run(["gcc", "-m64", "-nostdlib", "-shared", "-x", "assembler",
                            "-", "-o", p], input=source, text=True, check=True)
            data = audit.inspect(p)
        root = data["root"]
        self.assertEqual(len(root["calls"]), 1)
        self.assertEqual(root["calls"][0][1:], ("subordinate", 8, False, "plt"))
        self.assertEqual(root["frame"], 136)
        self.assertEqual(audit.chain_size(data, "root"), 136)
        self.assertEqual(audit.chain_size(data, "tail"), 64)
        self.assertEqual(data["got_caller"]["calls"][0][1:], ("got_leaf", 8, False, "got"))
        self.assertEqual(audit.chain_size(data, "got_caller"), 24)
        self.assertEqual(data["select_case"]["switches"], 1)
        self.assertEqual(data["select_case"]["imports"], 1)
        self.assertEqual(data["select_case"]["external"], {"imported"})
        self.assertEqual(data["select_case"]["frame"], 192)
        self.assertEqual(audit.chain_size(data, "select_case"), 192)


if __name__ == "__main__":
    if not __debug__:
        sys.exit("run without -O")
    unittest.main(verbosity=2)
