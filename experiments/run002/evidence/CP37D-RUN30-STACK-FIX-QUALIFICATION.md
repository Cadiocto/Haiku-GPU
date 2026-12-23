# CP37-D Run #30 · probe stack fix native qualification

**Result: offline pipeline PASS; hardware acceptance NOT CLAIMED.**

## Source and run identity

- Repository: `Cadiocto/Haiku-GPU`
- Branch: `fix/intel-extreme-n150`
- Source SHA: `7ea6c699516664233b97e42d0661efaeecce3861`
- Pinned RenkuOS: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`
- [GitHub Actions Run #30](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51181277334), run ID `51181277334`; completed 2026-12-22 22:10:12Z; all stages 0–6 succeeded.

## Root-cause correction

The Run #19 KDL failure occurred in `n150-report → openProbe → probe`. The diagnostic `probe()` formerly placed a 17,392-byte `CopyJob` on a 16 KiB kernel stack. Both `Run002Module.cpp` and `Run002Module.bcs0.cpp` now call the same read-only `probePlatform(snapshot)` without creating that object. The Ready result retains the same final `UnsupportedDevice` refusal that the former zero-initialised empty `JobProof` produced; `submissionEnabled=0`. No GPU submit, DMA, ownership or firmware interface was added.

## Host regression evidence

GCC 13.3 `-fstack-usage` results:

| Translation unit | Old probe frame | Fixed probe frame |
|---|---:|---:|
| `Run002Module.bcs0.cpp` | 18,368 B | 2,752 B |
| `Run002Module.cpp` | 18,368 B | 2,752 B |

The old source was rejected by the 4 KiB compile-time guard in both translation units. The fixed module callbacks were exercised with three invalid-argument tests and six platform scenarios, each with Display Owner absent/present. Complete v5 report bytes, including CAP/ECAP fields, matched the pre-fix implementation in all scenarios. `RUN19_PROBE_STACK_REGRESSION=PASS`.

Both production diagnostic CLI entry points were executed against wrapped read-only POSIX device operations. Both opened `/dev/misc/n150_run002` with `O_RDONLY`, completed their read/ioctl paths and closed the descriptors. The source contract confirms both clients use the same device node and the same driver `openProbe`. The existing `DisplayPublisher` contains exactly one `CandidateBootExercise::start_once()`; no second exercise launch was added.

## Native ELF stack audit

The final Stage 5 audit used the actual native ELF64 x86_64 files produced by the pinned RenkuOS Jam build. The scanner follows signed x86-64 RSP adjustments, including SUB/ADD, PUSH/POP, RBP restoration, LEA and alignment.

| Native ELF | Functions | Maximum fixed frame |
|---|---:|---:|
| `n150_offscreen_review` | 388 | 2,824 B |
| `n150_run002` | 37 | 312 B |
| `n150_display_owner` | 42 | 1,288 B |
| `n150_platform_46d4_contract` | 75 | 1,288 B |
| `intel_extreme_n150_candidate` | 142 | 1,816 B |

The critical path measured:

- `probe()` frame: 2,824 B
- Direct in-module probe chain estimate: 3,080 B
- `openProbe()` frame: 56 B
- `openProbe → probe` estimate, including one indirect-call return address: 3,144 B
- Nominal usable kernel stack: 16,384 B
- Native audit: `NATIVE_BCS0_STACK_AUDIT=PASS`

Scope is intentionally explicit: external syscall caller frames, kernel imports and interrupt stack are excluded. This is measured in-ELF stack-pointer depth and a scoped call-path estimate, not a proof of total kernel stack consumption.

## Native build and package

- Native targets: 9, all ELF64 x86_64.
- RC2 baseline: `3/3_MATCHED`.
- RC2 accelerants: `2/2_IDENTICAL`.
- EFI boot partition `BOOTX64.EFI` matched the compiled loader.
- Native loader SHA-256: `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`.
- `STATIC_HPKG=PASS`, `EFI_ESP=PASS`, `LIVE_ISO_GENERATION=PASS`.

## Live artifact

- Artifact: `RenkuOS-N150-BCS0-Live-30`
- Artifact ID: `17597724393`
- [Download from GitHub Actions](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51181277334/artifacts/17597724393)
- ISO filename: `RenkuOS-N150-BCS0-Live.iso`
- ISO size: 323,813,376 bytes
- ISO SHA-256: `02a9e4255c8ad55e6dfc9dcbf7db58705503bde2b25709d0e3f122e97b2d3e9b`
- Uploaded ZIP SHA-256: `19c06fcf8bfd5eb3e66a0e55de5616167f1ed2e623aa6b2a18c5ff8c2dd628aa`
- Diagnostic artifact ID: `17597459741`.

The artifact ZIP was downloaded and extracted independently. The extracted ISO's SHA-256 exactly matched the packaged checksum.

## Disposition

`OFFLINE_BCS0_PIPELINE=PASS`. `ISO_BOOT=NOT_RUN`, `QEMU_OVMF=NOT_RUN`, `PHYSICAL_GPU=NOT_RUN`, `HARDWARE_ACCEPTANCE=NOT_CLAIMED`.

The ISO is prepared for separate owner-controlled hardware review. This run does not authorise a physical attempt. Do not repeat R17 or Run #19.
