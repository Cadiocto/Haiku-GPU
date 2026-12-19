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

## Checkpoint 05 · нативные сборки и границы перехода на GPU
- **DONE:** сохранён код GGTT-плана (только явно свободные PTE, никогда не поверх scanout или запретных областей) и BCS-диспетчера с фиксированным порядком ELSQ, проверкой владельца перед записями и карантином при неопределённом LOAD. Нативный relocatable kernel object объединяет этот код и pinned allocator. Диспетчер не привязан к активному RC2.
- **DONE:** скомпилированы нативные x86_64 app_server (поворот отдельно, затем поворот+коррекция fallback при retrace timeout), отдельный ACPI-кандидат и FFmpeg Media Kit plugin с передачей готового hardware AVFrame в CPU-память. Изменения не включают VA-API, не выбирают декодер и не меняют Falkon. Сравнение baseline/candidate: зависимости/экспорты app_server не менялись, у ACPI один новый экспорт, у FFmpeg экспорты и зависимости прежние, четыре новых импорта LIBAVUTIL_58.
- **DONE:** три локально пересобранных RC2 ELF оказались побайтно идентичны исходной поставке, включая n150.accelerant 6f279a1a… и драйвер 4fbeb22e…. Проверено в закреплённом RenkuOS checkout и OCI SDK, не на ноутбуке.
- **IN PROGRESS:** RCS offline shader compiler run с реальным Mesa PCI-профилем 46D4. Запуск RCS на N150 закрыт отдельными проверками топологии и совместимого контекста. Наличие одинаковой статической Mesa записи adl_gt1 у 46D1 и 46D4 этих проверок не заменяет.
- **DEFECTS / BLOCKED:** до аппаратной публикации всё ещё нет доверенного RenkuOS VT-d MMIO наблюдения и реального владения GGTT/BCS, доказанной изоляции scanout, квалифицированного контекстного образа и восстановления N150. Обход IOMMU или прямое копирование N100 запретить. Для Iris нужны runtime DRM/native memory+submit+sync, для iHD — совместимый UMD/KMD и поддерживаемая VA-интеграция; сборка Media Kit download не создаёт этих возможностей.
- **HYPOTHESES:** ускорение CPU-поворота в RAM не измеряет время на панели. Retrace timeout не считается доставленным vblank.
- **TEST RESULTS / BUILD STATUS:** локальные Jam x86_64 PASS для app_server, acpi, ffmpeg и трёх RC2 целей, ELF сравнения PASS; Linux regression script PASS. GitHub CI не запускался. QEMU и физический запуск кандидатов NOT TESTED.
- **NEXT STEPS:** сохранить результат Mesa, ранжировать точные аппаратные условия первого BCS/RCS, продолжить с сохранённого source+ELF контракта, не устанавливая экспериментальные модули.
- **RECOVERY:** рабочий RC2 не заменён. Экспериментальные бинарники только для независимого ревью.

## Checkpoint 06 · нативные кандидаты и законченный офлайн RCS workload
- **DONE:** при двух запусках Mesa 26.3.0 с PCI-профилем N150 46D4 получены идентичные VS/FS. Вершинный шейдер: 128 байт, фрагментный: 208 байт. Два независимо собранных изображения команд совпали; XML-декодер распознал 69 команд / 323 слова, включённые VS+PS и приватный target. Содержимое совпало с эталоном N100 для этой сцены, но это не доказывает аппаратную топологию N150.
- **DONE:** код укладки RCS-пакета, шейдеров, render target и приватной PPGTT для восьми страниц включён в relocatable ELF. Записываемыми в GPU-таблице отмечены только выход и scratch для post-sync. Стабильность тестовой ячейки подтверждена Linux проверками границ и фикстурами, не GPU.
- **BUILD STATUS · локально:** `app_server-run002-test-only` f92653ed… (поворот), `app_server-run002-pacing-test-only` 127b0d98… (поворот+таймер), `acpi-run002-test-only` 676f0e26…, `ffmpeg-run002-test-only` 741bbfe6…, `run002-offscreen-kernel.o` ac3e3911…. Полные SHA-256 в комплекте. Шейдерный заголовок 3ecf84c03d987878d169a00ba05d00419cc220c7c16d524ec88c422fcf2a203e. Новых GitHub Run ID, Job ID нет.
- **TEST RESULTS:** host regressions PASS; повторные корневые Linux компиляции и независимая XML-проверка PASS. RenkuOS x86_64 cross-link PASS для четырёх вариантов ELF и одного relocatable object. Проверено соответствие исходного RC2 трём сборочным хешам. QEMU и физический запуск нового кода NOT TESTED.
- **IN PROGRESS / DEFECTS:** нет фактического RenkuOS DMA/GT-broker. Первая отправка всё ещё **BLOCKED**: требуется определить, какие DRHD обслуживают N150 в данной загрузке, продемонстрировать неизменность трансляции и защиту scanout, квалифицировать power/forcewake, CSB/context и подтверждение retirement на 46D4. Заглушкой или переносом таблиц N100 это не заменять.
- **HYPOTHESES:** единый Gen12 compiler profile объясняет равенство данного пакета на хосте. Не доказывает отдельные группы EU, RCS hardware, hardware GL или матрицу кодеков.
- **NEXT STEPS:** первый нативный kernel broker в контролируемой тестовой загрузке с провайдером DMAR и отдельным read-only этапом. Затем end-to-end фиксированного BCS, затем ограниченный RCS; только потом интеграция desktop, Iris и iHD/Falkon на реальных очередях. Пока нет безопасного кандидата для отправки GPU-команд.
- **RECOVERY:** никакие исполняемые кандидаты в комплекте не устанавливать на рабочую RenkuOS. Использовать неизменённый RC2. Не менять настройки IOMMU и не пробовать подстановку PCI ID.

