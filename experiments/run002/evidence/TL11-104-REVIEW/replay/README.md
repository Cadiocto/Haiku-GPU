# GGTT v4 boot chain inspection

This standalone adaptation of the TL09-102 static checks reads unpacked x86-64 ELF files using Python 3 and GNU nm, readelf and objdump. It prints each ELF SHA-256 digest and selected instruction addresses. It never runs the target kernel or modules.

## Actual artifacts

Pass the directory containing these seven regular files from the same build.

- kernel_x86_64
- n150_offscreen_review
- n150_platform_46d4_contract
- n150_display_owner
- intel_extreme_n150_candidate
- n150_run002
- n150-candidate-report

```sh
python3 -B boot-edges.py "$unpacked"
python3 -B test-boot-edges.py "$unpacked"
```

Check the process exit code and the final BOOT_EDGES and BOOT_EDGES_NEGATIVE verdicts. The checker expects symbols and compiler-specific sequences. If a sequence differs, inspect the disassembly and surrounding control flow before adapting the checker. Bind the input digests to the ISO extraction separately.

### ISO #104 results

The panel driver has two separate branches after the first SID lookup. Both
obtain the same exercise module. The failure branch cannot reach start_once.
Both must drop an acquired reference. Check the two 16-byte reads, the 43-byte
comparison, the caller's saved module pointer, the callback slot, the trace
and the single release. The report driver uses a seven-entry switch. The
session ioctl remains 24 bytes. Submission v1 uses a separate 160-byte read.

The deletion tests cover 1479 reachable GGTT instructions, 19 table changes,
18 client ABI changes, 12 legacy items and 16 panel routing mutations.
The launch and polling table in arguments.tsv checks 116 sites and six
edges on the build's native ABI. There are separate controls for the
submission and return paths.

## Host preparation

The optional host fixture uses GCC 14.2, GNU binutils 2.44 and selected source files with host kernel declarations and stand-ins. It needs a fresh output directory and a checkout with the run002 sources. From this directory use

```sh
bash host-fixture.sh ../repo ../fixture-v4-new
python3 -B boot-edges.py --host-fixture ../fixture-v4-new
python3 -B test-boot-edges.py --host-fixture ../fixture-v4-new
```

The fixture contains incomplete ELFs with unresolved external dependencies. Never execute them. The host verdict excludes EFI handoff, session generation, panel open, exercise routing, report and ioctl checks. Full mode rejects the fixture. The initial host run passed checks at 775 distinct instruction sites. In-memory negative tests rejected 775 deleted instructions, 19 service and callback table changes, 18 client version and length changes, and 12 legacy boot items. The mutation counts describe this compiler output only.

## Scope

The v4 checks inspect service publication, slot order, the boot-item lookup and the caller-side guards for bind, allocate, control, attach, detach and takeover. They check the six-slot window provider, platform contract v5 lookup, 15-slot translated handoff, callback addresses, engine-park guards and selected takeover arguments. The kernel checks cover ownership, layout, one-attempt admission, selected scan filters, clock sampling every 32 entries, mapping teardown, ticket issuance, and comparison of seven original PTEs and the scan data. Consumer checks inspect the forwarded deadline and remainder, the local clock floor, receipt fields and selected paths to map, claim and restoration.

The analysis checks emitted instruction patterns and selected control-flow relationships. It does not prove runtime module selection, indirect-call identity, successful publication, hardware state, successful takeover, actual time progression or PTE restoration. In particular, park ignores the takeover return value. The allocation path must independently check ownership. Stack depth and full PLT/GOT resolution need independent checks.

## Native #104 publication

The managed branch calls checkSubmission at 0x12380. The status and DMA
reads for the inlined firmware check are at 0x10131 and 0x10133. With the
write deadline enabled, the inline clock path calls system_time at 0x1249f,
rejects regressions and branches on unsigned less-than at 0x124fb. There
are two different MMIO stores at 0x123d1 for LOAD and 0x1245b for a word of
the descriptor. Only the LOAD path sets the extra attempt latch. The
descriptor readback reaches checkSq at 0x1248d. The posting read is at
0x123fc. The submission-proof and test-submission-proof scripts exercise
both emitted layouts (the optional host fixture has a single common store).
The native test changes 19 instruction sites in temporary copies. The
return checker also covers 34 sites inherited from TL10.

Evidence applies only to the pinned module. The local CFG paths and operand
checks are selected static checks. They do not prove which runtime branch
will run or the identity of indirect targets. Stack numbers exclude imports
and unresolved dynamic calls. No test executes the binary.
