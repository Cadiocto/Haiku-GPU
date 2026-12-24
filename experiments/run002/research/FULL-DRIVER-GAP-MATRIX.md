# Full-driver gap matrix — Run #67 opening checkpoint

| Domain | Source inventory | Host model | Native RenkuOS build | Physical N150 evidence | Status |
|---|---|---|---|---|---|
| VT-d predecessor | Level-aware parser and R=W=00 handling committed in Run64 | Run66 host suite PASS | Run66 BCS0-only build PASS | Run66 reached prior/selected AW=2 | Decode progressed; DMA not tested |
| BCS0 cache policy / forcewake | Native read-only cache gate and forcewake | Pure BcsCacheWords tests; no actual open-path VM/map mock | Run66 BCS0-only build PASS | Run66 B_NOT_ALLOWED at acquire_policy | BLOCKED, exact branch unknown |
| BCS0 copy/fill | Native job/controller and BLT packet code | Synthetic model tests | Built, not submitted in Run66 | No submission | NOT_TESTED |
| Full 2D accelerant | Source and partial BLT hooks | Unit/model tests | Not full-native qualified | No workload | NOT_QUALIFIED |
| RCS/3D | RcsStage/Context, PPGTT and pinned memory helpers | Synthetic host tests | Not in Run66 image | No RCS submit | NOT_QUALIFIED |
| Mesa Iris/OpenGL | No proven RenkuOS kernel winsys ABI | API/probe models | No accepted Iris hardware backend | No real GL context | NOT_QUALIFIED |
| Video decode | VAAPI negotiation/FFmpeg pump helpers; no accepted VCS/VDBox kernel driver | Synthetic tests | No full media backend build acceptance | No decode submission | NOT_QUALIFIED |
| app_server composition | Render adapter/patch sources staged separately | Adapter model tests | Not in Run66 image | No composited GPU workload | NOT_QUALIFIED |
| Full product | Partial subsystems only | Host tests are synthetic | BCS0-only ISO built | Only pre-DMA physical path | NOT_DELIVERED |

Run67 first task is to instrument NativeCachePolicy open/live without changing acceptance logic, add actual open-path host mocks and continue primary-source research. No physical CHUWI test is authorized by this order.


## Run68 update — 2026-12-24

- V4 diagnostic instrumentation and an actual-production-open/live host mock are authored and registered in the BCS0 and full host scripts; these registrations are not yet executed.
- Run66 first inner cache-policy predicate remains UNKNOWN; no live cache register words were present. V4 must be read before any policy correction.
- This diagnostic change is not a cache correction, DMA qualification, BCS submission, 2D, desktop, RCS, Iris, media decode or release ISO.
- The pinned Intel media-driver maps 46D4 to ADL-N, but obtains actual VCS/VDBox and VEBox engine counts from KMD. RenkuOS has no media engine query/submit interface at this point.
