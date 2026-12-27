# GmmLib on experimental RenkuOS

[Intel GmmLib 22.5.5](https://github.com/intel/gmmlib/tree/intel-gmmlib-22.5.5)
is pinned at `6ea2f1d66b7904ce004d940a5ed157e485066a52`. The patch selects
existing POSIX resource/translation-table/callback and atomic code on the
target without defining `__linux__` or importing Linux DRM. The native
cross build produces `libigdgmm.so.12` with a non-executable stack.
Pass the scratch upstream tree, built pinned RenkuOS tree, Haiku target
C++ compiler and isolated output dir to `build-native.sh`. Optional host
`CMAKE` and `NINJA` override only the tooling. Do not install these libraries
into the stock RC2 OS. Compile `layout-smoke.cpp` with the same headers and
library; the Linux host run checks linear ADL-N NV12/P010 pitch and allocation
only. A file descriptor-looking GMM parameter here is a test adapter key,
not an opened device.

[Intel Media Driver 24.4.4](https://github.com/intel/media-driver/tree/intel-media-24.4.4)
(`d3c30f6dddb43bd7b1b0a4d38a0d0ba47dda5726`) already registers PCI 46D4 in
`media_driver/linux/gen12/ddi/media_sysinfo_g12.cpp` with the ADL-N SKU.
Adding any redundant PCI ID is not a port. Its dispatch in
`media_driver/linux/common/ddi/media_libva.cpp` currently obtains the fd
from Linux libva `drm_state`. The native loader must continue to reject
stock iHD for that reason. The actual native backend must implement
`media_softlet/linux/common/os/i915/mos_bufmgr.c`'s required semantics:
stable buffer handles and CPU maps, GPU VM/aux bindings, engine queries
and scoped contexts, bounded exec and synchronous retirement/wait. The
existing CPU lab map, command packers and GmmLib are not those permissions.
Do not pass a CPU staging fd as a DRM device or expose Linux raw batch
submission to simulate support. First bring up independently owned video
engines and backing, then qualify actual decoder output and fence ordering.

Checkpoint 25 reads the Y and interleaved UV *lock* offsets and pitches for
linear NV12/P010, not an estimated pitch-times-height total. It checks row
extents, padding and non-overlap against the actual allocation size for 64×64,
1918×1078, 1920×1080, 1920×1200 and 3840×2160. This contract does not describe tiled/CCS
surfaces, their GPU lifetime or iHD execution.
