# Dot · ускорение полного CPU-вывода и приём архива №148

31.12.2026 · RUN002/TL18. Текущая основа 0f43afb1f3d8d63f9c09d2c7bb1fec8d262de03d. Архив владельца RENKU-148-TL-RU(1).zip SHA-256 3dbcbd3291b13547670527134d5446bf2934d8cc5bbcaef23ef33a7b3025f6aa. ZIP CRC, SHA256SUMS и bash replay.sh rc=0: восемь изолированных отказов №6/35, четыре clean refusal и четыре missing RETURN rejection. Это повтор старого ограничения, GPU=NOT_RUN, COMMAND_VALIDATION=NOT_RUN. Новое решение TL72003e9 и replay №42 уже сохранены.

## Реальное исправление CPU-пути

В N150ScreenDamage.cpp полный clipped damage ставит точную битовую карту одним bulk memset. При flush только подтверждённая полностью заполненная карта разрешает общий rotate; cursor exclusion и неполное покрытие остаются на прежнем sparse маршруте. Никаких GPU-команд, изменений права доступа, DMA/VT-d, алгоритма поворота или публикационного fence.

Проверка Linux x86_64:
- `bash tests/run002-tiled/check.sh` GCC, UBSan, default/scalar, rc=0, лог SHA-256 15912e26e3b0220dba6fb9105453e3b86dbd4eb1c10303fb4273067749e837f1. В том числе 43 520 коротких/четырёхстрочных клипов, все 64 фазы, 90/270, guard и один fence; смена отображения, точные пиксели, cursor.
- `git show 0f43afb:experiments/run002/app_server/N150ScreenDamage.cpp > /tmp/old-screen.cpp; bash tests/run002-tiled/check-full-panel.sh /tmp/old-screen.cpp` rc=0. 64 полных +4 sparse/cursor кадра на угол, 136 побайтовых сравнений буферов; независимая обратная пиксельная проверка, guards, held cursor changed pixel and subsequent restore, unchanged clean pixel inside sparse bounding box. [Парный вывод](DOT-FULL-PANEL.log).

Один paired host RAM benchmark (не физическая панель, без vblank): 90° mark p50 62.044→8.372 µs, present p50 915.904→712.557 µs, p95 1167.324→1105.851 µs; 270° mark p50 61.894→7.811 µs, present p50 916.064→735.512 µs, p95 1092.570→980.171 µs. Числа этого хоста не являются обещанием производительности N150.

Остаются два архитектурных блокера из поручения тимлида: полноценный явный запуск/безопасный возврат и проверенный многокадровый нативный Iris. Никакого нового аппаратного PASS. RC2 не менялся, Live HOLD. Продолжаем параллельную разработку; CI будет после объединения содержательных изменений, не запускать дубликаты.

## OpenGL userland exchange

Old Exchange could accept a rebound/detached/replaced draw target and emit a receipt for stale texture contents. The client now checks its intended draw framebuffer, color attachment type/name/level and completeness before beginning and publishing. No change to native RCS validation or fence receipt semantics. New software regression compiled with UBSan; llvmpipe/softpipe each accept valid pixel transfer, old 4/4 invalid cases accepted, candidate 4/4 refused without changing ticket. `KHRONOS_HEADERS=... SANITIZE=undefined bash tests/run002-iris/check-exchange-target.sh /tmp/reference-headers`; reference headers from 0f43afb. Root log SHA-256 a7c2f599e96575f149f76c574780dc4cda8a7ade5f78015f1988ba59d7228567. Existing `check-exchange-readback.sh` GCC/UBSan PASS, both renderers, 2 reclaim modes, exact 35,840 and 9,740,288 pixel outputs, 20 fault injections, log SHA-256 d68af8047a1812345b6cf1eb8281b6053556d3fd946e5c1afd61bde5cfb9ea31. This is not a fix for native requests #3/#6.

## MediaPlayer leased V2 client

The actual staged client accepted reply width/height/depth drift and lost failed Close/child-exit state. The fix pins negotiated visible geometry/depth and retains failure for the lifetime of the selected private client. Stops, seek/reopen and metadata refusal are fail-closed; pre-Open refusal and clean reopen remain allowed; no expansion of GPU authority. Agent independently reproduced 6 defects at the old exact baseline and 8/8 fixed scenarios; root applied the real direct-video.patch to the staged Run002StreamClient.h, strict git apply passed, linked host FF7 headers bfc1195a… and libavutil.so.59, `bash tests/run002-stream/check-reply.sh HOST_SDK STAGED_HEADERS` UBSan rc=0, V1/V2/V3 PASS. SHA-256 root log 320f9993865be1d89d68a6bc22743a63001210f279944ca38dd56c29ff193bdb. The owner-side GPU and native FF6 integration require later checks.

No hardware pass, no change to admission or installed RC2. Both changes are production application code, not just probes.

## Dialog/archiving correctness

N150DesktopRun's results dialog previously accepted any nonempty regular Results.zip and returned success even with a declared FAIL. Independent desktop patch verifies bounded uncompressed ZIP32 structure and matching SUMMARY member/CRC (not all members' CRC), distinguishes failed, incomplete and blocked/not-tested verdicts, and explicitly does not certify hardware. Root ran real script child/archive model `python3 -B tests/run002-tl18-desktop/check-suite.py` rc=0; 3 result states, 8 broken archives, 3 malformed summaries rejected; HAIKU header compile agent PASS 45 headers, four server units; BView fixtures PASS. Root log SHA 40d58918b216d5e0cea79536bccd23cb065c91c108cbd8e42e9fa6721f4a031a, agent header log SHA 596b140a2543abfe9d6d405a79c851708b6944f976b421c755c15450e9983f45. GUI host model only.

Independent passive client audit confirmed no existing trusted passive CPU publication and explicit pre-frame activation endpoint; current physical panel clone leaves sticky Shared and standard qualification expects active completion. A userland-only change cannot provide both pre-click zero activity and useful post-click execution. Do not misuse FINISH or fabricate an activation receipt. Need proper reviewed lifecycle integration with safe trusted CPU publication/dedicated activation and matching regressions; no changes to current ownership or isolation in this commit.

Native components-only CI is justified by these changed sources and native ABI checks. No new Live/physical test until the two agreed gates are implemented and independently qualified. All four tracks preserved.
