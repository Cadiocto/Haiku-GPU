# CP36 native RUN002 build evidence — Run #24

Date: 21 December 2026  
Repository: Cadiocto/Haiku-GPU  
Branch: fix/intel-extreme-n150  
Built source SHA: cfa9d6262ca5071b6479d209fc1af61c6925da2e  
RenkuOS source SHA: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d  
Pinned cross-compiler image: ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767  
GitHub Actions Run ID: 50750119798  
Run number: 24  
Job: driver  
Run URL: https://github.com/Cadiocto/Haiku-GPU/actions/runs/50750119798

## Qualification result

- CP36 host qualification: PASS; exit code 0.
- CP35 baseline replay: PASS; exit code 0.
- Native x86_64 build: PASS.
- Eight required outputs: 8/8 ELF64 x86-64.
- Required symbol checks: PASS.
- Module IDs and SONAME checks: PASS.
- Required dynamic dependency checks: PASS.
- Artifact checksum verification: PASS; 69/69 internal manifest entries.

Run #23 (50748847915, built source SHA 576ef2a35ce68816ff070a0e1133ae05247698a8) was the first successful complete CP36 native build. Run #24 repeats host qualification, CP35 replay, native compilation, ELF/symbol/dependency verification and artifact publication against the final CP36 evidence/source SHA cfa9d6262ca5071b6479d209fc1af61c6925da2e. The Run #23 record remains preserved in CP36-NATIVE-RUN23.md.

## Eight native outputs

All eight outputs were checked as ELF64, little-endian, x86-64, ET_DYN shared objects. Sizes and hashes below are the independently checked artifact contents.

| Output | Bytes | SHA-256 |
|---|---:|---|
| intel_extreme | 64,923 | 4fbeb22eb915e263711c11ac7942e1b7b370df7025e0827453f6738fcae4aa61 |
| intel_extreme.accelerant | 245,099 | 6ba2e02dde047ccac5dee55b73acf85a7b796a5b412feba6409b74a4f2d095f7 |
| intel_extreme_n150.accelerant | 13,083 | 6f279a1acce635da39331988c823aee0a705e9792f02d3ee63207db784820ef4 |
| n150_offscreen_review | 189,011 | d87a19d092a57f5f2c59216e26bcd89bfc303da1faff9176ffa66fd33499b576 |
| n150_run002 | 14,243 | 0ab76d6569862b28c875391773a2fa4b1fde3a91fa28f347650226b69afa1a1c |
| n150_platform_46d4_contract | 36,835 | c91092f8eab4a892fbfdf47b8ad9ba7a6be44a256eaefb8f5c65270ab20a1849 |
| n150_display_owner | 18,843 | ce1752173ede204cbf73b898780d86024f9d81516965e5a3313be05876df0b53 |
| n150-candidate-report | 20,899 | 96b87b87edf75b231f45e5b6d7381347e66661fb2d24358404adcd788341e5db |

## RUN002 report driver checks

The actual n150_run002 output is at:

`generated/objects/haiku/x86_64/release/add-ons/kernel/generic/n150_offscreen_review/n150_run002`

Direct inspection of the artifact verified:
- ELF64; little-endian; ET_DYN; x86-64.
- SONAME: `n150_run002`.
- NEEDED: `objects/haiku/x86_64/release/system/kernel/kernel.so`.
- Defined GLOBAL symbols: `api_version`, `init_hardware`, `init_driver`, `uninit_driver`, `publish_devices`, `find_device`.
- Published device name string: `misc/n150_run002`.

The other module IDs are:
- `generic/n150_offscreen_review/v5`
- `generic/n150_platform_46d4_contract/v2`
- `generic/n150_display_owner/v4`

Dynamic dependencies from the artifact's per-output readelf reports:
- `intel_extreme`, `n150_offscreen_review`, `n150_run002`, `n150_platform_46d4_contract`, `n150_display_owner`: built `kernel.so`.
- Both accelerants: `libbe.so`, `libroot.so`, `libgcc_s.so.1`.
- `n150-candidate-report`: `libroot.so`, `libgcc_s.so.1`.

## Artifact verification

- Name: `renku-n150-24`
- Artifact ID: `17415249807`
- ZIP size: `483803` bytes
- GitHub Actions digest / locally recomputed ZIP SHA-256: `5eebbb8b80e9e412b4afe69cc3fba49cc92d4d9110c3f96ef483dee87f2be526`
- ZIP entries: 70 files
- `SHA256SUMS`: 69 entries; independent `sha256sum -c`: 69/69 PASS.
- `BUILD.txt` source SHA, RenkuOS SHA, Run ID and run number match this record.
- `CP36-HOST-TEST-STATUS.txt`: exit 0.
- `CP35-BASELINE-STATUS.txt`: exit 0 and `CP35_BASELINE_REPLAY=PASS`.
- `NATIVE-OUTPUT-INVENTORY.txt`: `NATIVE_TARGET_COUNT=8`, `NATIVE_ELF_ABI=ELF64_X86_64`, `NATIVE_SYMBOL_ABI=PASS`, `NATIVE_DEPENDENCIES=PASS`.

The immutable reference ZIP supplied with the CP37 order was not modified and was not used as a source tree.

## Boundary

CP36 host/replay/native-build/artifact qualification is ACCEPTED for Run #24 and built source SHA cfa9d6262ca5071b6479d209fc1af61c6925da2e. RUN002 hardware qualification remains OPEN. R17 hardware acceptance remains FAILED. These results do not prove physical driver attach/load, BCS0 submission or retirement, display takeover, GPU acceleration, 3D, Iris/Mesa or hardware video decode. No Live ISO, QEMU, installation, firmware operation or physical test was run. RC2, installed RenkuOS and main remain untouched.