## Checkpoint 07 · TL01–TL04
- **DONE:** база ревью `775b75602576ca862cd61e8de3b1093c954434c3`, архив ревью 15/15 SHA-256. До исправлений 5 отказов по трём замечаниям; после исправлений 0, пройдено 11/11. RCS проверяет 1000 однозначных центров и допускает только два цвета на 24 точках диагонали. BCS выдаёт только теги 1–2046, допускает новую серию только с доказанным drain и не повторяет sequence. FFmpeg проверяет плоскости, strides и AVBufferRef перед заменой.
- **IN PROGRESS:** TL04 добавляет владельца фиксированного задания BCS с приватными страницами, планом GGTT, удержанием после закрытия, проверкой результата и повторяемым освобождением. Отдельный kernel addon имеет read-only ABI и не принимает команды. Дополнительно считывает boot framebuffer и проверяет его границы по политике RC2; это не подтверждает состояние плоскости/GGTT.
- **DEFECTS:** отсутствует доверенный живой VT-d/GSTS/DMA/STOLEN/GGTT/BCS backend, доказанный порядок резервирования и образ контекста 46D4. Физические 2D, композиция, Iris/OpenGL и 4 декодера не подтверждены. Falkon не менялся.
- **HYPOTHESES:** DMAR и PCI snapshot могут сузить блокер, но не подтверждают владение или состояние трансляции. Наклон осей RCS в приватном target не связан с ручным поворотом RC2.
- **TEST RESULTS:** host UBSan, все четыре RCS варианта, две полные BCS серии в модели, частичный teardown, пять точек MMIO-публикации в модели, потеря владельца, закрытие и гонка клиента. XML-проверка подтвердила 1 sample, CENTER, disabled offset и bounds 0–31 с сохранённым комплектом Mesa. Существующий CPU-путь поворота: 192 сравнений и 16 сценариев pacing Linux; не измерение FPS.
- **BUILD STATUS:** локальный Jam x86_64 PASS: `n150_offscreen_review` SHA-256 `46047fcfb314793b0d1f900cc85019208d981c2b81c97325167a7228721e2e21`; `ffmpeg` (FFmpeg 6.1.5-2) `8b3c23983803e151bd2874159a94d83598b75c001b4d19eac35f083e0a45b0d8`; `acpi` `676f0e26bf3f536057cb2da2e1dab71004a4fc5e91042b3e3b2dd2817b4f52f5`. Поворот+таймер: `app_server` `127b0d984ce7ea8b14c24d09d30110bf8a0cd7d7f918a93097ee2b8120449f83`. Три RC2 ELF повторно совпали с хешами релиза, см. `experiments/run002/evidence/RC2-comparison.txt`. CI не запускался, Run/Job ID отсутствуют. Нативный runtime в RenkuOS, QEMU и физический N150 не тестировались.
- **NEXT STEPS:** доказать живой VT-d и единственного владельца DMA/GGTT/BCS0 на 46D4; подтвердить scanout и контекст в отдельном загрузочном окружении перед записью. После первого BCS перейти к RCS, render/present ABI и реальному медиа-бэкенду.
- **RECOVERY:** рабочий RC2, `src/`, `headers/` и схемы установки не затронуты. Для текущего пакета ничего не устанавливать.

