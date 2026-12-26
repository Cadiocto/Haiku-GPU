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

### ISO #103 results

The static checks passed on all seven extracted ELFs from the ISO. On this build the kernel inlines the complete grant comparison separately in map, control and detach. The MMIO invalidation routine selects distinct shadow checks for installed and restored PTEs. The checker follows both branches to the neighbour callback, checks the fault latch on rejection and verifies that the fallback flush is unreachable from the callback. The platform handoff uses a mixture of vector and scalar moves.

The instruction deletion suite rejected every mutation across 27 functions. Sites are deduplicated by ELF, function and instruction address. The same instruction can appear under multiple labels in the detailed output.

| ELF | Distinct GGTT instruction deletions rejected |
|---|---:|
| kernel_x86_64 | 653 |
| n150_offscreen_review | 596 |
| n150_platform_46d4_contract | 207 |
| n150_display_owner | 23 |
| Total | 1,479 |

Other negative tests rejected 19 table or relocation changes, 18 client ABI changes, 12 legacy boot items and 11 panel routing mutations. Across all categories the checker rejected 1,539 of 1,539 mutations. These tests substitute decoded instructions or values in memory. All source ELF files remain unchanged.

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

## TL10 return and clock checks

The #103 build inlines both calls to held(true) in NativeEnginePark::finish.
The 86 selected instructions for those loops, the saved STOP and the original
mode are included in the platform count above. They cover the mask tests,
quiescent(i,true), safety checks, mode guards, posted reads and refusal exits.
The 34 direct, PLT and indirect sites in return-proof.py are a separate audit.
Slot offsets alone cannot establish the callback identity at runtime.

The old argument table was a starting point for the #103 disassembly review.
The optional remap.py in the handoff produces a partial candidate table only.
The authoritative replay reads arguments.tsv. The session pointer increment
is 0x4938. The queue checks the entry floor at +0xd0 and deadline at +0xc0.
In the busy branch 0x2a45f compares the supplied entry time with the floor.
The sbb, and 8, add 2 sequence converts an unsigned borrow to 10 (lost),
otherwise 2 (busy). No pointer on this route selects 2 directly. The ordinary
poll uses r15 for the job and r12 for the now sample. Regressions or equality
with the deadline reach 0x2a640. The launch computes deadline = start + 90000
microseconds. The table pins 108 sites including 6 call edges. The register
and branch checks are specific to this build, not a measured delay.
