# Isolated native component compilation

Use a second, disposable checkout of `RenkuOS/Source` at
`1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d` with full history and tags.
Keep the existing `n150-build` lock and run this step serially. The default
Live checkout at `os/` is refused. The evidence directory must be new.

From the candidate repository root on Linux with Docker, Python 3.12, Git
and binutils available, run

```bash
bash experiments/run002/integration/check-host.sh
bash experiments/run002/integration/build-native.sh "$PWD/os-full" "$PWD/out/native-components"
```

The first command works without a RenkuOS checkout or Docker. It checks the
17 archive objects using the existing OS mocks and runs the surface test with
host SIMD and scalar builds under UBSan. All generated test files are temporary.

The second command stages the drawing patch and component sources only. It
runs the pinned RenkuOS cross-compiler image, checks the Jam dry run, builds
nine targets, inspects the native archive members, symbols and ELF dependencies,
and records hashes in `STAGED.sha256` and `OUTPUTS.sha256`. These manifests are
relative to the second checkout and its `generated.x86_64/` directory respectively.
The evidence directory includes the dry run, container output, `BUILD.txt` and the nine
verified files under `objects/`. Replay `sha256sum -c OUTPUTS.sha256` in that directory.
A successful build does not run the target binaries. No files are installed,
copied into a package, or added to an image.

| Targets | What the check covers |
| --- | --- |
| `libn150_components.a` | Kernel compilation of the native render service, BLT jobs, private PPGTT, pinned memory, RCS image and GGTT transaction. A static archive leaves the hardware owner unresolved and has no module registration. |
| `n150_render`, `n150_buffer_lab` | Separately linked driver add-ons. The render service is looked up at runtime. |
| `n150-render-client`, `n150-buffer-lab-smoke` | Existing user clients. No device is opened by the build. |
| `n150-area-check` | The linked application must import the area and port APIs from Haiku. Linux host tests exercise two processes through mock OS services. |
| `libasdrawing.a`, `app_server` | Actual BitmapDrawingEngine adapter and tiled renderer. The damage helper is compiled into the archive. Desktop presentation is still unqualified. |
| `n150-surface-check` | A CPU test linked with the actual drawing archive and a separate user compilation of the RCS image builder. |

The CPU test checks a synthetic RCS profile, rejects a writable batch PTE and
distinguishes immutable pages from writable output. It holds an odd-sized,
padded NV12 or P010 fixture through a simulated pending completion. The
read lease converts limited-range BT.601 or BT.709 to BGRA. After a seek
that lease can only be released. The tiled CPU renderer copies the result.
An independent floating-point calculation checks every color channel within
one code value after 90 and 270 degree rotation. Alpha and unchanged pixels
outside the damage must match exactly. All addresses, pixels and
timings belong to this test. It provides no evidence of real DMA, GPU activity,
Iris or VA-API support, media decoding, display timing, or panel ownership.

## TL17 component artifact replay

The workflow also builds an isolated EGL client in the sibling `native-iris/`
directory, using the SDK from the same build. Its files have a separate
`IRIS.sha256`. The client is excluded from the Jam target count.

After authenticating the downloaded ZIP digest, extract it to a new directory.
Use the verifier from the checkout matching the build and supply the commit
and tree IDs from GitHub independently of the files inside the archive.

```bash
python3 -B experiments/run002/integration/review-components.py "$EXTRACTED" "$BUILD" "$TREE"
```

The replay checks build identity, hashes, member lists, ELF symbols, media source
archives, stream reports and the isolated client. Run 17 predates these additions.
Keep its original eight targets and 14 kernel objects under its pinned replay.

## Private VA worker and decode libraries

After the component Jam build, use a fresh directory under the same evidence
root for the media stage. The input is the already generated component tree.
The stage fetches Intel libva and FFmpeg by commit on the runner. A temporary
cross-compiler container links libva, the VA smoke application, libavutil,
libavcodec and a small shared object that instantiates the actual decoder
and frame-handling methods. It extracts the development package built in
the same RenkuOS tree. The toolchain includes no active GPU device. When
pkg-config is missing, the container installs the Debian package for that
build only. No target binary is run.

Use `python3 -B verify-media.py EVIDENCE/media` and check
`sha256sum -c MEDIA.sha256` from the media output directory. The script
checks the four compiled VA decode backends, dynamic dependencies, the
AV1 framerate implementation and the Renku display API. The shared object
is a link test. It does not register a player or load iHD.

## TL14 isolated display checks

`check-host.sh` now passes a synthetic, verified 32×32 RCS result through the
desktop queue on a 1920×1200 logical screen. The independent CPU reference
retains a private copy of the pixels across presentation. The test checks all
1200×1920 front pixels at 90 and 270 degrees, the reclaimed generation and
command count, and refusal of a second claim. Stale or partially visible
receipts and source mutations must fail before presentation. The NV12 and
P010 cases also try to complete the same ticket from its observer.

`qualify-host.sh` includes the SIMD and scalar tests as SURFACE_HOST in the
component build. The ELF audit checks calls to the RCS proof reader and
desktop presenter. Only the Linux host runs the exercise. Neither library
linkage nor the CPU oracle establishes an RCS hardware result.

## TL15 isolated component checks

Run `bash experiments/run002/integration/check-host.sh "$RENKU_SRC"`
to include the patched MediaPlayer methods. This form accepts the six
pinned source files checked by the player harness. The native workflow
supplies the complete checkout and records these results in SURFACE_HOST.
The no-argument command keeps the CPU graphics checks available offline.

* GuardedDesktopCheck disallows reads of clean rows and the cursor band
  during partial 90° and 270° updates. It compares all panel pixels and
  margins with an independent CPU composition, including the frame that
  restores the cursor area. Both scalar and SIMD builds run on Linux.
* RcsLifecycleCheck links the staged archive to simulated OS services. It
  walks the page tables from the context registers and checks retry after
  interrupted restores of each of the 17 GGTT slots. Pixel completion is
  synthetic. These addresses never reach a device.
* MediaPlayer tests use the patched source methods and modeled clocks.
  The subsequent cross build links the actual application separately.
  Run `bash experiments/run002/media/test-player.sh "$RENKU_SRC"` locally
  to add FFmpeg software streams and PCM.
