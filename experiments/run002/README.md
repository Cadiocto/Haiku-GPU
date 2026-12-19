# RUN002: isolated RenkuOS candidates
Pinned RenkuOS/Source: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
Pinned N100 reference: `9fc9d65eaf65a80269180189d299a726644b8571`. Its
device results do not authorize any write on N150. No files here change the
checked-in RC2 driver or load anything on boot.

- `run-host-tests.sh`: no hardware, Linux mocks and arithmetic/format tests.
- `build-pinned-object.sh TOOLCHAIN_ROOT OUTPUT.o`: cross-compiles the private
  pinned allocator and fixed BCS dispatch into a relocatable kernel object.
  Not a loadable module. A platform broker must independently establish the
  full layout, pinned lifetime, context/profile, idle engine, valid aperture
  ownership, visible memory, IOMMU policy and retrace/RC2 independence.
- `app_server/quarter-turn.patch` + `Run002StageTile.h`: separate CPU
  staging optimization; same clipping/rotation and front-buffer write path.
  `pacing.patch` is optional and separate; apply it to test the timeout fix,
  never as evidence of actual panel retrace.
- `acpi/dmar-provider.patch` + `Run002DmarSnapshot.h` and `Provider.inc`:
  separate kernel-only bounded snapshot submodule, not the existing ACPI ABI
  and not DMA authorization. Copy Provider.inc as Run002DmarProvider.inc.
- `media/cpu-transfer.patch` + `Run002CpuFrame.h`: download a hardware frame
  *if one is already delivered by a configured FFmpeg decoder*. Does not select
  hardware or change Falkon. On failure it does not invent a frame.
- `rcs/build.sh`: starts from the pinned Mesa tarball
  SHA-256, compiles just the fixed test vertex and fragment shaders using the
  actual N150 PCI database entry, and checks deterministic output. Not an Iris
  driver and not an RCS hardware test.

Place additional files next to their patched translation units in a clean,
disposable RenkuOS source checkout. Run `git apply --check` before applying.
Use the x86_64 cross compiler from existing `.github/workflows/n150.yml`, with
native `configure` and separate Jam targets `app_server`, `acpi`, `ffmpeg`.
Keep the rest of the system unchanged. This branch is not an install source.

## Narrow RCS verification

After `rcs/build.sh mesa-26.3.0.tar.xz BUILD`:
```sh
python3 rcs/generate.py BUILD DRAW
python3 rcs/check_image.py BUILD/mesa-26.3.0 --header DRAW/RcsDrawGenerated.h \
  --shader-artifacts BUILD/first
```
The image is *offline only*. Device-info topology values in the compiler are
not measurements of the Chuwi; do not install or submit the generated words.
