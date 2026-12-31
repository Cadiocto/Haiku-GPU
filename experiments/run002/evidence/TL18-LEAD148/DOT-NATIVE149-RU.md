# TL18 · Dot · нативная квалификация №149 (31.12.2026)

**Native PASS; CPU references PASS; hardware NOT_RUN; Live HOLD.** Exact input `06472b28d42ea3d386df87c30f049f3d2879cc58`, tree `b88dd4a490b9a934f93c40e85cf5153eb587289a`. No changes to the installed RC2, GPU admission, DMA or VT-d.

## Reproducible results

- [№149](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614763), job 163774227151 SUCCESS; Live job 163783203450 SKIPPED by components-only request. [Native ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614763/artifacts/18303947570) 21,257,309 bytes, downloaded, ZIP CRC and SHA-256 `5b50ab7ec3111d72ab0a7e537724b8d5d7e1517da2caabe72a8a566998a1f239` match. Pinned RenkuOS source `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Native build, EGL, cross Mesa, desktop, Direct/Media Kit passed. `TARGET_PROGRAMS_EXECUTED=0`, `GPU=NOT_RUN`, `IMAGE=EXCLUDED`. Native source archive `direct-source.tar.gz:src/apps/n150-va-direct/media/Run002StreamWorker.h` is byte-identical to current source; SHA-256 `a69ab69bd543758ce6fb2020aa7a99f2a843aad73f80e5080bd98fd12ddbe886`; ELF64 x86-64 worker. `SYSTEM_SYMBOLS=DEFERRED_TO_ISO`; no runtime integration claim.
- Linux local sha256sum -c in native artifact directories, all exit 0: HOST 10, OUTPUTS 9, MESA 17, IRIS 7, DIRECT 23, desktop-elf 7, private-object 1, MEDIA 6, PLAYER 3, DECODER 3, DIRECT-HEADERS 1 (87 records). Source-only manifests not included in this count.
- [Iris CPU №41](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614766), job 163774226607 SUCCESS, artifact 18304086774 SHA-256 `34e79d6691e34bac7383907ac4cf8fbebc60527a018b2b65b83540019292d1ae`, 6,334,825 bytes; local ZIP CRC and 160 manifest entries PASS. Eight traces 280 file metadata operations, 144 refusals, 32 malformed; command validation NOT_RUN, GPU NOT_RUN.
- [Window CPU №35](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614759), job 163774226525 SUCCESS, artifact 18302799512 SHA-256 `084b895efc1b120f243d242f36b23f466183cc817a0b938678ce1db431a221f5`, 86,366 bytes; local ZIP CRC, 7 outer manifest entries and nested clip manifest PASS. CPU 112 frames, 112 GL overlays, 1792 modeled BLTs, 224 RAM rotations and 448 held presents. No VCS, physical GPU, retrace or audio demonstration.

## Actual outstanding qualification

- Only #114/#115 offscreen BCS0 Copy/Fill has physical confirmation. Normal windows, transparent composition and scanout/pacing remain unqualified.
- #148 remains HOLD per independent TL. Passive boot requires independently reviewed explicit activation/presentation/ownership lifecycle preserving existing protection of writable scanout aliases. The existing early-start mock reproduces an attempted start; simply moving start later does not solve the sticky Shared state. No production change to existing policy; separate safety-only proposal remains evidence, not release.
- Iris file-layer replay is not a command-validation result. Native session/backing still needs a reviewed resource-lifetime and repeated context transition design; do not make admission depend on request length/count or weaken validation. #41 no-op CPU evidence does not establish physical render.
- Video immutable-picture identity is now natively built, not physically exercised. AVC B native consumer, HCP execution and AVP status/result qualification remain open. No 1080p60/audio/panel claim.

Next: independent technical review of the two remaining lifecycle/validation design constraints, then safe implementation and regression of the reviewed design; only build a new combined Live once the known offline blockers have resolved. Do not write #148 to the owner's USB. No repeat CI for this unchanged input. RUN002 OPEN.
