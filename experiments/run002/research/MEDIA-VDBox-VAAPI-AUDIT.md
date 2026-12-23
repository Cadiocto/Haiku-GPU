# N150 media / VDBox / VA-API audit — Run #67

Pins:
- intel/media-driver 23f86d14d063add894e1dba98519823424071533 (2026-12-23).
- intel/libva ef55beca983c7a6b0fa43ca6ae45a5a8e27a5a42 (2026-12-21).
- intel/gmmlib 9bb7b2c24ce5b1fce3c92c6f8de7e8cf8d8ae9a1 (2026-12-18).

Intel media-driver documentation groups ADL-N under TGLx and describes VDBox/VEBox paths, but that is not proof of codec/profile/bit-depth capability or functioning VCS on exact 46D4. Derive the capability matrix from ADL-N feature tables, actual VDBOX programming paths, firmware and engine topology.

RenkuOS inventory:
- Run002Vaapi.h negotiates VAAPI when FFmpeg advertises a matching hardware configuration and creates an AVHWDeviceContext from a supplied node. This is client-side negotiation, not a VA driver.
- Run002VideoPump.h models FFmpeg send/receive and no-progress handling; host tests do not decode a frame on hardware.
- Native render ABI is XRGB surface + BCS Fill/Copy. RenderMediaAbi.h is discovery-only; no accepted kernel media engine interface is implemented.
- No physical VDBox/VCS command, firmware, decoded frame or engine counter evidence exists. Hardware decode remains NOT_TESTED.

Open:
- Inspect media_driver/linux/gen12/adl and media_softlet codec feature maps for exact 46D4 ADL-N support.
- Trace HuC/firmware requirements and engine power domains.
- Audit libva discovery and Haiku Media Kit decoder-plugin constraints. Decide VAAPI adapter vs native Media Kit backend only after ABI/build support is established.
- Do not expose H.264, HEVC, VP9, AV1 or 10-bit modes before physical decode output and engine evidence.
