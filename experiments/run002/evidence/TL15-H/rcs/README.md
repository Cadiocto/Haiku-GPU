# TL15 — RCS lifecycle checks and independent Mesa software render

Base f903b441334af76eeced3098966a17a3d46c262a, Linux x86_64, GCC 14.2.0. The handoff at 91520a3bfbbbc1c817cd31cc2e864ec1a26c94ab changes logs and evidence only.

* staged.log (rc 0). Ran a temporary copy of integration/check-host.sh with the following lines after the host archive check. The new host client uses the actual staged archive, mock OS services, local memory for both page tables, synthetic pixels, simulated completion and owner responses.

```bash
"${cxx[@]}" -I"$repo/tests/run002-mock" RcsLifecycleCheck.cpp "$work/libn150_components.a" -o "$work/rcs-lifecycle"
"$work/rcs-lifecycle"
```

* initial.log (development fixture rc 134). The first synthetic IOVA 0x123450001000 exceeded the driver's conservative 39-bit envelope. Changed the fixture to high addresses below the limit, added an explicit refusal at the exclusive limit and verified the untouched allocation. No driver change.
* controls.log (rc 0). In a temporary copy rebuilt the four implementation units with ASan and UBSan, LSan disabled. Run controls.sh in a disposable repository with TMPDIR set to a new tmp subdirectory. Two deliberate mutations in that directory each had to exit 134 at the expected assertion. One discarded the high half of the context root. The other returned success on delete_area failure.
* reference.log (rc 0). The five headers in tmp/api were fetched individually through GitHub and checked by Git blob ID against the pins in experiments/run002/rcs/test-egl-reference.sh. EGL and KHR use KhronosGroup/EGL-Registry at aa39a34729e6d20b0b982e279c351976a5c91075. GL uses KhronosGroup/OpenGL-Registry at 6af574a14089ccfee87efe230ebcdd8742859813. Reproduce with that script and full checkouts, or place the five headers under tmp/api as listed and run reference.sh from the repository root. Actual Mesa llvmpipe CPU rendering and readback. GLsync never retires the native job. No native driver execution, Iris, physical GPU submission or panel I/O.