## Checkpoint 08 · исправление времени и новый no-submit preflight
- **DONE:** исправление из ревью 1b46e69 принято. Сброс JobProof на каждом опросе; часы проходят единым монотонным интервалом от submit через публикацию до poll. В штатном наборе воспроизведены и закрыты все три дефекта: откат времени до отправки, откат после LOAD и заимствование старого списка DMA-исключений.
- **IN PROGRESS:** добавлены реальный read-only kernel consumer, фиксированный ABI v2, утилита отчёта, опрос DMAR/DRHD и проверка снимка активной плоскости RC2. Отдельный образ строится на pinned source, не меняет установленный RC2. Патч app_server измеряет CPU-время композиции/копирования, ожидание, delivered retrace и превышения бюджета; не называет их пропусками физического экрана.
- **DEFECTS:** даже полный моментальный GSTS и совпадение плоскости с GOP не дают владельца PCI/DMA/GGTT/BCS0. Документировать состояние IOMMU как снимок, не как доказательство безопасной отправки. GPU copy/fill, RCS, Iris/GL и видеодекодер на физической машине остаются BLOCKED.
- **HYPOTHESES:** отдельный образ позволяет получить неизвестные живые признаки без команд, переинициализации дисплея или выключения IOMMU. В трассе сопоставляются firmware scope и live GSTS, но не заявляется привязка процесса/устройства к домену.
- **TEST RESULTS:** Linux UBSan PASS; 11/11 прежних тестов; 4092 имитации CopyJob, 8192 изменения тестовой сцены RCS, три дополнительных отказа исправлены. Проверены ограничения MMIO и стабильность сэмплов на фикстуре. Это не физические измерения.
- **BUILD STATUS:** связанные с dispatchBcs компоненты пересобираются вместе; внешний ABI v2 read-only, ядро не предоставляет ioctl отправки. GitHub Actions не запускать.
- **NEXT STEPS:** доказать запуск изолированного образа и отказ без N150, собрать снимок на физическом 46D4. Только после этого реализовывать подтверждённый захват DMA/GGTT/BCS0; сохранность RC2, проверка полного результата, границ и неизменности вывода обязательны.
- **RECOVERY:** удалить тестовый USB из загрузки и выбрать штатную установленную RenkuOS. Не копировать кандидат в установленный RC2.

## Checkpoint 09 · локальная сборка preflight
- **DONE:** новый корпус тестов ревью из архива прошёл дословное воспроизведение до/после. Нативно пересобраны связанные объекты dispatchBcs с clockFloor, модуль v2, устройство-читатель, отчёт и app_server с метриками. Проверены ELF x86_64, динамические импорты и экспорт старта драйвера.
- **DONE:** нативный каталог декодеров собран с FFmpeg 6.1.5-2. В этой точной сборке libavutil функция av_hwdevice_iterate_types возвращает NONE: штатный пакет не предоставляет ни одного типа аппаратного устройства. Для H.264, HEVC, VP9 и AV1 нужны отдельно собранный backend и проверенный нативный адаптер. Проверка не открывает декодер.
- **RECOVERY:** три отдельные локальные пересборки RC2 совпали с хешами релиза; код и установленный RC2 неизменны. Публичный GitHub содержит только исходники и отчёты без приватной диагностики владельца.

## Checkpoint 10 · изолированное испытание загрузки
- **DONE:** RenkuOS x86_64 anyboot, том `N150Probe`, отдельный диагностический образ с неизменными RC2 и no-submit модулем. SHA-256 ISO `8b7b719445dba86eb233b696fdf511c564eb7ecc686939c9c82bc5d3c090045b`. Включение драйвера и утилиты в haiku.hpkg устранило скрытие файлов при монтировании packagefs; добавлены необходимые библиотеки минимального профиля.
- **TEST RESULTS:** QEMU 10.0.13, OVMF, q35/TCG, стандартный VGA, сеть отключена, только отдельная тестовая копия образа. RenkuOS загрузилась; UserBootscript создал отчёт ABI v2; неподдерживаемый PCI отклонён, MMIO/submit не использованы. `capture=complete`. Сверены три RC2 ELF непосредственно в составе пакета образа. Это не испытание физического N150.
- **NEXT STEPS:** владелец загружает отдельную флешку с образом и возвращает один `RENKU-N150-RUN002.txt` с рабочего стола. Подтверждение снимка не даёт разрешения писать PTE или выполнять BCS; нужен проверенный владелец DMA/GGTT/BCS0. Физические 2D/3D/композиция/видео остаются открыты.
- **RECOVERY:** ничего не устанавливать. Загрузиться как обычно без тестовой флешки.
