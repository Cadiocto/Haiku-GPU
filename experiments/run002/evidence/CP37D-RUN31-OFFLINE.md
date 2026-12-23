# CP37-D Run #31 — offline evidence index

- Production branch `fix/intel-extreme-n150`; source commit `246d6e1f61703b5b5becda35f3c9fd2f8653a707`, parent `fc3b40f0f700c048a6ca8c551881e159ddba5472`.
- Pinned RenkuOS `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Recovery branch `run30-observation-integration-check-20261223`, final HEAD `768d4c809e6e85128e04ef65fdf982c47dee0ddd`; final full-checkout workflow run #9 `51342353472`. Across 9 workflow attempts, #1–#6/#8 failed; #7/#9 succeeded.
- Reviewed patch SHA-256 `360e105fc20e82b5a87c7ec7518bfd1f945465330c12ddbef98177c96fdf612a`; 11 paths, 806 additions, 37 deletions. Two existing executable scripts retained mode `100755` although patch metadata said `100644`; contents and scope checked.

## Full checkout host qualification

- Command `bash experiments/run002/run-bcs0-host-tests.sh`; exit 0; 24 seconds.
- 27 host route fixtures passed; 14 contradictory/incomplete idle reports rejected by both parsers; shell syntax and strict route parser PASS.
- `CP37D_BCS0_HOST_QUALIFICATION=PASS`; `RUN30_HOST_ROUTE=PASS hardware=NOT_TESTED`. The mocks do not execute a real GPU or DMA backend.

## Production Run #31

- Actions: https://github.com/Cadiocto/Haiku-GPU/actions/runs/51342645595; run ID `51342645595`, job `158617578448`; all Stages 0–6 and artifact uploads SUCCESS.
- Native output ELF64 x86_64 9/9; RC2 accelerants 2/2 identical; baseline 3/3 matched; static HPKG PASS; app_server preserved; stock kernel driver absent from candidate HPKG.
- EFI native loader SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`.
- ESP log retains two initial `fssh_open` failures (`Bad file descriptor`) for `BOOTX64.EFI`; fallback created/copied the file and byte comparison with native loader passed.

## ISO and artifacts

- ISO `RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes; SHA-256 `df96a74b34e2a9f1133708a011e953af3a55782ca9ccdcca22f4f9dfa6c6fb94`.
- ISO artifact ID `17667127055`, ZIP digest `c98a9e4e4df0999ebeb453be15e4a2112300c528d2df31a5ad0ecf7eb94925fc`.
- Evidence artifact ID `17667316887`, ZIP digest `b395d6c9c414393cbc39be3fc6f3e1ce874904c5b31be240873fdfc24798011e`.
- Full checkout artifact ID `17665959809`, ZIP digest `bd93d1804de4b7515a563ca1b2d8fb891844e7e7928e2cb95c6b4dbc869dc367`.
- ZIP digests independently matched GitHub artifact digests; extracted ISO hash matched; all 101 embedded manifest entries matched.

Offline-qualified ISO only. Run #31 explicitly records ISO boot, QEMU/OVMF and physical GPU NOT RUN; hardware acceptance is not claimed.

One physical attempt on CHUWI MiniBook X N150 / 8086:46D4 is already authorized by handoff order §10. Use the exact hash and `CP37D-RUN31-HARDWARE-CHECKLIST-RU.md`. No repeat after failure/hang without a new explicit authorization.

`blocker_code=6` remains unresolved. BCS0 physical submission/retirement/restore, 2D/3D, Mesa/Iris/OpenGL, GPU composition/rotation and video decode are not qualified.

