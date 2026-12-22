# CP37-D · Run #19 Double Fault — independent patch integration

**Base:** `43a09ab4df7f9adf9d76eacb4461dc249a09bc44`  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`  
**Disposition:** Run #19 failed; R17 and Run #19 must not be repeated.

## Root cause

The physical KDL stack identifies thread `n150-report`, CPU 1, vector 8, with the path `open → openProbe → probe`. The Run #19 `n150_offscreen_review` ELF disassembly at `probe+0x5e` writes below the usable kernel stack into its guard page. The usable stack is 16,384 bytes. The old GCC stack-usage report measured a 18,368-byte frame for `probe()`.

The diagnostic `probe()` constructed a local `CopyJob` only to call `CopyJob::preflight`. The object is 17,392 bytes and contains `PinnedCopyMemory` with two 8,192-byte reference buffers. The diagnostic platform deliberately had no submit, reserve, DMA, visibility or write callbacks.

## Fix

Both `Run002Module.cpp` and `Run002Module.bcs0.cpp` now call the same `probePlatform(snapshot)` directly. This preserves the preflight refusal semantics: `CopyJob::preflight` first zeroed the `JobProof`, returned any non-Ready inspection result unchanged, and on the exceptional Ready result rejected the empty lease as `UnsupportedDevice`. The new code explicitly maps Ready to the same refusal and keeps `submissionEnabled=0`.

A GCC `-Wframe-larger-than=4096` compile-time guard is applied to both translation units. No candidate exercise start, display publisher, DMA, GPU submit path, report ABI, RC2 or firmware interface is changed.

## Existing CandidateBootExercise launch

The candidate exercise is already started once through `DisplayPublisher.inc::openOwnedPanel()` after successful display attach. The read-only capture script invokes only `n150-report` and `n150-candidate-report`. This patch adds no second start path.

## Validation plan wired into CI

- Host source-contract test for the two diagnostic clients, common read-only device path, preserved `probePlatform` refusal mapping, and exactly one existing `start_once()`.
- Native ELF audit integrated into the BCS0 native-output verification. It checks all five native kernel modules for fixed frames above 4 KiB and estimates the direct in-module call chain rooted at `probe()`, with a 4 KiB stack reserve.
- Native host suite remains the existing CP37-D BCS0 qualification suite. Native build, output inventory, stack audit and unbooted ISO generation are executed sequentially by GitHub Actions.

This document is updated after the Actions evidence has been independently inspected. Native ELF and ISO qualification are not physical hardware acceptance.
