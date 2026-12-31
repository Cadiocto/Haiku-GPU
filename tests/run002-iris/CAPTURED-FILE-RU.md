# TL18 · проверка реальной метаинформации Iris №40 на уровне render-файла

Вход: `6fd37efd4a01162fc2e6d3bd1f27d03988de9837`, Lead148. CPU-артефакт [Iris №40](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280969/artifacts/18266451843), исходник `f7772b6f0cf81af7026a63ea7ed73cff5fdbcdc3`, ZIP SHA-256 `6518c932990b7a16e1da0eb49a8bf52e5029223dce541b5d7fc391f369c9a3a2` (проверен архив и его `SHA256SUMS`). Все восемь трасс: uncompressed/cold-renew × draw/texture × start 1/17.

## Воспроизведение

```bash
(cd "$I40" && sha256sum --quiet -c SHA256SUMS)
python3 -B experiments/run002/evidence/TL18-LEAD148/check-iris-transitions.py experiments/run002 "$I40"
bash tests/run002-iris/check-file-traces.sh "$I40"
bash tests/run002-iris/check-file.sh
```

Lead148 isolated profile predicate: восемь трасс по 35 запросов; первый отказ 6 во всех восьми. Новый тест передаёт **реальные** `XREQ` context/flags/bytes и упорядоченные `XFENCE` из этих трасс, с однозначным отображением двух контекстов и syncobj-идентификаторов, через настоящий вход `NativeRcsFile::control` существующего host-стенда. Он не подставляет командные байты, адреса или BO из трассы: используются только два штатных синтетических объекта и memory-only provider. Не моделируются GRF, аппаратный RCS, действующий VT-d или разрешение команд. Все предыдущие завершения в положительном сценарии являются синтетическими, но реально проходят механизм `progress()` render-файла; первый предшественник должен соответствовать настоящему `fRetired.cookie` fixture (не номеру запроса). Отказ early release на ещё не завершённом запросе 6 проверяется отдельно. После завершения/отказа проверяется освобождение fixture-файла, закрытие snapshot generation и отсутствие оставшихся mock areas.

Результат `CAPTURED_FILE_REPLAY=PASS traces=8 requests=280 refused=144 malformed=32 MODEL_RETIREMENT=1 COMMAND_VALIDATION=NOT_RUN GPU=NOT_RUN` (UBSan, exit 0). Для запросов 5/6/35 в каждой трассе проверены 6 отрицательных случаев: чужой контекст, перестановка ожиданий, потерянное ожидание, повтор старого сигнала, reset+ручной signal старого объекта, временная перепривязка контекста к другому VM. Некорректный формат трассы дополнительно отвергается до запуска fixture. `ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file-traces.sh "$I40"` — тот же PASS (LSan не поддерживается sandbox/ptrace; явное освобождение всех mock areas сохранено). Сохранены предыдущие `check-file.sh` проверки. В следующий CPU Iris reference встроен `server16-file-replay.txt`; проверку без артефакта можно исполнять в текущем стандартном тесте как ранее.

## Первый остающийся реальный программный блокер

| Этап | Результат |
|---|---|
| `NativeRcsFile::sharedFences` / `rememberShared`, действительные context/fence метаданные | Все восемь полных цепочек в host-файле PASS при известных завершениях. Предшественники не авторизуют команды. |
| `NativeRcsIrisSession::submit`, `NativeRcsIrisBacking::writerTransition` / `readerTransition` | Lead148 profile-only guard отказывает на 6: допускает исключительно завершённые 2→3 и 4→5. Положительное file replay не устраняет этот отказ. |
| `NativeRcsIrisBacking::snapshot` / `expandReader` | При seq5 uncompressed 1288 B, cold-renew 1680 B. Преобразование существующего reader рассчитано на 1288→1704 B; cold-renew может остановиться до перехода 5→6, необходим полный отдельный command/resource witness, а не проверка длины. |
| `RcsContext.cpp` `sharedDraw` / общий ресурс сцены | Содержит строгую проверку конкретных первых кадров 3/5 и pinned объектов, пикселей и начальных seed 1/17. Повторный запуск или повтор кадров не исправляет многокадровую сцену. |

Не изменял kernel validation, admission, права BO, валидацию команд, DMA/MMIO, VT-d, никакие аппаратные операции. Не предлагается повторно посылать тот же кадр, перезапускать файл на каждом кадре или принимать запрос по номеру/размеру. Положительная проверка полного графа реальных command/object witnesses (включая запись и возврат каждого кадра) и независимое доказательство завершения остаются незавершёнными. Путь Mesa из Lead148 не признан рабочим на физическом GPU; №148 HOLD.
