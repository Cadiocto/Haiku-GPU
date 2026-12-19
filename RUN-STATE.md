# RENKU-N150-RUN002 · checkpoint 02 · до подключения BCS

## DONE
- Входной манифест 8/8, внутренний манифест RC2 10/10. Три исходных ELF x86-64.
- Основа GitHub: `8c30184bb645a80af2f4cb7716c84edf882ae37f`. RC2 не изменён.
- Установленная RC2: 8086:46D4, 1200×1920 физически, 1920×1200 после ручного 90°, stride 4800, SurfaceMatch=1 и специальные бинарники с исходными SHA-256. Это вывод через GOP, не ускорение. Сырой отчёт владельца в Git не помещён.
- Добавлены фиксированный Gen12 BLT-пакет для приватных буферов, проверка результата BCS-копии, read-only инвентаризация рендер-узлов и нативный BGLView probe. В коде проверки нет отправки GPU-команд или CPU-подмены результата.
- Сверены независимый [N100 BCS отчёт](https://github.com/chevydan6/renkuos-native-alder-lake-n/blob/9fc9d65eaf65a80269180189d299a726644b8571/experimental/native-gpu/evidence/native-copy-005/README.md) и [N100 RCS отчёт](https://github.com/chevydan6/renkuos-native-alder-lake-n/blob/9fc9d65eaf65a80269180189d299a726644b8571/experimental/native-gpu/evidence/native-rcs-005/README.md). Их платформа 46D1 и профиль дисплейного владельца отличаются; Формат пакета адаптирован из LinearCopy.h; добавлены исходные уведомления MIT и ссылки на ревизию. Контекст, reset, MMIO и ядро N100 не перенесены.

## IN PROGRESS
Изолированный BCS copy: предполагаемый путь — фиксированное задание в приватных буферах и собственных таблицах, без передачи пользовательских адресов/пакетов. Упаковка BLT готова и проверена локально; реальный backend не подключён. BCS не запускался.

## DEFECTS
- BLOCKED: на установленном N150 неизвестны состояние DMA-трансляции, допустимые диапазоны GGTT для служебных объектов, владение BCS и безопасная координация с прошивочным выводом. RC2 намеренно не инициализирует GART/кольца. N100 BCS жёстко ограничен 46D1 и его проверками; замена идентификатора не подходит.
- NOT TESTED: фактический режим композиции, физическая граница кадра, узлы /dev/gpu и GL текущей сессии из исходного отчёта не известны. При чтении исторического syslog состав сессий не выводится.
- NOT TESTED: 2D, композиция, OpenGL/3D, VA-API H.264/HEVC/VP9/AV1, MediaPlayer/Falkon, плавность 1080p60 и восстановление нового кандидата.

## HYPOTHESES
- В RC2 retrace hook возвращает -1; RenkuOS может вывести кадр через таймер при активном композиторе. Активность не следует из настроек по умолчанию. В коде источника `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d` метка retrace не отличает первый тайм-аут от успешного ожидания; журнал не заменяет измерения.
- Поворот RC2 остаётся CPU-путём app_server, с тайлами в обычной памяти и последовательным копированием строк в передний буфер. BCS memcpy не заменяет поворот. Малые BCS-копии на N100 были медленнее CPU с учётом подготовки и ожидания.

## TEST RESULTS
- PASS Linux: контроль результата copy с эталонной фикстурой и отрицательными случаями (старая последовательность, нет завершения, неверный nonce, нет видимости, неверные данные, изменённые границы/источник, пересечение/размер).
- PASS Linux: `tests/layout.cpp`, `tests/hooks.py`, проверка синтаксиса и smoke read-only CLI. Ни один результат не подтверждает GPU.
- PASS Linux: кодирование фиксированного BCS BLT, верхние биты адресов, ограничения, защитные границы.
- PASS cross-link: нативный ELF x86_64 для GL probe, SDK из закреплённого OCI-образа. NOT TESTED: запуск в RenkuOS, QEMU, физический N150.

## BUILD STATUS
Текущий checkpoint: Linux x86_64 host tests и локальная кросс-сборка диагностической программы, не драйвера. GHCR cross-compiler digest из n150.yml; слой sha256:2449a349da30b4ba37e06ab9bb666eea195ccbc6deb0fde4c1582ae6649f8e39 проверен. Новых GitHub Run ID / Job ID нет (skip ci). Сохранённые RC2: [50500405889](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50500405889), архив 17314902419, SHA-256 e0d90a8efe94fbb769a9ee8c7dbd7a082deaa0e7898f89cd84cc72b86ac0bc05. Последний проверенный [Live 50503716690](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50503716690), job 155832462842, артефакт 17315839270. Этот checkpoint не предназначен для установки.

## NEXT STEPS
1. Дополнить доказательства N150 read-only: точный PCI revision и BAR, карта защищённых областей, владелец устройства и диапазоны страниц, состояние трансляции из доверенного ядра. Не переключать IOMMU и не полагаться на отсутствие строки в логе.
2. Отдельно доказать сохранность RC2, безопасный отвод BCS, ресурсный бюджет, проверку границ и удержание DMA при неизвестном завершении. Для первого теста нужны служебные страницы и две изолированные области минимум 4160 байт каждая, иначе 4096 байт полезной нагрузки не оставят места для контрольных байтов. Числа адресов должны происходить из закреплённого backend, не от клиента.
3. Подключить verifier только после независимой проверки наблюдаемого sequence, visibility и retirement; только потом пробовать нативный узел. Первую запись проводить на отдельно загружаемом кандидате, не на рабочей установке. Данные и сравнение для видео и рабочего стола не смешивать.

## RECOVERY
Изменения не касаются путей загрузки драйвера, ускорителя или прошивки. Рабочий RC2 остаётся нетронутым. Для этого checkpoint ничего устанавливать и откатывать не нужно. GL probe запускается как обычное приложение без прав root и не меняет конфигурацию. Два старых бинарника и контрольные суммы только для сверки; старый USB-установщик не подходит для установленной ОС.

## Checkpoint 03 · приватная память и запрос BCS
- **DONE:** физические страницы подготавливаются отдельным RenkuOS kernel-компонентом через закреплённый area и явный контракт DMA-владельца. Запись настоящего 4-уровневого PPGTT размещает два защищённых буфера и частную scratch-иерархию. Источник read-only на уровне записи PTE; фактическое исполнение защиты не проверено. Проверяются пересечения DMA и запретные диапазоны владельца. Без DMA-владельца подготовка отклоняется.
- **DONE:** формирование BCS ring с копией, двумя контрольными записями и упорядоченным breadcrumb. Одно место в очереди; повторное использование допускается только после проверок idle, switch-away и видимости. По тайм-ауту ресурсы не освобождаются. Не подключено к MMIO или ioctl.
- **IN PROGRESS:** совместимость контекстного образа и MMIO профиля 46D4; только после этого добавлять нативную публикацию.
- **DEFECTS / BLOCKED:** владелец, который читает действительный режим IOMMU и защищённые диапазоны, ещё не реализован; контекст N100 не перенесён. Код не публикует PPGTT и команды GPU.
- **HYPOTHESES:** использован формат Gen12, не утверждается готовность для N150. Справка: N100 `9fc9d65eaf65a80269180189d299a726644b8571`, i915 `028ef9c96e96197026887c0f092424679298aae8` и v6.6 `ffc253263a1375a65fa6c9f62a893e9767fbebfa`. MOCS3, PAT, forcewake и профиль BCS0 требуют проверки применимости.
- **TEST RESULTS / BUILD STATUS:** Linux UBSan PASS (PPGTT, ring, повтор/тайм-аут, mock kernel allocation and unwind); RenkuOS x86_64 cross-compile PASS для PinnedCopyMemory.o (ELF relocatable, импорты create_area, delete_area, get_memory_map). Это отдельный объект, не драйвер для установки. CI, QEMU, физический N150 не запускались.
- **NEXT STEPS:** продолжить независимый путь поворота app_server и его квалификацию.
- **RECOVERY:** RC2, схемы загрузки и системные файлы не менялись. Восстановление не требуется.

## Checkpoint 04 · поворот, подготовка заливки и ACPI snapshot
- **DONE:** кандидат для закреплённого app_server `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d` ускоряет программную подготовку тайлов 90°/270° через SSE2 transpose, с переносимым хвостом. Не меняет геометрию, поворот, формат, буфер вывода или частоту. Отдельный патч в `experiments/run002/app_server`; не применяется к рабочей ОС.
- **DONE:** BCS uses replicated-pixel source staging for a future fill (one 4 KiB copy to the poisoned destination, not a separate hardware fill opcode). Baseline copy with different input bytes retained. No GPU submission.
- **DONE:** kernel-only experiment adds a bounded ACPI DMAR snapshot, distinct module ABI. Copies a unique firmware descriptor under ACPICA table mutex, limits by trusted descriptor extent, balances get/put, checks header length/checksum and supports strict DRHD/RMRR decoding. Native physical IOMMU state and topology are **not** established by reading DMAR.
- **IN PROGRESS:** full app_server cross-build from pinned source with the staged patch in local cloud Linux; baseline dependency downloads first failed under the OCI trust store and are being retried with the host CA bundle and TLS verification enabled. No paid CI.
- **DEFECTS / BLOCKED:** GPU publication still requires a genuine DMA owner, live VT-d/DRHD coverage, known scanout/GGTT isolation, and N150 BCS0 context/forcewake/MOCS validation before register writes. Iris and hardware media need a validated render/memory/context/sync ABI; CPU-only app_server patch does not change this.
- **HYPOTHESES:** Linux normal RAM benchmark does not represent flush/write-combined framebuffer or perceptual smoothness; no panel FPS inferred.
- **TEST RESULTS / BUILD STATUS:** 8192 tile cases each for SSE2 and scalar; app_server patch applies byte-for-byte to pinned source. Local RAM-only median 1.826→0.935 ms/frame for 1920×1200 at 90° (9 batches ×16); QEMU and physical N150 not tested. Host tests for DMAR parsing/provider, BCS staging and failure cleanup passed; kernel pinned-memory object cross-compiles. Native-provider driver build pending.
- **NEXT STEPS:** record final app_server and ACPI build and ABI status; treat accelerator packages separately from tentative CPU patch.
- **RECOVERY:** roll back only via the untouched RC2. Neither candidate is installed; no running system modified.
