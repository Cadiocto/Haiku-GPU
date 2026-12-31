# Dot · ошибка возврата MediaPlayer и свежая трасса №43

31.12.2026 · RUN002 / CP37-D · RenkuOS · HEAD `b2e0e5b4e39eeac331f89c9cc86fcea3a13fca08`. RC2 не менялся.

## Ошибка передачи статуса на пользовательском маршруте

Предыдущей правкой 1278e824 private v2/v3 уже возвращает EIO при неуспешном Close/exit вместо clean EOS. Однако после передачи B_ERROR через ReadFrames старый производитель при невыданном claim обнулял RGB, менял ошибку на B_OK и передавал один чёрный буфер как успешный. Воспроизведено четыре случая, Direct v2 и Copy v3, receive EOF + Failed ACK или drain EOF + exit4; `sent=1, recycled=0, advanced=1, err/result=0`. Два clean EOS: sent=0, recycled=1.

Исправлен настоящий staged маршрут AVCodecDecoder → MediaTrack → VideoProducer. Для selected direct/copy ошибки (не clean EOS) маркируются частным app-local status, CPU-ветка сохраняет прежнюю обработку. Producer возвращает буфер, сохраняет ошибку и выходит по существующему пути завершения до увеличения номера кадра. Не создаётся фиктивный кадр. Не добавлен глобальный observer, kernel/authority/DMA/VT-d не изменены. Явное stop/reopen требуется после ошибки; аудио и UI восстановления не подтверждены.

Исходник RenkuOS `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Staging проверен строго: исходный producer после media overlay ec9c8d9…; до исправления direct 039f5d101f4a085cf3f4dc4a4393fe06a96c9b4b7e921f224316d38848b933f5, после 59a7ad740b98f06c70ca02cb299f5413e55a9be224a243172021ec5f293560f1; PIN обновлён. Патчи независимого агента SHA `e8a0100a254dfbe12e96f9fc07680bd1ee85ac7bfd452880f4bd62bae8408499` и `acb2f9b1436acd3e93cd27454b7e1efdcd54c53ddbf35cfbac37040cbad0413a`.

```bash
bash tests/run002-stream/check-producer-error.sh "$STAGED_SOURCE" "$FF7_SDK"
```

Независимый и интеграционный прогоны rc=0: 20 терминальных private случаев + 4 CPU controls + 5 early held destructor (1 Close OK +4 Close FAIL, PID reaped во всех). Native ReleaseTrack/VA cancel и фактический MediaPlayer остаются NOT_RUN; деструктор не передаёт статус вызывающему. Тест использует реальный Client/Pump, извлечённые staged методы Decode и ReadFrames/блок producer, синтетические child/ports, не полную ОС. FFmpeg 7.1 SDK + системный libavutil59, GCC14.2 UBSan. [Логи](dot-producer/), [суммы](dot-producer/SHA256SUMS.txt).

## Проверенный CPU №43 и окно №37

| Проверка | Результат |
|---|---|
| [Iris №43](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52938395362) job 163898178419 | SUCCESS, [artifact 18319755659](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52938395362/artifacts/18319755659), 7 330 087 bytes, ZIP SHA-256 `944f708528a06bc496a45171cf17e4b293c73e21fb4302902474c2463f5dfae0`. CRC и 171 SHA PASS. Source/tree b2e0e5b/d195506e. Три input, три generator и шесть derived hashes совпали с DOT-CLIENT-*.txt. Сверка всех 51 server16-*.txt с №42: 51 identical, 0 drift/missing/new. File replay 280 model requests, 144 refusals, 32 malformed; COMMAND_VALIDATION=NOT_RUN, GPU=NOT_RUN. |
| [Window №37](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52937956035) job 163896711993 | SUCCESS, [artifact 18318871017](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52937956035/artifacts/18318871017), 86 356 bytes, SHA-256 `e5fc628c8e3637b7f585dc41067c9985dd09c45db04a98081af193da60ee6283`. CRC и 7+14 sums PASS; source/tree 1278e824/567e0eda. 112 CPU frames, 112 GL overlays, 1792 modeled BLTs, 224 RAM rotations, 448 held presents. GPU и audio NOT_RUN. |

Нативная №151 относится к предыдущему изменённому дереву. Для новых staged методов необходим следующий native compile; общая concurrency n150-build, cancel-in-progress false, Live намеренно исключён. Новая software/reference проверка не заменяет аппаратное выполнение. Iris №6 и RAM-first активация не исправлены; RUN002 OPEN, Live HOLD.
