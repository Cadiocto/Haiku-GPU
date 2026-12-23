# RenkuOS app_server / Media Kit integration audit — Run #67

Pinned RenkuOS source is 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.

Repository has experiments/run002/app_server/N150RenderAdapter.cpp/.h, boot/n150-render-appserver.patch, render/RenderAbi.h and media patches/tests. Historical full staging via kernel/stage-source.sh applies the app_server patch and copies render/RCS/media sources. Run66 BCS0 stage-source-bcs0.sh intentionally excludes the renderer adapter and RCS/media targets.

Current render ABI is a device-hook interface with QUERY/ALLOC/READ/WRITE/FILL/COPY. FILL/COPY delegates to BCS BLT, not RCS. app_server integration is not accepted until its adapter produces hardware-completed operations with surface lifetime, damage tracking and fence semantics. CPU fallback must remain separately observable.

Media integration files implement FFmpeg pump logic and VAAPI negotiation only; they do not prove a native decoder backend. Haiku Media Kit plugin API, AVFrame lifetime and surface import need exact upstream source review and native integration tests before hardware claims.

Acceptance requires app_server native build plus real hardware workload: window movement/resize/scroll, cursor, screen update, refresh/present timing, missed frames, CPU/GPU utilization, and comparison with fallback. Media acceptance additionally requires actual VCS/VDBox submit/completion and decoded-surface verification.
