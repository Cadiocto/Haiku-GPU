# Dot · итог нативной проверки №151/152 после TL150

31.12.2026 · RUN002 / CP37-D · RenkuOS · рабочий RC2 сохранён. Полная аппаратная квалификация не закрыта.

| Проверка | Подтверждённый результат |
|---|---|
| [№151](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52937956099) | Native job 163896713501 SUCCESS; [artifact 18320426499](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52937956099/artifacts/18320426499), 21 269 498 bytes, SHA-256 `aedff7748f65d4d868bac15d044ccd2b5461ac16cc1f212fbbcd16fef808344a`. CRC и 87 записей в 11 ведомостях PASS. Live job 163908596137 SKIPPED. Вход `1278e824a1a68745fdf67656b9e662c41a011765`, tree `567e0edabf0aab03e4e1e0282b476f5e6982dd5b`. |
| [№152](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52939964228) | Native job 163903465668 SUCCESS; [artifact 18322291544](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52939964228/artifacts/18322291544), 21 269 811 bytes, SHA-256 `965c1a8763de85f50158e1ecbd48c35463c1d1bc34df93aded785ae9e30ebf31`. CRC и 87 записей в 11 ведомостях PASS. Live job 163925034224 SKIPPED. Вход `07404c58f229dfe76e7e6c1f0994fca5d16dfa81`, tree `8d429174ee190239d69453e560535206025c100a`. |
| [Window №37](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52937956035) | Job 163896711993 SUCCESS, artifact 18318871017, 86 356 bytes, SHA-256 `e5fc628c8e3637b7f585dc41067c9985dd09c45db04a98081af193da60ee6283`, CRC и 7+14 sums PASS; exact source 1278e824/tree 567e0eda. |
| [Window №38](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52939964117) | Job 163903464377 SUCCESS, [artifact 18319027253](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52939964117/artifacts/18319027253), 86 429 bytes, SHA-256 `e0ce714b4f166b53f71b3cd98d3455067fce743129a64227f749b108d803c89e`, CRC и 7+14 sums PASS; exact source 07404c58/tree 8d429174. Оба окна: 112 CPU frames, 112 GL overlays, 1792 modeled BLTs, 224 RAM rotations, 448 held presents. |
| [Iris №43](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52938395362) | Job 163898178419 SUCCESS, artifact 18319755659, SHA-256 `944f708528a06bc496a45171cf17e4b293c73e21fb4302902474c2463f5dfae0`. CRC и 171 SHA PASS. 51/51 server16 trace/summary files совпали с №42 побайтно. Точный source b2e0e5b/tree d195506e. См. [сравнение](dot-iris43/server16-compare.txt). |

## Сверка интеграции

В №151 точные хеши N150Qualification.h, N150ScreenDamage.cpp в desktop source manifest и IrisClientApi.h/RcsGlExchange.h в обеих source archive совпали с Git. Staged Direct Run002StreamClient.h совпал с прежним локальным stage. В №152 N150DirectSlot.h совпал с Git; Run002StreamClient.h и AVCodecDecoder.cpp совпали побайтно со staged fixture после нового error propagation. VideoProducer.cpp до trace overlay (59a7ad74…) соответствует source PIN; на нём отдельно применены ровно штатные private-playback.patch и private-routes.patch (git apply --unidiff-zero --whitespace=error-all), итог SHA 4fe6cad4622138abd680224342989a99340f14dd0b7979cf69f70988c12a5429 побайтно совпал с native archive. ELF64 x86-64 app_server, iris-client, MediaPlayer, ffmpeg-plugin. [Протоколы и SHA](dot-native151-152/).

Нативные build/link PASS; target programs executed=0; hardware/scanout/audio NOT_RUN, IMAGE EXCLUDED. Не установлены драйверы и не создавался Live. Проверки программные или компиляционные, не физические.

## Следующая работа

Запрос №6 Iris (отказ до выдачи) и доверенный RAM-first display publisher + явный start/return остаются открыты. #43 подтвердил стабильность CPU-only формы после нового GL guard, но не разрешил дальнейший запрос и не доказал RCS0. Существующие защиты не ослаблялись. Последняя физическая приёмка по-прежнему №114/115 — отдельные BCS0 offscreen операции; полный 2D окон, OpenGL/3D, GPU-композиция, H.264/HEVC/VP9/AV1 и 1080p24/30/60 с аудио не подтверждены. Не выпускать промежуточный Live до реальной интеграции. RUN002 OPEN.
