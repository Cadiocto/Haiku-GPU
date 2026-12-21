# CP36 native RUN002 build evidence — Run #23

Date: 21 December 2026  
Repository: Cadiocto/Haiku-GPU  
Branch: fix/intel-extreme-n150  
Built source SHA: 576ef2a35ce68816ff070a0e1133ae05247698a8  
Parent SHA: d22e2f77bf598dccd0cf449eb410c21149da9937  
RenkuOS source SHA: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d  
Pinned cross-compiler image: ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767  
GitHub Actions run: 50748847915 (run number 23)  
Job: driver / 156600860173  
Run URL: https://github.com/Cadiocto/Haiku-GPU/actions/runs/50748847915

## Result

CP36 host qualification: PASS (exit code 0).  
CP35 baseline replay: PASS (exit code 0).  
Native x86_64 build: PASS.  
Eight required native outputs: 8/8 present and verified.  
Native ABI, required global symbols and dependency checks: PASS.  
Mock install/duplicate-install refusal/rollback/empty-tree workflow checks: PASS.

The host and replay records remain software/model qualification only. No Live ISO, QEMU, physical laptop, firmware, or GPU activity was performed by this run.

## Jam target resolution

The pinned RenkuOS KernelRules passes the KernelAddon target string unchanged. Its in-tree pty driver uses the gristed form KernelAddon <driver>pty. CP36 now requests the matching gristed target <driver>n150_run002.

The Jam dry-run and actual build resolved Run002ReportDriver.cpp and produced:

objects/haiku/x86_64/release/add-ons/kernel/generic/n150_offscreen_review/n150_run002

The native build log records compilation of Run002ReportDriver.cpp and links for n150_run002. The original <driver> declaration was retained.

## Eight native ELF outputs

All are ELF64, little-endian, x86-64 shared objects (ET_DYN).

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

## RUN002 driver ABI

n150_run002 is the actual kernel driver ELF, not a surrogate userspace binary. Its ELF type is DYN, machine is x86-64, and SONAME is n150_run002.

Required GLOBAL symbols are present:
- api_version
- init_hardware
- init_driver
- uninit_driver
- publish_devices
- find_device

The device publication string misc/n150_run002 is present. The dynamic dependency points to objects/haiku/x86_64/release/system/kernel/kernel.so.

Other kernel outputs intel_extreme, n150_offscreen_review, n150_platform_46d4_contract and n150_display_owner also depend on the built kernel.so. Both accelerants depend on libbe.so, libroot.so and libgcc_s.so.1. n150-candidate-report depends on libroot.so and libgcc_s.so.1. All eight dynamic sections were independently reviewed from the artifact's readelf dumps.

The three versioned modules export modules and preserve these identifiers:
- generic/n150_offscreen_review/v5
- generic/n150_platform_46d4_contract/v2
- generic/n150_display_owner/v4

The report application exports main and contains /dev/misc/n150_run002.

## Artifact and independent verification

Artifact name: renku-n150-23  
Artifact ID: 17416300727  
Artifact size: 483,655 bytes  
GitHub Actions ZIP SHA-256: 30b71c8744990e0765c5e7ed9dcca7d9ba344efd61ee5ace25e4d1e45c0816c0

The artifact was independently downloaded after upload. The locally computed ZIP SHA-256 matched the GitHub Actions artifact digest exactly. The ZIP contains 70 files. SHA256SUMS contains 69 entries (all files except the checksum manifest itself); all 69/69 checks passed with sha256sum -c.

The artifact includes BUILD.txt with source SHA, pinned RenkuOS SHA, run ID and run number; NATIVE-OUTPUT-INVENTORY.txt; all eight ELF files; file/readelf header/symbol/dynamic/string/path reports; CP36 host test log; CP35 replay log; native build log; Jam grist dry-run log; README and mock install/rollback scripts.

## Boundary

CP36 native build/host/replay artifact qualification is ACCEPTED for this exact source and run. RUN002 hardware qualification remains OPEN. This result does not establish a successful boot, driver load, panel output, GPU execution, BCS0 retirement, 3D, Mesa/Iris, hardware video decode or acceleration on the Chuwi MiniBook X N150. R17 physical hardware acceptance FAILED remains preserved and must not be rewritten as a pass. RC2, installed RenkuOS and main were not changed.
