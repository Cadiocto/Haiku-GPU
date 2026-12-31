# Dot · TL18 · 31 декабря · реальное исправление пользовательского видеотракта и локализация двух блокеров

База [992b4c4b](https://github.com/Cadiocto/Haiku-GPU/commit/992b4c4b80afa3247efa24c591987c6300fd21a6) (предыдущий commit исправляет независимый release verifier). Три независимых исполнителя работали в отдельных копиях, интегратор повторил смежные проверки. Установленный RC2 и правила допуска не тронуты. Физический №148 HOLD.

## Реальное исправление: `Run002StreamWorker.h`

При синхронизации, передаче и возврате изображения проверялась порция identity, но изменения coded geometry, crop, color metadata, PTS/duration/type/flags могли остаться незамеченными. Теперь picture metadata фиксируются и проверяются вместе с существующими allocation/surface/pool/tokens до и после WAIT, offer, retire. Неопределённый результат offer/retire останавливает worker, повторное освобождение и replay запрещены. Copyback v3 после map заново проверяет identity до чтения байтов и использует сохранённый crop. Existing ownership, synchronization, hardware permission and backend guards preserved. Native B decoder/AVP not enabled.

Root ran `N150_STREAM_ASAN=1 ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=32 bash tests/run002-stream/check-ownership.sh "$FF7" "$VA22" --baseline-148` with exact FF7.1.6 `bfc1195a2bc9b3d88cd4d1fddfb23193a6ef08ee` and libva 2.22 `217da1c28336d6a7e9c0c4cb8f1c303968a675f1`, exit 0. Real userspace worker with synthetic VA transport, not real VCS. Cases 2–7 old #148 reproduced independent failures. New COPYBACK: unchanged frame 15360 payload bytes + completion; mutated metadata after map 0 payload bytes/0 completion, old #148 incorrectly sent 15360 bytes and then failed completion. No GPU submission or actual memory transfer by device.

Root also reran `bash tests/run002-tl18-desktop/check-direct-matrix.sh "$FF7" "$VA22" "$KHRONOS"` exit 0, seven profiles/112 frames +16 explicit 1920×1088→1080, VCS=NOT_RUN SCANOUT=NOT_RUN. Exact FF6 native headers extracted from #148 artifact 18272806467, supplemented only four libavformat headers from pinned `a44ab44236a99ae26594fb3e14fe0c956210673d` (each Git blob verified). `g++ -std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fsyntax-only -Itests -isystem "$FF6" -isystem "$VA22" -Iexperiments/run002/media -Iexperiments/run002/media/libva -Iexperiments/run002/render tests/run002-stream/ownership.cpp` PASS. Native FF6 linker/runtime still requires CI; FF6 header syntax != physical confirmation.

## Iris (source-preserving replay)

Root replayed `ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file-traces.sh "$I40"`, exit 0: eight pinned traces, 280 metadata requests in actual file-level host fixture, 144 invalid transitions and 32 malformed traces refused. `bash tests/run002-iris/check-file.sh` exit 0. Previous command/profile validation unchanged; `COMMAND_VALIDATION=NOT_RUN GPU=NOT_RUN`. Actual defect is isolated beyond file metadata path: session/backing and scene-local validator stop further frames, cold-renew seq5 shape differs. Real command/ownership extension still blocked until a verified monotonic design; never widen admission based on trace lengths, no arbitrary command acceptance. New CPU reference collects regression. See `tests/run002-iris/CAPTURED-FILE-RU.md`.

## Passive boot (source-preserving replay)

Root `bash tests/run002-panel/check-passive-boot.sh known-limit` exit 0: valid session 1 experimental start function invocation before owner action, missing/short/zero session 0; clone/rotate/free/reopen okay in RAM. Mock render module refuses before any service work. The existing protective Shared state blocks exclusive TAKE after writable clone and again after revoke/delete/reopen. `bash tests/run002-panel/run.sh` PASS including both primary protection mutations refused. No production boot path change or physical start. Separate inert `PASSIVE-SAFETY-ONLY.patch` retained under evidence only: stops auto start but cannot activate after owner action; **do not apply to production or build/advertise a passive-only ISO**. A reviewed safe CPU presentation/scanout ownership lifecycle without active or stale writable aliases is necessary; no clearing sticky state, no weakening of existing safeguards. This blocker and the Iris profile blocker prevent a useful new physical candidate now. See `DOT-PASSIVE-AUDIT-20261231.md`.

## Next

New native components-only / desktop check to verify userland video target compile and link, plus reference captures; no intermediate Live while known defects remain. Independent lead should review passive architecture; continue safe userspace work and real verification, not just another CPU success claim. Actual N150 RCS/VCS/scanout, B frames, AVP, simultaneous smooth audio/video and desktop unmeasured. RC2/VT-d/DMA checks retained.

Root log SHA-256:
- `lead148-iris-replay.log` `18d005ddf8e5d60e2d3a3ec2bb3e0ca2bb54d4a060ef5fea56cde479702347c9`
- `lead148-file.log` `539161f9232c47f517976f37628f48097a66a54c7ccc4a6e14d60017c5e5df6f`
- `lead148-panel.log` `6bf090e02391fe60e7a3653471b0d41fd44b1257c8fd32aa7f33c0dfb9abeaae`
- `lead148-copy-ownership.log` `079a0760099f424694902c483ef052335ed284c625877df886d7c65eec6a18ad`
- `lead148-direct-replay.log` `accec071f2c4566fb5a2ca31708714a14877235b709fbcc3c292b0f36dbf8683`
