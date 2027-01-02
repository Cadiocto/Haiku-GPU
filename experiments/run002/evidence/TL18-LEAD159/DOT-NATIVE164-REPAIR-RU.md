# TL18 · Native №164 — контроль оптимизированного ELF

2027-01-02, parent 12fed3e9632b076fcccb3a92ce862ea0318fa398.

[Run 53290127527](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53290127527), job165032443558 FAILURE in retained desktop stage, Live skipped. Actual compiler linked RAM pair, app_server.control, n150_desktop_run.control, n150_suite_report.control successfully; subsequent static checker stopped at `missing RAM panel ioctl _StopRamPanel`. This is not a reported C++ compilation error; original CI FAIL remains recorded.

[Artifact 18462489551](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53290127527/artifacts/18462489551) ZIP 26,955,830 bytes SHA-256 `1b05a0a9b277829989389cd753931636655214af7295481a947eba6455b207c6`. Original ZIP independently SHA/CRC checked; source 12fed3e, upstream 1bc93..., 101 output records/16 manifests, 328 Direct source, 2 RAM pair/18 RAM data/17 BUILD records PASS. All 36 staged app_server records match expected source changes: only AHW.cpp/h changed vs native163. Host RAM control 17 including foreign zero requests and selected query failure PASS in actual CI. Direct runtime PASS, system symbols deferred to ISO. CPU48 [artifact 18461893832](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53290127483/artifacts/18461893832) SHA-256 f4a20da1d1f33c1daaedf8afa53c7a28b4f69028ee20ff6f2b80001b755742a3, 21 checksums PASS, llvmpipe/CPU only.

## Actual failing ELF and fix

app_server.control SHA-256 `43c6cc62441b0d767a7aa2d3c8c217a5c18d805b2ac6ca9938a2d0d6497f6ade`. Native GCC split selected-panel code into AccelerantHWInterface::_StopRamPanel() [clone .part.0]. Exact symbols and edges in objdump:
- `0x1025b0 _StopRamPanel()` tests the selected byte and tail-jumps at 0x1025bb to 0x102400 (its own .part.0).
- `0x102502` in the same bound clone calls `__ioctl@plt`; `0x10254f` calls `_ResumeRamPanel`.
- `VerifyDesktopComposition` at 0x103966 calls the wrapper. `StopDesktopSubmissions` at 0x102676 calls the same clone after its selection guard.

The old verifier inspected only the wrapper. New strict verifier follows exactly one direct call/jmp to that same method's uniquely addressed .part.N label, then still requires **both** original mandatory edges in one body. No search of unrelated or unused clones, no removal of a required call. Legacy checker unchanged. No target code, kernel, DMA, GPU checks or RC2 modified.

## Verification

- `python3 -B tests/run002-verified-compositor/elf-part.py`: direct=1 refused=9 (missing/duplicate edge, wrong opcode/address/name/method, offset label, ambiguous/mismatched label), mandatory in native CI.
- Exact failed native164 app_server.control now `RAM_STOP_SPLIT=BOUND_SAME_METHOD`, `RAM_PANEL_ELF=PASS START=LINKED PROBE=LINKED STOP=LINKED CPU_RETURN=LINKED EXECUTED=0`, original compositor/frame/window edges PASS.
- Exact native163 unsplit RAM control and legacy native163 app_server replay PASS. Exact native164 client/server verify-desktop-run.py PASS. All these are static, not hardware execution.
- Bash syntax and git diff --check PASS.

Next one serial full RAM Live build with the same target source and strict corrected verifier. No ISO was built by №164; actual QEMU screen/panel route and physical acceleration remain unverified. Keep RC2, rotation and the foreign strict NOT_RUN gate.
