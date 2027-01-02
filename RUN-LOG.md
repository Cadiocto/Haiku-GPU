## 2027-01-02 · RUN002 / CP37-D · TL18 · исправления после физической №165

Интегрированы сохранение первичного START/cleanup и раздельный журнал, отказ повторной попытки/задержка журнала, строгая привязка текущего/точного №165 манифеста. Host 28+16 exact baseline ASan/UBSan, RAM archives85, return6/79/79/4, pin2+2, package5+54. Независимые исправления: video nb_frames VFR 11→8, Direct host PASS; EGL GL_NONE stale 16/16→16 refused+correct retry. [Отчёт](experiments/run002/evidence/TL18-PHYSICAL165/DOT-FIRST-REFUSAL-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · физическая проверка №165

Проверен исходный второй ZIP владельца и комплект тимлида: SHA/CRC, 188 строк, 5 boot steps, host 10 fixture + 19×3 C++ + 1 release. Первая попытка ram_start=B_NOT_ALLOWED до bind; CPU resume=0, full/dirty; вторая route_changed до activate. Причина первого отказа потеряна при нормализации, между canary/present/предыдущим этапом выбрать нельзя. [Отчёт](experiments/run002/evidence/TL18-PHYSICAL165/DOT-OWNER165-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · объединённый Live №165

№165 native и Live SUCCESS. Скачаны исходные ISO/evidence/native/CPU49 ZIP, CRC/SHA, ISO 323813376 bytes SHA 62ddc2aa…; runner manifest 174/174, actual 53 packages, closure 492 user ELF/178 kernel/1700 edges, 12 native matches, control pair3, VA36/5. Обе QEMU foreign strict NOT_RUN PASS; selector=0, no screen-init errors; BView 1,740,800 RGB 0 mismatch, 13 probes rc0. [Отчёт и ссылки](experiments/run002/evidence/TL18-LEAD159/DOT-LIVE165-RU.md). Физическое испытание не запущено.

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление статической проверки №164

№164 нативный RAM pair и control ELF скомпилированы; CI FAIL статический verifier: GCC выделил _StopRamPanel .part.0. На реальном ELF подтверждены точные прямые edges ioctl/ResumeRamPanel; исправлен строго связанный same-method clone, 9 отказов и replay164/163/legacy PASS. 101+328 и CPU48 verified. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-NATIVE164-REPAIR-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление RAM Live №163

№163 native 101+328 и CPU47 PASS, точный новый RAM ISO package/ESP/VA/cmp PASS, первая OVMF foreign загрузка PASS strict NOT_RUN. Второй guest BView не стартовал 12 × rc75: RAM Init безусловно вызывался для framebuffer. Исправлен выбор RAM только по точному driver signature, stock path сохранён, выбранный N150 query fail-closed. 17 RAM-control scenarios UBSan/ASan PASS. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-LIVE163-REPAIR-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление RAM Live №162

Native №162 PASS, 101+328 проверок; Live host, staging и сборка образа PASS, Stage 6 FAIL: kernel panel не входит в user ELF closure. Исправлен отдельный kernel inventory, реальный ELF replay 2 PASS/10 refusals; добавлен pinned stock diffutils только RAM профилю, actual cmp ELF SHA/owner проверяется. Host suite RAM/legacy PASS, QCHECK PASS. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-LIVE162-REPAIR-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление RAM Live №161

Native №161 и CPU window №45 SUCCESS, independently verified 101+328 и 21 SHA. Live №161 остановился Stage 1: legacy boot fixture в RAM режиме; дополнительно устранен посторонний SHA stdout при библиотечном staging. 4 crossed BView profile refusals, обе ветки и QCHECK host PASS. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-LIVE161-REPAIR-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · подключение единого RAM Live профиля

Добавлен явный [desktop session] [ram session] workflow: совместимая цепочка boot/launcher, RAM owner/control, 12 целей и helper, проверки package/ELF/boot/QEMU profile, opt-in. Точный локальный stage 36/5 совпал с №160; две подмены boot/launcher отказаны до staging; два несовместимых guest profile отказа, legacy QCHECK PASS, 20 bash блоков/YAML OK. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-RAM-LIVE-INTEGRATION-RU.md). Требуется единый новый CI; физический результат не заявлен.

## 2027-01-02 · RUN002 / CP37-D · TL18 · выбор RAM комплекта при упаковке

Реальный private_va/suite_live packager получил явный RAM-mode: согласованные pinned boot/launcher/data, профиль манифеста и строгая проверка текущего ISO на новый native комплект и /bin/cmp. Добавлен отдельный ELF verifier RAM без ослабления старого compose_start. На точном №160 control статически подтверждены прямые вызовы Start/Probe/Stop и CPU Return; legacy и RAM взаимно отвергаются. 36/54 marker refusals и 5 corrupt assets host PASS. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-RAM-PACKAGE-RU.md). CI не дублируется.

## 2027-01-02 · RUN002 / CP37-D · TL18 · №160 нативный комплект управления RAM

[№160](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53266298954) SUCCESS a8eb820, job164956469033, Live SKIPPED. SHA ZIP 196130265b87bf7fb26969616d9330144557a27fd10e3d7dc758fcd6d8936873. 101 запись 16 манифестов, 328 исходников Direct, 2+18 RAM files, 17 BUILD records, независимые 32/33/34/36 app_server, panel5/report5/console1 совпали. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-NATIVE160-RU.md). 7f55000 новая RAM-правка ярлыка не входила в №160. Аппаратных результатов нет.

## 2027-01-02 · RUN002 / CP37-D · TL18 · RAM · восстановление ярлыка

Во время №160 на базе a8eb820 исправлена реальная неполная установка RAM-ярлыка: асинхронный boot hook не подтверждал результат двух копий, повтор после готового отчёта не возвращал отсутствующую кнопку. Новый отдельный marker появляется только после байтовой проверки обеих копий, повтор не перезаписывает существующие файлы/отчёты и не запускает GPU. 79 RAM-suite, шесть новых сценариев, RAM-return и исходный copy replay PASS. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-LAUNCHER-RU.md). #160 не включает новый блок, конкурентная сборка не запускается.

## 2027-01-02 · RUN002 / CP37-D · TL18 · LEAD159 · восстановление host-стенда

Sasha передал независимую приёмку №155–159. Архив SHA feef2805, manifest 31/31, пакет и патч проверены. №159: rc0, два предупреждения GNU cp -n, строгий stderr отверг normal; Mesa и Direct PASS, Live SKIPPED. Интегрирован ровно патч тимлида к Linux-стенду, source/production не менялись. Повтор 79 архивов, возврат 6/73/79/4, copy replay PASS, staging данных PASS. [Отчёт и логи](experiments/run002/evidence/TL18-LEAD159/DOT-REPAIR-RU.md). №16 недоступен для ответа из-за лимита диалога; сохранены все его изменения на 502e32d; без дублирующих CI. Следующая нативная проверка компонентов, Live HOLD.

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · от копии AVC до подготовки bitmap и Sync

На ea244b7 анализатор принял копию кадра 300 после подготовки его bitmap. В review-av.py теперь проверяются положение записи, локальное время и метка. Добавлены независимые интервалы, пропуски и повторы. Восстановлен тест с новым выходом из цикла VideoProducer. До и после захвата streamFailure вызвал один Recycle без отправки, смены кадра и пикселей. Исходная проверка не ослаблена.

[Вход 065775474e](https://github.com/Cadiocto/Haiku-GPU/commit/065775474e2778169dccad3096afe4f23f1f825c)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · окно N150 GPU Test и дочерние процессы

На коде №159 запуск Bash и реальное родство процессов проверены в tests/run002-tl18-desktop/window-launch. Ветка согласия сохранила одно окно в двух вызовах с пятью сравнениями RGB. При отмене и ошибке диалога дочерние процессы не запущены. Раздельно воспроизведены потеря цвета в активном режиме и после возврата.

[Вход ea244b7cfe](https://github.com/Cadiocto/Haiku-GPU/commit/ea244b7cfe2c86b6d8c1e9201cef132747b14e1c)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Нативная №158 принята по составу, одно окно через цикл активации и возврата

[№158](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53124392460) PASS на e6800eac. [Компоненты](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53124392460/artifacts/18396488159), SHA-256 1c8e26b692edcbc52da4de7411b9efbcee241dc0e4295856f238a2c2fc1618ae. Проверено 98 позиций манифестов, четыре базовые ссылки, 328 исходников Direct. Семь манифестов источников побайтно воспроизведены. app_server.ram и intel_extreme_n150_candidate.ram скомпонованы, не установлены.

[Вход 6a789fcbb1](https://github.com/Cadiocto/Haiku-GPU/commit/6a789fcbb118a909d8697a3faf699c44e87a09c5)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Размер частного пула по двум полноэкранным сериям Iris №47

[Запись №47](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53127073532/artifacts/18397140880) PASS, 176 SHA-256 сверены. Два открытия EGL в одном процессе, контексты 1–2 и 3–4. В каждом 35 запросов текстуры и четыре полноэкранных. Реальные размеры объектов модели требуют до 4304 входных и 2562 выходных страниц на запрос. Контроль старого лимита 2048 отказал всем восьми полноэкранным снимкам. Дополнительные испытания в tests/run002-iris/PANEL-POOL-RU.md.

[Вход 83540fa8ab](https://github.com/Cadiocto/Haiku-GPU/commit/83540fa8ab5f6d22b96f47cf6f820ecf15351397)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Контроль комплекта и независимая проверка возврата по ZIP

Сравнение с генератором Live обнаружило расхождение в BUILD.txt. Фикстура с одной строкой заменена полным форматом с ревизией ОС и 17 SHA-256, включая файлы семи профилей видео. Добавлены отдельная сборка данных RAM-профиля и проверяющий verify-ram-return.py без исполнения содержимого ZIP.

[Вход d43d99a236](https://github.com/Cadiocto/Haiku-GPU/commit/d43d99a2367161329074a6466eec387eb7b066eb)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Наблюдение за расходом памяти Iris при повторном открытии EGL

Добавлен отдельный опыт сопоставления запросов Mesa и модели после 35 запросов текстуры. В одном процессе создаются и закрываются две пары контекстов. В каждом открытии дополнительно ставятся NV12 и P010 для 1200×1920. Обработчик регистрирует только описания ресурсов. Стандартный обработчик, профиль Haiku и правило WRITE сохранены.

[Вход b2de418157](https://github.com/Cadiocto/Haiku-GPU/commit/b2de41815747a845178fa85945b22a0ecb40c0e2)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Запуск по ярлыку и подтверждение новых кадров после возврата

Дополнительная пара загрузочного сценария и N150-Run.sh формируется только для RAM-профиля. Перед стартом проверяется полный CPU-кадр, при старте раздельны ram_start и ram_bind. FINISH сохраняет строгий контракт. Даже при отказе предпринимается отдельная остановка владельцем. После возврата проверяются новая полная публикация, частичная область и RGB в окне. Добавлены три исходных ответа в ZIP и изолированная сборка штатного писателя. Логи в experiments/run002/evidence/TL18-16-156/{both-suites,driver-frames}.log.

[Вход 059d01fb12](https://github.com/Cadiocto/Haiku-GPU/commit/059d01fb12f1c6110928bb9892050368288cdd7d)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Явная активация в app_server

Подготовлен отдельный вариант с --start-desktop и --stop-desktop через AS_CREATE_APP. Проверяются команды штатных пакетов и порты. Дисплей сам проверяет поколение. При потере адресата подтверждения предусмотрена остановка. [Протокол](experiments/run002/app_server/BOUND-WINDOWS-RU.md).

[Вход e6800eac1e](https://github.com/Cadiocto/Haiku-GPU/commit/e6800eac1e5b40ae8261afa701e4344b8c200d52)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Клиент RAM через fCardFD и нативная проверка пары

В профиле --ram-panel связаны Query, Publish, Start и Stop через уже открытый файл графики. Тестируются 0°, 90°, 270°, активация в app_server, восстановление полного кадра и последующая частичная публикация. Сборка дополнительно компилирует оба изменённых ELF и сохраняет три варианта app_server отдельно. [Условия](experiments/run002/app_server/BOUND-WINDOWS-RU.md).

[Вход aaa536ca17](https://github.com/Cadiocto/Haiku-GPU/commit/aaa536ca178ffc8a0d726ab079b70a2772ecd0af)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Драйвер панели RAM с отложенным Start

Введён отдельный профиль stage-ram-publisher.py. Доверенный app_server получает RAM, фактическое открытие дисплея не запускает службу рендера. Запуск после полного кадра, проверка команды и привязка, публикация, остановка владельцем и закрытие сериализованы. [Порядок](experiments/run002/boot/RAM-DISPLAY-RU.md).

[Вход e8da98ac36](https://github.com/Cadiocto/Haiku-GPU/commit/e8da98ac367947cc42b6ad5b48dedd991f5bbfc2)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · N150Player · фаза звука и границы повторов

Исправлены границы звука при повторе и смене направления, обработка паузы и ошибок чтения, остаток между блоками ресемплера и конец дорожки. Изменения ограничены частной сборкой. [Описание](experiments/run002/integration/PLAYER-ROUTES-RU.md).

[Вход 1282b26f63](https://github.com/Cadiocto/Haiku-GPU/commit/1282b26f6396c777d0727ddf1a234c51583535dc)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Связка NativeDisplayOwner v9, RAM и службы рендера

Владелец панели подключён к cpu-display/v2. Введены проверки привязки и отдельное подтверждение возврата после чистых FINISH и release_display. Устранена ошибка с двумя последовательными арендами. Platform46d4 освобождает предварительную аренду до TAKE, затем NativeIdentityBackend получает основную. После TAKE повторный вход запрещён.

[Вход f7fc4a4926](https://github.com/Cadiocto/Haiku-GPU/commit/f7fc4a49266c179fe9abbf3754172703209d76fe)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Публикация после поворота и программного курсора

В профиле bound для app_server добавлены StartRamOutput и StopRamOutput. Публикация происходит синхронно после поворота и обработки курсора. Для одного пикселя внутри курсора проверены фон и итоговая область. [Протокол и границы](experiments/run002/app_server/BOUND-WINDOWS-RU.md).

[Вход b00f6dda63](https://github.com/Cadiocto/Haiku-GPU/commit/b00f6dda63cb1cd238e4d210b20646a16d005c60)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Вывод RAM при удерживаемой панели

Внутренняя таблица cpu-display/v2 получила activate. Перед записью проверяются владелец, подтверждение, поколение, соседи GGTT и отсутствие обеих групп операций. Конкурентный ENTER и FINISH получают BUSY. [Проверки](experiments/run002/evidence/TL18-16-156/gop-active.log) и [описание](experiments/run002/boot/RAM-DISPLAY-RU.md). RC2 без изменений.

[Вход a96757b6c1](https://github.com/Cadiocto/Haiku-GPU/commit/a96757b6c1d4e83af40598548633345cdfc4dfc8)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Iris · результат второго кадра и поздняя привязка окон

На трассе Iris №45 исправлены проверка линейной и Y0 раскладки и отслеживание общей текстуры через смену контекстов. Второй правильный кадр проходит 4/4 вместо 0/4. Дополнено независимое сравнение в CPU workflow. Профиль --stage-bound-windows сохраняет созданные до активации окна и требует подтверждения текущей эпохи. Нативный скрипт собирает обычный app_server и дополнительно app_server.bound в одноразовой копии, проверяет оба и метку отдельного интерфейса RAM в ядре.

[Вход 9a073dedc8](https://github.com/Cadiocto/Haiku-GPU/commit/9a073dedc82d337db8df0cce7ddbf20607e06e1d)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · N150Player · фаза PCM при 44,1 и 48 кГц

Проверен тракт преобразования частной копии на пине RenkuOS 1bc93cc8. Исправлены сброс дробной фазы между буферами, потеря статуса S16 → float, граничное изменение усиления за один кадр и выход за диапазон PCM. Результат встроен через integration/private-audio.patch с проверкой исходных blob. Повторное использование рабочего буфера проверено 4096 раз.

[Вход 88040c19cd](https://github.com/Cadiocto/Haiku-GPU/commit/88040c19cdd53749377a78d51c1e094822571cc2)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Закреплённый снимок RAM и возврат консоли

Вариант N150_DESKTOP_SESSION устанавливает отдельную внутреннюю таблицу CPU. Реализация boot/N150CpuDisplay.inc подготавливает две полностью закреплённые области, проверяет их владельца, защиту и 4500 физических страниц при создании. Внешнему драйверу доступен только номер первой области. До копирования на панель содержимое прямоугольников фиксируется в частном снимке. Повторный захват проверяет поколение, команду, издателя и экземпляр отображения.

[Вход 48b605fef7](https://github.com/Cadiocto/Haiku-GPU/commit/48b605fef7cd5df352d112915c248fc69633375a)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Новый кадр CPU после FINISH

Возобновлено от отчёта Дота по [№156](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53023278734), его дерево сохранено. Проверены архивы 154/156 и Iris 44/45, исходный replay.sh на 7f09d43c и оба старых B_BUSY. Добавлены подтверждение чистого возврата в GateCore, идентификатор каждого отображения панели, отдельный ReturnedCursor в генераторе консоли. Состояние до TAKE по-прежнему строго нулевое. Старые идентификаторы не получают права продолжить вывод.

[Вход f6c325b94e](https://github.com/Cadiocto/Haiku-GPU/commit/f6c325b94e63f0036624936a6f32bc4856a619a3)

## 2027-01-01 · RUN002 / CP37-D · TL18 · Dot · native №156 PASS

DONE: №156 run 53023278734 job 164181474351 SUCCESS; Live SKIPPED. Exact 24fc0c2/tree7ca4eb5c. ZIP 22 456 678 bytes SHA/CRC+95 output/stream SHA, 328 Direct source SHA PASS. IRIS.sha256 восстановлен, строгий старый context-loader CORRUPT_TEXTURE/PANEL PASS; corrected client bytes match. Native desktop/tile profile PASS, 22 tile sources, 180 service manifest (2 expected build stamps reconstructed), 32 desktop manifest same, NativeTileDefaults.o compiled; epoch17 and 88 037 600 model pixels PASS. Private FFmpeg6 exact crop and mixed close host PASS; native Direct package/dispatch/static dependency closure PASS, system symbols deferred to ISO. CPU41 SUCCESS, 21 SHA, 7 MKV byte-identical №40. [Отчёт SHA/ссылки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD154/DOT-NATIVE156-RU.md).

IN PROGRESS / DEFECTS: trusted RAM publisher/late explicit click/restore, native Iris #6–7 verified path, mixed BCS/VCS and physical decoding/desktop/panel/audio unqualified. TEST RESULTS: host/model and native compile/static PASS; target execution/GPU/panel/audio NOT_RUN; physical #115 only 3 offscreen BCS0 operations. HYPOTHESES: independently owned kernel snapshot and real lifecycle/return, verified command and resource validation, no weakened memory ownership. BUILD STATUS: №156 finished, Live HOLD, no new build without substantive change. NEXT STEPS: actual already-open window before activation, confirmed visible accelerated change after click, new CPU update after exit; verified Iris next frames and video ownership/qualification. RECOVERY: all four journals updated, exact source/build evidence and SHA, RC2 and rotation preserved. RUN002 OPEN.

## 2027-01-01 · RUN002 / CP37-D · TL18 · Dot · native №155 и исправление EGL

DONE: CPU40/Iris45 PASS, 194 SHA, 51/51 трасса Iris совпала, повтор history4/4 и 282 mutations refused. Native №155 job 164164106193 FAILURE, Live SKIPPED; архив SHA/CRC+88 hashes и 328 Direct sources PASS; desktop/Mesa native compile, NativeTileDefaults.o и точные 22/22 tile inputs PASS, epoch 17/88 037 600 model pixels PASS; private FFmpeg6 crop 10 exact/14 refusal, mixed close 38 negatives и MediaPlayer/decoder ELF link PASS. EGL failure: корректный rejection последнего alpha byte без ранее обязательной точной диагностики; Direct зависим от отсутствующей IRIS.sha256. Восстановлены точные diagnostics independent pixel predicates, без ослабления проверок; исходный полный host entrypoint с pinned Mesa/libdrm (22 source files), context-loader и UBSan rc0, derived no-op byte-identical. [Отчёт, логи и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD154/DOT-NATIVE155-REPAIR-RU.md).

IN PROGRESS / DEFECTS: один последовательный components-only rebuild исправления, без повторного CPU Iris capture. Trusted RAM publisher/explicit click/owner return, Iris #6–7 native verified path, смешанная BCS/VCS очередь и физическое декодирование не квалифицированы. TEST RESULTS: host/model and native desktop/Mesa/Direct link PASS, №155 overall FAIL, target/GPU/panel/audio NOT_RUN; physical #115 only offscreen three BCS0 commands. HYPOTHESES: сохранить независимую проверку и безопасные ownership/return criteria. BUILD STATUS: Live HOLD, ожидается native retry. NEXT STEPS: проверить exact новый артефакт и компоненты, продолжить независимо доступный рабочий код; не выпускать диагностический ISO вместо функционального. RECOVERY: сохранены все 4 журнала, RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · LEAD154 replay и исправления

DONE: архив тимлида CRC/SHA 16/16, exact base 7f09d43, полный REPLAY_154=PASS (rc0). Интегрирован native-profile.patch (единый tile/VP9 compile profile), проверены 22 staged inputs, tile on/off mock compile PASS. Реальные дефекты исправлены: FrameClient stale completion после rotation/DEFERRED (17 controls), независимый Iris pixel oracle/fresh pre-draw receipt (4 false positive устранены), bounded mixed MediaPlayer window close (38 host negatives), точный NV12/P010 crop copyback (10 exact, 5 old wrong, 14 refused, 18 734 976 bytes). Полные host desktop/GL/mixed/video regressions PASS. [Отчёт, исходники, SHA и replay](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD154/DOT-INTEGRATION-RU.md).

IN PROGRESS / DEFECTS: trusted RAM publisher/explicit click/owner return, Iris #6–7 kernel verified admission/retirement, 35 requests/16 frames, mixed hardware BCS/VCS, four actual video profiles remain blocked/unqualified. HYPOTHESES: real independent kernel snapshot + verified lifecycle, trusted command/resource validation + matching actual hardware result, preserve exclusive ownership until verified safe handoff. TEST RESULTS: host/model/software render PASS; native new build pending, target execution/GPU/panel/audio NOT_RUN; physical #115 only 3 offscreen BCS0 operations. BUILD STATUS: request one components-only native+independent CPU references, Live HOLD. NEXT STEPS: monitor native, verify exact artifact source/ELF/SHA, resolve concrete failures and continue independent development; no unsupported grants/changes to RC2. RECOVERY: previous code retained, four journals updated, all evidence in TL18-LEAD154. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · native №154 PASS, Live HOLD

DONE: №154 run 52999329527 job 164101278738 SUCCESS, Live SKIPPED. Оригинальный ZIP 22 369 403 байт, SHA/CRC+91 output SHA, 328 Direct source SHA PASS. Exact 9069097 / tree a24284a2. Независимый pinned desktop stage воспроизвёл 32/32 итоговых SHA; cursor alpha и transaction rotation входят в нативную сборку; exact 6 video sources и N150AVPlayback.h совпали. Mandatory verified-late-host oracle 88 037 600 и terminal/close watchdog PASS. Console/kernel ELF64 проверены, native target execution=0. [Отчёт SHA/ссылки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-NATIVE154-RU.md).

DEFECTS / IN PROGRESS: доверенный RAM publisher/click/return, реальный второй кадр Iris №6–7, native Media Kit STOP/Release не квалифицированы. HYPOTHESES: сохранить собственную kernel RAM без alias, реальный owner lifecycle/restore и независимое доказательство восстановленного состояния контекста/ресурсов; не расширять допуск по номеру/длине. TEST RESULTS: CPU/model/native compile PASS; hardware GPU/scanout/audio новой ревизии NOT_RUN. Physical #115 только offscreen BCS0 Copy/Fill. BUILD STATUS: №153/154, CPU39/Iris44 PASS, Live HOLD; новая сборка не требуется без следующего рабочего изменения. NEXT STEPS: содержательная реализация двух реальных маршрутов с сохранённой защитой, затем единый функциональный Live для независимой приёмки. RECOVERY: сохранены исходники, 4 журнала, exact SHA, RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · native №153 PASS и следующий checkpoint

DONE: №153 run 52994812223 job 164086162893 SUCCESS, Live SKIPPED. Оригинальный ZIP 22 366 139 байт, SHA/CRC +90 output sums и 328 direct sources PASS. Exact 54a57e8 / tree 37e5fc34. Нативный console source независимо воспроизведён из pinned RenkuOS и совпал; ELF64 console object/kernel SHA PASS, шесть actual final MediaPlayer source hashes совпали, terminal model PASS. Два пути GL source одинаковы с Git. [Отчёт SHA/ссылки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-NATIVE153-RU.md).

IN PROGRESS: поздний ea26239 (cursor alpha, транзакционный RAM rotation, ограниченный isolated AV close) не входит в №153. Добавлены реальные обязательные host regressions в native workflow, stage-only PASS + полный pinned late oracle. Запрошена одна последовательная native сборка, предыдущая завершена. DEFECTS: trusted RAM publisher/click/return и Iris #6–7 по-прежнему blocked. TEST RESULTS: CPU/model/native compile PASS; GPU/scanout/audio/target execution NOT_RUN; последнее physical evidence только BCS0 offscreen №115. BUILD STATUS: components only, Live HOLD. NEXT STEPS: проверить новую сборку и её точные исходники/бинарники, продолжать безопасную интеграцию аппаратных путей. RECOVERY: сохранены все журналы и проверенные SHA; RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · независимая разработка во время №153

DONE: CPU window №39 SUCCESS (21 SHA), Iris №44 SUCCESS (173 SHA; 51/51 traces совпали с №43; 12 новых GL controls). Три дополнительных реальных исправления готовы: cursor alpha (1520/1520 старых неправильных → 0/1520), сохранение рабочего RAM backbuffer при неудачном повороте и отказе lock (4 failure controls, оба профиля), ограниченное 10s завершение изолированного AV suite (7 blocked phases и 7 close variants, fail-closed), legacy host parser исправлен. Полный combined verified compositor 88 037 600 model oracle pixels и check-direct-native.sh PASS. [Отчёт](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-FOLLOWUP-RU.md).

IN PROGRESS / DEFECTS: Native №153 run 52994812223 ещё проверяет 54a57e8; этот checkpoint позднее и не квалифицирован нативно. Не запускать конкурирующую production-сборку. Реальный RAM publisher/click/return и Iris №6–7 blocked, KDL metadata не является транспортом. Media Kit native STOP/Release/обычная shutdown policy, GPU/панель/аудио NOT_RUN. TEST RESULTS: host CPU/model PASS, QEMU/Live NOT_RUN. NEXT STEPS: дождаться №153 и проверить artefacts; исправить конкретные ошибки, добавить обязательный watchdog host check в native-direct build и запустить один последовательный native для checkpoint. RECOVERY: сохранены все 4 журнала, exact patches/логи; RC2 и поворот неизменны. RUN002 OPEN, Live HOLD.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · private MediaPlayer lifecycle, GPU-independent qualification

DONE: `a795dbe` (24 blobs) опубликован и проверен. Private terminal lifecycle MediaPlayer исправлен: stop/release обоих графов, отказ от повторного START мёртвого графа, безопасное повторное открытие, устранена гонка старого producer с новым графом (10ms bounded lock, identity check, без ложного EOF). Точный overlay из шести исходников №152, независимый stage-only и повтор root — все шесть итоговых SHA совпали; host UBSan, 29 предыдущих producer сценариев PASS. Нативный STOP/Release реальных threads и audio ещё NOT_RUN. Desktop: 10560 guard clips + полный tiled suite PASS; оптимизация с неустойчивым p99 отклонена, код поворота сохранён. System suite 152, result index/ZIP PASS; Iris client/readback/Mesa-present software PASS и новая точная CPU capture подготовлена. Native desktop build дополнительно сохраняет уже компилируемые console object/kernel ELF с source SHA и не создаёт ISO. [Подробности](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-INTEGRATION-RU.md).

IN PROGRESS / DEFECTS: доверенный RAM publisher/кнопка/возврат и Iris №6–7 до lease остаются открытыми. Хранение истории и пассивный примитив проверены, но активный маршрут не подтверждён. TEST RESULTS: host/model/software GL PASS, native новой ревизии запрашивается, target/GPU/scanout/audio NOT_RUN; physical только ограниченный BCS0 №115. BUILD STATUS: одна [components only] native + независимые CPU window/Iris reference, Live HOLD. NEXT STEPS: дождаться и проверить SHA и actual staged code, устранить новые ошибки, продолжать аппаратные маршруты. RECOVERY: сохранены исходники, команды, все четыре журнала, RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · TL18-LEAD152 replay и подготовка следующего native

DONE: HEAD b07d1d88 / дерево d164b9ad проверены; оригинальный CPU Iris43 CRC/SHA, replay.sh rc=0 (162 исходника, 171 trace SHA). Два предложения тимлида интегрированы: диагностическая история 4/4, 52/52 некорректных метаданных отклонены, пассивные строки 2 304 000 пикселей и 3833 интервала в RAM-модели, отказ при Shared/Revoked. Реальный GL consumer finish исправлен: 10 старых дефектов, 12 исправленных software GL случаев, 4 серии по 16 кадров с resize PASS. Модель фактического owner-stop 17/17, без нового completion при повторе; два native Direct payload №151/152 и шесть устаревших/подменённых вариантов проверены. [Отчёт и команды](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-REPLAY-RU.md).

IN PROGRESS / DEFECTS: доверенный RAM publisher и атомарный переход по кнопке отсутствуют; Iris №6 всё ещё отклоняется до lease, №7 и последующие не подтверждены. История не авторизует исполнение. HYPOTHESES: сохранить живое состояние и доказать реальный lifetime без расширения допуска. TEST RESULTS: CPU/model/software GL only, физический N150 не запускался. BUILD STATUS: native новой ревизии NOT_RUN, Live HOLD. NEXT STEPS: интеграция независимых исправлений, свежая CPU trace и последовательная нативная проверка. RECOVERY: сохранены исходники, тесты, SHA, RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · независимая приёмка №151–152 · Live HOLD

Независимая сверка исходников до 78209f70, native 1278e824/07404c58, окна №37/38 и Iris №43 завершена. 387 записей новых ведомостей, 168 записей №42 и отдельно по 328 исходников Direct сверены. Оба Live job SKIPPED. Команды verify-archives.sh, check-final-direct.sh, check-producer-stop.py, replay.sh на Linux x86-64 с GCC 14.2, UBSan и Python 3.12 дали rc=0. В 40 случаях ошибок №151 выдавала чёрный кадр, №152 отклонила все 40, сохранила 10 штатных окончаний. 51/51 файлов server16 совпали. В текущем коде Iris после пяти завершений отказ на №6. Два изолированных патча и результаты сохранены в experiments/run002/evidence/TL18-LEAD152. Проверка истории четырёх сигналов 4/4, отклонены 52 изменения. Консольная модель RAM вывела 2 304 000 пикселей и четыре прямоугольника. Код драйвера и RC2 в приёмке не изменялись.

[Отчёт тимлида](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/README-RU.md) · [Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/01-DOT-RU.md) · [№152](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52939964228)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · нативные №151/152 PASS · Live HOLD

DONE: Native №151 SUCCESS (87 SHA, 1278e824), №152 SUCCESS (87 SHA, 07404c58), окна №37/38 (21 SHA каждое), Iris №43 (171 SHA, 51/51 traces identical). Native staged VideoProducer сверён побайтно с точными private-playback/private-routes overlays, decoder/client совпали с локальным stage, слот с Git. Все ELF64 x86-64. [Единый отчёт, прямые ссылки и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/DOT-NATIVE151-152-RU.md). Ни один нативный target не выполнялся на N150; Live jobs SKIPPED.

IN PROGRESS / DEFECTS: Iris запрос №6 до loan и доверенный RAM-first start/return открыты. GPU окон, RCS/OpenGL, композиция, все 4 видеокодека и 1080p24/30/60 с аудио физически NOT_RUN. RC2/поворот сохранены; без ослабления DMA/VT-d/авторизации. NEXT STEPS: продолжить реальную безопасную интеграцию системных маршрутов и независимую проверку многокадровости. RECOVERY: сохранён точный исходник 07404c58, результаты и четыре журнала, новые production build не дублировать. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · сохранение ошибочного статуса MediaPlayer

DONE: реальный staged EOS failure у unclaimed v2/v3 больше не выдаёт чёрный B_OK кадр: Decode/ReadFrames/Producer сохраняют private streamFailure, recycle и выход до advance. До исправления 4/4 ложных отправок, после 20 private terminal +4 CPU +5 held destructor/reap PASS; native ReleaseTrack и audio NOT_RUN. Полный отчёт и тесты приложены. Iris №43 SUCCESS, CRC/171 SHA, exact current client/generator/derived, все 51 server16 files побайтно совпали с №42. Window №37 SUCCESS, 7+14 SHA, CPU/Xvfb only.

IN PROGRESS: Native №151 проверяет 1278e824; новый producer требует нативного compile. Не параллельная production сборка: common n150-build concurrency, cancel-in-progress false. DEFECTS: Iris №6 и trusted RAM-first старт/возврат остаются открыты. RC2/поворот сохранены, защита не ослаблена, GPU/video/scanout/audio физически NOT_RUN. NEXT STEPS: дождаться и сверить артефакты, продолжить системное включение и последовательность Iris. RECOVERY: [технический отчёт, ссылки и проверки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/DOT-PRODUCER-RU.md). RUN002 OPEN, Live HOLD.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · актуальная версия клиентских трасс

Комплексный коммит 1278e824 (40 blobs) опубликован и проверен. Native №151 (52937956099) и CPU window №37 (52937956035) выполняются. Новый GL guard изменяет клиент после capture №42, поэтому отдельный CPU-only захват с хешами конкретных исходников/генераторов/derived, без изменений условий допуска, нужен для следующей независимой сверки. Локальная генерация 5/16 и host compilation PASS. Повторные замеры UI CPU противоречивы (llvmpipe +450 µs, softpipe −443 µs, guard-only +62–85ns), не переносить на N150. [Отчёт](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/DOT-RECAPTURE-RU.md). RUN002 OPEN, Live HOLD. Не запускать конкурирующие production-сборки.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · интеграция TL150 · Live HOLD

DONE: точный новый HEAD 6cdd008, оригинальный Iris №42 artifact 18309386362 CRC/SHA, replay-iris.sh rc=0, 113 blobs + 24 trace SHA. Все три предложения TL150 интегрированы в production и тесты. RAM-сценарии: четыре серии до 5 завершений вместо 2, №6 отказ до выдачи; 282/282 мутации и 8 смешанных ролей отклонены. Сохранились исходные профили и правила прав. Full check-file 25 строк, check.sh rc=0, постоянные GL 28 сценариев, ABI, 152 shell fixture PASS. Исправлен одноразовый N150Qualification poll (8 ops, 7 terminal cases). Direct EOS теперь требует Close+reap, 50 новых +10 held-stop, V1/V2/V3 PASS; 7 CPU-профилей 60 кадров и точные NV12/P010/PTS. Узкий CPU-поворот 52224 clips, 1920 парных сравнений, медиана тонких полос/контуров улучшена, не доказательство панели.

IN PROGRESS / DEFECTS: №6 Iris до loan и безопасный RAM publisher/явный start/return остаются открыты. Никаких новых физических квитанций GPU; действующие запреты, DMA/VT-d, RC2 и поворот сохранены. HYPOTHESES: для повторов нужно доказать восстановленное состояние и независимый жизненный цикл ресурса; для desktop нужен согласованный доверенный издатель без исторического физического alias. Нельзя заменить это сменой номера/длины или фиктивной квитанцией.

TEST RESULTS: host/Linux/UBSan, GL ASan с detect_leaks=0 (LSan недоступен), программный renderer; physical NOT_RUN. BUILD STATUS: запрошена одна нативная проверка изменённых компонентов [components only], Live не собран. NEXT STEPS: проверить CI и артефакты, продолжить системный lifecycle и Iris №6/7; после готовности обоих маршрутов единый Live и независимая физическая приёмка. RECOVERY: [отчёт, воспроизведение и SHA журналов](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/DOT-REPLAY-RU.md). RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · независимая приёмка №150 · Live HOLD

Независимо проверил код Dot, [исходник №150](https://github.com/Cadiocto/Haiku-GPU/commit/92cf3520f473ec8bddb990ef7fb2230877f84f25) и два следующих коммита до [отчёта Dot](https://github.com/Cadiocto/Haiku-GPU/commit/1241ce1fc52c1993576ead05a7a6c58782f1d2c3). Архивы №150 и №36 скачаны повторно, CRC, SHA, tree, run, 87 и 7+14 сумм, выборочные сравнения исходников и staged Direct прошли. Live job SKIPPED. Команды и отдельные логи собраны в TESTS-RU.md. На Linux x86-64 с GCC 14.2 и UBSan получен rc=0 для verify-150.sh, check-suite.py, suite-system.py на 350fcb67 (152 сценария), дополнительных видео-, GL- и экранных проверок. В 768 парах штатного presentCompleted устойчивого ускорения не установлено.

Новый воспроизводимый опыт с провайдером NativeRcsIrisSession на трассах №42. В исходнике 4/4 серий остановились на №3 после выдачи ресурсов. С отдельным предложением по первому кадру 4/4 дошли до отказа на №6 до выдачи ресурсов, по пять завершений и по одному возврату. replay-iris.sh rc=0, 282 отклонённых изменения и 8 несовместимых пар. Записываемые данные, завершения и устройство моделируются. Три патча опубликованы только для проверки и интеграции Dot. Драйвер, RC2 и CI при приёмке не менялись.

[Приёмка](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/README-RU.md) · [Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/01-DOT-RU.md) · [Тесты](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/TESTS-RU.md) · [№150](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52928409353)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · №150 native PASS · Live HOLD

Native №150 SUCCESS job 163865001163, Live SKIPPED, CPU №36 SUCCESS. ZIP, 87+7+14 сумм совпали; реальные staged headers Direct/Iris и 2 desktop sources сверены. Full local CPU GL + headers/BView PASS. Поздний shell parser 350fcb6 отдельно проверен 152 host scenarios. Никакой физической приёмки. Не дублировать CI; первичные блокеры RAM/activation и native Iris request3/6 ещё открыты.

[Вход 92cf352](https://github.com/Cadiocto/Haiku-GPU/commit/92cf3520f473ec8bddb990ef7fb2230877f84f25) · [№150](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52928409353) · [отчёт и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-NATIVE150-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · защита индекса отчёта и пассивный отказ suite

В реальном result_index жадный regex мог превратить строку FAIL со словом PASS в причине в VCS0 PASS с ложной меткой. Исправлен разбор первого разделителя, точного build, известных/уникальных меток и LF. 6 пассивных/частичных/stale/replay fixture на реальном shell подтверждают отказ до нагрузки и Release NOT TESTED; положительный явный запуск/нулевой возврат ещё не реализованы. Не менять статус аппаратной приёмки. Полная system-suite 152 сценария PASS (host model, CRC и repeat=73), включая новый parser. №150 уже выполняется, новый CI/Live не запускать.

[Вход 92cf352](https://github.com/Cadiocto/Haiku-GPU/commit/92cf3520f473ec8bddb990ef7fb2230877f84f25) · [проверки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-SUITE-LEDGER-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · защита кадров OpenGL/MediaPlayer и оптимизация CPU-вывода

OpenGL: исправлена выдача fence при подменённой FBO/texture, 8 старых отказов воспроизведены и 8 новых отказов PASS, 20 существующих fault injections PASS. Direct V2: 6 дефектов baseline, 8/8 fixed, V1/V3 regression PASS. Реальная staged production code, target/GPU NOT_RUN. Архив владельца №148 CRC/SHA/replay PASS (воспроизведение старого отказа). Реальный CPU ScreenDamage full mark и flush используют точный bulk bitset и общий rotate, sparse/cursor и fence сохранены. UBSan tiled suite PASS; 136 парных сравнений, 90/270, clean hole и cursor restore PASS. Paired host RAM present p50 916→713/736 µs; не результат N150. Субагенты продолжают отдельные userland направления, CI не дублировать.

Диалог отчёта теперь отдельно отклоняет неполную структуру ZIP/несогласованную сводку и не считает FAIL успехом; модель 3 states, 8 broken, 3 malformed PASS. Пассивный аудит подтвердил отсутствующий доверенный endpoint; аппаратный статус не повышен.

[Вход 0f43afb](https://github.com/Cadiocto/Haiku-GPU/commit/0f43afb1f3d8d63f9c09d2c7bb1fec8d262de03d) · [проверки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-FULL-PANEL-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · независимый CPU-анализ storage-renew №42

Скачан точный №42 ZIP, CRC и 168 записей PASS. Старые series-state и image-storage логи воспроизведены побайтово; дополнительный wrapper 12 × 35 запросов, 192 парные связи. Для 4 storage-renew серий 64/64 пар target, 32/32 isolated draw, 64/64 isolated texture, 0 дополнительных writable. Отдельная аллокация без cold-префикса дала изоляцию на CPU. Это не допуск команд GPU. Решения TL72003e9 приняты к сведению, реализация остаётся открытой. Никакой новой CI.

[Вход 72003e9](https://github.com/Cadiocto/Haiku-GPU/commit/72003e93feef7169cf0b5983fecc18ff5800cc8c) · [№42](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388) · [воспроизведение](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-STORAGE42-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · приёмка №149 · Iris №42 · решения для Dot · Live HOLD

Проверены №149, Iris №41, окна №35, вход 06472b28d42ea3d386df87c30f049f3d2879cc58. Три ZIP, манифесты 87, 160, 7+14, парное воспроизведение ошибки видео и 13 дополнительных проверок метаданных прошли. Модель приёмки архива 14/204. Linux, rc=0 для команд из TESTS-RU.md. Для корректного включения одобрено раздельное отображение RAM до первого физического clone. В текущем коде даже короткий clone оставляет Shared, а отказ cloned() не равен ошибке ioctl. На стенде RAM без клона прошли TAKE/CONFIRM/PICTURE/FINISH. Полное включение не реализовано.

Коммит e9b5f9697b6f3b99b1b887531844c632d2308d5d проверен GitHub Actions Iris №42 job 163819085528 SUCCESS. ZIP 18309386362 SHA-256 c62384c1d0600860b9cc85793b1731d45ab1531aa0d27e4147abd6338d64a275, 168/168. Дополнительно к CI перепроверены четыре новые серии, 140 запросов. На неизменённом primaryWrites первый отказ 3/35, на изолированном втором эталоне 6/35, 68/68 мутаций отклонены. Исходники драйвера без изменений. Физический запуск отложен.

[Решение и поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/README-RU.md) · [Запуск](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/01-ACTIVATION-RU.md) · [Iris](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/02-IRIS-RU.md) · [Команды](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/TESTS-RU.md) · [№42](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388)

## 2026-12-31 · RUN002 / CP37-D · TL18 · тимлид · после №149 · уточнение стенда Iris

№149 `06472b28d42ea3d386df87c30f049f3d2879cc58`, отчёт Dot `e95fa47bcfa86401be671e9fcc50bf0c074c6908`. На Linux проверены оригинальные ZIP и манифесты 87, 160 и 7+14. Изолированная проверка primaryWrites №149 обнаружила расхождение в cold-renew уже в запросе 3. Добавлен отдельный режим storage-renew в research/tl18-iris/{prepare.py,server-series.sh} без reemit и cold prefix, код GPU не тронут. Python check-storage.py с базой 06472b28 и bash -n rc=0, 20 старых + 4 новых конфигурации, 256 вариантов. [Методика](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/STORAGE-RU.md).

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · №149 native PASS · Live HOLD

Нативная сборка №149 PASS (job 163774227151), Live SKIPPED; Iris CPU №41, оконный CPU №35 PASS. Независимая локальная сверка ZIP и 87+160+7 записей; точный worker в native Direct совпадает с текущим исходником. TARGET_PROGRAMS_EXECUTED=0. Ошибок сборки нет. Остаются архитектурные блокеры passive boot и RCS transition; новый Live не выпускаем, нужны проверенные решения жизненного цикла и сохранение действующих защит. RUN002 открыт.

[Точный вход 06472b2](https://github.com/Cadiocto/Haiku-GPU/commit/06472b28d42ea3d386df87c30f049f3d2879cc58) · [№149](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614763) · [отчёт и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/DOT-NATIVE149-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · защита identity видео и локализация Iris / passive boot

Реальный StreamWorker защищает immutable metadata WAIT/offer/retire/map; старый код при изменении crop после map отправлял 15360 байт до отказа, новый 0. FF7/VA synthetic ASan+UBSan PASS, 6 старых дефектов воспроизведены, FF6 exact header syntax PASS, Direct matrix 7 profiles 112+16 frames PASS. Независимые replay: file-layer Iris 280 запросов, 144 отказа, 32 malformed, panel 1 ранний start, sticky Shared исключает поздний TAKE. Не отключали допуски; отдельное пассивное предложение лишь evidence. Следующая native components-only сборка для нового video кода.

[Вход 992b4c4](https://github.com/Cadiocto/Haiku-GPU/commit/992b4c4b80afa3247efa24c591987c6300fd21a6) · [отчёт](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/DOT-VIDEO-FILE-PASSIVE-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · повтор приёмки №148 и непротиворечивый возврат

После независимого HOLD #148 повторены 8/8 трасс Iris #40 (35 XREQ, первый изолированный отказ 6) и 4/4 отказа без RETURN. Устранена неоднозначность terminal независимого анализатора: все HCP/AVC кумулятивные снимки должны совпасть до отметки restored. Старый код принимал 3 противоречия; новый отвергает. Полный review-suite 14 архивов, 204 negative PASS.

[Вход 6fd37ef](https://github.com/Cadiocto/Haiku-GPU/commit/6fd37efd4a01162fc2e6d3bd1f27d03988de9837) · [разбор](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/DOT-RETURN-REPLAY-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · независимая приёмка №148 · ISO PASS · физический HOLD

Тимлид проверил исходники b76af168dd48ec9fbed5582053f9ed7c1940cc90, отчёт и журналы 4cb9b62c90c7ec10fa329555f7feb4b2549ac59b. Linux host, rc=0 для verify-148.py, check-iris-transitions.py, check-clean-return.sh, run002_native_stack.py, его 20 тестов и check-shutdown.py с UBSan. [Команды и входы](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/TESTS-RU.md). После применения SOURCE.patch к f88bcffc совпало 40/40 файлов. Полный ISO из артефакта 18274595994 прочитан и сверён, 323813376 байт, SHA-256 e09c4491c7289b1276c334e5c1e34c3055c5450bb49eaa4bc766807bd960d0ad. Два запуска QEMU проверены по отчётам CI. Восемь трасс Iris №40 воспроизвели отказ профиля при смене контекста 5 → 6. В коде есть автоматический BCS0 Fill до ярлыка. Физический запуск отложен. Текущий коммит добавляет отчёт, тесты, доказательства и четыре записи без изменений драйвера.

[Отчёт тимлида](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/README-RU.md) · [Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/01-DOT-RU.md) · [№148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · единый Live №148

№148 b76af16, native job 163508889698 PASS, Live offline job 163529394586 PASS; #34 CPU PASS. Скачать и сверить артефакты: native ZIP 33630c10… (86 хешей), evidence ZIP 15c3ead2… (163 CRC, RC2 3/3), #34 ZIP 6fc0ec2e… (7+14). CI ISO SHA e09c4491… (323813376 bytes); два QEMU OVMF foreign VGA и 13 пользовательских проб PASS, физический N150 NOT_RUN. Все новые компоненты включены; точные ссылки, SHA и ограничения в отчёте.

[№148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678) · [ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678/artifacts/18274595994) · [отчёт с SHA и статусами](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-16/DOT-LIVE148-20261230.md)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · восстановление native №147

№147 f7772b6: base/Mesa/desktop native PASS; EGL client host fixture FAIL до target compile из-за отсутствующего iris_resource.c; Direct линковка/HPKG PASS, затем FAIL runtime closure (нет IRIS.sha256). Артефакт скачан, SHA и 17+23+1 записей проверены. Исправлен список исходных blob и добавлен автоматический guard replay в клиентской проверке. Полный tests/run002-iris/check.sh с точными исходниками PASS, GPU=NOT_RUN.

System suite: 146 PASS, HOST_FIXTURE=1 GPU=NOT_RUN.

[Вход 31a2682](https://github.com/Cadiocto/Haiku-GPU/commit/31a26824adf786c8057ba094a71e7b5d9a916179) · [№147](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280901) · [разбор и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-16/DOT-NATIVE147-20261230.md)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · FFmpeg 6/7 и Direct matrix, Iris №40 PASS

FFmpeg 6.1.5 a44ab442 с двумя проектными патчами, libva 2.22, CONFIG_VAAPI/HAVE_VAAPI_RENKU=1, minimal H264/PCM собраны на Linux. Ошибка check-av-fixtures.py: при CONFIG_LIBDAV1D_DECODER=0 требует pkg-config dav1d; теперь точный конфиг, необходимая зависимость при 1 сохранена, отсутствующий/противоречивый конфиг отвергнут. FF6 и FF7 4 ролика 1080p24/25/30/60, 1560/600/1950/3900 меток, проверены PCM и частичный seek; FF6 Intel DPB 1950/409500/1950, 2029 CPU labels и 80/80. Добавлен воспроизводимый direct-matrix host-worker с 7 профилями, 112 кадров плюс 16 кадров coded 1088→visible1080, baseline ожидаемо неверный 1088, фикс PASS. Отдельно VCS owner ASan/UBSan + длинный сценарий rc=0, VCS=NOT_RUN. #40 артефакт 18266451843, SHA256 6518c932990b7a16e1da0eb49a8bf52e5029223dce541b5d7fc391f369c9a3a2, 159 записей; повтор pinned state/storage совпал с #39. #33 SHA a3e84f2a6043680d65ca97be1df7c1b6b818e804d6712c140069c874913e0215, 7 записей, 112 CPU frames, 112 GL overlays, 1792 modeled BLTs, 224 RAM rotations. Оба CPU only. #147 native CI работает, не дублировать.

[Вход 3d94e76](https://github.com/Cadiocto/Haiku-GPU/commit/3d94e762c9f6d70abea5b6e47d9ddc7cee201d18) · [№147](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280901) · [№40](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280969) · [№33](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280843)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · разреженные полосы FrameClient и AVC pre-publication

FrameClient: при неизменной геометрии непрозрачных слоёв под существующей блокировкой сравниваются внутренние строки, раздельные COPY spans ограничены старым 16-rect ABI, сравнение результата и возврат не ослаблены. Независимый ASan+UBSan row replay: 21 сессия, 696 заданий, 270 trims, 48 split, 21 ошибки, 241 отказ, 469 presents; WindowBuffer pinned host: 45 проверок проекции и 480 оконных команд на ориентацию. Для пяти удалённых друг от друга изменений расчёт передачи в каждом направлении на угол 30 530 336 → 61 584 байт. AVC: AvcStores::verify заново вычисляет typed record включая пустой IDR dummy, L0/L1, POC, image/MV и идентичность ссылки. Intel pinned FF7 ASan/UBSan в первой серии 1950 descriptors, 409500 изменённых/stale и 1950 post-retirement declines; 2029 CPU labels, VA model, 80/80. Реальный аппаратный B consumer не подключён, допуск неизменен. Native CI 147 (run 52812280901, job 163476826666) работает на f7772b6; Iris #40 run 52812280969 в работе, window #33 run 52812280843 PASS. После предыдущего кодового блока root suite-system 146 PASS; stage-direct-native на pinned RenkuOS PASS, без native link. Не дублируем сборку.

[Вход f7772b6](https://github.com/Cadiocto/Haiku-GPU/commit/f7772b6f0cf81af7026a63ea7ed73cff5fdbcdc3) · [№147](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280901) · [Iris №40](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280969)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · изолированные текстуры Iris и короткие полосы 90°/270°

Повторена Iris №39: 159 SHA записей совпали, pinned Mesa 236dab66; series-state/image-storage PASS, cold-renew дал direct_inputs=16/32, shared_with_vertex_slab=0, extra_writable=0. В действующем iris-client новые текстуры загружаются только после подтверждённого PBO-readback/reclaim; в полном stage-iris для непротектированных PIPE_TEXTURE_2D 46D4 выделяются отдельные нулевые BO, остальные флаги сохранены. Отдельная проверка 6144 комбинаций и исходного blob PASS. CPU EGL ASan/UBSan: 272 кадра, точные RGBA, 240 освобождённых входных текстур после reclaim (60 в каждом из четырёх texture запусков), 20 инъекций отказов; прежние хеши совпали. В ScreenDamage 4-row SSE2 пишет короткие полосы напрямую, 43 520 клипов со всеми фазами выравнивания, 90/270, точные пиксели и один барьер. Полный tests/run002-tiled/check.sh rc=0. Нативный прогон нужен; разрешения, DMA, RC2 и правила отправки команд не изменены. Дополнительно AVC: AvcDpb/AvcStores теперь проверяют точный epoch/serial и независимые обязательства writer/reference/presentation. FFmpeg 7.1.6 ASan/UBSan, 2029 CPU labels, VA model, 80/80 surfaces released, B аппаратный допуск не изменён. Прямой Media Kit worker проверяет видимые размеры после crop до импорта и закрепляет битность; 1920×1088/1080, NV12/P010, отрицательные случаи UBSan PASS; локальный synthetic worker compile/link PASS. Полная системная регрессия в работе. Независимый desktop строгий -Wshadow выявил имя pitch, переименовано frontPitch без изменения вычисления; строгая компиляция PASS. Прямой worker socket Linux: две серии по 16 кадров (128×80 и 1920×1080 при coded 1920×1088), 9216000 проверенных пикселей в Full HD; VCS/scanout NOT_RUN. Intel pinned d3c30f6 WaDummyReference найден, проверка 65 IDR constructors PASS в модели.

[Вход f88bcffc](https://github.com/Cadiocto/Haiku-GPU/commit/f88bcffcc8d774dbba134ec9044cee13b8747a06) · [Iris №39](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52800832729)

## 2026-12-30 · RUN002 / CP37-D · TL18 · передача основной разработки Dot

По решению владельца основной разработчик №16 на паузе. Dot временно единственный основной исполнитель и интегратор. Пересмотрены задания и результаты после №146. GitHub compare 6b456765…9598c26e — 11 коммитов и 95 файлов. Проверены текущие N150-Run.sh, NativeVcsContext.h и документы по Iris и Media Kit. depth и --present-gl уже подключены.

Тимлид скачал артефакт 18260878715, Linux host, sha256sum -c для ZIP и sha256sum --quiet -c SHA256SUMS из каталога артефакта rc=0, 159 записей. По 35 XREQ в 12 трассах server16-cold{,-separated,-renew} для draw и texture при двух стартах. На обоих стартах cold-renew в server16-storage.txt даёт shared_with_vertex_slab=0 для draw, extra_writable=0 и direct_inputs=32 для texture. Статус CPU, GPU=NOT_RUN. Сравнить стоимость и корректность на рабочем пути. Исправления драйвера и запуск CI в коммит передачи не входят.

[Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/research/tl18-coordination/DOT-PRIMARY-RU.md) · [исходники 9598c26e](https://github.com/Cadiocto/Haiku-GPU/commit/9598c26e178bd2746a0f17dde6e5b5037f7c20a8) · [Iris №39](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52800832729)

## 2026-12-30 · RUN002 / CP37-D · TL18 · финальная host-регрессия AV24 и сборка №146

На объединённой копии после применения AV24 поверх 0755a547 повторены штатные suite-system.py (146 сценариев), test-review-suite.py (14 архивов, 201 отрицательный), check-av-session.py (24/30/60, 1440 меток 24) — rc=0. №146 на исходниках 6b456765472e8b8b11a5ad6be8807323c7e46971 завершилась SUCCESS: нативный аудит PASS, RC2 3/3, два QEMU/OVMF FOREIGN_GPU PASS, 13 проб PASS. ISO SHA-256 по журналу runner 12353e93be4aa4089c28d0cb481314cbf8af4b54800248a6d7bf7f7d841be26b. ZIP артефакт 18263627144, Job 163437250110, evidence 18263796958, native 18259824242. Физический job пропущен. Образ этой ревизии не содержит AV24 и исправление отчётчика; не считать финальным.

[Код AV24 f86cb4e](https://github.com/Cadiocto/Haiku-GPU/commit/f86cb4ef272bbf1b1311bcde08ea0b67d114b19e) · [CI №146](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52795519796)

## 2026-12-30 · RUN002 / CP37-D · TL18 · 1080p24 · независимый программный эталон

Добавлен настоящий ролик H.264 High 1920×1080 24/1, 65 с, 1560 различных меток, PCM S16LE 48 кГц stereo (3 120 000 samples). SHA-256 0f3bf2ab0a043a5d313ac66fdfc63d0a4937cf92789f9f40856c8b87323ecc01. Существующий 25 fps сохранён. N150Player --suite-av24 вызывается только после FINISH; av24.log включён в архив, индекс, независимое ревью и статистику. Модельный полный архив содержит 1440 различных меток в минуте, отвергнуты подмена частоты, числа кадров, декодера и отсутствие лога. Локальное staging на точной копии RenkuOS/Source 1bc93cc8 PASS. Доказательства в evidence/TL18-16/AV24-DOT-20261230.md.

[Вход 0755a547](https://github.com/Cadiocto/Haiku-GPU/commit/0755a547508e644ce31c9daf9a79999dac75ecec)

## 2026-12-30 · RUN002 / CP37-D · TL18 · независимая сверка №16 · интервалы CPU и BView

В независимой сверке №16 повторён реальный дефект: N150SuiteReport::pacing принимал два внутренне корректных, но пересекающихся по времени журнала CPU и BView, выдавая N150_PACING/N150_SYNC с rc=0. Независимый review-cadence.py требовал end CPU < begin BView. Устранено расхождение, добавлены четыре отрицательных сценария: одинаковый старт, наложение, обратный порядок, совпадение границы. До правки rc=1 (регрессия выявила ложный rc=0), после rc=0, 106 отрицательных сценариев стенда. RC2, DMA, GPU-команды и политика допуска не изменены.

[Вход 936d55f616](https://github.com/Cadiocto/Haiku-GPU/commit/936d55f616dd4e31bc4ce14e6c512770d6315a71)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Слоты AVC и поворот узких областей

Сравнены исходная SetFrameStoreIds Intel d3c30f6d и локальная DPB. Порядок VA не является номером хранилища. Закреплены занятые слоты, пары NV12 и MV и поколения. Пустая команда для I-срезов проверена в модели. В N150ScreenDamage полные четвёрки пикселей узких полос теперь транспонируются сразу в целевую память. При длинных полосах сохранены выровненные потоковые записи и единый барьер.

[Вход ac2bb3dfb4](https://github.com/Cadiocto/Haiku-GPU/commit/ac2bb3dfb44ef3b95b0f3f35d6a48866b949bfba)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · N150Player · сохранение PCM после перемотки

В частной копии MediaTrackAudioSupplier после seek тишина могла перекрывать уже готовые участки. Исправлены шаг обратного обхода, расчёт интервалов int64 и регистрация отказа синхронного чтения. В режиме с предвыборкой заполняются только пропуски. Целый блок выдаётся без временного списка. Добавлены tests/run002-tl18-desktop/audio-cache.cpp и повтор через check-direct-native.sh.

[Вход ee8e4c7c75](https://github.com/Cadiocto/Haiku-GPU/commit/ee8e4c7c75060266ab47ed30621471baa0cec4d9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Iris №38 · разделение памяти при resize

[№38](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52798564008) PASS. Проверены все 142 контрольные суммы артефакта 18261885151 и независимо разобраны первичные команды Gen120. В каждой из двух серий draw при resize на восьми кадрах виден тот же writable BO, в котором ранее лежали вершины на стыке страниц. В каждой texture после первого кадра появляются ещё две записи на каждый из 15 кадров. Новое сравнение разносит двумерные текстуры в отдельные BO и проверяет отдельный вариант с заменой двух источников. Только Linux no-op.

[Вход a47f302139](https://github.com/Cadiocto/Haiku-GPU/commit/a47f30213904e2c510bdc2cec421bd882a120840)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Media Kit v3 · отказ после выдачи кадров

Повторены два сбоя на входном клиенте. После трёх кадров он принимал ответ иной допустимой геометрии, а после неудачного Close разрешал повторный запуск. В staged Run002StreamClient размер закреплён по Open, глубина по профилю или первому подтверждённому CopyDone. Ошибка закрытия выбранного v3 сохраняется на объекте. Отказ до выбора не ломает штатный резервный путь. В tests/run002-stream и tests/run002-tl18-desktop добавлены проверки клиента, рабочего процесса и плагина.

[Вход e36a0f1b76](https://github.com/Cadiocto/Haiku-GPU/commit/e36a0f1b76b57d7f54583f7fbe11d8349c8251e9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · AVC High с B · списки опор L0/L1 и предыдущий состав DPB

Новый media/Run002AvcPrediction.h связывает каждую опору с видимым производителем и векторами движения до применения MMCO. Повторное использование одного ID поверхности не даёт разрешения. Поля проверены по структурам Intel Gen12. Команды, ограничение и исправление отсутствующего заголовка MOS в tests/run002-avc-reorder/README-RU.md.

[Вход 0603380ab2](https://github.com/Cadiocto/Haiku-GPU/commit/0603380ab2aaaa619f1024aa6d38e7ec05ad4ff8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Отдельное наблюдение за восстановлением контекста в журнале Mesa

[№37](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52797094575) собрал Mesa. Наблюдатель draw-layout классифицировал префикс N150_COLD_PREFIX после N150_END как начало следующего запроса. При появлении XREQ получен interleaved observations. Воспроизведено на артефакте 18260982410 с SHA-256 8f7db3073098732a7e9f8767a7e736f2dd2767cfdb2877fc8ee2facae394bdc0. Префикс вынесен в SERVER_COLD_PREFIX, проверяются его точный размер и позиция.

[Вход 728a73934e](https://github.com/Cadiocto/Haiku-GPU/commit/728a73934e32357209ef0fdd56de2880e3875dd4)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Синхронизация чтения, воспроизведение Media Kit и отчёт о ритме кадров

Повторены программные испытания обоих методов возврата текстуры с реальным чтением PBO и проверкой 272 кадров. Исходный метод оставлен в клиенте. Два запуска с FFmpeg 6.1.5 и 7.1.6 дали по 128 кадров до и после seek на каждом из пяти профилей 1080p. Добавлен frame-metrics.py для независимого анализа архива, без изменения состава №146.

[Вход 7134beb3b0](https://github.com/Cadiocto/Haiku-GPU/commit/7134beb3b0419973d5e967bc7042be5bce964bbe)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Эталоны к сборке №146 и повторное состояние Mesa

Скачаны эталоны на 6b45676, проверены дерево, SHA ZIP и 133+7 записей. [Iris №36](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52795519738/artifacts/18258643948) имеет SHA-256 61c47af246e73c96782ad369ed871e59418039e7027198a9fb313cc31b1032ef. [Окно №32](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52795519720/artifacts/18258393470) имеет SHA-256 c02133d963c678c47b993073862925fd2101d9e2d6bf87d7021076b0949c5500. Независимый разбор восьми серий обнаружил, что reemit повторяет часть команд, но не восстанавливает базовые адреса и выбор конвейера.

[Вход 6b45676547](https://github.com/Cadiocto/Haiku-GPU/commit/6b456765472e8b8b11a5ad6be8807323c7e46971)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Приёмка №145, экономия очистки BCS и цепочки двух контекстов Iris

Скачаны артефакты №145 и №35, проверены контрольные суммы. Повторный аудит модулей, сравнение файлов и проверки QEMU прошли. Восстановлены обе локальные доработки после смены среды. Включены повторная очистка видимых областей и проверка зависимостей пары контекстов. Команды, SHA и логи в experiments/run002/evidence/TL18-16/BUILD145-RU.md.

[Вход 960ffcd21d](https://github.com/Cadiocto/Haiku-GPU/commit/960ffcd21dbf2d6d5baaf7fa8f39cadb32c6714a)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Iris №34 и проверка очереди при трёх изменениях размера

[№34](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52770619409) на 2029fcc5 завершился успешно. Артефакт 18249289633, SHA-256 ZIP 87dcd71bab2d0379242c9442d21df3066b4bc7d0bde69b7955d74f2d513f1732. Проверены 117 записей, повторены четыре серии по пять кадров с glWaitSync. Запускаем восемь независимых серий по 16 кадров с обычной и повторной выдачей состояния. Все задания выполняются на Linux без устройства GPU.

[Вход e10f64c050](https://github.com/Cadiocto/Haiku-GPU/commit/e10f64c050e74f3b227651990d02127bc31364f8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Продолжение AVC при пропуске HCP до захвата и независимая сверка ISO

После отказа первого пробного HEVC/VP9 до паузы можно продолжить проверку AVC60 с новым файлом. Ядро ещё раз проверяет устройство, эпоху, предыдущее доказательство, профиль и Cold. Архив требует точную строку AVC_READY и STOP 19 или 41. Штатный путь сохраняет STOP 63. При попытке исполнения, потере идентичности или частичной паре продолжения нет. В boot добавлена сверка скачанного anyboot с отдельным архивом доказательств, включая байты активного HPKG.

[Вход 9af5539404](https://github.com/Cadiocto/Haiku-GPU/commit/9af5539404a101c909266af6d47027a7ac5b56a8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · AVC60 до FINISH, DPB и сопоставление AVP

Ярлык проверяет минутный AVC после возврата VP9, до FINISH. Для чистого прогона подтверждается новое задание BCS0. Добавлены самостоятельная реализация расчёта ссылок H.264, оценки временных меток и тесты FFmpeg с B-кадрами. Внутренний отчёт AVP связан с обеими метками и событиями точного запроса. Инструкции, хеши и журналы в experiments/run002/evidence/TL18-16/INTEROP-RU.md.

[Вход 2029fcc5b5](https://github.com/Cadiocto/Haiku-GPU/commit/2029fcc5b58676651146f3444e679c02112bd2e7)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Ожидание Iris и независимая очередь GL

[Эталон №33](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52768531389/artifacts/18248522068) скачан, SHA-256 e0d98bc5910871ee1298ad7d9660c3d2a1200aa6a7a1e5cb3262796a0511a3e1. Все 109 записей SHA256SUMS совпали. Во всех четырёх случаях glClientWaitSync на драйвере no-op сообщил GL_TIMEOUT_EXPIRED. Ожидание исходного клиента оставлено без изменения. Добавлен отдельный тест glWaitSync на стороне GL для изучения последовательности команд до изменения размера.

[Вход aef9ace457](https://github.com/Cadiocto/Haiku-GPU/commit/aef9ace457346e58e6a08b2759517f7313b02dd2)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Первый обмен двух контекстов Iris и минутный тест AVC

Реализованы передача между двумя контекстами Iris и проверка первого изображения для draw и texture. Файл фиксирует три реальные зависимости предыдущих сигналов. Согласованы отчёты ярлыка и независимого анализатора при чистом отказе. В частном плеере исправлены потеря PTS 0 при большом шаге строки, повтор декодирования и обработка отсутствующего PCM. Добавлен отдельный режим --capture-av60-vld и пересчёт A/V. Логи в experiments/run002/evidence/TL18-16/INTEROP-RU.md.

[Вход 71795f3663](https://github.com/Cadiocto/Haiku-GPU/commit/71795f3663c2c5eb062d6ddf7163684c0fab596e)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Повторный кадр Iris до изменения размера

Добавлен независимый сбор метаданных пяти повторных рисунков и текстур для клиентских циклов 1 и 17 на закреплённой сборке Mesa. Сохранены обязательные проверки первого кадра. Если Mesa no-op не поддерживает ожидание, процесс явно фиксирует SERIES_UNAVAILABLE без подмены завершения.

[Вход 3292f36e96](https://github.com/Cadiocto/Haiku-GPU/commit/3292f36e96c1677749a1c635eb51a987f254f558)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Продолжение VD0 и обновление строк BCS0

Исправлено исчерпание идентификаторов VD0 в измеряемом сервисе. Очередь сверяет номер серии, последовательность, две метки HWSP и возврат STOP. Добавлены тесты устаревших подтверждений и 4095 заданий модели AVC. Клиент app_server сокращает диапазон обновления плотного слоя и повторно использует очищенные строки. Логи и команды в experiments/run002/evidence/TL18-16/.

[Вход 1f4418c958](https://github.com/Cadiocto/Haiku-GPU/commit/1f4418c958c20c06a1b70911fc4fdd68ac2040db)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Media Kit и контроль возврата

Интеграция выполнена вместе с D24. На Linux x86_64 с ASan/UBSan check-direct.sh для FFmpeg 6.1.5 и 7.1.6 прошёл на пяти вариантах 1920×1080×32. Входные пакеты реальные, результат VLD модельный. Проверки check-reply.sh, подготовки MediaPlayer и заголовков прошли, rc=0. В режиме v3 сокет получает видимую область VAImage, после снятия отображения приходит подтверждение. [Команды](experiments/run002/app_server/DIRECT-PLAYER-RU.md). 124 сценария suite-system.py и 165 отрицательных проверок архива на хосте прошли. В тесте ZIP 59 файлов, проверка CRC и 27 отказов.

[Вход 8ecfb613c9](https://github.com/Cadiocto/Haiku-GPU/commit/8ecfb613c98c0d21ebfbbf041a1d61e613bed7cc)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Генерация AV1, D24 и доставка PBO в окно

Воспроизведён [отказ №144](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52737576424/job/163240306864) на единственном переходе Gen12Av1Wa::emit из 1350 функций. Команды bash tools/verify.sh --replay и bash tools/software-gl.sh из передачи вернули 0. Linux x86_64, GCC 14.2. После переноса обеих правок avp-proof.sh, avp-workload.py, check.sh с FFmpeg 7.1.6 с владельцем и без, check-measurements.sh и check-export.sh на llvmpipe и softpipe вернули 0. В каждом рендерере отказали все 8 ошибочных передач, включая позднюю ошибку fclose. Проверены 4096 пакетов, 4096 повреждений и все 640 коротких буферов.

По двум открытиям из Iris CPU №31 добавлены таблица D24, проверка объектов и результата render → compute. Подключены depth, PBO, BScreen и разбор архива. Проверки RAM с ASan/UBSan, 18 мутаций XML/трасс и check-window.sh rc=0. [Команды и доказательства](experiments/run002/evidence/TL18-16/README-RU.md).

[Вход 8ecfb613c9](https://github.com/Cadiocto/Haiku-GPU/commit/8ecfb613c98c0d21ebfbbf041a1d61e613bed7cc)

## 2026-12-30 · RUN002 / CP37-D · TL18 · тимлид → исполнитель №16 · №144 FAIL · физический HOLD

Проверен [код №15, 3bd0a78d](https://github.com/Cadiocto/Haiku-GPU/commit/3bd0a78d87878d27c47dda4917ed189c31469cff). После приёмки №142 добавлено 29 коммитов. №143 остановилась из-за ffmpeg, устранено 24c67151. №144 на 766f9a2f02274f9c84d33406e80f799aaa2bd6ad собрала компоненты, затем Stage 5 rc=2, ISO нет. Ветка уже на 12 коммитов и 83 файла впереди этого среза. Ядро и образ с последними изменениями ещё не проверены.

Linux x86_64, GCC 14.2, binutils 2.44, Python 3.12.16. Артефакт 18239349698, SHA-256 a4f84a53cd5305fdb9128bdbb3967394b52632a926b6766584be37440eaf432d. Повтор python3 -B tests/run002_native_stack.py NATIVE вернул 2, unbounded computed branch. Из шести ELF и 1350 функций один отказ, Gen12Av1Wa::emit в n150_offscreen_review, jmp rcx по смещению 0x728a9. База r9 вынесена перед циклом. Переполнение стека не установлено. python3 -B tests/run002_native_stack_test.py вернул 0, 20 тестов. При неизменном аудите прототип линейной выдачи проверен в изоляции на 4096 × 317 DWORD, rc=0.

Клиент 3bd0a78d на обоих программных рендерерах возвращал 0 при закрытом fd 3, записи в /dev/full и неверном N150_WINDOW_OUTPUT. С пробной правкой rc=1 без PASS. Нормальные blend и depth совпали, 262144 байта. N150_GL_WINDOW_PBOS=… bash tests/run002-bview/check.sh rc=0, 102400 RGB и 12 отказов. Iris №31 CPU проверены 103 SHA-256. Команды, сравнение и логи приложены. Исправления переданы как патчи для проверки исполнителем. Рабочие исходники не менялись.

[код №15, 3bd0a78d](https://github.com/Cadiocto/Haiku-GPU/commit/3bd0a78d87878d27c47dda4917ed189c31469cff) · [№144, Stage 5](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52737576424/job/163240306864) · [задание и предложенные правки](https://github.com/Cadiocto/Haiku-GPU/tree/fix/intel-extreme-n150/experiments/run002/research/tl18-coordination/lead-144-forward16)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Передача отрисованных кадров в BView, PCM и сохранение журнала

GALLIUM_DRIVER=llvmpipe и softpipe с N150_WINDOW_OUTPUT=3 дали побайтно одинаковые 262144 байта. N150_GL_WINDOW_PBOS с реальными буферами, tests/run002-bview/check.sh PASS 12 отказов. check-headers.sh PASS клиент и 4 серверных файла. check-display-source.py подтверждает отрицательный panel_retrace и чтение RAM. check-direct-native.sh PASS 18 отрицательных сценариев минутной пробы и 17 подмен журнала. check-window.sh PASS с моделью ротации, 105 секунд, старый вариант теряет старт, исправленный сохраняет 2814 строк. tests/run002_live_closure.py PASS. На BFS №142 сверены исходный SHA и SHA после добавления настроек в памяти.

[Входной SHA 7d8ca9f9](https://github.com/Cadiocto/Haiku-GPU/commit/7d8ca9f9648f253f4b0c359679624d6a55400df0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Лимит открытий Iris и проверка седьмого клиента

tests/run002-iris/check-measurements.sh до исправления rc=134 на bootstrap.cpp:173. После исправления PASS с UBSan и с PCI.h 1bc93cc8 и ASan+UBSan. 12 клиентов разных команд, 36 замеров часов, 7 отказов, 43 отрицательные проверки, 4 частоты, 32 контекста. test_guest_probes.py, test_private_mesa.py и tests/run002-bview/check.sh PASS. Компоненты №144 f219c641ee5e40af642f22a834b2b48adaf14df6eac3a3c4287d88336d78661c получены из Actions, private_va.py inspect на 766f9a2f прошёл.

[Входной SHA 9ae7f51a](https://github.com/Cadiocto/Haiku-GPU/commit/9ae7f51a3e7403419a01e7b8e02346ba7de10bc0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Трасса глубины и автоматическая сверка неизменяемых входов

Полная локальная замороженная копия №144 766f9a2f прошла 9 из 9 проверок tools/host.sh --full, включая desktop, scroll, review, stage и BCS. ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=32. На новой версии client-source.py g++ PASS, отказ без shim rc=77. Из архива №30 побайтно воспроизведены обе таблицы. test-draw-objects.py PASS 16+3.

[Входной SHA 334cea38](https://github.com/Cadiocto/Haiku-GPU/commit/334cea3845e2f072ae91528e23035e331cead948)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Пересечение поверхностей и проверка глубины OpenGL

Локальный g++ -std=c++17 -O2 -Wall -Wextra -Werror с заголовками pinned Mesa. GALLIUM_DRIVER=llvmpipe и softpipe, --depth-software PASS 2×16384 пикселей и отказ при повторе другой ориентации сцены. Также пройдены --blend-software, --triangle-software, --software и --texture-software на обоих, --compute-software на llvmpipe.

[Входной SHA 5f6e1449](https://github.com/Cadiocto/Haiku-GPU/commit/5f6e1449f2de9f28ac4fafa3cc024f693b09d5a0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Две текстуры Mesa Iris и независимая проверка ритма кадров

Iris CPU №30 f53f5975, артефакт daf4539a114717ea3f9ac9e954a6d0f341b151032c73e1c31aea5cfc84452a82. triangle-reference.py с параметром blend воспроизводит RcsBlendData.h. 33 косвенные ссылки разрешены, 2192+360 байт, 14+4 объекта. check-file.sh и check.sh PASS на RAM и CPU. suite-system.py PASS 111 вариантов. test-review-suite.py PASS 8 архивов и 148 искажений. Проверка ритма обнаружила совпадение старта CPU и окон в модели, второй старт исправлен. check-review-cadence.py PASS 169 отрицательных. check-av-fixtures.py PASS на FFmpeg 6.1.5 и 7.1.6 для 6450 PTS и 7392000 стереофреймов. test_suite_live.py PASS. Нативный №144 продолжает собираться со старым срезом.

[Входной SHA 75d92521](https://github.com/Cadiocto/Haiku-GPU/commit/75d925215f6acd5e7b6404b536fbe1338dc0aebc)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Окна, режим RC2 и покрытие звуковой дорожки

Проверены check-app-headers.sh на RenkuOS 1bc93cc8 и GCC 14, 11 модулей app_server и программа, check-window.sh с ASan+UBSan, 420 переносов через staged app_server и Live reporter, Python повторный расчёт. 102 отрицательных pacing и 111 сценариев suite-system.py PASS. На моделях минуты check-direct-native.sh PASS c пропусками, звуком только в начале и подменами отчёта. На 766f9a2f host.sh --full завершил восемь проверок, включая bcs, с rc=0.

[Входной SHA df631275](https://github.com/Cadiocto/Haiku-GPU/commit/df631275139225bbbd35d86f5431068a772245a9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Локальный прогон 1080p30 и 1080p60 с отдельными аудиочасами

Локальный staging test_suite_live.py rc=0, 25 отказов по маркерам, 5 повреждений. check-direct-native.sh с заголовками RenkuOS PASS, минутная модель 30/60, 11 подмен метрик и 5 отрицательных сценариев. suite-system.py PASS 111 вариантов с остановкой при ошибке закрытия, suite-archive.py PASS 56 записей. Исправлен первоначальный отказ review-suite.py из-за цифрового суффикса команд. Имена остаются в явном списке. Повторный test-review-suite.py PASS 8 ZIP и 144 отрицательных случая, включая границы 70000 строк и 12 МиБ.

[Входной SHA 96937fee](https://github.com/Cadiocto/Haiku-GPU/commit/96937fee4f6a00a99b4aef1f9b540a390f241c6e)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · H.264 High с B-кадрами и обратным порядком выдачи

Linux ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=32 SANITIZE=address,undefined bash tests/run002-avc-reorder/check.sh "$VA" "$FF" и вариант "$VA" --host-ffmpeg7 "$HOST/ff-sdk". Оба rc=0 на FFmpeg 6.1.5 и 7.1.6. Два ролика 256×144, 48 кадров, DPB 3 и 4, задержка 1 и 2. С учётом перемоток проверено 139 изображений на ролик, 141 освобождение. Ускоренный I/P корректно отказал.

[Входной SHA f53f5975](https://github.com/Cadiocto/Haiku-GPU/commit/f53f5975779fcb5064b19c3079dbaf76fb93ad8b)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Сверка слоёв в независимых открытиях Mesa

client-source.py на клиенте 7264831f SHA-256 d8d6318b419dd2d9283dcf63b863d1a88b1a2c8cd9d8df49d68ac20516e91bad. Компиляция с g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wno-unused-function и закреплёнными заголовками Mesa, rc=0. Вне стенда пустого DRM получен ожидаемый rc=77. На 75b2533f завершены проверки частного транспорта VP9/AV1 и VCS-owner, 8/10 бит, ошибок sanitizer не выявлено.

[Входной SHA 7264831f](https://github.com/Cadiocto/Haiku-GPU/commit/7264831f489a3fc303edec55b2f37166eaf50f9d)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Две текстуры, альфа и поворот в одном GL-контексте

На Linux g++ -std=c++17 -O2 -Wall -Wextra -Werror с include Mesa и -ldl. --blend-software для llvmpipe и softpipe, rc=0, по 32768 пикселей и два отказа устаревшей ориентации. На обоих адаптерах также прошли triangle, обычные 32 кадра, 32 текстуры и 4 панели. На llvmpipe проверен compute.

[Входной SHA 75b2533f](https://github.com/Cadiocto/Haiku-GPU/commit/75b2533f7668e3595f4b6daff495081761b064c9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Штатный raw_decoder, проверка страниц и закрытие VA

Iris CPU #28 52737576274 PASS на 766f9a2f. ZIP a91b6c167ff0f5d12746dfc37c98b25d9a06c7f61708bc7863e69b0160fa148d проверен, SHA256SUMS OK. triangle-reference.py и cmp PASS, check-reference.py #27/#28 PASS 38 объектов, 16 подмен. Окно #30 ZIP c68e4ef3a4851a4e288519c513bc24f70ada092d812d3c4ecfdd1d5871a46954 проверено, llvmpipe 22 кадра, 386 отказов. После правок test_suite_live.py и vm-runs.sh на pinned OS rc=0. В модели 16033 страницы, 133 запроса, при разделении 135. Разрывы и неполные ответы отклонены. ASan+UBSan check-direct.sh с N150_TEST_COPY=only подтвердил для 8/10 бит один вызов и отсутствие повтора после двух видов отказа.

[Входной SHA c431fd28](https://github.com/Cadiocto/Haiku-GPU/commit/c431fd287ae5cc454e5ef305973897df7cbb3483)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №144 запущен, проверка общего объекта OpenGL

reader-state.py на client-reader-draw.txt и client-reader-texture.txt из Iris CPU #27, rc=0. В обеих трассах контексты 2,2,1,1,2. Пятый запрос использует три входных ожидания и возвращается к сигналу первого контекста со значением 2. Общий объект 24 переходит от записи к чтению, размеры 8192 и 262144. На 766f9a2f пройдены structure, desktop, scroll, suite, review, stage комплекта host.sh. N150 software window reference run 52737576327 PASS.

[Входной SHA 766f9a2f](https://github.com/Cadiocto/Haiku-GPU/commit/766f9a2f02274f9c84d33406e80f799aaa2bd6ad)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Общий кандидат после №143, два открытия Iris и аудиочасы

Локально RAM RcsContext PASS на 3032+360 байтах и 14+4 BO для обоих цветов, отказ при изменении любого из 14 объектов, повреждении результата, предыдущей сигнатуры и незавершённой записи. triangle-reference.py из CPU #27 воспроизводит RcsTriangleData.h побайтово. suite-system PASS 110, test-review-suite PASS 8 ZIP и 139 отрицательных примеров, suite-archive PASS 54 записи и 27 отказов. check-direct-native PASS с интеграцией VP9, test_suite_live PASS 19 файлов, 5 повреждений и 20 подмен маркеров отклонены.

[Входной SHA 6f39f295](https://github.com/Cadiocto/Haiku-GPU/commit/6f39f29594a27ea2825c75aea582c2073de0f4df)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Проверка AVP, два профиля VP9 в MediaPlayer, контроль звука

ASan + UBSan VCS-owner 1–58 PASS в модели с 8 отрицательными случаями AVP. FFmpeg 6.1.5 8/10 бит 1080p AV1/VP9 PASS. check-direct, selection и hcp-track PASS, включая отказ при подмене глубины и обрыве чтения. check-direct-native PASS на хосте, модель 400 кадров и 12 отказов, 8 подмен метрик отклонены. Iris CPU #27 run 52734956223 PASS, SHA-256 ZIP 476a40ce1019778020bf4077551b3cd10be0f5310833a542c031b74dea90a782. Оба цвета и повторный запуск дали 3032 байта, 14 объектов, затем 360 байт и 4 объекта. Аппаратной отправки в этой трассе нет.

[Входной SHA 42fb40e8](https://github.com/Cadiocto/Haiku-GPU/commit/42fb40e84ccf176e501bb1856e3fe58bc77bcb15)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Подготовка AV1, ожидание возврата Iris и звуковой тестовый файл

ASan/UBSan avp-proof.sh и check.sh --private-ffmpeg6 rc=0, avp-workload.py на Intel d3c30f6d проверил 16+99 слов и 140 байт. Пройдены 43 единицы с заголовками RenkuOS, check-run.sh, тесты VD0 без внешнего tile, RCS owner, test_suite_live.py и 110 сценариев, включая задержку возврата Iris и отсутствие STOP. 8 архивов и 132 отрицательных проверки. SHA256 эталона №26 7711e2e97098ab777f010ebdd5bc6c045e84696a40b761d850360fa1994eeb8a проверен. Артефакт ошибки №143 скачан и проверен.

[Входной SHA 24c67151](https://github.com/Cadiocto/Haiku-GPU/commit/24c6715198ede6647cc04b91428b61188e082602)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №143 остановлена до ISO из-за отсутствия исполняемого ffmpeg на runner

В Linux повторён FileNotFoundError в hevc-sequence.py и vp9-sequence.py при PATH без ffmpeg. В том же окружении извлечённая последовательность проверки зависимостей обработала оба случая, отсутствие и уже установленный ffmpeg. Установка в модели заменена присоединением локального бинарника. Реальный ffmpeg 7.1.6 независимо сравнил все 46080 и 92160 байт в каждом семействе без ошибок. tests/run002_bcs0_contract.py rc=0.

[Входной SHA 8cddff12](https://github.com/Cadiocto/Haiku-GPU/commit/8cddff12d71618488f1444f0076beea5149d3b4c)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Повторный эталон Iris без компрессии

Генератор клиентского кода на Linux и клиент собраны с -Werror. Два OpenGL пути ПО воспроизвели исходные сцены, кадры панелей и треугольники. Вычислительная часть llvmpipe прошла отдельно. bash -n client-capture.sh прошёл. Подпись оконной системы и системный Mesa не менялись.

[Входной SHA 90f95181](https://github.com/Cadiocto/Haiku-GPU/commit/90f95181646cec746f5c06799e12606efa2876ef)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · AV1 — раздельные STATUS и UNIT_DONE. Iris без CCS в одиночной сцене

tests/run002-tile-program/avp-proof.sh ASan/UBSan прошёл на Intel d3c30f6d и e3c1faa5 с отдельной проверкой i915 v6.16. Проверено 4096 сочетаний полей, 64 одиночных бита, 16 подмен команд или адресов. check.sh --private-ffmpeg6 прошёл на реальных сжатых данных 8/10 бит VP9 и AV1. Воспроизведение VD0 в Linux модельное. Нативные компоненты №143 извлечены из Actions, проверены SHA-256 9dd1ecfed328fb3480455673f05bd92cea6ec9764cb9988291750f0df3608e0f, привязка BUILD и 52 файла.

[Входной SHA e14345c2](https://github.com/Cadiocto/Haiku-GPU/commit/e14345c2312478407074f5ff9b545602257d5825)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Независимая запись одноконтекстного маршрута

Генератор на 225ede5, SHA-256 iris-client.cpp 1e40b1b433227a699107309d41ad70e10440259dab1d7a852b4049c50370e7f2. Отдельная компиляция с -Werror прошла, без стенда получен ожидаемый код 77. На Linux llvmpipe прошли четыре маршрута. На softpipe прошли три графических, а запрос OpenGL 4.3 compute вернул UNSUPPORTED egl-context-43. Это ограничение программного контрольного прогона.

[Входной SHA 225ede5a](https://github.com/Cadiocto/Haiku-GPU/commit/225ede5a4bebc7a5d98e15347f491422cf942f16)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Рисование и чтение в одном контексте OpenGL

Клиент собран g++ -std=c++17 -O2 -Wall -Wextra -Werror. При GALLIUM_DRIVER=llvmpipe и softpipe --triangle-software прошёл два открытия, 2048 пикселей и два отказа устаревшего кадра. Обе реализации также прошли исходный --software, 32 кадра, 35840 пикселей. Компонентная сборка №143 (job 163196847992) на f2613d1 прошла.

[Входной SHA 6d364885](https://github.com/Cadiocto/Haiku-GPU/commit/6d364885ede21bb755990812b73bcd7e64739ab7)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · VP9 после STOP 41, два контекста Iris и трасса аудио

tests/run002-iris/check-file.sh с libdrm прошёл. CPU trace №25 run 52731870464, SHA-256 ZIP 2778384d0a70f72a60b31b14ccf12c47ab38edbac695dac31a6558489659ad41 и внутренние суммы совпали. В расширенной цепочке исправлены список допустимых STOP и предел числа переходов. suite-system.py 109 вариантов, test-review-suite.py 8 архивов и 132 отрицательных проверки, suite-archive.py 52 файла и 27 отказов. Прошли tests/run002-vcs-owner с ASan/UBSan, media+engines+live_ports, check-direct-native.sh, 43 единицы с заголовками ядра и 11 единиц сервера с утилитой. test_suite_live.py отклонил 5 повреждений и 15 подмен меток.

[Входной SHA 28b5adb3](https://github.com/Cadiocto/Haiku-GPU/commit/28b5adb329f7b2f5abacdf118125c5d55e436828)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · VD0 до HEVC Main/Main10, закрытие при занятом клиенте, темп окон и звука

Linux. Воспроизведён отказ UNBIND при попытке закрыть панель с живым VD0. Перенесено закрытие допуска после проверки занятости панели, явные FINISH и reboot по-прежнему закрывают доступ сразу. fork с открытым файлом отклоняет новые команды, закрывает VFS, повторное раннее завершение возвращает ресурсы. tests/run002-tl18/check.sh --desktop, три конфигурации media, Iris, live ports прошли. Пройдены tests/run002-vcs-owner/check.sh, ASan/UBSan HEVC до 3840×2160 с отключённым LSan под ptrace, adln-wa.py на d3c30f6d, проверка 43 единиц, два режима SCROLL и test-review-suite.py (8 архивов и 126 отрицательных вариантов). suite-system.py прошёл 106 сценариев. Устранена зависимость чтения возврата VD0 от сброса syslog за первую секунду. Контрольные окна на host используют данные модели. Новые проверки контекста Iris охватывают переход 2→1 и отказ до отправки задания.

[Входной SHA 1121e187](https://github.com/Cadiocto/Haiku-GPU/commit/1121e187ffbbfface1622e287e7566911d93baa0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Сверка 38 объектов в двух прогонах Mesa

[№24](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52730437605) PASS, SHA-256 ZIP 415b16a1b46e4bca75d9f906aff5ad03d488893bbd8307b7bab3bec98cf34405. check-reference.py на №23 и №24 дал 38 совпадений, 16 повреждений отклонены. Новый клиент чтения компилируется с -Werror и без стенда выходит 77. [Оконный эталон №29](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52730006517) PASS, ZIP 48f035d3b3909cd167d884ee29d95805871e4388cc442ecea4096e87a0774d73, сверены SHA исходников, манифест и клипы.

[Входной SHA dad67516](https://github.com/Cadiocto/Haiku-GPU/commit/dad67516a54b2b150e88f75a43e07d0d647e3188)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Реконструкция исходных данных draw и texture

[Эталон №23](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52729395211) PASS, артефакт 8c625872a753137db58086e4def28c0f90f30d641447ee4c46f60dfad1403fb0. Сверены исходный SHA-256 iris-client.cpp c94d7e85cd0f044a7319ae6dfc20db1812a8a95446ba143de97b62e2b15ca367 и все записи client-routes.txt. Контрольные реконструкции на 4 историях [№22](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52728295323). Встроены проверки отдельного контекста, двух слотов, размера, числа BO и виртуальных адресов. Дополнительно для f2613d1b локально прошёл прогон с N150_OS_PARTS, живым протоколом службы на модели и удержанием памяти при порче результатов. Вторая компиляция 43 модулей с заголовками 1bc93cc8 PASS.

[Входной SHA f2613d1b](https://github.com/Cadiocto/Haiku-GPU/commit/f2613d1b5fd3efa4ef1eb7086975ce0ce7c11c97)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Ранний возврат GPU, маршрутизация Iris и единый сеанс

bash tools/verify.sh --replay подтвердил оба расхождения №142. check-shutdown.py --pinned-headers воспроизвёл прежний порядок в 4 сценариях и проверил 52 сценария исправленного кода и shutdown.o. Модель desktop прошла до и после клонирования, отмену, FINISH, поздний free, reboot, poweroff, GGTT 7/7 и VT-d. suite-system.py PASS 103 сценария, чистый отказ команд или профиля допускает 7 независимых видеопроб, неизвестный результат останавливает серию. review-suite PASS 8 архивов и 116 отрицательных проверок. ZIP32 PASS 39 записей. [Эталон №22](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52728295323) CPU PASS. Контексты 2→1, третий пакет draw 2464 байта и 12 BO, texture 3408 и 15, оба slot=0. Трасса с обновлённым клиентом [№23](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52729395211) выполняется.

[Входной SHA 7c9ac5f0](https://github.com/Cadiocto/Haiku-GPU/commit/7c9ac5f0cf23172ef246f601d77695eccfedec52)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Косвенные ресурсы draw и texture

python3 -B experiments/run002/research/tl18-iris/test-draw-objects.py PASS. Отвергнуты 16 изменений post-sync и три выхода косвенных ссылок за границу. Контроль +128 только для workaround_bo. Модель не исполняет шейдеры.

[Входной SHA 1309c7c1](https://github.com/Cadiocto/Haiku-GPU/commit/1309c7c1c207396cc597c773573830081d425dbe)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Реальные слоты Iris и отказ без искусственного сигнала

До изменения draw-init.inc останавливался на проверке причины отказа. После правки bash tests/run002-iris/check-file.sh PASS, две модели открытия и 32 квитанции, 1026 PTE, проверка 15 изменений страниц. В Haiku-сборке приватный клиент принудительно выводит IRIS_FD и при явной ошибке ioctl прекращает работу до подмены сигнала syncobj в Mesa. EOPNOTSUPP даёт 1, EIO и прочие ошибки дают 2. Обязателен независимый возврат из VFS.

[Входной SHA 3d35fa81](https://github.com/Cadiocto/Haiku-GPU/commit/3d35fa8126439c68d08b847d7087c065ea94e873)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Исправление подготовки трассировки Mesa

[№21](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52727288950) rc=2, build.sh:32, git diff --check обнаружил пробелы в строке 189 intel_noop_drm_shim.c. Убрана лишняя пустая строка из подстановки, исходный отступ используется первой инструкцией. Локально воспроизведено на 236dab66, после исправления prepare.py, test-lifetime.py (65536 поисков, 1 освобождение) и git diff --check PASS.

[Входной SHA 99086afc](https://github.com/Cadiocto/Haiku-GPU/commit/99086afcf8b9da7e918ba21707bd99604209fce8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Повтор №142 и разделение контекстов эталона

bash tools/verify.sh --replay из нового комплекта тимлида вернул 0. 41 файл комплекта и 37 материалов проверено. 9 контрольных случаев воспроизвели дефект. Порядок seq=3 slot=0 stage=profile после верного возврата дал 0/7 вместо 7/7. На проверке shutdown до флага вход и выход успешны, после флага отказ. Исправлен источник искажений на стенде Mesa, где всем контекстам присваивался один ID. Включено раздельное сопоставление контекстов и маршрутов в испытаниях draw и texture.

[Входной SHA 3a03e3e3](https://github.com/Cadiocto/Haiku-GPU/commit/3a03e3e34b88ec2ac73f4510af643d2d98dc0e72)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Независимая приёмка №142 · физическая загрузка HOLD

Linux x86-64, Python 3.12.16 и GCC 14.2.0. Скачаны и проверены все три архива Actions, 162/162 SHA256SUMS. Сохранённая копия ISO совпала побайтно. Разобраны 52 HPKG, 11 финальных ELF, RC2 2/2 и обе сохранённые записи QEMU. Команды и результаты в протоколе. Дополнительные тесты replay142.py и stop142.py с кодом 0 воспроизвели расхождение слотов Iris и отказ позднего входа в восстановление на модели. Контроль вызывает проверку семи потоков, при третьем запросе slot=0 stage=profile после подтверждённого возврата файла вызовов 0. Отдельно проверены отказ при потере и неверном возврате. На плате испытаний не было.

[Исходники №142](https://github.com/Cadiocto/Haiku-GPU/commit/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5) · [Отчёт агента b14c5d43](https://github.com/Cadiocto/Haiku-GPU/commit/b14c5d43d2b68672a3a8e553162a0011b968df5b) · [Заключение](experiments/run002/evidence/TL18-LEAD142/README-RU.md) · [Поручение](experiments/run002/evidence/TL18-LEAD142/01-AGENT-RU.md) · [Повтор](experiments/run002/evidence/TL18-LEAD142/TESTS.md)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №142 собран и проверен программно. Аппаратная приёмка открыта

№142 и программный эталон окон №28 прошли. Целевые исходники соответствуют дереву локального повтора a7af336753d85b61d08de98289b224c76dd17fc3, различаются только четыре журнала и runner141.log. bash tools/host.sh <repo> <os> --full из комплекта №15 вернул 0, 9/9. Скачаны N150-native-components-142, CP37D-BCS0-offline-evidence-142 и RenkuOS-N150-BCS0-Live-142. Хеши всех ZIP совпали. Повторены test_private_va.py, test_probes.py, test_private_mesa.py, test_guest_probes.py, check-renku-headers.sh, stage-bcs0.sh, подготовка приложений и сервиса, verify-live.py с точным ISO, private_va.py verify, query_elf.py --iso, rc=0. Манифест VA-STAGED.json совпал побайтно. 162/162 SHA256SUMS, ISO 323 813 376 байт. [Итог с командами и хешами](experiments/run002/evidence/TL18-CODE15/REVIEW-142-RU.md). Локально дополнительно подтверждён ISO №141 на 2aefc98c, это предыдущая ревизия.

[Входной SHA 299f56b4](https://github.com/Cadiocto/Haiku-GPU/commit/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №141 прошёл. Подготовлен общий нативный кандидат

Для №141 загружены и сверены N150-native-components-141 и CP37D-BCS0-offline-evidence-141, SHA-256 архива доказательств 9422131491a5c5185b992073f3e43222068764773e4091926bbb23650dd30a97. verify-live.py по записям №141 rc=0, см. experiments/run002/evidence/TL18-CODE15/runner141.log. Подтверждён вызов FrameClient::submit в целевом ELF, исполнение на физической плате этим не установлено. Для нового кандидата python3 -B experiments/run002/boot/media/test_suite_live.py <OS> rc=0, g++ -O2 N150SuiteReport.cpp содержит все девять маркеров. Пять событий найдены в Linux-сборке модуля с заголовками RenkuOS. Дерево до записи журналов и файла runner141.log a7af336753d85b61d08de98289b224c76dd17fc3, семь целевых проверок и BCS rc=0.

[Входной SHA b6b87bd2](https://github.com/Cadiocto/Haiku-GPU/commit/b6b87bd2008b44e3d43e07c2c7391e749690cb9c)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Штатные классы MediaPlayer и независимые проверки после отказа GL

Ранее отказ при разборе запроса рисования мог оборвать испытание всех семи потоков, даже после освобождения контекста. Теперь разрешено продолжение только с подтверждённым завершением либо без открытия. Тесты отказа, устаревшей последовательности, неверного файла, потери завершения и ошибки привязки входят в 94 сценария suite-system.py. Первое ожидание в новом тесте неверно сравнивало пунктуацию сообщения, исправлено после просмотра сводки. Повтор rc=0. ASan/UBSan check-direct-native.sh и check-media-ffmpeg.sh, N150_HCP_ENDURANCE=1 bash tests/run002-hcp-file/check.sh <FFmpeg6> <libva>, test-mixed.py и test-review-suite.py вернули 0. Выдержки в experiments/run002/evidence/TL18-CODE15/player-host.log.

[Входной SHA 15e7b38d](https://github.com/Cadiocto/Haiku-GPU/commit/15e7b38db35230739a80c0e4b009276433d9724a)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Частичные окна, возврат проигрывателя и таблица результатов

Измерили лишнюю очистку для частичных окон и потерю ошибки закрытия плеера. Исправлены оба случая. bash tests/run002-desktop-load/check-window.sh <OS>, bash tests/run002-verified-compositor/check.sh <OS> --late, TL18_PROFILE=1 SCROLL=1 bash tests/run002-tl18-desktop/check.sh <OS>, check-window-pixels.sh, check-direct-native.sh с ASan/UBSan, suite-system.py, suite-archive.py и owner-13/{test-mixed,test-review-suite}.py вернули 0. Выдержки в experiments/run002/evidence/TL18-CODE15/windows-host.log. Повреждение индекса теперь отклоняется независимо от CRC контейнера.

[Входной SHA 85461d58](https://github.com/Cadiocto/Haiku-GPU/commit/85461d58b75fe174e2a7c86a7cf08085f39f55ac)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Связь результатов Iris и AVC с ядром. Оконная нагрузка

Исчезновение данных об открытии Iris ранее не мешало принять строки GL. Теперь для измеренного маршрута сопоставляются два id, team, последовательные завершения и оба освобождения. Устранена утечка изоляции при чистом отказе до публикации файла. Для AVC добавлены сверка восьми WAIT с тремя исходными и статусами, для VP9/AV1 исправлено ожидание скрытого кадра и show_existing_frame, добавлена проверка разрядности до привязки. Найденный при проверке аварийного старта неинициализированный seq исправлен. Общий прогон из комплекта с --full завершился с HOST_FAILURE=0 в ходе работ. На новом срезе suite-system.py, test-review-suite.py, suite-archive.py, check-direct-native.sh, check-display-order.sh, video-139/check.sh, check-pinned-kernel.sh и 10 целевых проверок rc=0. Архив компонентов №141 сверился побайтово по SHA-256 и прошёл test_private_va, test_probes, test_private_mesa, test_guest_probes и check-renku-headers.

[Входной SHA 09bb4930](https://github.com/Cadiocto/Haiku-GPU/commit/09bb4930cb823e58021b5437025882d973ecb58c)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Ручная проверка перед выдачей клиенту

На 2aefc98c bindBoard закрывал пустую таблицу до первого запроса. Введён отложенный start, один display file, проверка поколения и порядка, следующего номера BCS и разрешённого образа процесса. В модели тест с отсутствующим VCS grant сначала упал на проверке фиктивного boot item. Уточнена имитация отсутствующего элемента. N150_TEST_ENGINES=1 N150_TEST_LIVE_PORTS=1 bash tests/run002-tl18/check.sh --desktop после объединения rc=0 (два независимых отказа, три кадра BCS и возврат VT-d). В ходе объединения bash tests/run002-verified-compositor/check.sh <Source> --late, bash tests/run002-iris/check-measurements.sh <Source>/headers/os/drivers/PCI.h, bash tests/run002-vcs-owner/check.sh, python3 -B tests/run002-tl18-desktop/suite-system.py и test-review-suite.py завершились с rc=0. В отдельных копиях проверены check-file.sh под ASan/UBSan и check-direct.sh с N150_TEST_COPY=only, rc=0. После последних дельт требуется повтор общей матрицы.

[Входной SHA 2aefc98c](https://github.com/Cadiocto/Haiku-GPU/commit/2aefc98c292c5aabaf1c5e72c801e675a4d3a281)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Восстановлены изменения №13 и исправлена проверка состава VA

Linux x86_64. Сверены GitHub HEAD и дерево 3530f5c53186378e4fa5952d151980f7623a07ef, все четыре журнала, AGENTS.md и TEAM-RU.md. Из архива передачи bash tools/verify.sh, bash tools/start.sh REPO и bash tools/start.sh REPO --apply, git diff --cached --check дали rc=0. Восстановлены переход к единственному собственному .part.N с проверкой адреса и вызова submit, маркер WindowBuffer и изоляция отрицательного теста. Проверка VA теперь сравнивает точный набор и учитывает dav1d-COPYING. bash tools/replay140.sh REPO OS native140.zip на 65d8b822 и 1bc93cc8 дал rc=0. Артефакт 18179101380 сверён с SHA-256 68aca073c52792491de467a2d41ea51e1940b044ddc85f4a28a3fb659c3cf688. До патча rc=1 payload count, после rc=0 MEMBERS=13 DAV1D=1. Пропуск, добавление и замена при сохранении количества отклонены.

[Входной SHA 780ba28f](https://github.com/Cadiocto/Haiku-GPU/commit/780ba28f219f0910ce992c2f64a119aa5d535298)

## 2026-12-30 · TL18 · Передача №13 → №15 · №140 завершилась ошибкой

[№139](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52586905442) на 9672620c остановился в Stage 5, unbounded computed branch. [№140](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52597848681) на 65d8b8223ba01181441ba1fa009fc130144ced66 завершился до Live. Компоненты успешно собраны. В job 162775747350 тест ожидал 12 файлов, при dav1d появился тринадцатый. На оригинальном артефакте 18179101380 локально воспроизведено через tools/replay140.sh, до исправления rc=1 payload count, после rc=0. Точные имена, лицензии и закреплённые версии проверяются. Три искажения отклонены. Для старого варианта дополнительно проверен 12-файловый состав. Перекрёстная подмена исходника Iris другой версии ожидаемо отвергнута.

Linux x86_64 GCC 14.2. Сохранены три файла №13, SHA-256 патча 25852610b5b61c89988f0fc6103a49e840381d10b9cddabde82d44cdb317c196. Патч тимлида b7c41991e4d02fccf42fb0aec5c1ff8faa5985a96bde6f34784c09e9dc78d7e3. Применение в чистой копии и bash tools/host.sh REPO OS rc=0. bash experiments/run002/run-bcs0-host-tests.sh rc=0. bash experiments/run002/run-host-tests.sh — Full Host rc=0. Команды и протоколы в комплекте. Новых нативных или физических испытаний не проводилось.

[База кода 7d5ccaff](https://github.com/Cadiocto/Haiku-GPU/commit/7d5ccaff0427d58d45d4c06457bc4f50963bf8e8) · [Порядок восстановления](experiments/run002/research/tl18-coordination/RESUME-15-RU.md) · [Комплект](experiments/run002/research/tl18-coordination/RESCUE-15.zip)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Два последовательных открытия контрольного клиента Iris

Добавлены два независимых набора проверок с раздельными идентификаторами обратных вызовов. Между открытиями сохраняются publisher, эпоха, идентичность устройства, топология и частота. Проверяются строго более поздние измерения, глобальный счётчик сбросов, отзыв, отложенная обработка и новый serial с возможным промежуточным клиентом.

[База 0ced9fcd](https://github.com/Cadiocto/Haiku-GPU/commit/0ced9fcd6218d71db6fe6888f7bb702bb5fc6300)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Нативная проверка семи профилей и разрядности VA

Выявлена преждевременная ошибка отправки FFmpeg при единственном предложении другой разрядности HEVC, VP9 и AV1. До BIND теперь проверяются профиль и RTFormat. Ошибка после начала VA не перезапускается как CPU. Для второго QEMU добавлены --verify-cpu-corpus и сравнение SHA-256 исходного отчёта. Первый загрузочный образ неизменён.

[База 77c73d92](https://github.com/Cadiocto/Haiku-GPU/commit/77c73d926a33a6999b2c43ac93015d18387b1ca2)

## 2026-12-30 · RUN002 / CP37-D · TL18 · После №140 · ускорение содержимого окна

Добавлены desktop-window.patch, проверка после переноса методов в тест, сборка точного дерева из 32 файлов и контроль разности показаний одного сеанса. Исправлен учёт старых данных BView до начала нагрузки. Во время сценария теста для Window требуются три категории операций и равенство суммарной площади. Политика допуска, VT-d и RC2 без изменений.

[База b786d3e9](https://github.com/Cadiocto/Haiku-GPU/commit/b786d3e9d03b1e70b426f8a3e10cfc459f4de00a)

## 2026-12-30 · RUN002 / CP37-D · TL18 · После запуска №140 · ручной запрос при занятом движке, AVP

В режиме резервирования фиксированная команда раньше закрывала рабочий канал кадров отказом B_NOT_ALLOWED. Теперь до выдачи возвращается точное эхо N150_FRAME_NOT_STARTED, неверные запросы остаются терминальными. Проверены две операции BCS0 на том же файле. Iris проходит две серии через одну очередь и порт. Поздний DPC, неоконченное освобождение и устаревшие номер и эпоха препятствуют снятию привязки. Для AVP проверено расположение полей режима, ID и адреса. Отклоняются несогласованные поля, неожиданная запись в страницу отчёта до запуска и после остановки. Страница с нулевым содержимым не доказывает аппаратное выполнение.

[База 65d8b822](https://github.com/Cadiocto/Haiku-GPU/commit/65d8b8223ba01181441ba1fa009fc130144ced66)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №139 · исправление проверки стека и единый запуск №140

Загружены и сверены [компоненты](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52586905442/artifacts/18175591851) и [отчёт](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52586905442/artifacts/18177261021). SHA-256 отчёта 9071119f7d57cbe6148c6a998e0985c2dc299825942816dffc303e1c98cf624b. На исходном ELF повторён отказ run002_native_stack.py, rc=2, адрес 0x59b89. GCC поднял базу и индекс косвенного перехода за границы внутреннего цикла. Теперь разные уровни обрабатываются отдельными циклами без таблицы переходов. Тест image.cpp сопоставил с исходной реализацией №139 три корня, четыре размера, четыре PAT, с batch и без. Зафиксирован отказ в старом вызове peer.video при сборке отдельного VCS-теста, исправлены include и сигнатуры.

[База c8c86be5](https://github.com/Cadiocto/Haiku-GPU/commit/c8c86be5a0807c9bf36110288557dcd70373dc9f)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №140 · отказ RCS до LOAD и надёжность архива

RCS_COLD_RATE/TOPO и три пары интервалов RCS_COLD_CLOCK выдаются только при устойчивых показаниях, иначе отдельная причина NO_CLOCK. Изменение начального образа, потеря владения или неопределённый возврат блокируют новые команды. Ожидание первой отрисовки допускает повтор только для rc=75 до рисования.

[База 8274ed22](https://github.com/Cadiocto/Haiku-GPU/commit/8274ed22fe2d7e59cb8fd2d6203f84769462837f)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №140 · контроль пути FFmpeg и резерв AV1

Новая проверка отвергает неполные строки worker, расхождения Y, U и V и ложное продолжение после отказа MEDIA_QUERY. Проверены две конфигурации FFmpeg 6.1.5, 51 переносимый C-объект dav1d. У предыдущей конфигурации аппаратный AV1 без программного резерва. Новая не подменяет VA программным декодером.

[База 9d8bd3d5](https://github.com/Cadiocto/Haiku-GPU/commit/9d8bd3d5db1a7239d836e374ca00373b0e4bb859)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Фиксированные пробы · возврат при холодном Legacy

Linux x86_64 на 53e50220 с текущим diff. N150_TEST_ENGINES=1 N150_TEST_LIVE_PORTS=1 bash tests/run002-tl18/check.sh --desktop rc 0. Обе комбинации Legacy и RCS EL_STATUS=0, два отказа на одном файле, ноль выдач GGTT, последующий BCS, точное восстановление VT-d. Повторная модель реального staging с проверкой обоих ELF и жёстким контролем стека rc 0. suite-system.py и test-review-suite.py rc 0, 56 системных сценариев и 68 отрицательных архивных проверок. В модельных сценариях после двух отказов выполняются все семь программных видеопроб.

[База 53e50220](https://github.com/Cadiocto/Haiku-GPU/commit/53e5022009b98716f4ef71776acf4fa9c7bf45b9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Одна загрузка · измерения RCS и VD0

Linux x86_64 с 5e467818 и локальным diff. Полный bash experiments/run002/run-host-tests.sh на предыдущей итерации rc 0. Повторные целевые tests/run002-rcs-owner/check.sh, tests/run002-iris/check-measurements.sh с PCI.h 1bc93cc8 и ASan+UBSan (detect_leaks=0), tests/run002-tl18/check-vd0.sh, tests/run002-tl18/check.sh --desktop с ENGINES/LIVE_PORTS, в том числе с моделью MEDIA, tests/run002-tl17/live-inputs.py с TL18_PROFILE=1 и N150_PRIVATE_CHECK=1, boot/media/test_suite_live.py, suite-system.py и test-review-suite.py rc 0. Подтверждены 1024 пары полей и 16 кодировок, 54 сценария запуска, 6 архивов с 68 отказами, 12 границ частоты и 66 отказов наблюдателя VD0. Получен и проверен N150-native-components-139 SHA256 69a6038d1493cf43f86a237c367496fd075034a0479262cf9f10ecb1ea2c2d7c. Проверка стека только этого неполного комплекта rc 2 из-за расположения VtdPredecessor.cpp и отсутствия n150_run002. При предварительной подстановке отдельного n150_run002 из №136 и исходника 9672620c в отдельном каталоге rc 0. Такая сверка не подтверждает стек целого №139. Полный образ и файлы Actions не изменены.

[База 5e467818](https://github.com/Cadiocto/Haiku-GPU/commit/5e467818e4f0b71756257483d1c987809937260e)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Композитор · полноразмерный NV12 и P010

На Linux x86_64 после 13365b08 `bash tests/run002-vtd-native/check.sh --with-joined` rc 0. На текущем diff `KHRONOS_HEADERS=... bash tests/run002-iris/check.sh` без аргументов и с закреплёнными libdrm/include/drm и Mesa, `python3 -B tests/run002-tl18-desktop/suite-system.py`, check-suite, check-suite-stats, suite-archive, check-run.sh с 1bc93cc8 и owner-13/test-review-suite.py rc 0. Независимый приёмник первоначально ждал 32 квитанции вместо 36, исправлен. 34 сценария, 6 архивов, 51 отказ, 12 границ. Искажение синего канала одного видимого текселя P010, повтор после открытия и ошибка последнего байта отвергнуты. Сборка №139 на 9672620c не содержит этот diff. Параллельная проверка [окон №25](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52586905550) завершилась успешно.

[База 13365b08](https://github.com/Cadiocto/Haiku-GPU/commit/13365b08e523d0be26ebc93f3e6fa28725d77183)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №13 · привязка ролей к модулю платформы и проверка архива

Linux x86_64 на базе 2477b9f7 с текущим diff. Холодная регистрация до запечатывания арены, сверка всех 65536 байт и 1024 пикселей с STOP для RCS, пересечение шести независимых масок VD0. Старые имена сохранены, запасной поиск только при B_ENTRY_NOT_FOUND, освобождение по удержанному имени. Запрет конфликтующего фиксированного RCS при резерве Iris. Модель get_module первоначально возвращала B_NOT_SUPPORTED для нового отсутствующего пути (rc 134), исправлена фикстура. `N150_TEST_MEDIA=1 N150_TEST_LIVE_PORTS=1 N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh --desktop`, `bash tests/run002-vcs-owner/check.sh`, `bash tests/run002-iris/check-measurements.sh` с PCI 1bc93cc8 и ASan+UBSan, `python3 -B tests/run002_native_stack_test.py` (20), `N150_PRIVATE_CHECK=1 N150_CHECK_DESKTOP=1 TL18_PROFILE=1 python3 -B tests/run002-tl17/live-inputs.py ../os` с закреплёнными таблицами и защитой стека, `test-review-suite.py` (6 архивов, 48 отказов, 12 границ) и модель приложения (34 случая) rc 0. Повторный захват VD0 после LOAD отказан. Полный host на 9672620c прошёл, повтор с новыми изменениями выполняется.

[База 2477b9f7](https://github.com/Cadiocto/Haiku-GPU/commit/2477b9f7d9dc41a235938a2bf58fec5e74d093a1)

## 2026-12-29 · RUN002 / CP37-D · TL18 · После запуска №139 · сверка результатов

Слои между двумя уведомлениями BCS0 сопоставляются с правильной парой клиент/поколение. Для AVC счётчик nextMedia обязан быть нулём, для HEVC и VP9 равен восьми. Исключены подтверждения с HEVC вне reference_profiles, AVC без IDR, неверным last, ссылкой на другую эпоху. Загрузка №139 не отменялась.

[База 9672620c](https://github.com/Cadiocto/Haiku-GPU/commit/9672620c32ccd324dc07ef01263791b4109c3993)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №139 · единое приложение на Live

Ручное приложение проверяет build, sid, BView, CPU, BCS0, слои, фиксированные RCS0 и VCS0 IP, EGL и семь потоков. После каждого возврата требуется новая квитанция BCS0. Текстуры и вычисления требуют собственных квитанций. Загрузка CPU выражена в процентах одного ядра, измеряются интервалы команд, не физическая развёртка. При неподтверждённом возврате последующие аппаратные проверки пропускаются. Архив только из 34 допустимых имён, без полного системного журнала.

[База 904eb20e](https://github.com/Cadiocto/Haiku-GPU/commit/904eb20e79f3dc5fb47c89ab754b8b7d7fb5fd01)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №138 · исправлен анализ стека, квитанции №139

№138 drainFiles() 4024. Две ветви RSP=40, только одна назначает RBP на локальную переменную. При слиянии точная база становится неизвестной и анализ последующих инструкций повторяется. Переход с другой глубиной и восстановление от неизвестного RBP остаются ошибками. Добавлены N150_BCS_WORK, N150_RENDER_PRE, N150_RCS_CLOCK, N150_PEER и N150_MEDIA_RETURN без адресов и пользовательских данных.

[База ec27fa89](https://github.com/Cadiocto/Haiku-GPU/commit/ec27fa89eac05d2884863cbd0570ee991bb3bbbf)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №139 · эталоны OpenGL и VIDEO

Ревизия 5310e035. SHA-256 evidence №138 ee52254b01eee2d056a49ab8f7f1f0dfd9a84ee1b606566fb280aab0a8e27445. Новые эталоны используют два архива с локальным извлечением без системного FFmpeg на Live. В Direct добавлен --verify-stream. Для EGL добавлены --texture-iris и --texture-software.

[База 0b571c25](https://github.com/Cadiocto/Haiku-GPU/commit/0b571c2515d2067ea18643a5289e6ce9c56c4890)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №139 · AV1 и обрыв кадра

TL18-AV1-13.zip SHA-256 fb038d2fe642c632d9008f7d42e91f2ef925a345c26ba4e9899eac69ac4a5915, 6/6. До исправления issued=1 freed=0, rc=134. Применены тест и исправление тимлида, дополнено порядком unref. На чистом FFmpeg 6 проверены abandon, обычный выход, cancel, loader show_existing_frame и Media Kit.

[База f6e3757c](https://github.com/Cadiocto/Haiku-GPU/commit/f6e3757c86353bf3852fa223110ca7c3f909b3e0)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · настоящий show_existing_frame и один буфер чтения на сессию

База 77452d34de265ea718624cb13bd1451df87a53a7. На Linux с ASAN_OPTIONS=detect_leaks=0 повторены run002-hcp-file/check.sh, run002-media-file/check.sh --private-ffmpeg6, check-media-ffmpeg.sh и live-inputs.py с VA/ANV (rc=0). В измерении ASan/UBSan на 8 кадрах HEVC 4K Main10 зафиксированы одно выделение 24883200 байт на сеанс, 8 очисток и одно освобождение. На тех же исходниках JOBS=4 N150_MEDIAKIT_STREAM=1 test-va-playback.sh и check-streams.py --require-transport --require-conversion прошли. Для проверки повторного показа на 640×384 и 1920×1080 применены N150_TILE_REPLAY=1, N150_TILE_READBACK=loader и tests/run002-tile-program/check.sh --private-ffmpeg6, коды возврата 0. Отдельно проверены метаданные №136 с verify-live.py, восемь замен записей, неверный размер и неверное содержимое образа отклонены. Физических результатов нет.

[База 77452d34](https://github.com/Cadiocto/Haiku-GPU/commit/77452d34de265ea718624cb13bd1451df87a53a7)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · принят VIDEO от №14 на системной базе №138

Поступил адресованный №13 пакет VIDEO.zip, SHA-256 9ef9b7d30533b6fd4bd60c5e55a90b4cba125f223ee1669a627a1d874ec030ba. Проверены 37/37 записей. VIDEO.patch SHA-256 3716090c8481e351755dae6b3f9eb164c38a97963a9c04e65a8a7d8b0a23f72a, BASE_SHA 2efdd5a35fb6f108151c78dfbb0862dc2c4af59c, LOCAL_HEAD b3c8b9577a31be844f19d938b927487df3d29c4a. В чистой копии 5310e035 и в основной прошли check-video.py, git apply --check --whitespace=error-all, сравнение FILES.txt и индексов. Дерево без новых журналов 3e844478b5538eda68ae475935769938e4754fb3. Исправления находятся в av1-minimal.patch, Run002VldTiles.h и renku_iHD.cpp, добавлены 10 файлов испытаний. Пересобраны libva 217da1c2, FFmpeg a44ab442 и iHD. Linux rc=0 для test-va-vld.sh, тестов tests/run002-tl18-video, run002-hcp-file, tiles.sh c N150_AV1_SPLIT_GROUPS=1, ownership, playback, check-media-ffmpeg.sh и live-inputs.py с VA/ANV. На базе 5310e035 также завершились check.sh --with-joined (rc=0) и [Iris №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52576358375) с проверкой всей программы, SHA-256 ZIP d226eb0fbb2e4a8798df840b6e74b8c07bef8bebd4e77864b98bc881dcf8b8b5. Пробная упаковка 8 равновысоких частей CopyRegion в полосу не принята. На 2016 модельных парах p50 2,55→2,35 мс, p99 10,74→11,34 мс, устойчивого улучшения p99 нет.

[База 5310e035](https://github.com/Cadiocto/Haiku-GPU/commit/5310e035e3b4ac44c441c01dba1c59f5f1f5b33c)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · исправление после №137 и поставщики Iris и видео

`2efdd5a35fb6f108151c78dfbb0862dc2c4af59c`, №137, артефакт 18166593550 SHA-256 457ea58a66cd602ac6e567108b75d285ba59fee9c789a14b95e91d653ff8b9e4. Воспроизведён rc=1 tests/run002-probe-stack/check-session.py:17. После добавления n150_desktop_report старое требование одного finddir на весь скрипт перестало выполняться. Теперь проверяется один на каждый из двух наблюдателей, в общей части ни одного. Скрипт Live не менялся. Linux rc=0 для check-session.py, check-desktop-report.sh, check-capture-refs.py, check-measurements.sh с PCI.h RenkuOS и без, check.sh --desktop с Iris и отдельно Media, check-media-ffmpeg.sh с FFmpeg 6.1.5, VP9 и обеими таблицами модели, live-inputs.py с N150_PRIVATE_CHECK=1 и заголовками VA/ANV, test-owner.py. В этом контейнере LeakSanitizer не запустился под ptrace, ASan/UBSan повторены с detect_leaks=0. Полная серия --with-joined запущена отдельно. Повторные запросы Iris подтверждены на полных снимках в e7af5e24ab15ceaec36ff3b238cf52b2a291f5ed, артефакт 18168020889, SHA-256 86426704afa5ddac181022b7d0a9f4d9808a81248c8a696331d50e79899a3a89. Управляющая программа совпала с №18 побайтно. У нового поставщика Media проверены отказ до открытия, новый serial, отзыв между BIND и закрытием и в удерживаемом интервале. Реальные пакеты FFmpeg дошли до запланированного запрета первого GGTT. В тесте поставщика Iris проверены раздельные копии кода, три отсчёта, четыре ошибки адресата и окончательный отзыв при потере изоляции.

[База e7af5e24](https://github.com/Cadiocto/Haiku-GPU/commit/e7af5e24ab15ceaec36ff3b238cf52b2a291f5ed)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · Iris с полными буферами и окно №24

У [Iris №18](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52572366375) проверены контрольные суммы и команда control-reference.py на 3fad6fa2a09c77cd97fb35ea8a7d595a3dd22ab5. Экспорт 65536 байт, SHA-256 d2c1208dfc44aa2fa03b622e23b222755f9cef5447b384938b9bacb854ef6a96. В этом запуске ещё нет цепочки через ioctl. Добавлены два требования к следующей трассе. bash -n прошёл, проверка отвергла журнал №18 без новой строки. У окна №24 сверены SHA исходников и дерева, SHA256SUMS и вложенные суммы 7 клипов и метаданных. SHA-256 ZIP c4e1bcda4268d6673ae92515fc97371e19dbf1dd0783b73876e3b3d83c8b34b3.

[База 2efdd5a3](https://github.com/Cadiocto/Haiku-GPU/commit/2efdd5a35fb6f108151c78dfbb0862dc2c4af59c)

## 2026-12-29 · RUN002 / CP37-D · TL18 · Общий рабочий стол, повторные запросы Iris и файловая сессия VP9

Linux x86_64 на 3fad6fa2. Интегрированы N150FrameClient, NativeDirectWorker, NativeRcsFile/IrisBacking/IrisVm/Provider, RcsContext, NativeRenderService, NativeMedia*, RenderMedia*, NativeTile*, stage-live-service.py, stage-private-controls.py, stage-tile-headers.py, соответствующие тесты и документы. Первое стадирование rc=1 из-за va_deprecated, восстановлено объявление и добавлены четыре проверки размеров VA. Команды в tests/run002-media-file/README-RU.md, N150_TEST_IRIS=1 N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh --desktop, bash tests/run002-iris/check-file.sh, bash tests/run002-desktop-load/check.sh ../os --moves, bash tests/run002-verified-compositor/check.sh ../os --late, git diff --check прошли с rc=0. Источник RenkuOS 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. По recipes tests/run002-tile-program/README-RU.md с N150_TILE_READBACK=1 на FFmpeg 7 и loader с N150_TILE_FULL=1080 на частном FFmpeg 6.1.5, rc=0. Штатные GGTT, STOP и VT-d остаются обязательными.

[База 3fad6fa2](https://github.com/Cadiocto/Haiku-GPU/commit/3fad6fa2a09c77cd97fb35ea8a7d595a3dd22ab5)

## 2026-12-29 · RUN002 / CP37-D · TL18 · Передача №13 и контрольная программа Iris

Linux x86_64, git HEAD f17b99a6, дерево d174a8f0813b2658e6d1ec65c4360284b43bdd1a. RESCUE-13.zip SHA-256 10871cf64a347fc17babfb33cdce4b89a8c4f82f20657015db6a1c4ae38cbf37. sha256sum -c SHA256SUMS (19/19), git apply --check --whitespace=error для трёх патчей, test-check-video.py (8/8), owner/test-owner.py (163 CLI), bash -n для обоих capture, sha256sum -c SHA256SUMS и control-reference.py OUT --metadata на CPU №17, всё rc=0. В research/tl18-iris изменены capture.sh, client-capture.sh, добавлен control-reference.py. Сценарий экспортирует только совпавший целиком с известной суммой контрольный шейдер. Сумма входит через отдельный .txt в штатный манифест. Workflow и разрешения не менялись.

[База f17b99a6](https://github.com/Cadiocto/Haiku-GPU/commit/f17b99a6f16d4179f730e1f1d6276e7be7051d80)

## 2026-12-29 · RUN002 / CP37-D · TL18 · передача интеграции и проверка замечаний VIDEO

Тимлид сверил локальное дерево 11 с GitHub (629734e72c3766aabf5a9ed32f4692f00ce2f13a), сохранил черновики отдельно в RESCUE-13.zip, добавил тест точного статуса open. В Linux host обе конфигурации N150_TEST_LIVE_PORTS=1 N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh --desktop (также с N150_TEST_MEDIA=1) до и после qualification.patch дали rc=0. check-media-ffmpeg.sh сначала rc=1 из-за dav1d.pc, после локального подключения libdav1d.so.7 rc=0. Проверки run002-tile-program, run002-iris/check-file.sh и owner/test-owner.py дали rc=0. Команды и логи внутри. Все 19 файлов сверены по SHA-256, три патча прошли git apply --check --whitespace=error. Архив SHA-256 `10871cf64a347fc17babfb33cdce4b89a8c4f82f20657015db6a1c4ae38cbf37`. Драйвер и workflows не изменялись.

[Передача 11 → 13 и восстановленные исходники](experiments/run002/research/tl18-coordination/RESUME-13-RU.md) · [База кода](https://github.com/Cadiocto/Haiku-GPU/commit/e4704d04a197cfb457d442badb32afa6140ef7ab)

## 2026-12-29 · RUN002 / CP37-D · TL18 · Пакетная прокрутка и перемещение, границы VIDEO

Изменены app_server/N150FrameClient, три патча рабочего стола и проверки стадирования, N150WindowWorker, integration/NativeDirectWorker, тесты desktop-load и tl18-desktop. SANITIZE=address,undefined bash tests/run002-desktop-load/check.sh ../os --moves, bash tests/run002-tl18-desktop/check.sh ../os, bash tests/run002-verified-compositor/check.sh ../os --late, rc=0. Передача VIDEO 8/8.

Все семь путей VIDEO и tests/run002-tl18-video/ свободны для 12 на 76db8f83327c453116d12519558be420f28243dd. ХАЙКУ КОД 11 сохраняет незавершённый RCS отдельно, отвечает за систему, приёмку патча на актуальной базе, Actions и единый Live. Правила из research/tl18-coordination/TEAM-RU.md приняты. База [76db8f83](https://github.com/Cadiocto/Haiku-GPU/commit/76db8f83327c453116d12519558be420f28243dd).

## 2026-12-29 · RUN002 / CP37-D · TL18 · разделение работы над системой и видео

Тимлид сверил изменения 1b046538 и abfb8ba7. В media/ есть общие компоненты GPU, поэтому выделены семь файлов и отдельный каталог тестов. Добавлены TEAM-RU.md, check-video.py и test-check-video.py в experiments/run002/research/tl18-coordination/. В Linux host выполнены `python3 experiments/run002/research/tl18-coordination/test-check-video.py` (8/8, rc=0) и `git diff --cached --check` (rc=0). Сверены пути, ссылки и побайтовая сохранность четырёх журналов. Это проверка передачи патчей. Код драйвера, Actions и установленная система не изменялись.

[Зоны ответственности и передача VIDEO](experiments/run002/research/tl18-coordination/TEAM-RU.md) · [База решения](https://github.com/Cadiocto/Haiku-GPU/commit/1b0465385c2ca391f8d683e98d45bdd4eb056d9f)

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · единое правило GGTT v4 для десктопа, RCS и VCS

После abfb8ba7 обновлены boot/N150GateCore.h и N150RcsGateCore.h, media/N150VcsGateCore.h, kernel/NativeRcsGrant.h и NativeRcsDesktop.h, rcs/LIFECYCLE.md и два теста владельцев. ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-rcs-owner/check.sh и bash tests/run002-vcs-owner/check.sh, rc=0.

Устранено требование нулевого исходного слова в окнах RCS0 и VCS0. Точные исходные значения сохраняются только в уже защищённой странице GGTT. Не допускаются активные, LM, stolen/GOP, BCS и запись 511. Условия VT-d и единственного владельца сохранены. База [abfb8ba7](https://github.com/Cadiocto/Haiku-GPU/commit/abfb8ba75535120a251fb0c1b48c553c1df26d94).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · меньше передаваемых данных в окне N150Player

После 65c7077e изменены N150VaTransfer.h, N150VideoSession.h, N150WindowWorker.h, Run002VideoConvert.h, AvPlaneUpload.h, DesktopVideo.h и тесты окна. bash tests/run002-tl18-desktop/check-window-pixels.sh с SSE2 и SCALAR=1, LP_NUM_THREADS=4 N150_SOAK_FPS=60 check-soak.sh с FFmpeg 6.1.5, rc=0.

Для полумасштабного вывода в 960×540 прямой путь из VAImage в две RG-текстуры уменьшает объём GL с 3 133 440 до 2 073 600 байт на кадр. Поддержаны NV12 и P010. Сохранены общий путь и резервная отрисовка. База [65c7077e](https://github.com/Cadiocto/Haiku-GPU/commit/65c7077e4f289892a9f916d5a8be1043700b1533).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · отложенный возврат файлов после последнего вызова devfs

После 8d4824a6 обновлены NativeRenderDriver.cpp, rcs/LIFECYCLE.md и tests/run002-media-file/{capture.inc,transport.inc,check.sh}. Проверены devfs_free_cookie в devfs.cpp и LegacyDevice::UninitDevice в legacy_drivers.cpp на 1bc93cc8. ASAN_OPTIONS=detect_leaks=0 bash tests/run002-media-file/check.sh "$KIT/reference/host" "$KIT/media11/vdbox", rc=0.

NativeRenderDriver.cpp учитывает закрытые файлы при отложенном возврате ресурсов. Сначала ограниченный повтор очистки, затем возврат при следующем открытии или выгрузке. Неопределённый результат устройства сохраняет ссылки и занимает одно из восьми мест. База [8d4824a6](https://github.com/Cadiocto/Haiku-GPU/commit/8d4824a631c304c94b05c9198f8547c840580a15).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · корректное прерывание открытия Iris и проверка состава №136

После 7f316b7f исправлены kernel/NativeRcsIrisPeer.h, NativeRenderService.cpp, NativeMediaPort.inc, NativeRenderDriver.cpp, render/RenderMediaSession.h, tests/run002-tl18/iris-peer.inc. N150_TEST_ENGINES=1 N150_TEST_IRIS=1 SANITIZE=address,undefined bash tests/run002-tl18/check.sh --desktop и N150_TEST_LIVE_PORTS=1 check-media-ffmpeg.sh с FFmpeg 6.1.5, rc=0. [№136](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52558325881) cf885fd629e5c62f1627120dd35f82fc81490bf9 дерево 334391792fb76ad38a5f4362da60ae3d48f60111, [артефакт 18160184883](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52558325881/artifacts/18160184883) SHA-256 c196f3b17eb3b24872451c2ea19a83546281c48fae0d1fdfd7879ec558f29177.

При отзыве полномочий между проверками открытия очищается неопубликованная привязка. При отказе уже привязанного порта сериал больше не выдаётся. Проверка доступности видеосервиса в файле стала атомарной. Полномочия и передача роли остаются под sLock. База [7f316b7f](https://github.com/Cadiocto/Haiku-GPU/commit/7f316b7ff5973fe5c5a3a7d6946294b5098de6fc).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · Live-сервис, повторные клиенты Iris и порт видео

После 7174dc6c обновлены boot/stage-live-service.py, integration, kernel/NativeRenderDriver, NativeRenderService, NativeMediaPort, NativeRcsIris*, RenderMediaSession, тесты TL17/TL18. Отдельно проверены отсутствие обеих политик и ошибки пяти вариантов порта. На cf885fd6 прошли локальные полные host и BCS0. №136 job 162618631474 success.

Файловые обработчики Iris и media перенесены из отдельного REL в дерево desktop Live. Сохранены 120 байт ABI v7. Модуль media_port/v1 на 48 байт сверяет родительский сервис и удерживается на время файла. Политики внешних клиентов отдельно, без поставщика доступ к ускорению закрыт. Восемь чистых повторных открытий Iris на модели. База [7174dc6c](https://github.com/Cadiocto/Haiku-GPU/commit/7174dc6cb63701f12e13dff27cb4daf7ca8b1136).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Отдельный отчёт рабочего стола и пустой M2

Новые tests/run002-tl18/check-desktop-report.sh, desktop-report.cpp и desktop-report.py проходят с настоящим CLI и синтетическими четырьмя чтениями. 6 корректных наблюдений в sh/bash, 9 отказов чтения или сеанса и 34 повреждения маршрута.

Профиль cf885fd6 и следующих desktop запускает единственную проверочную заливку 64×32 при desktop_start. Для этого профиля в modules[] зарегистрирован gN150BootReport без start_once. Применять к нему ожидание четырёх операций M2 ошибочно. У №136 ещё старый отчёт. База [f02a788d](https://github.com/Cadiocto/Haiku-GPU/commit/f02a788d7d2434ea0898cdd9dedcac398415704f).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Оконный GLSL для NV12 и P010

В tests/run002-tl18-desktop добавлены check-window-pixels.sh, window-pixels.cpp и WINDOW-GL-RU.md. Тесты штатной и скалярной конфигурации с llvmpipe прошли. В каждой 32 полных эталона BT.601/709, 40 общих случаев, 4 планарных, 10 отказов и возврат при ошибке линковки.

В [№136](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52558325881) на cf885fd6 этапы 6 и 7 успешны, включая сборку EGL-клиента после исправления №135. Эта оптимизация подготовлена после фиксации №136. Физических результатов нет. База [4bd2fd3f](https://github.com/Cadiocto/Haiku-GPU/commit/4bd2fd3f821c4b242adcb8a2788f21703f68e82a).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Маршрут VP9/AV1 и подтверждённая трасса Iris №17

FFmpeg 6.1.5, 1920×1080, VP9 0/2 и AV1 Main 8/10 включая группы тайлов. 36 кадров, 167961600 байтов NV12/P010, один VAImage на шесть кадров, 8 отказов до BIND. Исключено по 141004800 байтов лишней очистки и синхронизации. Нужные данные Tile Y записаны CPU, VCS не запускался.

[CPU Iris №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52557699131) на f2d838cf SUCCESS. Сверены 33/33 записей, архив 18160297172 SHA256 10353488c7bd664a43b2be68611be0f472fdb61e22aa07f8c775a75d49a5a4c5. [Объединённый №136](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52558325881) на cf885fd629e5c62f1627120dd35f82fc81490bf9 уже запущен, текущие изменения будут только в следующей сборке. База [cf885fd6](https://github.com/Cadiocto/Haiku-GPU/commit/cf885fd629e5c62f1627120dd35f82fc81490bf9).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Объединение после №135 и широкая прокрутка DrawingEngine

В tests/run002-desktop-load и tests/run002-tl18-desktop добавлены проверки. SCROLL=1 с ASan+UBSan проверяет BView, 64 смешанных и 40 с нестандартным шагом, 21 отказ, 90 и 270 градусов. Модель TL18 проходит, проверка отсекает ELF модели.

Следующий единый запуск с Direct внутри Live, без установки отдельного HPKG. Применены 6cfaad40 и e7092d35, исправление EGL 7ac36867, контроль частных загрузчиков 28096118, повторы Iris b260a266, AVC/HEVC 6bf6ec6e. Аппаратные результаты №114 и №115 и RC2 сохранены. База [6bf6ec6e](https://github.com/Cadiocto/Haiku-GPU/commit/6bf6ec6e8c520067c42f6822b96497dfb6df5f2e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Частный транспорт AVC и HEVC от FFmpeg 6 до владельца VCS

ASan+UBSan check-media-ffmpeg.sh с FFmpeg 6.1.5 и libva 2.22, AVC High IP и HEVC Main/Main10 1080p прошли до намеренного первого отказа GGTT. В модели подтверждены отсутствие повтора SUBMIT и возврат BCS, проверены пустой поставщик, неполное разрешение профиля и потеря прав.

Ветка с интеграцией 6cfaad40 и e7092d35. NativeMediaAuthority, NativeMediaDesktop, NativeMediaPort, NativeRenderService, RenderMediaFile/Session, renku_iHD, staging, tests/run002-tl17, tl18 и media-file. RC2 и правила адресации не менялись. База [f2d838cf](https://github.com/Cadiocto/Haiku-GPU/commit/f2d838cff0f3020328cbfc2c59b741f74f909708).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Mesa XML и проверка 40 объектов повторной отправки

На закреплённой версии Mesa локально проверены уникальность всех 155 описаний, 4 корректных заголовка и 12 противоречий. Прошли llvmpipe 35840 пикселей, 6144 слова, 6534 байта изображений и ASan+UBSan транспорта.

Исправление CPU №16. В research/tl18-iris изменены layout.py, capture.sh, client-capture.sh, snapshot.c. Добавлены test-primitive.py и repeat-inputs.py. Применяется только к эталонной задаче без устройства. База [9572f402](https://github.com/Cadiocto/Haiku-GPU/commit/9572f4027025952e8cc17cc3967574c20459a4d9).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct 1080p60 и серия коротких команд Iris №16

Имитатор VLD и llvmpipe 1080p60, файл PCM. Полные 45 секунд воспроизведения под нагрузкой 2500/2700, без полных host-наборов с LP_NUM_THREADS=4 показано 2584/2700. Во втором случае p50/95/99 опоздания 150/18720/40584 мкс, |A/V| p99 36630 мкс, 170.7% одного ядра. С паузой и перемоткой 5460 декодировано, 5208 показано, 247 пропусков, 5 до старта, 0 ранних.

[CPU №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52554561756) FAIL на выборе двух форм 3DPRIMITIVE в XML у байта 1324. Архив 18157903750 SHA256 568b46c16eda81ec131dd1bf4b1447306ce4c612744347d8bdb17c2fd272df4d. GPU не исполнялся. База [b260a266](https://github.com/Cadiocto/Haiku-GPU/commit/b260a266ba4e3966c793a356303b9c41f9e45fcf).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris в одном контексте и разбор двух отказов №135

Локально обе полные группы run-host-tests и run-bcs0-host-tests для 0df7807e PASS. Нативно haiku_egl, Iris, app_server, привязка Direct PASS, исполнения на устройстве нет. Новое покрытие в tests/run002-iris/{context.cpp,session.inc,pair.inc,window.inc} и rcs/LIFECYCLE.md.

На 0df7807e [№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889) FAIL. Архив 18160295151 SHA256 25f404a4e7459a402e2b8882c8ce483519da3df8e8716d9bb3a55c0d93057fa4. Ошибка loader.py:183 помешала созданию native-iris/IRIS.sha256. Direct после успешной линковки остановлен именно на отсутствии этого файла. Исправление 7ac36867 уже в ветке. Live не запускался. RC2 не менялся. База [28096118](https://github.com/Cadiocto/Haiku-GPU/commit/28096118b38774f564078d718745294fa7704b91).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct · запуск двух проверок нативных загрузчиков из гостя

На Linux после stage-live-media.sh повторены tests/run002-tl18-desktop/check-direct-native.sh, private-package.py, tests/run002-bview/check.sh, test_guest_probes.py и test_private_mesa.py, код 0. Стенд с dlopen, dlsym и dladdr проверил 25 отказов, 4 подмены ELF, 10 искажений отчётов и два отказа итогового сценария.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1. Кросс-сборка libdrm, EGL и Iris успешна. Ошибка клиентского шага учитывается отдельно. Новые проверки предназначены для следующего объединённого образа. База [358dd751](https://github.com/Cadiocto/Haiku-GPU/commit/358dd7513632bc6988a82b5f9206f398d3413374).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Рабочий стол · переход к композиции после ручного поворота

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-verified-compositor/check.sh ../os --late, затем без --late. Код 0. Проверка CLI и переменных подготовки, манифеста и вызовов ELF хоста. 11 отказов для позднего режима и 9 для базового.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889) ещё собирает независимые компоненты. В него не входят поздний поворот и исправление теста клиента. RC2 и сохранённый поворот остаются без изменений. База [7ac36867](https://github.com/Cadiocto/Haiku-GPU/commit/7ac3686757ba49499b6b771d570c6675375074d5).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №135 · проверка третьего вызова iris-client

Независимо воспроизведено на 0df7807e. Проверка check.sh остановилась с AssertionError в loader.py:183 из-за ожидания только двух режимов. Ранее check.sh запускался до изменения сценария гостя, отдельно прошедшая проверка guest_probes расхождение не обнаружила. На исправленном дереве check.sh с полным каталогом Mesa и с 17 закреплёнными файлами из mesa.git прошёл с кодом 0.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889/job/162595845464), попытка 1, 0df7807e. Шаг 7 сообщил об ошибке, независимые шаги не прерывались. Конкурирующего запуска нет. База [a99b5f9a](https://github.com/Cadiocto/Haiku-GPU/commit/a99b5f9a4ae41861f76dbd80866cf2f7882eebf1).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · проверка устройства, времени и изоляции получателя

Linux, код 0. ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-measurements.sh с PCI.h из RenkuOS 1bc93cc8 и без аргумента. Четыре частоты, 32 контекста и 43 отказа за каждый прогон.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, 0df7807e. Шаг 7 остановлен, остальные проверки компонентов продолжаются. Локально воспроизведено устаревшее ожидание двух запусков в loader.py. Исправление проверяется отдельно. База [0d36afbf](https://github.com/Cadiocto/Haiku-GPU/commit/0d36afbf709041c88ddacaf86c1449e23f44d2d1).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VP9 и AV1 · чтение последнего завершённого слота VCS

tests/run002-tile-program/check.sh с N150_TILE_READBACK=only N150_TILE_FULL=1080 и --private-ffmpeg6, а также с N150_TILE_READBACK=1 на FFmpeg 7. Повтор на объединённом дереве, Linux, код 0. На FFmpeg 6.1.5 суммарно 72 кадра при 1920×1088 и 1920×1080. После av_hwframe_transfer_data совпали 337167360 байт. FFmpeg 7 проверен при 1920×1080 и 640×384.

После старта [№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, 0df7807e. Этот код в его ISO отсутствует. Очередь и преобразование работают на RAM с заполнением поверхности Tile Y эталоном CPU. Проверка не подтверждает аппаратное декодирование. База [6ed3c3fe](https://github.com/Cadiocto/Haiku-GPU/commit/6ed3c3fe28939370cb33e330adf26043dc55b2fa).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · первые кадры и повторные запросы из исходника клиента

Локально исходник из client-source.py собран GCC с заголовками Mesa 236dab66, без тестового драйвера вернул 77. Отдельно полный клиент на llvmpipe проверил 35840 пикселей, 6144 слова и 6534 байта EGLImage. draw-layout.py распознал оба запроса №15 и отверг 5 искажений. Bash и тесты завершились с кодом 0.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, остаётся единственной нативной сборкой. Отдельная проверка исходников Mesa на CPU не меняет Live и не предоставляет допуск RCS. База [4dcb5ef1](https://github.com/Cadiocto/Haiku-GPU/commit/4dcb5ef1a7cc2c14db472a8b956c0e91fedf6a1d).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · привязка поставщика очереди к открытию и закрытию файла

Linux, код 0. N150_TEST_ENGINES=1 N150_TEST_IRIS=1 bash tests/run002-tl18/check.sh под ASan и UBSan с dpc.h из RenkuOS 1bc93cc8 и макетом OS.h. Четыре сеанса, затем четыре без поставщика через N150_TEST_IRIS=empty. В первой плоской сборке не найден dpc.h. Исправлен путь только для отдельного объекта. Повтор TL18_PROFILE=1 N150_CHECK_DESKTOP=1 N150_PRIVATE_CHECK=1 tests/run002-tl17/live-inputs.py прошёл. В ELF проверяются строки iris_authority/v1 и generic/dpc/v1.

После старта [№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, 0df7807e089ae18cfc72564ce01712900f735674. Данный блок ещё не входит в эту сборку. [Окна №22](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812933) прошли, [архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812933/artifacts/18157671740) SHA-256 f4f45980145a4c54e5fc62afa73f99d0ee46f40e765f0cace0eb26f4ae4ba196, проверены 7+14 сумм, 112 кадров и 224 поворота на CPU. База [0df7807e](https://github.com/Cadiocto/Haiku-GPU/commit/0df7807e089ae18cfc72564ce01712900f735674).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Общий профиль Live · композиция с проверкой пикселей перед включением

Linux, код 0. ASan и UBSan, tests/run002-verified-compositor/check.sh и tests/run002-tl18-desktop/check-run.sh. При TL18_PROFILE=1 N150_CHECK_DESKTOP=1 N150_PRIVATE_CHECK=1 проверен tests/run002-tl17/live-inputs.py с 30 файлами в манифесте. Отдельно tests/run002-tl18-desktop/direct-live.py с архивом компонентов №134 и базами №132 и №134. Исходный контроль отверг №134 как чужую базу. Для второй проверки добавлен параметр --reference 134 с отдельной проверкой полного SHA-256.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) и [Iris №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936) завершены успешно. Запрошена одна новая нативная сборка. Работа на физическом 46D4 не подтверждена. RC2, безопасный режим, сохранённый выбор пользователя и поворот не изменены. База [bbe7612f](https://github.com/Cadiocto/Haiku-GPU/commit/bbe7612fe90462e1e53e2da671cac49792880a19).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Mesa Haiku · подключён EGLImage и добавлен седьмой тест гостя

tests/run002-iris/check.sh, check-texture-images.sh, test_private_mesa.py и tests/run002-bview/check.sh на Linux прошли с кодом 0. Новый хеш подготовленного egl_haiku.cpp a9b9521b4d3d487465f6b62dc50d73fb93848f76. В Iris №15 проверены указатели и типы с заголовками Mesa 236dab66, 40000 обращений на 4 потоках и нулевой остаток ссылок. Повторный compute-layout идентичен 7d0a1b7eb6de8f1930f0debf0cacfa06cd570a89f7565ed71cc699d6a906c152.

[Iris №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936), попытка 1, 21cd8d16eb040dd0e3a62752669c3d3b07ec7450, [архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936/artifacts/18156352907) SHA-256 326a73503868fb58fb816d1f262626730d8801ad6c0b6f9a7c74503a78f35329. Все 19 записей проверены. Отдельная проверка API на CPU прошла, нативная линковка и запуск новых методов ещё впереди. База [726b67ff](https://github.com/Cadiocto/Haiku-GPU/commit/726b67ff995404ab08d6498d9f8a061dce4a935c).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №134 · обе загрузки QEMU прошли, образ сверен

[Компоненты](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/artifacts/18155720626) SHA-256 b1d7d2a3b110fc5e70963f7456f07fb26c79f7dc01cb722b87444846e139513f. [Отчёты](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/artifacts/18157141419) d536de3a02723a64b394b647023113f0b4e4e95ecfa44cf7e6a845b6c1520b41. Архив образа d7b99b6f2f791cfd953c178d5987ebdf51a9fc73220257ec253d5a490903dc4d. Linux, код 0 у verify-guest-report-bcs0.py для обеих копий, guest_probes.validate, check-desktop-ledger.py на извлечённом ELF, N150_NATIVE_MESA=1 private_va.py verify из 1b47c940 и tests/run002-tl18-desktop/replay-direct134.sh с ISO №134. В обоих гостевых отчётах 21 строка и один SHA-256 9364e6bf3c094c9e8313f96ecd6a7302ae0d110260abd9b86aa4e71c677e9d76.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470), попытка 1, исходники 1b47c9406b11940ab64c69883e980210b35fa1f4, дерево e0cc2a562703563382eb87f11e3481e0100cb722, RenkuOS 1bc93cc8. [Архив ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/artifacts/18156603846), SHA-256 образа `da7ce5e3e5e289b8cf39761037d845e96b24cd32c0b133be49bdbce1cf318685`, 323813376 байт. Аппаратное испытание не проводилось. RC2 не менялся. База [e24181f4](https://github.com/Cadiocto/Haiku-GPU/commit/e24181f4a156da562f3aae8b3b4142e2381f7429).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Клиент Iris · обмен плоскостями Y и UV через EGLImage

tests/run002-iris/check-texture-images.sh и check.sh прошли. На каждый из llvmpipe и softpipe два цикла, 4 контекста, 8 изображений, точно 6534 байта, 24 отказа. Стенд с имитацией приватных запросов отклонил 5 вариантов без нужной поддержки с кодом 77, повреждение байта вернуло 1.

Проверка с CPU-загрузкой и чтением. Устройство, передача через VCS, scanout и аппаратное исполнение RCS не подтверждены. Старый Direct №134 повторно проверен на 68 входах и эталонной базе №132. База [413cdd90](https://github.com/Cadiocto/Haiku-GPU/commit/413cdd90aceff7a74898e18362424eef0430c779).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct · время показа и непрерывный повтор AVC

FFmpeg 6.1.5 -O2, по 45 с. При 30 кадрах/с показано 1332 из 1350, 18 пропусков в 13 сериях до 3, p99 задержки 55,7 мс, A/V 51,5 мс, 82,1% ядра. При 24 кадрах/с показано 1068 из 1080, 12 пропусков в 7 сериях до 5, p99 62,9 и 56,4 мс, 71,8% ядра. Ранних показов 0. Повторный check-direct.sh с N150_TEST_TIMELINE=only в общей среде и N150_TEST_RENKU_HCP=only на FFmpeg 7 с ASan и UBSan прошёл.

Закрытая группа кадров AVC, программный эталон, модель VLD, llvmpipe и PCM в файл. Нативный вывод, звук и декодирование не измерялись. [Iris №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936) проверяет API EGL на CPU отдельно от [№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470). База [21cd8d16](https://github.com/Cadiocto/Haiku-GPU/commit/21cd8d16eb040dd0e3a62752669c3d3b07ec7450).

## 2026-12-29 · RUN002 / CP37-D · TL18 · EGLImage из GL_TEXTURE_2D на одном экране Gallium

Выполнено 16 запусков ASan и UBSan. За запуск 4 потока, 40 000 обращений, 2 уровня текстуры. При завершении не осталось ссылок. Проверки CI включены в отдельную ветку тестирования Mesa на CPU.

Изолированная проверка API на CPU. Этап 4 Live №134 продолжается. RC2 и поворот без изменений. База [60a9302e](https://github.com/Cadiocto/Haiku-GPU/commit/60a9302e3e24bb6e1bbe8488b5e8051172b82da3).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Видеотекстуры и повторные выдачи EGLImage

Повторены tests/run002-tl18-desktop/check-video.sh с ASan, check-direct.sh для N150_TEST_RENKU_HCP=only на 6.1.5 и 7 и для N150_TEST_WINDOW=only на 6.1.5. Прошли проверка нативной подготовки, повторный разбор архивов №133 и №134 после обновления Iris и проверка встроенного Direct на модели загрузчика.

На общем дереве с 6cfaad40 и e7092d35 объединены правки N150VideoSession, direct-worker и video.cpp. В поддерживающем контексте доступно повторное использование пар EGLImage. Путь VAImage сохраняется, учитываются обе передачи даже при последующей ошибке. У №134 интерфейса создания изображений в Haiku EGL ещё нет. База [d8d6b2fd](https://github.com/Cadiocto/Haiku-GPU/commit/d8d6b2fdbc8c2b16818b6a28c0739a68be7d9125).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Видимые участки BView и смешанная композиция окон

Новые tests/run002-desktop-load/visible.cpp и VISIBLE-RU.md. Команды check.sh с --visible под ASan/UBSan, tests/run002-tl18-desktop/check.sh, check-regions.sh, check-run.sh, check-drawing.sh, tests/run002-pacing/check.sh и проверка частного профиля прошли с исходниками RenkuOS 1bc93cc8.

desktop-visible.patch встраивает передачу до 16 участков непрозрачной заливки одним запросом. Композитор проверяет покрытие повреждения, не публикует неполную сцену и оставляет CPU только неподтверждённую часть. RC2, поворот и штатная настройка рабочего стола сохранены. База [e7092d35](https://github.com/Cadiocto/Haiku-GPU/commit/e7092d35bd8dea0d68939abe007296b501436a03).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Повторная проверка архивов №133 и №134

После [6cfaad40](https://github.com/Cadiocto/Haiku-GPU/commit/6cfaad409ee355af5cba71f6d24d103cf499a6e6) на Linux x86_64 в replay-direct134.sh получен rc=1, client source iris-client.cpp. В check-direct-runtime.py закреплены пары манифестов Iris/Mesa для прежних SHA. На реальных архивах с ISO №132 повторены `bash tests/run002-tl18-desktop/replay-direct134.sh "$Z134" "$ISO132"` и `python3 -B tests/run002-tl18-desktop/private-runtime.py "$DIR133" --reference-iso "$ISO132"`. Обе команды rc=0, 485 ELF и 1683 связи. Изменение любого из двух манифестов отклонено. Обычная проверка Live по-прежнему отклоняет старый клиент. [Детали](experiments/run002/evidence/TL18-DIRECT-LIVE/validation.md).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct в desktop Live, HEVC I/P, окно и Iris

Linux x86_64. У [№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) успешный этап native-components. На 1b47c9406b11940ab64c69883e980210b35fa1f4 N150Player поставляется отдельно. Устранён пропуск Direct при загрузке компонентов в desktop Live и при повторной загрузке по SHA. Временный экспорт №134 с четырьмя новыми файлами проверки прошёл. Вариант №133 с неполным HPKG отклонён. Исправлена локальная настройка PKG_CONFIG_PATH для FFmpeg 6.1.5.

На f3e8a16c совместно прошли Direct, HEVC Main/Main10 I/P, отказы и перемотка. Проверки приложения, окна, клиент Iris, адаптер, tiled и проверка пакетов завершились с кодом 0. На O2 в непрерывных участках 1080p24 пропущено 20/648 кадров, 1080p30 — 66/810. VA смоделирована, llvmpipe, звук в файл. Плавность не принята. Физических действий нет. [Протокол и команды](experiments/run002/evidence/TL18-DIRECT-LIVE/validation.md).

База [1398fa52](https://github.com/Cadiocto/Haiku-GPU/commit/1398fa52c04d04c402012adbf4526debca59d377).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №134 собрал нативные компоненты и пакет Direct

Добавлен tests/run002-tl18-desktop/replay-direct134.sh. Исходный ZIP №133 отвергнут. На оригинальном ZIP №134 прошли девять манифестов и 68 записей, проверка 320 исходников и пяти заголовков Khronos. Репетиция с прежним ISO №132 проверила 485 ELF и 1683 связи. Совпали проверки на текущем и закреплённом коде.

[Задание 162559699376](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/job/162559699376) успешно на попытке 1, SHA 1b47c9406b11940ab64c69883e980210b35fa1f4, дерево e0cc2a562703563382eb87f11e3481e0100cb722. [Архив 18155720626](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/artifacts/18155720626), SHA-256 b1d7d2a3b110fc5e70963f7456f07fb26c79f7dc01cb722b87444846e139513f. [Live](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/job/162576017666) выполняется. База [26a16818](https://github.com/Cadiocto/Haiku-GPU/commit/26a168185980a9c2f0a0e8a47fffbdcfd2de8ed2).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Завершение Iris без пользовательского ожидания

Добавлены RcsIrisPollQueue, контроль остановки в NativeRenderService, проверки в session.inc и iris-peer.inc и порядок завершения в rcs/LIFECYCLE.md. Использованы заголовок и реализация очереди из RenkuOS 1bc93cc8. Поздняя доставка после отказа пробуждения не вызывает отправку.

В частном профиле NativeRcsIrisPort ставит обработчик в отдельную очередь до выдачи работы. При отказе очереди выполнение не начинается. Между опросами блокировка экрана свободна. Завершение для файла выдаётся один раз. В обычной Live-сборке провайдер не зарегистрирован. База [f3e8a16c](https://github.com/Cadiocto/Haiku-GPU/commit/f3e8a16c1a339baccddc24e2b2a732143a14fd0e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct без чтения отброшенных кадров

tests/run002-tl18-desktop/check-direct.sh с N150_TEST_TIMELINE=only N150_TIMELINE_SECONDS=12, FFmpeg 6.1.5 с N150_TIMELINE_O2=1 и FFmpeg 7 с N150_GL_ASAN=1. Прошли проверка нативной подготовки и private-package.py. В обычной сборке сэкономлено 87736320 байт в каждом направлении при 24 кадрах/с и 125337600 при 30.

N150DirectDisplay, Worker и Slot пропускают чтение и загрузку в GL для кадров, отброшенных после WAIT. Следующий кадр готовится заранее в пределах одного периода, максимум 50 мс. Срок показа сохраняется. RC2 и поворот не затрагиваются. База [69dd3891](https://github.com/Cadiocto/Haiku-GPU/commit/69dd389131d09085c5d4e380b159237b265b231d).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Цвет SDR и размеры кадра в Media Kit и N150Player

test-va-streams.sh прошёл на FFmpeg 6.1.5 и 7.1.6. В независимой проверке преобразований проверено по 45210480 пикселей на версию. В check-video.sh с ASan прошли 14 запусков llvmpipe с 566784000 пикселей. Нативная подготовка Direct и проверка состава пакета на хосте прошли.

Run002VideoConvert, Run002YuvDisplay, N150VaTransfer и AvPlaneUpload учитывают полный и ограниченный диапазоны BT.601 и BT.709. Добавлены обработка краёв и поддержка 854×480. Поля crop, ещё не применённые в Media Kit, остаются на штатном пути. Поворот и RC2 сохранены. База [90bf0b84](https://github.com/Cadiocto/Haiku-GPU/commit/90bf0b846dc346301517e1063a820503710d65fb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Сериализация Iris и поток кадров

Добавлен NativeRcsIrisPort, частный вход в NativeRenderService, проверки отказа до привязки и возврата блокировки между наблюдениями. В tests/run002-iris/check-file.sh с ASan и UBSan прошли два открытия, четыре задания в RAM, 6144 слова, 108 записей таблицы. В tests/run002-tl18/check.sh с N150_TEST_ENGINES=1 N150_TEST_IRIS=1 прошли четыре сеанса.

Частный профиль N150_DESKTOP_IRIS_PORT разделяет резервирование памяти до запуска рабочего стола и разрешение конкретного файла после получения поколения. До привязки нет доступа. Ожидание файла уступает блокировку рабочего стола между проверками. RC2, поворот и состав установленной системы сохранены. База [719dd916](https://github.com/Cadiocto/Haiku-GPU/commit/719dd9161807d19c44d68eefb222891eff327963).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Занятый движок и продолжение 2D после паузы

Проверены tests/run002-tl18/check.sh без дополнительных двигателей и с N150_TEST_ENGINES=1 N150_TEST_IRIS=1, tests/run002-tl18-desktop/check.sh, check-regions.sh, изолированная подготовка и bash experiments/run002/run-bcs0-host-tests.sh на 1b47c940. В каждом из четырёх сеансов на вариант проверены обе паузы и дальнейший BLT.

Для валидного REGIONS при подтверждённой паузе BCS владелец возвращает DEFERRED до обмена данными. Клиент проверяет весь ответ, оставляет текущую область CPU и на следующем кадре заново читает источник. Номер задания не расходуется. Потеря ответа или расхождение прерывает поток. Формат структуры 592 байта, RC2 и поворот сохранены. База [7a049e4d](https://github.com/Cadiocto/Haiku-GPU/commit/7a049e4d30fe0793cd7a74c9d5c62fc1512ce2e4).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Фрагменты окон и время подготовки слоя

В tests/run002-desktop-load добавлены MIXED-RU.md, ADMISSION-RU.md и парные прогоны. Локально прошли check.sh с --check-admission и ASan/UBSan, tests/run002-tl18-desktop/check.sh и check-regions.sh с закреплённым RenkuOS. При потере результата уже начатой операции повторов нет.

N150FrameClient за один проход подготавливает разрозненные непрозрачные COPY при совпадающих координатах чистых буферов. Сверяются все 9216000 байт. Ограничение N150_LAYER_ADMISSION_US оставлено выключенным по умолчанию. RC2 и оба поворота сохранены. База [d492ea60](https://github.com/Cadiocto/Haiku-GPU/commit/d492ea60cf9565a732261b01ac9c1a93b1f3089a).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct и непрерывность воспроизведения после задержки

В tests/run002-tl18-desktop/check-direct.sh добавлена опция N150_TEST_TIMELINE=only. Локально с N150_TIMELINE_SECONDS=12 проверены две сборки. В каждой декодировано 312 кадров с учётом перемотки, пять обработаны до точки старта, все 614000 стереопар совпали с PCM 48 кГц.

В N150DirectSlot и direct-video.patch исправлен переход с кадра 12 к 19 после задержки на 320 мс. Разрешено догонять поток при точном числе пропущенных кадров от 1 до 15. Предварительные кадры не публикуются. Правила перемотки и штатный CPU-путь сохранены. База [0ea0a85e](https://github.com/Cadiocto/Haiku-GPU/commit/0ea0a85ebe6116912ffb0cc06bb03c4273adf328).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Сверка таблиц AV1 и статуса Gen12

Сопоставлены девять закреплённых файлов Intel и шесть Mesa. В tests/run002-tile-program/avp-proof.sh для обоих вариантов libva под ASan и UBSan совпали четыре инициализатора по 15104 байта. Исправлен путь к заголовкам локальной проверки. В check.sh добавлена проверка запрета записи CDF и некорректного порядка значений.

В Intel media-driver 24.4.4 метод ReadAvpStatus для Gen12_Base оставлен заглушкой. Общий код использует 0x2b08, однако маска и смысл нулевого результата для 46D4 не доказаны. Опрос этого регистра оставлен в модели. В обычной сборке AV1 отклоняется до записи контекста. RC2, поворот и публичные возможности сохранены. База [bd780880](https://github.com/Cadiocto/Haiku-GPU/commit/bd78088013025f89c6f32ea86e2969aaf12f6d63).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Владелец Iris и возврат управления рабочему столу

Добавлены NativeRcsIrisPeer.h, iris-peer.inc и проверка частного объекта. В четырёх запусках макета каждый раз два отказа GGTT позволили возобновить BCS, отзыв разрешения во время выдачи удержал память. Команды N150_TEST_ENGINES=1 N150_TEST_IRIS=1 bash tests/run002-tl18/check.sh, tests/run002-rcs-owner/check.sh, tests/run002-iris/check-file.sh и N150_PRIVATE_CHECK=1 N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py с закреплёнными исходниками.

NativeRcsIrisPeer связывает две последовательные выдачи NativeRcsIrisSession с CandidateEngineOwner, паузой BCS, выдачей страниц и возвратом RCS. Сборка №134 на 1b47c940 ещё выполняется и не содержит этот код. RC2 и поворот сохранены. База [4f6f2b16](https://github.com/Cadiocto/Haiku-GPU/commit/4f6f2b167208b339f59cca5630fe2d984c98f870).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Очередь VCS для VP9 и AV1

Добавлены Gen12TileJob и NativeTileQueue, расширены NativeVcsEngine и проверки ресурсов. В каждой из двух локальных сборок FFmpeg прошли 36 кадров, 30 переносов состояния и 10 отказов. Проверка интеграции частных модулей прошла.

Изолированная очередь формирует пакет HCP или AVP и проверяет его до отправки. Статус VCS, видимость памяти и пиксели на 46D4 пока не подтверждены. Публичные маски, RC2 и поворот сохранены. Сборка №134 выполняется на 1b47c940 без этих правок. База [dfb34ff0](https://github.com/Cadiocto/Haiku-GPU/commit/dfb34ff0573b77f9a7308158b53025db3823fb54).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №134 запущен · сверка компонентов HCP

python3 -B tests/run002-tl18-desktop/private-runtime.py ../native133 --reference-iso ../live132/RenkuOS-N150-BCS0-Live.iso. Проверены 22 файла Direct из №133, 320 исходников, 5 заголовков Khronos, ELF и их зависимости. Пройдена проверка 14 неполных комбинаций нового интерфейса и шести смешанных комплектов.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) и [окна №21](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351447), attempt 1, SHA 1b47c9406b11940ab64c69883e980210b35fa1f4, tree e0cc2a562703563382eb87f11e3481e0100cb722. Новый исходный код после завершения №133. Не дублировать. База [1b47c940](https://github.com/Cadiocto/Haiku-GPU/commit/1b47c9406b11940ab64c69883e980210b35fa1f4).

## 2026-12-29 · RUN002 / CP37-D · TL18 · HEVC Main/Main10 от FFmpeg до закрытой очереди

Выполнены tests/run002-hcp-file/check.sh на частной сборке FFmpeg 6.1.5 и libva 2.22, ASan/UBSan, Direct 6.1.5 и 7.1.6 по семи профилям, check-streams.py с --require-transport --require-conversion. При повторном запуске на объединённых исходниках указан PKG_CONFIG_PATH для локальной dav1d.pc. Проверка Direct №133 и исходной упаковки пройдена повторно.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) завершён с ошибкой упаковки и не повторялся. [Оконный №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325626) SUCCESS. Новая нативная проверка объединяет исправление упаковщика, peer/v3, изолированный объект владельцев, изменения 2D и частный HEVC. База [041bdaf9](https://github.com/Cadiocto/Haiku-GPU/commit/041bdaf993021a8bce93d95f22459112fea99c19).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №133 · исправлена среда упаковки Direct

На исходных входах выполнены verify-direct.py и direct_payload.py --stage, 44/44 SHA-256 из семи манифестов. bash tests/run002-tl18-desktop/replay-direct133.sh с исходным ZIP и OS 1bc93cc8 прошёл, затем private-package.py и check-direct-native.sh на дереве после stage-live-media.sh. Неподготовленное дерево ранее правильно отклонено из-за AVFormatReader.cpp.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) attempt 1, SHA 1e28e9525d37d0c0ed6231e871a2c7baeccd8743, tree 72f691ab4994ce406371231c9d5536a5d052ef0d. Job 162535554067 FAIL, live 162555757010 skipped. [Архив 18150759261](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493/artifacts/18150759261) SHA-256 761a4f47e6cdeb8731b792379f00272d6ec966a8ba89a57c244b133e30770e48 перепроверен. ISO №133 нет. База [9d247d62](https://github.com/Cadiocto/Haiku-GPU/commit/9d247d625dfcea4d359fc6f6530128a074ee58f5).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · отдельное владение при очистке последнего файла

Пройдены ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh с заголовками libdrm и N150_PRIVATE_CHECK=1 N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py ../os. Самостоятельная RAM-проверка очереди также прошла.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) продолжает проверку отдельной программы Direct после нативного рабочего стола. Поддержка peer/v3 и эти изменения появятся только в следующей сборке. База [f04dbc31](https://github.com/Cadiocto/Haiku-GPU/commit/f04dbc3168f2eb452b4c1e9a9920ea592aabdb8e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Повторная выдача RCS0 · peer/v3

Пройдены tests/run002-rcs-owner/check.sh и run002-iris/check-file.sh с ASan/UBSan, run002-tl18/check.sh без дополнительных движков, с N150_TEST_ENGINES=1 и N150_TEST_IRIS=1 или empty, run002-tl18-desktop/check-run.sh, live-inputs.py с N150_CHECK_DESKTOP и N150_PRIVATE_CHECK. Исправлены предупреждение компилятора о nullable предыдущем состоянии и старое ожидание трёх пауз в модели. Для проверки клиентского ELF использован check-run.sh с его скомпилированным входом.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) использует peer/v2, его проверять инструментами из исходного коммита. Ветка теперь требует согласованную пару модулей peer/v3. Сервис v7, установка RC2 и геометрия экрана не менялись. База [3a490fa7](https://github.com/Cadiocto/Haiku-GPU/commit/3a490fa7107fdd11aabca2418c8e8b8dfc238994).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Адреса поверхностей VP9 и AV1 · выдача владельца

На объединённых исходниках повторены оба режима tests/run002-tile-program/check.sh. Указаны N150_TILE_OWNER_REFERENCE из закреплённого Intel media-driver, N150_INTEL_TILES и N150_MESA_TABLES. Исправлена проверка полей без сравнения padding. Пройдены freestanding, ASan и UBSan.

Проверено на хосте. Передача команды LOAD выключена, STOP и MOCS3 проверены моделью. Публичная маска осталась прежней. В [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) этих изменений ещё нет. База [2ca3f9ad](https://github.com/Cadiocto/Haiku-GPU/commit/2ca3f9ad7d928b396de0d3c85108206e8783c491).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Отдельная компиляция владельцев и полный контрольный ввод Iris

N150_PRIVATE_CHECK=1 N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py ../os. Сначала в сокращённом экспорте теста отсутствовала регистрация родительского Jamfile. Экспорт расширен до той же строки SubInclude, что в сборке. Повторно пройдены обе штатные раскладки и сборка Linux REL с раздельной проверкой символов. bash -n прошёл.

[Iris №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52537621842) attempt 1 SUCCESS, SHA 0ac3e1c1a7e4b14817f7973984f635b3bdf32ae1 tree 0fb5720232eab53986e203968d2fa2ab6a41eff3. [Архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52537621842/artifacts/18150119793) SHA-256 f89734a32d6a30be6c1b6b5909a2e8c91ac95721ecf1b68cc54a0fa661c592d2, проверено 18/18. Это CPU no-op без RCS0. База [5360c645](https://github.com/Cadiocto/Haiku-GPU/commit/5360c645c9c04838a2ef5c886c251ed14454e389).

## 2026-12-29 · RUN002 / CP37-D · TL18 · app_server · перекрытия и стоимость небольших изменений

См. tests/run002-desktop-load/DRAWING-RU.md и DRAWING-RESULTS-RU.md. Повторены check-drawing.sh с ASan/UBSan, скалярная версия, run002-tl18-desktop/check.sh и check-regions.sh на настоящем BRegion. Прошли 64 смешанных запроса, 14 отказов, 90/270 градусов и запасная _CopyRect.

Сравнение с 1e28e952 на Linux, два порядка AB/BA и два ядра виртуального хоста. [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) собирается на прежнем коде. Перенос результатов на частоту панели пока невозможен. База [544794e7](https://github.com/Cadiocto/Haiku-GPU/commit/544794e76b64f7750a8d5cf91deeed359fc5e4cf).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Личный видеоканал AVC IP и HEVC HCP

Выполнены tests/run002-media-file/check.sh с reference/host и media11/vdbox для FFmpeg 7.1.6 и --private-ffmpeg6 для 6.1.5, ASan/UBSan. Пройдены run002-vcs-owner/check.sh, run002-tl18/check.sh с N150_TEST_ENGINES=1 N150_TEST_IRIS=1. Первый N150_CHECK_DESKTOP=1 tests/run002-tl17/live-inputs.py отказал с bad include media/gmmlib/LinearSurface.h. Отделены приватные заголовки от штатного профиля, повтор прошёл вместе с новой регрессией.

Штатный render_service/v7 без регистрации, active_codecs=0. Вариант N150_DESKTOP_MEDIA_FILE имеет отдельный внутренний интерфейс media_file/v1. В [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) этих изменений ещё нет. База [0ac3e1c1](https://github.com/Cadiocto/Haiku-GPU/commit/0ac3e1c1a7e4b14817f7973984f635b3bdf32ae1).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Mesa Core · два полных набора входов

Изменены capture.sh, snapshot.c и README-RU.md. Пройден bash -n и локальные тесты ввода в предыдущем коммите. Данные генерирует только no-op в отдельном каталоге с umask 077. Архив содержит отчёты.

Только research/tl18-iris и журналы. Параллельный [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) продолжает собственную нативную сборку. Новая проверка работает на процессоре без устройства. База [22b5c604](https://github.com/Cadiocto/Haiku-GPU/commit/22b5c604b0367aab491c22b51d5547ae5cd4d01f).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · полное начальное содержимое GEM

Обновлены tests/run002-iris/{cpu-resources.inc,session.inc,context.cpp}. Пройдены check-file.sh с ASan и UBSan и локальная запись с обратным чтением синтетического набора из 26 объектов при N150_IRIS_FULL_INPUTS=1.

Оба локальных набора run-host-tests.sh и run-bcs0-host-tests.sh на 1e28e952 завершились с кодом 0. [Нативный №133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) проверяется отдельно. Новые правки пока в тестах. База [c4584793](https://github.com/Cadiocto/Haiku-GPU/commit/c458479382e11753cb0a6da4f0ff16c3745670e8).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · от EXECBUFFER2 до подтверждения возврата окна

Выполнены ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh с двумя путями к закреплённым заголовкам libdrm, N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py ../os, N150_TEST_ENGINES=1 N150_TEST_IRIS=1 bash tests/run002-tl18/check.sh. Все прошли. На дереве №133 также пройден run-bcs0-host-tests.sh.

[Iris №13](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52535439860) attempt 1 SUCCESS, 957bb405e91435a2e2338aa31391387610776f29, tree c8c51061fe0d473d175009acbda42e079f79a035. [Архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52535439860/artifacts/18150138031) SHA-256 0e35281476a9ff1c6b8aeaeba283341cb067a583be3314f5743e767cdf1b11b2, повторно сверены 18/18. Linux, no-op, GPU=NOT_RUN. №133 строится из более раннего 1e28e952. База [1da2d314](https://github.com/Cadiocto/Haiku-GPU/commit/1da2d3145147e0027c2b633a7fb6d2c032a5b1a3).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VP9 и AV1 · очередность тайлов и опорных кадров

См. tests/run002-tile-program/README-RU.md. Для N150_INTEL_TILES и N150_MESA_TABLES использованы закреплённые vdbox 24.4.4 и Mesa ANV. Дважды пройден bash tests/run002-tile-program/check.sh с reference/host и с --private-ffmpeg6, libva и приватной сборкой 6.1.5. Воспроизведено на объединённом дереве.

Статус VCS=NOT_RUN, обратное обновление энтропии моделируется. Частный код ещё не подключён к выдаче задач устройству. Нативный [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) запущен раньше этой группы. База [c60ce9aa](https://github.com/Cadiocto/Haiku-GPU/commit/c60ce9aaa8ba0d486446bd2ea5f0acbc6655e6bd).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Проверка второго старта до запуска проб

Изменены boot/media/guest_probes.py и tests/run002_guest_report_bcs0.py. Повторены python3 -B tests/run002_bcs0_contract.py, tests/run002_platform_provider_v4.py, tests/run002_guest_report_bcs0.py и experiments/run002/boot/media/test_guest_probes.py. Пройдены все четыре проверки, добавлено 17 отрицательных сценариев.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) и [Iris №13](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52535439860), попытки 1, ещё выполняются. Эти изменения идут после их исходников. Профиль рабочего образа, RC2 и host-валидатор без изменений. База [957bb405](https://github.com/Cadiocto/Haiku-GPU/commit/957bb405e91435a2e2338aa31391387610776f29).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris с двумя независимыми компиляциями Core

bash -n experiments/run002/research/tl18-iris/capture.sh. Без каталога снимков обе локальные проверки check-file.sh под UBSan и ASan+UBSan завершились с rc=0, стек теста в пределах 4096. Внешний запуск изменяет только исследовательскую задачу.

[Live №133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) attempt 1, 1e28e9525d37d0c0ed6231e871a2c7baeccd8743, дерево 72f691ab4994ce406371231c9d5536a5d052ef0d. [Модель окна №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325626) идёт отдельно. База [ac87b070](https://github.com/Cadiocto/Haiku-GPU/commit/ac87b07049939f4211aa1c5f2149645d897aa2bb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Импорт полных снимков Mesa в RAM-стенд

bash tests/run002-iris/check-file.sh с UBSan, а также ASan+UBSan с заголовками libdrm 2.4.134. Первое расширение теста дало стек 6016 байт. Вынесено чтение данных без встраивания, сохранена граница 4096. Повторный тест контекста прошёл.

[Live №133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) attempt 1, 1e28e9525d37d0c0ed6231e871a2c7baeccd8743, дерево 72f691ab4994ce406371231c9d5536a5d052ef0d. [Модель окна №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325626) идёт отдельно. База [1e28e952](https://github.com/Cadiocto/Haiku-GPU/commit/1e28e9525d37d0c0ed6231e871a2c7baeccd8743).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris в окне NativeRcsDesktop и объединённая нативная проверка

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh <drm> <drm>, bash tests/run002-rcs-owner/check.sh, N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py <Source>, rc=0. В №132 независимо проверены все 162 записи SHA256SUMS, private_va.py verify с N150_NATIVE_MESA=1, 52/52 активных пакетов и v1 непосредственно из HPKG. Два verify-guest-report-bcs0.py с SHA и строгий guest_probes.validate прошли.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f80. [ZIP 18149177710](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149177710) SHA-256 b51790068f3355dc1e2ca3430f471eaed6d81bdeb0a60583def0ce7d68a5bb0f. Распакованный ISO 323 813 376 байт, SHA-256 861896170ad614e00903f1c1509cda55dbb58b929801ea22cae757b18e8d7cd5. База [bf3cde0e](https://github.com/Cadiocto/Haiku-GPU/commit/bf3cde0edf97958776560f9b6d230bc07680e261).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Явный режим I/P для частного N150Player

N150_TEST_RENKU_IP=only N150_TEST_VA_TRANSFER=1 bash tests/run002-tl18-desktop/check-direct.sh <host> <Source>, повтор с частным FFmpeg 6.1.5, общие прогоны tests/run002-stream/check.sh на обоих ABI. rc=0. Загруженный ZIP №132 проверен с распаковкой и SHA-256 ISO.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f80. [ZIP 18149177710](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149177710) SHA-256 b51790068f3355dc1e2ca3430f471eaed6d81bdeb0a60583def0ce7d68a5bb0f. Распакованный ISO 323 813 376 байт, SHA-256 861896170ad614e00903f1c1509cda55dbb58b929801ea22cae757b18e8d7cd5. База [575e780c](https://github.com/Cadiocto/Haiku-GPU/commit/575e780c2c4750b4acef5bc1ce218ac1df233630).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Две загрузки №132 и проверка пропуска строк после внешних правок

В модели check-rows.sh с ASan+UBSan для SSE2 и SCALAR=1. В полном переборе 184 сессии, 6072 запроса, 1509 внешних правок, 1491 пропуск и 184 сбоя выдачи. Дополнительно в объединённом дереве по 21 сессии с seed 150018, rc=0. Проверка 9 216 000 байт сохранена.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) SUCCESS, attempt 1, 09d01f803e53f2d320b766a0626863e031137cce. [Журналы 18149109787](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149109787) SHA-256 21be1bc12d86498ce0c066c835c2b3cc67ade500118d6309125a7560fc248f52. База [66cab730](https://github.com/Cadiocto/Haiku-GPU/commit/66cab730379567412af145e528ef63ab1fc5693a).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Общий бюджет AVC и HCP и повторная выдача VCS

N150_TEST_ENGINES=1 N150_TEST_IRIS=1 и empty для tests/run002-tl18/check.sh, tests/run002-vcs-owner/check.sh, tests/run002-tl18-desktop/check-run.sh, N150_CHECK_DESKTOP=1 tests/run002-tl17/live-inputs.py. Старые проверяющие точно воспроизвели desktop-pair.txt №131/132. Новый код отверг обе сборки v1.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 прошёл этап 5 на 09d01f80. В том составе peer/v1, этот коммит переводит внутренний контракт на peer/v2. RC2 и поворот не затрагиваются. База [2dde6ee6](https://github.com/Cadiocto/Haiku-GPU/commit/2dde6ee66e5a3e268e2532510477a09e9dbb3f87).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Пара Iris через RcsExeclist и возврат после STOP

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh <drm> <drm>. Для общей очереди добавлена линковка RcsStage.cpp. Пройдены tests/run002-rcs-window/check.sh, tests/run002-rcs-owner/check.sh, N150_CHECK_DESKTOP=1 tests/run002-tl17/live-inputs.py. Компиляция с -Wframe-larger-than=4096, rc=0.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 прошёл CP37-D, этап 4 идёт на 09d01f80. Этот код не входит в №132. База [abb8d395](https://github.com/Cadiocto/Haiku-GPU/commit/abb8d3951dabc501e541ced73f824afe83424b43).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Пропуск неизменённых строк после двух повторов

Три серии по три парных прохода tests/run002-desktop-load/check.sh с --repeat-regions. Проверки SSE2, скалярной обработки, изменений в середине, B_BUSY, прерываний и искажений. В объединённом дереве ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-desktop-load/check.sh <Source>, rc=0.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 собирает 09d01f80. Полный bash experiments/run002/run-bcs0-host-tests.sh на fdb56d63 завершён с CP37D_BCS0_HOST_QUALIFICATION=PASS. Новые строки проверены отдельно. База [435358a1](https://github.com/Cadiocto/Haiku-GPU/commit/435358a1d79c9ab45d0d5df2bb6bffaa08503378).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Частный Media Kit для приложения Direct

bash tests/run002-tl18-desktop/check-direct-native.sh <staged> и python3 -B experiments/run002/integration/check-direct-runtime.py <native132> --reference-iso <122.iso>, rc=0. Повторены политика зависимостей, отказы при подмене файла и проверка частного загрузчика.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f803e53f2d320b766a0626863e031137cce, дерево 88df8197ab4c27c3ee90cf41c83315af4094c835. [Нативный архив 18147309418](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18147309418) SHA-256 5b5e1ea36a17b401b82fb891bef43d2dff3fd8597e6b3c869dfec21a5e143853. База [be13838f](https://github.com/Cadiocto/Haiku-GPU/commit/be13838f8c71cd8067fbcd9bb0c974b6799a6e6e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Core без pbuffer убирает посторонние отображения AUX

sha256sum --quiet -c SHA256SUMS и сравнение четырёх layout. Совпали Core без поверхности для обоих seed и ES, SHA-256 7d0a1b7eb6de8f1930f0debf0cacfa06cd570a89f7565ed71cc699d6a906c152. tests/run002-iris/check.sh с Mesa 236dab66 и check-file.sh с ASan+UBSan, оба rc=0.

[CPU Iris №12](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52529470373) attempt 1, 6c6eb51767de62768866c82cafbc3b390d020acf. [Архив 18146954184](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52529470373/artifacts/18146954184) SHA-256 bac3d743c2881e5bfcb4f63fd4b246922862221e7fb6ab32fadcbcf38fbbf2eb. [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) эту правку пока не содержит. База [a108f20a](https://github.com/Cadiocto/Haiku-GPU/commit/a108f20ac532c428bca42a5063e15f07934f3446).

## 2026-12-29 · RUN002 / CP37-D · TL18 · HEVC Main и Main10 в очереди NativeVcsDesktop

N150_HEVC_DESKTOP=1 bash tests/run002-hevc/check.sh <host> <vdbox>, повтор с частным FFmpeg 6.1.5 и dav1d. Соответствующие прогоны test-avc-idr.sh. Оба ABI проверены с ASan+UBSan. В объединённом дереве tests/run002-vcs-owner/check.sh и N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py <Source> прошли с rc=0.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, исходники 09d01f80. Этот код в его образ не попадёт. Тестовые регистры и кадры не дают аппаратного допуска. База [15dad38a](https://github.com/Cadiocto/Haiku-GPU/commit/15dad38af3799aaba17c833608709fa56c1a92d0).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Возврат полос по строкам и замер задержки после повторов

Для двух серий taskset -c 8 bash tests/run002-desktop-load/check.sh <Source> --repeat-regions <WORK> <out>. Затем ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-desktop-load/check.sh <Source> и bash tests/run002-tl18/check.sh, rc=0. Первое объединение выявило конфликт transfer.inc из теста видео. Генерируемый файл сервиса теперь выбирается первым.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 прошёл native без этого изменения. Физические RC2 и Chuwi остаются без изменений. База [386b7d9a](https://github.com/Cadiocto/Haiku-GPU/commit/386b7d9afba4cff41bfa52f1c85b51bf904b2430).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Нативные компоненты №132 и явный выбор renku-ip

unzip -tq, source.txt, sha256sum --quiet -c для IRIS/MESA/DIRECT/desktop-elf/MEDIA/PLAYER/DECODER, check-desktop-ledger.py на нативном n150_offscreen_review. Две сборки test-va-playback.sh на приватном FFmpeg 6.1.5 с N150_DIRECT_HOST и N150_MEDIAKIT_STREAM=1, после первой устранено предупреждение о позиции объявления. Код возврата обоих 0.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f803e53f2d320b766a0626863e031137cce, дерево 88df8197ab4c27c3ee90cf41c83315af4094c835. [Нативный архив 18147309418](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18147309418) SHA-256 5b5e1ea36a17b401b82fb891bef43d2dff3fd8597e6b3c869dfec21a5e143853. База [6c6eb517](https://github.com/Cadiocto/Haiku-GPU/commit/6c6eb51767de62768866c82cafbc3b390d020acf).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris №11 разделил Core и ES, повтор без поверхности

sha256sum --quiet -c SHA256SUMS, diff -u layout.txt core-layout.txt. У ES и Core без различий первичных пакетов, но 3 разных STATE_HASH. Локально bash -n capture.sh, python3 -B test-resources.py и gcc -Wall -Werror -O2 probe.c с заголовками Mesa, libEGL и libGLESv2. Четыре прохода VERIFY_SW=1 при LIBGL_ALWAYS_SOFTWARE=true.

[№11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52527424549) attempt 1, fb7788deff866cec7fdf7043b4b6b32685803876. [Архив 18147567075](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52527424549/artifacts/18147567075) SHA-256 a9e9e0c172449e625677d8dc778d3b7cdba03965770b63701629835019628635. [Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) независимо продолжает 09d01f80. База [fdb56d63](https://github.com/Cadiocto/Haiku-GPU/commit/fdb56d635a23773675676b1f75f2a980292e697b).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Оконный клиент Direct и сборка с закрытым комплектом FFmpeg

tests/run002-tl18-desktop/check-direct.sh на FFmpeg 6.1.5 и 7 с N150_TEST_VA_TRANSFER=1, check-direct-native.sh, check-window-headers.sh. Включены 7 профилей, откат, пауза, seek, открытие повторно и смена размера от 128×80 до 1920×1080 при кодировании высоты 1088.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 всё ещё на 09d01f80. Изменения предназначены для следующего объединённого запуска. База [c5b67df9](https://github.com/Cadiocto/Haiku-GPU/commit/c5b67df95488205b1453c1cb5548c9edfdf6351b).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Отдельный дисплей VA для H.264 I/P

ASAN_OPTIONS=detect_leaks=0 RUN002_AVC_ASAN=1 N150_INTEL_MFX=$KIT/reference/mfx bash experiments/run002/media/test-avc-idr.sh <va22> <ff6>, повтор с --host-ffmpeg7 <ff-sdk>. Затем media/libva/test-va-loader.sh <va22> и tests/run002-va-query/check.sh <ff-sdk> <libva22>. Все четыре вызова прошли.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 собирает 09d01f80. Этот код в нём отсутствует. RC2 и поворот сохранены. База [57f7a263](https://github.com/Cadiocto/Haiku-GPU/commit/57f7a263e643c1eff3cfeb40366e1d267b3e5538).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Прямой поворот до 16 областей, измерение повторов и изменений

Linux x86_64, команды и сценарий в tests/run002-desktop-load/REGIONS-RU.md, статистика в evidence/TL18-CODE11/regions/summary.json. Проверены 3072 кадра на BRegion и методах композитора, 90° и 270°. Повтор check-repeats.sh и tests/run002-tiled/check.sh прошёл. Вызовы 1536 → 768, передача в каждом направлении 3185049600 → 1592524800 байт.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, выполняется. [Iris №11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52527424549) на fb7788de проверяет исправление №10. RC2 и оба направления поворота сохранены. База [fb7788de](https://github.com/Cadiocto/Haiku-GPU/commit/fb7788deff866cec7fdf7043b4b6b32685803876).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Привязка снимка состояния Mesa к конкретному запросу

Артефакт 18145804261 SHA-256 aa12fc93753cc840e757c8a9ad0dafad57cf8065259a697ceafeb9f7ae9391fc. Первый сбой ValueError state object size changed из resources на строке 103. На момент отказа зафиксировано 0 ненулевых байтов из 2097152 для AUX. На исходном layout.py новый test-resources.py воспроизвёл ту же ошибку, после исправления код 0.

[Iris №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52525614225) на 52d3b7c9, попытка 1, FAIL. [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80 продолжается отдельно. RC2 без изменений. База [86203e26](https://github.com/Cadiocto/Haiku-GPU/commit/86203e2641d3e5cac97b6be7b75af2e8a4ae7dab).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VP9 и AV1 · фильтры, тайлы и перенос вероятностей

Запуск bash tests/run002-stream/check.sh с $KIT/reference/host и с --private-ffmpeg6 ../os ../osva/src/libs/n150_va ../f6build, N150_INTEL_TILES=$KIT/media11/vdbox N150_AV1_SPLIT_GROUPS=1 N150_MESA_TABLES=$MESA/src/intel/vulkan N150_STREAM_ASAN=1 ASAN_OPTIONS=detect_leaks=0. Повторено после интеграции с VAImage, оба кода 0. Исходные логи FFmpeg 6.1.5 SHA256 0d5bbec2a3bb9472548c30a672fcf0fbe7385d9b12a20d2e695082c16530d5c6 и 7.1.6 bf5143df97dec7f950fb069722307e7ee642a5179cc3722688855b811d6ab184.

В [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, этих правок нет. Отдельный [Iris №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52525614225) остановился при чтении размера состояния второго задания. RC2 и поворот сохранены. База [53a22f4c](https://github.com/Cadiocto/Haiku-GPU/commit/53a22f4c718994e7df6f77be8c09f4252db7ccba).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Привязка двух слотов Iris к завершению предыдущего задания

Linux. Пара в tests/run002-iris/context.cpp и pair.inc с NativeCache.cpp и RcsContext.cpp, ASan/UBSan, -Wframe-larger-than=4096. В окружении ptrace LeakSanitizer вернул 1, повтор с ASAN_OPTIONS=detect_leaks=0 дал 0. N150_TEST_ENGINES=1 N150_TEST_IRIS=1 N150_OS_PARTS=$OS bash tests/run002-tl18/check.sh и N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py $OS завершились с кодом 0.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, выполняется без изменений этого блока. Нет аппаратного вердикта. RC2 и поворот сохранены. База [93fb9807](https://github.com/Cadiocto/Haiku-GPU/commit/93fb9807e90b7ef79a71329b8463219381e49222).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Проверка отчёта перед запуском гостевых программ

Ранее boot/media/guest_probes.py разрешал старт для 31 из 40 повреждённых входов. Выполнены python3 -B experiments/run002/boot/media/test_guest_probes.py и bash tests/run002-bview/check.sh (Linux, код 0). Добавлены тесты на полном штатном отчёте. Виден результат только модели.

В [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, этого изменения нет. Строгая проверка на хосте остаётся обязательной. RC2 и поворот не затронуты. База [ea79b003](https://github.com/Cadiocto/Haiku-GPU/commit/ea79b0039f735b110fb72f0a457c9a8aa926f6eb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VAImage в видеотекстуры и программное восстановление AV1

Первый запуск FFmpeg 7 вернул 127, причину подтвердить не удалось. На 6.1.5 обнаружено отсутствие программного декодера AV1 при пропуске PTS. Изолированная сборка с libdav1d 1.5.1 и MOV, VA остаётся на av1. Команды в app_server/DIRECT-PLAYER-RU.md. Логи SHA256 для 6.1.5 243cd08725d7617983709d77a5f6562c919682fa6b657b4d81b80c941123ab9f, 7.1.6 9bc20356b2811dd2cc2e669ecc9b69f41db73d5c9200408f17806a664103fbe4, базовый FFmpeg 6 a93bcfbfbee3b4b8158250d827ed229da8c41971ce45c6bb359cf5594828cb95. Все три кода 0.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, выполняется. [Iris №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52525614225) на 52d3b7c9, попытка 1, отдельный контроль на CPU. RC2 и поворот сохранены. База [52d3b7c9](https://github.com/Cadiocto/Haiku-GPU/commit/52d3b7c94075ae4ffeb403780ba08ab71b190def).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Сравнение управляющего compute в GL Core и ES

В research/tl18-iris изменены probe.c, capture.sh, snapshot.c, layout.py и README. Локально gcc -O2 -Wall -Werror с заголовками Mesa 236dab66, VERIFY_SW=1 c N150_CORE=1 и без него, bash -n capture.sh, check.py на №9, коды 0. Запрашивается только отдельная CPU-сборка Iris.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, собирает компоненты. [Оконный контроль №19](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524933959), попытка 1, PASS. RC2 без изменений. База [5d2ab722](https://github.com/Cadiocto/Haiku-GPU/commit/5d2ab722393c4832a09eb270b30d7cdaccfaa7a6).

## 2026-12-29 · RUN002 / CP37-D · TL18 · HEVC Main и Main10 через контракт владельца VCS

Linux x86_64. bash tests/run002-hevc/check.sh $KIT/reference/host $KIT/media11/vdbox и с --private-ffmpeg6 $FF6 $VA22, оба кода 0. SHA-256 логов FFmpeg 6.1.5 769b7ce1025ad1269869346c72f88eaece06d4428adfe9ddd5f5c04b0bc0892a и 7.1.6 7b941df5b2cd3fb9a6b6a2ade8e5581e60c8bd47559ed67be7b5aab480dd83e7. Повтор проверки чтения отчёта до и после рабочего стола в tests/run002-tl18/check.sh, 4 прогона PASS.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) запущена на 09d01f803e53f2d320b766a0626863e031137cce, дерево 88df8197ab4c27c3ee90cf41c83315af4094c835, попытка 1. Этот блок в неё не входит. RC2 и поворот сохранены. База [09d01f80](https://github.com/Cadiocto/Haiku-GPU/commit/09d01f803e53f2d320b766a0626863e031137cce).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Восстановление отчёта desktop после №131 и проверка активных пакетов

Сценарий №131 воспроизведён на offline diagnostics 18142434776. В серийном логе отсутствовал generic/n150_offscreen_review/candidate_boot_exercise/v1. Новый boot/check-desktop-ledger.py отклонил реальный ELF №131 с кодом 1. В stage-live-service.py зарегистрирован gN150BootReport с теми же exerciseOps и report, в CandidateBootExercise.cpp вызов старта у этого представления отсутствует. Формат и проверка отчёта, стек и ограничения DMA сохранены.

Предыдущая [№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) завершилась на попытке 1. В очередь отправляется новый [desktop session]. Драйвер RC2, ускорители и поворот не изменены. Допуска на физический запуск пока нет. База [fa9b97d9](https://github.com/Cadiocto/Haiku-GPU/commit/fa9b97d90ad90861cbdd8322edf95e2229b0ca87).

## 2026-12-29 · RUN002 / CP37-D · TL18 · BCS REGIONS, профиль Iris №9 и цепочка AVC IDR → P → P

Сборка модулей №131 прошла, проверены ведомости IRIS 7, MESA 17, desktop 7 и DIRECT 16, стек 11/11 и ускорители 2/2. Гость вернул candidate_ioctl=boot errno=-2147459069 и partial field=boot. Сверены попытки 1 [№8](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52514110607) 18141452703 SHA256 7b743bc4f479b71979a9e329d441303ae0688c52a5b361a08a604ec3ca001dcd и [№9](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52514750841) 18142515967 SHA256 1aaed45e616450d97b8bdcf47095b502bfa327d5d81c0835b24b2ae36f247801. В №9 PIPE_CONTROL +428 = 0x40103021, запрос и ожидание +476/+488 используют 0x4208. Трасса CPU.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) на 20744597, попытка 1, FAIL в первой загрузке QEMU. В профиле desktop не зарегистрирован candidate_boot_exercise/v1. Live не опубликован. RC2 и поворот сохранены. База [868447b4](https://github.com/Cadiocto/Haiku-GPU/commit/868447b44497dc20d219075005939e140f55c115).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Проверка плотной выдачи BCS0 и последовательные кадры AVC

Linux x86_64. ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined N150_TEST_ENGINES=1 N150_TEST_IRIS=1 N150_OS_PARTS=<os> bash tests/run002-tl18/check.sh, bash tests/run002-vcs-owner/check.sh с санитайзерами и RUN002_AVC_ASAN=1 N150_INTEL_MFX=<mfx> bash experiments/run002/media/test-avc-idr.sh <va> --host-ffmpeg7 <sdk> вернули 0. Изменены DesktopFrames, CopyJob, NativeCache, NativeCopyController, NativeFrameArena и семейство NativeVcs с тестами. Для 57560e1d прошли также media и cp35.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876), попытка 1, кросс-сборка Mesa прошла. В этой версии отдельного запуска Live нет. RC2, поворот и прежняя физическая точка №115 сохранены. База [9d10d632](https://github.com/Cadiocto/Haiku-GPU/commit/9d10d6324c601a6a2246a49a0e908f0a9749bb44).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Повтор Mesa с изменённой синхронизацией AUX на CPU

В research/tl18-iris/prepare.py применена та же функция выбора движка. На Linux x86_64 повтор python3 -B tests/run002-iris/check-aux.py <Mesa>/src/gallium/drivers/iris/iris_state.c и разбор prepare.py завершились с кодом 0.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) выполняется, попытка 1. Изменены только материалы стенда. RC2 сохранён. База [c0d5fb17](https://github.com/Cadiocto/Haiku-GPU/commit/c0d5fb176d709e746078a58e0f1843fd1148af2d).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Выбор физического движка для AUX в Iris

В [Iris №7](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52498944881) база 0x4200, запрос на 476 и ожидание на 488 оба обращались к 0x42c8. Проверены rcs/stage-iris.py, mesa.git, research/tl18-iris/layout.py и tests/run002-iris/check{,-aux}. На Linux python3 -B tests/run002-iris/check-aux.py <Mesa>/src/gallium/drivers/iris/iris_state.c вернул 0 на 236dab66.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) выполняется без изменений этой серии, попытка 1. RC2 не менялся. База [57560e1d](https://github.com/Cadiocto/Haiku-GPU/commit/57560e1d275ef8b23190211aaf793ea6400520fb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Обе группы из WORK включены в исходники

Linux x86_64. bash tools/verify.sh, bash tools/start.sh с отдельным каталогом, bash tools/branch.sh для клона от 5d2e74bb, git apply --check --index --whitespace=error, затем git apply --index по каждой группе, сверка с wip/index.txt, bash tools/check-draft.sh, bash tools/test.sh build и desktop из комплекта вернули 0. На 15 путях изменений от 8269489b до передачи не было. 12 изменённых файлов и три новых, +855 −56. Сборка Meson 1.8.4 и Ninja 1.12.1, llvmpipe/softpipe, контроль отказа GPU на CPU.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) на 20744597, попытка 1, дошла до кросс-сборки Mesa. Этот коммит пропускает CI во избежание дубля. RC2 и поворот сохранены. База [f155d079](https://github.com/Cadiocto/Haiku-GPU/commit/f155d079dc2f11c1c6a0211c226d117cbef95df8).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Операнды и косвенные ресурсы Iris

Изменены research/tl18-iris/{README-RU.md,layout.py,snapshot.c,capture.sh}. Временные файлы находятся вне артефакта. Linux x86_64, bash -n capture.sh и python3 -m py_compile layout.py вернули 0. Повтор №130 через evidence/TL18-CODE11/replay130.sh с архивом 18136559683, SHA-256 b7b1e4794f2c7e6dbce2d2f82692b193333920f831c70908d58c3bea6ceff3e1, вернул 0. Исходный запуск остался FAIL.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) выполняется, попытка 1 на 20744597. Изменён только отдельный эксперимент Mesa без доступа к GPU. RC2 сохранён. База [5d2e74bb](https://github.com/Cadiocto/Haiku-GPU/commit/5d2e74bb7878aded2658454624f9d2ec485bb8f6).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Передача «ХАЙКУ КОД 11» и восстановление 15 файлов

Восстановлены 12 изменённых и 3 новых файла из рабочего дерева 8269489b. Патчи, проверенные на исходной базе 8269489b1c6efe6b8dbf57166b5f54d1fda5fc84, воспроизводят дерево f323764f0c09ea44341586a83baf83ab76b2499b, +855 −56. Сверены режимы и 15 Git blob. Прошли ASan/UBSan Iris, проверка четырёх идентификаторов Mesa, capture-time, отдельные и совместные тесты TL18, BRegion. Серии quick, build, desktop и media на базе прошли локально. FFmpeg 7.1.6, Meson 1.8.4. [Сводка и команды](experiments/run002/evidence/TL18-CODE11/validation.md).

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) идёт на момент записи, попытка 1, [20744597](https://github.com/Cadiocto/Haiku-GPU/commit/207445979a8cfdb780d714878ea48e0efc840ba4), профиль [desktop session]. Два черновика хранятся как патчи и не входят в исполняемый код №131. Новая запись журналов не запускает дубль. До аппаратной приёмки остаются интеграция, проверка результатов и измерения на N150.

## 2026-12-29 · RUN002 / CP37-D · TL18 · Приёмка №130 и исправление анализа стека

Воспроизведено NATIVE_BCS0_STACK_AUDIT=FAIL: unbounded computed branch. В n150_offscreen_review анализатор пропускал формы индекса size_t при 0x3bf9b и 0x3c6f0. Изменены tests/run002_native_stack.py и tests/run002_native_stack_test.py. Добавлены два положительных случая и девять отказов, лимиты не изменены. Повтор из корня проекта через bash experiments/run002/evidence/TL18-CODE11/replay130.sh /path/to/offline-130.zip. [Журнал](experiments/run002/evidence/TL18-CODE11/replay130.txt).

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для 368bd93f238e68f0356a95deafb8c748361b4ee7 завершилась с ошибкой на этапе 5. [Архив проверки](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059/artifacts/18136559683) и [нативные компоненты](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059/artifacts/18135508024) скачаны, оба SHA-256 сверены. Live пропущен. Физических запусков не было. RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · HEVC Main и Main10 от 128×80 до 4K

База bb9294f2e69bda1fd883988607acd46f78b0504c. Linux x86_64, ASan/UBSan, ASAN_OPTIONS=detect_leaks=0 bash tests/run002-hevc/check.sh с FFmpeg host, Intel 24.4.4 и заголовками FFmpeg 6.1.5. Дважды пройдено с кодом 0. Повторный запуск в общей копии после VP9/AV1 дал идентичные восемь строк HEVC. Сверен SHA256SUMS в experiments/run002/evidence/TL18-HEVC.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Группы тайлов AV1 и VP9 в частном VA

База 45fd566de372d709ea56926cf3f212b9dcf96fc4. Linux x86_64, FFmpeg 7.1.6, ASan/UBSan, N150_INTEL_TILES, tests/run002-stream/check.sh и оба check-direct.sh/check-video.sh прошли в общей копии, выход 0. Повторно собраны 6 единиц с заголовками FFmpeg 6.1.5. Две серии и команды в experiments/run002/evidence/TL18-VLD-TILES.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Границы 61 команды Iris

База b47c23925ce45b99b6031cb42de1f8265468dd33. [Iris №6](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52497631785) на 76c9e1798b6685e34acdc53af495691842529ac7 прошёл. Попытка 1, архив 18136105024 SHA-256 66d1d7e2eca0fb0de3b8b0b2c449e4a54f945ea4ba3aa003549a50d7baa74080. Проверены source.txt, SHA256SUMS, совпадение iris.txt с №5 до байта. Linux x86_64, сверка GenXml и полей, выход 0. 26 команд render, 35 compute. Сохранены layout.txt и source-layout.txt. На тестовых данных прошли пять проверок полей, включая три отрицательных.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка EGL в каждом процессе и старт регистратора

База 76c9e1798b6685e34acdc53af495691842529ac7. Linux x86_64, ASan/UBSan, tests/run002-iris/check.sh, tests/run002-bview/check.sh, test_guest_probes.py, test_private_mesa.py прошли, выход 0. Повторно проверены все четыре сценария в общей копии. 22 варианта недопустимой подстановки, в том числе перенесённый клиент без канонического имени. Пройдены 44 заголовка RenkuOS, check-headers.py и live-inputs.py с N150_CHECK_DESKTOP=1.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Две отправки на закреплённой версии Iris

База 7e16600807eb10f04eda17e019f727582fadd9ef. [Контроль Iris №5](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496345764) на 2dc031621cb92d90feccc1f6b219fed544120ada прошёл. Попытка 1, архив 18133873981 SHA-256 5560c066c6ccd9a9e5e011953913b6cc4202d509d12c6cbcd548c270f7fc4200 получен и сверен, включая SHA256SUMS и source.txt. Контрольные копии в experiments/run002/evidence/TL18-IRIS25. Локально check.py прошёл на полученной паре. Дополнительный layout.py загружает 155 описаний Gen12 из сверенного дерева genxml. Проверены контрольная пара PIPE_CONTROL и END и шесть ошибочных вариантов.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повторное измерение p95 и времени потока

База 2dc031621cb92d90feccc1f6b219fed544120ada. Linux x86_64, taskset -c 3,4,5 bash tests/run002-desktop-load/bench.sh с источниками RenkuOS и базовым FrameClient из 7c224d2b, выход 0. Повторный compare.py совпадает побайтно с обеими сериями. SHA-256 with-thread-time.json 8b0935885c6f6009607bad56566b7e093284da1adb3a404ad758768cc833278e.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Время жизни BO тестового устройства Mesa

База 368bd93f238e68f0356a95deafb8c748361b4ee7. [CPU №4](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52493950124) fcfc060447aed858a99654559bc2f4855dc52163, попытка 1, архив 18133427128 SHA-256 181e562c28cca2a78f5a4badbb138b7e164b0da00e3797f4acab1c87a9e030eb скачан и сверен. Пин Mesa 236dab66, 1428 целей. Ошибка double free при повторном обращении к BO 3 в стенде drm-shim. Исходная реализация тест инициализации провалила, после prepare.py выдержала 65 536 пар get/put и одно освобождение.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Перенос библиотек C++ в сборку Mesa

База c6cf2bf842754a61d121f68cee333158cc623e96. Хост Linux x86_64. Чистое дерево №129 прошло полный набор CP37D_BCS0_HOST_QUALIFICATION и CP35. Новые tests/run002-iris/runtime.sh, sdk.sh, check-headers.py прошли. Два тестовых ELF остаются доступными после переноса, Linux libstdc++ отвергнута. В Jam клиент №129 успешно зависел от libstdc++.so.6, линкер вне контейнера потерял -lstdc++. Вывозим из того же контейнера файлы библиотек с проверкой SONAME и архитектуры и создаём относительные ссылки.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368), попытка 1, [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Шаги 6/7/9/10 прошли. На шаге 8 HAIKU_CXX_HEADERS и HAIKU_SYNC_UAPI прошли, iris_kmd_backend.c собран. При линковке libEGL_n150.so.1.0.0 (1366/1366) ld не нашёл -lstdc++. Live пропущен. [ZIP 18133567584](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368/artifacts/18133567584) скачан, SHA-256 9cadca66a300e2a05c6cf17f7bb0e4bd5f33eb6b5ad1e22ddb432c0e1548c8ca, source.txt, IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256 сверены. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. RC2, поворот и физические результаты №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повторное использование участков и смешанная нагрузка

База 462da7c15655c9e2775937c113a21b41cdcfa44c. Linux x86_64, tests/run002-desktop-load/bench.sh, ASan/UBSan, режимы N150_TEST_IRIS=empty и 1, check-regions, pacing и live-inputs прошли. В шести прогонах 1728 кадров, NV12/P010, прокрутка, потерянный ответ, два угла. Порядок воспроизведения и исходная версия клиента в experiments/run002/evidence/TL18-DESKTOP-LOAD. SHA-256 comparison.json 7e728a465da7eb856bb1bf921d5aa720a012ebe6974f3e2374d05e5a763e699f.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368), попытка 1, [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Шаги 6/7/9/10 прошли. На шаге 8 HAIKU_CXX_HEADERS и HAIKU_SYNC_UAPI прошли, iris_kmd_backend.c собран. При линковке libEGL_n150.so.1.0.0 (1366/1366) ld не нашёл -lstdc++. Live пропущен. [ZIP 18133567584](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368/artifacts/18133567584) скачан, SHA-256 9cadca66a300e2a05c6cf17f7bb0e4bd5f33eb6b5ad1e22ddb432c0e1548c8ca, source.txt, IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256 сверены. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. RC2, поворот и физические результаты №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Отдельная сессия для процесса VA

База bfb2ee920269dc81a2135075df410fbbac67fdfe. На Linux ASan/UBSan прошли tests/run002-tl18/check.sh в профилях N150_TEST_IRIS=1 и empty, tests/run002-vcs-owner/check.sh, tests/run002-tl18-desktop/check-run.sh, 16 проверок native_stack и стадирование. Совпадение VCS и эпохи дисплея проверено на модели. При несовпадении, отзыве или другом номере открытой сессии профили не выдаются.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, шаги 6 и 7 успешны, ошибка целевой Mesa, другие проверки выполняются. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Linux Iris №4](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52493950124) на fcfc0604 проверяет связку с Gallium.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Взвешенные опоры H.264 High

Родитель fcfc060447aed858a99654559bc2f4855dc52163. Команды и результаты в experiments/run002/evidence/TL18-AVC-WEIGHTS. Сверены README и два журнала. Linux, ASan/UBSan, восемь потоков, 16 IDR и 160 P, включая 80 с весами. 860 сравнений таблиц WEIGHTOFFSET по 98 слов с Intel 24.4.4. Отклонено 3360 изменений и устаревших опор. Заголовки FFmpeg 6.1.5 прошли компиляцию.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, шаги 6 и 7 успешны, собирается целевая Mesa. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Linux Iris №4](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52493950124) на fcfc0604 проверяет связку с Gallium.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Linux Mesa 25.3.6 и прямое связывание Gallium

[Программная проверка №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213), 0410e684, прошла сборка 1428/1428, включая iris_kmd_backend.c, установлена libgallium-25.3.6.so. Дальше код 1 до запуска, в сборке отсутствовал intel_noop_drm_shim. Сверен артефакт 18132303210, SHA-256 e917b24636bd6dc99a91e23de5b1f49732ac885b60bad0549ed79cb6db65296e. По src/intel/meson.build нужен набор intel,drm-shim. Для сборки без GLX и X11 по src/egl/meson.build проверяем зависимость EGL от libgallium. Обе команды прошли bash -n.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, шаги 6 и 7 успешны, собирается целевая Mesa. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Последовательные кадры H.264 High с одной опорой

База 895b78bd421af12cff1495188bda804014f30d9e. Команды и SHA-256 в experiments/run002/evidence/TL18-AVC-IP, все три файла сверены. Linux FFmpeg 7.1.6 и libva 1.22, компиляция с заголовками FFmpeg 6.1.5, ASan/UBSan, сравнение с Intel 24.4.4. 8 IDR + 80 P, 4 потока, 1360 ожидаемых отказов. Отдельно 6 размеров IDR и совместная модель M2/RCS/VCS с 96 BLT прошли. На Linux наибольшая статическая рамка NativeVcsEngine.cpp 608 байт.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Программный эксперимент №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213) на 0410e684 отдельно проверяет формирование команд Iris.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка всех битов конечной записи RCS

База 7c224d2bb1cbc57acd7d7ca233edd2e28eccc2be. На Linux ASan/UBSan, -Wframe-larger-than=4096, tests/run002-iris/check-file.sh, TL18-CROSS/trace/replay.py и check.sh прошли. Проверены 128 однобитных вариантов конечного PIPE_CONTROL в двух заданиях, 18 наложений и 34 расхождения образов. Повтор на версии теста с независимым разбором позиций полей также успешен.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Программный эксперимент №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213) на 0410e684 отдельно проверяет формирование команд Iris.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Частичная композиция фрагментированных окон

База 0410e6845a92e133bda3e1b38b3687ae8cd0e629. На модельном тракте app_server → NativeRenderDriver → NativeRenderService проведено ещё 6 пакетов, 96 BLT, обе ориентации. На Region.cpp, RegionSupport.cpp и Rect.cpp из RenkuOS 1bc93cc8 и тестовом ioctl прошло 10 пакетов, 8 вырезов, порог 256/257 и потеря результата. ASan/UBSan, live-inputs.py, BView и pacing прошли. В №128 отдельно сверены 27 подготовленных исходников и семь ELF.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Программный эксперимент №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213) на 0410e684 отдельно проверяет формирование команд Iris.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Формат PIPE_CONTROL Gen12.0 и чистый повтор №128

База acc506a5419330e9fe7336ea436259c2cd15320f. Сверен gen120.xml Mesa 236dab66, blob ec9746ea970eebec861d638fe197357c33e1237c. Адаптированы поиск и контроль post-sync. Локальная парная модель двух запросов прошла, 6 изменений отклонены. Чистое дерево 4744de8e сборки №128 прошло CP35, run-host-tests.sh и run-bcs0-host-tests.sh, код 0.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка входа Linux в контейнере

[Программная проверка №2](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492376783) на 8f6b7941 прошла подготовку без /dev/dri. На втором этапе проверки источника Git сообщил о разных владельцах корня рабочей копии хоста и контейнера. Выход 1 до компиляции, артефакта нет. Синтаксис команд YAML и Bash проверен. Применён точный каталог данной рабочей копии к трём операциям чтения Git. Глобальные настройки не меняются.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повтор проверки Iris в чистом Ubuntu

База 3c4cc1329463831f1bfdb567c2f8a58a937ff648. [Проверка Iris №1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492125207) на cb5f90ae завершилась до сборки с кодом 77, на хосте есть /dev/dri. Артефактов нет. Проверку переносим в одноразовый контейнер Ubuntu без передачи устройств. Список зависимостей чистого контейнера дополнен средствами сборки. bash -n и проверка структуры YAML прошли.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Владение контекстом EGL и изоляция программной проверки

База cb5f90ae1c030c3d40afcc6425c06b699ca4d89b. tests/run002-iris/check.sh, 16 закреплённых файлов, test_private_mesa.py, test_guest_probes.py и tools/test.sh build прошли. Программные реализации проверили по 35840 пикселей, llvmpipe ещё 6144 слова, 12 новых отказов через context-loader.py. [Проверка Iris №1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492125207) на cb5f90ae завершилась до сборки с кодом 77, на хосте есть /dev/dri. Артефактов нет. Проверку переносим в одноразовый контейнер Ubuntu без передачи устройств.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Сверка запросов и позиций PIPE_CONTROL

База 0a2718e2ac8024326f4180047f82277fbb4e97f9. Поступили все три исходных файла Mesa 236dab66 для проверки подготовки. prepare.py выполнен на точных Git blob, код 0. Для проверки check.py из 39.txt собрана пара с ролью исправленного BO. Прошли 448 и 744 байта, отклонены шесть несовпадений размера, флагов, вида, адреса, порядка и синхронизации. Данные контрольные, собственную трассу ожидаем в отдельном эксперименте.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Отдельная проверка формирования запросов Iris

База cf9be8194485f1729eadd1e0e8f2604b631726d4. Для №129 подтверждён запуск 52491099368, компоненты 162389165987. Выполнены повторные stream, Direct и check-video с ASan, код 0. Программные GL-проверки охватили 13 × 36864000 и один набор 87552000 пикселей. Начат полный локальный повтор чистого дерева №129. Проверена структура отдельного задания Linux на правах чтения.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Совместный кандидат после №128 и защита опорных кадров

База 2ca99ba8212fbf986431687991cd96e78fbb7591. Linux, tests/run002-stream/check.sh и tests/run002-tl18-desktop/check-direct.sh на данных handoff, код 0. Протокол v1, 7 контролей, поиск с отказом, повторное согласование, 50000 PTS, 11 файлов и 33 поиска. Модель iHD для 4 кодеков, 22 отправки, отклонены 30 неверных ссылок, 4 старых привязки и 8 преждевременных перезаписей. Независимый повтор на настоящих ELF №128 прошёл. Новый кандидат запрашивает desktop session.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404), попытка 1, [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Базовые компоненты, рабочий стол и Direct прошли. Первый сбой на шаге 7 в tests/run002-iris/loader.py, не найден include/drm-uapi/drm.h. Шаг 8 и Live пропущены. Скачан и сверен [ZIP 18131184353](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404/artifacts/18131184353), SHA-256 49925384f490b187fcf6fb1d6253330af375cbffd5de6d3d0dfa58b2ef8f2b05. Проверены source.txt, семь ELF и DIRECT.sha256. verify-desktop-run.py --native-dir подтвердил BView и render_service/v6 у трёх модулей. Набор входов и независимый шаг 8 исправлены в 36586586. [Окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) прошло. RC2, поворот и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Нативная пара BView и проверка вывода

Родитель 9062218fe8216b295838e647f53a10452a88b87a. На Linux с 44 сверенными заголовками RenkuOS 1bc93cc8 клиент и четыре файла сервера компилируются. tests/run002-bview/check.sh и check-headers.sh, tests/run002-tl18-desktop/check-run.sh, live-inputs.py с N150_CHECK_DESKTOP=1, run002_bcs0_contract.py и test_guest_probes.py прошли. Модель двух профилей Mesa, 17 чтений, 1740800 пикселей, 18 отказов, 5 проверок ожидания, 32 отрицательных проверки ELF и пакета.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, шаг 6 прошёл, ошибка на шаге 7, шаг 8 пропущен, ждём журнал и остальные результаты. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка клиента и ELF на этапе сборки

Родитель 2c8b3394e20f614ae314cc15d5eb0214a1c69617. Точный вход сборщика из 11 файлов Mesa повторил ошибку отсутствующего drm.h на дереве №128. Повтор на 16 проверенных файлах с check.sh прошёл. Прошли проверка SDK, C и C++ UAPI, test_private_mesa.py, test_guest_probes.py и загрузчик с eglGetProcAddress из Mesa 236dab66. Отклонены шесть дефектных ELF и старый клиент №127 без импорта setenv.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, шаг 6 прошёл, нативная проверка ещё выполняется. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Завершение RCS и возврат данных

База 41aac25aa68b017f3907b19692d2f3c7fd3e9e72. Linux, ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh с заголовками libdrm 2.4.134, повтор TL18-CROSS/trace/replay.py и check.sh, совместные модели M2/RCS/VCS и stage прошли, код 0. Два контекста в памяти, 18 наложений, 34 изменения образа, проверка финальной записи отдельно от освобождения задания. Ошибка после подтверждения остановки сохраняется и при поздней смене номера.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Корень PPGTT и адрес пакета для каждого контекста Iris

База 3658658640cf519564bb6a682e2665f4fbab8efb. RcsIrisContext строит неактивные страницы кольца и контекста по неизменяемому снимку VM. Старшие разряды адреса пакета и адрес корня проверяются отдельно. Фиксированный путь принимает только прежний kRcsBase. Смена ревизии при отмене запрещает повторный запуск старого образа даже с теми же номерами.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Полный набор заголовков для проверки EGL

База d6f73f9703ad739c75396a1ac59484daabcd5bfa. Точное воспроизведение шага 7 изолированного клиента №128 на 11 файлах Mesa нашло недостающий include/drm-uapi/drm.h. Полный каталог Mesa в отдельном тесте скрывал эту ошибку. В mesa.git добавлены пять заголовков со сверкой git hash-object. Временный каталог проверки содержит оба UAPI.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Сверка версии сервиса и результатов гостя

База a7f3996d77d0843cc0007513d3c98d1bec5aec28. Исправлены устаревшие надписи V5_DESKTOP на V6_DESKTOP, разнесены тесты профиля без регистрации и с владельцем пула. Проверены YAML и bash -n всех шагов offline-bcs0. Linux, tests/run002-tl18/check.sh, N150_TEST_ENGINES=1 плюс N150_TEST_IRIS=1, код 0. Аналогично с N150_OS_PARTS на профиле №128, код 0.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Исправления №127, резервирование VCS и общий кандидат

База d6bfac8ad52edd6644315804eee650ddf1b64f84. На заголовках Mesa 236dab66 воспроизведён sys/ioccom.h. Для Haiku sync_file и dma-buf теперь используют локальный drm.h с нужными типами и номерами операций. Внешние дескрипторы ограждений, импорт объектов и внешняя сигнализация не объявляются. В контейнере владельцу возвращаются только каталоги generated.x86_64. Очистка проверяется отдельно. Ошибки Ninja собираются за один прогон.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585/job/162362891360) 4a9e8299, попытка 1, FAILURE. Артефакт 18128869404, SHA-256 c98bfc4f7ddcf1344369f380947b0041a43cc346cad6c20f2fff940d27db4f21 проверена. Шаги 6/7/10 прошли. HAIKU_CXX_HEADERS=PASS, stdlib.h найден. Шаг 8 остановился на iris_fence.c, include/drm-uapi/sync_file.h:18, отсутствует sys/ioccom.h. На шаге 9 NATIVE_DESKTOP_COMPONENTS=PASS, затем rm получил Permission denied при очистке generated.x86_64. Проверены IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256. Live пропущен.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Контрольное окно BView и частный загрузчик EGL

База fda665ffcad90bf35ad29355d4678f6563dbcebf. Профиль рабочего стола запускает --check-view на одноразовой гостевой копии после подтверждения чужого VGA. В EGL исправлено освобождение ресурсов при отказе создания экрана. На хосте прошли run002-bview/check.sh, check-run.sh, тесты pacing и guest_probes, private_mesa, запуск гостевой оболочки на стенде. Код 0.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585/job/162362891360) 4a9e8299, попытка 1, FAILURE. Артефакт 18128869404, SHA-256 c98bfc4f7ddcf1344369f380947b0041a43cc346cad6c20f2fff940d27db4f21 проверена. Шаги 6/7/10 прошли. HAIKU_CXX_HEADERS=PASS, stdlib.h найден. Шаг 8 остановился на iris_fence.c, include/drm-uapi/sync_file.h:18, отсутствует sys/ioccom.h. На шаге 9 NATIVE_DESKTOP_COMPONENTS=PASS, затем rm получил Permission denied при очистке generated.x86_64. Проверены IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256. Live пропущен.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Отдельный клиент EGL в desktop service v6 и разбор №127

База 7a7beaf9ea12bb4aa548369092053fd5633f3c1a. Разрешение на внешнее открытие требует подтверждения провайдера для текущей команды, эпохи и номера подключения. Дескриптор EGL ограничен запросами DRM, допуск проверяется повторно. В сборке модуля и приложений ABI v6 обновлён согласованно.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585/job/162362891360) 4a9e8299, попытка 1, FAILURE. Артефакт 18128869404, SHA-256 c98bfc4f7ddcf1344369f380947b0041a43cc346cad6c20f2fff940d27db4f21 проверена. Шаги 6/7/10 прошли. HAIKU_CXX_HEADERS=PASS, stdlib.h найден. Шаг 8 остановился на iris_fence.c, include/drm-uapi/sync_file.h:18, отсутствует sys/ioccom.h. На шаге 9 NATIVE_DESKTOP_COMPONENTS=PASS, затем rm получил Permission denied при очистке generated.x86_64. Проверены IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256. Live пропущен.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Пул поверхностей AVC и выбор декодера Media Kit

База be9a137392178d412f8f49b8a5439f1cb4c65387. Для владельцев с reservePool поддержаны до 64 целей с собственной PPGTT и NV12 при одной задаче в полёте. В Linux под ASan/UBSan прошли test-avc-idr.sh с libva, MFX и FFmpeg 7, tests/run002-vcs-owner/check.sh, tests/run002-stream/check.sh и tests/run002-tl18-desktop/check-direct.sh. Код 0.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 собирает Mesa. Пул проверен с модельным владельцем. Аппаратные P/B, HEVC, VP9, AV1 и показ не подтверждены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Частная память Iris в профиле рабочего стола

База 852ac075ce4019633fd91365058af339c2db39ea. Во всех единицах модуля --desktop выбран N150_DESKTOP_IRIS. Проверка готового ELF ищет код резервирования. Объявления провайдера отделены от кода устройств и VM. Отдельная компиляция выявила зависимость заголовка памяти от косвенного KernelExport.h, добавлено прямое включение. Тесты после правки прошли.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 прошла шаги 6 и 7, выполняет 8. Сборка не содержит эту дельту. Прежняя физическая точка №115. Установка и испытания устройства не выполнялись.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Завершение RCS при закрытии и новое поколение VM

База 7089e579c13778ae75fa5839a9f48bc722ff6955. В освобождении файла вместо единственного опроса разрешено ожидание до предела самого владельца. Закрытие передаёт последнюю подтверждённую тройку generation/sequence/cookie. Повторная выдача VM требует очистки всех страниц и более нового номера файла. Добавлен отсутствовавший i915_drm.h в сокращённый набор libdrm для CI.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 выполняется отдельно, компоненты без ISO. RC2 и физический результат BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Контексты Iris, проверка 3D и вычислений

Поверх f08e3a08fc15e6d8b540d0ba3983ab0bb388e84a. Linux, tests/run002-iris/check-file.sh с ASan/UBSan, check.sh с Khronos и исходниками Mesa, TL18-CROSS/trace/replay.py, test_private_mesa.py и test_guest_probes.py завершились с кодом 0. Повторно проверен подготовленный backend Mesa. Для явной карты из одного RCS0 индекс 1 теперь отклоняется. Для двух псевдонимов RCS0 раздельный номер хранится до снимка VM.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) для 4a9e8299 ещё выполняется и не включает эту дельту. Нативный Iris, RCS0 и показ на панели не подтверждены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повтор вывода и измерение обновлений рабочего стола

База 114fee4dda6f8dfad4727a73e5013ee63daf306c. После отказа B_BUSY обе ветви Compositor сохраняют область для следующего обновления. Проверены запись в передний буфер и анализ парных серий. Linux, tests/run002-pacing/check.sh с ASan/UBSan, tests/run002-tl18-desktop/check.sh, N150_CHECK_DESKTOP=1 tests/run002-tl17/live-inputs.py и metrics-test.py завершились с кодом 0.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 ещё собирает компоненты, шаг 6. Изменения после этого SHA ожидают интегрированной сборки. RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Срок показа, повторная привязка и опорные кадры

База dcd7cc628a1f36a5b5ec478bb162828039c60725. В приватном профиле AVFormatReader рассчитывает границу поиска и срок показа по исходным тикам. Сохранены отсутствующие PTS, DTS и неопределённая длительность. Исправлен сбой sequence+1 после повторного BIND в том же файле. Клиент проверяет опорные поверхности H.264, HEVC, VP9, AV1 до SUBMIT. Хостовые проверки из RUN-STATE прошли с rc=0, также test-va-streams.sh и test-avc-idr.sh с FFmpeg 7.1, libva и MFX из комплекта NEXT.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 выполняется отдельно, этих изменений там нет. На N150 проверены только прежние BCS0. RC2 не менялся.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Передача изменённых прямоугольников

База 915419992b527af673891baf432de3dcbb1d36d1. В RenderFrameAbi добавлена операция REGIONS при неизменном размере команды. Драйвер проверяет границы обоих буферов и все координаты. После полной проверки кадра в ядре возвращаются только строки назначения. На модельной серии из 8 кадров для каждого угла 46 079 840 Б входа + 46 581 764 Б выхода вместо 147 456 000 Б вместе. Это экономия 37,16% на границе user/kernel. Заливка 183×85 передаёт 0 + 62 220 Б. Ошибка старого ожидания двух завершений в тесте инъекций после изменения числа копий устранена явной проверкой всех 10 точек отказа. Linux rc=0 для tests/run002-tl18-desktop/{check,check-run}.sh, tests/run002-vcs-owner/receipt.py и обеих команд ниже.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 ещё выполняется. Данный коммит войдёт в следующую сборку. Новых ISO, измерений на панели и изменений установленного RC2 нет.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Перенос видимых областей окон в BCS0

База 4a9e8299e1dd681f70ab6bcd7f344bf46dd4230b. Компоновщик копировал окна на CPU в обход DrawingEngine. desktop-compose.patch собирает видимые непрозрачные участки и фон с разными шагами строк в одно задание. Повтор, смещение и обратный ход проверены с поворотами 90 и 270. Исправлен ложный успех при пропущенном возврате заливки 0xa5a5a5a5 (старая проверка, тест rc=134). Вместо константы инвертируются ожидаемые байты. Linux rc=0 для check.sh и check-run.sh в tests/run002-tl18-desktop с os-parts и совместной проверки ниже.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) собирает 4a9e8299, [окна №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265568) PASS. Этот коммит сохранён без второго запуска CI. RC2 и полученный владельцем результат №115 без изменений.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Заголовки C++, Iris и поверхности v1

База cd9eefa71fd69d809efcefa3581da385aeb0befc. Сверены SHA-256 и source.txt артефакта 18126962891. build-mesa.log содержит headers/posix/stdlib.h:130. В вызове brw_analysis_performance.cpp все -isystem SDK стоят до cstdlib. Для C++ использован -idirafter и добавлена проверка с -H до сборки CLC. Согласован POSIX mapper. Linux GCC 14, Meson 1.8.5, rc=0 для bash tools/verify.sh, bash tools/start.sh, python3 tests/run002-iris/check-headers.py, bash tools/test.sh build WORK, bash tests/run002-stream/check.sh HOST и bash tests/run002-tl18-desktop/check-direct.sh HOST RENKU. KIT, WORK и пути к входам см. в передаче NEXT.

[№126, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477989931) на 6c55b5bd завершена с ошибкой cstdlib:79, libdrm 2.4.134 найдена, Live пропущен. [Окна №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477990037) PASS на хосте. RC2, поворот и физический BCS0 №115 сохранены. Аппаратные рабочий стол, OpenGL и видео остаются открыты.

## 2026-12-29 · RUN002 / CP37-D · Передача в «ХАЙКУ КОД 10»

После 6c55b5bd автоматически запущены два workflow. На момент передачи №14 SUCCESS, №126 IN_PROGRESS, job 162345325179. Маркер [components only] исключает Live. В Linux локально прошли подготовка Mesa и EGL, проверка Haiku libdrm + i915_drm.h, host-сценарии check-direct.sh, check-video.sh, сверка исходного AVFormatReader и четырёх тестовых роликов, коды возврата 0. Применённые исходники и тесты указаны в задании.

[Задание](experiments/run002/evidence/TL18-NEXT/01-AGENT-RU.md) · [изменения 6c55b5bd](https://github.com/Cadiocto/Haiku-GPU/commit/6c55b5bd5d83a7940a500e9a95fc29d18d062e6a) · [компоненты №126](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477989931) · [окна №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477990037). Уточни текущий результат на GitHub.

## 2026-12-29 · RUN002 / CP37-D · TL18-NEXT · Передача после «ХАЙКУ КОД 9»

№125 от 9e6e5df4, job 161969227687, artifact 18085841276. Оба .pc установлены под develop/lib/pkgconfig, поиск шёл по lib/pkgconfig. Прежняя проверка и неполное исправление rc=1. После согласования ci-iris-cross.sh и build-iris-native.sh локальная проверка Meson 1.8.4 rc=0. Повторены на Linux tests/run002-iris/check-file.sh, tests/run002-vcs-owner/check.sh, tests/run002-tl18-desktop/check.sh и check-run.sh с os-parts, tests/run002-tl18/check.sh с N150_TEST_ENGINES=1 и N150_TEST_IRIS=1, CROSS trace/replay.py и media/ipc.sh. Все rc=0. Принятие недействительного ID в контрольном запуске ещё требует правки клиента. Следом проверить нативную сборку.

[Передача и регрессия](experiments/run002/evidence/TL18-NEXT/README-RU.md). База [128aaaf3](https://github.com/Cadiocto/Haiku-GPU/commit/128aaaf342ea85bb50a0f73501ff38ac3c353619), дерево ff1e202b143235edbb22fbb25ac236aeeebf4486.

## 2026-12-29 · RUN002 / CP37-D · TL18-CROSS · Независимая сверка Iris, кадров и видео

Сравнение с OI b546bb994c39276db988e9163d0fc8d7eb45a932 → bee48f32d8a4456468d56e40fdc32720b8f3cc5e → 23496f665f88cc4532a569b520abb2e005ac488b. Renku 0012e2aaf40d4af4bd47e3891dbec2e4839c3d51 → c4d72e5cb3b573d1bd9ff349ee90a5c44dff737e → 093c0bc0a92c18066b8c147c213abdbc84b9705a → 87e75b0da39ac0fc98d1610bb8b3b2c9f26b1fa0. Повтор N150 на исходной паре совпал с results.txt. Сняты собственные две трассы Linux Mesa 25.0.7 с заглушкой устройств, проверена логика файла и VM TL18-AE. Проверены OI Iris #4–6 и native #12, Renku #125 отслеживается отдельно. Диагностический AVC High IDR не доказывает непрерывное декодирование. Изменения тимлида ограничены документацией и экспериментами.

[Материалы и регрессии](experiments/run002/evidence/TL18-CROSS/README-RU.md). Основное задание TL18 продолжается.

## 2026-12-29 · RUN002 / CP37-D · TL18-AG · Проверяемая сцена через GEM

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh с проверенными заголовками libdrm и bash tests/run002-rcs-owner/check.sh прошли, rc=0. Логи iris-n-client-final и iris-n-owner в evidence/TL18-PEERS. В №125 получены исходники, началась изолированная сборка компонентов.

База [f2a22c04](https://github.com/Cadiocto/Haiku-GPU/commit/f2a22c041f37a73f66aa5988418a34ab1f380f6e), дерево `53a4a34944796364f75c8ccae1e210485e46f67c`. Физический запуск не проводился.

## 2026-12-29 · RUN002 / CP37-D · TL18-AF · Совместный план памяти BCS, RCS, Iris и VCS

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined N150_TEST_ENGINES=1 N150_TEST_IRIS=1 N150_OS_PARTS=$H/os-parts bash tests/run002-tl18/check.sh, rc=0, лог joint-iris.log. Подготовка двух вариантов через N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py также rc=0. Повтор Y после исправления списка модулей дошёл до git archive 43a09ab4, где экспорт не содержал историю. Для нового прогона дерева 93a2409b добавлен проверенный локальный объект через info/alternates. CI №125 остаётся на шаге получения RenkuOS.

База [87e75b0d](https://github.com/Cadiocto/Haiku-GPU/commit/87e75b0da39ac0fc98d1610bb8b3b2c9f26b1fa0), дерево `93a2409b6e03ea2fe6d9d28fec807534ec42b0b7`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AE · Изолированные страницы для объектов Iris

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh с проверенными заголовками libdrm 9f0c5d5f и i915_drm.h вернул 0. Сводка в evidence/TL18-PEERS/iris-backing.log. Сборка №125 ждёт исходники, новые исходники в неё не входят.

База [46572cbc](https://github.com/Cadiocto/Haiku-GPU/commit/46572cbccf3b716751bbf52888474c1c1d91db9d), дерево `b012320817a9a2829e74be0652702bd6c83b1c36`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AD · Ручной клиент в Live и сопоставление результатов трёх очередей

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-tl18-desktop/check-run.sh "$H/os-parts", python3 -B tests/run002-vcs-owner/receipt.py, N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py "$H/os-parts" "$H/renku-media" и проверка Bash-блоков YAML прошли, rc=0. Логи id-desktop2, id-rcsvcs и stageAD в evidence/TL18-PEERS. Устранено ошибочное отклонение импорта __ioctl. №125 остаётся на шаге получения RenkuOS.

База [b761e639](https://github.com/Cadiocto/Haiku-GPU/commit/b761e639b9e6693fd60be40f4e73e346f6504fee), дерево `6a411cc207e7472fe2d8b3bb75cec2a47284b1cf`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AC · Сверка полноразмерного кадра за один проход

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined N150_OS_PARTS=$H/os-parts N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh и N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh --long вернули 0. Повтор python3 -B tests/run002_platform_provider_v4.py вернул 0. Следующий шаг — сверить полные регрессии и связать две квитанции с тем же кадром клиента.

База [093c0bc0](https://github.com/Cadiocto/Haiku-GPU/commit/093c0bc0a92c18066b8c147c213abdbc84b9705a), дерево `69a0d48626ae71eede10d57931c2e20051cc54fc`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AB · Таблицы адресов заданий Iris

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh $I/libdrm/include/drm $T/iris-ref rc=0. 32 последовательных обработки снимков, проверки PTE, поколения, адресных диапазонов и билета выполнения. Нативное задание №125 52365861034 задержано на получении RenkuOS.

База [b39f54d0](https://github.com/Cadiocto/Haiku-GPU/commit/b39f54d07bc37d26510899c0aa24b12b31b3c206), дерево `901f9d579537f28f1c56b36fd53abd1c15f0370b`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AA · Сверка IDR и исправление старой поставки

До исправления ошибка NativeRenderDriver.cpp:12 RenderMediaSession.h missing. После исправления ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-vcs-owner/check.sh, подготовка Live и host VLD rc=0. Команды для проверки пары syslog и ответа утилиты в media/libva/RENKU-VLD.md. №125 по-прежнему на этапе checkout.

База [2b6cfe46](https://github.com/Cadiocto/Haiku-GPU/commit/2b6cfe46cc6906030847eb8b4649b6af16c59af9), дерево `6aeca5b667062f223160da37e3c28be63ba9a09f`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-Z · Переход Iris на следующий буфер

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh $I/libdrm/include/drm $T/iris-ref rc=0. Добавлен немедленный второй EXECBUFFER2. Чистое дерево 0d1c15e1 передано в длительный повтор квалификации. №125 52365861034 пока остаётся на Checkout pinned reference system.

База [0d1c15e1](https://github.com/Cadiocto/Haiku-GPU/commit/0d1c15e15a03eb571e780e251d634286a36e9740), дерево `b12b50fd14c077c595044c76fe5f06d6848f051c`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-Y · Однократная сцена RCS0 через активный дисплей

Вложенная операция unbound ранее переключала Work в Restore и прерывала собственную проверку. Сохраняем Work на весь интервал. ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-rcs-owner/check.sh и с N150_TEST_ENGINES=1 N150_OS_PARTS=$H/os-parts bash tests/run002-tl18/check.sh rc=0. N150_CHECK_DESKTOP=1 live-inputs.py, Bash и YAML rc=0. Добавлены цели только desktop, проверки ELF и dry-run. №125 52365861034 ещё на checkout, состав 9e6e5df4.

База [c4d72e5c](https://github.com/Cadiocto/Haiku-GPU/commit/c4d72e5cb3b573d1bd9ff349ee90a5c44dff737e), дерево `a86dc4db1a2a79157005ddb7a4514f1fce41ea21`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-X · BView и измеритель app_server

bash tests/run002-tl18-desktop/check.sh $H/os-parts, N150_OS_PARTS=$H/os-parts N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh, ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-tl18-desktop/check-run.sh $H/os-parts rc=0. Ветвь без явного цвета раньше пропускала BCS. Оба поворота, 4 сеанса по 16 кадров. Сборка №125 без этих изменений.

База [711ca6fc](https://github.com/Cadiocto/Haiku-GPU/commit/711ca6fc3c4b466afd494b34f954997d31e18cc3), дерево `9e6f6d7581f6b1261c23ebbae0b03a539663d82e`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-W · Фиксированный H.264 High IDR из сессии рабочего стола

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-vcs-owner/check.sh rc=0, 15 сценариев картинки. Ранний старт теста во время изменения скрипта rc=127, повтор на финальном тексте успешен. Сервис сначала зависел от fd и B_FILE_ERROR, интерфейс VideoEngine выделен отдельно. N150_CHECK_DESKTOP=1 live-inputs.py rc=0, N150_TEST_ENGINES=1 N150_OS_PARTS=$H/os-parts ASan+UBSan tests/run002-tl18/check.sh rc=0. В CI №125 этих изменений нет.

База [21daa5dc](https://github.com/Cadiocto/Haiku-GPU/commit/21daa5dcaa8a1d99c0940676be8b3dca68351758), дерево `2a6094c5bde38c369bf087e8acd5e59b0e75ed7b`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-V · Синхронизация и срок жизни GEM

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh $I/libdrm/include/drm $T/iris-ref и bash tests/run002-rcs-owner/check.sh rc=0. Устранено преждевременное освобождение при GEM_CLOSE и SYNCOBJ_DESTROY. Сборка №125 запущена на 9e6e5df4, остаётся в работе.

База [06311c25](https://github.com/Cadiocto/Haiku-GPU/commit/06311c25660e1fa6a5c93c7d2382f3fb7dcd67cd), дерево `d825b89b90c929395e6d0a88737d011c9d3b7450`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-U · Проверка дескрипторов EGL и Iris

KHRONOS_HEADERS=$H/khronos bash tests/run002-iris/check.sh $I/libdrm/include/drm $T/iris-ref/mesa rc=0, полный комплект из четырёх исходников по mesa.git. Отдельно KIT_EGL_ONLY=1 с исходной сокращённой копией, rc=0. ASan+UBSan check-file.sh и N150_NATIVE_MESA=1 test_private_mesa.py rc=0.

База [7468ee2a](https://github.com/Cadiocto/Haiku-GPU/commit/7468ee2a657a7d1b1d8e4df3cd9ba4e4b24cf190), дерево `3d6aba2139b9fd26ccb0481e819abcb5efcdbe4b`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-T · Завершение VCS0 и возврат шести страниц

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-vcs-owner/check.sh rc=0. В evidence/TL18-PEERS/vcs-stop-asan.log сохранены 79 сценариев VD0, 8 закрытия, 23 очереди, 50 памяти, 512 искажений выдачи. Пустая картинка отклонена по 6912 Y и 3456 UV. CI №125 (52365861034) не включает этот блок.

База [265aa48b](https://github.com/Cadiocto/Haiku-GPU/commit/265aa48b48dc208f880e744b1238e3854e1b2970), дерево `27ec50dac18145de80996687ba4ac9acec6bfd5f`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-S · Передача управления после BCS

Чистое 60c968ef, run-bcs0-host-tests.sh, run-host-tests.sh и live-inputs.py rc=0. Сжатые журналы и SHA-256 в evidence/TL18-PEERS. Первая новая проверка rc=134 ошибочно запрещала маску HWSTAM 0xffffffff, затем модель принимала промежуточный STOP за окончательный. Сверяем маску с состоянием проверенной очереди. ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh rc=0 после исправлений.

База [0012e2aa](https://github.com/Cadiocto/Haiku-GPU/commit/0012e2aaf40d4af4bd47e3891dbec2e4839c3d51), дерево `d2f01e97aee624c7a1547d1b03e9f1c58f1407f6`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-R · Пространство адресов Iris на открытом дескрипторе

В iris_bufmgr.c запрашивается VM context 0, прежний GetParam отклонял ключ 9. Покрыты legacy и extension, запрет VM_DESTROY(1), граница softpin, точная ABI. ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-iris/check-file.sh "$I/libdrm/include/drm" "$T/iris-ref" и git diff --check rc=0.

База [1a8fe7a0](https://github.com/Cadiocto/Haiku-GPU/commit/1a8fe7a00ff13836783a260c080aa5695f52ddcd), дерево `94c942bae14c62f415041680a9082592c3383bbf`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-Q · нативные цели и совместимость Mesa и FFmpeg

Проверка 3 + 14 + 24 опций по pinned Meson, bash -n, сравнение знаков EIO и ENOMEM по Errors.h, test_private_mesa.py с N150_NATIVE_MESA=1, check-direct-native.sh с дополнительными pinned sources, run002-stream/check.sh $H --headers-ffmpeg6 $FF6 rc=0. 33 заголовка сверены с a44ab442. См. evidence/TL18-PROFILE. №125 52365861034 пока in_progress, оконный стенд №13 52365860927 SUCCESS.

База [60c968ef](https://github.com/Cadiocto/Haiku-GPU/commit/60c968ef899aad62dc3be98414242822eb728d7b), дерево `e910b7384c614f1beb254f28e1024ad89eeff07e`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-P · повторное использование теневых буферов

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined N150_OS_PARTS=$H/os-parts N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh rc=0, 64 штатных операции и 24 частичных копии. N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh --long rc=0, 2049 заданий. См. evidence/TL18-PROFILE/reuse-*.log. Сборка №125 ещё не завершена.

База [14db87ce](https://github.com/Cadiocto/Haiku-GPU/commit/14db87ce9d6b3adb020a99a7d347e0d4b9f764dd), дерево `5b144aef8582a9ee75f961605417f10d7e15f501`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-O · раздельная выдача мест для VCS0, RCS0 и BCS0

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-vcs-owner/check.sh rc=0. 512 искажений GGTT, 23 случая очереди, 50 случаев памяти. tests/run002-vcs-owner/stage.py $I/renku и tests/run002-tl18/grants.py rc=0. Контроль ELF v3 и v4 проверяет оба загрузочных элемента внутри сегмента PT_LOAD. №125 52365861034 in_progress, шаг получения RenkuOS. См. evidence/TL18-VCS/platform.log и vcs-grant.log.

База [e2aa0b8a](https://github.com/Cadiocto/Haiku-GPU/commit/e2aa0b8a0e614a526c2683ff5ac3b5a01fcc0e28), дерево `89d30f61808fd95faea02f913f25aac5bd422fc9`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-N · прямая передача между MediaPlayer и декодером

ASAN_OPTIONS=detect_leaks=0 N150_GL_ASAN=1 bash tests/run002-tl18-desktop/check-direct.sh $H $S rc=0 на закреплённых исходниках. Устранены пропуск цветовых параметров VP9 и сброс промежуточного кадра после перемотки. 7 вариантов, 308 кадров, 35 отмен, 709632000 проверенных пикселей. Регрессия v1 прошла 16 кадров. evidence/TL18-VCS/direct-player.log. Полные локальные bcs0, full и CP35 завершены rc=0. №125 52365861034 пока не завершён.

База [8627b99f](https://github.com/Cadiocto/Haiku-GPU/commit/8627b99fe286a8e220e9393dbaea8c55c5574f47), дерево `3f3f86561f4233f5d80d98d0f74faab4307b77d1`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-M · единый домен кадров, RCS и VCS

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined N150_OS_PARTS=$H/os-parts N150_TEST_ENGINES=1 bash tests/run002-tl18/check.sh rc=0. Повтор N150_CHECK_DESKTOP=1 live-inputs.py rc=0 после добавления деклараций ядра в стенд. Обе ветки профиля и run002_bcs0_contract.py PASS, bash -n всех шагов PASS. Подтверждена ABI со сверкой настоящих заголовков libdrm. evidence/TL18-PROFILE/joint-asan.log и TL18-IRIS/file-hw-asan.log. №125 52365861034 продолжает сборку более раннего 9e6e5df4.

База [1b7d73e0](https://github.com/Cadiocto/Haiku-GPU/commit/1b7d73e0d4a667c8c920d2da1d46420fd1e17ec6), дерево `2ae03ca149b9fad959094d328857ca72e6b80e22`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-L · очередь VCS0 и привязка RCS0

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-vcs-owner/check.sh и tests/run002-rcs-owner/check.sh rc=0. VCS 50 проверок памяти, 21 проверка очереди. Неверный IDR отклонён, ошибки Y 6912, UV 3456. RCS 15 отказов, 3 возврата, 9 прерванных записей, 6 потерь охраны. Логи в TL18-VCS и TL18-IRIS. №125 52365861034 продолжается.

База [6ad5fe9c](https://github.com/Cadiocto/Haiku-GPU/commit/6ad5fe9cd93f66f1be2d55831daa1079b5a7990d), дерево `9c26efcb2a72d1dc330d298143ece7b10d216237`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-K · владение RCS и файловый интерфейс

ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-rcs-owner/check.sh, tests/run002-iris/check-file.sh $I/libdrm/include/drm $REF, tests/run002-rcs-window/check.sh, check-rcs-stage.py . $I/renku rc=0. 4096 повторных выдач, 22 испорченных билета, 32 + 95 проверок, 32 модели подтверждения. См. evidence/TL18-IRIS. №125 52365861034 в работе.

База [ed2bc352](https://github.com/Cadiocto/Haiku-GPU/commit/ed2bc352162e6c318d6e79a618753f84d5390324), дерево `3a2c1632cf503be7f8729fd2895f32679e1e6ac7`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-J · отдельный профиль рабочего стола

N150_CHECK_DESKTOP=1 python3 -B tests/run002-tl17/live-inputs.py $H/os-parts $H/renku-media rc=0. CPP mock строит оба варианта, отказывает при четырёх видах дрейфа. 16 тестов run002_native_stack_test.py, run002_bcs0_contract.py и bash -n всех шагов offline-bcs0 rc=0. Исправлен устаревший поиск литерала v3, проверены обе константы и точки чтения/записи. Полный набор run-host-tests.sh и replay-cp35.sh rc=0, повтор run-bcs0-host-tests.sh в работе. См. evidence/TL18-PROFILE.

База [9e6e5df4](https://github.com/Cadiocto/Haiku-GPU/commit/9e6e5df4f66f866303acfa7dc5d66834d05ca209), дерево `a4129ba78421e466ab60fe5729a04275e353e11d`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-I · повторное использование SDK после сбоя №124

См. evidence/TL18-IRIS/actions-124.log, f650f7cc. Сохраняем develop из того же контейнера, в котором клиент успешно слинкован. Никаких изменений HPKG или установленных библиотек. bash -n rcs/build-iris-client.sh и ci-iris-cross.sh rc=0, проверка SHA-256 приняла исходник и отклонила изменённый start_dyn.o.

База [31c48594](https://github.com/Cadiocto/Haiku-GPU/commit/31c48594eaaf6ecf7afbb28d126494430938ee0e), дерево `3bf4f79e3a0d78da25668e26e5e6f56f70afa8a1`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-H · отдельный комплект native-mesa для Live

N150_NATIVE_MESA=1 python3 -B experiments/run002/boot/media/test_private_mesa.py, test_guest_probes.py и KHRONOS_HEADERS=$H/khronos bash tests/run002-iris/check.sh $I/libdrm/include/drm $I/mesa rc=0. Логи в evidence/TL18-IRIS. №124 на f650f7cc проверяет предыдущую ревизию, клиент --verify-loader и упаковка требуют новой нативной сборки.

База [12430a3c](https://github.com/Cadiocto/Haiku-GPU/commit/12430a3c5fa80f5db57fa4f8f133df497b566609), дерево `2d7aa9164e3be22532b78e3624c81f15590337f1`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-G · импорт текстур и EGLImage

ASAN_OPTIONS=detect_leaks=0 N150_GL_ASAN=1 bash tests/run002-tl18-desktop/check-video.sh "$H" rc=0, повтор UBSan rc=0. См. evidence/TL18-VCS/composition.log. В обеих сериях по 7 профилей × 16 кадров. Сборка 52362122439 продолжается. Контракт BCS обнаружил старую проверку literal v3, исправление следующим блоком.

База [7076c016](https://github.com/Cadiocto/Haiku-GPU/commit/7076c016f30192e42e061597ade721e4ad66643d), дерево `ab167b4df2dd542e0ff1cd855cc1893a136cd03e`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-F · провайдер VCS IDR и композиция

Linux x86_64. Устранены ложный успех аварийного AV1, потеря дочернего процесса при 200 EINTR и несоответствие POC. С ASAN_OPTIONS=detect_leaks=0 тесты N150_STREAM_ASAN=1 bash tests/run002-stream/check.sh $H, N150_GL_ASAN=1 bash tests/run002-tl18-desktop/check-video.sh $H и SANITIZE=address,undefined bash tests/run002-vcs-owner/check.sh вернули 0. Промежуточный изменяемый стенд texture вернул 134 из-за числа аргументов, заново проверена точная копия публикуемого индекса. bash experiments/run002/media/test-avc-idr.sh $H/libva --host-ffmpeg7 $H/ff-sdk завершён с кодом 0. 42 сценария провайдера по 6 входам, 48 проверок памяти, неверный пустой кадр отвергнут.

База [2c4635a7](https://github.com/Cadiocto/Haiku-GPU/commit/2c4635a7114e6606d5c6dd971c28f15fa8a75b80), дерево `ee9adf0589688c396f02f019f27252c56ae47da7`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-E · DrawingEngine и полноразмерный BCS

N150_OS_PARTS=$H/os-parts bash tests/run002-tl18/check.sh и bash tests/run002-tl18/check.sh --long завершились с кодом 0. Первые попытки выявили двойное определение system_time и ошибку ожидания в длинном тесте (код 134): нетронутый нулевой пиксель сохраняет номер кадра. После исправления проверены обе ориентации, 16 отказов на сеанс, 2049 EXEC одного клиента, восстановление VT-d и GGTT. В тесте вызовы ОС перенаправлены в hooks->control, команды исполнены интерпретатором через реальные таблицы. CP35 replay вернул 0 на историческом наборе. Нативный №124 на f650f7cc в работе.

База [d534d129](https://github.com/Cadiocto/Haiku-GPU/commit/d534d129ae0d1ee2e68741ea5bc19fd2025632fc), дерево `fa2880888efa17e35ab16e697cad9070d495821d`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-D · единый домен кадров

Linux x86_64. Устранена недостающая NativeFrameArena::extend. Единственное выделение малой области, отложенная активация в seal и освобождение через drop. Первый прогон упёрся в старую модель выделения памяти (код 134). Разделены память экрана и DMA. bash tests/run002-tl18/check.sh вернул 0 на 4 сессиях. ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-frame-native/check.sh вернул 0 на 30 сценариях. LeakSanitizer в этой среде недоступен. Контроль №122, probe122.py, вернул 0 с 12 отклонёнными вызовами. CI 52362122439, окно 52362122604.

База [f650f7cc](https://github.com/Cadiocto/Haiku-GPU/commit/f650f7cc4dd1c38edaed92674e6ca3682cb5d789), дерево `a93687bccc871e58ef9186a55d2eb84f5b692aaa`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-C · повтор нативной сборки Iris

Linux x86_64. bash tools/verify.sh и bash tools/start.sh вернули 0 (2444 файла, 2261 путь в снимке, восстановлены 27/27). tests/run002-tl18/check.sh на чистой базе 0, probe-frame-control.py 0 при 4 отказах ACQUIRE. Черновик до и после link-only дал 1, остался NativeFrameArena::extend. Проверка bash -n ci-iris-cross.sh и tests/run002-iris/check.sh вернула 0, отсутствие IrisReceipts.h отклонено с кодом 1. Исправлено сохранение журналов Meson и проверка зависимостей Haiku. Для пяти последних SHA проверены push-запуски. Последний №123 (52353550986) завершился ошибкой на 3fca18f4. Следом проверить новый job и его sysroot.

База [9a41e76e](https://github.com/Cadiocto/Haiku-GPU/commit/9a41e76e7dbd6624c640e09e53be95d06d7b042a), дерево `88b8541f9c8b2d6e8ee9117f9849a053fbd82e36`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18 RESUME · передача новому исполнителю

TL сверил историю 6f8274c2 → cc770a0bb2d9780a59a5709b2c605f938c22e3bf, 4 коммита, 60 путей, дерево 6552e90e25e55470c2c1bdbdbd1fab9ec09ac316. Восстановлены 27 путей, проверено повторное применение. Linux x86_64, tests/run002-tl18/check.sh на опубликованной базе 0, на черновике 1, после добавления двух файлов к компоновке 1 из-за extend. Контроль полноразмерного ioctl 0 при 4 отказах. На повреждённом AV1 исходный тест вернул 0 при двух авариях. Эксперимент с проверкой завершения дочернего процесса дал 0 на 7 профилях, контроль аварии 134. №123, job 161927083685, упал из-за отсутствовавшего IrisReceipts.h на 3fca18f4. В 4c157540 заголовок уже добавлен. Проверил копирование локально. Новую нативную сборку и физический запуск в ходе передачи не выполнял.

[Восстановление и проверки](experiments/run002/evidence/TL18-RESUME/README-RU.md) · [16 разделов задания](experiments/run002/evidence/TL18-RESUME/01-AGENT-RU.md) · [Результаты](experiments/run002/evidence/TL18-RESUME/tests/results.tsv)

## 2026-12-28 · RUN002 / CP37-D · TL18-VIDEO · Рабочий процесс VA для Media Kit

Linux x86_64 FFmpeg 7.1.6, ASan/UBSan, tests/run002-stream/check.sh и live-inputs.py дали код 0. В 7 профилях проверены два прохода по 16 кадров с тестовым устройством, перемотка и отказы.

[Материалы](experiments/run002/evidence/TL18-VIDEO/) · [Родитель 4c157540](https://github.com/Cadiocto/Haiku-GPU/commit/4c15754061b159b234b4b9c7a7409a3f9cb963fe)

## 2026-12-28 · RUN002 / CP37-D · TL18-IRIS · Проверка происхождения кадров EGL

На Linux x86_64 с UBSan повторены tests/run002-iris/check.sh с исходными заголовками, boot/media/test_guest_probes.py. Код 0. Программный рендерер получил отказ в режиме --require-iris.

[Материалы](experiments/run002/evidence/TL18-IRIS/) · [Родитель 5e12aaf4](https://github.com/Cadiocto/Haiku-GPU/commit/5e12aaf42a9ead2b4a04e7cb4e67a8e56b29cd7c)

## 2026-12-28 · RUN002 / CP37-D · TL18-B · Отдельная сессия владельца рабочего стола

Linux x86_64 GCC/UBSan, tests/run002-tl18/check.sh, tests/run002-panel/run.sh, probe122.py дали код 0. На четырёх моделях после клонирования прошли 12 внешних команд. До клонирования отказ, в старом режиме отказ 12/12.

[Материалы](experiments/run002/evidence/TL18-B/) · [Родитель 3fca18f4](https://github.com/Cadiocto/Haiku-GPU/commit/3fca18f4de6bea806373979363118707c1864586)

## 2026-12-28 · RUN002 / CP37-D · TL18-A · Проверка №122 и сборка полного EGL

Linux x86_64, verify.sh, probe122.py, test-media-query.sh, bash -n и разбор YAML дали код 0. Прежняя модель отклоняет 12 из 12 команд. Добавлена отдельная кросс-сборка libdrm и Mesa Iris в Actions.

[Материалы](experiments/run002/evidence/TL18-A/) · [Родитель 6f8274c2](https://github.com/Cadiocto/Haiku-GPU/commit/6f8274c215c520de75c53580149a4b7f78fba631)

## 2026-12-28 · RUN002 / CP37-D · TL18 · независимая приёмка №122

TL проверил на Linux x86_64 выдачу REVIEW-RU (74/74), ISO 90b73189fc389b894d0386d9aafc2c665c5316e5d57a14434b637864342273c7 и четыре артефакта Actions. Проверены BUILD 20f01948e5866078277713607356630b4857850d и дерево HEAD 14ef3a79dd6e85372479096b8ebbdb10b5b0a3db. В REVIEW-RU выполнено `python3 -B tools/verify.py "$ISO"`. В дереве проекта выполнены `bash tests/run002-m2-live/check.sh --joined`, `bash experiments/run002/media/test-media-query.sh`, из нового комплекта probe122.py и audit122.py. Все коды 0. Новый контроль воспроизвёл 12/12 отказов на границе службы в модели. Архивные QEMU-протоколы перепроверены без повторной загрузки. Устройство не запускалось. Решение — продолжить интеграцию до работы приложений.

[Решение и проверки](experiments/run002/evidence/TL18-122/README-RU.md) · [Продолжение интеграции](experiments/run002/evidence/TL18-122/NEXT-RU.md)

## 2026-12-28 · RUN002 / CP37-D · TL17-122 · Live №122 · две загрузки QEMU, передача на приёмку

Сборка [52339150084](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52339150084), attempt 1, BUILD 20f01948e5866078277713607356630b4857850d, дерево fbd3a8c3de0a72a99a5512e5e60ea70c6abbf9a4. Артефакты компонентов 18070850016, диагностики 18072151929, Live 18072211810 и Xvfb 18068037700 скачаны и перепроверены. После ошибок №119–121 прошли BCS0 Host, Full Host, CP35, Jam, RC2 2/2, 52 HPKG, ESP и два QEMU без проброса. Linux x86_64, python3 -B tools/verify.py ../RenkuOS-N150-BCS0-Live-122.iso из распакованного REVIEW-RU.zip, rc=0. Восстановленный ZIP совпал с GitHub, проверены 142 позиции, 478 пользовательских и 177 ядерных ELF. Во втором QEMU rc 0/0/0/77 у поверхностей CPU, обмена NV12/P010, загрузки VA и ожидаемого отказа Iris. Точные команды и хеши в build.json и VERIFY-RU.md.

[Материалы](experiments/run002/evidence/TL17-122/) · [Родитель 7a987ad6](https://github.com/Cadiocto/Haiku-GPU/commit/7a987ad6485a62bb34d0f0f8308a0a3ba12ee0bb)

## 2026-12-28 · RUN002 / CP37-D · TL17-LONG · Длительная проверка 1080p на CPU

bash experiments/run002/evidence/TL17-LONG/long-hd.sh с исходниками 20f01948, renku-media и ff-sdk из комплекта, rc=0. Проверены 37 170 кадров, семь повреждений и 21 проход. Повторный разбор сжатого протокола long-stats.py совпал по байтам.

[Материалы](experiments/run002/evidence/TL17-LONG/) · [Родитель 20f01948](https://github.com/Cadiocto/Haiku-GPU/commit/20f01948e5866078277713607356630b4857850d)

## 2026-12-28 · RUN002 / CP37-D · TL17-QCHECK · Второй сеанс QEMU для нативных проверок

python3 -B experiments/run002/boot/media/test_guest_probes.py дал rc=0 на Linux. Проверены сценарий запуска, таймаут, 74 порчи, ограничения записи BFS и чтение старого образа. bash -n эксперимента и tests/run002_bcs0_contract.py прошли. Реальный bfs_shell и выполнение программ требуют CI.

[Материалы](experiments/run002/evidence/TL17-QCHECK/) · [Родитель 7711558f](https://github.com/Cadiocto/Haiku-GPU/commit/7711558ff293fdf84b2cc722cd64e026e3a0a447)

## 2026-12-28 · RUN002 / CP37-D · TL17-DOPT · Поворот прокрутки без лишней копии выровненных строк

Проверка 1919×1199 на Linux EPYC, DOPT_FIRST=1 bash tests/run002-m2-desktop/compare-scroll.sh OLD_APP, rc=0. В 182/192 парах время сократилось. При 90° в одной серии p95 вырос с 4,161 до 6,885 мс. bash tests/run002-tiled/check.sh прошёл 3840 комбинаций 90° и 270° с одним барьером, rc=0.

[Материалы](experiments/run002/evidence/TL17-DOPT/) · [Родитель 314aea39](https://github.com/Cadiocto/Haiku-GPU/commit/314aea39231e1c430dbb0bfb5957dde9a4a615da)

## 2026-12-28 · RUN002 / CP37-D · TL17-BH · Программы проверки поверхностей, IPC и выбора Iris

В архиве №18 проверены три ELF. test_probes.py дал rc=0, 10 подмен отклонены. integration/check-host.sh с UBSan подтвердил ноль запросов из проверки поверхностей в двух режимах. 19 проверок VA и оба режима заголовков прошли, подробные команды в материалах.

[Материалы](experiments/run002/evidence/TL17-BH/) · [Родитель 17df0a4a](https://github.com/Cadiocto/Haiku-GPU/commit/17df0a4abd3c574df81cad7046cf0e6b5d6dac2f)

## 2026-12-28 · RUN002 / CP37-D · TL17-BG · Live №121 и контроль защиты стека

GitHub 52333700363 остановлен в joined-objects. Повтор CXX с защитой стека в tests/run002-tl17/live-inputs.py дал rc=1 до исправления и rc=0 после. python3 -B tests/run002_native_stack_test.py прошёл 15/15, включая отказы подменённого вызова и неверного перехода.

[Материалы](experiments/run002/evidence/TL17-BG/) · [Родитель 15b3c6cb](https://github.com/Cadiocto/Haiku-GPU/commit/15b3c6cb5675e1cbfb16283b308b95409be93101)

## 2026-12-28 · RUN002 / CP37-D · TL17-BF · Сверка компонентов №18 и запрос семи профилей VA

Запуск 52333700327, попытка 1, архив 18064999812, 4942647 байт, SHA-256 e12398ba6fa284eddeaa05189c06d7feb0a53d81623b10d72b60836dc6999b0e. Сборка a983ff879a1ba32b473c983e5f48787da7524d53, дерево 4d92d6b1ebe035f5e6ec76d5259072f1880671f3. Повтор review-components.py, проверка 18 экспортов query_elf.py и ASAN_OPTIONS=detect_leaks=0 N150_QUERY_ASAN=1 bash tests/run002-va-query/check.sh "$SDK" "$VA", rc 0. При отсутствии возможностей не вызываются VLD и рабочий процесс.

[Материалы](experiments/run002/evidence/TL17-BF/) · [Родитель 4d12edb1](https://github.com/Cadiocto/Haiku-GPU/commit/4d12edb1b19567348ed09be0fb860642c45e259b)

## 2026-12-28 · RUN002 / CP37-D · TL17-BD · Повтор прокрутки и сбои на границах повреждений

Linux. ASAN_OPTIONS=detect_leaks=0 BD_SAN=1 bash tests/run002-m2-desktop/compare-scroll.sh "$OLD_APP", rc 0. Повтор с исходниками закреплённого app_server и TL17_DUMP_BATCHES=1, проверка метрик и bash tests/run002-tiled/check.sh прошли. Исправлены сдвиг на ноль, ложное повреждение за границей, недоучёт CPU после потери ответа. Для 1024×2 зарегистрировано 2048, 3 и 0 свежих пикселей. Строгий повтор обеих ориентаций без переотправки.

[Материалы](experiments/run002/evidence/TL17-BD/) · [Родитель 9b791c08](https://github.com/Cadiocto/Haiku-GPU/commit/9b791c083af7a8227a6be0993142261857d57540)

## 2026-12-28 · RUN002 / CP37-D · TL17-BB · Повторная сверка оригинальных архивов Live и Xvfb

Linux x86_64. Оконная проверка №9, run 52333700195, артефакт 18064658893, попытка 1, SHA-256 401db77289e18e9096847dbaaab29795f887cdd93d58dd11a7d841a87f907738. audit-frames.py с --controls, rc 0. На скачанном образе №118 проверен старый и новый разбор, rc 0. test-review.py отклоняет несовпадающий набор целей, BUILD, run, attempt, дерево и дубликаты.

[Материалы](experiments/run002/evidence/TL17-BB/) · [Родитель 5c5d1066](https://github.com/Cadiocto/Haiku-GPU/commit/5c5d1066005e8d869373984337599154fc7a32fa)

## 2026-12-28 · RUN002 / CP37-D · TL17-BA · Приватные библиотеки VA из того же запуска

Linux x86_64. python3 -B experiments/run002/boot/media/test_private_va.py и test_current_run.py на архиве №17 с его оригинальным SHA, версии в README-RU, rc 0. Пройдены 12 отрицательных проверок профиля и 11 отказов загрузки. У частной FFmpeg и системной совпадают SONAME, проверены раздельные маршруты. YAML и bash -n всех шагов rc 0. Предыдущий Full Host завершён за 807 с, rc 0.

[Материалы](experiments/run002/evidence/TL17-BA/) · [Родитель bbb929ed](https://github.com/Cadiocto/Haiku-GPU/commit/bbb929ed4eca084db115d255c12e1f70c65bef96)

## 2026-12-28 · RUN002 / CP37-D · TL17-BE · Сопоставление целей Jam и компонентов

Linux x86_64. ASAN_OPTIONS=detect_leaks=0 N150_IPC_ASAN=1 bash tests/run002-area-ipc/check.sh "$OS" и bash experiments/run002/integration/check-host.sh завершились с rc 0. Подтверждены 17 объектов и обязательные импорты области и порта. 11 пропусков отклонены. Исторический архив №17 прошёл проверку своей версии и отклонён как поставщик нового профиля.

[Материалы](experiments/run002/evidence/TL17-BE/) · [Родитель 327b12ce](https://github.com/Cadiocto/Haiku-GPU/commit/327b12ced6fe939216cd74b34e9493b86e398595)

## 2026-12-28 · RUN002 / CP37-D · TL17-BC · Восстановление после отсутствия поставщика

Linux. bash tests/run002-m2/check.sh --late-profile до исправления rc 134, после rc 0. Два поиска, один допуск, три выполнения, подтверждённый возврат 7 из 7 PTE в модели. Исправлено предупреждение общей фикстуры. bash tests/run002-m2-live/check.sh с --joined и --tl17 дали rc 0. При потере подтверждения повтор запрещён.

[Материалы](experiments/run002/evidence/TL17-BC/) · [Родитель a983ff87](https://github.com/Cadiocto/Haiku-GPU/commit/a983ff879a1ba32b473c983e5f48787da7524d53)

## 2026-12-28 · RUN002 / CP37-D · TL17-AZ · Сборка №120 и объединённый профиль из десяти целей

GitHub Actions 52329209164, attempt 1, e6db546671934ae180305effc87a01b15d74fff9, дерево e5bfa751447c99138baa49ae260a2993414618e7. Нативная сверка RC2 прошла. Обе записи ISC проверены. Отказ Stage 6 на паре Speex. Диагностика 18066111355, 1435491 байт, SHA-256 0ccfeddd1b65e294105538695a9a8ed539df1d723c6b64800ca88694297204ba. python3 -B tests/run002_live_closure.py сначала rc 1, после правки 19 тестов rc 0. Пройдены четыре плоских единицы сборки, стек сервиса и 40 отказов QEMU-фикстур.

[Материалы](experiments/run002/evidence/TL17-AZ/) · [Родитель e5c08e7f](https://github.com/Cadiocto/Haiku-GPU/commit/e5c08e7ff8a35c5d04c92c0ab42c3002b3c46d87)

## 2026-12-28 · RUN002 / CP37-D · TL17-AY · Области Haiku и порты для обмена кадрами

Linux x86_64, заголовки RenkuOS. ASAN_OPTIONS=detect_leaks=0 N150_IPC_ASAN=1 bash tests/run002-area-ipc/check.sh "$OS" "$H/ff-sdk", rc 0. Два процесса, шесть кадров 1920×1088, 25 отказов, 7 потоков и 112 кадров с GL. bash experiments/run002/integration/check-host.sh, rc 0. В нативную сборку добавлена цель n150-area-check с проверкой ELF.

[Материалы](experiments/run002/evidence/TL17-AY/) · [Родитель 478d68e5](https://github.com/Cadiocto/Haiku-GPU/commit/478d68e5461c7374603b5b5e94d6bfd86412816c)

## 2026-12-28 · RUN002 / CP37-D · TL17-AX · Анализ времени показа, задержек и перекрытий

Linux x86_64. TL17_DUMP_BATCHES=1 bash tests/run002-m2-desktop/check.sh "$PINNED_OS" и python3 -B tests/run002-tl17/metrics-test.py --app-log "$LOG", rc 0. Распознаны 240 возвратов, 4410 кадров из сохранённого прогона AN и 4 модельные пары CPU/GPU, 28 противоречий отклонены.

[Материалы](experiments/run002/evidence/TL17-AX/) · [Родитель f6aa315b](https://github.com/Cadiocto/Haiku-GPU/commit/f6aa315bc24fdad4afd9e382afeb1e5df78d58bc)

## 2026-12-28 · RUN002 / CP37-D · TL17-AW · Закрепление двух кадров и исправление сборки BufferLab

Linux x86_64. ASAN_OPTIONS=detect_leaks=0 SANITIZE=address,undefined bash tests/run002-frame-native/check.sh, rc 0. 30 случаев, 4517 страниц и 19 дополнительных, 3 и 4 уровня VT-d, без переключений. bash experiments/run002/integration/check-host.sh проверил 17 объектов, rc 0. Full Host остановился на отсутствии заголовка в BufferLab, rc 1. После исправления bash tests/run002-buffer-lab/check.sh дал rc 0. Повтор полного набора в работе.

[Материалы](experiments/run002/evidence/TL17-AW/) · [Родитель 6b74819b](https://github.com/Cadiocto/Haiku-GPU/commit/6b74819bb8d201cd23582e37355d4d40587114af)

## 2026-12-28 · RUN002 / CP37-D · TL17-AV · Изолированный EGL-клиент для нативной сборки

Linux x86_64. bash tests/run002-iris/check.sh "$LIBDRM_HEADERS" "$MESA", rc 0. Повторно проверены 32 кадра, загрузка функций, отказ неполного EGL и подмены Iris. bash -n experiments/run002/rcs/build-iris-client.sh и YAML проверены. Устранена зависимость от несовместимого диспетчера GL.

[Материалы](experiments/run002/evidence/TL17-AV/) · [Родитель b8ca0d5d](https://github.com/Cadiocto/Haiku-GPU/commit/b8ca0d5d7d82d0a7cd11a81b6ec0d4c0cd6c6543)

## 2026-12-28 · RUN002 / CP37-D · TL17-IPC · Декодирование и композиция в разных процессах

Linux x86_64. CPATH="$H/khronos" ASAN_OPTIONS=detect_leaks=0 N150_IPC_ASAN=1 bash experiments/run002/research/tl17-window/present/ipc/check.sh "$H/ff-sdk", rc 0. Семь потоков, 112 кадров, совпали 258048000 пикселей. Отклонено 139 некорректных сообщений.

[Материалы](experiments/run002/evidence/TL17-IPC/) · [Родитель 6b34c142](https://github.com/Cadiocto/Haiku-GPU/commit/6b34c142b788804dd6337f1f9a68d3f39adecd48)

## 2026-12-28 · RUN002 / CP37-D · TL17-AU · Сверка отчёта, ранней загрузки, маршрута и syslog

Linux x86_64. python3 -B tests/run002-tl17/session-test.py "$tmp/joined.log" "$tmp/bcs0.log", rc 0. Оба профиля прошли по 8 модельных загрузок. Сверх проверки 399 искажений отклонены 68 противоречий и три ошибочных вызова.

[Материалы](experiments/run002/evidence/TL17-AU/) · [Родитель ee1b1577](https://github.com/Cadiocto/Haiku-GPU/commit/ee1b15776ee9e2328f057f64650dd8a6d55deb76)

## 2026-12-28 · RUN002 / CP37-D · TL17-AT · Реальная идентификация экрана EGL и контрольная сцена GL

Linux x86_64. bash tests/run002-iris/check.sh "$LIBDRM_HEADERS" "$MESA" и bash experiments/run002/rcs/test-gl-exchange.sh, rc 0. На llvmpipe 4 контекста и 32 кадра, совпали 32768 пикселей. Строгий запуск с требованием Iris отказал с rc 77. Исправлен недоступный запрос имени драйвера через патч порта Mesa. Сверены входные Git blob.

[Материалы](experiments/run002/evidence/TL17-AT/) · [Родитель 87ff4f8d](https://github.com/Cadiocto/Haiku-GPU/commit/87ff4f8d147fc498c5800f40bac446ccca892a00)

## 2026-12-28 · RUN002 / CP37-D · TL17-AVCROP · Обрезка кадра NV12 и P010

Linux x86_64. bash "$KIT/tools/media.sh" "$PWD", rc 0. Семь потоков, 224 программно собранных кадра, проверка 516096000 пикселей. Учтены знаковый шаг, нечётная фаза цветности и выход за границы. 784 некорректных случая отклонены.

[Материалы](experiments/run002/evidence/TL17-AVCROP/) · [Родитель 50af6348](https://github.com/Cadiocto/Haiku-GPU/commit/50af6348cf99278cccedf423fddf3d83538b3892)

## 2026-12-28 · RUN002 / CP37-D · TL17-AS · Жизненный цикл страницы статуса RCS0

Linux x86_64. bash tests/run002-rcs-window/check.sh и bash tests/run002-rcs-mesa/check.sh "$H/mesa" завершились с rc 0. Проверены привязка HWS и обратное освобождение. Устранено повторное принятие старого тега при смене страницы. Сверены 71 команда и 330 слов.

[Материалы](experiments/run002/evidence/TL17-AS/) · [Родитель 2b093bee](https://github.com/Cadiocto/Haiku-GPU/commit/2b093beee32c651c405577e66eb2e6265502e82d)

## 2026-12-28 · RUN002 / CP37-D · TL17-AR · Диспетчер VLD и проверка MFX AVC

Linux x86_64. Для ошибки put_module воспроизведено повторное освобождение, rc 134. После исправления ASAN_OPTIONS=detect_leaks=0 RUN002_AVC_ASAN=1 bash experiments/run002/media/test-avc-idr.sh "$H/libva" --host-ffmpeg7 "$H/ff-sdk" с N150_INTEL_MFX, rc 0. Все 85 команд, 1005 слов совпали с конструкторами Intel 24.4.4. Исправлен DW14 при POC type 2.

[Материалы](experiments/run002/evidence/TL17-AR/) · [Родитель 082a56b3](https://github.com/Cadiocto/Haiku-GPU/commit/082a56b375daf4ce0cf30270c97f02b9b8ad575b)

## 2026-12-28 · RUN002 / CP37-D · TL17-AQ · Прокрутка app_server и ограничение синхронного пути

На Debian 13 x86_64 выполнены bash tests/run002-m2-desktop/check.sh и bash tests/run002-m2/check.sh --desktop, rc=0. В модели подтверждены 1783/1783 и восстановление 7/7. Прямой вызов BitmapDrawingEngine при большом размере давал 1140 BLT и 10207 ioctl. Исправлен выбор процессорного пути. Включены тесты обеих ориентаций и потери ответа.

[Материалы](experiments/run002/evidence/TL17-AQ/) · [Родитель 8ed6d896](https://github.com/Cadiocto/Haiku-GPU/commit/8ed6d89684a1caed5f6d3dc90c6c503ad2eff168)

## 2026-12-28 · RUN002 / CP37-D · TL17-AP · Общий загрузочный владелец и сокращение проверок дескриптора

Linux x86_64, GCC 14.2. Шаг 2 tests/run002-policy-pair/check.sh выявил регрессию пробной оптимизации, rc=134. Сохранил отдельное закрытие группы. Повтор bash tests/run002-policy-pair/check.sh 8/8 дедлайнов, rc=0. bash tests/run002-m2-live/check.sh --joined прошёл 8 сценариев и 399 отрицательных сверок, rc=0. Воспроизведение и доказательства в AP.

[Материалы](experiments/run002/evidence/TL17-AP/) · [Родитель e6db5466](https://github.com/Cadiocto/Haiku-GPU/commit/e6db546671934ae180305effc87a01b15d74fff9)

## 2026-12-28 · RUN002 / CP37-D · TL17-AO · Сверка двух уведомлений ISC в Live

№119 остановился на втором data/licenses/ISC. На Debian 13 x86_64 до исправления получены четыре ошибки, rc=1. После исправления python3 -B tests/run002_live_closure.py -b прошёл 18/18, rc=0. Повтор live-inputs.py с os-parts и renku-media прошёл, rc=0. Сверяем тип, режим, текст и SHA каждого из двух HPKG. Добавлено извлечение обоих текстов через --notices. Точные команды и журналы в TL17-AO.

[Материалы](experiments/run002/evidence/TL17-AO/) · [Родитель abb2f3c9](https://github.com/Cadiocto/Haiku-GPU/commit/abb2f3c9f962850b7223fbffdf7f85ff12dff4ed)

## 2026-12-28 · RUN002 / CP37-D · TL17 NEXT · Передача исполнителю

Восстановлен срез после [TL17-AN](https://github.com/Cadiocto/Haiku-GPU/commit/2d957aadefbbe428186b747d90102951a28324cc) и сверки Xvfb №8. Технический тимлид проверил совпадение полного дерева из 1941 файла. Debian 13 amd64, GCC 14.2.0. В отдельной копии восстановлены 43a09ab4 для git archive и 6ad37a38 для CP35. Прежний отказ rc=2 при отсутствии .git устранён в автономном стенде без правки исходных тестов. Выполнены `bash experiments/run002/run-bcs0-host-tests.sh›, `bash experiments/run002/run-host-tests.sh› и `CP35_REFERENCE_KIT="$KIT35" bash experiments/run002/review/replay-cp35.sh›. Коды 0/0/0. Прямые проверки прокрутки, RCS DMA, окна GGTT, обмена Mesa и медиапути описаны в протоколе.

Разобраны [Live №119, задание 161793308013](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52314545429/job/161793308013) и [компоненты №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52317349844). Первый отказ №119 — `RUNTIME_CLOSURE=FAIL ambiguous overlay data/licenses/ISC›, rc=2. В отдельной копии воспроизведены 4 отказа, проверены 17/17 тестов с пробным патчем и статический повтор №118. Для №17 повторены verify.py, verify-media.py, check-streams.py и сверка манифестов. Нативных программ на хосте не запускали. Изменены четыре журнала и каталог доказательств TL17-NEXT. Производственный профиль и бинарники RC2 сохранены.

[Протокол и продолжение](experiments/run002/evidence/TL17-NEXT/README-RU.md) · [16 разделов](experiments/run002/evidence/TL17-NEXT/01-AGENT-RU.md) · [Версии](experiments/run002/evidence/TL17-NEXT/02-STATE-RU.md) · База [0b9d4b10](https://github.com/Cadiocto/Haiku-GPU/commit/0b9d4b107419c7660adef28c8452b86b92690216), дерево `99f9bff7984a5f2e9d742aac0011fe2850674c0b›.

## 2026-12-28 · RUN002 CP37-D TL17 · После показа в Xvfb сверены 44 кадра рабочего стола и видео

Код caf00efdbcb72b470fe958119b5106c94dce1bec, дерево 4fec67d8ba585c02560f903adca14570f27e9776. GitHub ubuntu-24.04, запуск 52318908160, попытка 1, архив 18058988095. Проверены контрольная сумма скачанного ZIP и python3 -B experiments/run002/evidence/TL17-DESKVIDEO/verify-window8.py window8.zip на Linux x86-64, rc=0.

[Задание и приёмка](experiments/run002/evidence/TL17-OWNER-GOAL.md) · База 2d957aadefbbe428186b747d90102951a28324cc · дерево 5a1ecd199f5cba54da53877f8762da3f4a2c88e1. [Проверка №8](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52318908160) · llvmpipe на CPU. Результат не меняет статус аппаратных испытаний.

## 2026-12-28 · RUN002 CP37-D TL17-AN · Проверка 4410 кадров и исправления цвета и возврата после повреждения

Устранены неверная матрица при частичных тегах SDR и выдача зависимого кадра после явно повреждённого ключа. Проверен Xvfb №7.

[Протокол](experiments/run002/evidence/TL17-AN/README.md) · База caf00efdbcb72b470fe958119b5106c94dce1bec · дерево 4fec67d8ba585c02560f903adca14570f27e9776. Live №119 (52314545429), компоненты №17 (52317349844) в общей очереди. Нужна проверка архивов после завершения. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Ускорение оболочки, OpenGL и видео на одном N150

Тимлид добавил видимую область декодированной текстуры в DesktopVideo, регрессию 1088 → 1080 и нечётное смещение. Linux x86-64, llvmpipe. Из research/tl17-window/present выполнены bash check.sh и bash check-avframe.sh "$FF7", из корня bash tests/run002-mesa-present/check.sh с --scalar и без него. Все rc=0. Прежняя формула дала ошибку rc=1 на кадре 2. Сравнение на Xvfb проверять по SHA этого коммита.

[Задание и приёмка](experiments/run002/evidence/TL17-OWNER-GOAL.md) · База 8939d2359bf9da8d15274e389a33dda4599c4643 · дерево 66abb4810d24881afd61fc1584af62711bbcd05f. Нативные компоненты №17 и Live №119 отслеживать по исходным SHA. Профиль №119 без службы n150_render. Физических запусков не было.

## 2026-12-28 · RUN002 CP37-D TL17-AM · Передача кадров через EGLImage и EGLSync

Два независимых контекста, три слота, проверка отзыва, обмена с DesktopVideo и частичного чтения в DesktopQueue.

[Протокол](experiments/run002/evidence/TL17-AM/README.md) · База ef1bcca021547a2d05ebedf0f151466ac8c4c112 · дерево 8454e6476d9ec4d08047f97f9333b0d9bad4ee5d. Live №119 (52314545429), компоненты №17 (52317349844) в общей очереди. Нужна проверка архивов после завершения. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AL · Кадры FFmpeg в GL-композиции без промежуточного RGB

Добавлена прямая загрузка плоскостей AVFrame и 3-текстурный шейдер. H.264, HEVC, VP9 и AV1 воспроизведены через FFmpeg на CPU.

[Протокол](experiments/run002/evidence/TL17-AL/README.md) · База ef86779c5d4745d4b69f1915fcad26a8b819fe33 · дерево ea3f4279c53c3ab7b9bf3088f414bf2e41b7a264. Live №119 (52314545429), компоненты №17 (52317349844) в общей очереди. Нужна проверка архивов после завершения. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AK · Нативная проверка четырнадцати объектов и обоих исправлений FFmpeg

Jam и verifier ожидают ещё FrameRing, NativeRcsDma и NativeRcsWindow. Проверка staging пройдена.

[Протокол](experiments/run002/evidence/TL17-AK/README.md) · База 7c88146ce062d8e5e9d4d7e82ad8517b989d6cd2 · дерево 2d208dccc8ae1ec521e7921ea94397961cc74166. Live №119 (52314545429, 89b043b3) выполняется с прежним декодером. Нового физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-AJ · Проверка выделения памяти FFmpeg после ошибки в №16

Отдельная от №15 причина. Воспроизведена ошибка сборки с _FORTIFY_SOURCE=2. Проверен явный отказ выделения и повтор.

[Протокол](experiments/run002/evidence/TL17-AJ/README.md) · База 6752c3e02eec8dfb9403a4ea71bd1c7abaf634df · дерево 01cbc60c72d481db6ea0ec6267539ac79307f197. Live №119 (52314545429, 89b043b3) выполняется с прежним декодером. Нового физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-AI · Зависимые списки полного кадра и сборка кольца BCS0

FrameRing использует BcsLifetime и LargeBlt. Сверены обе ориентации, все длины до 16 BLT и переходы серий.

[Протокол](experiments/run002/evidence/TL17-AI/README.md) · База a16a8c223c8e48673fa2fef5c98f1055bb1d036c · дерево 72dc4ec54b59dcdd7cc72ccb000ff37bf2c7129c. Сохранены параллельные 4cfdbe38 и a16a8c22 с GL. Xvfb №6 (52316006179) проверен, 22 кадра llvmpipe. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Проверка общего окна и видео прошла на программной Mesa

[Результат и следующий шаг](experiments/run002/evidence/TL17-DESKVIDEO/README.md) · [Xvfb №6](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52316006179). Исходный код 4cfdbe38eee1a121780d625567d12f27bdae639b. В каждом из двух режимов сверены 22 кадра, включая четыре H.264 1080p, и 50 688 000 пикселей.

Основание 4cfdbe38eee1a121780d625567d12f27bdae639b, дерево 009f42fc131ebb05704c1a58640dc719306973cf. Linux GCC 14.2, UBSan и отдельно ASan/UBSan. Проверка bash experiments/run002/research/tl17-window/present/check.sh и проверка архива 18059650256 командой python3 -B experiments/run002/evidence/TL17-DESKVIDEO/check-window.py window6.zip дали rc=0. Реальный показ на N150 и VCS остаются открытыми. Физических действий нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Приоритет владельца — вывод рабочего стола и видео через GPU

[Модуль и контракт](experiments/run002/research/tl17-window/present/README-RU.md). Основание 9d8768807bca830a761f5afeb60c87113e9f8fe8, дерево 29621ab7a88de47cde518c317f38a1875258ae8b. В отдельном модуле GL реализованы совместная отрисовка, масштабирование, учёт перекрытий и поворот 90°/270° без промежуточного чтения RGB.

Linux GCC 14.2, UBSan, Mesa llvmpipe. Из корня bash experiments/run002/research/tl17-window/present/check.sh, rc=0. Совпали 50 688 000 пикселей в 22 кадрах, включая 4 программно декодированных кадра H.264 1080p. Пройдены 166 негативных проверок. Запрошен Xvfb в Actions. Сборки Live и компоненты этим изменением не затронуты. Физических действий нет.

## 2026-12-28 · RUN002 CP37-D TL17-AH · Приём и проверка одного H.264 High IDR до отправки VCS

Проверены пять первых кадров FFmpeg 7.1.6 через libva, 30 срезов H.264 High. UBSan и ASan+UBSan дали одинаковый журнал.

[Протокол](experiments/run002/evidence/TL17-AH/README.md) · База 6223f9398ed4b236f4d429ae7fa08573852456e0 · дерево f72a48fadabc5b3b186478b819b1732d705e6d85. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AG · Отдельное окно GGTT и возврат RCS0

NativeRcsWindow принимает только собственный билет. Подготовка и возврат 18 записей с проверкой 512 слов. Повторный bash tests/run002-rcs-window/check.sh совпал с независимым прогоном.

[Протокол](experiments/run002/evidence/TL17-AG/README.md) · База b6c74b544b771cf1fe4dca4fc86a0afb53b18d2b · дерево 6e9c65cd453ec42f8bb11738178dfbed6214c0b1. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AF · Исправлено объявление ioctl в нативной DSO libva

Извлечена точная ошибка №15, сверены доступные результаты с OUTPUTS.sha256, исправлен include. bash experiments/run002/media/libva/test-renku-ioctl.sh OS VA воспроизводит оба сбоя без include и видит __ioctl после правки. Пройдены loader и семь потоков.

[Протокол](experiments/run002/evidence/TL17-AF/README.md) · База 89b043b30e98fb332adb7e43d5294c5741978022 · дерево b252f89252a9dacacdde7a66888991f300d94251. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AE · Объединены изменённый app_server, MediaPlayer и плагин FFmpeg

Добавлены медиасерверы, MediaPlayer, программный плагин и контроль его зависимостей. python3 -B tests/run002-tl17/live-inputs.py PINNED_OS, 12 проверок зависимостей, проверка сборки отчётов и синтаксиса rc=0. Повтор Full Host на копии TL17-AC вернул 0.

[Протокол](experiments/run002/evidence/TL17-AE/README.md) · База 6165f6b858866e864c58cbe01e71755eecfdb79e · дерево 8c7babc78e0f2b5125897662d16989a8fb6d5987. Физический запуск нового образа не выполнялся.

## 2026-12-28 · RUN002 CP37-D TL17-AD · Двойная проверка адресов двух полноразмерных буферов

Добавлен FrameDmaPlan поверх VtdMapPlan. Отдельно проверены все страницы посредством обхода обеих структур. ASan/UBSan и UBSan rc=0, результаты совпали.

[Протокол](experiments/run002/evidence/TL17-AD/README.md) · База 986c330cf50336c8edaba21122b724e365df7a70 · дерево 4b2d158949dec9dac42f0593375fc7322af4dc7f. Live №118 и Xvfb №5 (52311610618) проверены. Компоненты №15 (52308566481) в работе, №16 (52311610647) в очереди. Нового физического результата нет.

## 2026-12-28 · RUN002 CP37-D TL17-AC · Отдельная страница завершения RCS в общей транзакции VT-d

Добавлен NativeRcsDma для 33 страниц частного образа и отдельной HWSP. bash tests/run002-rcs-dma/check.sh и current-vtd.sh rc=0 на текущем дереве.

[Протокол](experiments/run002/evidence/TL17-AC/README.md) · База 3c7c6d4e03ff33efca8f81a74b35c519d0ffc5e2 · дерево 344ea295f8a1bc722fa3b017ab100a6f001c0d1b. Live №118 и Xvfb №5 (52311610618) проверены. Компоненты №15 (52308566481) в работе, №16 (52311610647) в очереди. Нового физического результата нет.

## 2026-12-28 · RUN002 CP37-D TL17-AB · Проверка сдвига полного кадра после возврата BCS0

Добавлен CPU-тест после успешного возврата и обязательное поле frame_ram. Согласованы текст v3, сборщик, CLI, гипервизорный контроль и классификатор. Ядерный M2 остался v2.

[Протокол](experiments/run002/evidence/TL17-AB/README.md) · База 1b847f306548f40042ab456fdb96393f6b8b134f · дерево cf68ab5e4baf88259bf919f3e8a2a17dd128d362. Live №118 и Xvfb №5 (52311610618) проверены. Компоненты №15 (52308566481) в работе, №16 (52311610647) в очереди. Нового физического результата нет.

## 2026-12-28 · RUN002 CP37-D TL17-AA · Запрошена нативная проверка декодера и общего источника видео

Добавлены требования к сборке, динамическим зависимостям и экспортам ffmpeg-plugin. Xvfb проверяет все 14 файлов фикстур. Синтаксис и локальные журналы потоков проверены.

[Протокол](experiments/run002/evidence/TL17-AA/README.md) · База df9f0d13a693330169090f7e6e5e31e2fc41e19e · дерево ecae614d3920d8b3bb9298c07975dd6098b0ae7e. Новые ID фиксируются по получении ответа Actions.

## 2026-12-28 · RUN002 CP37-D TL17-Z · Встроено преобразование YUV в AVCodecDecoder Media Kit

Добавлены пять согласованных патчей и проверка экспортированных методов декодера. Проверки test-va-streams.sh --host-ffmpeg7 и check-streams.py --require-transport --require-conversion rc=0. Цикл генерации общих фикстур отделён от их потребителей.

[Протокол](experiments/run002/evidence/TL17-Z/README.md) · База 07d1a22ff53cdb60c6b61dc2b546c840dd112921 · дерево d0e6a741db0249ee745f2480c41ea5037c1c3ce0. Live №118 принят по программным проверкам. №15 (52308566481) на более раннем SHA в работе. На N150 запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-Y · Проверен Live №118 с новым app_server

BUILD 35b4b2c7. Скачаны оба оригинальных ZIP. check-disks.py проверил 111 сумм, HPKG, девять ELF, EFI и сценарий запуска. Локальные Full Host и повтор CP35 rc=0.

[Протокол](experiments/run002/evidence/TL17-Y/README.md) · База 948f265fecd96cbdd9e3321671bc52ef4fd15988 · дерево 505598b0aa7c8457ba2bfd459188fdf307f836ac. Перед физическим запуском необходимы отдельная приёмка и решение владельца.

## 2026-12-28 · RUN002 CP37-D TL17-X · Закрытые полноразмерные поверхности и пакеты Copy/Fill

Добавлены LargeBlt.h и tests/run002_large_blt.cpp в BCS0 и Full Host. Включены 17 страниц таблиц, 4 500 листьев на двух поверхностях. Проверки UBSan и ASan/UBSan rc=0.

[Протокол](experiments/run002/evidence/TL17-X/README.md) · База e8441a72b5497897592351396b5fcb7559d7d82c · дерево cf9a14eab26ff128b05703485d55c849efc60180. Live №118 (52307367994) SUCCESS. Проверка образа продолжается. Компоненты №15 (52308566481) в работе. На N150 запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-W · Сверка исполняемого образа RCS с Mesa Gen12

Перед L3ALLOC добавлен MI_NOOP по рекомендации i915. Повторно выполнены bash tests/run002-rcs-mesa/check.sh MESA_SOURCE и bash experiments/run002/evidence/TL17-N/check-local.sh с кодом 0.

[Протокол](experiments/run002/evidence/TL17-W/README.md) · База 107d34a6df1656aa96342f26561cc311e2fef696 · дерево b11b851bafb064a5facc534daff23ac863af1e2f. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-V · Сокращены повторные проверки BCS0

Перенесена проверка действующего маршрута на границу уже выполняемого quiet, объединены соседние проверки владельца между ACK. Прогоны profile.py, current-vtd.sh, --with-joined, M2 Live, длительная очередь и packed rc=0.

[Протокол](experiments/run002/evidence/TL17-V/README.md) · База 0d70888bda3ff2a5f1ce3c9ea35a07578d561e42 · дерево 8c8e05eb8529006e766ce714d6be39f6789c1951. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-U · Ускоренное преобразование кадров 1080p и поворот SSE2

Добавлен побитово совместимый маршрут NV12/P010 с SSE2 в преобразователь очереди. bash experiments/run002/media/test-yuv-hd.sh NEW_DIR, --panel у test-surface-queue.sh и проверки реальной загрузки DSO через libva 2.22 rc=0. Повторно вычислены перцентили из 1 800 записей.

[Протокол](experiments/run002/evidence/TL17-U/README.md) · База 09c881bdc9a59796dbd638e6d2d5d39bf2d3e4da · дерево 347348c8793caf7bad38b392c3f5d97ae40b474d. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-T · Исправление подготовки клипов Xvfb

Устранён rc=127 в №3. Автономный генератор отделён от обоих потребителей VA. Семь клипов и их манифесты, 112 кадров, 224 обмена на llvmpipe локально rc=0.

[Протокол](experiments/run002/evidence/TL17-T/README.md) · База 62c3f385513fe8fb66f7b63e9d3aef57e6c1f3d7 · дерево 8ca083ca0e65f553cb01cf7f130c0757ea808f47. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-S · Пакеты через три границы аппаратного тега

Добавлена --series2 в bash tests/run002-m2/check.sh --all. На модели 6 141 пакетная отправка с полным сравнением буферов, 45 034 команды, три границы. Обе серии и packed rc=0.

[Протокол](experiments/run002/evidence/TL17-S/README.md) · База 7d3cd9ca78cb53be0130b5baa44293975fa09162 · дерево 89366ea1dfc481252c0899bc7a46641a64b76dfc. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-R · Оконная проверка поворота и передачи кадра

В check.sh добавлена обязательная проверка обмена TL17-Q в Xvfb. Локальная сборка окна и базовый pbuffer rc=0.

[Протокол](experiments/run002/evidence/TL17-R/README.md) · База c55a03ac87ae0e1f355e98ad643df7d7bc92b6fa · дерево a4648cd3a253066b16d0df0efee2131b9179080d. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-Q · Обмен текстурами EGL с поворотом через GLsync

Добавлены обмен тремя текстурами с двумя контекстами и проверка протокола замеров. bash experiments/run002/rcs/test-gl-exchange.sh с заголовками Khronos, четыре запуска rc=0, отрицательный тест Iris вернул ожидаемый 77.

[Протокол](experiments/run002/evidence/TL17-Q/README.md) · База 57642e621c851b82c85d98133781375123920282 · дерево 4391c60b20767dd38697e239eabe4bbfc29e323b. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-P · Совместная нативная проверка компонентов

Добавлены сборка DSO renku_iHD, контроль ELF и сопоставление её тестовых отчётов с обычным VA. Пять отрицательных контролей прошли. CP35 успешно повторён из 221 точного объекта через --dir после отсутствия истории в экспорте.

[Протокол](experiments/run002/evidence/TL17-P/README.md) · База b121e0131b4cb60a8b7fbcb09c6898adb560b493 · дерево 94283b57688a97d205ceaee6740d10792a32abad. [Live №118](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994) на 35b4b2c7. Физического допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-O · Транспорт VLD и исправления FFmpeg и libva

Пользовательская DSO renku_iHD получает отдельные запросы BIND, SUBMIT, WAIT, READ и UNBIND. Исправлены имя устройства FFmpeg и возврат дескриптора при ошибке завершения. Прогон Linux с FFmpeg 7.1.6 и UBSan прошёл, rc=0.

[Протокол](experiments/run002/evidence/TL17-O/README.md) · База b05004836ca00101b0f0e229446865bf76d9cfac · дерево 34c6bde91c5c26cc283e4bf0087b7fc48145a913. В работе [Live №118](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994) на 35b4b2c7. Физического допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-N · RCS0, публикация ELSQ и подтверждение из HWSP

bash experiments/run002/evidence/TL17-N/check-local.sh и bash experiments/run002/integration/check-host.sh на Linux GCC 14.2 прошли, rc=0. В 11 объектах проверены также submit, observe и detach. Проверка интерфейса __HAIKU__ закрывает передачу синтетического завершения.

[Протокол](experiments/run002/evidence/TL17-N/README.md) · База 35b4b2c7c7faf9ce64c60a6f4f47ccf2d3b82f4c · дерево 1a54a48035645fd9b334fc2daf3d0c5c764cb9a4. Собирается Live №118, RCS в его автозапуск не включён. Аппаратного допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-M · Подготовка кадров и интеграция app_server в Live

Сценарий 129×65 теперь требует 5 модельных LOAD вместо 9. Уникальный кадр 1919×1199 проверен с двумя потоками, UBSan и TSan, код 0. В CI добавлены сверка 20 файлов и анализ вызовов в ELF из HPKG.

[Протокол](experiments/run002/evidence/TL17-M/README.md) · База f8ca8afea2a6387e60c5334825b166b1ec11a403 · дерево 8de2dbd5834dfddceeb3eb41d530199fc8d3ce0c. Результата нового Live пока нет. Автозапуск только M2. Физического допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-L · Побайтовая проверка Live №117

На Linux x86_64 bash tools/verify.sh, verify117.py и inspect-live.py завершились с кодом 0. Архив GitHub 18052276043 получен целиком. Внутри HPKG проверены 3 536 путей и 9 ELF, FAT12 и BOOTX64.EFI совпали с нативной сборкой.

[Протокол](experiments/run002/evidence/TL17-L/README.md) · База 93b13829809a27d677a638ad5dade1b60e2a7f6b · дерево e2706b485ec35892062b75727e454b312e8ba2b8. Профиль TL17_M2_BATCH4. Допуска на загрузку нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Продолжение после K · №117, компоненты №14 и окно №2 успешно

[Точка восстановления](experiments/run002/evidence/TL17-RESUME/README.md) · [16 разделов исполнителю](experiments/run002/evidence/TL17-RESUME/01-AGENT-RU.md) · [Live №117](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52293817883) · [Компоненты №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52296141984) · [Xvfb №2](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52301284564)

Основание c979a5290c81a15a8137ec9dc4fabe4312c523bc, дерево f4b2c8b45a068d49bac2ba29ddb5d42da66102a4, код TL17-K 9ad814f7c9fc0d15b9ff6d6fe1f6ad67715f8fa9. Linux, GCC 14.2, Python 3.12. Шесть рабочих прогонов в host/selected.log, desktop, integration, VT-d и check-ci.py дали rc=0. В prior fixture 9 контроль со старым условием воспроизвёл ROUTE_LEASE_LOST, обе серии №117 подтвердили TABLE_ROUTE_LOST. Локально не хватало EGL/GL и Xvfb. На отдельном раннере окно №2 успешно. Команды, SHA и шаги восстановления в протоколе.

Проверка эксплуатации №117 на Chuwi не проводилась. Физического допуска нет. RC2, поворот и VT-d сохранены.

## 2026-12-28 · RUN002 CP37-D TL17 · Проверка тимлида после TL17-K

Основание 9ad814f7c9fc0d15b9ff6d6fe1f6ad67715f8fa9, дерево 393d1f419c0a4f7007a45c52829d657657c06662. Live №117 собран на a8926e805e5b8804ea036a076e5a69f46060e57b. В диагностике 18052620340 обе серии прошли prior fixture 9 с TABLE_ROUTE_LOST. Нативный app_server TL17-G отсутствует в №117. Разрешение на физическую загрузку не выдано.

[Независимая сверка кадров](experiments/run002/research/tl17-window/README.md). На Linux python3 -B experiments/run002/research/tl17-window/audit-frames.py experiments/run002/evidence/TL17-K/egl-samples.csv --controls дал rc=0. Проверены 224 строки, 10 искажений отклонены. Все 7 клипов сгенерированы локально. Проверки окна и composite локально остановлены из-за недостающих заголовков EGL/GL и Xvfb. Запрашивается отдельный программный Xvfb в Actions для проверки полного кадра. Затем сверить gl.csv и результаты нативной очереди. Без изменений кода драйвера, Live и RC2.

## 2026-12-28 · RUN002 CP37-D TL17-K · Программный OpenGL в совместной сцене

Подтверждена проверка Xvfb №1 на d92b7f1e, run 52297666435, артефакт 18052035401, SHA-256 e252c37f48d45fa078020496c3f1d6253fc6428dbf70f2165f5b9bb719b56063. Вне экрана и в окне 64 обмена, после swap считаны и сопоставлены 393 216 RGB пикселей окна. Mesa 25.2.8 llvmpipe. Дополнительно локальная общая сцена прошла 112 декодированных кадров, 112 реальных отрисовок треугольника OpenGL и 224 поворота 1200×1920. Команды BCS0 воспроизводит модель.

Далее — проверить полный кадр в окне на Xvfb. Нативные сборки продолжаются последовательно. Рабочая установка без изменений.

Основание d92b7f1e9438ec582e3c42ed8c219d9f6d7a4705, дерево 80ec5465b793ba763da13f9c2f7bf5eea0ebe5c2, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. В research/tl17-window выполнены bash clips.sh DIR и python3 -B composite.py DIR OUT.csv с программной Mesa 25.0.7, rc=0. Повторно полученные 7 MKV идентичны исходным по cmp. Запуск оконного контроля №1 проверен по SHA-256 архива и трёх файлов. Ветка G и H прошла дополнительную локальную квалификацию.

[Протокол и проверки](experiments/run002/evidence/TL17-K/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-J · Отдельная проверка EGL и Xvfb

Сценарий 1625022d и инструкция опубликованы отдельно от нативных сборок. Запрошен контрольный прогон без передачи GPU. Виртуальный экран работает только с Mesa llvmpipe.

Далее — сохранить архив проверок с привязкой к SHA и фактическому renderer. Дождаться нативных сборок.

Основание 1625022dde4564179d4b5cc40c83f4ba27e20847, дерево ee937934fefdee7eb42edd2be5b7c5633349e47c, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. Локальная линковка и pbuffer прошли. Новая проверка после eglSwapBuffers должна охватить 64 × 6144 пикселей с инверсией вертикальной координаты. Заключения о результате Actions на этом этапе нет.

[Протокол и проверки](experiments/run002/evidence/TL17-J/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-I · Программный OpenGL и независимая проверка окна

Контрольный pbuffer Mesa прошёл 64 обмена, четыре набора вершин и проверки полей при шаге 4800. Собран отдельный исполняемый файл для окна X11. Локальный Xorg не создал сокет дисплея, поэтому оконный сценарий вынесен на программный Xvfb в GitHub Actions. Путь Live и нативные сборки остаются без изменений.

Далее — запустить проверку окна через отдельное изменение только в research. Дождаться Live №117 и компонентов №14. Оконный llvmpipe не заменяет Iris.

Основание f79a697729f0a3fe403cd35105579afa0143581e, дерево 8fb35dede127e0db209f3fd7e47a73a431e39fdc, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. CPLUS_INCLUDE_PATH=GL_HEADERS bash experiments/run002/research/tl17-window/check.sh --compile-window-only rc=0. Повтор bash experiments/run002/run-host-tests.sh на варианте G rc=0 за 645 с. Git bundle H, clone, fsck, затем проверка интеграции, CPU, модели Live v2, profile.py, pinned desktop, --all, packed и CP35 из чистого клона прошли за 231 с.

[Протокол и проверки](experiments/run002/evidence/TL17-I/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-H · Нативные компоненты №13 и повтор 13 440 кадров

Actions 52292187152 №13, попытка 1, успешно. BUILD 7108811e8318ff96f207479bec6f9b91a524ff30, артефакт 18051195893, 4 475 400 байт. SHA-256 a6b74b6f25a68bee9262db3f9442b1a4010b234dc047052e3e38dfe1c19a554e. Повторно проверены все 111 файлов staging, входы проигрывателя, ELF и статические вызовы. Live №117 уже выполняется. Следующая проверка компонентов нужна для нового пути app_server из 7556436e.

Далее — дождаться готового Live и следующей нативной сборки в общей очереди. Сопоставить новый desktop-routes.txt с извлечённым app_server. Показ на Chuwi остаётся за пределами программной проверки.

Основание 7556436e079b267e7e7c0f6dcf05a6cd7e4c2b1e, дерево c20bab8ebfa774d463ce3e1f46f36d9566b664e0, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. python3 -B component17.py REPO DIR13 OUTPUT из REVIEW и bash experiments/run002/integration/check-desktop-routes.sh прошли, четыре искажения отклонены. Два запуска python3 -B soak.py REPO CLIPS AV_HEADERS VA_HEADERS FILE.csv.gz и audit.py FILE.csv.gz на Linux с UBSan, rc=0. В playback приведены команда и сводка. Прежняя физическая база не изменена.

[Протокол и проверки](experiments/run002/evidence/TL17-H/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-G · Ограничение синхронной работы в app_server

На входе DesktopQueue::tryBlt три узкие полосы теперь требуют 3 отправки вместо 84. Полная заливка требует одного подтверждения, затем 1139 фрагментов копирует CPU. Прокрутка с уникальными пикселями 1919×1199 в обе стороны проходит на CPU без 1140 синхронных обращений на каждый сдвиг. Большие аппаратные поверхности остаются открытым пунктом.

Далее — сверить нативный путь полосы в отдельном app_server и воспроизвести проверку готового ISO. Проверки на устройстве только после приёмки конкретного образа и решения владельца.

Основание a8926e805e5b8804ea036a076e5a69f46060e57b, дерево 7a33188882970a35b97b6b19e9066fd49bbb8f40, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. bash tests/run002-m2-desktop/check.sh с закреплёнными исходниками, bash tests/run002-tiled/check.sh, bash tests/run002-m2-packed/check.sh и bash tests/run002-m2/check.sh --all, все rc=0. Повтор bash experiments/run002/run-bcs0-host-tests.sh на a8926e80 прошёл за 553 с. Сборка №117 использует a8926e80. Состав её загрузочного пути не меняется.

[Протокол и проверки](experiments/run002/evidence/TL17-G/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-F · Исправление после №116 и дополнительный контроль изображения

Сборка №116, запуск 52291963177, BUILD 912090ef35c002e6ee767f38c28278697d6fb4b6, остановлена на Stage 1 при сравнении размера внутреннего PinnedCopyMemory. Образ отсутствует. Обе величины теперь зафиксированы отдельно. Равенство всех публичных байтов, предел 4096 и отрицательный контроль старой рамки сохранены. Измеритель не вызывает часы между проверкой и записью, а также до posting read. Устранена устаревшая маска пикселей при прерывании серии.

Далее — дождаться компонентов №13, затем нового Live в той же очереди. Никаких физических действий.

Основание 63bcce88076942bbefc692116fc6cb316273ebdb, дерево b4f31889a625418040a03bcf2862c1ac7c4cd19e, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. Расхождение подтверждено локально и в архиве Actions 18049470907, SHA-256 147f5ece15cebfc748f4c6e50daf2c3cfadb044537e4dd3cf65d1d85cf45430d. Повтор bash experiments/run002/run-host-tests.sh rc=0 за 694 с. Часть run-bcs0-host-tests.sh от probe_base до конца rc=0 за 73 с. Версии 1 и 2 отклонили 279 и 355 повреждений. bash tests/run002-tl17/check-cpu.sh прошёл. Полный повтор BCS0 запущен.

[Протокол и проверки](experiments/run002/evidence/TL17-F/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-E · Семь клипов в общей сцене с поворотом

Модель обработала 112 кадров из семи потоков и 112 синтетических наложений RCS. Служба приняла 1792 BLT за 112 LOAD. Сравнение каждого пикселя 1920×1200 после поворота 90° и 270° в 1200×1920 при pitch 4800 прошло 224 раза. Изменение поколения или отсутствие готовности остановило 448 предъявлений. Целевой экран и акустика не участвовали.

Далее — дождаться обеих сборок. До приёмки конкретного SHA-256 и решения владельца на Chuwi ничего не запускать.

Основание 7108811e8318ff96f207479bec6f9b91a524ff30, дерево 0646a09784a017dcbb09513de04601e1c7de9fb6, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. python3 -B tests/run002-tl17/media-scene.py CLIPS OUT.csv, rc=0 на Linux. Требуются семь .mkv и .json из REVIEW или RUN002_CLIP_DIR. Первый полный повтор prior fixture 9 с детализацией TABLE_ROUTE_LOST прошёл. Основная сборка 52291963177 в работе, очередь компонентов 52292187152. Для обеих источники этого теста внешние.

[Протокол и проверки](experiments/run002/evidence/TL17-E/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-D · Проверка изолированных нативных компонентов

Live №116 BUILD 912090ef35c002e6ee767f38c28278697d6fb4b6 запущен в Actions 52291963177, попытка 1. Вторая сборка сериализуется с ним через n150-build. Проверяются символы RcsEngineOwner, TiledRenderer::batch и реальный клиент --batch. Драйвер, app_server, MediaPlayer и worker строятся в отдельном checkout. Состав Live этим коммитом не меняется.

Далее — извлечь исходные артефакты обеих сборок и сверить SHA, загрузочный путь и набор символов. Целевой GPU, экран и A/V пока не измерены.

Основание 912090ef35c002e6ee767f38c28278697d6fb4b6, дерево 27899275850a71e2ce74b0b2b7ea2336cc05d194, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. python3 -B experiments/run002/integration/stage.py с чистой выборкой закреплённой ОС, 111 файлов. bash tests/run002-buffer-lab/check.sh и проверка архива из 11 объектов, EGL llvmpipe 64 кадра, проверка 7 контрольных потоков, возврат 124/124 модельных поверхностей, всё rc=0. Повторные полные Linux-серии в работе.

[Протокол и проверки](experiments/run002/evidence/TL17-D/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-C · Live 3+1 и интеграция 2D с проверками RCS

Кандидат сохраняет контроль №115 и выполняет ещё один пакет из четырёх BLT. Один захват, четыре LOAD, три Copy, четыре Fill, полное сравнение двух буферов и единый возврат. Новый ioctl 0x4e31350b, v2, 464 байта. Классификатор требует --tl17 и точный --expected-build. Установка, физический тест, видимый GPU, RCS и VCS в Live не разрешены этой записью.

Далее — проверить нативный Live и отдельно компоненты в очереди n150-build, сопоставить ELF, образ и ветку. При ошибке пересобрать после устранения причины.

Основание 5b99c0209e676c93007172c35a78cc7ed31b75b0, дерево eeb3869385aba7dbf1874bd0910f3ba2f7c2d144, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. bash tests/run002-m2-live/check.sh с --tl17 и без, bash tests/run002-m2/check.sh --all, bash tests/run002-m2-packed/check.sh, bash tests/run002-buffer-lab/check.sh, bash experiments/run002/integration/check-host.sh с закреплёнными исходниками, python3 -B tests/run002-tl17/profile.py и bash experiments/run002/evidence/TL15-E/cp35.sh прошли. Первый запуск обеих общих серий rc=1 на prior fixture 9. После исправления regression flow и fixture 9 rc=0, полные повторные серии идут.

[Протокол и проверки](experiments/run002/evidence/TL17-C/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-B · Пакеты BLT, смена поколений и подключение Media Kit

Драйвер принимает список 2–16 непересекающихся операций в закрытых буферах. В модели службы один захват, 6138 подтверждений и 24552 слова ELSQ, тег снова 1 на 2047 и 4093, восстановлены 7/7 PTE и DMA, изображение совпало. Проверены отказы по обе стороны границ. MediaPlayer подключён к worker через синхронный вызов, MEDIA_QUERY возвращает ноль кодеков при BCS-only.

Далее — проверить пакет через app_server, первую причину отказа отдельно от закрытия и единственный Live с отдельной квитанцией пакетного задания.

Основание b196860ec92c54789f925b9aa6de07247f93c6ff, дерево de13e880364d4b991149b2779e791b2565a33321, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. bash tests/run002-m2/check.sh --all, bash tests/run002-m2-live/check.sh, bash experiments/run002/media/test-media-query.sh и bash experiments/run002/integration/check-host.sh с закреплёнными входами, rc=0. В Linux DSO ASan/UBSan, FFmpeg 7.1.6 и модели libva, FFmpeg 6.1.5 syntax-only.

[Протокол и проверки](experiments/run002/evidence/TL17-B/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-A · Стоимость проверки дисплея и PCI

Контроль №115 сохранён. На четырёх успешных конфигурациях по три задания один raw под защитой владельца проверяет поверхность, свежую пару снимков PCI и оба режима допуска. За descriptor → load число pciLease.check снизилось с 4010 до 1642, за submit → poll с 4719 до 1937. Отдельные проверки PTE, питания, допуска перед записью и предел 90 000 мкс сохранены. Время на N150 ещё не измерено.

Далее — совместить пакетный BLT, длинную серию и возврат. RC2, поворот и VT-d остаются обязательными.

Основание f3083bac9cb388bb18098cb19c8fac7a3a04d347, дерево c0cda47ad42e58edd1163525db15b5f820188dca, предыдущий физический BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. sha256sum -c SHA256SUMS.txt и python3 -B tools/check_snapshot.py в комплекте TL17, затем bash experiments/run002/evidence/TL17-START/check.sh на f3083bac, bash experiments/run002/evidence/TL17-START/profile/config.sh и python3 -B tests/run002-tl17/profile.py на этом дереве. Все rc=0.

[Протокол и проверки](experiments/run002/evidence/TL17-A/README.md)

## 2026-12-28 · RUN002 CP37-D TL17 · четыре стенда и единое задание исполнителю

[Проверки тимлида](experiments/run002/evidence/TL17-START/README.md) · [16 разделов](experiments/run002/evidence/TL17-START/01-AGENT-RU.md) · [Результат №115](experiments/run002/evidence/TL16-OWNER115.md). База 09d0af8ef4e8bedf26f6568d8dc284f172f2b4cc. На N150 подтверждены три операции BCS0 вне экрана. Допуск №115 использован.

На чистой копии базы выполнен bash для TL17-START/check.sh из каталога доказательств, Linux x86-64, Python 3.12.16, GCC 14.2, UBSan, rc=0. Пять журналов совпали. Обнаружены 4 010 вызовов pciLease.check за descriptor → load в модели и отказ CopyJob при подготовке №2047 даже после положительного синтетического renew. Временный прототип прошёл 6 138 BLT, пакетирование малых прямоугольников дало 256 → 4 BLT. Оба варианта CPU-композиции прошли проверки. Дальше — перенос регрессий в рабочие пути и измерения на реальном устройстве.

Рабочий драйвер и RC2 не менялись. Новая сборка и физический запуск в TL17-START не проводились. Решение о запуске следующего ISO принимает владелец после независимой приёмки.

## 2026-12-28 · RUN002 CP37-D TL16 · №115 HARDWARE_PASSED · три последовательных задания BCS0

[Протокол испытания владельца](experiments/run002/evidence/TL16-OWNER115.md). BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Fill A → Copy A в B → Fill A вторым цветом, 3/3, PTE 7/7, DMA восстановлен, изображение совпало. Разовый допуск использован.

Основание 55f99b170d4a05965cce039210c0b1d3cdc6ef0c. Четыре файла владельца, CRC OK, Linux x86-64, Python 3.12.16, classify-candidate.py --m2 с точным BUILD и полным syslog, rc=0. Повторная сверка дала один сеанс, 24 строки ядра, 12 совпадений с ROUTE, одну серию из трёх LOAD. Команда и обезличенные данные в протоколе. Среднее submit → proof 76,487 мс, из них 58,761 мс между descriptor и load. Следующий шаг — профилирование публикации и пакетная обработка. Новых сборок и изменений драйвера нет.

## 2026-12-28 · RUN002 CP37-D TL16 · №115 принят для одной диагностики, физический M2 ожидается

[Решение тимлида](experiments/run002/evidence/TL16-TL115/README.md) · [владельцу](experiments/run002/evidence/TL16-TL115/owner/START-RU.txt). GO на одну загрузку Live USB с включённым VT-d на Chuwi MiniBook X N150 без установки. BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. SHA-256 ISO 075fd3925cd67ca3216fa1adfc0cfdaf507c2585e2a612d2c7e2bc5c4916bc7f.

Основание fe33757a46c2840ad3184c4727b1ffd1469a8720. Linux x86-64, GCC 14.2.0, UBSan. Сверены независимая загрузка оригинального архива, ISO до байта, 88/88 файлов комплекта, Git, 109 входов компонентов №12 и отчёт USB в QEMU со сторонней VGA. Пройдены профильные проверки BUILD, CP35, тесты службы и модели рабочего стола, дополнительные испытания повторной подачи, возврата, пикселей и времён. Точные команды и начальные ошибки восстановления указаны в протоколе, итоговые коды 0. SHA-256 списка файлов протокола 4e528698d3e0af1d4633600a2e3fc19cc71b246f2e497871a5eaa69aee55946b.

Использовать проверку TL16-J. Сохранить полный syslog для локализации общих CLEANUP_FAILED. На ноутбуке тест не выполнялся. Драйвер, RC2 и CI не менялись. Следующий шаг — получить данные одной загрузки от владельца и вынести отдельное решение о физическом результате.

## 2026-12-28 · RUN002 CP37-D TL16-J · Live №115 и компоненты №12 готовы к независимой проверке. M2 на N150 ожидает решения

M1 №114 подтверждён на N150. Для M2 отдельный Live №115 на 9ad0f05dcd3e12467e18aa602063db869a74b940 прошёл статическую проверку и USB-копию в QEMU со сторонней VGA, без DMA и команд. ISO SHA-256 075fd3925cd67ca3216fa1adfc0cfdaf507c2585e2a612d2c7e2bc5c4916bc7f. Изолированные компоненты №12 на 85d560de8085e3ed60722968228dd74438a4fa63 прошли компиляцию, проверку 109/109 входов, восьми целей, мультимедиа и 45 связей по ELF. Установка и загрузка на Chuwi остаются на HOLD. Аппаратные повторные задания, рабочий стол, Iris и VCS пока не подтверждены.

Далее — тимлиду независимо сверить образ, квитанции и протокол TL16-I. В случае приёмки владельцу отдельно решить вопрос единственного физического опыта. Дальнейшая работа требует нового поколения после 2046 тегов и сокращения числа LOAD на кадр.

Основание b3184bcdaccce570a11eb0480414becd9a79c3b8. Linux x86_64, GCC 14.2, Python 3.12. Run 52275652519 attempt 1 job 161669425442, SUCCESS. Архив 18043567596, 4439120 байт, SHA-256 d5039e7aafad3d5a3bd2ad279de868ac60861f5f43a035c1be33a0c1b1fee2b3. python3 -B component16.py REPO DOWNLOADS NEW_OUTPUT, rc=0. Повторный запуск скрипта TL16-I из Git rc=0. Исторический TL15 component-edges.py rc=1 ожидал прямой вызов av_buffer_ref. В №12 компилятор выделил две отдельные функции. Учтены обе ступени с проверкой выделения, удержания и освобождения буферов.

[Протокол и проверки](experiments/run002/evidence/TL16-J/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-I · Live №115 прошёл программную квалификацию, физический статус HOLD

BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940, run 52273844591 attempt 1 job 161657124070, SUCCESS. Оригинальный ISO 323813376 байт, SHA-256 075fd3925cd67ca3216fa1adfc0cfdaf507c2585e2a612d2c7e2bc5c4916bc7f. Подтверждена регистрация отчёта M2 и наличие одного владельца упражнения в ELF. USB-копия в OVMF/TCG со стандартной VGA дала NOT_RUN, GPU NONE, DMA NOT_STARTED. Физически проверен только M1 №114.

Далее — завершить отдельную проверку компонентов №12 и передать единый комплект независимому тимлиду. Запуска на ноутбуке нет.

Основание 804a87668922bc257d6f732aa9e239b34cd91527. Linux x86_64, GCC 14.2, Python 3.12. Оба ZIP GitHub сверены по внешнему SHA-256, размеру и CRC. bash offline/replay.sh REPO DOWNLOADS NEW_OUTPUT и sha256sum --quiet -c OUTPUTS.sha256, rc=0. Повторные чистые локальные проверки 9ad0f05d run-bcs0-host-tests.sh (690 с) и 85d560de run-host-tests.sh (767 с), rc=0.

[Протокол и проверки](experiments/run002/evidence/TL16-I/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-H · Профиль каждой подачи M2 и воспроизводимый опыт

В четырёх вариантах старта для каждого Fill и Copy число вызовов Platform46d4.raw внутри submit снижено с 1615 до 1391. Сохранены 18 пар enter/leave. Исследованы 480 строк с разбивкой по 20 участкам. Время физического задания по этим счётчикам не выводится. Порог 90000 мкс сохранён. Live №115 прошёл Stage 1–3. Изолированная сборка №12 ожидает своей очереди.

Далее — получить результаты нативной сборки и USB-копии, сверить материалы до предложения конкретного испытания.

Основание 85d560de8085e3ed60722968228dd74438a4fa63. Linux x86_64, GCC 14.2, Python 3.12. python3 -B experiments/run002/evidence/TL16-H/jobs.py НОВЫЙ_КАТАЛОГ, rc=0. Временная копия исходников, GCC и UBSan. Четыре штатные серии и три отрицательные на каждую версию. Ветка B run 52273844591 attempt 1 job 161657124070 и G run 52275652519.

[Протокол и проверки](experiments/run002/evidence/TL16-H/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-G · Изолированная сборка всех изменений TL16

Добавлены обязательные проверки NativeRenderService v2, клиента, вызовов app_server, счётчиков композитора и функций VA. Пакеты FFmpeg n6.1.5 проходят отдельный путь с Linux-моделью VA перед нативной линковкой. У этой сборки отдельное дерево RenkuOS, загрузка и установка исключены. На GitHub активен только Live №115 на 9ad0f05d, этот коммит ставит в очередь только компоненты.

Далее — сверить фактические сборки, загрузочную копию в QEMU, образы, ELF и квитанции.

Основание 7069f9f860a5a98da6a1b577168e47864f860fd6. Linux x86_64, GCC 14.2, Python 3.12. Проверка двух shell-сценариев, verify.py и verify-media.py, check-streams.py (семь потоков, шесть отрицательных контролей), bash experiments/run002/integration/check-host.sh ../pinned, stage.py и sha256sum --quiet -c STAGED.sha256, 109 файлов, rc=0. Повторный запуск bash tests/run002-m2/check.sh --all, rc=0. Все входы дерева ОС соответствуют pin 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.

[Протокол и проверки](experiments/run002/evidence/TL16-G/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-F · Проверка пула VA и семь потоков FFmpeg

Исправлены приём повторных и недействительных идентификаторов и потеря принадлежности кадра после ожидания. Для FFmpeg 7.1.6 исправлена пустая таблица целей. Семь потоков дали 112 отправок VLD в модель, 105 отдач в память, 7 преднамеренно поздних кадров, возврат 124/124 поверхностей. Отдельно проверены программные кадры 1920×1200 с поворотом. Физических замеров VCS, вывода, синхронизации звука и видео нет.

Далее — в изолированной сборке проверить потоки и реальные методы декодера на основной ревизии FFmpeg n6.1.5 и проверить ELF MediaPlayer.

Основание aca691e90ad20b474027f4ce29da31710b86ea40. Linux x86_64, GCC 14.2, Python 3.12. bash experiments/run002/media/test-va-streams.sh ../tmp/media16-os ../pinned-va --host-ffmpeg7 ../tmp/media16-n7.1.6 и test-va-vld.sh ../pinned-va, rc=0. Точные входы и запуск в media/SURFACE-QUEUE.md. Две исходные регрессии rc=134. Проверки пула, panel и soak rc=0, заголовки n6.1.5 проверены синтаксически. Live №115 на TL16-B отдельно.

[Протокол и проверки](experiments/run002/evidence/TL16-F/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-E · Передача сеанса READY и независимая проверка трёх квитанций

В изолированном n150-render-client добавлен явный режим --desktop-window. У проверенного сеанса другой клиент получает собственную ссылку. После закрытия первого клиента второй успешно выполнил Fill, после закрытия последнего произошёл один возврат. Обычный запуск, отсутствие второго клиента и прерывание также проверены. Усилена внешняя проверка отчёта. Модельный результат с третьим тегом 4 раньше ошибочно принимался. Теперь требуются точно 1, 2, 3 и совпадение prepare с журналом ядра. В Live №115 включён фиксированный загрузочный клиент TL16-B, без режима рабочего стола.

Далее — проверить полный и изолированный наборы в чистых деревьях на точных ревизиях. Для анализа будущей физической сессии использовать актуальный classify-candidate.py.

Основание 346b9c2ba5b150aafa5d68555f871541c39beafd. Linux x86_64, GCC 14.2, Python 3.12. bash tests/run002-m2/check.sh --client, bash tests/run002-m2-live/check.sh и проверка CLI с --m2 --expected-build, rc=0. До правки внешний валидатор с новым тестом rc=1, после правки 277 искажений отклонены. Первичные локальные bash experiments/run002/run-bcs0-host-tests.sh и run-host-tests.sh завершились с кодом 0 за 771 и 818 с в развивающемся дереве. Отдельная проверка --fixed, check-profile-refs.py и stage.py на входах из указанного дерева ОС, rc=0, 400, 248 и 109 записей соответственно.

[Протокол и проверки](experiments/run002/evidence/TL16-E/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-D · Проверка чтения RCS и разделяемые контексты OpenGL

Закрыта частичная запись результата при позднем отказе владения RCS. Снимок хранится в объекте до окончательной проверки страниц, кольца, квитанции и пикселей. В 68 отрицательных случаях выход не изменён. OpenGL 4.5 на Mesa 25.0.7 llvmpipe проверил 64 обмена между контекстами и строки 4800 байт. Устройство RCS и Iris не активировались.

Далее — проверить нативные объекты в составе независимой сборки компонентов и продолжить видео.

Основание 619f4512dd6facb77c88a20ed967cfccd9b35549. Linux x86_64, GCC 14.2, Python 3.12. Новый rcs-bound.cpp на исходной реализации завершился с rc=134 при проверке 0x5ca7a7c5. bash tests/run002-buffer-lab/check.sh, тесты run002_pinned_rcs, run002_rcs, run002_rcs_context, integration/check-host.sh и egl-reference.cpp с UBSan, rc=0. Повторено после слияния в рабочую ветку. Live №115 на TL16-B продолжает отдельную проверку.

[Протокол и проверки](experiments/run002/evidence/TL16-D/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-C · Повторное использование плиток и замеры композитора

Настоящая служба и модель устройства за один сеанс провели 1783/1783 LOAD, Copy 1229 и Fill 554. После 240 команд и 16 BLT из методов графического стека возвращены DMA и 7/7 PTE, изображение совпало. На том же входе число ioctl сократилось с 13869 до 13423. Весь экран с повторяющимся фоном по-прежнему требует 1140 LOAD. Вывод на физическую панель и аппаратное ускорение рабочего стола не проверены.

Далее — нативная изолированная сборка с проверкой трассировки в app_server, без изменений RC2.

Основание 9ad0f05dcd3e12467e18aa602063db869a74b940. Linux x86_64, GCC 14.2, Python 3.12. bash tests/run002-m2/check.sh --all, bash tests/run002-m2-desktop/check.sh ../pinned-desktop, bash tests/run002-tiled/check.sh, bash experiments/run002/integration/check-host.sh ../pinned, rc=0. Входные файлы из указанного в UPSTREAM.txt дерева. Live №115 на TL16-B, run 52273844591 attempt 1 job 161657124070 в работе, сохранение без дублирующей сборки.

[Протокол и проверки](experiments/run002/evidence/TL16-C/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-B · Отдельная загрузочная серия M2

В staged Live выбран только Fill A → Copy A в B → Fill A вторым цветом. Отдельная запись версий, SID, три тега, пиксели и времена. Один возврат GGTT и VT-d. Модель загрузки и отчёта прошла 4 штатных и 3 случая порчи пикселей. Отклонено 269 изменений отчётов. Проверка №114 остаётся отдельной. Физический запуск M2 не согласован.

Далее — дождаться единственного запуска n150-offline-pipeline на этой ревизии и сверить артефакты.

Основание 7b3cef385cb3f4df93056a2829816c3d52894f9f. Linux x86_64, GCC 14.2, Python 3.12. bash tests/run002-m2/check.sh, bash tests/run002-m2-live/check.sh, bash experiments/run002/evidence/TL15-E/cp35.sh, python3 -B tests/run002-probe-stack/check-route.py и счётчик sequence.cpp, rc=0. Время Linux и модельные часы раздельны. Первоначальный тест инъекции в первом BLT обнаружил отсутствие сведений о публикации в v1 (rc=134). Исправлено отражение конечной транзакции. Старый синтетический маршрут не задавал переменные M2, rc=1, после явного значения по умолчанию rc=0. Клиент rc=8 из-за несовпадения pitch, исправлен. В полном CI отдельно проверяются BCS0, Full Host, нативная сборка и копия USB в QEMU.

[Протокол и проверки](experiments/run002/evidence/TL16-B/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-A · Три последовательных BLT через NativeRenderService

Модель с настоящей службой, драйвером и клиентом прошла 4/4. На входе первая заливка прошла, затем Copy вернул B_NOT_ALLOWED (-6), chooseWindow=2 stale_grant. Теперь один захват, три разных задания, 12 слов, три LOAD, Fill ×2 и Copy ×1, полный контроль A и B, возврат 7/7, DMA RESTORED. Аппаратное подтверждение относится только к №114.

Далее — отдельный маршрут Live, проверка границ и отказов, профилирование и штатные проверки.

Основание e20f18e80b234ebcd09b2c2607d506c25fbd9d45. Linux x86_64, GCC 14.2, Python 3.12. sha256sum --quiet -c SHA256SUMS.txt и python3 -B tools/check_snapshot.py в комплекте TL16, rc=0 (1389 и 1383). bash experiments/run002/evidence/TL16-M2-START/check.sh на исходной версии, rc=0. bash tests/run002-m2/check.sh --before с тестами на исходном коде и bash tests/run002-m2/check.sh с текущим кодом, rc=0. Модель времени, UBSan. Промежуточное сохранение [skip ci].

[Протокол и проверки](experiments/run002/evidence/TL16-A/README.md)

## 2026-12-28 · RUN002 CP37-D TL16 · M1 принят, M2 в разработке

[Протокол и тесты](experiments/run002/evidence/TL16-M2-START/README.md) · [16 разделов задания](experiments/run002/evidence/TL16-M2-START/01-AGENT-RU.md) · [физический №114](experiments/run002/evidence/TL15-OWNER114.md). В модели попытка подготовить второе задание на том же владельце M1 дала stale_grant. Публикация осталась одна, возврат PTE 7/7. Это отдельный отрицательный опыт. Разовый допуск №114 использован.

Основание 0869af3977d71c03b6d8f2ec726a87e77af17165. Linux x86-64, GCC 14.2.0, C++17, UBSan. Из корня проекта bash experiments/run002/evidence/TL16-M2-START/check.sh, rc=0. В каждой из двух CPU-конфигураций 240 операций, 41 публикация в память и 7 отмен. Положительные модели 4/4. На одну отправку 1 615 входов в Platform46d4.raw, из них 1 299 в пяти участках записи. Отрицательные модели 4/4 дали ожидаемый отказ и корректный возврат. При подготовке стенда исправлены неполная копия src и ошибочные положительные ожидания для отрицательного опыта (assert, rc=134). Причины и повтор в протоколе. SHA-256 манифеста 028f6a73d37d3f20d99d3259795070caec968f817b9737fa7ce5079b381f5bbe.

Следующий шаг — проверить три последовательные операции через NativeRenderService, отдельно измерить задержки и собрать изменённые компоненты. Изменений драйвера, CI-сборки и нового физического запуска в этом шаге нет.

## 2026-12-28 · RUN002 CP37-D TL15 · Live №114 · M1 HARDWARE_PASSED

[Физический результат владельца](experiments/run002/evidence/TL15-OWNER114.md) принят. BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695. BCS0, один LOAD, Copy и Fill проверены, обе маски 3, PTE 7/7, DMA восстановлен, изображение совпало, закрытие без ошибок. Разовый допуск использован.

Проверены четыре файла владельца анализатором точного BUILD, rc=0. Один SID, одна отправка, две независимые сверки. Команда и обезличенные данные в протоколе. Сырые журналы не публиковались.

## 2026-12-28 · TL15 · GO на одну диагностическую загрузку №114 владельцем

[Независимая приёмка](experiments/run002/evidence/TL15-TL114/README.md) завершена. Chuwi MiniBook X N150, VT-d включён, Live USB без установки, автотест BCS0. Только ISO SHA-256 `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695. До приёмки HEAD c32f88d34dd3dbbae020a69a7ea87b28193a82be. №113 HOLD.

Linux x86-64 GCC 14.2.0. Статический разбор, strict 34+20, TL15-D, новые 120 и 50 модельных сеансов, проверка 209 отчётов прошли. Команды и результаты в протоколе.

## 2026-12-28 13:37 +0500 · RUN002 CP37-D TL15-L · локальная квалификация завершена, ожидается приёмка №114

[Live №114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) передан. SHA-256 ISO `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Автотест при загрузке, физического допуска нет. Отдельная [сборка компонентов №11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291) прошла проверку. [Протокол](experiments/run002/evidence/TL15-L/README.md).

Предыдущий HEAD 5d9c02f460d256db522a92634270be5c39c8d805. Linux x86-64, GCC 14.2.0. BCS0 Host, Full Host и CP35 завершены последовательно с 0. Привязка входов к 8651ed25, точные команды, отличия дерева первого запуска и сжатые журналы в протоколе. В измерительном тесте исправлен путь к заголовкам, 960 кадров совпали, повтор расчёта p50/p95/p99 прошёл. В отдельной серии UBSan один интервал из 48 при 90° дольше 16 667 мкс.

## 2026-12-28 13:31 +0500 · RUN002 CP37-D TL15-K · сборка компонентов №11 успешно проверена

[№11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291) · попытка 1 · job 161596259926 · 8651ed25e5712256636a782c7545c795909b6afa. Скачан и проверен ZIP 18033458308, SHA-256 `4c1e08288cc0266e4a47ca76da648ac8580e437ee4f91d877a7051a6aedeb5ad`. [Протокол](experiments/run002/evidence/TL15-K/README.md).

Linux x86-64, GCC 14.2.0. verify.sh и статическая проверка на готовых артефактах rc=0. Восстановлены точные входы старого и нового плеера. В первом разборе не учтено выравнивание инструкций, при восстановлении №10 потребовался соответствующий патч. Отклонения и повторы в протоколе. Сборку не повторяли.

## 2026-12-28 13:26 +0500 · RUN002 CP37-D TL15-J · длительный прогон NV12 и P010

На 8651ed25e5712256636a782c7545c795909b6afa проверена очередь видео, за 1 млн модельных тактов учтены все 330 722 билета. Прошли восемь проверок кадра 1920×1200 с программным декодированием. [Протокол](experiments/run002/evidence/TL15-J/README.md).

Linux x86-64, GCC 14.2.0. ASan/UBSan без LSan, два повторных запуска дали одинаковый журнал. Три ошибки в копиях кода обнаружены. Проверки панели, событий FFmpeg и 153 сценариев libva с имитацией драйвера завершились с 0. Команды, SHA и оговорки в протоколе.

## 2026-12-28 13:20 +0500 · RUN002 CP37-D TL15-I · начата нативная сборка отдельных компонентов

[Сборка №11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291) · SHA 8651ed25e5712256636a782c7545c795909b6afa · попытка 1 · [job 161596259926](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291/job/161596259926). При записи идёт компиляция. [Протокол](experiments/run002/evidence/TL15-I/README.md).

Запрос GET actions/runs/52255424291/jobs успешен. Раннер ubuntu-24.04 прошёл проверку исходников. Следом проверка артефакта, манифестов, ELF и методов MediaPlayer. Отдельная серия Host выполняется локально.

## 2026-12-28 13:18 +0500 · RUN002 CP37-D TL15-H · реальные методы плеера в проверке компонентов

На базе ef44d60301ce975d67aadca178913526555bec8a добавлены проверки изолированных компонентов. Live №114 без изменений, физическая приёмка открыта. Тест при загрузке автоматический. [Протокол](experiments/run002/evidence/TL15-H/README.md).

Linux x86-64 GCC 14.2.0. bash experiments/run002/integration/check-host.sh "$RENKU_SRC" rc=0 на закреплённых исходниках. Уточнена тестовая IOVA под предел 39 бит, отдельное превышение отклонено. Оба режима поворота, отрицательные контроли и повторы GL задокументированы. Запускается только n150-components.yml.

## 2026-12-28 13:15 +0500 · RUN002 CP37-D TL15-G · Live №114 передан, исправлена очередь MediaPlayer

[№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) из 1c27f76876d6bebe95b9ebdfbf89f17232224695 передан с ZIP проверки. SHA-256 ISO `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Автотест при загрузке. Независимая приёмка и решение владельца открыты. №113 HOLD. [Протокол](experiments/run002/evidence/TL15-G/README.md).

База 91520a3bfbbbc1c817cd31cc2e864ec1a26c94ab. Linux x86-64, GCC 14.2.0. Скачан оригинал, cmp, verify.sh и повтор модели M1 rc=0. Точные команды и входы в протоколе. Устранены приём устаревших событий и запись результата при отказе. Новые тесты с прежним заголовком дважды выявили ожидаемое нарушение (rc=134), с исправленным оба rc=0. Изменения media и tests сохраняются с [skip ci] для исключения дубликата Live. Нативный компонентный прогон следующим коммитом.

## 2026-12-28 12:58 +05 · RUN002 CP37-D TL15 · передача Live №114 исполнителю

[№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) · BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695 · основание TL15-F f903b441334af76eeced3098966a17a3d46c262a · [протокол передачи](experiments/run002/evidence/TL15-HANDOFF/README.md). SHA-256 ISO `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Независимая приёмка открыта. Автотест при загрузке. Физического допуска нет. №113 HOLD.

Проверены 191/191 записей review, Git и статический повтор готового образа. Linux x86-64, Python 3.12.16, GCC 14.2.0. rebuild-original.py и verify.sh завершились с 0. Для проверки очереди после отказа LSan под ptrace повторены check.sh и две версии test-player.sh с ASan/UBSan без LSan, все три завершились с 0. Команды, SHA и сырые протоколы сохранены по ссылке. Изменений драйвера и новой сборки нет.

## 2026-12-28 12:37 +05 · RUN002 CP37-D TL15 · F · Live №114 передаётся на независимую приёмку

[№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533), попытка 1, исходники 1c27f76876d6bebe95b9ebdfbf89f17232224695. Дважды проверен распакованный ISO 323 813 376 байт, SHA-256 `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Одинаковые извлечённые файлы и отчёты. Материалы в experiments/run002/evidence/TL15-114. Физических испытаний нет. №113 остаётся на HOLD.

Основа 1172c366. Восстановлены шесть коммитов и деревья после смены среды. Linux x86-64, Python 3.12.16 и GCC 14.2.0. Два запуска bash offline/replay.sh на снимке BUILD и чистом клоне rc=0. Повтор model-inputs.sh ASan+UBSan без LSan, SHA-256 всех входов и 194 строк CSV совпали. Проверены 134 CTL и 54 strict. Прежний читатель требовал 121 тест TL06 вместо 123 с двумя новыми отказами. Ожидание исправлено, обе серии CI сверены. Проверки нативных инструкций адаптированы к компоновке 114. Старый ABI отклонён. Коммит записи и файлы через git log -1 --name-status --format=%H --grep=TL15-F.

## 2026-12-28 02:12 +05 · RUN002 CP37-D TL15 · E · завершены обе серии Host и сборка №114

Linux x86-64, GCC 14.2.0. Снимок 1c27f76876d6bebe95b9ebdfbf89f17232224695, дерево bdda828993f3d2db3789f4728d136109eed78899 чистое до и после проверки. [№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) завершён успешно, попытка 1. Источник, задания, команды и протоколы в evidence/TL15-E.

`bash experiments/run002/run-bcs0-host-tests.sh` повтор rc=0, `bash experiments/run002/run-host-tests.sh` rc=0, `bash cp35.sh` из TL15-E rc=0. ASan+UBSan без LSan, внешний GT, негативный контроль старого ABI и клиенты rc=0. Сверены сохранённые протоколы из tar.xz по RAW.sha256. Нативный job 161322363812 прошёл, параллельный необязательный job пропущен по конфигурации.

Основа `130a53a93b3f9443317934ea515898ed545fa790`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL15-E'`.

## 2026-12-28 02:04 +05 · RUN002 CP37-D TL15 · D · контроль потери READY, внешнего GDRST и ошибок при закрытии

На модели дополнительно проверены 19 запусков на эксперименте v2 от 87e605b и на 1c27f76876d6bebe95b9ebdfbf89f17232224695. Среди 18 отказов было 17 ложных успехов в v2. В TL15 все 18 отказов дают QUARANTINED, обычный случай сохраняет 2 раунда, 4 слова, 1 LOAD, verified=3 и возврат 7/7. Эти проверки пересекаются со штатной серией 134.

Linux x86-64, GCC 14.2.0, UBSan. `bash experiments/run002/evidence/TL15-D/replay.sh` rc=0, временные git archive, протоколы побайтно совпали. При адаптации стенда исправлено выпадение вызова ctl15::externalReset для новой версии модели, -Werror оставлен включённым. Контрольная сверка данных в check-independent.py rc=0. В комплекте RAW.sha256 для общего прогона ASan+UBSan и команды в README.

Основа `b01b8222eda9fb08728d07a55b637c1d738af922`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL15-D'`.

## 2026-12-28 02:00 +05 · RUN002 CP37-D TL15 · C · границы очереди MediaPlayer и контрольная точка сборки

На исходниках 1c27f76876d6bebe95b9ebdfbf89f17232224695 проходят 34/34 и 20/20 strict, 27/27 GT, CP35 и ASan+UBSan для общей модели с отдельной серией 134 RESET_CTL. Сборка [№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) запущена единожды. Готов отдельный эксперимент M7/M8 в experiments/run002/evidence/TL15-COMPONENTS. В Live он не входит. №113 HOLD.

Linux x86-64, GCC 14.2.0. `ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 bash experiments/run002/evidence/TL15-COMPONENTS/check.sh` и сравнение с host.log, `git apply --whitespace=error-all --check` дали rc=0. LSan недоступен под ptrace. В 28 561 случаях нижняя граница пропустила 1 620 событий и при отказе изменились 3 103 результата. Прототип устранил оба эффекта. Восемь буферов возвращены однократно. Первый параллельный BCS0 Host локально rc=1, cc1plus получил Killed, повтор после освобождения места на tmpfs на том же снимке. Проверки не отключались.

Основа `1c27f76876d6bebe95b9ebdfbf89f17232224695`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL15-C'`.

## 2026-12-28 01:52 +05 · RUN002 CP37-D TL15 · B · два раунда сброса, публикация и закрытие под контролем RESET_CTL

Интеграция для 46D4. Сохраняются первая ошибка CTL или GDRST и отдельная ошибка GT, в том числе при парке для кеша и перед снятием GT. Согласованы TL15, частные ABI v9/v8, проверки ELF, режимы чтения архивов TL13 и TL14. Исправлена потеря версии вместе со всей записью submission. См. experiments/run002/research/TL15-RESET.md. №113 остаётся на HOLD. Испытаний на ноутбуке нет.

Linux x86-64, GCC 14.2.0, Python 3.12.16. На промежуточной реализации обе серии из TL14-TL113 со strict прошли 34/34 и 20/20. Независимое ревью выявило повторное закрытие уже закрытого клиента, отсутствие явной причины при недоступном отображении и зависшем GDRST. Исправлено. На итоговых файлах блока модель flow.cpp с UBSan и TL15_CTL, TL14_OWNER107 и TL14_GT, test-reset-origin.py, test-route-tl14.py, session-version.py --strict и test-gt-origin.py прошли с rc=0. Повтор check-route.py с положительным TL15 и отказом при потере версии также rc=0. Неподвижный снимок для двух Host, CP35 и повторов — данный коммит.

Основа `b6e0c374e1d97b9230769b9d38cff1ef5f15e06e`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL15-B'`.

## 2026-12-28 01:40 +05 · RUN002 CP37-D TL15 · A · независимое воспроизведение HOLD на коде №113

Проверены 32/32 файла передачи TL15. Удалённая ветка и дерево e017e17a56094e123e4a74f8dfe9b254958c2793 совпали с приёмкой тимлида. Активных сборок нет. №113 остаётся на HOLD. На исходниках 87e605b обе исходные программы в режиме strict зафиксировали 40 ложных успехов на модели. На отдельных копиях первая проба дала 51/54, вторая 54/54. Все шесть протоколов и сводок побайтно совпали с передачей.

Linux x86-64, Python 3.12.16, GCC 14.2.0, UBSan. В experiments/run002/evidence/TL15-A приведены проверяемые хеши, альтернативные пробы и команды. check-reset.py / check-late.py strict дали rc=1/1, 0/1 и 0/0. Также на модели TL06 16/1 после удаления версии, origin и submission удалось получить старую положительную интерпретацию ROUTE_3. Исправление читателей в работе.

Основа `154789807fb8352ffdee9d8c55a5c0292b9ff5b7`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL15-A'`.

## 2026-12-28 01:27 +05 · RUN002 CP37-D · независимая приёмка TL14 · HOLD для Live №113

**№113 не загружать.** [Проверка тимлида, команды и результаты](experiments/run002/evidence/TL14-TL113/README.md). На исходниках 87e605b28c70a213e09511fd8c963a53cd8a0220 подтверждён ISO 84c04493202a714cc9add8dfff1a363f8d0b64f630c6a8447a772b863a5e692f. Проверенный HEAD 8b1cf1017a31a8e3ea4c12e04d78bb45555a1040. Последнее физическое наблюдение — №107, остановка capture.csb до LOAD.

Linux x86-64, GCC 14.2.0. Манифест 272/272, verify.sh с восстановленным архивом Actions, CP35, 194 строки ASan/UBSan и перепроверка GT — rc=0. В отдельных check-reset.py strict и check-late.py strict на коде №113 оба rc=1. Из 41 отрицательного сценария RESET_CTL получено 40 ложных успехов на модели. Все 13 положительных контролей прошли. На изолированной второй пробе обе команды дали rc=0, 54/54. Код рабочего драйвера не изменён.

Следующий этап TL15 — закрепить проверку RESET_CTL в рабочем пути до отправки и до закрытия, сохранять первое отклонение отдельно от GT, согласовать отчёты и независимо проверить новый ISO. Аппаратное исполнение Copy и Fill и полный возврат на Chuwi остаются открытыми.

## 2026-12-28 00:56 +05 · RUN002 CP37-D TL14 · F16 · Live №113 готов к независимой проверке, физического допуска нет

[№113, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884) прошёл весь программный конвейер. [Исходники](https://github.com/Cadiocto/Haiku-GPU/commit/87e605b28c70a213e09511fd8c963a53cd8a0220) 87e605b28c70a213e09511fd8c963a53cd8a0220, дерево dd466d4993305d5c5f09ab280edc3ac771fa6011. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884/artifacts/17997440410) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884/artifacts/17996388271) скачаны, сверены с GitHub и повторно разобраны. ISO 323 813 376 байт, SHA-256 `84c04493202a714cc9add8dfff1a363f8d0b64f630c6a8447a772b863a5e692f`. Образ автоматически запускает упражнение BCS0. №111 исключён. Нового физического результата нет.

Runner Linux, две серии Host, CP35, подготовка, Jam, проверка 9 ELF, сравнение RC2, EFI/ESP, HPKG и выпуск ISO завершились успешно. Локально Linux x86-64, Python 3 и GNU binutils. Проверки в experiments/run002/evidence/TL14-113, повтор bash ../TL14-F13/offline/replay.sh REPO DIR OUT на отдельном чистом клоне и сравнение cmp, diff -qr с rc=0. 105 хешей в ведомости сверены. Ядро и девять нативных файлов извлечены из образа. Платформа v8, профиль v7, дисплей v7. Обе стороны телеметрии имеют один SHA. Границы проверки статические. Отрицательные тесты в памяти анализатора отклонили 260 изменений CSB, 102 GT, 94 публикации и 211 данных и завершения. Никакой установки, QEMU, физической загрузки или аппаратного подтверждения.

Основа `ee03b400af9e508903fad588deaa8011cb88fafd`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F16'`.

## 2026-12-28 00:47 +05 · RUN002 CP37-D TL14 · F15 · проверка нативного пути парного результата

К анализаторам в experiments/run002/evidence/TL14-F13 добавлен pixels.py. Два участка по 1 984 байта с зазором 96 байт проверяются раздельно. В ELF №112 прослежены ветви ошибки данных, служебной страницы, подтверждения CSB, HWSP и двух слов результата. Проверены отказы при вызовах парковки и возврата GGTT. Для непустых указателей проверяются места вызовов и отрицательные ответы. Динамическая цель косвенного перехода не устанавливается статически. Отдельно исправлена устаревшая ссылка на v7 в комментарии BcsDeviceState.h. Заголовок ABI для №113 уже содержит v8. Сравнение препроцессированных файлов с 87e605b показало побайтовое равенство.

Linux x86-64, GNU objdump, Python. python3 -B offline/pixels.py READERS INPUT/native и повтор по рецепту из README.md дали rc=0 и одинаковый вывод. Контрольные 211 одиночных удалений инструкций отклонены, подмена макетом Linux отвергнута. Проверены манифест и diff. Для заголовка c++ -E -P -x c++ и cmp дали rc=0. Текущую сборку не прерывать и не заменять.

Основа `1e9ef84088a0192f9d36127e7129f8af4379537e`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F15'`.

## 2026-12-28 00:39 +05 · RUN002 CP37-D TL14 · F14 · квалификация на дереве №113 и проверка анализаторов

На изолированной копии [исходников №113](https://github.com/Cadiocto/Haiku-GPU/commit/87e605b28c70a213e09511fd8c963a53cd8a0220) повторены шесть серий Linux. Первичные данные, таблица 194 строк с повторами между сериями и сценарии воспроизведения находятся в experiments/run002/evidence/TL14-F13. В 23 инъекциях GT сохраняется первый отказ. При ошибке после возврата 3 или 7 PTE счётчик модели отличает записи от подтверждённого возврата всего набора. Общий успех отвергнут также при позднем сбое с verified=3. Ни целевые модули, ни образ не запускались.

Команды из каталога offline — bash model-inputs.sh OUT из корня чистых исходников с полным путём к скрипту, python3 -B audit-model.py OUT, bash fixture-test.sh REPO DIR. Все rc=0 на Linux x86-64 с GCC 14.2. Серии flow с ASan+UBSan, ASAN_OPTIONS=detect_leaks=0:halt_on_error=1 из-за ptrace, без проверки утечек. Строгая версия прошла 124 проверки потерь и смешения. Сверены входы GT и TL14 с F10. На исходных ELF №112 разбор 260 участков CSB, 102 GT и 94 охраняемых записей отверг все соответствующие единичные удаления инструкций в памяти анализатора. Макет Linux отдельно 189/73/94. Для проверок ABI на ELF №112 отклонены 36 изменений идентификаторов. Проверены манифест и diff.

Основа `87e605b28c70a213e09511fd8c963a53cd8a0220`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F14'`.

## 2026-12-28 00:32 +05 · RUN002 CP37-D TL14 · F13 · исправлена проверка ELF после №112

[№112](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986) от 41655ae20762d4f0bcc094f86acceb682d19b365 прошёл Host, CP35, подготовку и нативную компиляцию. Stage 5 rc=2, ISO не выпущен. В загруженном [артефакте](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986/artifacts/17996100944) SHA-256 d3bff747a0b16640295933c0be058f4318889745eafc61d27c09386be463e081 правильные v8 платформы и v7 профиля. Проверка стека и её модель всё ещё требовали v7/v6. В F13 изменены только тесты и журналы. Проверяем каждый маркер до NUL, включая повторные, в провайдере и обоих потребителях. Host сравнивает независимые ожидания с двумя заголовками поставки.

Linux x86_64. Распаковать native/ из diagnostics №112. python3 -B tests/run002_native_stack.py native на 41655ae повторяет «provider: missing or mixed private ABI» rc=2, на исправленном дереве rc=0, open→probe 4648, discover с вызываемыми функциями 3232 байта в статической модели. Старые ELF №111 по-прежнему отвергнуты rc=2. python3 -B tests/run002_native_stack_test.py 13/13 rc=0. Включены пробы предыдущих, смешанных и оборванных версий. Ограничения стека и проверки исполняемого кода сохранены. git diff --check rc=0.

Основа `b35e1b923dbf8af79fb184a7448450c4abff49bc`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F13'`.

## 2026-12-28 00:21 +05 · RUN002 CP37-D TL14 · F12 · закрыт повтор двух прерванных регрессий F8

На неизменяемом 13a6516df22dddd41b67fc731779b8ef2272717e оба полных прогона и CP35 завершены с кодом 0. Повторно сверены 30 хешей и чистота рабочей копии. Оба прогона дали побайтово одинаковые TL12_CAPTURE (32), TL12_RETURN (624), TL11_SUBMIT (812). При отдельном разборе этих 1 468 сессий на исправленном 41655ae разобраны 1 448 отрицательных исходов и отвергнуты все 20 попыток подтвердить успех по одному журналу ядра. Это данные Linux, а не физические измерения.

Команды из корня снимка — bash experiments/run002/run-bcs0-host-tests.sh, bash experiments/run002/run-host-tests.sh и bash verification/cp35.sh из исходного задания, GCC 14.2 UBSan. Манифест, точное время, коды возврата, сжатые журналы, сырые сессии, отдельный recheck-refusals.py и рецепт получения дерева из Git включены в experiments/run002/evidence/TL14-F8-REPLAY. Сборка дерева по этому рецепту и сверка recheck-refusals.log повторены с rc=0.

Основа `463250d7be1746e7f3fd5e5091a273448b75bb9d`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F12'`.

## 2026-12-28 00:08 +05 · RUN002 CP37-D TL14 · F11 · подготовка проверки нативных инструкций GT для №112

Исходный коммит 41655ae20762d4f0bcc094f86acceb682d19b365, дерево 0b6147b6257ab66cc3cc44992f083b8d7475a71e, [GitHub Actions №112](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986), попытка 1. В [протоколе F10](https://github.com/Cadiocto/Haiku-GPU/tree/fix/intel-extreme-n150/experiments/run002/evidence/TL14-F10) сохранены независимые 27 и расширенные 23 сценария GT, проверка повреждённых сообщений, строгая привязка версий, проверка пар возврата и первый вариант проверки дизассемблера. Изменений сборочного дерева относительно №112 нет, сохраняются только доказательства и журналы.

Linux host rc=0 на фиксированном 41655ae для tests/run002-probe-stack/test-route-tl10.py, test-route-tl14.py, session-version.py --strict и check-route.py, tests/run002_bcs0_contract.py, tests/run002_probe_stack_contract.py, tests/run002-vtd-native/check-capture-refs.py (26 сценариев захвата). Повтор первой проверки 27 инъекций на F10 дал прежние четыре исправленных исхода при 23 неизменённых. В Linux DSO, отдельно от нативной сборки, gt14.py --fixture проверил инструкции чтения CEC4, сохранения значения, обе маски этапов и порядок закрытия с 73 отрицательными контролями. Проверки stores и CSB на макете выявили все 94 и 189 удалений соответственно. Старый нативный №105 отклонён по ABI, rc=0 негативного контроля. Исторический №111 не является кандидатом.

Основа `41655ae20762d4f0bcc094f86acceb682d19b365`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F11'`.

## 2026-12-28 00:01 +05 · RUN002 CP37-D TL14 · F10 · проверка пары и границы возврата после перехода в Execlists

Две новые инъекции GT воспроизвели разные потери диагностики до первой PTE. При снятии STOP реальный отчёт модели leg_exec и activate.stop отвергался клиентом (ioctl submission EIO). Сразу после снятия STOP ещё использовалась фаза Capture, хотя уже действовал новый образ. Теперь оба случая дают 09, admission, gt_fault и удержание с нулём SQ, PTE и LOAD. Условия для activate.stop включают подтверждённый режим и отсутствие изменений GGTT. После последнего подтверждения GGTT фаза меняется на 17 до вызова returnHeld. В C++, shell и Python усилена связь масок каждой операции с результатами, состоянием DMA и подтверждением возврата. Сохранены допустимые CleanupPending, ошибка итоговой проверки экрана и поздний отказ владельца. Подробности в experiments/run002/research/TL14-GT.md.

Linux GCC 14.2, UBSan и Python. Системы контроля до правки приняли подмену GT-фазы или маски в отказе. После исправления TL14_GT=1 TL13_OWNER105=1 в модели flow, затем test-gt-origin.py с моделью owner107 и GT дали rc=0, 23 сценария, 17 принятых, 137 отклонённых. test-route-tl12.py дал rc=0, 72 пары. В TL14 прошли 75, обе версии session-version.py --strict и 27 независимых инъекций с compare.py, rc=0. CP35 на снимке восстановления дал rc=0. В experiments/run002/evidence/TL14-GT/reproduce-unpaired.sh воспроизводится несовместимость двух производителей и двух сборщиков. При контрольном сравнении 1 блока TL11 и 32 блоков TL12 единственным отличием был gt. В исходных двух обрывах уцелели трассировки Python без полного потока сырых сообщений. Механизм воспроизведён, все прежние байты установить нельзя. Для итоговой CI использовать один и тот же SHA для обеих сторон.

Основа `1e00dbe6d15e583518b6289ac02b01205cd0f4e9`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F10'`.

## 2026-12-27 23:49 +05 · RUN002 CP37-D TL14 · F9 · сохранение всех 30 файлов F8 Recovery и контроля общего GT

Снимок на 5cd9f73a9e82338bdfeec57f44d892e739aa0559 до обновления четырёх журналов даёт дерево 13a6516df22dddd41b67fc731779b8ef2272717e. Сверены 31 запись манифеста и все 30 файлов, патч повторно не применялся. Дополнение GT читает 0xCEC4 с UC-страницы без записи. Сохраняет первую ошибку, недоступное чтение или последний чистый отсчёт. Охвачены park, оба цикла сброса, CSB 0 → 1/2, запись SQ, LOAD, результат и возврат вплоть до снятия GT forcewake. Частные версии platform v8 и profile v7. Общий fault не даёт атрибуции движку. Защита памяти, VT-d, SMAP, GGTT v4, GOP и RC2 сохранены.

Linux GCC 14.2 UBSan. На неизменяемом снимке python3 -B experiments/run002/evidence/TL14-GT/check-f6.py strict и compare.py относительно before.log дали rc=0 на всех 27, в четырёх случаях ложный PASS устранён. Отдельная модель TL14_GT с 21 случаем, включая последнюю проверку питания, прошла. В двух старых прогонах bcs5 и full3 rc=1 при разборе TL12_CAPTURE и TL11. При смене схемы уже собранный производитель передавал пять полей n150_origin, новый shell требует шесть с gt. ROUTE становился неполным, затем Python отклонял непарную метку. Независимая матрица двух версий TL11/12/14 повторила шесть несовместимых сочетаний, шесть согласованных прошли. Критерий не отключался.

Основа `5cd9f73a9e82338bdfeec57f44d892e739aa0559`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F9'`.

## 2026-12-27 23:21 +05 · RUN002 CP37-D TL14 · F8 · повтор четырёх ложных подтверждений GT на №111

Для d479074ee9439469f09ce30fb48ed97929cf979d (№111) подтверждены все четыре ложных HARDWARE_PASSED в модели. Во всех четырёх случаях код записывал verified=3 и возвращал семь PTE. На демонстрационном diff в отдельной копии reset_gt прерван между сбросами, switch_gt до SQ, gt_fault и gt_unreadable после единственного LOAD без возврата. Остальные 23 результата неизменны. Материалы и команды в experiments/run002/evidence/TL14-GT. Текущую сборку не прерывали.

Linux x86_64, GCC 14.2 C++17 UBSan, python3 -B check-f6.py observe и strict, compare.py rc=0. Полный вывод обоих прогонов совпал побайтно с журналами дополнения тимлида. Архив Qwen проверен отдельно, его RESET_TO_11 не применялся. Исходная серия TL12_RETURN на F6 также завершилась с rc=0 (624 сеанса, 60 пар, 72 комбинации).

Основа `573411573fe1a6077a7b7c5bb1b43f016e77faa6`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F8'`.

## 2026-12-27 23:06 +05 · RUN002 CP37-D TL14 · F7 · проверка вывода RCS через очередь рабочего стола

В изолированной программе n150-surface-check тестовые пиксели четырёх вариантов RCS проходят через проверку последовательности, nonce, видимости и выхода из контекста. Добавлено сравнение источника и всей поверхности 1200×1920 с отдельным эталоном при 90° и 270°, проверка билета и запрет вложенного завершения NV12/P010. Проверка ELF ищет вызовы обеих функций. Для будущей изолированной сборки включена обязательная проверка SURFACE_HOST в Linux. Путь Live не изменялся.

bash experiments/run002/integration/check-host.sh сначала rc=1 при передаче неподдерживаемой геометрии 48×40. По независимому ревью и проверке N150ScreenDamage.cpp эта геометрия оставлена отрицательным контролем. После перехода положительных случаев на реальную геометрию обе сборки GCC UBSan (SIMD, scalar) и 11 объектов rc=0. В [№110](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52148963039) подтверждён прежний SIGABRT test-return-wire.cpp:89, устранённый в F6. [№111](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52149221253) начался после №110.

Основа `d479074ee9439469f09ce30fb48ed97929cf979d`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F7 exercise'`.

## 2026-12-27 23:01 +05 · RUN002 CP37-D TL14 · F6 · раздельная проверка отзыва до и после первой записи

[№109](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52148537188) на 817fe73 прошёл контроль MMIO и серию TL14. Затем test-return-wire.cpp:89 ожидал Owner исключительно до изменения состояния. Трасса с отзывом перед вторым GDRST имеет право на LegacyIssued с карантином. Это уже предусмотрено в производителе, ABI и обоих получателях. Тест исправлен и теперь отдельно отвергает потерю карантина при LegacyIssued для шести причин, включая Owner и Clock. Изменены только тест и журналы.

Падение wire (SIGABRT, Python rc=1) воспроизведено на Linux x86_64. python3 -B tests/run002-probe-stack/test-route-tl12.py после исправления rc=0, 72 пары возврата, самая длинная запись 254 байта. Исправление проверено по NativeCopySession::diagnostic и n150_valid_submission. Производственная сборка F5 стартовала до разбора журнала отказа и не содержит нового теста. Проверка считывателей на макете ELF Linux дала 93 изменения инструкций для отправки и 180 для локального сброса и CSB, все отклонены. Макет не принят как нативный файл.

Основа `107b8302dd07ece1410558a897da6b7da1b69513`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F6 distinguish'`.

## 2026-12-27 22:59 +05 · RUN002 CP37-D TL14 · F5 · обязательная версия при отправке и непрерывность REQUEST

Повторная независимая проверка на fd93f7f обнаружила две ложные положительные классификации. Новая проверка отклоняет CTL1=2 → CTL2=3 после фазы 5. На самой фазе 5 это допустимая улика отказа. Для Execlists с попыткой LOAD одновременная потеря обеих клиентских меток и n150_origin теперь означает неполный отчёт. Для заведомо исторических сеансов оставлен явный параметр --historical-tl13. Shell и Python согласованы. Тесты расширены для холодного и уже активного режима.

На Linux x86_64 с TL06_VA_ONLY=1 (16 1) и TL14_OWNER107=1 TL13_OWNER105=1 (7 0) до правок получены shell complete и Python HARDWARE_PASSED на обеих повреждённых копиях модели. После правок оба отказа воспроизведены и исторический контроль принят. python3 -B tests/run002-probe-stack/test-route-tl14.py owner107.log rc=0, 75 сеансов. test-route-tl07.py и test-route-tl10.py с va.log и cold.log rc=0, включая 20 корректных и 25 противоречивых scan4. sh -n и git diff --check rc=0. В [№109](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52148537188) этих правок ещё нет. Новая сборка использует общую последовательную очередь n150-build.

Основа `817fe73ba683bcf94746480173600fad108d9503`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F5 reject'`.

## 2026-12-27 22:56 +05 · RUN002 CP37-D TL14 · F4 · подтверждение EQ-invalid в тесте MMIO

[Запуск №108](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52148170199) для fd93f7fd3f90aa1b0f8d7312143b135dcb13e2a0 завершился до нативной сборки на tests/run002_native_mmio.cpp:725, rc=134. Воспроизведено локально в BCS0 Host. Отдельная модель MMIO ошибочно ожидала успешной регистрации завершения при EL_STATUS=0. Теперь проверяется отказ при 8 и 0, отказ при EIR с EQ-invalid и успех только после снятия EIR при EQ-invalid. Производственный код неизменён.

Повторена сборка теста строками 48–51 experiments/run002/run-bcs0-host-tests.sh на Linux GCC -O2 UBSan, rc=0. Интегрированная серия F3 на Linux GCC UBSan (локальная быстрая сборка -O0 из тех же единиц трансляции) прошла 75 сеансов, 12 положительных, 5 полных отмен, 51 удержание, 28 повреждённых отчётов CSB и проверки park. Обе версии session-version.py --strict rc=0. Khronos EGL aa39a347 и GL 6af574a1, SHA всех пяти заголовков проверены, команды из rcs/test-egl-reference.sh после извлечения заголовков rc=0. Mesa 25.0.7 llvmpipe EGL 1.5 GL 4.5, 64 чтения, 192 отрицательные проверки, аппаратный RCS не запускался.

Основа `fd93f7fd3f90aa1b0f8d7312143b135dcb13e2a0`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F4 require'`.

## 2026-12-27 22:53 +05 · RUN002 CP37-D TL14 · F3 · локальный BCS0 reset, своя CSB и привязка телеметрии

Девять файлов F из recovery восстановлены один раз и доработаны. До своих PTE только на холодном BCS0 допускается два подтверждённых GDRST=4 в одной процедуре READY. Проверяются питание, отзыв прав, соседние движки, повторное появление запроса, часы, прежние или целиком сброшенные объекты. Снимок прошивки хранится отдельно. Свой курсор 0, два события 1/2, независимые Copy и Fill в одном LOAD и контроль при STOP. Проверка маски событий предшествует PTE. При выпуске в ядро и CLI встраивается Git SHA. Потеря телеметрии не разрешает переход к исторической версии. Обоснование и ссылки в experiments/run002/research/TL14-CSB.md. В отдельном патче MediaPlayer устранена выдача кадра при откате времени между двумя измерениями.

Linux amd64, GCC UBSan. На восстановленном F verification/session-version.py --strict давал rc=1 для потери обеих строк 0x0707. После исправления rc=0 на всех девяти мутациях и на 124 дополнительных. Предварительная серия 70 сеансов и отдельные проверки park прошли. В первых полных Host rc=134 по старой модели без EQ-invalid. Добавлено ожидание при временном EL_STATUS=0, bash tests/run002-policy-pair/check.sh rc=0, 19/19, 24/24, 32/32. Контрольные 7 случаев новой реализации прошли с UBSan, включая отзыв между циклами и повторное появление REQUEST. python3 -B tests/run002_bcs0_contract.py и bash "$KIT/verification/cp35.sh" rc=0. Воспроизведение MediaPlayer rc=134. ASAN_OPTIONS=detect_leaks=0 bash experiments/run002/media/test-player.sh "$OS" rc=0, шесть SHA проверены, LSan недоступен под ptrace. Независимые замечания учтены в общих сроках, контроле владения, SQ, START, масках и откате часов. Полный цикл запускается push в n150-offline-pipeline.yml.

Основа `3cf3aac340bf0b1797e7b2cdac5282d7cf432ef7`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F3 implement'`.

## 2026-12-27 22:45 +05 · RUN002 CP37-D TL14 · F2 · синхронизация видео и проверка прокрутки

Закрыты два воспроизведённых дефекта. Повторный вход в completeFenced больше не публикует кадр до завершения внешнего наблюдения. При обратном ходе часов во время преобразования в пределах окна показа кадр остаётся в очереди. Добавлено сравнение полных буферов 1920×1200 после FillRect, CopyRect, clipping и прокрутки с областью курсора при 90° и 270°.

Linux amd64 GCC, тесты run002_linear_surface и run002_media на исходной реализации дали rc=134 при новых проверках. После исправления g++ -std=c++17 -O1 -fsanitize=address,undefined -no-pie -fno-sanitize-recover=all -Itests/run002-mock -Iexperiments/run002 для каждого tests/run002_{linear_surface,media}.cpp, оба rc=0 с ASAN_OPTIONS=detect_leaks=0. LSan недоступен под ptrace. bash tests/run002-tiled/check.sh прошёл до последней проверки. При повороте 90° измерены p50/p95 8544/17674 мкс, при 270° 8297/19608 мкс в нагруженной среде Linux. 40 кадров и один потерянный ответ на каждый угол, сравнение всего буфера. Время эмуляции не предсказывает частоту физической панели.

Основа `481eae1acc7209785d3803dff1de1c5e7a8cbe7d`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F2 guard'`.

## 2026-12-27 22:14 +05 · RUN002 CP37-D TL14 · F1 · возврат к прерванной разработке

Восстановлены 372 коммита до 41d36716 и девять файлов F. Сохранённый патч в evidence/TL14-RESUME остаётся эталоном. На соседнем 46D1 [Execution004 и 005](https://github.com/chevydan6/renkuos-native-alder-lake-n/blob/9fc9d65eaf65a80269180189d299a726644b8571/NATIVE_GPU_HANDOFF.md#L577-L588) дали записи HWSP в слотах 1 и 2. Требуется согласовать их с начальной позицией 0. Физических результатов TL14 на 46D4 нет.

Linux amd64, GCC 14.2 UBSan. Проверены 67/67 SHA256SUMS, git fsck, restore.sh --apply 9/9, дерево 5eeb7b9f87936a3b582d693459901d57167b93d9. TL14_SAVE_LOG и bash verification/replay-62.sh, cmp с results/model/TL14 rc=0. python3 -B verification/session-version.py results/model/TL14 --strict rc=1 именно для 0x0707 missing-both. Из GitHub повторно скачан артефакт 17988191470, SHA-256 7f4f6aec3793dbc849af4089281f1255642a8d3dcf230fd21f73f84f305c7fd9. bash support/offline/replay.sh --components-only с путями по инструкции rc=0, test-symbols.py rc=0. До завершения проверки черновой reset в текущий коммит не включён.

Основа `41d36716ff8a6cbc063bca2bee049ffd6bcb2131`. SHA и файлы этой записи через `git log -1 --name-status --format=%H --fixed-strings --grep='TL14-F1 replay'`.

## 2026-12-27 21:54 +05 · RUN002 CP37-D TL14 · передача F-WIP после остановки чата

[Восстановление и результаты TL](experiments/run002/evidence/TL14-RESUME/README.md). База E `2a0cb0f941d619bf3a2eed05dbf60aec702e6ffe`. [Компоненты №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52137622452) успешно собраны на D. Новый Live TL14 не выпущен. При модельной потере обоих расширений у 0x0707 нужен отдельный признак ожидаемой версии. Физический результат №107 остаётся FAILED до смены режима.

Тимлид перенёс черновик с исходного дерева по git diff --binary --full-index HEAD. Проверил на копии E через git apply --index, git diff --cached --check и сравнение девяти файлов. Linux, replay-62.sh rc=0, cmp rc=0, session-version.py --strict rc=1, отдельный replay.sh --components-only rc=0. Устранено смешение download и вложенной лямбды в проверке ELF. Изменения драйвера сохранены только в архиве.

## 2026-12-27 21:36 +05 · RUN002 CP37-D TL14 · E · исправлен захват CSB №107, проверены рабочий курсор и возврат

Исходные 0x7007 сохранены, добавлены остановленная инициализация собственного CSB и повторное подтверждение HWSP перед публикацией. Исправлена обработка частично видимого события, разделены отказ инициализации, потеря прав, времени и привязки. Строгий возврат временных ресурсов с резидентным владельцем. Диагностика v14 в ROUTE и syslog. Внутреннее ревью обнаружило недопустимое сочетание binding и activate.engine при пяти поздних отказах, а также несовпадение metadata в модели. Исправлены оба дефекта. Подтверждены 253 записи metadata в окне 30. Позиции и подтверждения после захвата моделируются.

Локально g++ -O1 -fsanitize=undefined, TL13_OWNER105=1 TL14_OWNER107=1 с производственными исходниками по tests/run002-vtd-native/check.sh, затем python3 -B tests/run002-probe-stack/test-route-tl14.py с журналом. rc=0, 49 случаев, 12 положительных, 5 отмен, 28 удержаний, 10 после первой записи CSB, отвергнуто 28 повреждённых отчётов. Отдельно tests/run002_csb.cpp и python3 -B tests/run002_bcs0_contract.py rc=0. Продолжается квалификация. Следующий шаг — сверка требований сброса до смены режима, проверка ограниченного сброса BCS0 и всех тайм-аутов. Изолированная сборка компонентов №10 идёт на 85d9fb0. Образ пока не выпущен.

Проверенная основа `85d9fb05033a3eac6c7affdb2fb9611f76644d0f`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-E split' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

Изменены четыре журнала и `experiments/run002/BcsCsb.h`, `experiments/run002/BcsPollingBinding.cpp`, `experiments/run002/BcsPollingBinding.h`, `experiments/run002/kernel/ADMISSION-46D4.md`, `experiments/run002/kernel/BcsDeviceState.h`, `experiments/run002/kernel/CandidateBootExercise.cpp`, `experiments/run002/kernel/NativeCopyController.cpp`, `experiments/run002/kernel/NativeCopyController.h`, `experiments/run002/kernel/NativeCopySession.h`, `experiments/run002/kernel/NativeEnginePark.cpp`, `experiments/run002/kernel/NativeGpuMmio.cpp`, `experiments/run002/kernel/NativeGpuMmio.h`, `experiments/run002/kernel/classify-candidate.py`, `experiments/run002/kernel/live-capture-bcs0.sh`, `experiments/run002/owner/CandidateBootResult.h`, `experiments/run002/research/TL14-CSB.md`, `tests/run002-probe-stack/test-cold-tl13.py`, `tests/run002-probe-stack/test-route-tl14.py`, `tests/run002-vtd-native/check.sh`, `tests/run002-vtd-native/flow.cpp`, `tests/run002-vtd-native/tl11-submission.inc`, `tests/run002-vtd-native/tl12-return.inc`, `tests/run002_csb.cpp`.

## 2026-12-27 21:27 +05 · RUN002 CP37-D TL14 · D · сборка изолированных нативных компонентов

Для сборки с MediaPlayer проверять также импорт av_buffer_create из целевого n150-va-worker.so. Проверены python3 -B experiments/run002/integration/verify-media.py --help и список импортов worker.o (rc=0), в предыдущих нативных библиотеках экспорт присутствует. Изменения B и C переданы в последовательный workflow компонентов. Контроль M1 и квалификация Live идут отдельно.

Проверенная основа `04ff906da08d053173a00555a19bf6de4fdfaa60`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-D require' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

Изменены четыре журнала и `experiments/run002/integration/verify-media.py`.

## 2026-12-27 21:27 +05 · RUN002 CP37-D TL14 · C · RCS и прямая передача VA в очередь

Исправлен повторный вход при RELEASE в RCS ReferenceUpload. Для полного кадра NV12/P010 с подходящими шагами FFmpeg получает свободный буфер проигрывателя напрямую. Устранена одна промежуточная копия CPU. Сохранены запасной путь, синхронизация, откат PTS и запрет повтора при потере подтверждения.

Повторены bash tests/run002-buffer-lab/check.sh, 7 вложенных вызовов, 504 отзыва, 92 удержания, rc=0. Тесты VA и NativeVaWorker с заголовками FFmpeg 6.1.5 скомпилированы, совпали 24 импорта. bash experiments/run002/media/test-va-vld.sh с libva 2.22, 153 проверки, rc=0. Linux FFmpeg 7.1.6 с адаптированным фиксированным пулом и синтетическим VA, ASan/UBSan без LSan, 112 прямых передач, 105 выведенных кадров и 7 преднамеренных опозданий, rc=0. Отдельная проверка llvmpipe 64/64 у разработчика блока. Физических результатов Iris и iHD нет. Далее сверка импортов и изолированная сборка компонентов.

Проверенная основа `38c2c1c2267f3d6aa818b8e85d23b15e8300ccbe`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-C avoid' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

Изменены четыре журнала и `experiments/run002/media/Run002CopySurface.h`, `experiments/run002/media/Run002VaPlayback.h`, `experiments/run002/media/SURFACE-QUEUE.md`, `experiments/run002/rcs/LIFECYCLE.md`, `experiments/run002/rcs/RcsReferenceUpload.h`, `tests/run002-buffer-lab/rcs-upload.cpp`, `tests/run002_va_playback.cpp`, `tests/run002_va_streams.cpp`.

## 2026-12-27 21:26 +05 · RUN002 CP37-D TL14 · B · M2 и M3, прокрутка и публикация повёрнутого кадра

Для непрозрачной прокрутки одного bitmap изменён порядок обхода плиток по обеим осям. При потере подтверждения приватной операции CPU продолжает с текущей плитки без повтора. Для несовместимых шагов и смещённых наложений остаётся снимок источника. Короткие записи в WC теперь также заканчиваются барьером до подтверждения выдачи кадра. Один барьер на пакет непересекающихся областей.

Локально повторены bash tests/run002-tiled/check.sh и python3 -B tests/run002_app_server_adapter.py, rc=0. GCC UBSan, 81 сдвиг, 441 потеря подтверждения, 1962 модельных отправки, проверка padding, поворотов 90/270 и порядка записей. В одном тесте 40 кадров в RAM p50/p95 214/3483 мкс. Под нагрузкой двух потоков задержки выше бюджета, это не замер панели. Дополнительно ASan без LSan, старый код обнаружен обоими тестами. Рабочий RC2 не менялся. Далее отдельная сборка компонентов и проверка M1.

Проверенная основа `d7e8d448f2597316f14f082c19a0123d80f891e2`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-B scroll' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

Изменены четыре журнала и `experiments/run002/app_server/N150ScreenDamage.cpp`, `experiments/run002/app_server/N150TiledRenderer.cpp`, `experiments/run002/app_server/TILED-RENDERER.md`, `tests/run002-tiled/check.sh`, `tests/run002-tiled/front-order.cpp`, `tests/run002-tiled/renderer.cpp`.

## 2026-12-27 21:21 +05 · RUN002 CP37-D TL14 · A · отказ №107 воспроизведён

На f777182339ceba76d58944814a0417a4d15b6550 из чистого каталога запущен python3 -B с абсолютным путём к experiments/run002/evidence/TL13-TL107/replay-owner107.py из актуальной ветки. rc=0, g++ UBSan. Значения 7007 и 0007 отклонены и на захвате, и в отдельной проверке bind. Для 0707 дошли до отзыва разрешения. Повтор матрицы по README.md в том же каталоге, rc=0, 96 положительных и 24 удержания без LOAD. SHA-256 additional.log 0ac363dd065e88b17492783f1c7778e18688c5c6e94cfc4fe360a6796d38991f.

Физически на №107 произошёл только отказ захвата, повтор не нужен. Следующий шаг — отделить исходное наблюдение от установки и проверки собственного CSB на остановленном движке. Сохранить строгий отказ для чужой активной очереди.

Проверенная основа `96ec1ba15c7eedfead710d63216231f111cdce74`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-A reproduce' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

Изменены четыре журнала и `experiments/run002/evidence/TL14/replay107.log`.

## 2026-12-27 21:04 +05 · RUN002 CP37-D · испытание №107 завершено · M1 FAILED до перехода из Legacy

На Chuwi N150 драйвер впервые после №105 подтвердил ggtt=leased в окне 30 и освободил резерв. Проверка capture.csb отклонила 0x7007 до переключения режима. Записей PTE, временного DMA и LOAD не было. Cleanup OK, изображение совпало. Допуск №107 использован.

[Обезличенный результат и приоритет TL14](experiments/run002/evidence/TL13-OWNER107.md). Проверен HEAD `4debdce6668f6e964710ddcbf9b37c26da1bc4a8`. Linux, два разбора rc=0, отдельное воспроизведение захвата и привязки на моделях rc=0. Изменены четыре журнала, добавлены свидетельство и сценарий. Следующий шаг — проверить формат и жизненный цикл CSB на 46D4.

## 2026-12-27 20:47 +05 · RUN002 CP37-D · TL13 · Live №107 · GO на одну диагностическую загрузку владельцем

Chuwi N150, только автоматическое упражнение BCS0, Live USB без установки и повторов. SHA-256 ISO `ffea62f1776dcf78ce17def33ab5ae309adf9eddd197de98e21bf1e99c89f1a1`. Исходники `f777182339ceba76d58944814a0417a4d15b6550`. №106 HOLD. После перехода BCS0 остаётся в Execlists до выключения. Физическая приёмка №107 ожидает EARLY, RUN002, ROUTE и syslog владельца.

[Решение TL и воспроизведение](experiments/run002/evidence/TL13-TL107/README.md). Проверен HEAD `e6b6fa47e45157c6ed718e3d0fa4add8ec1e8764`. Linux, повтор архива rc=0, четыре серии TL13 совпали с образцами. Дополнительная модель CSB прошла 96 положительных и 24 отрицательных случая. Обновлены четыре журнала, добавлены заключение и два сценария воспроизведения. Драйвер и ISO не менялись.

## 2026-12-27 20:32 +05 · RUN002 CP37-D TL13 · Live №107 проверен дважды · кандидат M1 передан на независимую приёмку

**Кандидат к рассмотрению, физического допуска нет.** [Сборка №107](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52126885866) завершена rc=0 на `f777182339ceba76d58944814a0417a4d15b6550`. [Архив с Live ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52126885866/artifacts/17983449405) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52126885866/artifacts/17984810365). Файл RenkuOS-N150-BCS0-Live.iso, 323813376 байт, SHA-256 `ffea62f1776dcf78ce17def33ab5ae309adf9eddd197de98e21bf1e99c89f1a1`. Ранее собранный №106 остаётся на HOLD.

BCS0 Host, Full Host, CP35, staging, нативная сборка, RC2, ESP и HPKG прошли. На Linux x86-64 два запуска bash experiments/run002/evidence/TL13-REPLAY/offline/replay.sh с раздельными чистыми каталогами и исходными ZIP вернули 0. Повторно проверены 105 контрольных сумм. ISO и извлечённое дерево совпали байт в байт. Единственная разница отчётов — время выполнения 7 тестов. Проверены ELF, 772 позиции GGTT v4, маршрут Legacy → Execlists, повторная проверка прав и привязки перед записью. Отклонены 34 изменения пути, 9 подмен таблицы и 86 изменений проверок отправки. Проверены SHA диагностических и нативных файлов и все 16 разделов отчёта. Отдельная сборка компонентов [№9](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52121059206) не включена в минимальный Live.

Новые файлы, команды, результаты и ограничения находятся в experiments/run002/evidence/TL13-REPLAY/SECTIONS-RU.md и 107/{static,metadata,SHA256SUMS.txt}. Проверить из 107 командой sha256sum -c SHA256SUMS.txt. Этот коммит меняет только материалы приёмки и четыре журнала.

Подтверждённое физическое состояние прежнее — №105 BLOCKED до DMA, отправки и проверки. В №107 устранён безусловный отказ по Legacy для поддержанного начального состояния. Физические курсоры CSB, подтверждение режима, исполнение, результат Copy и Fill и время работы N150 не измерены. QEMU и физический запуск не проводились. Следующая точка — независимая техническая приёмка именно указанного образа. Загрузка запускает BCS0 автоматически. Решение о запуске и сама загрузка остаются за владельцем после допуска.

Проверенная основа `df0b296377328211d290655fd94b6bbc21b6a80e`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-M record' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/evidence/TL13-REPLAY/107/SHA256SUMS.txt`, `experiments/run002/evidence/TL13-REPLAY/107/metadata/artifacts.json`, `experiments/run002/evidence/TL13-REPLAY/107/metadata/component-artifacts.json`, `experiments/run002/evidence/TL13-REPLAY/107/metadata/component-jobs.json`, `experiments/run002/evidence/TL13-REPLAY/107/metadata/component-run.json`, `experiments/run002/evidence/TL13-REPLAY/107/metadata/jobs.json`, `experiments/run002/evidence/TL13-REPLAY/107/metadata/run.json`, `experiments/run002/evidence/TL13-REPLAY/107/metadata/values.json`, `experiments/run002/evidence/TL13-REPLAY/107/static/CLEAN-REPLAY.txt`, `experiments/run002/evidence/TL13-REPLAY/107/static/ISO.sha256`, `experiments/run002/evidence/TL13-REPLAY/107/static/RESULT.txt`, `experiments/run002/evidence/TL13-REPLAY/107/static/abi07.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/boot-edges.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/check-live-closure.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/check-loader.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/check-run.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/closure.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/component-closure.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/component-edges.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/component-elf.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/component-identity.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/identity.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/inspect-image.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/layout.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/linkage.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/literals.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/readers.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/route.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/seal.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/stores.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/switch-controls.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/test-verify-live-extra.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/test-verify-live-extra.repeat.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/verify-live-extra.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/verify-live.log`, `experiments/run002/evidence/TL13-REPLAY/107/static/verify-native.log`, `experiments/run002/evidence/TL13-REPLAY/SECTIONS-RU.md`.

## 2026-12-27 20:13 +05 · RUN002 CP37-D TL13 · Контрольные сеансы K и повторяемый разбор нативных ELF

Исходники [Live №107](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52126885866) зафиксированы в f777182339ceba76d58944814a0417a4d15b6550, дерево cb3be6fe9e07ca8bad08e32eaeb8c8aac2c7a07f. В момент записи runner ещё выполняет квалификацию. №106 на HOLD. Открыта проверка чистого артефакта от №107. Эта запись и программы статического анализа не меняют исходники сборки.

Локально rc=0 для CP35 с проверкой 221 входа и 5 файлов ревью, TL10 с новыми трассами 133/133, теста арифметики scan4 по 1743 наборам в sh и bash, 400 случаев возврата (80 штатных, 320 удержаний, отклонений 0) и всех 248 проверок ссылок на закреплённых исходниках. Повторно разобраны 91 случай и пять захватов отдельно. Проверены 14 независимых искажений поверх COLD/WAIT/CLOCK. Акты, сводка, SHA-256 исходных журналов и 96 строк синтетических данных с повторами между сериями находятся в experiments/run002/evidence/TL13-REPLAY/review. Это внутренняя самопроверка.

В TL13-REPLAY/offline записан повторяемый анализ образа и внешних компонентов. Проверка маршрута отклоняет №105, а проверка последнего разрешения перед записью отклоняет №106 (нет повторного live). На извлечённом из №106 дисплейном модуле сверена таблица из семи команд, девять перестановок отклонены. Для результата требуется проверка нативной компоновки нового образа и повторная распаковка без использования первого каталога.

Проверенная основа `f777182339ceba76d58944814a0417a4d15b6550`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-L archive' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/evidence/TL13-REPLAY/offline/README.md`, `experiments/run002/evidence/TL13-REPLAY/offline/adapt.py`, `experiments/run002/evidence/TL13-REPLAY/offline/audit-model.py`, `experiments/run002/evidence/TL13-REPLAY/offline/component-edges.py`, `experiments/run002/evidence/TL13-REPLAY/offline/fetch.sh`, `experiments/run002/evidence/TL13-REPLAY/offline/negative.sh`, `experiments/run002/evidence/TL13-REPLAY/offline/panel.py`, `experiments/run002/evidence/TL13-REPLAY/offline/prepare.py`, `experiments/run002/evidence/TL13-REPLAY/offline/replay.sh`, `experiments/run002/evidence/TL13-REPLAY/offline/route.py`, `experiments/run002/evidence/TL13-REPLAY/offline/screen-jump.py`, `experiments/run002/evidence/TL13-REPLAY/offline/stores.py`, `experiments/run002/evidence/TL13-REPLAY/offline/switch-controls.py`, `experiments/run002/evidence/TL13-REPLAY/review/106.txt`, `experiments/run002/evidence/TL13-REPLAY/review/boundaries.txt`, `experiments/run002/evidence/TL13-REPLAY/review/check-publish-k.md`, `experiments/run002/evidence/TL13-REPLAY/review/check-wire-k.md`, `experiments/run002/evidence/TL13-REPLAY/review/host.sha256`, `experiments/run002/evidence/TL13-REPLAY/review/host.txt`, `experiments/run002/evidence/TL13-REPLAY/review/model-cases.csv`, `experiments/run002/evidence/TL13-REPLAY/review/review-final-native.md`, `experiments/run002/evidence/TL13-REPLAY/review/review-final-wire.md`.

## 2026-12-27 20:01 +05 · RUN002 CP37-D TL13 · BCS0 · №106 HOLD · повторный контроль GGTT и VT-d в момент отправки

[№106](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52122999002) rc=0 на 108dbbb6, SHA-256 ISO `273aa3ce1edf2a1692bb6b5a0b148abff5e27da195e136596ab2a68853d19181`. Скачаны оба ZIP. На чистом runner обе Host, CP35 и нативная сборка прошли. Разобраны также образ, EFI, HPKG, зависимости и ветвь принятия BCS0. **Не для физической загрузки.** Самопроверка выявила воспроизводимую ошибку перед публикацией. При изменении соседней PTE 511 в последней выборке времени модель допускала запись слова 0 и LOAD на границе 4. Добавление только neighbours не закрывало потерю TES либо forcewake. На ELF №106 отдельный анализ подтвердил отсутствие повторного live перед публикацией.

После часов теперь повторяются live, эксклюзивность BCS0 и проверка соседних PTE. Проверены отдельная задержка и отсутствие подтверждения EQ. Исправлен приём пропуска cold после capture.csb, ложной причины owner, невозможной фазы после принятия и несовместимых снимков. Затронуты ABI-валидатор, shell, Python и тесты. Размер записи 160 байт сохранён. Локально GCC/UBSan, перекомпиляция flow, TL13_OWNER105 с WAIT/CLOCK/COLD и без них, test-wait-tl13, test-cold-tl13, test-route-tl13, wire и test-route-tl10 --tl12-return, rc=0. Все 45 поздних отказов без LOAD, 98 искажений отклонены, 5 холодных, 44 основных, 8 положительных, 23 отрицательных мутации, 72 пары кодов, прежние 133 сеанса и 33 искажения. В модели подтверждены раздельные Copy и Fill. Физических данных после №105 нет.

Старый местный Full Host на менявшемся дереве rc=1 (отсутствие cold у ранее собранного TL10), общий проход BCS0 Host прерван сменой среды после 624 и 812. На №106 из чистого дерева оба завершены успешно. Локально продолжаются отдельный актуальный TL10, повтор CP35, матрица и ссылки. Далее последовательный запуск обоих полных наборов из чистого коммита до нативной сборки и проверка скачанного образа. Независимого допуска нет.

Проверенная основа `108dbbb64bdc6a82075947cb71b9d3254d2bc4cc`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-K revalidate' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/kernel/ADMISSION-46D4.md`, `experiments/run002/kernel/NativeGpuMmio.cpp`, `experiments/run002/kernel/classify-candidate.py`, `experiments/run002/kernel/live-capture-bcs0.sh`, `experiments/run002/owner/CandidateBootResult.h`, `tests/run002-probe-stack/test-cold-tl13.py`, `tests/run002-probe-stack/test-return-wire.cpp`, `tests/run002-probe-stack/test-wait-tl13.py`, `tests/run002-vtd-native/check.sh`, `tests/run002-vtd-native/flow.cpp`, `tests/run002-vtd-native/tl11-submission.inc`.

## 2026-12-27 19:29 +05 · RUN002 CP37-D TL13 · BCS0 · закрытие окна перед LOAD и проверяемый исходный CSB

Components [№9](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52121059206) rc=0 на 9c111ce9. Проверен скачанный [ZIP 17981790585](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52121059206/artifacts/17981790585), 4404395 байт, SHA-256 `669b86176ad4132d28857384b54a26c7e03c1ed50a1e982afbb3d3c56e08aa82`. Full Host, 400 возвратов (80 контроль, 320 удержаний), 248 проверок ссылок, манифесты 8+5+3, 37 ELF прошли. Это отдельная нативная сборка компонентов.

В модели изменение HWSP+0xc8 на последней выборке времени оставляло возможность записи дескриптора. До исправления step 0 wrote=1. Теперь перед каждой из 5 записей после проверки времени повторно проверяются полномочия, SQ, регистры, подтверждение привязки страниц и слово ожидания. Проверка слова также в образе CopyJob. Вывод n150_cold показывает сохранённые индексы CSB, EQ и HWSTAM, включая отказ до изменения режима. Противоречивые и неполные новые сеансы отклоняются. Неизвестные свойства машины №105 не объявляются проверенными.

Локально rc=0 для flow с TL13_OWNER105 и TL13_{WAIT,COLD,CLOCK}, tests/run002-probe-stack/test-{wait,cold,route}-tl13.py (30 отказов до LOAD без освобождения, 5 холодных сеансов и 35 искажений, 44 сеанса с 8 возвратами плюс TL12, 23 искажения), check-route.py, прежних 133 сеансов, CP35 и 248 проверок. Длинные локальные прогоны идут. Следующая проверка — последовательный Live с обязательными BCS0 Host + Full Host с чистого дерева до нативной сборки, затем внешний разбор фактического образа. Аппаратное ускорение не доказано. Физический допуск остаётся за независимой приёмкой и владельцем.

Проверенная основа `9c111ce9d01673c9e28aae90a2f31b160dfc3f8d`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-J close final' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/BcsRing.h`, `experiments/run002/CopyJob.cpp`, `experiments/run002/kernel/ADMISSION-46D4.md`, `experiments/run002/kernel/BcsDeviceState.h`, `experiments/run002/kernel/CandidateBootExercise.cpp`, `experiments/run002/kernel/NativeCopyController.h`, `experiments/run002/kernel/NativeCopySession.h`, `experiments/run002/kernel/NativeEnginePark.cpp`, `experiments/run002/kernel/NativeGpuMmio.cpp`, `experiments/run002/kernel/NativeGpuMmio.h`, `experiments/run002/kernel/classify-candidate.py`, `experiments/run002/kernel/live-capture-bcs0.sh`, `tests/run002-probe-stack/test-cold-tl13.py`, `tests/run002-probe-stack/test-wait-tl13.py`, `tests/run002-vtd-native/check.sh`, `tests/run002-vtd-native/flow.cpp`, `tests/run002-vtd-native/tl11-submission.inc`, `tests/run002_ring.cpp`.

## 2026-12-27 19:13 +05 · RUN002 CP37-D TL13 · Чистая проверка компонентов и модульных ссылок на runner

Повторный TL13_OWNER105 после исправления порядка проверок rc=0, 44/44 сеанса, 23/23 искажённых протокола отклонены и контроль №105 принят как прежний BLOCKED. Отдельный TL13_CLOCK rc=0. Повторный запуск MediaPlayer и проверки файлов staging прошёл локально. Перепроверены доступные сценарии на исходниках из 0554fdb и 68035d7. Две большие локальные квалификации идут, под нагрузкой один модельный сеанс занял несколько секунд.

Для полной повторяемости сохранены дополнительные стенды TL12 с актуальными точками вставки в flow.cpp и check.sh. bash experiments/run002/integration/qualify-host.sh <OS> <out> выполняет 400 вариантов возврата, 248 проверок с исходным загрузчиком модулей закреплённой ОС и Full Host. Журналы и SHA сохраняются в артефакте компонентов. Перед запуском проверены синтаксис Python и Bash, предыдущая сборка №8 завершена, активных запусков нет. Дальше проверить результаты этого push и нативные выходные файлы, устранить отказы до Live. Образ №105 остаётся свидетельством исходного препятствия.

Проверенная основа `0554fdb5967ff9973b82255f8e8cc25ce70313e7`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-I replay pinned' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/integration/build-native.sh`, `experiments/run002/integration/check-profile-refs.py`, `experiments/run002/integration/qualify-host.sh`, `experiments/run002/integration/return-matrix.py`.

## 2026-12-27 19:12 +05 · RUN002 CP37-D TL13 · M6–M8 · общие буферы, часы и завершение потоков

Ревью выявило взаимную блокировку при запросе буфера из общей группы, утечку ссылки на микшер при неудачном подключении и повторное использование узлов после смены звукового формата. Исправлены владение группами, обнаружение пустых портов, освобождение микшера, смена частоты, числа каналов, формата видео и overlay, отсутствие источника времени и завершение обоих путей VideoProducer. Два float-cast-overflow воспроизведены с UBSan при пересчёте INT64_MAX в кадры, метка завершённого потока теперь исключена из преобразований времени. Проверка охватывает 24/30/59.94/60 fps и оба порядка завершения.

ASAN_OPTIONS=detect_leaks=0 bash experiments/run002/media/test-player.sh <RenkuOS на 1bc93cc8> с ASan и UBSan, rc=0. LeakSanitizer отключён, ссылки проверялись счётчиками модели. H.264, HEVC, VP9, AV1, по 2 потока на кодек и 6 кадров на поток, 48 кадров после декодирования на CPU, 384 преобразования CPU с поворотами, BT.601/709, NV12/P010, PCM и PTS, без пропусков на модельных часах. Проверены 6 исходных и 7 подготовленных файлов проигрывателя, git apply --whitespace=error-all и diff --check в целевом дереве. Вложенный patch сохраняет обязательные префиксы контекста. Аппаратное декодирование не проверено. Следующий шаг — последовательная сборка исправленных компонентов и расширенная квалификация до формирования Live.

Проверенная основа `68035d72d73d4f72a0386c2c08696454b6386476`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-H close playback' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/integration/build-media.sh`, `experiments/run002/media/SURFACE-QUEUE.md`, `experiments/run002/media/present-window.patch`, `experiments/run002/media/test-player.sh`, `tests/run002_media_nodes.cpp`, `tests/run002_video_consumer.cpp`.

## 2026-12-27 19:11 +05 · RUN002 CP37-D TL13 · BCS0 · резидентное владение PCI, HWSTAM, CSB и отрисовка

Владелец экрана v7 удерживает резерв PCI при переходе из Legacy, включая закрытие и повторное открытие, и отклоняет повторный захват. Добавлены контроль HWSTAM, фиксация позиции CSB при retirement, защита от изменения до отключения и MI_NOOP перед LRI с сохранением конечного TAIL. Отзыв на выборке времени проверяется до записи. Согласованы C++, shell и Python, добавлен --mode-detail. См. [описание TL13](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/research/TL13-LEGACY.md). Отдельно исправлены смещение рендера в BitmapDrawingEngine и освобождение клиентских поверхностей при неуспешном чтении. CPU fallback не повторяет неподтверждённую отправку.

Linux GCC/UBSan. Первая BCS0 Host остановилась rc=1 на пропущенном варианте KEEP_PCI в mock. Модель повторного открытия считала отозванный клон активным, симулятор Fill использовал прежнюю позицию цвета, оба дефекта воспроизведены и исправлены. Прямые проверки ring и job и bash tests/run002-policy-pair/check.sh rc=0 (19/19). Панель, запуск flow с TL13_OWNER105=1 и test-route-tl13.py rc=0, 44 модели, 23 отрицательных варианта, 8 штатных возвратов, 10 отмен и 10 потерь подтверждения. Дополнительный контроль TL13_CLOCK=1 после независимого ревью rc=0, HWSTAM и GFX_MODE не изменились. Повторный расширенный прогон после этого изменения идёт. test-return-wire.cpp и run002_bcs0_contract.py rc=0. В стенде tests/run002-tiled/check.sh проверены 2046 модельных LOAD, отказы и fallback. В 40 кадрах с Fill, Copy и поворотом 270° в ОЗУ p50/p95 253/8359 мкс, 1 кадр дольше 16667 мкс. Это модель под нагрузкой, без измерения панели Chuwi.

Проверены 106 файлов staging на закреплённой ОС. Дальше проверка исправлений звука и видео, чистая квалификация и нативная пересборка. Аппаратные свойства начального CSB и результата LOAD неизвестны.

Проверенная основа `8546c3c4cc5d078181ef5b976f91ec542d98a6ff`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-G retain PCI' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/BcsRing.h`, `experiments/run002/app_server/N150TiledRenderer.cpp`, `experiments/run002/app_server/N150TiledRenderer.h`, `experiments/run002/app_server/desktop-queue.patch`, `experiments/run002/boot/n150-render-appserver.patch`, `experiments/run002/kernel/BcsDeviceState.h`, `experiments/run002/kernel/NativeEnginePark.cpp`, `experiments/run002/kernel/NativeGpuMmio.cpp`, `experiments/run002/kernel/Platform46d4.cpp`, `experiments/run002/kernel/classify-candidate.py`, `experiments/run002/kernel/live-capture-bcs0.sh`, `experiments/run002/kernel/verify-native-outputs-bcs0.sh`, `experiments/run002/kernel/verify-native-outputs.sh`, `experiments/run002/owner/CandidateBootResult.h`, `experiments/run002/owner/DisplayPublisher.inc`, `experiments/run002/owner/NativeDisplayOwner.cpp`, `experiments/run002/owner/NativeDisplayOwner.h`, `experiments/run002/research/TL13-LEGACY.md`, `tests/run002-panel/panel.cpp`, `tests/run002-policy-pair/pair.cpp`, `tests/run002-probe-stack/test-return-wire.cpp`, `tests/run002-probe-stack/test-route-tl13.py`, `tests/run002-tiled/drawing.cpp`, `tests/run002-tiled/renderer.cpp`, `tests/run002-vtd-native/check.sh`, `tests/run002-vtd-native/flow.cpp`, `tests/run002_bcs0_contract.py`, `tests/run002_job-fixture.inc`, `tests/run002_job.cpp`, `tests/run002_ring.cpp`.

## 2026-12-27 19:09 +05 · RUN002 CP37-D TL13 · M4 · защита закреплённой памяти на всём пути GGTT

Сборка компонентов [№8](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52118708789) ef75671 прошла, артефакт 17979678202, 4305284 байта, SHA-256 `283d30dc301cc09b107998a9fb4f020d4327517bc24d94a5c884b0e80b80620d`. Скачан, сверены три манифеста и пять файлов MediaPlayer, 37 связей ELF. При автономной проверке совместимости с библиотеками №105 разрешены обязательные импорты 58 объектов. Это отдельная нативная сборка, её исполняемые файлы в Live не установлены.

Ревью показало освобождение backing через вложенный clear() во время первой записи PTE до выдачи поколения. Воспроизведено с остановкой на assert. Введены независимые атомарные блокировки на уровне клиента и GGTT, частный откат в том же владении. g++/UBSan, tests/run002_pinned_rcs.cpp и bash tests/run002-buffer-lab/check.sh прошли. Проверены 374 попытки вложенного освобождения, 442 вложенных вызова GGTT, 504 повторных входа от захвата BO до освобождения, 17 пар ошибок записи и восстановления, 92 случая удержания. Выполнение RCS на N150 не проверено. Следом идут результаты проверки владения BCS0, обновление DrawingEngine и MediaPlayer, затем повторная сборка компонентов. CP35 и пути прошли по закреплённому комплекту.

Проверенная основа `ef75671e7400aa0a1a857d4bcc5c90f4e1fcea4f`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-F protect pinned RCS' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/PinnedRcsMemory.cpp`, `experiments/run002/PinnedRcsMemory.h`, `experiments/run002/kernel/NativeRcsGgtt.cpp`, `tests/run002-buffer-lab/rcs-bound.cpp`, `tests/run002_pinned_rcs.cpp`.

## 2026-12-27 18:54 +05 · RUN002 CP37-D TL13 · Нативная сборка компонентов M2–M8

Добавлены точки входа NativeVaWorker для освобождения ресурсов, продвижения, паузы, seek, вывода и закрытия. Сборка Jam включает MediaPlayer, исходники и лицензии. Проверяются экспортированные символы, импорты VA/FFmpeg и исполняемый файл. bash -n, разбор verify-media.py, сверка имён 23 импортов объекта хоста с таблицами TL12 и отрицательный контроль прежнего worker прошли. Нативный результат ещё неизвестен.

Запрос единственного прогона N150 isolated native components на SHA этой записи. Проверить полный журнал, компоненты и адреса вызова из app_server. Сборка Live отдельно после локальной квалификации. Разрешение на физическую загрузку отсутствует.

Проверенная основа `df6b0786dd251147cc988c9444e80a00c9dbf6d7`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-E integrate' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/integration/NativeVaWorker.cpp`, `experiments/run002/integration/build-media.sh`, `experiments/run002/integration/verify-media.py`.

## 2026-12-27 18:53 +05 · RUN002 CP37-D TL13 · Видеоповерхности и синхронизация MediaPlayer

Исправлена проверка атрибутов iHD Gen12, когда нет обоих минимумов размера. Проверяются точная поверхность и контекст VLD, освобождение в обратном порядке и повторная очистка после ошибки. Исправлены старт аудио и видео, управление BBuffer, очередью PTS, перемоткой, паузой, ожиданием производителя и отклонением кадров в патче MediaPlayer. Тесты на закреплённых исходниках ОС через media/test-player.sh, ASan/UBSan с отключённым LeakSanitizer из-за ptrace, и media/test-va-vld.sh, rc=0. Точные исходники сверены, git apply --whitespace=error-all и git diff --check на применённом дереве прошли. Пробелы строк контекста вложенного patch обязательны.

Пройдено 153 сценария диспетчера libva с тестовой таблицей функций. Программные H.264, HEVC, VP9 и AV1, по 8 и 10 бит, 8 потоков, 48 кадров, 384 преобразования. Для моделируемых часов с PCM p50/p95 отклонения 333/1000 мкс, выпадений 0. iHD и VDBox физически не работали. Далее связать exports NativeVaWorker и MediaPlayer в компонентной сборке. BCS0 и Full Host выполняются отдельно.

Проверенная основа `05c24b6d1cd98fe21d29a47cafe65a3588c90003`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-D validate' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/media/MediaPlayer-NOTICES.txt`, `experiments/run002/media/Run002PresentWindow.h`, `experiments/run002/media/Run002VaDecoder.h`, `experiments/run002/media/Run002VaPlayback.h`, `experiments/run002/media/Run002VaProfile.h`, `experiments/run002/media/Run002VaWorker.h`, `experiments/run002/media/SURFACE-QUEUE.md`, `experiments/run002/media/present-window.patch`, `experiments/run002/media/test-player.sh`, `experiments/run002/media/test-surface-queue.sh`, `experiments/run002/media/test-va-playback.sh`, `experiments/run002/media/test-va-streams.sh`, `experiments/run002/media/test-va-vld.sh`, `tests/run002_media_frames.cpp`, `tests/run002_present_window.cpp`, `tests/run002_va_streams.cpp`, `tests/run002_va_vld.cpp`, `tests/run002_video_consumer.cpp`.

## 2026-12-27 18:51 +05 · RUN002 CP37-D TL13 · Модель №105 проходит через одну отправку из Legacy

Базовый отказ воспроизведён в 00197c92e903036f7f259eb67e7c0cbaa2c9bc43. Внедрён подтверждаемый переход BCS0 в Execlists с проверкой права работы после STOP, сохранением состояния и запретом повторной выдачи. Платформа v7, профиль v6, критерии ABI, CLI, shell и Python обновлены. Описание и расшифровка mode в experiments/run002/research/TL13-LEGACY.md. Исключено ошибочное признание всех тестов окна 30 положительными. Исправлено различение чужого кольца, ошибки режима, очереди и HWS.

GCC C++17 -O1 UBSan, TL13_OWNER105=1 flow и python3 -B tests/run002-probe-stack/test-route-tl13.py, rc=0. 41 модельная сессия, 8 положительных CTL×STOP×EQ при LOAD=1, по 10 отмен и потерянных подтверждений, 13 иных отказов. Отклонены 13 противоречий. Старый модельный журнал №105 остался BLOCKED. Проверки private ABI и платформы прошли. Продолжается квалификация Host и CP35. Далее сверить HWSTAM, курсор MMIO при retirement и долгосрочное закрытие BCS0. GitHub Actions ещё не запускались. Аппаратные Copy и Fill не проверены.

Проверенная основа `3df156e0fde4161e201e890d164c8cc4310b2bd7`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-C adopt' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/kernel/BcsDeviceState.h`, `experiments/run002/kernel/CandidateBootProfile.h`, `experiments/run002/kernel/CandidateEngineOwner.cpp`, `experiments/run002/kernel/CandidatePlatformContract.h`, `experiments/run002/kernel/NativeCopyController.cpp`, `experiments/run002/kernel/NativeCopySession.h`, `experiments/run002/kernel/NativeEnginePark.cpp`, `experiments/run002/kernel/NativeEnginePark.h`, `experiments/run002/kernel/NativeGpuMmio.cpp`, `experiments/run002/kernel/NativeGpuMmio.h`, `experiments/run002/kernel/NativeTranslatedDma.cpp`, `experiments/run002/kernel/NativeTranslatedDma.h`, `experiments/run002/kernel/Platform46d4.cpp`, `experiments/run002/kernel/classify-candidate.py`, `experiments/run002/kernel/live-capture-bcs0.sh`, `experiments/run002/kernel/verify-native-outputs-bcs0.sh`, `experiments/run002/kernel/verify-native-outputs.sh`, `experiments/run002/owner/CandidateBootResult.h`, `experiments/run002/owner/CandidateSubmission.h`, `experiments/run002/research/TL13-LEGACY.md`, `tests/run002-probe-stack/owner105-model-tl12.txt`, `tests/run002-probe-stack/test-route-tl10.py`, `tests/run002-probe-stack/test-route-tl13.py`, `tests/run002-vtd-native/check-submission.py`, `tests/run002-vtd-native/check.sh`, `tests/run002-vtd-native/flow.cpp`, `tests/run002-vtd-native/tl11-submission.inc`, `tests/run002_bcs0_contract.py`, `tests/run002_native_cache_policy_handoff.cpp`, `tests/run002_native_stack.py`, `tests/run002_native_stack_test.py`, `tests/run002_platform_provider_v4.py`.

## 2026-12-27 18:48 +05 · RUN002 CP37-D TL13 · Обновление рабочего стола и владение GGTT RCS

M2–M3. DrawingEngine и AccelerantHWInterface вызывают DesktopQueue для CopyRect/FillRect с clipping, проверкой поколения, alpha, перекрытия и READY. При потере подтверждения копирование завершается из снимка без повторной отправки. Сохраняется повреждённая область и курсор после ошибки обновления. Проверены tests/run002-tiled/check.sh (UBSan, SIMD/scalar, 2046 модельных LOAD), tests/run002_app_server_adapter.py, наложение патча на 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, rc=0. Время CPU-копии 48 сдвигов при 90° p50/p95 10187/20271 мкс, 9 выше 16667 мкс. При 270° 11572/31025 мкс, 16 выше порога. Измерена память загруженного хоста без vblank.

M4–M5. Второй клиент мог удалить 17 PTE первого после отклонённого stageContext. Введены поколения прав и взаимное исключение, повторная сверка при retirement и readBound для билета BO. GCC/UBSan tests/run002_pinned_rcs.cpp прошёл 17+17 отказов и 442 вложенных вызова. EGL 1.5 llvmpipe 64/64, четыре набора RCS. Сборка тела test-egl-reference.sh по пяти сверенным Git blob Khronos, rc=0. Шейдеры RCS и Iris на N150 не запускались. Исправления находятся в отдельной компонентной сборке. Маршрут Live и RC2 этот блок не меняет.

Далее завершить контроль Legacy для M1, интегрировать изменения видео и проверить компоненты отдельной последовательной сборкой.

Проверенная основа `00197c92e903036f7f259eb67e7c0cbaa2c9bc43`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-B connect' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/PinnedRcsMemory.cpp`, `experiments/run002/PinnedRcsMemory.h`, `experiments/run002/app_server/N150ScreenDamage.cpp`, `experiments/run002/app_server/N150TiledRenderer.cpp`, `experiments/run002/app_server/N150TiledRenderer.h`, `experiments/run002/app_server/TILED-RENDERER.md`, `experiments/run002/app_server/desktop-queue.patch`, `experiments/run002/integration/stage.py`, `experiments/run002/integration/verify.py`, `experiments/run002/kernel/NativeRcsGgtt.cpp`, `experiments/run002/kernel/NativeRcsGgtt.h`, `tests/run002-buffer-lab/check.sh`, `tests/run002-buffer-lab/rcs-bound.cpp`, `tests/run002-tiled/check.sh`, `tests/run002-tiled/drawing.cpp`, `tests/run002-tiled/interface.cpp`, `tests/run002-tiled/renderer.cpp`, `tests/run002_app_server_adapter.py`, `tests/run002_pinned_rcs.cpp`.

## 2026-12-27 18:38 +05 · RUN002 CP37-D TL13 · Воспроизведён отказ №105

Сверены HEAD GitHub, дерево и два коммита после TL12. История сохранена. На GCC C++17 -O1 UBSan выполнен build_flow production из tests/run002-vtd-native/check.sh и TL13_OWNER105=1 flow, rc=0. Совпали 4/4 строки из experiments/run002/evidence/TL12-OWNER105.md. В модели GGTT v4 выдал окно 30, 11776/136, saved=7, затем legacy_unsupported при idle=1. Нет claim, PTE, DMA, LOAD. Раскладка слов, CSB и SQ синтетические. Разбор внешних источников в experiments/run002/research/TL13-LEGACY.md.

Далее реализовать подтверждаемую инициализацию Execlists при захваченном STOP и отдельный контроль завершения для CTL=0/1. №105 использован. Сборок не запускали.

Проверенная основа `005e82426864bd64243557f0d1f12cc075d9b703`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-A reproduce' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

Изменены четыре журнала и `experiments/run002/research/TL13-LEGACY.md`, `tests/run002-vtd-native/check.sh`, `tests/run002-vtd-native/flow.cpp`.

## 2026-12-27 17:58 +05 · RUN002 CP37-D · испытание №105 проведено · M1 BLOCKED на входе BCS0

Chuwi N150, Live №105. Ядро предложило 7 позиций GGTT из 136 подходящих. Дальше сработал отказ admission/legacy_unsupported до закрепления, PTE, DMA и LOAD. Copy и Fill не выполнялись. Очистка OK, изображение совпало. Однократный допуск №105 использован. Приоритет TL13 — запуск из фактического режима BCS0 с корректным возвратом состояния.

[Физические данные, команды и задание TL13](experiments/run002/evidence/TL12-OWNER105.md). Проверен HEAD `b55d1d0cd0cd41f470607c7efec82375d11ea93b`. Linux, оба разбора rc=0, одна согласованная сессия. Обновлены четыре журнала и добавлена обезличенная запись испытания. Код и сборки не менялись.

## 2026-12-27 17:27 +05 · RUN002 CP37-D · TL12 · GO на одну Live-загрузку №105 по решению владельца

Chuwi MiniBook X N150, только M1 BCS0 Copy + Fill. SHA-256 ISO `43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab`. Исходники `1fc967a3e32f2faba25226fc45d267890d91b14f`. №104 HOLD. Без установки и повторов. Аппаратный результат №105 ожидается. Последний физический опыт №101 остановился до LOAD.

[Решение TL, команды и критерии](experiments/run002/evidence/TL12-REVIEW105.md). Проверен HEAD `c9b9da253441beeb4a328392c99f3b5d1670b6cd`. Linux, rc=0, повторены проверка образа, CP35, модели возврата 400 и 624, захвата 32 и ссылок 248. Изменены четыре журнала и добавлено решение TL. Следующий шаг — сверить EARLY, RUN002, ROUTE и syslog одного запуска владельца.

## 2026-12-27 17:15 +05 · RUN002 CP37-D · TL12 · Live №105 · готов к проверке Technical Team Lead, физического допуска нет

Выпуск 52102619739/1, исходный commit 1fc967a3e32f2faba25226fc45d267890d91b14f, ISO 323813376 байт, SHA-256 43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab. Скачать https://github.com/Cadiocto/Haiku-GPU/actions/runs/52102619739/artifacts/17974441961. В 5be70eebf8b8c1738a40a430ecbaf440eca6705b опубликованы 16 результатов, сценарии и свидетельства. Проверка bash restore.sh в новом каталоге, git fsck --full, 956 путей индекса и точная проверка исходников образа rc=0, дерево decfc2ceab7d77ed7ebb79623a0ec7eee5ced578. Эта запись меняет только четыре журнала, весь код и сценарии совпадают. Сборки компонентов №6 и №7, Live №105 успешны. Активных запусков нет. Нативно слинкованы отдельно app_server и библиотеки VAAPI с FFmpeg, LLVMPipe использован в эталонном тесте EGL. M1 на 46D4 остаётся кандидатом, аппаратные M2–M7 не подтверждены. Независимая проверка по experiments/run002/evidence/TL12-REPLAY/SECTIONS-RU.md и архиву приёмки. Новое аппаратное наблюдение возможно только после решения TL по хешу и действия владельца.

Ветка fix/intel-extreme-n150. Проверенный родитель 5be70eebf8b8c1738a40a430ecbaf440eca6705b. №104 HOLD. Физических действий нет.

## 2026-12-27 17:15 +05 · RUN002 CP37-D · TL12 · Live №105 · подтверждено содержимое образа, передача на независимую проверку

Артефакт 17974441961 от 52102619739/1, исходники 1fc967a3e32f2faba25226fc45d267890d91b14f, ISO 323813376 байт, SHA-256 43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab. Компоненты №6 и №7 отделены от Live. Все три Actions завершены успешно. В каталоге experiments/run002/evidence/TL12-REPLAY теперь есть SECTIONS-RU.md, offline и отчёты 105. Из корня Git bash experiments/run002/integration/review-artifacts.sh КАТАЛОГ_КОМПЛЕКТА rc=0. Повторно проверены все пять архивов, RC2, стек, 9 ELF, ядро, EFI, HPKG, 2103 замены инструкций, 194 позиции публикации и 40 изменённых копий ELF, 454 позиции SealReturn, 151 позиция finish и 58 связей возврата. QEMU и физическая загрузка не выполнялись. Прогресс M2–M7 ограничен CPU, моделью и нативной линковкой. Активных Actions нет. Остаётся сверка чистого восстановления комплекта, далее независимое решение TL по точному SHA, для аппаратных выводов требуется сессия владельца. Без допуска образ не загружать.

Ветка fix/intel-extreme-n150. Проверенный родитель f715215dc2e2e5fc0ecb71655be05f76ecc0bae1. №104 HOLD. Физических действий нет.

## 2026-12-27 17:08 +05 · RUN002 CP37-D · TL12 · Нативная сборка №7 и ABI запуска №105 подтверждены статически

GitHub Actions 52105653423/1 SUCCESS, дерево 9c3024bed4ec0b6dc1d114e0a3f10a6ef6f3d5b7, commit 9f9f70d29a0f0574b4690e1c3d573a9acf834785. Архив 17974647208, 3582411 байт, SHA-256 89a108402ae0a354e2717176dae6d37cd8e39cc6302a8e3065a900137835128a. Локально bash verify-components-7.sh REPO ZIP, rc=0 для 8 целей и пяти медиа ELF. Проверены VA-входы FFmpeg четырёх кодеков, libva, av1_parse и n150-va-worker. В closure.py разобраны фактические SONAME и релокации, 27 корней, 54 объекта, 26 пакетов, обязательных неразрешённых символов 0. Отдельная область разрешения медиабиблиотек, их нет в Live. Нет аппаратного iHD/VCS и запуска целевых программ. На n150_offscreen_review №105 python3 -B arguments.py и bash layout.sh rc=0. 116 позиций, 6 рёбер, 116+28 отрицательных контролей. №104 отвергнут. Очередь свободна. Далее завершить проверку ветвей MMIO, извлечения HPKG и восстановление комплекта.

Ветка fix/intel-extreme-n150. Проверенный родитель 9c866f43ad06135cbfebe004a9c1b7a6fa360a2e. №104 HOLD. Физических действий нет.

## 2026-12-27 17:07 +05 · RUN002 CP37-D · TL12 · Live №105 извлечён и сверен, изолированная сборка №7 завершилась

Восстановлен доступ к локальной среде. На HEAD 9f9f70d29a0f0574b4690e1c3d573a9acf834785 оба новых коммита получены без потерь, SHA деревьев совпали. Временная ветка audit не потребовалась и снята, права workflow возвращены к исходным. Нативный run 52105653423, №7, SUCCESS. Получены оригиналы 17974441961 и 17974107916 от Live 52102619739. Распакованный ISO 323813376 байт, SHA-256 43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab. Локально check-run, verify-live, verify-live-extra, check-loader, verify-native, closure с №6, abi07, linkage, literals, seal.py rc=0. В обеих сериях из 624 случаев 8 полных успехов на модели и 20 чистых отмен. Удержано 596, из них 128 с подтверждённым возвратом DMA и 16 с обеими масками 3. Проверено пять искажений на журнал. Далее завершить сверку смещений работы с MMIO, вызовов нового ELF и оценить артефакт №7. Нет QEMU, физики или установки.

Ветка fix/intel-extreme-n150. Проверенный родитель 9f9f70d29a0f0574b4690e1c3d573a9acf834785. №104 HOLD. Физических действий нет.

## 2026-12-27 17:03 +05 · RUN002 CP37-D · TL12 · Собран Live №105, передача кросс-сборки видео на runner

GitHub Actions 52102619739/1, 1fc967a3e32f2faba25226fc45d267890d91b14f, SUCCESS. Оригинальный ZIP 17974441961, 323826183 байта, SHA-256 архива 7b9c2d3de39a60d3abb5cbe22a73ddffdda7ee2f8fb49ed14b06debd1f29672a. Отдельная диагностика 17974107916, 1348449 байт, SHA-256 dcdee1ebb9190d5e56cced776d75787e01eeed4b63c4e815afc40467bad47412. Хеш самого ISO будет независимо проверен после извлечения. Добавлен анализ условных переходов при SealReturn. Очередь сборок пуста. Эта публикация запускает только нативные компоненты с отдельным шагом bash integration/build-media.sh после восьми проверенных выходов. Далее сверить ELF, подготовить единый архив через audit на GitHub. Аппаратной приёмки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 923b5d2baff5bdc1d0c21e330785247315f28193. №104 HOLD. Физических действий нет.

## 2026-12-27 17:01 +05 · RUN002 CP37-D · TL12 · Подготовка воспроизводимой сверки оригинальных артефактов

Из git archive 1fc967a3e32f2faba25226fc45d267890d91b14f повторены return-matrix.py и check-profile-refs.py, rc=0. Внешние 400/400 (80 контролей, 320 удержаний) и 248/248. Из 624 локальных сессий у 16 возврат DMA и обе маски 3/3 сосуществовали с поздней ошибкой очистки. Удержание не позволяет принять эти случаи за полный успех. На GitHub №105, 52102619739, до этапа 4 включительно запущена единственная сборка, этапы 0–3 прошли. После отключения локального исполнителя (HTTP 502) проверка новых ZIP переносится на runner. Добавлена отдельная взаимоисключающая ветвь audit с чтением артефактов, вначале №6 и контрольного №104. Сохранены обновления автономных проверок TL12. Далее получить финальный статус №105 и включить точные ID и SHA в проверку. Никакой загрузки ISO.

Ветка fix/intel-extreme-n150. Проверенный родитель cfa46b1dacc2e9fa43d86b58c54918dc98b32a44. №104 HOLD. Физических действий нет.

## 2026-12-27 16:44 +05 · RUN002 CP37-D · TL12 · Подготовка нативной линковки медиабиблиотек

Активен только Live №105, 52102619739, SHA 1fc967a3e32f2faba25226fc45d267890d91b14f. Для отдельной квалификации добавлены integration/build-media.sh, NativeVaWorker.cpp и verify-media.py. Они готовят и сверяют пять выходов на основе свежего пакета разработки из того же дерева ОС. Путь к SDK можно указать напрямую. На Linux проверены bash -n, повтор stage.sh для libva и FFmpeg, сравнение исходников VA и компиляция интерфейса C++ в объект GCC 14.2, rc=0. Лог native-media-stage.log. Далее получить и проверить №105. После завершения основного run запустить отдельный n150-components с включённым шагом медиа. Этот код не входит в ISO и не запускает iHD.

Ветка fix/intel-extreme-n150. Проверенный родитель b9747c8236784c03193dc00c829c4e4471254717. №104 HOLD. Физических действий нет.

## 2026-12-27 16:36 +05 · RUN002 CP37-D · TL12 · Идёт основной Live №105

GitHub Actions 52102619739/1, https://github.com/Cadiocto/Haiku-GPU/actions/runs/52102619739, SHA 1fc967a3e32f2faba25226fc45d267890d91b14f, дерево 704686aafebb71b0c0cb851e974ca28cc0f89cb0. Статус in_progress. Повторный запуск не нужен. Локально BCS0, Full Host, CP35 и staging rc=0. Далее сверить результат всех шагов, SHA исходного артефакта и извлечённого ISO, ABI и реальные связи. В случае падения проверить первую причину в журнале задания 161106868070. Это offline-bcs0, загрузка не выполняется.

Ветка fix/intel-extreme-n150. Проверенный родитель 1fc967a3e32f2faba25226fc45d267890d91b14f. №104 HOLD. Физических действий нет.

## 2026-12-27 16:36 +05 · RUN002 CP37-D · TL12 · Полная проверка хоста пройдена, запуск нативного Live

Проверенный HEAD 224aaafd3292afd232ad428ff846f11216d487ec. Последовательно прошли bash experiments/run002/run-bcs0-host-tests.sh, bash experiments/run002/run-host-tests.sh и replay-cp35.sh с комплектом из review, rc=0 для каждого. Локальные прогоны во время интеграции, включая пересмотренную модель возврата, 812, 133, 32, 624, два новых отказа и актуальный BufferLab. Внешние 400 и 248 с приёмки применимы, реализация возврата с 08bf17e не менялась. В чистом RenkuOS 1bc93cc8 bash experiments/run002/boot/stage-bcs0.sh и git diff --check rc=0. В итоговом SHA требуется повтор полной серии на runner.
В статический анализ нативного стека добавлены несовместимые пары, дубликаты с устаревшей версией и достижимые вызовы saveOriginal и sealReturn из park. python3 -B tests/run002_native_stack_test.py, 13 тестов, rc=0. По ELF №104 и host fixture принята только новая пара. Отдельно проверены 913 инструкций и 138 точек SealReturn на модели. Свидетельства в experiments/run002/evidence/TL12-REPLAY. Изолированная сборка №6 завершилась. Очередь свободна, эта публикация запускает n150-offline-pipeline. Далее записать номер, проверить нативные артефакты и образ. Аппаратное выполнение не подтверждено.

Ветка fix/intel-extreme-n150. Проверенный родитель 224aaafd3292afd232ad428ff846f11216d487ec. №104 HOLD. Физических действий нет.

## 2026-12-27 16:33 +05 · RUN002 CP37-D · TL12 · Пакеты Media Kit, VLD и время вывода

Исправлена утечка метаданных предыдущего AVPacket в следующий фрагмент Media Kit. Восстановлены сборка av1_parse.o и линковка ff_av1_framerate в сокращённом FFmpeg n6.1.5. Добавлен VaDecoder для проверки формата, контекста, владения поверхностью и метки времени после перестановки. Новые проверки не подключены к BCS0 Live. Закреплённые версии и результаты записаны в experiments/run002/evidence/TL12-REPLAY. Изолированные компоненты №6 собраны до этого изменения. Выполняется Full Host, активных Actions нет.
Linux, bash experiments/run002/media/test-va-playback.sh FF VA OS rc=0, 9 профилей и разрядностей, 7 потоков H.264, HEVC, VP9, AV1, 112 кадров VLD. bash experiments/run002/media/test-va-streams.sh OS VA WORK rc=0 с 18 дополнительными отказами. Синтетический драйвер штампует контрольные изображения, 105 выведены в RAM, 7 задержаны намеренно, 124/124 поверхности освобождены. Патчи проверены на исходниках через git apply --whitespace=error-all. Отдельно проверены CPU и раскладки NV12/P010. Нативный iHD и VCS не подключены. Далее завершить Full Host и квалификацию нового Live, нативные медиабиблиотеки проверять отдельно.

Ветка fix/intel-extreme-n150. Проверенный родитель e091d79978a16b4d4f59b321ecff3b1f7050b2bb. №104 HOLD. Физических действий нет.

## 2026-12-27 16:33 +05 · RUN002 CP37-D · TL12 · Изолированная сборка №6 проверена

GitHub Actions 52101728330/1 SUCCESS, c761d3b81b1aa8a0c5b7a3aad7caaa540f41bd49, архив 17973053279, SHA-256 b800705c99405c961481081de02a59a565ec1c4a3472562a5805f3b4f205a49d. Скачан и перепроверен через bash experiments/run002/evidence/TL12-REPLAY/verify-components-6.sh REPO ZIP, rc=0. Восемь нативных выходов совпадают. В app_server видны вызовы DesktopQueue::presentCompleted, canReadCompleted и исходная процедура CPU, в n150_buffer_lab определена n150_lab_copy_vertex. Вывод objdump в desktop-6.txt без концевых пробелов. Нет выполнения целевого кода. Идёт Full Host, очередь Actions свободна. Далее интеграция видео и подготовка основного Live.

Ветка fix/intel-extreme-n150. Проверенный родитель c761d3b81b1aa8a0c5b7a3aad7caaa540f41bd49. №104 HOLD. Физических действий нет.

## 2026-12-27 16:28 +05 · RUN002 CP37-D · TL12 · Проверка изолированных нативных компонентов

В проверку библиотеки добавлены обязательные символы stageBound, armBound, retireBound и matchesRcsVertices. Хостовая проверка bash experiments/run002/integration/check-host.sh на объединённых исходниках rc=0. Проверены подготовка 106 файлов и 11 объектов ядра с заглушками. Запрашивается только n150-components, очередь свободна. Идёт локальный Full Host. Далее скачать артефакт с подтверждённым номером и SHA, повторить verify.py и сверить исполняемые файлы. Нативные компоненты изолированы от Live, аппаратного запуска нет.

Ветка fix/intel-extreme-n150. Проверенный родитель e39c09937bbe7919141524b164dcf57a04917d9f. №104 HOLD. Физических действий нет.

## 2026-12-27 16:28 +05 · RUN002 CP37-D · TL12 · Курсор, подтверждения Fill/Copy и пройденный BCS0 Host

BCS0 Host начат на 8ac9f0f, bash experiments/run002/run-bcs0-host-tests.sh на Linux GCC 14.2 UBSan rc=0. В том числе 812, 133, 32, 624 и обе дополнительные ветви отказа. Идёт Full Host. Публикация 72e1567 содержит M4–5. До исправления после отказа передачи _DrawCursor мог прочитать задний буфер и вернуть B_OK. В app_server теперь проверяется результат, включая полностью перекрытую область. В очереди появились отдельные подтверждения и проверка поколения по каждой операции. До четырёх раздельных областей передаются без полного обхода маски.
Локально python3 -B tests/run002_app_server_adapter.py, bash tests/run002-tiled/check.sh, bash experiments/run002/integration/check-host.sh, подготовка 106 файлов и отдельная проверка движения окна rc=0. Логи в experiments/run002/evidence/TL12-REPLAY. 48/48 кадров для каждого поворота. Прямоугольники окна на RAM при 90° дали p50/p95 329/603 мкс, при 270° 296/484 мкс. На 90° p95 в этом прогоне вырос. Синхронный путь CPU, BCS в модели. Далее отдельный Actions компонентов и сверка символов, активных запусков нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 72e156744eac84823c5fe5d5652ddd8cab8139b2. №104 HOLD. Физических действий нет.

## 2026-12-27 16:23 +05 · RUN002 CP37-D · TL12 · Передача фиксированного набора вершин из BufferLab в закрытую PPGTT

В опубликованном 8ac9f0f исправлены четыре отказа провайдера. Пока идёт полный повтор BCS0, на Linux GCC 14.2 отдельно проверены bash tests/run002-buffer-lab/check.sh и bash experiments/run002/rcs/test-egl-reference.sh EGL OpenGL, оба rc=0. В модели предусмотрены снимок 48 байт из одного опубликованного BO, проверка команды и поколения, раздельные права для 33 страниц и билет на arm и retire. Четыре варианта, 40 отрицательных проверок билетов и 12 сценариев удержания. Скомпилированы подготовленные единицы с заглушками API ОС, rc=0. Логи buffer.log, staged.log и egl.log в experiments/run002/evidence/TL12-REPLAY.
GL 4.5 Mesa 25.0.7, llvmpipe LLVM 19.1.7, 64 чтения и 192 контроля устаревших данных. Реального RCS, Iris и привязки устройств ядра нет. Далее проверка символов и сборка компонентов вместе с исправлением app_server. Активных Actions нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 8ac9f0febb8d019cb0c9f3ede1ab90e0968f7120. №104 HOLD. Физических действий нет.

## 2026-12-27 16:19 +05 · RUN002 CP37-D · TL12 · Исправлена модель начального состояния BCS0

Контрольная точка c97a442 и дерево 7ee668b совпали с GitHub, 37/37, fsck и 11/11 rc=0. В прежней копии 08bf17e нет незаписанных правок. Сохранившийся Full Host rc=1, прежний BCS0 прерван в cc1plus. Новый bash experiments/run002/run-bcs0-host-tests.sh на Linux GCC 14.2 UBSan rc=1. Четыре изолированных теста обходили joined() и оставляли EL_STATUS и GFX_MODE нулевыми. При Activate отклонялась попытка, которая должна была дойти до проверки возврата. В тесте инициализирую ожидаемый idle execlists. Два дополнительных отказа проверяют отсутствие передачи DMA, записи, публикации epoch и утечки при legacy и пустом EL_STATUS. Подтверждены поля исходного состояния при возврате. Код допуска драйвера неизменен.
См. experiments/run002/evidence/TL12-REPLAY/provider.log. Изолированная регрессия -O1 UBSan rc=0, в том числе 1, 4, 6, 23, 63, 64. Штатные команды для повтора по порядку — bash experiments/run002/run-bcs0-host-tests.sh и bash experiments/run002/run-host-tests.sh, затем CP35. Идёт повтор BCS0, Actions не запущен. Блокер выпуска — полная квалификация и нативная проверка платформы v6 и профиля v5.

Ветка fix/intel-extreme-n150. Проверенный родитель c97a442ed9083db0a1011a793054d6491f09f384. №104 HOLD. Физических действий нет.

## 2026-12-27 15:55 +05 · RUN002 CP37-D · Передача TL12 · Продолжить с квалификации

Код и проверенный родитель 08bf17e13867a545a3b452b539a4227ce65bdee9. [Итоги и команды](experiments/run002/evidence/TL12-RESUME.md). Платформа v6 и профиль v5 уже в ветке. Повтор TL на Linux прошёл для 400 сценариев, захвата 32, возврата 624, ссылок 248, контракта и CP35. Нативные компоненты №5 отдельно перепроверены. Далее полные BCS0 Host и Full Host, завершение изменений и новый Live с проверкой артефактов. В этой точке нет нового ISO. №104 HOLD. Физических действий не было.

## 2026-12-27 15:29 +05 · RUN002 CP37-D · TL12 · Платформа v6, профиль v5, привязка и возврат

Код и модель описаны в experiments/run002/research/TL12-RETURN.md. Серийная передача исходного снимка, отказ смешанным версиям, проверки при bind, store, возврате VT-d, снятии STOP и перед освобождением. Исправлен обнаруженный при TL09_COLD отказ отката после безопасного отзыва права на новую работу. Исправлен пропуск bind.sq в четырёх случаях. Не менялись RC2, GGTT v4 и защиты. Локально Linux GCC 14.2 UBSan, NativeEnginePark, TL09_COLD, TL10_RETURN, TL11_SUBMIT, TL12_CAPTURE, TL12_RETURN и test-route-tl12.py rc=0 в ходе интеграции. 624 сессии возврата (28 контролей, 592 удержания, 4 неподтверждённых LOAD) и 32 проверки захвата и привязки (8 чистых отказов, 24 удержания). Первичная причина сохраняется отдельно. Далее полная проверка кандидата, независимые 400, ссылки, CP35 и сборка Live.

Ветка fix/intel-extreme-n150. Проверенный родитель 420ecdc46cf46a09cee6bbe6df1d2be651717cbc. PHYSICAL HOLD.

## 2026-12-27 15:28 +05 · RUN002 CP37-D · TL12 · Восемь нативных целей №5 и связь буферов с EGL

Компоненты Actions 52094404096/1 SUCCESS, 0a32c73b0fc5848e1ca7516faa0fd77cd307d999. Скачан оригинал 17970615158, SHA-256 b7154e8c8dd8fd32312cd3dd71174b25ceaa1620425617a57dbd459c7d7e30e7. Повтор verify.py и сравнение восьми ELF/архивов rc=0. В app_server подтверждены вызов передачи завершённого региона и переход на штатную процедуру CPU. Без запуска. Отдельно после №5 интегрировал CPU-публикацию BufferLab, проверку закрытой PPGTT и GL fence. bash ../log12/iris/recheck.sh на Linux rc=0, 64 чтения, 192 проверки устаревшего содержимого, Mesa llvmpipe 25.0.7. ASan+UBSan без проверки утечек под ptrace. Нативный RCS и Iris не активированы. Далее вернуть согласованный снимок BCS0 через все фазы M1.

Ветка fix/intel-extreme-n150. Проверенный родитель 73894e203ddd4264213a75d944318900e3ee9bdc. PHYSICAL HOLD.

## 2026-12-27 15:23 +05 · RUN002 CP37-D · TL12 · Нативные компоненты №5 в очереди Actions

GitHub Actions 52094404096, attempt 1, SHA 0a32c73b0fc5848e1ca7516faa0fd77cd307d999, статус in_progress. https://github.com/Cadiocto/Haiku-GPU/actions/runs/52094404096 . Изолированная сборка без образа и запуска программ. Далее проверить реальные 8 целей и статус, параллельно тестируется возврат M1.

Ветка fix/intel-extreme-n150. Проверенный родитель 0a32c73b0fc5848e1ca7516faa0fd77cd307d999. PHYSICAL HOLD.

## 2026-12-27 15:23 +05 · RUN002 CP37-D · TL12 · Нативная проверка вызова app_server

В проверку изолированных компонентов добавлены objdump вызова DesktopQueue::presentCompleted и проверка наличия CPU fallback в AccelerantHWInterface::_CopyBackToFront. bash -n и Python AST rc=0. В #4 контрольный символ потребителя есть, нового пути ещё нет. Запускается только n150-components после проверки очереди. Далее сохранить идентификатор, сверить артефакты и исправить дефекты.

Ветка fix/intel-extreme-n150. Проверенный родитель ef8ac94a0f41730d43eb03fb898539e617498168. PHYSICAL HOLD.

## 2026-12-27 15:22 +05 · RUN002 CP37-D · TL12 · Рабочий стол и видео · повтор на хосте

bash ../log12/desk/replay.sh ../os и bash experiments/run002/media/test-va-playback.sh ../ffmpeg ../os/src/libs/n150_va rc=0 (Linux x86_64). В изолированной сборке app_server реальный метод передачи повёрнутого кадра получает завершённые участки и поколение поверхности. Неизвестный результат не читается. Полное сравнение 32 кадра в каждом направлении и 32 прокрутки. На RAM хоста p95 90° 4474→3399 мкс, 270° 4966→3741, прокрутка 4956→724. Подготовка на 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, 103 хеша. VA-пул FFmpeg, libva, 9 профилей/разрядностей, VLD и обработка ошибок с синтетическим драйвером, NV12/P010, без выполнения VCS. Нет связи с непроверенным M1. Далее нативные компоненты и продолжение проверок возврата.

Ветка fix/intel-extreme-n150. Проверенный родитель 6044c728f494fc7958e0ccc8fc6d12e061efbe98. PHYSICAL HOLD.

## 2026-12-27 15:17 +05 · RUN002 CP37-D · TL12 · Повтор №104 и интеграция обоих экспериментов TL

Linux x86_64, вход 22b0bf531a026393d40fde288ad0b5d4a4d86d24f1f3a7a997e693dacdd0a2bb, sha256sum -c 95/95. Дерево a03eb4b04793dcc2e520827c2ff588ea4b9c5d26. bash replay.sh restore, iso (исходный Live ZIP №104), matrix и отдельные return-matrix.py --baseline/--fixed rc=0. В неизменённом ядре 31749a4b5234735be26c9b12354eae5a533e6e64 модель даёт 80 контролей, 104 ложных PASS, 104 возврата после отмены и 112 удержаний. Утрата эталона после detach не мешала 7/7 и освобождению. После TL12-preview и TL12-contract на копии HEAD 80 штатных, 320 удержаний, contract-negative 6/6. Логи в experiments/run002/evidence/TL12-HOST. Это промежуточный код, новый Live не запущен. Далее связать Activate и bind, перепроверить точки записи и поздний отказ.

Ветка fix/intel-extreme-n150. Проверенный родитель ce2b6d1c9fbe84e46d9bf75944707def4f32b359. PHYSICAL HOLD.

## 2026-12-27 15:04 +05 · RUN002 CP37-D · TL12 · Повтор после правки теста · №104 HOLD

Родитель fc444e65105c6944fcdc7837a942405cd97214ab. [Дополнение к приёмке](experiments/run002/evidence/TL12-REVIEW104.md). Прототип в отдельной копии на Linux. Full Host и CP35 rc=0. BCS0 Host остановился на устаревшем текстовом условии, rc=1. Обновлена проверка, отклонены 6/6 отрицательных контролей. Полный повтор BCS0 Host rc=0, 945 исходных трасс совпали. В новой матрице исправлены 104 ложных успеха и 104 ошибочных освобождения, пройдены 80 чистых контролей и 320 удержаний. В ветке только документация. Далее исполнитель интегрирует и квалифицирует TL12, включая нативный Live. №104 не загружать.

## 2026-12-27 14:57 +05 · RUN002 CP37-D · Приёмка TL11 · Live №104 HOLD

**№104 на Chuwi не загружать.** [Заключение и проверка исправления](experiments/run002/evidence/TL12-REVIEW104.md). Входной HEAD 9d124b02c08dcd792b02155b5f60df6fbd929f8e, сборка 31749a4b5234735be26c9b12354eae5a533e6e64, SHA-256 ISO `827501d4463eb259809575f3afdfdd9feea407b01ac95fa4770ad6b352c2bc13`. На Linux повтор пакета, BCS0 Host, Full Host, CP35 и 945 штатных сценариев прошли. В матрице TL из 400 модельных сценариев при позднем изменении HWS, CSB или SQ получены 104 ложных HARDWARE_PASSED и 104 случая освобождения после отмены при несогласованных регистрах. В экспериментальном патче TL12 прошли 80 контрольных путей и 320 защитных удержаний. Это программные испытания. Последний физический журнал относится к №101.

Далее Coding Agent проверяет и интегрирует исправление, добавляет постоянные регрессии, проверяет новый Live и передаёт его TL. В этом коммите только журналы и заключение. В №104 и в рабочем коде ветки пробного патча нет. Аппаратные 2D, композиция, Iris и iHD не подтверждены.

## 2026-12-27 14:15 +05 · RUN002 CP37-D · TL11 · Образ №104 · автономная проверка и результаты 16 разделов

Сборка 31749a4b5234735be26c9b12354eae5a533e6e64, Actions 52084185169, ISO 323813376 байт, SHA-256 827501d4463eb259809575f3afdfdd9feea407b01ac95fa4770ad6b352c2bc13. https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169/artifacts/17966760646 и https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169/artifacts/17966561199 . На Linux x86_64 bash recheck.sh с обоими исходными ZIP и components №4 выполнен дважды после разбора инлайнинга, rc=0. 105 хешей, EFI/ESP, BFS, HPKG, уникальные ядро и 9 ELF, неизменные RC2, регистрационные пути и сбор диагностики статически проверены. Устранены неверные ожидания старой проверки относительно двух взаимоисключающих точек get_module, inlined GuC, часов и обеих MMIO-записей. Отклонены 1479 подмен GGTT, 16 изменений пути панели, 116 замен операндов, 19 подмен в копиях ELF отправки. Детали и пределы проверки в experiments/run002/evidence/TL11-104-REVIEW. M2–M8 изолированы, Iris и iHD не активны. Нет результата QEMU или Chuwi. Следующий шаг — независимая техническая приёмка по конкретному хешу. Требуется отдельное решение владельца для любой физической попытки. При допуске остаётся установить исходный режим, возможность GGTT v4, одну пару Copy и Fill и полный возврат памяти, DMA и экрана.

Ветка fix/intel-extreme-n150. Проверенный родитель 404ceefa9e38a14d38de6fb69a4c372dfbbee3dd. PHYSICAL HOLD.

## 2026-12-27 14:09 +05 · RUN002 CP37-D · TL11 · Скачаны артефакты Live №104, подтверждены SHA-256

GitHub Actions 52084185169, attempt 1, success, https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169 . Код 31749a4b5234735be26c9b12354eae5a533e6e64, tree b4fb434828dcd5ad86fb6636424e6f797d72d672. Локально unzip -tq и sha256sum обоих файлов rc=0. Live ZIP 17966760646, 323826183 байта, SHA-256 52e8d40539cd278964752cbf88aeb16b8d3bf07ec9009e02ce872f38de0d2cb9. Evidence 17966561199, 1338309 байт, SHA-256 0f14bff441e439789e20f91857fc6705a88a024b30b2856f37dc2c7aee34251e. Извлечённый ISO 323813376 байт, SHA-256 827501d4463eb259809575f3afdfdd9feea407b01ac95fa4770ad6b352c2bc13 совпал с SHA256SUMS. Сборка, RC2 и упаковка runner прошли. Первый локальный проверяющий скрипт ожидал отдельный вызов firmwareIdle, нативный компилятор встроил его и sampleClock, разнёс STORE для LOAD и SQ. Следующий шаг — проверить обе ветви, импорты, извлечение из образа и отрицательные контроли. Загрузки не было.

Ветка fix/intel-extreme-n150. Проверенный родитель f66716be309046ccea5172b448a21018e46257c3. PHYSICAL HOLD.

## 2026-12-27 14:05 +05 · RUN002 CP37-D · TL11 · Подготовка RenkuOS, 945 сессий и тесты библиотек

Linux. На 31749a4b проверены обе серии 812 + 133 командой sessions.py с --full, rc=0. В режиме только syslog разобраны 917 отказов, 28 положительных контролей без панели отвергнуты. Получена полная история 1bc93cc8, git describe дал hrev60072-3340-g1bc93. В отдельном дереве ОС stage-bcs0.sh и проверка файлов rc=0. Сохранены исходный отказ и повтор, результаты VA, FFmpeg и GmmLib в experiments/run002/evidence/TL11-HOST. На вспомогательном ELF локально обнаружены 12 из 12 изменений проверок отправки и отмены. Следующий шаг — применить проверку к скачанному модулю из №104, проверить изоляцию и нативный стек. Нативный результат в эту запись не включён.

Ветка fix/intel-extreme-n150. Проверенный родитель 55cb71499e6bb7cec3b21b3d7af6378f255d99be. PHYSICAL HOLD.

## 2026-12-27 14:00 +05 · RUN002 CP37-D · TL11 · Повтор на отдельном дереве сборки №104

31749a4b5234735be26c9b12354eae5a533e6e64. Linux, штатные run-bcs0-host-tests.sh и run-host-tests.sh, CP35 по входным данным TL, 248 проверок ссылок, оба теста мутаций кода rc=0. Время пяти вызовов модели, 32 пары, медиана 2,39 мс, p95 4,54 мс. Это тестовое время в RAM. Проверены GmmLib 6ea2f1d6, libva 217da1c2, публикация Media Kit из 1bc93cc8 и адаптеры с заголовками upstream FFmpeg 6.1.5 a44ab442. Все rc=0, VA backend не выбран. Сценарий подготовки ОС из shallow clone остановился на git describe, повторяется с историей. Следующий шаг — сверить нативные задания и разобрать образ, когда он будет доступен.

Ветка fix/intel-extreme-n150. Проверенный родитель 1014d5c9732908d05d923289bd3e0d51522750c3. PHYSICAL HOLD.

## 2026-12-27 13:53 +05 · RUN002 CP37-D · TL11 · GitHub Actions · CP37-D BCS0 Offline Pipeline №104

Сборка 52084185169 attempt 1 на 31749a4b5234735be26c9b12354eae5a533e6e64. https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169 Статус при записи in_progress. Следующий шаг — проверить все задания, SHA дерева, скачать оригинальные артефакты и сопоставить их с журналами. Ограничение на одну сборку сохраняется. Аппаратных действий нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 31749a4b5234735be26c9b12354eae5a533e6e64. PHYSICAL HOLD.

## 2026-12-27 13:53 +05 · RUN002 CP37-D · TL11 · BCS0 · регрессии на пяти границах и подготовка Live

Нативные компоненты №4 на 38c7333f22e58243b2053b9a319a8a24ba3c51b7, Run 52083522927 success, скачан 17964794169 SHA-256 3cdcdb1465902d88ef54120238f6800fad47b8f52b5faab0b5220c27cff4820c, локально подтверждены ELF, символы и хеши 8 файлов. Они изолированы от Live. Linux, tests/run002-vtd-native/check-{submission,return}-regression.sh на b556ee7, rc=0, 9/9 и 1/1 намеренных дефектов вызвали ожидаемые отказы. Повторные BCS и Full выявили неверное имя фазы при смене PTE между возвратом HWSP и курсора. Поставщик теперь фиксирует pte_restore и detach/pte. Пересобран блок regression из check.sh, 8/8 TL04 и 26/26 TL05, 26 проверок final capture, rc=0. Точные полные повторы продолжаются. В очереди нет активных сборок. Далее получить ID и SHA Live, проверить обе полные host серии, нативную сборку и ISO.

Ветка fix/intel-extreme-n150. Проверенный родитель b556ee7d218d4da62b00e5acea846a1c53abef00. PHYSICAL HOLD.

## 2026-12-27 13:50 +05 · RUN002 CP37-D · TL11 · Разделены потеря подтверждения LOAD и потеря допуска после записи

Первый Full выявил четыре отказа. В 28, 29 и 32 тестовый поставщик старого отчёта выдавал ссылку на чужой незавершённый модуль. В 51 подтверждённая запись с последующим отзывом ошибочно кодировалась как posting. Исправлены старый mock, фиксация этапа load и три валидатора. Linux, bash tests/run002-vtd-native/check.sh rc=0, случай 51 с attempt=1 posted=1 submitted=0, DMA на удержании. Новый режим разбора syslog без панели получил 804+113 отказов, отклонил 8+20 успешных записей, оригинальные 133 TL10 через --legacy-return прошли. Далее проверить обе полные серии и мутации функциональных условий.

Ветка fix/intel-extreme-n150. Проверенный родитель d952d325610041986373185b3582db77796b4ebe. PHYSICAL HOLD.

## 2026-12-27 13:47 +05 · RUN002 CP37-D · TL11 · BCS0 · пять записей, остановка, возврат, диагностика

Реализована защита каждого store с финальной проверкой времени, удержание восьми записей SQ, восстановление под STOP, ранний отказ legacy, отдельный снимок по SID, CLI, syslog и анализаторы. Установлены причины 7–12. На Linux с UBSan в bash tests/run002-vtd-native/check.sh --with-joined прошли серии 812 и 133, в том числе 20 отмен по времени с возвратом 7/7, 4 неопределённых LOAD под удержанием, 8 контрольных пар и 4 отказа legacy. 43 мутации отчётов отклонены. Ранее TL10 LegacyCleared иногда проходил, но предсказать CTL после LOAD нельзя. Старые результаты сохранены в исходном контроле. Исправлен mockIoctl для необязательного расширения. Остальные части обеих host-серий ещё выполняются. Следующий шаг — проверить мутации кода, завершение хостовых тестов и сборку компонентов №4.

Ветка fix/intel-extreme-n150. Проверенный родитель 4e16ebce935a92333b9e12a82271187c6aa88c00. PHYSICAL HOLD.

## 2026-12-27 13:47 +05 · RUN002 CP37-D · TL11 · GitHub Actions · N150 isolated native components №4

Сборка 52083522927 attempt 1 на 38c7333f22e58243b2053b9a319a8a24ba3c51b7. https://github.com/Cadiocto/Haiku-GPU/actions/runs/52083522927 Статус при записи in_progress. Следующий шаг — проверить все задания, SHA дерева, скачать оригинальные артефакты и сопоставить их с журналами. Ограничение на одну сборку сохраняется. Аппаратных действий нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 38c7333f22e58243b2053b9a319a8a24ba3c51b7. PHYSICAL HOLD.

## 2026-12-27 13:46 +05 · RUN002 CP37-D · TL11 · Изолированные компоненты RenkuOS

Сверка прямого поворота видео и поворота при выдаче, возврат DesktopQueue и порча адреса PPGTT в кольце добавлены к NativeSurfaceCheck. Проверяются символы архива. bash experiments/run002/integration/check-host.sh, Linux, rc=0, 11 объектов и две CPU конфигурации. Удалённая очередь свободна. Следующий шаг — n150-components.yml, без упаковки и загрузки.

Ветка fix/intel-extreme-n150. Проверенный родитель 4a82e58776750171e7f79eb40e6c381b404830c6. PHYSICAL HOLD.

## 2026-12-27 13:46 +05 · RUN002 CP37-D · TL11 · BCS0 · закрытие попытки до LOAD

Добавлено отдельное состояние Withdrawn с подтверждением от единственного поставщика MMIO и потреблением точного билета. Отказ без такого подтверждения удерживает память. После успешного write32(LOAD) потеря владения исключает сам вызов отмены. CopyJob сохраняет наблюдение CSB/данных для объяснения ожидания. Linux, g++ -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all tests/run002_dispatch.cpp experiments/run002/BcsDispatch.cpp, запуск rc=0. Включены все пять границ, отказ после принятого LOAD, устаревшие билеты и запрет повторной отмены. Проверка CP35 и 248 проверок закреплённого module.cpp rc=0. Первый BCS host остановился на устаревшем mockIoctl пятым чтением, исправляется вместе с новым CLI. Далее сборка компонентов и проверка строгого поставщика на модели.

Ветка fix/intel-extreme-n150. Проверенный родитель defd335f56f807f0e523a2b6de9eea7b6a6e40ac. PHYSICAL HOLD.

## 2026-12-27 13:45 +05 · RUN002 CP37-D · TL11 · M4–M5 · кольцо RCS и EGL

При arm независимо синхронизируются VM и глобальные страницы. При завершении проверяется всё неизменяемое кольцо, включая адрес пакета и заполнение. Изменяемый контекст исключён. Исправлена пропущенная ссылка sizeof(packet) при компиляции. Linux, tests/run002_pinned_rcs.cpp GCC 17-режим UBSan и bash experiments/run002/rcs/test-egl-reference.sh с закреплёнными Khronos EGL/OpenGL registry, rc=0. EGL 1.5, OpenGL 4.5 Mesa 25.0.7 llvmpipe, 64 выдачи с шагом 4800, 192 отрицательных контроля. Iris не загружен, RCS и аппаратное 3D не публиковались. Далее собрать изолированные компоненты RenkuOS.

Ветка fix/intel-extreme-n150. Проверенный родитель f31cf79f33d95edf5ff11289aa5564f926160c65. PHYSICAL HOLD.

## 2026-12-27 13:43 +05 · RUN002 CP37-D · TL11 · M6–M7 · поворот NV12 и P010 при выдаче

Прямое преобразование CPU в B_RGB32 с поворотом 0/90/180/270 и проверками границ и владения. Linux, FFmpeg 7.1.6, bash experiments/run002/media/test-surface-queue.sh и --panel, затем bash experiments/run002/integration/check-host.sh, rc=0. 48 декодированных кадров с PTS, 384 конверсии и дополнительно 64 полноразмерных, H.264, HEVC, VP9, AV1, BT.601/709, pitch 4800. Проверены 11 объектов host, обе реализации вывода. LeakSanitizer под ptrace отказал, ASan/UBSan с detect_leaks=0 прошли, утечки этой проверкой не исключены. iHD и VDBox пока не активны. Далее добавить в кросс-сборку проверку нового интерфейса и согласования PPGTT.

Ветка fix/intel-extreme-n150. Проверенный родитель 19643e47bd1ccf55a037a761e65a7889a94c4ec5. PHYSICAL HOLD.

## 2026-12-27 13:40 +05 · RUN002 CP37-D · TL11 · M2–M3 · синхронизация выдачи кадра

DesktopQueue удерживает одну поверхность до подтверждения выдачи или отмены. Поддержаны повреждённые области, поколение отображения, повтор отложенной выдачи, перекрывающиеся операции, поворот и CPU fallback после неверного результата. Linux, bash tests/run002-tiled/check.sh и python3 -B tests/run002_app_server_adapter.py повторно rc=0. В модели render-v1 через CopyJob проверены 17 плиток с переходом 7 плиток на CPU. Двухпоточная выдача 192/192 кадров, отдельно TSAN и 128 гонок отмены. Замер CPU без инструментирования, p95 4974/5083 мкс для 90/270°, не частота панели. Компонент изолирован от загрузочного M1. Далее нативная сборка компонентов и контроль единственной публикации Live.

Ветка fix/intel-extreme-n150. Проверенный родитель 061b2e37aaceb69bceba1b6aa2cb5bfde007f0d3. PHYSICAL HOLD.

## 2026-12-27 13:39 +05 · RUN002 CP37-D · TL11 · Проверка аппаратного контракта

Сверены Intel Gen12 PRM том 8 стр. 3, 10–11, i915 6.18, Xe, FreeBSD, Haiku, RenkuOS, R5, air/OS и порт N100. Источники и пределы применимости собраны в experiments/run002/research/TL11-PUBLICATION.md. SQ сохраняет восемь записей, команда LOAD публикует очередь. Перезапись после попытки LOAD отмену не доказывает. Для legacy с CTL=1 отсутствует доказанный переход назад. До активации DMA требуется отдельный отказ при любом исходном legacy. Проверка ссылок внутри проекта и git diff --check, Linux, rc=0. Далее проверить на стенде пять точек MMIO, штатную остановку и возврат при отмене. Реальные GFX_MODE и EL_STATUS Chuwi неизвестны.

Ветка fix/intel-extreme-n150. Проверенный родитель bfb710f388341788916e5d4b97e5defa3c5b0e4c. PHYSICAL HOLD.

## 2026-12-27 13:30 +05 · RUN002 CP37-D · TL11 · Воспроизведены дефекты №103

Входной ZIP SHA-256 152632b87f847f37267a3e633c2f07c9664f292e26631109dd104f5a23fb1bd2, sha256sum -c 38/38. GitHub c1cd64c, дерево 91e9e45558ab2c5bbe177cfb7c3b4c1e7d510ddd, fast-forward с TL10 и fsck rc=0. Linux x86_64, replay-103.sh receipts и all на исходниках bc9a915c99074d20b76657351d104057b7988ddb rc=0. В 40/44 опытах записан LOAD, после первой правки 0/44, но все 44 удержали DMA и панель. В legacy при остаточном CTL=1 два отказа после LOAD. Временный запрет legacy возвращает экран ценой двух ранее успешных сценариев. В шести случаях 7–12 идентичны наблюдаемые данные. Протокол в evidence/TL11/repro-103.log. №103 HOLD, последнее железо №101 BLOCKED. Далее разделить стадии и проверить отмену только с доказанной неизменностью владения и очереди до LOAD.

Ветка fix/intel-extreme-n150. Проверенный родитель c1cd64cfd7416f111a4417362939df46198e7fda. PHYSICAL HOLD.

## 2026-12-27 12:56 +05 · RUN002 CP37-D · приёмка TL10 · №103 HOLD · следующий этап TL11

[Решение и воспроизведение](experiments/run002/evidence/TL11-REVIEW103.md). Live №103 из bc9a915c99074d20b76657351d104057b7988ddb не загружать. Код TL10 на 74878cf70f03e46a33464ae01b541a264c14ca7e сохранён. BCS0 Host, Full Host, CP35 и повторная проверка ISO на Linux прошли, rc=0. Исправление возврата собственного CTL=1 в execlists подтверждено на модели.

Новые тесты на №103 дали 40 записей LOAD при 44 изменениях состояния перед отправкой. Пробная правка дала 0/44, штатные контроли 4/4. После четырёх слов дескриптора при потере подтверждения остаётся карантин. В legacy при CTL=1 исходная версия останавливается после LOAD с временным DMA и удержанием экрана. Режим Chuwi неизвестен. Продолжить с TL11, команда комплекта — `bash replay-103.sh all`. Согласовать безопасную отправку, раннюю проверку legacy, возврат ресурсов и диагностику. M1 на железе и аппаратные M2–M8 ещё не подтверждены.

## 2026-12-27 00:44 +05 · RUN002 CP37-D · TL10 · Итоговый повтор №103 из экспорта Git

Независимый локальный повтор по README из TL10-103-REVIEW, Linux x86_64, git archive bc9a915c99074d20b76657351d104057b7988ddb, bash recheck.sh. Основной запуск с 8 компонентами rc=0. При отдельном повторе процесс получил SIGKILL (137), причина сигнала не установлена. После удаления временных дубликатов образа повтор с теми же данными из чистого экспорта rc=0. Суммы и результат в evidence/TL10/clean-replay.txt. Из девяти ELF №103 изменились n150_offscreen_review, n150_platform_46d4_contract и n150_run002, шесть совпадают с №102, включая оба RC2. Ветка после публикации перепроверена через fetch и GitHub, дерево 04ed54a25279f3bb5911b5794d0ce588306fd766. Загрузка и установка не выполнялись.

Передача №103 на независимую техническую приёмку. [Run 51996289212](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212) SUCCESS, [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212/artifacts/17930229327), ISO 323813376 байт, SHA-256 bd38c0cbf4ce95e1186bc2a52d49f816473f8187819608d704d4fe3f0fc4a972. Результат M1 на Chuwi неизвестен. Исходный legacy при остаточном CTL=1, чужое кольцо или утрата владения остаются основаниями отказа. M2–M8 изолированы. Следующий шаг — решение TL по точному SHA-256. Нужны данные о семи позициях GGTT, завершении пары, восстановлении DMA и панели из одной сессии владельца.

Ветка fix/intel-extreme-n150. Проверенный родитель 8da2340c360e2e8b50274eeabfcd16ce1d641992. PHYSICAL HOLD.

## 2026-12-27 00:41 +05 · RUN002 CP37-D · TL10 · Live №103 · проверка образа пройдена, передача на независимую приёмку

Сборка bc9a915c99074d20b76657351d104057b7988ddb, [Run 51996289212](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212), attempt 1 SUCCESS. ISO SHA-256 bd38c0cbf4ce95e1186bc2a52d49f816473f8187819608d704d4fe3f0fc4a972, 323813376 байт. Linux x86_64, Python 3.12, binutils. bash inspect/recheck.sh с Live ZIP и диагностикой rc=0. Повторно сверены 105 сумм, EFI/ESP, GOP, ядро, BFS, 26 активных HPKG, девять ELF с RC2 и UserBootscript. Отдельно проверены 34 места вызова возврата, две встроенные проверки STOP и покоя, 108 позиций ABI и 1479 подмен инструкций. Переход на фактические регистры и хеш capture №103 отражён в experiments/run002/evidence/TL10-103-REVIEW/README.md. Модель 133/133. Компоненты №3 проверены отдельно, M2–M8 не активированы в Live. Последний физический результат №101 BLOCKED, №102 HOLD. QEMU и запуск на Chuwi не выполнялись. Первый следующий шаг — независимая техническая приёмка №103 для этой суммы. Нужны данные о выдаче семи позиций GGTT, фактическом состоянии BCS0, возврате VT-d, сохранности панели и очистке. Без допуска TL и решения владельца не загружать.

Ветка fix/intel-extreme-n150. Проверенный родитель b5b281075b1deb4f7e6a909488f9dc033eaba6d9. PHYSICAL HOLD.

## 2026-12-27 00:37 +05 · RUN002 CP37-D · TL10 · Live №103 собран и скачан

Actions [51996289212](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212) attempt 1 SUCCESS, job 160765794146, 16/16, n150-live.yml@bc9a915c99074d20b76657351d104057b7988ddb. Git tree 5e08093c05861bc33f51b4e3667e014e02d022e3. Получены [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212/artifacts/17930229327) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212/artifacts/17931605885). Linux x86_64, сверка размеров и SHA-256 по GitHub, unzip -tq обоих rc=0. Извлечённый ISO 323813376 байт, SHA-256 bd38c0cbf4ce95e1186bc2a52d49f816473f8187819608d704d4fe3f0fc4a972 совпадает с файлом runner. Суммы в evidence/TL10/live-103.sha256. Проверка патча, Git ancestry и исходников сборки rc=0. Далее сверить исполняемый код, состав образа и путь возврата. QEMU и физическая загрузка не выполнялись.

Ветка fix/intel-extreme-n150. Проверенный родитель 430b6cdf77d58ca5d9fa877276a7a45b7b8f19a1. PHYSICAL HOLD.

## 2026-12-27 00:34 +05 · RUN002 CP37-D · TL10 · Регрессия реального capture №101 и повтор Full Host

Linux x86_64. SHA-256 исходных журналов №101 4/4. python3 -B tests/run002-probe-stack/test-owner101.py . <private-dir> rc=0, /bin/sh и Bash, EARLY/RUN002 побайтово, ROUTE восстановлен, syslog совпадает, BLOCKED сохранён. Личные данные не публикуются. run-host-tests.sh на 9a53be8 rc=0, cmp всех 133 синтетических сессий с исходниками №103 rc=0. Хеши в evidence/TL10/qualification-extra.txt. В дорожной карте разделены M1–M8, модель и целевое устройство. Run 51996289212, bc9a915c99074d20b76657351d104057b7988ddb, прошёл host, CP35 и staging, началась нативная сборка. Проверить завершение и артефакты. №102 HOLD. Физических результатов TL10 нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 9a53be813afac45e8f623d5c82adab09639af4d2. PHYSICAL HOLD.

## 2026-12-27 00:28 +05 · RUN002 CP37-D · TL10 · Передача трёх плоскостей AVFrame в очередь плеера

Добавлена упаковка YUV420P и YUV420P10LE в NV12 и P010 для уже декодированных кадров SDR. Проверяются плоскости, цветовой формат, верхние биты 10-разрядных данных и перекрытие последней плоскости с назначением до записи. Для ограниченного диапазона матрицу по-прежнему выбирает вызывающая сторона. Код плеера изолирован от однократного Live и не меняет ни один из 99 файлов компонентов.

Linux, test-surface-queue.sh с n6.1.5 rc=0. 48 кадров из восьми программных потоков, четыре сочетания формата буфера и цветовой матрицы на каждый кадр, 192 проверки вывода. В отрицательном тесте 5×3 исправлен индекс последнего U в эталоне с 17 на 20. ASan с отключённым LSan и UBSan rc=0. Новый Full запущен дополнительно для этой ветви кода. №103 на SHA bc9a915c99074d20b76657351d104057b7988ddb (51996289212) прошёл обе проверки host, CP35 и staging, сейчас этап нативной сборки. Далее проверить статическую связь кода возврата в реальном образе.

Ветка fix/intel-extreme-n150. Проверенный родитель 671a6a0348d0d95c2ef7089485c5661857c6b268. PHYSICAL HOLD.

## 2026-12-27 00:23 +05 · RUN002 CP37-D · TL10 · Независимый эталон OpenGL для сцены RCS

Вне сборки Live №103 добавлен тест rcs/test-egl-reference.sh. На Linux с закреплёнными Khronos EGL-Registry и OpenGL-Registry, GCC 14.2, UBSan, EGL 1.5 и OpenGL 4.5 Mesa llvmpipe rc=0. Вершины получены из stageMappedRcs, выполнены 64 чтения BGRA через два PBO и GLsync. Проверены все пиксели и 192 случая старого изображения. Во всех кадрах нативный RCS остался Pending. Результат в evidence/TL10/egl-host.log. Iris на целевой ОС не запущен. Образ и набор исходников работающего раннера зафиксированы на bc9a915c99074d20b76657351d104057b7988ddb. Запуск 51996289212, попытка 1, этап 1 в работе. Следом проверка результатов CP35, нативной сборки и образа.

Ветка fix/intel-extreme-n150. Проверенный родитель c910c5ae07f03fdb2425936e0d5539aabd3edfbc. PHYSICAL HOLD.

## 2026-12-27 00:21 +05 · RUN002 CP37-D · TL10 · Сборка Live №103 зарегистрирована

GitHub Actions Run ID 51996289212, попытка 1, SHA bc9a915c99074d20b76657351d104057b7988ddb, статус in_progress. https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212
Push в n150-offline-pipeline.yml вызывает n150-live.yml на том же SHA. Другая production-сборка отсутствует. Следом проверка фактических этапов и двух архивов, при отказе разбор первичного лога. Аппаратной приёмки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель bc9a915c99074d20b76657351d104057b7988ddb. PHYSICAL HOLD.

## 2026-12-27 00:21 +05 · RUN002 CP37-D · TL10 · Кандидат Live после локальной квалификации

Linux x86_64, GCC 14.2, UBSan. Полные run-bcs0-host-tests.sh и run-host-tests.sh rc=0. Побайтово совпали 133 возврата на двух стендовых прогонах, 233/233 перехода VT-d, проверки V1–V4 и scan4 пройдены. CP35 paths и replay rc=0, проверка 248 случаев ссылок по закреплённому module.cpp rc=0. Включена проверка шести точек возврата в ELF, 11 модульных тестов и отрицательный контроль по старому бинарнику №102 прошли. Суммы первичных результатов в evidence/TL10/host.sha256. Компоненты №3 проверены отдельно. Публикация запускает единственную проверку Live. Далее немедленно записать ID, SHA и попытку, проверить нативные выходы и скачать образ при успехе.

Ветка fix/intel-extreme-n150. Проверенный родитель 86ff8f58bfb52bb5fe7fa31c36b46a82404ad050. PHYSICAL HOLD.

## 2026-12-27 00:18 +05 · RUN002 CP37-D · TL10 · FFmpeg, libva, GmmLib и точные исходники ОС

В отдельные каталоги получены закреплённые версии RenkuOS, FFmpeg n6.1.5, Intel libva 2.22.0 и GmmLib 22.5.5. После выбора доверенного CA рабочего Git все четыре SHA проверены. Повтор stage.py на исходниках ОС 1bc93cc8 и побайтовое сравнение STAGED.sha256 с №3 дали 99/99. Патчи Media Kit и renku-vaapi применимы. Linux, GCC 14.2, rc=0 для test-frame-publication, libva/test-host, test-video-pump и test-vaapi. Для двух последних использованы собранные заголовки n6.1.5.

Добавлен тест с настоящей libavutil.a этой версии. test-surface-queue.sh с путём FFmpeg rc=0. 48 программно декодированных кадров, 96 публикаций в двух матрицах с очисткой и освобождением AVFrame до преобразования. Для gmmlib/test-host.sh восстановлены цели компиляции GmmLib, limits.h и SSE4.1 после отказов ручной сборки C и C++. Повтор на чистом экспорте rc=0, 8 вариантов линейной поверхности до 3840×2160. См. evidence/TL10/upstream-host.txt. Нативный декодер ещё не подключён. Следом запуск Live после окончания обеих квалификаций.

Ветка fix/intel-extreme-n150. Проверенный родитель b12d3b0ac06d6cc5dbfaa08133d8784963cb3996. PHYSICAL HOLD.

## 2026-12-27 00:14 +05 · RUN002 CP37-D · TL10 · Компоненты №3 проверены, отрицательный контроль возврата

GitHub Actions 51994897048, попытка 1, SHA 5c51e541273fb6b65b4c826ead5cb9f74a7ff64e. Native-components SUCCESS. Скачан артефакт 17930826084 (1693366 байт), SHA-256 167c77fad42b9b8f25ce0cf293c7e7cc5b82f6f3d5e32e1916515639c9808c7b. Проверены восемь файлов и семь переходов app_server по дизассемблеру, определениям и релокациям. См. evidence/TL10/components-3.txt. Код компонентов в M1 не установлен.

Новая регрессия tests/run002-vtd-native/check-return-regression.sh . вернула 0. Повтор старого критерия CTL на текущем коде блокирует возврат при 7/0, тест ловит намеренную ошибку. В BCS0 host rc=1 на сравнении текстового sizeof CopyJob, 17392 → 17400 после добавления указателя park. Вынесен только размер внутреннего объекта в stderr. check-probe.sh и проверка открытия двух CLI прошли на Linux, оба варианта модуля, размеры, CAP/ECAP и побайтовое сравнение отчётов сохранены. Параллельный повтор Full прерван завершением общей оболочки, первый Full rc=0. Запущены оба полных прогона отдельными процессами. Далее проверить их окончание и новую проверку ELF перед Live.

Ветка fix/intel-extreme-n150. Проверенный родитель d99cb65e0c5c8c099c9ccfdb5b1d1361d4af3065. PHYSICAL HOLD.

## 2026-12-27 00:09 +05 · RUN002 CP37-D · TL10 · Компоненты №3 в очереди GitHub Actions

Run ID 51994897048, попытка 1, SHA 5c51e541273fb6b65b4c826ead5cb9f74a7ff64e, дерево 0cb0c66cf4b36b4631dc562ffeb0a0f5c9f709e9, статус queued. https://github.com/Cadiocto/Haiku-GPU/actions/runs/51994897048
Нативный результат ещё неизвестен. Обновлены ограничения и протоколы M4–M7 в rcs/LIFECYCLE.md и media/SURFACE-QUEUE.md. Далее проверить архив и связность вызовов. До завершения Live не запускается.

Ветка fix/intel-extreme-n150. Проверенный родитель 5c51e541273fb6b65b4c826ead5cb9f74a7ff64e. PHYSICAL HOLD.

## 2026-12-27 00:09 +05 · RUN002 CP37-D · TL10 · Нативная сборка изолированных компонентов

Интеграция проверяет override CopyRect, путь CPU при отказе и наличие новых символов в архивах. Linux, ручная проверка stage.py по точным файлам drawing с отдельным Jamfile-заглушкой дала 99 позиций, sha256sum rc=0. Повтор integration/check-host.sh, media/test-surface-queue.sh rc=0. В дополнительной группе ASan и UBSan пройдены, LeakSanitizer недоступен из-за ptrace. Выбран только триггер n150-components.yml. В момент проверки других запущенных сборок нет. Следующий шаг — сверить номер и SHA, затем загрузить файлы и проверить символы app_server.

Ветка fix/intel-extreme-n150. Проверенный родитель eff9b1e032ac6fdaf7fce3e280f7cbddf0135560. PHYSICAL HOLD.

## 2026-12-27 00:08 +05 · RUN002 CP37-D · TL10 · Поверхности NV12 и P010 до смены кадра

Очередь проверяет владение слотами и перекрытие буферов. Добавлен путь CPU AVFrame → свободная поверхность → B_RGB32 с ограниченным диапазоном BT.601/709 → подтверждённая смена кадра. Проверяются обновление часов после преобразования, поздние кадры, seek и снятие последней поверхности. Новый код плеера проверен с моделью AVFrame. Он ещё не подключён к установленному Media Kit.

Linux, g++ UBSan, run002_linear_surface и run002_media rc=0. media/test-surface-queue.sh rc=0, FFmpeg с -hwaccel none, 48 кадров из восьми программных потоков H.264, HEVC, VP9 и AV1. VDBOX, iHD, Iris и аппаратный вывод не проверены. Изолированная integration/check-host.sh rc=0, 11 объектов и два CPU-варианта. Подтверждён повторный check-capture-refs.py rc=0, все 26 проверок освобождения. Далее сборка восьми компонентов в GitHub Actions отдельно от Live. Обе локальные квалификации запущены снова на зафиксированном исходном коде.

Ветка fix/intel-extreme-n150. Проверенный родитель 994ec4cb4836bda863042a358138843b092b1da4. PHYSICAL HOLD.

## 2026-12-27 00:07 +05 · RUN002 CP37-D · TL10 · Повторное чтение частной PPGTT и передача CPU-буфера

PinnedRcsMemory перед принятием результата синхронизирует всю VM и повторно сверяет дерево, scratch и неизменяемые команды. В BufferLab введены CPU_PUBLISH и CPU_RELEASE с серийным номером и отзывом отображения, запретом записи и FREE. Старые ABI сохранены. Клиент проверяет передачу через dup, закрытие первого fd, устаревшее подтверждение. Это пока CPU, без GEM, GPU fence и Iris.

Linux, g++ и UBSan. Этапы RCS в run-host-tests.sh пройдены, tests/run002-buffer-lab/check.sh и integration/check-host.sh rc=0. В BCS0 пройдены --with-joined, TL04 и TL05. Следующая проверка check-capture-refs.py упала при компиляции из-за двух значений имени Fault в инжектируемой фикстуре. Указано полное имя ringTest::Fault, идёт повтор. Отдельная модель 248 проверок ссылок не включает эту вставку. Далее завершить очередь показа и нативно собрать изолированные компоненты.

Ветка fix/intel-extreme-n150. Проверенный родитель 36fc9b35eb37d6e403fce1317d709d6225a95a6d. PHYSICAL HOLD.

## 2026-12-27 00:06 +05 · RUN002 CP37-D · TL10 · Поверхности и прокрутка вне экрана

Для изолированной сборки M2–M3 BitmapDrawingEngine получает CopyRect с пересечением двух областей, проверкой pitch и длины. Результат собирается отдельно и переносится при полном успехе. Отказ возвращает исходную поверхность в штатный CPU-путь. Сервис держит собственный буфер до завершения и отвязки, исключая запись в освобождённый буфер закрытого клиента. Fill требует свежей записи. Изменения не включают цикл отправок в M1.

На Linux git apply --check --whitespace=error-all по пяти файлам drawing закреплённой ОС, python3 -B tests/run002_app_server_adapter.py и bash tests/run002-tiled/check.sh rc=0. В модели 2046 LOAD, 8 вариантов перекрытия и обрезки, 5 откатов, 128 повторных фиксаций. CPU 90°/270° в двух режимах, все 128 кадров совпали с полным пересчётом. Время в evidence/TL10/desktop-host.txt, без измерения обновления матрицы. Следом проверка изолированных нативных компонентов, M1 ещё на квалификации.

Ветка fix/intel-extreme-n150. Проверенный родитель 9a8d409541420da44e86f35b56df096f049858a1. PHYSICAL HOLD.

## 2026-12-27 00:06 +05 · RUN002 CP37-D · TL10 · Возврат VT-d после единственного LOAD

Исправлен неверный повтор входной проверки CTL после завершения собственного контекста. Добавлены проверка принадлежности и поколения, явное назначение park, STOP до отвязки HWSP и GGTT, повторные проверки CSB, данных и покоя. Ошибки возврата фиксируются в dma_restore. На обнаруженной смене START при отвязке исправлена потеря первой причины. Неопределённый исход удерживает страницы. Для перехода к исходному legacy с оставшимся CTL=1 безопасный протокол не подтверждён, действует отказ. Подробности и источники в research/TL10-GEN12.md и kernel/VTD-TAKEOVER.md.

Linux host, UBSan. tests/run002-vtd-native/check.sh --return-only и разбор --return, rc=0. 10 штатных, 27 отказов, 96 размещений (12 штатных и 84 отката), 133 SID через V1–V4, файлы и syslog. Сводка в evidence/TL10/return.txt. Контроль модулей 248, CP35 paths и replay rc=0. Предварительный --with-joined вернул 2 в конце при изменении запущенного скрипта. bash -n rc=0, чистый повтор в составе BCS0 и Full запущен. Push вызывает n150-live.yml на том же SHA через локальный workflow_call, блокировка общая с компонентами. Следом проверка интеграции app_server и очередей. Нативной и физической проверки TL10 пока нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 3ddfbd9b089c8453979a0e10d24e46c883759c2d. PHYSICAL HOLD.

## 2026-12-26 23:58 +05 · RUN002 CP37-D · TL10 · Проверка scan4 в обоих анализаторах

Обе проверки учитывают категории, число серий, ширину незавершённого окна, позицию guard, сброс счётчиков окна при проверке времени и необходимый контекст для no_aux. Правила выдачи памяти сохранены. На Linux тесты python3 -B tests/run002-probe-stack/test-route-tl10.py с bcs-final.va и bcs-final.va.cold и test-scan4-arithmetic.py дали rc=0. В experiments/run002/evidence/TL10/reports-own*.log 20 положительных, 25 отрицательных сессий и 1743 допустимых агрегата через Python, sh и Bash. Исходные контрпримеры больше не проходят, 76/76 согласованных модельных сессий сохранены (repro/diagnostics.py TL10).
Следующий шаг — связать подтверждённую остановку BCS0 с возвратом DMA и повторить оба набора тестов с изменённой нативной цепочкой. №102 HOLD.

Ветка fix/intel-extreme-n150. Проверенный родитель bae83795024d7594d27afc6cc01e93cdfc122be6. PHYSICAL HOLD.

## 2026-12-26 23:52 +05 · RUN002 CP37-D · TL10 · Повтор отказа возврата на №102

Проверены 47/47 записей SHA256SUMS входа TL10 и дерево c7f8784aecd545c9a76af80a2d493f60d18c68a9. На Linux с G++ и UBSan выполнен bash tl10/replay-102.sh "$PWD/repo" all, rc=0. Вход 19c5c7390d9febb78b738943d5a328faaf4fa52a. Выжимка экспериментов в experiments/run002/evidence/TL10/baseline.txt. В каждом проходе Inherited и Mixed с CTL=1 дошли до GGTT 7/7 и ENGINE_PARK_REJECTED с удержанием временного корня. Четыре контроля вернули исходный DMA. Изменение метки стадии не вернуло домен. На старом алгоритме раскладки 12/12 и частичные откаты 84/84, два противоречия диагностики приняты при 76 согласованных сессиях.
Следующий шаг — подтвердить полную остановку собственной работы до отвязки HWSP и GGTT, сохранить STOP при смене корня и проверить первую ошибку без потери карантина. №102 остаётся HOLD, физической попытки не было.

Ветка fix/intel-extreme-n150. Проверенный родитель a7aab3920b3a3d3b1f49924f334da872c9b329b9. PHYSICAL HOLD.

## 2026-12-26 23:43 +05 · RUN002 CP37-D · приёмка TL09 · №102 HOLD · следующий этап TL10

[Решение TL и воспроизведение](experiments/run002/evidence/TL10-REVIEW102.md). Live №102 из 19c5c7390d9febb78b738943d5a328faaf4fa52a проверен, загружать нельзя. Итоговый код TL09 на a5e80f4a5ea618269be3b94c8c07c302f31680b4 сохранён. BCS0 Host, Full Host, CP35 и повтор проверки ISO прошли на Linux, rc=0. Дополнительные размещения GGTT прошли 96/96.

В 2 из 2 опытов модели с сохранённым RING_VALID после одной отправки восстановлены 7/7 записей GGTT, но временный домен DMA остался активен, ENGINE_PARK_REJECTED и QUARANTINED. Все 4 контроля прошли. На Chuwi это состояние не измерялось. Дальше исправить возврат собственного контекста BCS0, стадию отказа и две проверки отчётов. Команда из комплекта TL10 — `bash replay-102.sh /путь/к/Haiku-GPU all`. M1 открыт. M2–M8 пока без аппаратного подтверждения.

## 2026-12-26 23:09 +05 · RUN002 CP37-D · TL09 · Live №102 · пакет для независимого ревью, физический HOLD

Готовый кандидат M1 — [Actions №102](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088), attempt 1, SHA 19c5c7390d9febb78b738943d5a328faaf4fa52a, дерево 00ab00a0cc0c660ff4a398810a067601c4a441e3. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088/artifacts/17927021386) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088/artifacts/17926703723). Извлечённый ISO 323813376 байт, SHA-256 fccd25acabaae6d0f5c99f615c7bf956859a4eceb1210c4ffb1063851af1b082. Это единственный рассматриваемый кандидат. Лимит загрузки №101 исчерпан.

Статические проверки образа прошли повторно, rc=0. Извлечены BOOTX64, BFS, активные HPKG, девять целей и ядро. Проверены 26 пакетов, 409 пользовательских и 176 системных ELF, 1410 связей, RC2, регистрация автосбора в файлах и отсутствие второго владельца Intel. Для двух ветвей ioInvalidate проверены машинные вызовы и контроль соседей. 1413/1413 искажений отклонены, отдельно 93/93 подмен операндов. Команды, первичные квитанции и ограничения в experiments/run002/evidence/TL09-102-REVIEW. Повторные BCS0 Host, Full Host и integration/check-host.sh после последних правок rc=0.

Независимый набор M2–M8 [Actions 51986655624](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51986655624), attempt 1, SHA 8e4fa085eb6973f95e1eaaeee1c9ad825960022a, 8/8 нативных файлов подтверждены. Он не меняет испытание №102. Настоящие многократные операции, интеграция композиции, RCS, Iris и аппаратного видеодекодирования открыты. Вся разработка сохранена в той же ветке, производственных сборок в работе нет.

Первая открытая проверка — фактический результат перехода владения и размещения на Chuwi. Автоматическая попытка запускается уже при загрузке. До отдельного допуска TL конкретной суммы и решения владельца не загружать. После разрешённого испытания проверить один комплект командой python3 -B experiments/run002/kernel/classify-candidate.py RENKU-N150-RUN002.txt --early RENKU-N150-EARLY.txt --route RENKU-N150-ROUTE.txt --syslog syslog. Сопоставить scan4, выдачу, факт одной отправки, данные обеих операций, исходные 7/7, DMA, кадр и ссылки. При неопределённости не повторять загрузку. Единственный установленный физический результат пока относится к №101.

Ветка fix/intel-extreme-n150. Проверенный родитель e727018593568ed4e3d836f1a7c2c73890c52529. PHYSICAL HOLD.

## 2026-12-26 23:07 +05 · RUN002 CP37-D · TL09 · M2–M8 · нативная сборка №2 прошла

[Actions 51986655624](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51986655624), attempt 1, SHA 8e4fa085eb6973f95e1eaaeee1c9ad825960022a, дерево 2219fe0b418d8ec5dbdaf1419f364e0fdfde626c. Исправление скрытых перегрузок подтверждено. [ZIP 17926483064](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51986655624/artifacts/17926483064) 1685424 байта, SHA-256 ebf8ac5d4294ea2b99fab8d5c5ed9f7cfcc29c4e22c94847157d1449a6eda6af, по метаданным доступен до 26 марта 2027, 18:01:55 UTC.

Проверено повторным извлечением 8/8 нативных файлов. Через PLT реального app_server подтверждены clipping, вход в адаптер, вызов TiledRenderer::fill и резервный DrawingEngine::FillRect. Для шести отдельных ELF и провайдеров ISO статические импорты разрешаются. Две библиотеки проверены по объектам и символам. Подробности в experiments/run002/evidence/TL09-COMPONENTS. Модули не установлены, служба и приложения на устройстве не запускались. Следующий шаг — завершить отрицательные проверки связности №102 и сверку содержимого повторно извлечённого ISO.

Ветка fix/intel-extreme-n150. Проверенный родитель 0863d0cdab72ef50f5f4de272ac2b0a00e1c811f. PHYSICAL HOLD.

## 2026-12-26 23:02 +05 · RUN002 CP37-D · TL09 · M2–M8 · нативные компоненты · Actions №2

Запущен [GitHub Actions №2](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51986655624). Run ID 51986655624, attempt 1, SHA 8e4fa085eb6973f95e1eaaeee1c9ad825960022a, дерево 2219fe0b418d8ec5dbdaf1419f364e0fdfde626c. Сверены событие push и ветка. На момент записи статус in_progress. Общая блокировка n150-build. Для продолжения проверить gh run view 51986655624 --repo Cadiocto/Haiku-GPU, при ошибке разобрать журнал первого отказа. До проверки конечных артефактов и независимой приёмки загрузки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 8e4fa085eb6973f95e1eaaeee1c9ad825960022a. PHYSICAL HOLD.

## 2026-12-26 23:01 +05 · RUN002 CP37-D · TL09 · M8 · нативная проверка

Исправление d1c34de855da77ef6a79d40d879957e0c6b18cad проверяется непосредственно в заголовке после применения патча. Проверены 98 файлов тестовой раскладки с новыми заголовками, контрольными суммами и bash -n. Сборка Jam сохраняет ошибки независимых целей в одном журнале при обязательном ненулевом результате любого отказа. Следующий шаг — сверить повторный run и разобрать вывод компилятора, проверить реальные объекты и ELF. Образ №102 зафиксирован отдельно.

Ветка fix/intel-extreme-n150. Проверенный родитель d1c34de855da77ef6a79d40d879957e0c6b18cad. PHYSICAL HOLD.

## 2026-12-26 23:01 +05 · RUN002 CP37-D · TL09 · M2 · устранено скрытие перегрузок в app_server

[Отдельная нативная сборка №1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51985785440), attempt 1, SHA 4acafa8170f450a76064ad502edbee00ea2dd9f1, остановилась на BitmapDrawingEngine.o. Журнал подтвердил -Werror=overloaded-virtual. Перегрузка с rgb_color скрывала BRect и вариант с BGradient. Добавлены using DrawingEngine::FillRect и override. Флаги строгих предупреждений сохранены. Патч применим на пяти исходниках RenkuOS 1bc93cc8. GCC 14.2 на извлечённых объявлениях ранее отклонял контракт, теперь компилирует все три вызова. python3 -B tests/run002_app_server_adapter.py rc=0.
Далее проверить видимость перегрузок при staging и запустить отдельный повтор полного нативного набора. CP37-D №102 не включает этот адаптер и не меняется.

Ветка fix/intel-extreme-n150. Проверенный родитель a3cc6da211965fa83bc534d95256ab392822c5f8. PHYSICAL HOLD.

## 2026-12-26 22:59 +05 · RUN002 CP37-D · TL09 · Live №102 · сборка и извлечённый образ

[Actions 51984804088](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088), attempt 1, все 16 шагов успешны. Исходники 19c5c7390d9febb78b738943d5a328faaf4fa52a, дерево 00ab00a0cc0c660ff4a398810a067601c4a441e3. Оба исходных архива получены и сверены с GitHub. Срок Actions до 26 марта 2027, 17:46:29 UTC по метаданным на момент проверки.

- [Live ZIP 17927021386](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088/artifacts/17927021386), 323826183 байта, SHA-256 f9954bc097434f5423a06e6be661a26834d49564e252ed6c00261b8164e8f599.
- [Диагностика 17926703723](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088/artifacts/17926703723), 1312899 байт, SHA-256 de745f9cc670419fdc7dec2dd8f12273334d12766c15700b13a160cad89bf8c9.
- ISO, 323813376 байт, SHA-256 fccd25acabaae6d0f5c99f615c7bf956859a4eceb1210c4ffb1063851af1b082.

105 сумм, EFI GOP, RC2, экспорты, связность, 93 проверенных операнда с 93 отрицательными контролями, стек open → probe 4648, до discover с локальными вызовами 3104. Сохранены квитанции в experiments/run002/evidence/TL09-102-REVIEW. Из BFS извлечены ядро, активные модули и скрипт. В коде ioInvalidate обнаружены две отдельные ветви вызова shadowIntact, анализатор требовал одну. Следующий шаг — проверить обе на ELF №102 с отрицательными контролями, закончить повторную сверку HPKG. Отдельная сборка 51985785440 из 4acafa8170f450a76064ad502edbee00ea2dd9f1 началась после №102. Физических результатов №102 пока нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 2a35a6f9ce1e196b5581be000ca2654bf7049b37. PHYSICAL HOLD.

## 2026-12-26 22:54 +05 · RUN002 CP37-D · TL09 · M2–M8 · нативные компоненты · Actions №1

Запущен [GitHub Actions №1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51985785440). Run ID 51985785440, attempt 1, SHA 4acafa8170f450a76064ad502edbee00ea2dd9f1, дерево accd37042318519d04ae06a052b18379d2c46de3. Сверены событие push и ветка. На момент записи статус pending. Общая блокировка n150-build. Для продолжения проверить gh run view 51985785440 --repo Cadiocto/Haiku-GPU, при ошибке разобрать журнал первого отказа. До проверки конечных артефактов и независимой приёмки загрузки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 4acafa8170f450a76064ad502edbee00ea2dd9f1. PHYSICAL HOLD.

## 2026-12-26 22:54 +05 · RUN002 CP37-D · TL09 · M8 · нативные артефакты и проверяемые контрольные суммы

Для каждого из восьми выходных файлов независимого набора сохраняются проверенные байты в каталоге objects и сумма для повторного контроля по OUTPUTS.sha256. Проверены синтаксис Jam-обвязки, фильтры и общий замок. Полный bash experiments/run002/run-host-tests.sh на 5847fa614842784e9f92405794b6663e0abb1520 завершился с rc=0, в том числе таймеры службы 2D и два режима обработки повреждений. Состав CP37-D не изменён.
Отдельное задание ставится в общую очередь n150-build за №102 (51984804088, этап 4). Зафиксировать его ID, проверить первый нативный результат и фактические выходные файлы. Установка и загрузка компонентов не запрашиваются.

Ветка fix/intel-extreme-n150. Проверенный родитель 5847fa614842784e9f92405794b6663e0abb1520. PHYSICAL HOLD.

## 2026-12-26 22:51 +05 · RUN002 CP37-D · TL09 · M2 · часы и отмена клиентской операции

Служба NativeRenderService раньше преобразовывала знаковую отметку в uint64_t и не передавала границу времени при повторном Busy. Теперь подписанная отметка проверяется до преобразования, передаётся нижняя граница submit и время каждого входа в poll. Откат и срок учитываются даже при Busy, есть жёсткий предел 1000 опросов. До отправки отменяется клиентская операция, после отправки при ошибке отделяется клиентский буфер и удерживаются ресурсы. Проверяется время реального подтверждения. Новая логика включена только в полную службу.

bash tests/run002-tiled/check.sh и bash experiments/run002/integration/check-host.sh — rc=0, 2046 модельных LOAD, отрицательное время, ноль, зависшие часы, позднее завершение, потеря отмены, противоречивый статус, остановка ОС. Продолжается полный регресс. На Actions 51984804088 SHA 19c5c7390d9febb78b738943d5a328faaf4fa52a этапы 0–3 пройдены, этап 4 выполняется. Следующий шаг — проверить вывод нативной сборки и отдельно сохранить артефакты компонентов. CI для этой записи пропущен.

Ветка fix/intel-extreme-n150. Проверенный родитель ae08e187b794599c3ffb7f01831cb8d9ed730a90. PHYSICAL HOLD.

## 2026-12-26 22:48 +05 · RUN002 CP37-D · TL09 · M8 · отдельная очередь сборки

Конфигурация N150 isolated native components рассчитана на изменения integration/ и её собственного YAML в рабочей ветке. Эти пути исключены из автоматического CP37-D при изменениях только компонентов. Сохранены одна блокировка n150-build, pinned RenkuOS, contents read, отдельный рабочий каталог. В нативном задании нет загрузки ОС или построения Live. Проверка YAML двух фильтров, ref, разрешений и блокировки rc=0. Цели 196aa5e7760cd7189da5978502989937e6c5bd8b прошли отдельный host.
Сейчас №102 51984804088 на SHA 19c5c7390d9febb78b738943d5a328faaf4fa52a. Дождаться результатов CP37-D, проверить образ и отдельно собрать и сохранить восемь выходных файлов интеграции.

Ветка fix/intel-extreme-n150. Проверенный родитель 196aa5e7760cd7189da5978502989937e6c5bd8b. PHYSICAL HOLD.

## 2026-12-26 22:47 +05 · RUN002 CP37-D · TL09 · M2–M8 · нативные цели в отдельном дереве

Добавлены восемь независимых целей Jam в experiments/run002/integration, отдельное дерево исходников, проверка объектов и ABI. Включены библиотека ядра, два драйвера с отдельными клиентами, libasdrawing, app_server и программа проверки поверхностей. Подключение поставщика GPU и загрузка модулей не выполнялись. bash experiments/run002/integration/check-host.sh — rc=0, 11 объектных файлов со стендовыми интерфейсами ОС, программа с SIMD и без SIMD, синтетические образы RCS и очередь NV12/P010. Нативная сборка ещё не засчитана. Сверены ревизии air/OS и R5, расхождения ABI и совместимость устройств описаны в research/TL09-MESA-MEDIA.md. Рабочий BCS0 Live не изменён.

Actions №102 (51984804088, attempt 1, 19c5c7390d9febb78b738943d5a328faaf4fa52a) проходит CP37-D. Сначала проверить этот run. Для отдельных целей дополнить триггер и сохранить единый замок. Полноценная аппаратная проверка отложена до независимого решения TL.

Ветка fix/intel-extreme-n150. Проверенный родитель d2f2046228bf3a2dfbdfa451a1130d9435f28663. PHYSICAL HOLD.

## 2026-12-26 22:46 +05 · RUN002 CP37-D · TL09 · CP37-D BCS0 Live · Actions №102

Запущен [GitHub Actions №102](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088). Run ID 51984804088, attempt 1, SHA 19c5c7390d9febb78b738943d5a328faaf4fa52a, дерево 00ab00a0cc0c660ff4a398810a067601c4a441e3. Сверены событие push и ветка. На момент записи статус in_progress. Общая блокировка n150-build. Для продолжения проверить gh run view 51984804088 --repo Cadiocto/Haiku-GPU, при ошибке разобрать журнал первого отказа. До проверки конечных артефактов и независимой приёмки загрузки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 19c5c7390d9febb78b738943d5a328faaf4fa52a. PHYSICAL HOLD.

## 2026-12-26 22:46 +05 · RUN002 CP37-D · TL09 · M1 · кандидат Live, проверка модулей v4

Нативная проверка требует boot item v4 в ядре, display_owner, platform_46d4_contract и offscreen и формат scan4, старые версии отвергаются. Состав CP37-D остаётся BCS0-only. Краткие результаты и суммы полных материалов — experiments/run002/evidence/TL09-HOST. Linux GCC 14.2 UBSan, bash experiments/run002/run-bcs0-host-tests.sh и run-host-tests.sh завершились с rc=0 на итоговых исходниках после уточнения API installBcs. Обе серии прошли 46 VA, 8 recovery, 21 grant и реальные маршруты сборки модельных логов для двух ненулевых выдач. CP35 rc=0. Модель ссылок по закреплённым исходникам RenkuOS прошла 248 проверок.

Этот push запускает единственный CP37-D Offline Pipeline. Сразу проверить Actions по SHA кандидата, записать run ID и attempt. После сборки требуются сверка ZIP, EFI, BFS, активных HPKG, RC2, GGTT ABI и кода исполнения. Реального LOAD на Chuwi пока нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 1cea05e472bcb0930574ad8a7886c0f91b13b807. PHYSICAL HOLD.

## 2026-12-26 22:41 +05 · RUN002 CP37-D · TL09 · M1 · владение VA при холодной остановке, GGTT v4

Реализован переход от поиска только нулей к закреплению пространства ядром при первой фактически подтверждённой остановке всех двигателей с проверенным владельцем дисплея. Подробности, источники и допущения в experiments/run002/research/TL09-GGTT.md. Сверка страницы, 7 исходных 64-битных слов, отдельная маска записей, UC readback и защита возврата, проверка конфликтов с экраном и соседями, ограниченные счётчики scan4 и обе стороны разбора. Изменены только внутренние GGTT ABI, прежний scanout v3 сохранён. Лимиты 400000 и 90000 мкс сохранены.

Linux GCC/UBSan. Контроль старого дерева a9766200 — обе модели №101 воспроизводят 60928/0, без LOAD. В новом joined пути с холодным переходом получен один модельный LOAD с проверенными Copy и Fill и возвратом 7/7. На одинаковых исходных словах без передачи или с чужим поколением запись и LOAD отсутствуют. Пройдены 7 поздних конфликтов, guard, 7 прерываний установки и 16 подмен записи scan4. CP35 rc=0 на закреплённом эталоне. Исправлен тестовый провайдер MMIO, проверявший устаревшие поля. После закрытия прямого API передачи оригиналов до NativeGpuMmio идёт повтор обоих полных наборов. Следующий шаг — сверить финальные BCS0 Host, Full Host, ссылки, завершить проверки v4 нативных выходов и опубликовать кандидат. CI ещё без запуска. Фактическое содержимое PTE и результат на Chuwi остаются неизвестными.

Ветка fix/intel-extreme-n150. Проверенный родитель 043c9c1e055ba81a7712e27b02cb87ec79225f79. PHYSICAL HOLD.

## 2026-12-26 22:37 +05 · RUN002 CP37-D · TL09 · M2 и M3 · операции с прямоугольниками и поворот

Для полной конфигурации app_server добавлены TiledRenderer, ScreenDamage, путь Fill с проверкой чтением и атомарной передачей результата. Исправлены const-доступ и проверка входных размеров. Copy с перекрытием сохраняет исходник. CPU fallback учитывается отдельно. Описание и границы проверки в app_server/TILED-RENDERER.md. Минимальный BCS0 Live изолирован.

Linux g++ UBSan, bash tests/run002-tiled/check.sh и python3 -B tests/run002_app_server_adapter.py, rc=0. Два клиента, 2046 модельных LOAD до исчерпания тегов, скалярная и SSE2 обработка поворота 90/270, 1920×1200, шаг панели 4800. Проверены синтаксис staging и структура патча. Настоящие многократные отправки, композиция рабочего стола и время кадра остаются открыты. В параллельной работе M1 пройдены отдельные CP35 и VA. Следующий шаг — сверить аудит выдачи v4 и повторить bash experiments/run002/run-bcs0-host-tests.sh на завершённом файле check.sh. Production пока без запуска.

Ветка fix/intel-extreme-n150. Проверенный родитель 75456915855e28a2af4e9a6faf21971f13705bdd. PHYSICAL HOLD.

## 2026-12-26 22:31 +05 · RUN002 CP37-D · TL09 · M4–M7, изолированные буферы и очередь кадров

RCS повторно проверяет 33 страницы перед выдачей подготовленного образа. BufferLab проверяет команду-владельца и снимает CPU-отображение отдельно от объекта. Для NV12 и P010 добавлены очередь с удержанием кадров, копирование AVFrame и сравнение всех видимых отсчётов. Сведения об ограничениях сохранены в rcs/LIFECYCLE.md и media/SURFACE-QUEUE.md.

Linux x86_64, GCC UBSan. run002_pinned_rcs, run002_rcs_context, run002_rcs, bash tests/run002-buffer-lab/check.sh и bash experiments/run002/media/test-surface-queue.sh rc=0. FFmpeg программно декодировал 48 кадров из восьми потоков 96×64 с точным сравнением. Влияние на физический GPU, нативную Mesa и проигрыватель не измерялось. Изоляция BCS0 сохранена. Дальше — проверка общей ветки bash experiments/run002/run-host-tests.sh и Live M1.

Ветка fix/intel-extreme-n150. Проверенный родитель cfa675dbee87b2a6fb9f8be012befccf19c590e4. PHYSICAL HOLD.

## 2026-12-26 22:26 +05 · RUN002 CP37-D · TL09 · Проверка данных по обе стороны LOAD

CopyJob сверяет обе полные области по 8192 байта, scratch, свежесть HWSP, CSB и меток до публикации и повторно при завершении. Для клиентского BLT исходно совпадающий результат исключён инверсией только частной целевой области. Клиенту возвращаются байты проверенного буфера GPU, закрытие убирает заимствованный указатель. Внутренний предел отправки согласован с бюджетом 90000 мкс.

Linux x86_64 GCC/UBSan, тесты run002_job, dispatch, pinned, csb и bash tests/run002-policy-pair/check.sh rc=0. Воспроизведён пропуск повреждения хвоста на старом коде. Доказывает контроль данных модели. Следующий шаг — изменение ядра и повтор bash tests/run002-vtd-native/check.sh --va-only. Новый Live ещё не запускался.

Ветка fix/intel-extreme-n150. Проверенный родитель 52478138fd8c39f076bfd3d4805d42420aa612f4. PHYSICAL HOLD.

## 2026-12-26 22:24 +05 · RUN002 CP37-D · TL09 · Знаковое время и срок владения AML

NativeVtdOwner использует общие часы перехода. Проверка знака, нуля и строгого роста предшествует публикации поколения. После отказа ссылка AML освобождается. При неопределённом put повторное освобождение и новые захваты запрещены. Тестовые определения system_time согласованы с bigtime_t.

Linux x86_64, GCC + UBSan. bash tests/run002-vtd-native/check.sh --aml-only и --va-only, bash tests/run002-policy-pair/check.sh, rc=0. Включены частичный захват, откат, застывание и следующий допустимый вызов. Старый код нарушал проверку отрицательного времени. Этот дефект не объясняет №101. Дальше — проверка публикации Copy/Fill и перехода GGTT. Новая production-сборка не запущена.

Ветка fix/intel-extreme-n150. Проверенный родитель 6715367198f7e6e2675cf27dc6114955b2bff761. PHYSICAL HOLD.

## 2026-12-26 22:21 +05 · RUN002 CP37-D · TL09 · Граница защитной позиции

На Linux x86_64 проверены все 30 записей манифеста задания, 627 файлов Git, дерево и родитель. Контроль a9766200, bash tests/run002-vtd-native/check.sh --va-only и replay101.py --source с трассой, rc=0. Full и NonPresent дали одинаковые 26 полей отказа в трёх позициях. Это ограничивает выводы о содержимом PTE. Прошлый push №101 завершён, на двух последующих SHA нет push runs.

Исправлены classify-candidate.py и live-capture-bcs0.sh. При максимуме подходящих позиций и занятом guard последняя серия нулей обязана закончиться до guard. python3 -B tests/run002-probe-stack/test-route-tl07.py <baseline.va>, rc=0. На обоих анализаторах 3583/510 отклонено, 3582/510 и 3583/511 приняты. Прямой git push требует авторизации, публикация через подключённый GitHub. Дальше — связать резервирование GGTT с остановкой движков и проверить N150_TL06_LOG=/tmp/tl09.va bash tests/run002-vtd-native/check.sh --va-only. Нового Live пока нет.

Ветка fix/intel-extreme-n150. Проверенный родитель d7bb1ff8de32fc70abd4e42d3ef63afa1385cc3c. PHYSICAL HOLD.

## 2026-12-26 · RUN002 CP37-D · TL09 · Chuwi №101 BLOCKED до отправки BCS0

Контрольный HEAD до записи a97662005f7faaceefa5a4c0f0c9f3cffac9e4a2, сборка 3192bac85c7ad7d50d2d746018a8ce70ced4dcfd. [Наблюдение владельца](experiments/run002/evidence/TL09-OWNER101.md) заменяет прежнее ожидание испытания. В одном полном сеансе с Chuwi получены no_context, inventory=60928, eligible=0, submitted=0, verified=0. Аппаратное исполнение не подтверждено. Повтор №101 не нужен.

На Linux x86_64 с исходниками №101 проверены N150_TL06_LOG=<trace> bash tests/run002-vtd-native/check.sh --va-only (rc=0) и python3 -B checks/replay101.py --source <base> --trace <trace> из комплекта TL09 (rc=0). Воспроизведены Full и NonPresent в трёх положениях, совпали 26 выбранных полей. Стендовые 46/46 маршрутов и 8/8 восстановлений относятся к старому коду. Контрольное дерево содержит 626 файлов. Частные файлы оставлены у владельца и в комплекте передачи. Этот шаг меняет только журналы и свидетельство, не содержит исправления TL09 или новой сборки.

## 2026-12-26 19:57 +05 · RUN002 CP37-D · TL08 · Live №101, передача на независимую проверку

Сборка 3192bac85c7ad7d50d2d746018a8ce70ced4dcfd, Actions 51962375985, 16/16. ISO 323 813 376 байт, SHA-256 91bc346a4119a75105092686c5cd7bb9b41913a1c5e02a8695c799f1ccd47572. Проведены модель, нативная сборка и статическая проверка. №97 и №98 запрещены. №101 HOLD до независимого решения TL и владельца. Реальное исполнение BCS0 на N150 остаётся открытым.

Linux x86_64, локальный родитель 9936908be6bbe95342e4eae162b886d4a7c73e0d. После получения обоих ZIP проверены CRC, SHA GitHub и 105 внутренних сумм. В Linux x86_64 bash replay/replay-host.sh rc=0 на восстановленной копии. Первый запуск verify-native.py и linkage.py вне комплекта не нашёл контрольный VtdPredecessor.cpp. Скрипты в каталоге с проверенным source дали rc=0, расчёт совпал с CI. Первичный inspect-image.py отклонил смещение адреса предложения −0x90 вместо стендового −0xc0. Сверены сохранение и загрузка в objdump, исправлен точный нативный шаблон. Повтор inspect-image.py, check-run.py, verify-live.py, verify-live-extra.py, check-loader.py, check-live-closure.py, literals.py, abi07.py и arguments.py дал rc=0. В ISO подтверждены ядро, v3, 9 ELF, RC2, EFI, 26 пакетов, 5 сигнатур, 6 переходов и 93 точки передачи аргументов. Стек 4648 и 2992 байта по двум расчётным путям, внешний пик неизвестен. Подробности и файлы проверки в experiments/run002/evidence/TL08-101-REVIEW/. Самоприёмки, физического запуска и установки не было.

## 2026-12-26 19:48 +05 · RUN002 CP37-D · TL08 · №101 на нативном этапе

GitHub 3192bac85c7ad7d50d2d746018a8ce70ced4dcfd, дерево d72df1d5cbff8238112157b141786a35efd1a7bf, 596/596. Actions 51962375985 прошёл Stage 0–3. Продолжается Stage 4. Образы и аппаратные запуски HOLD.

Linux x86_64, локальный родитель 9936908be6bbe95342e4eae162b886d4a7c73e0d. В Actions повтор BCS0 Host, Full Host, CP35 и staging успешен. Локально bash suite.sh bcs и full rc=0/0. Независимый от текущего рабочего дерева экспорт и повтор из комплекта подтвердили 119 размещений, 248 проверок ссылок, 10100 допустимых комбинаций. python3 -B replay/layout.py и reject98.py rc=0/0, 6 ожидаемых отказов по старому ядру и модулям. Следом проверяю результаты сборки и фактический состав артефактов.

## 2026-12-26 19:38 +05 · RUN002 CP37-D · TL08 · Actions №100, вывод оценки стека

В tests/run002-panel/run.sh фильтр шести строк теперь дочитывает всю таблицу. Все проверки защиты и pipefail сохранены. Изменён только вывод теста. Следующий запуск после завершённого №100. Допуск HOLD.

Linux x86_64, локальный родитель fbc59d8538a165bcefac6d16795361194aafca92. GitHub 3057a52aab0632c6382c57ffd1f6803951e9cd28. Actions 51962164973, job 160657659037 Stage 1 rc=2, sort сообщил Broken pipe до прогона панели. Под bash -o pipefail при 50 000 строк старый конвейер дал 2, sed -n 1,6p дал 0 с теми же шестью строками. bash tests/run002-panel/run.sh rc=0, две мутации отклонены ранее первого чтения с ожидаемым 92. Этап компиляции теста №99 явно проверяется в следующей сборке. ISO №100 отсутствует.

## 2026-12-26 19:36 +05 · RUN002 CP37-D · TL08 · Actions №99, корректировка хостового теста

Сборка f59a6e69d10773e72c0420e944745f2f5bd94158 остановилась на Stage 1. В отрицательных примерах 17 и 23 добавлен явный тип пустых структур. Код Live и проверки результата сохранены. Следом повтор обеих серий и одна сборка. Запуск на Chuwi HOLD.

Linux x86_64, локальный родитель 47e2d315498b7d2db43abe550f8abc98fea80f51. Actions 51961897452, job 160656825796, rc=1. В tests/run002-policy-pair/clock.cpp:155 компилятор CI отверг присваивание пустого списка WindowTrace, которое принял локальный GCC 14. После явной инициализации через decltype локально bash tests/run002-policy-pair/check.sh rc=0, 19/19 пар, 24/24 отказов, 32/32 проверок времени. Нативного результата и образа №99 нет.

## 2026-12-26 19:33 +05 · RUN002 CP37-D · TL08 · Офлайн-квалификация завершена, сборка Live

GitHub 49e0f57bce535dd6a97e544e5e6457b7cfc19bcf поверх 4d9350b781efa316940f5a275fb7eee8888222d6 и df00440d3525e909260b3320ba65e92b313f8a76. Сверены 595/595 файлов. Обе серии host прошли. Следом один CP37-D BCS0 Offline Pipeline и проверка обоих артефактов. Все образы HOLD до отдельного решения.

Linux x86_64, локальный родитель d8ace0d20c7654f550d6e70597acbe6008bc1954. bash experiments/run002/run-bcs0-host-tests.sh и run-host-tests.sh, rc=0/0. 233 перехода VT-d, PTE 168/168, 121 проверка сессии, 21 квитанции, 11 размещений, 46 маршрутов, 8 восстановлений, 19 пар. 1076 + 131 + 567 отрицательных наблюдений отклонены. Поправлен анализатор смещений после расширения timeline и проверки билета. preflight-clock.sh на хосте отклонил 47/47 искажений, test-verify-live-extra.py прошёл 7 тестов. Образ №98 не проходит v3. Фактические машинные инструкции новой сборки и объекты HPKG ждут статической проверки. В этом коммите меняются только журналы и описание контракта.

## 2026-12-26 19:30 +05 · RUN002 CP37-D · TL08 · Владение, ожидания и подтверждение результата

Объединил наблюдения времени GT, Media, Engine Park и VT-d. Добавил сверку окна выдачи, границы Busy и обязательное подтверждение семи позиций ядром. №97 и №98 HOLD. Следом завершаю обе хостовые серии и проверку анализаторов.

Linux x86_64, локальный родитель 369d682a27693761f90cb3a90b4b830734ad22e7. На стенде исходная интеграция v3 допустила LOAD при eligible=7, zero=9. Повтор после исправления остановлен до PTE и LOAD, билет возвращён. Предварительный bash tests/run002-vtd-native/check.sh дал rc=1 из-за наложения attest на замену исторической модели. Разделил замены и рабочий путь, следующая компиляция и тесты проходят. suite.sh clock и extra дали rc=0, 17 вариантов выдачи в общем стенде, 119 размещений, 7 поздних отметок, 10 искажений квитанции, 24 отказа ядра. check-profile-refs.py дал 248/248, CP35 и A2 rc=0. Хостовая модель не измеряет длительность зависшего системного вызова и не доказывает результат на N150.

## 2026-12-26 19:17 +05 · RUN002 CP37-D · TL08 · Восстановление и воспроизведение

№97 и №98 остаются на HOLD. SHA-256 ISO №98 b83cdde6d482243ab3bfe26c02e7a400fd36100aba2cdd953f3fc995e6f5fb6b. Ветка fix/intel-extreme-n150, GitHub df00440d3525e909260b3320ba65e92b313f8a76. Начата интеграция ggtt-gate/v3. Следом проверка владения, времени, квитанции ядра и хостовая квалификация.

Linux x86_64, локальный родитель d255bfc27341a3ab253c4b8d4f12bf0f9daf5322. Точный снимок df8e086dd050efaeb70ec5888298b5ee6142c166, 593 записи сверены с GitHub. Комплект 60a0182a4489329a3cc164a1a11d01c9366d469cae15f8251d0ba98632486db7, sha256sum -c 60/60. restore.sh, git apply --check --index --whitespace=error-all и сверка полного патча bd2890357b7fd005fd53eb047fba1d3efe8326a6961a4d536a5bffec21df4fd9 дали дерево cc220d74af2a6f2ef4cb23bdcc9521d974062057. Код возврата всех проверок 0. На неизменном №98 python3 -B audit/clock98.py, waits98.py и tl08-observer.py в режиме before вернули 0 по ожидаемым дефектам. Модель допустила LOAD после отката времени, три остановки стенда на 25 001-м замере, четыре противоречивых отчёта. Физических результатов нет.

## 2026-12-26 17:59 +05 · TL07 · Live №98 собран, передан на независимую приёмку

[GitHub Actions №98](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51949677542) · [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51949677542/artifacts/17913610213) · [Доказательства](experiments/run002/evidence/TL07-98-REVIEW/README.md). Исходники 53140a5fb808de7fefd1b05a94935b351f4ae0fa. ISO 323 813 376 байт, SHA-256 b83cdde6d482243ab3bfe26c02e7a400fd36100aba2cdd953f3fc995e6f5fb6b. Сборка и статическая проверка прошли. До независимого решения TL и владельца HARDWARE HOLD. №97 не загружать.

Linux x86_64. Родитель локального изменения `6ca59bf988e5c76936decfa24bed88f212defe9d`. GitHub Actions 51949677542, attempt 1, 16/16, Ubuntu 24.04, исходники RenkuOS 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. Скачаны оба оригинала, zip CRC, digests GitHub и 105 записей манифеста совпали. На Linux x86_64 повторно выполнены replay-host.sh, check-run.py, verify-live.py, verify-live-extra.py, check-loader.py, inspect-image.py, check-live-closure.py, verify-native.py, linkage.py, abi07.py, literals.py и test-verify-live-extra.py, rc=0. Из ISO извлечены EFI, ядро dc7eb88a0613382f741713c83051720c868175e1abc3698be7c5477137277701 и 9 нативных файлов. Сверены 2 библиотеки RC2, 26 HPKG, 585 ELF, 1410 зависимостей. Проверены 5 новых сигнатур и обе цепочки вызовов до CopyJob. Отклонено 11/11 изменённых фрагментов дизассемблера. Известный путь open→decodeLayout 4648 байт, open→discover с внутренними вызовами 2976, динамический максимум неизвестен. Осталась неиспользуемая ссылка libsupc++.so пакета разработки. ISO не загружался. Установка, QEMU, физический N150 не запускались. Неизвестны фактическая выдача GGTT, исполнение пары, сохранность изображения и сбор результатов на Chuwi. xHCI и FAT вне TL07. Следующее действие — независимое ревью TL до какого-либо запуска.

## 2026-12-26 17:49 +05 · TL07 · Исходники опубликованы, сборка №98

Рабочая ветка обновлена до 53140a5fb808de7fefd1b05a94935b351f4ae0fa обычным продвижением поверх cce01f8083634df8914269b01ea018ee36269603. GitHub Actions 51949677542, попытка 1. Аппаратный допуск закрыт.

Linux x86_64. Родитель локального изменения `6ca59bf988e5c76936decfa24bed88f212defe9d`. GitHub API, сверка дерева через git ls-tree -r и повторное автономное применение git apply --index, rc=0. Публикация f918a51930255304e913b9785d8ccc83461250e7, b632a652986d152514d309cc587d10b3da9d03eb, 60c425034bff05f9f5d7074cbc03818c60088bf4, 53140a5fb808de7fefd1b05a94935b351f4ae0fa. Сверено 573, 576, 576, 577 путей и режимов Git соответственно. Дерево сборки adb8e86eb7f4833607503764ac9d3737785e0ec7. Выгрузка и контроль итоговых артефактов предстоят.

## 2026-12-26 17:44 +05 · TL07 · Офлайн-квалификация завершена, ожидается нативный Live

После исправлений обе полные проверки прошли. Точные сравнения времени, привязка SID и проверка одного результата пары вошли в штатный набор. Прежний №97 остаётся на HOLD. Ни одного аппаратного наблюдения TL07 пока нет.

Linux x86_64. Родитель локального изменения `6874ae8ec9b17bb5623d98ecae09ac27f15f29c0`. bash experiments/run002/run-bcs0-host-tests.sh и run-host-tests.sh, CP35, тест стека probe, clock97.py after, boundary97.py, check-handoff97.py, check-profile-refs.py и test-route-tl07.py завершились с кодом 0. Сохранены размер CopyJob 17392, 233 перехода VT-d, 248 проверок ссылок, 168 PTE, 19 вариантов пары, 46 маршрутов, 8 восстановлений, 119 размещений, 121 проверка сессии. В 46 смоделированных сессиях отвергнуто 1041 противоречие. Независимая выборка TL перенесена в тест из 7 захватов и 6 изменений после переноса. Следующий шаг — одна сборка с проверкой реальных ELF, EFI, зависимостей и стека. Ограничения — эмуляция устройства, физическая выдача GGTT и исполнение BCS0 неизвестны.

## 2026-12-26 17:41 +05 · TL07 · Регрессия размера CopyJob устранена

Время последнего наблюдения становится временем доказательства только после retire. Восстановлен прежний размер CopyJob 17 392 байта. Проверены обе версии probe и их отчёты. Запущена повторная квалификация перед публикацией. Оборудование не использовалось.

Linux x86_64. Родитель локального изменения `a1878fcd4969c2856b5b4ba8d70ff2688edbbfe0`. Первый run-host-tests.sh rc=0, run-bcs0-host-tests.sh rc=1 на сравнении sizeof CopyJob 17408 вместо 17392. Дублированная фикстура инициализации дала rc=1 во внешней модели ссылок. Сохранены эталонные проверки, выделена отдельная переменная для SID-теста, после этого check-profile-refs.py дал rc=0, 248/248. Изменены размещение счётчика и хранение последнего отсчёта, tests/run002-probe-stack/check-probe.sh rc=0, обе версии probe 2720 байт на Linux и точное сравнение с моделью. В tests/run002-policy-pair/pair.cpp добавлен отдельный возврат времени между владельцем и первой выборкой очереди, 0 записей дескриптора, 0 LOAD, 7 возвратов, check.sh rc=0. CP35, A2, 25+6 EFI, test-route.py на новом комплекте rc=0. Проверка повторяется для всего объединённого кода.

## 2026-12-26 17:36 +05 · TL07 · Контроль таймера, SID и возврата GGTT

В код интегрированы непрерывный отсчёт 90 мс, проверка SID до профиля, запрет повторной попытки и подтверждение одной отправки с проверенным возвратом семи позиций. На модели пройдены все 119 расположений. Следующий этап — полная офлайн-квалификация. Физический запуск HOLD.

Linux x86_64. Родитель локального изменения `58345e3266f7e4a844bc928761ea708de4fc721c`. Код 0 для clock97.py after 9/9, post.py 7/7, boundary97.py 119/119, tests/run002-policy-pair/check.sh 19/19 и 32/32, tests/run002-vtd-native/check.sh --with-joined 46/46 и 8/8 восстановлений, 14+3 проверок SID. Проверка check-session.py на новых трассах прошла 121 исходный сценарий, 21 проверку подтверждения и 1041 отклонение противоречий. Данные и сырые трассы хоста синтетические. Изменения формата описаны в experiments/run002/kernel/TL07-RECEIPT.md. Отдельная проверка --syslog сверяет записи исходной сессии, отсутствие лога отмечено. Отсутствие результата не означает отсутствие отправки.

## 2026-12-26 17:31 +05 · TL07 · Решение TL по №97 и проверка начального исправления

№97 остаётся на HOLD. Стенд TL принял выделение GGTT, фактическое исполнение на Chuwi неизвестно. Воспроизведены нарушения монотонности при старте и первом опросе. Идёт доработка времени, SID и проверки отчётов. Аппаратных запусков нет.

Linux x86_64. Родитель локального изменения `064a6d84a1870c5fd61cbedab92cc9e773d2dd28`. GitHub cce01f8083634df8914269b01ea018ee36269603, дерево 5505606e28b8ae387cd9ec2340c304bf489f93d3. Входной комплект 345d8237985151f4c3897950bd9e6d35c738863a5d9ede6558053c3ea3396c6b. sha256sum -c SHA256SUMS.txt 41/41, bash restore.sh, git apply --check --index clock97.patch, проверки clock97.py before и after, check-handoff97.py, test-route.py и strict-replay.py завершились с кодом 0. Повторены три ложных успеха на №97 из девяти модельных сценариев и исправленные результаты 9/9 с патчем. Проверка 25 + 6 случаев передачи GOP пройдена. Замечания о несовместимых отчётах подтверждены. Код TL не опубликован на этом этапе. Синтетический откат часов не является наблюдением на ноутбуке и не объясняет №96.

## 2026-12-26 16:51 +05 · TL06 · Live №97 проверен по двум артефактам

Сборка №97 от 26.12.2026, исходники GitHub `aa4108ab9a170df04b6eb9378e0d0283e008e738`. ISO 323813376 байт, SHA-256 `55cfa9764b2bafb823a2c36bbca8d3ac60fd43e6e97b7d63d6d739beb59f6117`. Статика пройдена. Запуск на Chuwi и приёмка HOLD до решения TL и владельца. На устройстве не проверены выдача VA, BCS0, сохранение кадра и возврат. Повтор №93–96 исключён.

Linux x86_64, локальный родитель `46ef68cbcdbcdeedc022164d46f8265d1cae1305`. CP37-D BCS0 Offline Pipeline, https://github.com/Cadiocto/Haiku-GPU/actions/runs/51941606419, попытка 1, 16/16, success. GitHub parent 471648693cc844e56f1abf93e1201d96de47e0f9, дерево сборки ad60bc48bac2e1e5464bd1b3b90337e0a8bf78b2. Оба исходных ZIP сверены с GitHub. В комплекте TL bash replay/recheck.sh LIVE.zip LIVE.iso, rc=0, 105 сумм. Проверки из BFS, ESP, ядро, 9 целевых ELF, RC2, GGTT v2 и сеанс v1 пройдены. В локальной проверке устранены неверно учтённое начало ветки после get_module и неполная выгрузка ELF для анализа SID. Все 5 отрицательных проверок перехода отклонены. Бинарные файлы оставлены без изменений. check-live-closure.py, rc=0, 26 HPKG, 585 ELF, 1410 связей, 56194 сильных импорта. Неиспользуемая ссылка libsupc++.so относится к отсутствующему пакету разработки. Оценки стеков 4648 и 2616 байт без внешних и неразрешённых вызовов. replay/replay-host.sh на восстановленном срезе, rc=0. Манифесты и ограничения в experiments/run002/evidence/TL06-97-REVIEW/README-RU.md. Следующий шаг — независимая техническая приёмка.

## 2026-12-26 16:30 +05 · TL06 · BCS0 на точном выделении ядра

Кандидат к последовательной сборке. Офлайн-проверки пройдены. На Chuwi доступность адресов и работа BCS0 остаются неизвестными. Повтор №93–96 исключён. HOLD до решения TL и владельца.

Linux x86_64, локальный родитель `ebb64cbf961b23ce4ffb659761a8067e4304c27c`. NativeDisplayOwner → GGTT gate v2 → CandidateVendorProfile → пересечение маски → повторный planGgtt → stage и проверка семи нулей → VT-d → восстановление и возврат. Реальный профиль собран без стендовой подстановки. Все старые окна заняты. Для одинаковой таблицы выдача даёт один LOAD, Copy и Fill отдельно Verified/Passed, 7/7 восстановлены и picture equal. Без прав LOAD=0. В 46 сценариях маски 17 и 1f, 8 дополнительных отказов восстановления. При прерывании до контрольного чтения третьей записи обязательное удержание, после подтверждения трёх допускается обратный порядок 3/3. Регрессия TL05 использует отдельно сохранённый прежний provider, недоступный в Live. run-bcs0-host-tests.sh и run-host-tests.sh, CP35 replay --dir, mmio.sh, 248 проверок check-profile-refs.py, git diff --check, rc=0. GCC 14.2 C++17 UBSan. Промежуточный отказ сборки проверки ссылок из-за смены сигнатуры hostDrop устранён до повторного прогона. Стек №96 и новый образ проверяются раздельно.

## 2026-12-26 16:30 +05 · TL06 · Единая сессия EARLY, RUN002 и ROUTE

Устранено объединение разных попыток в отчёте. Ограничения на аппаратные действия остаются. В модели подтверждены новые журналы, испытание Live ожидает решения TL и владельца.

Linux x86_64, локальный родитель `4085281e349f9e06aea6d6d6a8783d5023156576`. Отдельный ioctl v1 получает идентификатор загрузки ядра через уже открытый дескриптор. Неуспех генерации, обрезка, конфликт, отсутствие завершающих полей или смена журнала посередине дают incomplete. Сверка готовности и выбор данных используют одно чтение. Введены n150_grant и n150_range. tests/run002-probe-stack/check-route.py и check-session.py на 46 трассах кандидата, rc=0. 121 случай, включая 6 вариантов смешанных отчётов. Для трасс финальные границы панели и заголовки probe моделируются. Повторный запуск GPU не требуется.

## 2026-12-26 16:29 +05 · TL06 · Передача EFI и реестр GGTT ядра

EBS и владение адресами разделены. Ядро выдаёт точную маску на один запрос. Оценка по хосту, реальное пространство Chuwi неизвестно. Нужна проверка интеграции и нового образа. HOLD.

Linux x86_64, локальный родитель `2e3960dcfd61021dbf4035ee1185eee98fcc5aa2`. Путь и источники записаны в kernel/GGTT-VA-TL06.md. Применяется только к временной Live. Gate v2 не принимает свободные VA из драйвера. Резервируем внутри BAR2 при GGMS=3, с ограничением 1 ГиБ и исключением полного GOP. Прямой вызов map без билета и потеря recovery при отзыве выявлены проверкой раннего варианта. Исправлены атомарным attach, detach только под recovery-pin, проверкой потока при удалении вида и одноразовым возвратом. Добавлена проверка каждого PFN до UC. Ошибки повторной привязки после эпохи без запроса и unused mock в сборке мутаций устранены. Результаты tests/run002-handoff/run.py, tests/run002-gop/run.sh, run002-panel/run.sh и run002_va_owner.cpp C++17 UBSan, rc=0. 25 сценариев передачи KMessage, 18 отрицательных ELF-контролей и 8 мутаций VM/консоли. При повторном заявителе, неоднозначной геометрии, истории алиасов выдачи нет.

## 2026-12-26 16:26 +05 · TL06 · Стек, проверка загрузчика и состава образа

Модель стека прошла 10 групп тестов. На №96 подтверждены 4648 байт до decodeLayout и 2536 до discover. Аппаратный допуск HOLD.

Linux x86_64, локальный родитель `55da777c64b312d72f476e6e74bb67092b7312cc`. Исключены ложные конечные точки во внутренних PLT/GOT, проверены ветвления, конечные точки и рекурсивный обход. python3 -B tests/run002_native_stack_test.py и tests/run002_native_stack.py на пяти ELF №96, rc=0. Внешние вызовы не включены, перепроверить на новом ELF. Сценарий ESP проверяет метку нового сообщения EFI и вызывает check-live-closure.py для того же ISO в обоих конвейерах. Журнал включается в BCS0-ESP-VERIFY.log.

## 2026-12-26 16:25 +05 · TL06 · Состав Live и зависимости

Изменения минимального Live проверены на закреплённых входах 1bc93cc8 и отрицательных моделях. Образ ещё не собран. Физический статус HOLD.

Linux x86_64, локальный родитель `f5b27b57bc1625b1a22186d3e539b99e865aa529`. Разбор №96 и повтор tests/run002_live_closure.py, rc=0 для 12 регрессий, 17 отсутствующих связей у 15 ELF исходного Live воспроизведены. Добавлены libmedia, libgame, libmail и libscreensaver. Удалена ненужная связь screen_blanker с Mesa. Удалены отсутствующие задания автозапуска из минимального варианта и ссылка more на отсутствующий less. Сохраняются ввод и графическая оболочка. Контроль внутри итогового образа обязателен. xHCI и FAT остаются отдельными наблюдениями, после первого отказа GPU.

## 2026-12-26 16:12 +05 · TL06 · Передача A2 и воспроизведение

№96 заблокирован до DMA. Начато разделение владения экраном, допуска к странице таблицы и выдачи адресов в ядре. Аппаратный статус HOLD.

Linux x86_64, локальный родитель `f5b27b57bc1625b1a22186d3e539b99e865aa529`. Проверены GitHub 675953dfe453373b2110ca389376147b10003baa, дерево f8eb6c56fe2f0930bf3dcf8998271af1b30c539f, отсутствие активных запусков, 40/40 SHA-256. bash replay.sh, mmio.sh, A2/replay-a2.sh с проверенными двумя заголовками N100 5bfa134a и без них, rc=0. Точное дерево TL06-start 7c0fa169918e617c62090737bb8cad929d8fe9f1. Модель воспроизводит два отказа plan_ggtt, смешение загрузок, 48 сравнений контекста и 9 маршрутов с подстановкой только на стенде. Сохранены два срока 400/90 мс. Локальные коммиты привязаны к идентичному срезу, для публикации нужен настоящий parent GitHub.

## 2026-12-26 · TL06 · оба эпизода №96 завершены до отправки

[Результат владельца](experiments/run002/evidence/TL06-OWNER96.md) — два эпизода одного накопленного журнала, оба BLOCKED, plan_ggtt, 8/8 без плана в каждом, GPU NONE, DMA NOT_STARTED, очистка OK. База 675953dfe453373b2110ca389376147b10003baa. Новый приоритет — выделение GGTT с подтверждённым владельцем. №93–96 не повторять. Остальные аппаратные этапы ожидают допуска.

Сверены 11 файлов на диске. Исправить завершение опроса ROUTE по старой загрузке и недостающие зависимости Live. USB/FAT требуют отдельного разбора. Нет доказательства их причинной связи с отказом GGTT.

Сверка R96 с сохранёнными материалами №96 на Linux x86_64, Python 3 и GNU readelf. В комплекте TL06 скрипт checks/mixed96.py воспроизводит исходное поведение 6/6, код 0. checks/hpkg96.py --baseline96 для эталонного ISO воспроизводит недостающие зависимости, код 0 именно в режиме воспроизведения. Перечень в evidence.

TL-патч для следующей итерации отдельно учитывает длительность проверки владельца и claim. Linux x86_64, GCC 14.2, UBSan. bash mmio.sh из комплекта TL — 4/4 новых случаев, rc=0. bash tests/run002-vtd-native/check.sh --with-joined — rc=0. При позднем claim обе модельные проверки остановлены до LOAD. CP35 и нативная сборка нового кода ещё требуются. Код не входил в №96.

## 2026-12-26 · TL05 · Восстановление теста probe из ZIP

Исходники №96 и результаты CI не менялись. При воспроизведении из ZIP на Linux все деревья Git совпали. В прогонах BCS0 с пустой историей команда git archive не нашла 43a09ab (rc=1). Добавлен шаг импорта закреплённого probe-base.pack с контролем дерева. Объект есть в исходном комплекте TL05. Предыдущий коммит передачи `43594c2bf71ed6e5a54fb11db271b249472d39b9`. Проверка ISO остаётся статической, физический статус HOLD.

## 2026-12-26 · TL05 · Передача №96 на независимую проверку

[Комплект TL05-96-REVIEW](experiments/run002/evidence/TL05-96-REVIEW/README-RU.md) сопровождает [Live №96](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903838073). Исходники сборки `e428e7bd85db639e1ae90601aee507802553a08b`, журналы после проверки `72e49eddbad484477c6b735e946174b0bc09dc40`. ISO 323813376 байт, SHA-256 `97efe2319a6b684cd7614e022d782a9fd9e81410048fb8c7c7537030f4e4fa7a`. Загрузка HOLD до решения TL и владельца.

Ветка дополнена только журналами и доказательствами, сборка не менялась. После проверки 609/609 файлов исходного локального архива прервалась связь с хостом до передачи. Для скачивания через ZIP GitHub восстановлены проверенные патчи, результаты и опись файлов. Воспроизведение трёх разностей по данным GitHub совпало с целевыми файлами на всех 7 + 50 + 5 путях. Полный вывод CI доступен в [диагностике](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903813028). Упомянутые в предыдущей записи каталоги replay/ и logs/ относятся к исходному локальному архиву. Порядок проверки варианта GitHub приведён в комплекте.

## 2026-12-26 14:21 UTC+5 · TL05 · Live №96 собран, проверен без загрузки

[GitHub Actions №96](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563), запуск 51925663563, попытка 1, прошли 16/16 шагов. Сборка `e428e7bd85db639e1ae90601aee507802553a08b` на дереве `c8ca61e291b6e76e63fc15d0dd22bda0f7df44ea`. ISO 323813376 байт, SHA-256 `97efe2319a6b684cd7614e022d782a9fd9e81410048fb8c7c7537030f4e4fa7a`. Собран и проверен статически. Ожидается независимое ревью TL. Физический запуск, установка и повтор №93–95 не выполнялись. Аппаратный статус HOLD до решения TL и владельца.

Ветка fix/intel-extreme-n150, родитель сборки `b0ac84c2c264927405e57c3b72e6a59cd17d443c`, RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. Сверка опубликованного дерева и режимов 530/530, параллельных запусков нет. Linux x86_64, CP37-D BCS0 Offline Pipeline, @minimum-anyboot. Загружены оба оригинальных артефакта, сверены размеры и SHA-256 с GitHub.

- [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903838073), 323826182 байт, `9354e79776a023c5729b28eea1b0adc4467deb3ae19b80c274e02bc1c9a89a98`.
- [Диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903813028), 1284071 байт, `685d835a253798be37e3f07e801f70e28870c04c46c2624fefb9f5eca75a7aff`.

В передаваемом комплекте TL05 команда `bash replay/replay-host.sh` на отдельной копии восстановила то же дерево из пакетов и патчей, rc=0. В предварительной попытке изменённый в процессе запуска файл сценария повторно вызвал CP35 без каталога, ошибка проверяющего сценария устранена. Снова прошли BCS0, Full Host, VT-d 233/233, TL04, TL05, 221/221 CP35 и семь ожидаемых отказов. Проверяющий код отклонил 15 искажённых протоколов.

Команда `bash replay/recheck.sh /path/RenkuOS-N150-BCS0-Live-96.zip /path/RenkuOS-N150-BCS0-Live-96.iso`, rc=0. Пересчитаны 105 контрольных сумм. Извлечённое из BFS и системного HPKG ядро совпадает с native/KERNEL-SHA256, SHA-256 `2100820a943421e91b559c1d0267c89cd1d8c9a177a405bc7f8debed9a6f466f`. Подтверждены 4 маркера GOP в PT_LOAD, регистрация службы GGTT в коде post_vm, указатели permit/map/bind и обращения по смещениям 8/16/24. В ELF проверены вызов упражнения из device_open, таблица модулей, адреса четырёх обработчиков GGTT, выбор окна и сверка исходных слов. ELF 9/9 совпали побайтно, акселеранты RC2 2/2, менеджер AGP есть, Intel GART backend отсутствует. Проверены EFI/ESP и хук автосбора EARLY, RUN002 и ROUTE. Скрипты аудита входят в комплект независимого ревью.

Максимальный фиксированный кадр 2824 байта, как в №95. Кадры display_owner и platform увеличились с 1288 до 1304 байт. chooseWindow 168, discover 392, их статические оценки цепочек 920 и 744. Стек 16384, резерв 4096. Импорты, косвенные вызовы и прерывания не покрыты полной оценкой глубины. QEMU/OVMF не запускались. Неизвестны фактические свободные разрешённые окна, соблюдение предположений о firmware/SMM, задержки, прохождение VT-d, Copy и Fill и сохранность изображения на N150. Сценарий 127 → 126 с одной отправкой и семью возвратами относится только к хосту. Ненулевые PTE остаются недоступны независимо от P. При отсутствии прав или места ожидается безопасный отказ.

Локальный родитель `ff9f38e9594989ff34616505a5143e8006347416`. Linux x86_64. Физический запуск HOLD.

## 2026-12-26 14:04 UTC+5 · TL05 · Кандидат к сборке после проверки на Linux

GitHub b0ac84c2c264927405e57c3b72e6a59cd17d443c соответствует эталону TL05. Изменения драйвера прошли локальный прогон. Нативный ISO и поведение N150 ещё не проверены. Установка и загрузка HOLD.

BCS0 Host в первом прогоне обнаружил изменение размера JobProof (rc=1). Убрал расширение, приватный provider доступен только при совпадении функции профиля и cookie. Конфликт имён inspect устранён отдельным inspectQualified. Сравнение старой и обеих новых probe с неизменённым cmp прошло, JobProof=184, CopyJob=17392, probe=2720 байт на хосте. Запуск bash experiments/run002/{run-bcs0-host-tests.sh,run-host-tests.sh} по отдельности, bash tests/run002-vtd-native/check.sh --with-joined, CP35 replay, GOP, V4, check-profile-refs и дополнительные capture — rc=0. GCC 14.2 C++17 UBSan. Модель TL 13, MMIO 18, TL04 168 + 8 дедлайнов + 8 трасс, 39 обычных трасс, №95 с одним окном, 26 новых сквозных сценариев и 248 + 20 + 6 проверок ссылок/отчёта. В сценарии 127 → 126 один LOAD, Copy и Fill проверяются раздельно, 7/7 возвратов, picture equal. Сбой удаления области сохраняет ресурсы. Повторный запуск упражнения исключён. В RenkuOS/Source 1bc93cc intel_create_aperture может программировать GGTT. Backend присутствовал в пакете №95, его вызов там не доказан. В Live исключён только этот backend, менеджер AGP сохранён. Проверка манифеста и 4 мутации прошли. Допущение — штатная передача EBS, доверенный код ядра и отсутствие независимого писателя SMM. Для 256 МиБ без пересечений запрашиваются 127, 126, 125, 124, 96, 72, 48, 24. Не более 8192 чтений в поиске, с проверкой времени каждые 32 позиции, без гарантии прерывания зависшего MMIO. Поиск ограничен 400000 мкс, submit/poll отдельно 90000 мкс от прежней точки.

Локальный родитель `45a4ca709cda3da36cbf55360e838c1cbf6c7cc4`. Linux x86_64. Физический запуск HOLD.

## 2026-12-26 13:57 UTC+5 · TL05 · Владение GGTT и границы перехода VT-d

Реализован одноразовый выбор до восьми 2-МиБ окон под общей арендой PCI, экрана и VM. Сохраняются рабочие RC2, GOP, поворот, SMAP и VT-d. Текущий статус — проверка на хосте, допуск на загрузку отсутствует.

Входной архив 18/18, bash replay.sh и git apply --index прошли, дерево 659d00dfcd4a299aba0b8f349edb1d67c893ad2b. №95 воспроизведён по агрегатам. Для кандидата открытие BAR больше не отображает таблицу. После SCREEN_CONFIRM владелец подтверждает BAR, GGMS, границы поверхности, историю отображений и отдельное право на страницу PTE. Профиль проверяет исходный token без подмены. Один план на эпоху, сверка семи нулей перед корнем и установкой. Испытание отзыва фазы 1 обнаружило регрессию при переносе отметки DMA_ATTEMPTED (rc=1). Вернул отметку перед guard, проверка плана остаётся внутри до activate. Старые 39 и 8 трасс снова проходят. В новом стенде запасная страница попала на защитный слот 511, сценарий разделён на отказ и допустимое размещение. g++17 -O2 -Werror -fsanitize=undefined, run002_native_mmio (новые 18/18) и проверка GOP с 8 вызовами и 6 отрицательными ELF, rc=0. Полные прогоны и проверка нативного образа впереди.

Локальный родитель `45a4ca709cda3da36cbf55360e838c1cbf6c7cc4`. Linux x86_64. Физический запуск HOLD.

## 2026-12-26 · RUN002 / CP37-D · TL05 · №95 BLOCKED до submit

Одна Live-проба завершена. GOP 0/0, SMAP включён, picture=equal, cleanup OK. В единственном окне GGTT 0 нулевых слов из 512, metadata=281, plan_ggtt/no_context. DMA NOT_STARTED, GPU NONE, submitted=0, verified=0. Повтор №93–95 не требуется. Далее выбор одного доказанно доступного окна на уровне владельца. Тестовая модель пока не подключена к драйверу. См. experiments/run002/evidence/TL05-OWNER95.md.

База fe16819ac79df19863afa441c32427e9bbce7ff5. Linux GCC/UBSan, tests/run002-vtd-native/check.sh --with-joined, check-layout95.py, join.py и tests/run002_window95.cpp, код 0. Прежние 39 и 8 трасс сохранены, добавлено отдельное воспроизведение №95 и 13 проверок выбора окна. Модели не доказывают наличие альтернативного окна на Chuwi. Нового CI или физического испытания не проводилось.

---

## 2026-12-26 · RUN002 / CP37-D · TL04 · Live №95 · сборка и статическая проверка завершены · ожидание TL

[CP37-D BCS0 Offline Pipeline №95](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51916233674), run 51916233674, попытка 1, 16/16. Исходники 662dacad8348ce8064dae0e5d09394bf2507798e, дерево 2b91d91332f53144f14bc23208dee8d115349919. Один Live 323813376 байт, SHA-256 `3230d967a02dab2aebfe63fd0489b3618b4c9ec0b2174c256e25ef3b0b534f46`. Журнальный коммит только фиксирует результат. Образ не загружался. №93 и №94 не использовать. Нужна независимая приёмка TL до решения о физическом запуске №95. Причина №93 UNKNOWN, аппаратная пара Copy и Fill не проверена.

Родитель в локальной истории `fa8ef94bbbafdb363c516d4a47bdebe34263ef58`. Публикация fast-forward с проверкой ожидаемого HEAD. База 2244d600 → 64750dd1 (интеграция TL, дерево 366ca362) → 410ec5f3 (срок и сквозные отказы) → dec5cf85c3ccf2b97133101172f2782813413ec3 (GGTT) → 662dacad8348ce8064dae0e5d09394bf2507798e (ссылки отчётов и сборка). Сверены режимы и хеши всех 525 путей опубликованных исходников. RenkuOS 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. Сборка CP37-D единственная. Оригинальные [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51916233674/artifacts/17899539828) SHA-256 f880fa1acc173cd22474da48f54165ea87dbc99c586f333833a064e4dae1c072 и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51916233674/artifacts/17900770206) SHA-256 70b7420835aa678585e546801d0eae27a7633e99588c44f7ed6b27380c621bd4. Обе суммы и размеры совпали с GitHub.

Linux x86_64, повторяемые команды из проверочного ZIP. `bash replay/replay-host.sh` и `bash replay/recheck.sh RenkuOS-N150-BCS0-Live-95.zip RenkuOS-N150-BCS0-Live-95.iso` rc=0. 105/105 сумм артефактов. Из ESP извлечён BOOTX64.EFI 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19. Из BFS и HPKG проверены 3 467 путей, единственный графический владелец, kernel_x86_64 2 379 025 байт e0702adf780ad15715bcd24a44efb2f696b81418d497c910436dc306e7387ba1, три маркера GOP в PT_LOAD, 8 определений ядра, 9 ELF и два неизменённых акселеранта RC2. Каждое тело из 10 встречается в данных системного пакета ровно один раз. В модуле проверены ссылки на 7 фаз PTE, подготовку, время и возврат ссылок. Стек openProbe → probe 3 144 байта по прямой цепочке ELF, без внешнего стека ядра. Хеш захвата c6fbf838931df54fffff4361b636fcf1678fb75d350766c4d90d1c21c7e02bc8. В двух журналах CI сверены старые 39 и новые 8 сценариев на набор. Код возврата повторных тестов 0.

Реальная регистрация GOP, сохранность изображения и поворот 1920×1200, своевременность, защита экрана, активный VT-d, выполнение GPU и восстановление на Chuwi остаются предметом отдельного испытания. Запуск автоматически может начаться до рабочего стола. Без допуска TL физический запуск не запрашивается. Установка, QEMU, физический тест и самостоятельная приёмка не проводились.

## 2026-12-26 · RUN002 / CP37-D · TL04 · Ссылки отчётов и квалификация кандидата

Кандидат TL04 подготовлен для одного штатного запуска CP37-D. Исправлен ложный успех при потере ссылки на отчёт, сохранены 39 штатных трасс и отдельная проверка 8 новых. Локальные BCS0 Host, Full Host, CP35, GOP и VT-d пройдены. Физическая причина №93 UNKNOWN. №93 и №94 не загружать. Новый Live требует отдельной приёмки TL.

Родитель в локальной истории `a0a986e51142c45c7b74f5ec69015e4e25531102`. Сверка с module.cpp:2251–2294 и module.h из закреплённого RenkuOS. При успешном get выполняется один put, даже если snapshot недоступен. Повторный put той же ссылки запрещён. Загрузчик скрывает ошибку вложенного UNINIT, удерживая модуль. reportOps передаёт первый сбой атомарно без инверсии блокировок. Чтение состояния под mutex после завершения владения применяет эту ошибку. Ошибки чтения и возврата фиксируются отдельно. Некорректные V4 или scanout не дают успех. При отсутствии опционального V4 остаётся прежняя проверка V3. При неопределённом возврате QUARANTINED не стирает раздельные данные и первый отказ. Маска failed_puts использует 01 V4, 02 V3, 04 scanout, 08 фиксация отказа, 10 очистка, 20 владелец отчёта, 40 итоговое доказательство, 80 профиль.

Linux x86_64, GCC C++17 и UBSan. Первый запуск обоих host-наборов rc=1 на put-profile и put-proof из-за потери свежего V4. Исправлено различение ранней и новой ошибки ссылки. Повтор `bash experiments/run002/run-bcs0-host-tests.sh`, `bash experiments/run002/run-host-tests.sh`, CP35 replay с проверенной фикстурой, `recheck-hooks.sh`, `check-profile-refs.py`, `check-pinned-capture.py`, `check-capture-extra.py`, `tests/run002_platform_provider_v4.py` rc=0. В каждом журнале 39/39 исходных трасс и 8/8 дополнительных в отдельном потоке. Модель ссылок 248/248 и 20/20, захват 26/26 и 6/6 с двумя пересекающимися случаями. Переходы VT-d 233/233. GOP 8 проб и 6 отрицательных ELF. Проверены elapsed93 с одним модельным стартом и 16 чтениями, поздние и отсутствующие отчёты, 28 сценариев маршрута, 14 противоречий. Эти результаты не подтверждают команду на Chuwi. Build и журнал сверять по GitHub и карте деревьев.

## 2026-12-26 · RUN002 / CP37-D · TL04 · Неполная установка и возврат GGTT

Семь фактических слов сверяются с состоянием подтверждённых записей на каждом этапе, включая частичный возврат, инвалидацию и конечную выборку. Потеря подтверждения записи блокирует дальнейшее использование. Linux host 252/252 по двум непоследовательным планам. Нативный кандидат пока не выпущен. №93 UNKNOWN, №93 и №94 HOLD.

Родитель в локальной истории `9135cc024ef46e89d031686aadbf0d0ea1e891ef`. `bash replay/compare-mmio.sh` и `python3 -B replay/cost.py <94> <TL04>` из пакета проверки rc=0. В контрольном варианте 6bbbaeb по девять нарушений на каждом плане, включая чужой ноль, недоступное чтение и изменение после TLB flush. После правок 18 фаз × 7 адресов × 2 раскладки, включая границу UC и верхний предел 4 ГиБ. Успешный цикл относительно TL добавляет 77 чтений GGTT при установке и возврате. Глубокие проверки по словам не повторяются. На одинаковой модели №94 и TL04 за всю сессию 256 входов, 1 846 вызовов платформы, 10 842 проверок DMA, 7 203 обращений к владельцу forcewake, 2 943 чтения PCI, одно сравнение экрана при подтверждении. Чтения часов 41 → 47. Только submit требует 18 входов и 276 проверок DMA. NativeGpuMmio::live проверяет полномочия, PCI и BAR. NativeCachePolicy::live читает MOCS/PAT/L3 дважды между проверками powered, эпохи DMA и двух ACK forcewake. Время ноутбука неизвестно.

В профиле BCS0 таблицу изменяет NativeGpuMmio::ioWrite через GgttReservation. NativeScanout имеет доступ только на чтение. Ветка openOwnedPanel исключает инициализацию GART, Jamfile и селектор исключают RCS и второго драйвера. DisplayPublisher резервирует PCI, NativeDisplayOwner проверяет эпоху и экран, NativeVtdOwner удерживает AML на DRHD, BAR0/BAR2 и ECAM. Проверка слов не атомарна по отношению к независимому писателю. Краткое изменение с возвратом между выборками не исключено. Обязательна эксклюзивная аренда. Отказ чтения, неясный LOAD или завершение не разрешают сброс и освобождение живых страниц. Повтор восстановления допускается только при достоверно подтверждённом собственном состоянии и сохранённом праве.

## 2026-12-26 · RUN002 / CP37-D · TL04 · Срок отправки и сквозные отказы

Локальный Linux host. Повторены 27/27 сумм задания, контроль №94 и три патча TL04. На модели закрыты выход за 90 000 мкс внутри последней защиты LOAD и опоздание сверки экрана. Включены восемь независимых сквозных отказов. №93 UNKNOWN, №93 и №94 HOLD, аппаратных выводов нет. Далее проверка частичного возврата GGTT и ссылок отчётов.

Родитель в локальной истории `6bbbaeb4d98f45e29984046e33187ca9ea0473d6`. `bash replay.sh` rc=0 на базе 2244d600d69e97bd53c2309920ec3325c7e68759. Старый драйвер с новыми тестами rc=1, 8 групп, после prepare при изменённой PTE всё ещё 4 слова и LOAD. Дерево TL 366ca362b62d3864199c397cd09fa857ce1bbf1f воспроизведено. Дополнительный отрицательный контроль с часами на коде TL дал LOAD при достижении границы внутри guard, ожидаемый assert. После исправления `bash tests/run002-policy-pair/check.sh`, `bash tests/run002-vtd-native/check.sh --with-joined`, `python3 -B tests/run002-probe-stack/check-route.py` rc=0. Сроки 8/8, PTE 168/168, нижняя модель 9/9, пара 19/19, CLI и синтетический capture для новых 8/8. В первом варианте сквозной фикстуры устранены конфликт имени Retirement и смешение enum с unsigned. Полный набор повторяем после интеграции.

CandidateBootExercise запускает одну пару через CandidateEngineOwner, NativeCopySession, CopyJob и dispatchBcs. Внутренние часы NativeGpuMmio охватывают пять записей без изменения ABI. Поздний результат до retire оставляет задачу в карантине. Абсолютные отметки system_time в мкс от начала работы системы печатаются после завершения. Ноль означает пропущенную фазу, return_us включает локальную очистку внутри poll. Бюджет идёт от submit_us до доказательства, не до закрытия. ROUTE фильтрует строки, без syslog остаётся отдельный отчёт. Время №93 нельзя приписывать GPU.

## 2026-12-26 · RUN002 / CP37-D · TL03 Live №94 HOLD · TL04 локальный патч

№94 прошёл проверку артефактов. Аппаратный допуск не выдан из-за воспроизводимой потери контроля над адресами GGTT в модели после prepare. №93 и №94 не загружать. Физическая причина блокировки №93 по-прежнему UNKNOWN. Аппаратная отправка BCS0 на Chuwi не подтверждена.

Исправление TL04 проверяет семь фактических PTE под действующей защитой владельца. Контроль после prepare на старом коде дал 4 слова дескрипторов и 1 LOAD, на патче 0 и 0. Пройдены 168 сценариев нижней модели, отдельно 5 сквозных сценариев карантина. Нового нативного образа с этим патчем нет. Следующий шаг — интеграция Coding Agent, проверка времени и возврата ссылок, затем один кандидат CP37-D и отдельная приёмка TL.

База GitHub 2244d600d69e97bd53c2309920ec3325c7e68759. Сборка [№94](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51908062022) из a5c501525cbfb943715f1b827cc4ddc75462c107, дерево e6945c0fe60d6d1e7d25beaf3dcf1c737029a9de. Проверены 16 шагов CI, 522 пути, 604 строки архива ревью, 105 сумм артефактов, ядро и 9 ELF. Хеш ISO 4aff349d043b3aaa222a45dd0b2bda451d687b07f44b0d9f3eae8784521edbe1. Установленная RC2 не менялась.

Linux x86_64, GCC 14.2, UBSan. Внесённые только в модель ноль, посторонняя запись и UINT64_MAX проверены по семи адресам в восьми точках. Для старого кода с новым тестом bash tests/run002-policy-pair/check.sh завершился с ожидаемым кодом 1. Первое расхождение обнаружено в каждой из восьми фаз. В промежуточном патче компилятор остановил расширенный прогон с кодом 1 из-за ссылки на временный отчёт. В обеих обёртках теперь возвращается значение. Итоговые bash tests/run002-policy-pair/check.sh, bash experiments/run002/run-bcs0-host-tests.sh и bash experiments/run002/run-host-tests.sh дали код 0. Пройдены 168/168 новых, 19/19 прежних проверок пары, VT-d 233/233, 32 сценария таймеров, 28 маршрутов. На том же коде прошли replay-cp35.sh, check-profile-refs.py (248), recheck-hooks.sh и extra-joined.py из комплекта TL04, код 0. Сквозная модель сравнила финальный вывод ядра, V1–V4, CLI и синтетический capture при пяти потерях соответствия. Во всех пяти случаях QUARANTINED, verified_mask=0. Время GPU не измерялось.

Исправление включено в коммит с этой записью. Его исходный идентификатор передан в пакете TL04. Подтверждён только host. Нативная компоновка TL04, запуск QEMU и физическая загрузка не выполнялись. Повтор №93 исключён.

---

## 2026-12-26 · RUN002 / CP37-D · TL03 · Live №94 · сборка и статическая проверка завершены

[CP37-D №94](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51908062022), попытка 1, успешно 16/16 шагов. Сборочный коммит a5c501525cbfb943715f1b827cc4ddc75462c107. ISO 323813376 байт, SHA-256 4aff349d043b3aaa222a45dd0b2bda451d687b07f44b0d9f3eae8784521edbe1. Ожидается независимое решение Technical Team Lead по этому образу. №93 повторно не загружать. Физическая причина его блокировки UNKNOWN. На Chuwi выполнение Copy + Fill ещё не подтверждено.

Ветка fix/intel-extreme-n150 обновлена с проверкой ожидаемого 959e5c0, без force. Одна производственная сборка по push. Родитель сборки 7d0ce217fb1d7a3871bbbcc9d4c9584715448bc8, дерево e6945c0fe60d6d1e7d25beaf3dcf1c737029a9de. Проверены 522/522 пути, режимы и blob. Закреплённая RenkuOS 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. GitHub Actions run 51908062022, job 160486692452. Успешны Host BCS0, Full Host, CP35, подготовка, native, minimum-anyboot, RC2, HPKG, EFI/ESP и выгрузка. Повторных CI запусков не требовалось.

Скачаны [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51908062022/artifacts/17897061386) SHA-256 bf7c1232972a023167fcfe24129e9ce4bbb5f76d698cda11bf6db272a450f2aa и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51908062022/artifacts/17896578136) SHA-256 dc8cf5301ea9ea052f8900675146894cfe1bf24a2a006e6dfb4b4ac927e615bc. Проверены размер, происхождение, GitHub digest и 105 строк общего манифеста. В пакете TL команда bash replay/recheck.sh с Live ZIP и ISO на Linux завершилась кодом 0. Прямое чтение раздела BFS, haiku HPKG и kernel_x86_64 дало SHA-256 ядра bcb8416d29f642a1152caee198b4a08b2b387b9de544779b95f765ffffeba35a. Проверены три маркера GOP в PT_LOAD и восемь определений. BOOTX64.EFI из ESP совпал с компиляторным результатом, SHA-256 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19. Единственный alias Intel указывает на intel_extreme_n150_candidate. Обе библиотеки RC2 идентичны, сверены 3/3 эталона и 9/9 ELF. Единственный блок сбора в UserBootscript совпал с веткой, SHA-256 12b99a021d28e03720e5075005d553c8dc9e52e3ece9657d398138c2ecdd0d84. Проверены точка запуска, семь исполняемых зависимостей, таблица четырёх модулей, адреса функций по релокациям ELF и прямые цепочки стека. openProbe → probe 3144 байта, emitFinal 248 байт в пределах модуля. Косвенные вызовы и импорт ядра в оценку не входят.

bash replay/replay-host.sh дал 0 при восстановлении из входов пакета. python3 -B replay/join.py дал 0 по 39 терминалам каждого из двух наборов локально и в артефакте CI. Раздельные маски, cleanup, V3 при отсутствии V4, DMA, GPU и scanout согласованы. Намеренная подстановка модуля №93 отклонена по размеру таблицы. Физический запуск, установка и QEMU не выполнялись. Для проверки на Chuwi нужен отдельный допуск TL по указанному SHA-256. До этого сохраняются рабочий RC2 и запрет повтора №93. Это запись результата сборки, не решение о допуске.

---

## 2026-12-26 · RUN002 / CP37-D · TL03 · Подготовка BCS0, итог ядра и поздний сбор

Кандидат TL03 собран в исходниках на базе GitHub 7d0ce217fb1d7a3871bbbcc9d4c9584715448bc8 (индекс после b2fc1bbf3fe5466337cda2479f191b3a4a6f5bfe с решением TL и owner evidence). Воспроизведены и исправлены ошибки доступа GGTT и потери диагностики. Подтверждён один LOAD на успешной модели. Для Chuwi причина №93 остаётся UNKNOWN, физическое выполнение пары не доказано. Далее единый CP37-D через push, без загрузки устройства.

Linux x86_64, GCC 14.2, UBSan. Родитель локального дерева 6dcdcb8d583d90ab0ca4ce539adaddc329f2f290, точное дерево 14916537f2b4fc70871fe3f8361df3391a6da33a. Проверка старой модели воспроизвела затирание изменённого слова при установке и возврате, а также повторное использование частично закрытого отображения. NativeGpuMmio теперь сверяет значение внутри guard перед записью и помнит только действительно записанные роли. Неопределённый возврат сохраняет владение. Ненулевые PTE, включая present=0, заняты. Из 512 записей выбираются четыре соседние и три дополнительные без пересечения с защищёнными диапазонами. Верхняя страница, переход между двумя страницами отображения, разнесённые слоты и чужие поля по краям проверены. Удержание соседних окон не доказано. Без расширения прав и повторных команд.

Внутренний синхронный наблюдатель фиксирует причину до unwind, ошибки владельца и очистки остаются раздельными. Счётчики относятся к классифицированной части выборки. Изменения CAP, MOCS, GOP, SMAP, VT-d, RC2, аппаратного контекста и публичных ABI не требуются. Копии результата и сведений провайдера сохраняются один раз. Вспомогательный модуль печатает итог при выходе из первого открытия после освобождения gLock. Он не вызывает повторно квалификацию, probe и запуск. При недоступном V4 используется отдельная согласованная выборка V3. При невозможности объединения сведения об исполнении недоступны. Модель ссылок по закреплённому модулю RenkuOS, включая новый получатель, проверена в check-profile-refs.py, код 0, 248/248.

Один дескриптор отчёта, монотонные окна 5 и 30 с. При доказанном переходе допускается одна замена устаревшей выборки. Таймаут и потеря данных исключают complete. Отдельные EARLY, RUN002 и ROUTE, ожидание запаздывающего syslog после результата. Исторический NOT_RUN с шестью пробами и отрицательный контроль оставлены. classify-candidate.py --late93 распознал исходный TXT без обёртки, код 0, 8009491 мкс. Первый прогон run-bcs0-host-tests.sh вернул 1 из-за изменения размера CopyJob на 24 байта. Наблюдатель перенесён в параметры вызова. Исходная проверка не изменена, CopyJob снова 17392 байта, probe 2720 вместо 18368 в старой модели. check-probe.sh, check-diagnostic-opens.sh и check-route.py дали 0.

Повторные bash experiments/run002/run-bcs0-host-tests.sh и bash experiments/run002/run-host-tests.sh дали 0. Включены 7/7 сквозных компоновок, 9/9 проверок нижнего уровня и очистки, прежние 19/19 пары, 32/32 виртуальных временных и диагностических сценария, 28 сценариев маршрута, 233/233 переходов VT-d. Подтверждена проверка позднего случая с 14 паузами и одним модельным запуском. replay-cp35.sh --dir для 221 файла 6ad37a3 дал 0, все 7 отказов проверены. Дополнительно recheck-hooks.sh дал 0, 8 проб и 6 отрицательных ELF. Только модели хоста.

---

## 2026-12-26 · RUN002 / CP37-D · TL03 · Проверка индекса GGTT и воспроизведение №93

Воспроизведены и ранний INVALID, и неоднозначный BLOCKED до отправки. Применён точный TL03-index.patch, исключена промежуточная адресация вне узкого отображения PTE. Физическая причина №93 остаётся UNKNOWN. Следующий шаг — сохранить отказ подготовки до очистки и дождаться терминальной записи без повторной команды.

Основа GitHub 959e5c04ea3e5e847d45f1e138446ed77ea8e3f1, 518 путей, точное дерево aaf6fe435892cf8a4506a0ef65b62df6cbac03cd, активных запусков нет. На локальном родителе fadcc8e7828d9978b119e6ef0dacf07a55a03a2a сохранён TL03-journals.patch. Материалы владельца учтены в CP37D-RUN93-OWNER.md. Исходные частные данные остаются вне репозитория.

Linux x86_64, Python 3, g++ C++17 -O2 -Werror и UBSan. Манифест TL03 LATE 19/19. На чистом дереве python3 -B host/replay93.py "$PROJECT" дал 5/5, python3 -B host/late-joined.py "$PROJECT" дал 7/7, bash host/pair/replay.sh из дерева дал 5/5. Коды 0. На моделях содержимое GGTT и готовность BCS могут дать одинаковую блокировку. Результат по кэшу №93 не указывает на MOCS.

Для обоих патчей git apply --check --index --whitespace=error-all и git diff --cached --check дали 0. Точный индексный патч 06be7402e3d5c96b268c31e1fd8a20529e5f824f11f34c0dbe32160e5362ea0a меняет NativeGpuMmio.cpp и .h. Индекс вычисляется как разность целых до адресации, ёмкость проверяется вычитанием после проверки размера. Сравнение cmp для повторов 7/7 и 5/5 дало 0. bash tests/run002-policy-pair/check.sh 19/19 и tests/run002_native_mmio.cpp с флагами run-bcs0-host-tests.sh дали 0. Публикация планируется после интеграции.

---

## 2026-12-26 · TL02 · №93 загружен, Copy + Fill заблокирован до отправки · TL03

[Итог аппаратной попытки и поздний отчёт](experiments/run002/evidence/CP37D-RUN93-OWNER.md). SMAP включён, GOP 0/0, picture=equal. Поздний результат BLOCKED за 8,009491 с, startup=0, cleanup=OK. Отправка отсутствует, DMA не переключалась. V4 reason=none. Общий код MEMORY_POLICY_REJECTED скрывает точное место отказа. Следующий шаг — подготовка задания, GGTT и исправление автосбора. Допуск №93 использован.

Проверка TL на Linux x86_64 с g++ и UBSan. База 959e5c04ea3e5e847d45f1e138446ed77ea8e3f1, код ea61158ef29da6b7bb40bfa09c5d893daecb6c65. Из пакета TL03 LATE выполнены python3 -B host/replay93.py "$PROJECT" и python3 -B host/late-joined.py "$PROJECT", код 0. Пройдено 5 сценариев автосбора и 7 сценариев с моделью платформы. Пять разных отказов дают все те же поля позднего отчёта, кроме времени. Топология модели выбрана по engine_mask, в макете использовано значение B_NOT_ALLOWED закреплённой ОС. Физическая причина не уникальна. Кандидат TL03-index.patch проверен отдельно на хосте, требует интеграции и нативной проверки.

## 2026-12-26 · TL02 · Принят образ №93 для одной диагностической загрузки владельцем

[Actions №93, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426) · исходники `ea61158ef29da6b7bb40bfa09c5d893daecb6c65`. Допуск TL действует только для RenkuOS-N150-BCS0-Live.iso, 323813376 байт, SHA-256 `d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851`.

Независимая проверка на Linux x86_64. Архив ревью SHA-256 `479631150d3ea1c72a20ec64ff99929ec8e05e4207413044164000725adc711f`. Проверены дерево сборки `517d1e312fbc9d33916d3644bdc00833ee2fff82` (518 файлов) и дерево журналов `aaf6fe435892cf8a4506a0ef65b62df6cbac03cd` на `959e5c04ea3e5e847d45f1e138446ed77ea8e3f1`. В GitHub успешны 16/16 шагов.

Все следующие команды вернули 0. В каталоге ревью `sha256sum -c SHA256SUMS.txt` дал 59/59, `bash replay/recheck.sh "$LIVE_ZIP"` дал 105/105 по двум артефактам, совпали ESP, ядро из HPKG, GOP, 9 ELF, два ускорителя RC2 и статическая проверка стека. `bash replay/recheck-hooks.sh "$PROJECT"` подтвердил 8 сценариев. В дереве сборки `bash tests/run002-gop/run.sh` дал 27/27. В каталоге ревью `python3 -B replay/check-profile-refs.py "$PROJECT" "$MODULE_CPP" "$MODULE_H"` дал 248/248 на модели. Отдельно `python3 -B verify93.py "$ISO" "$DIAGNOSTICS"` перечитал сжатое содержимое HPKG напрямую и сверил полное ядро с ресурсами и байты 9 ELF.

Для подтверждения аппаратного результата нужны согласованные статусы обеих операций, `candidate_execution=HARDWARE_PASSED`, `submitted_mask=3 verified_mask=3`, `picture=equal`, `dma_transition=RESTORED`, `gpu_submission=RETIRED`, `verification=COMPLETE`, `first_failure=NONE`, `cleanup_status=OK` и отсутствие ошибок запуска и завершения. Строка `capture=complete` подтверждает только сбор.

На момент решения загрузок ISO, QEMU/OVMF и физических испытаний №93 нет. Проверка BCS0 может начаться до рабочего стола. Только отдельный Live USB на Chuwi MiniBook X N150 без установки, без изменения BIOS, SMAP и VT-d. Один запуск, остановка при первом сбое или неясном результате. Следующая точка — исходные RUN002, ROUTE при наличии и syslog либо фото первой ошибки от владельца. Отсутствие повторной паники №92, регистрация GOP, поворот, Copy, Fill и восстановление VT-d требуют проверки на ноутбуке. Подробности и критерии в RUN-LOG.md.

## 2026-12-26 · RUN002 / CP37-D · TL02 · BCS0 Live №93 собран, ожидается независимая проверка образа

[CP37-D BCS0 Offline Pipeline №93, run 51857373426, attempt 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/attempts/1). Событие push в fix/intel-extreme-n150. 25.12.2026 22:27:09–22:38:04 UTC, 26.12.2026 по времени владельца. Единственный запуск TL02, 16/16 шагов success. Повторных сборок не потребовалось.

Локальный aed56a2afd8097ab46a11b14c0cf2ffcdab64663 соответствует GitHub ea61158ef29da6b7bb40bfa09c5d893daecb6c65, parent 869d535184e81ecf6489ce0f4d62f26ec1a3b074. Дерево 517d1e312fbc9d33916d3644bdc00833ee2fff82, все 518 файлов и режимы сверены после публикации. Проверяемый код изменён в experiments/run002/boot/{apply-renku-gop.py,check-candidate-package-bcs0.sh,check-gop-kernel.py}, experiments/run002/kernel/verify-native-outputs-bcs0.sh и tests/run002-gop/{kernel-package.py,run.sh}. Ещё пять путей — RUN-STATE.md, PROJECT-STATE.md, RUN-LOG.md, experiments/run002/QUALIFICATION.md и experiments/run002/evidence/TL02-BUILD.md. Данный коммит меняет только эти пять журналов.

GitHub Actions Linux, RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767. Stage 0–6 успешны. BCS0 Host с UBSan, Full Host, CP35 с семью ожидаемыми отказами, staging, Jam девяти целей и @minimum-anyboot, инвентаризация ELF и RC2, извлечение из образа и финализация дали код 0. Хеши восьми преобразованных входов ОС и трёх заголовков совпали с локальными. Передача двух ZIP завершилась успешно.

| Файл | Байт | SHA-256 |
|---|---:|---|
| [RenkuOS-N150-BCS0-Live-93.zip](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17876818352) | 323826182 | efdd0eb8e26844045f793fbc9f301706d6984cf7aba2da40fdfbee8151164db6 |
| [CP37D-BCS0-offline-evidence-93.zip](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17877296132) | 1238274 | ffe49f1c7cdd38392103f5a4d4bb15285f0d9539ec6b7441fa566bc14d39b713 |
| RenkuOS-N150-BCS0-Live.iso | 323813376 | d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851 |

Оба артефакта действуют до 25.03.2027 22:27:09 UTC по данным API. Сверены run, attempt, время, ID, размеры и digest. Локально на Linux x86_64 с Python 3.12.16 и GNU binutils в пакете TL выполнялись следующие команды. В обозначениях ниже LIVE и PROOF — два исходных ZIP, ISO — извлечённый образ, GPU — исходники сборки, OS — исходники закреплённой ОС.

```bash
python3 -B replay/verify-live.py "$LIVE" "$PROOF" ea61158ef29da6b7bb40bfa09c5d893daecb6c65 51857373426
python3 -B replay/verify-live-extra.py "$LIVE" "$PROOF" "$ISO" ea61158ef29da6b7bb40bfa09c5d893daecb6c65 51857373426 93 --github logs/run-93-1.json logs/artifacts-93.json
python3 -B replay/inspect-image.py "$ISO" "$PROOF"
python3 -B replay/verify-native.py "$PROOF"
python3 -B replay/check-profile-refs.py "$GPU" "$OS/src/system/kernel/module.cpp" "$OS/headers/os/drivers/module.h"
```

Все пять команд дали 0. Проверены 105 сумм общего манифеста и отдельная сумма ISO. Модель ссылок 248/248, из них 104 однократных возврата, 136 карантинов и 8 отказов вне Live. Нормальный отказ вложенного put при корректных ссылках не подтверждён. Отдельно проверены восемь комбинаций вызовов инициализаторов и шесть дополнительных отрицательных вариантов ELF. Эти проверки не суммируются с квалификацией CI.

---

## 2026-12-26 · RUN002 / CP37-D · TL02 · сверка поставленного ядра GOP

Основание — решение TL01 ACCEPT OFFLINE и разрешение Project Owner на CI. Публикация через GitHub API без force с expected_sha. Удалённая база 9d918c8958950957d04bda238fe0ca122ef23ce5. Восстановлены все три дельты. Сопоставление локального SHA и GitHub при одинаковых деревьях приведено ниже.

| Локальный коммит | GitHub | Дерево |
|---|---|---|
| ed4e6b463593582c5c49a1f202eed85c6c331406 | 28348e8df379c1b0f9273ff67ca5897fcb23ff38 | d1daf54395164333775574fa1a1d069f1008fffc |
| 621fc888bd02924404dd9c4773bea7a5af406c39 | 593429558ebc65f3dce63891cffa260e0b0de526 | 1bc84473b6a869c9a94f7503f714866874ec2cae |
| b0ec607ca7c78c30e7188476f884f35df52f704b | 869d535184e81ecf6489ce0f4d62f26ec1a3b074 | 95b4452925c2ff3f639dd252ced07c2a29356f28 |

Проверены режимы и blob 515/515. Патч 36178614a6478ae091c4d0a67824c49beda1746282147a98b10cc6a6c9663cea применён один раз. git apply --check --index --whitespace=error-all и git diff --cached --check дали 0. Дерево кода до журналов 16d817c0e0b5b92a5d24a18555e1e4560cdeb9d1. Linux x86_64, GCC 14.2, Python 3.12. bash tests/run002-gop/run.sh и python3 -W error::SyntaxWarning -B tests/run002_bcs0_contract.py дали 0. Проверены преобразования 8 файлов ОС и 3 панели, 27 сценариев GOP, положительный ELF и 10 отрицательных случаев. Нативная компоновка, HPKG и сравнение с настоящим ядром ещё требуют результата Actions.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 · возврат ссылок и итоговые регрессии

Исправление от 621fc888bd02924404dd9c4773bea7a5af406c39. Коммит определяется по REVISION или git log -1 --format=%H -- experiments/run002/evidence/TL01-GOP.md. Проверено дерево кода f472b3b5b29b0ad0ce971c95d03256df148a33f2 до этих пяти обновлений Markdown. replay/check.sh независимо восстанавливает его из индекса. Тестовые журналы находятся отдельно от исходников.

1. В одноразовой копии 621fc88 добавлен стенд возврата ссылок. bash tests/run002-vtd-native/check.sh вернул 1. Во всех девяти случаях программа передавала успех. Устранены игнорирование put_module в рабочей цепочке и повтор освобождения ссылки с неопределённым состоянием. Отклонение доступа до профиля и сбой после retirement различаются. При отсутствии настоящей эпохи не создаётся фиктивная. Первый отказ сохраняется отдельно от очистки.
2. Та же команда с исправлением дала rc=0. Три ошибки до отправки дали маски 0/0, шесть после завершения дали 3/3 в карантине. Отдельно проверены десять ошибок удаления областей. Штатный CLI различает читаемый карантин и недопустимые поля.
3. Linux x86_64, GCC 14.2.0, Git 2.56.1, Python 3.12.16, UBSan. Последовательно выполнены bash experiments/run002/run-bcs0-host-tests.sh, bash experiments/run002/run-host-tests.sh, sha256sum -c cp35-replay-inputs.tar.xz.sha256 в каталоге review, tar -xJf для этого комплекта, CP35_REFERENCE_KIT=KIT bash experiments/run002/review/replay-cp35.sh --dir CP35 и python3 -W error::SyntaxWarning -B tests/run002-probe-stack/check-route.py. Все шесть rc=0. В CP35 воспроизведены семь независимых отказов. В route прошли 27 случаев, 14 неполных либо противоречивых отчётов отклонены обоими парсерами.
4. Ограничения сохраняются. Модель не подтверждает устранение физической паники, реальный графический вывод или аппаратную работу. Выполнены только локальные изменения, проверки хоста и подготовка частной поставки для ревью.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 TEAM + A1 · интеграция на Linux

Связная интеграция от ed4e6b463593582c5c49a1f202eed85c6c331406, дерево d1daf54395164333775574fa1a1d069f1008fffc. Определение SHA этой записи через git log --diff-filter=A --format=%H -- experiments/run002/evidence/TL01-GOP.md. GitHub только чтение, 9d918c8, 489 файлов, после d21536d пять коммитов и 11 Markdown, активных запусков при сверке 0. Прежняя рабочая копия и три вспомогательные сохранены.

1. В отдельной распаковке sha256sum --quiet -c SHA256SUMS.txt, bash replay.sh probes и bash research/replay.sh BASELINE дали rc=0. Проверены 156 сумм входа, 84 Git blob исследования и пять журналов. На ed4e6b4 восемь проверок безопасного поведения TL-ALIAS, TL-LEASE, TL-POLICY и TL-REPORT 3–7 закономерно дали вместе rc=1.
2. Исправления и порядок владения описаны в [TL01](experiments/run002/evidence/TL01-GOP.md). Перекрёстная сверка выявила сравнение адресов до проверки TES, пропуск ошибки VM Map, окно клонирования при смене cache, смешение отказа политики и повторного чтения. Исправлено интеграцией. Дополнительно блокируется альтернативный вид GGTT через другую часть BAR2. Патч M2–M7 проверен git apply --check и перенесён в дорожную карту.
3. Linux x86_64, GCC 14.2.0, Python 3.12.16, Git 2.56.1. bash tests/run002-panel/run.sh, bash tests/run002-gop/run.sh, bash tests/run002-vtd-native/check.sh и bash experiments/run002/run-bcs0-host-tests.sh с UBSan дали rc=0. Прямой и косвенный возврат флагов #92 дали ожидаемый rc=92 до чтения. В 13 сквозных сценариях и 10 отказах очистки проверены маски, поколение, повторный вход, доступность панели и отказ выгрузки удерживаемых модулей. bash experiments/run002/run-host-tests.sh, проверка SHA и распаковка CP35, CP35_REFERENCE_KIT=KIT bash experiments/run002/review/replay-cp35.sh --dir CP35 и python3 -W error::SyntaxWarning -B tests/run002-probe-stack/check-route.py вернули 0 последовательно. В отдельной копии четыре поздних отказа put_module ошибочно оставили успешный статус. Это предмет следующего блока. Без push, CI, нативной сборки, ISO, QEMU, установки и устройства.

---

## 2026-12-26 · RUN002 / CP37-D · локальный кандидат после #92

**Локальный связный коммит от `9d918c8958950957d04bda238fe0ca122ef23ce5`**, tree базы `1d5f4c06c534567d25a8808b62ee0a03a9e935ad`. Идентификатор самого изменения находится в `REVISION` комплекта. В истории он определяется командой `git log -1 --format=%H -- experiments/run002/evidence/CP37D-SMAP-HOST-2026-12-26.md`. Новых публикаций, сборок RenkuOS, образов, QEMU, доступа к устройствам и установок нет.

1. Внешний пакет 3/3 и MASTER 89/89, `python3 -B tools/verify.py`, проверка стека #84/#90/#92 и KDL дали rc=0. Через GitHub только чтение. Ветка совпала с базой, проверено 489 путей, после #92 пять коммитов и 11 Markdown-файлов. В очередях и в исполнении на момент сверки 0. Сеть для прямого Git не дала рабочий checkout. Локально восстановлены объекты двух подлинных shallow-коммитов, сверены SHA и деревья.
2. Linux x86_64, g++ 14.2.0, Git 2.56.1, Python 3.12.16, C++17 с UBSan. `bash tests/run002-panel/run.sh` на базе и #92 с одним стендом вернул 92 на первом map. Старый `legacy` на RAM дал rc=0 и показал unreserve при живых панели и клоне. `bash tests/run002-vtd-native/check.sh legacy` на базе дал rc=0 по ожиданиям старых дефектов. Изменение слова после seal осталось незамеченным, предыдущий отказ перезаписан, отказ следующего снимка привёл к лишнему сравнению, читаемый отказ V4 был отвергнут CLI с rc=2.
3. Реализованы отдельные права, взаимное исключение читателей и detach, сохранение ID при отказах, контроль lease и backing, сквозной эталон, запрет новой работы после отказа, отдельный результат очистки, согласование V4, проверка исходных таблиц перед первой записью. Приватные версии модулей обновлены согласованно. ABI отчётов V1–V4 сохранён.
4. После правок обе целевые команды без `legacy` дали rc=0, возврат 0x03 в отдельной копии снова дал 92. На расширенном стенде первый запуск дал rc=1 из-за ожидания одного снимка в BootCompare. Отдельный park нужен для восстановления таблиц. Уточнено ожидание ровно двух снимков и обязательного сохранения отказа. Повтор дал rc=0. `python3 -W error::SyntaxWarning -B tests/run002-probe-stack/check-route.py` дал rc=0.
5. Первый `bash experiments/run002/run-bcs0-host-tests.sh` прервался с rc=2 на git archive отсутствовавшего в tar исторического `43a09ab4df7f9adf9d76eacb4461dc249a09bc44`. Получены и проверены 442 пути и SHA объекта. Контрольный сценарий оставлен без обхода. Итоговый последовательный прогон этой команды, `bash experiments/run002/run-host-tests.sh` и `CP35_REFERENCE_KIT="$kit" bash experiments/run002/review/replay-cp35.sh --dir "$work/CP35-6ad37a3"` дал 0, 0, 0. Входной kit проверен по SHA-256, распакован в отдельный каталог. Нетронутый CP35 совпал по 221 входу, воспроизведены семь ожидаемых отказов.
6. Результат ограничен хостом. Пишущий GOP блокирует допуск в pin. После PANIC фактические DMA, cleanup и quarantine неизвестны. Передано владельцу для независимой проверки. [Проверки, ограничения и восстановление](experiments/run002/evidence/CP37D-SMAP-HOST-2026-12-26.md).

---

## MASTER HANDOFF OVERLAY — 2026-12-25

Current published branch snapshot before this documentation-only sync: b99a5b83b421b409ca2e8c5343cda839b8243ca6. Last source/build SHA: d21536d3e067db588e43c2033e6e4b57cb590930. Pinned RenkuOS source: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.

Owner physical Run #92 KDL is a later physical event than its offline CI run: SMAP violation in NativeDisplayOwner::picture() during initial display snapshot/quiesce; ELF frame matching is 8/8 with #92 diagnostics. This is strong binary attribution, not proof of the USB-written ISO hash. BCS submission is not established; final DMA, cleanup, restoration and quarantine after panic are UNKNOWN.

The complete receiving-lead handoff, answers, artifact provenance, known gaps, source recovery script and first host-only task are in experiments/run002/evidence/MASTER-HANDOFF-2026-12-25.md. Historical entries below are preserved.

---

## MASTER HANDOFF UPDATE — OWNER PHYSICAL RUN #92 · 2026-12-25

**Remote baseline:** authorized branch `fix/intel-extreme-n150`; incoming HEAD `28aa06d79580cfe1ea8f92fe6714fe2bf06cb8a3`. Latest code commit and Run #92 build source: `d21536d3e067db588e43c2033e6e4b57cb590930`. Two intervening commits are documentation-only. Pinned RenkuOS source: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.

**Build result — PASS, offline only:** Actions Run #92 / `51767905819`, job `160038111120`, source `d21536d...`, attempt 1; Stages 0–6 PASS, 9/9 ELF64 targets, RC2 baseline 3/3 and accelerants 2/2 identical, HPKG/EFI/ESP and unbooted ISO generation PASS. ISO expected payload `RenkuOS-N150-BCS0-Live-92.iso`, 323,813,376 bytes, SHA-256 `f88b6f422a0cca7d704de8b348f6e80aeef15b8dd0df529ecb613dbd61518c24`; artifact 17841927126, ZIP SHA-256 `366c2b911d20f7c073fe471f971e25d044791ac34eba8a8569659717ede914fd`.

**Physical result — PANIC:** a later owner-supplied KDL photograph documents a physical Run #92 attempt. ELF stack verification matches 8/8 frames to the #92 diagnostic modules. This is strong binary attribution but not proof of the USB-written image hash. The ISO ZIP was not re-downloaded during this handoff pass; the inner digest is the previously journaled build verification, not a fresh USB hash.

**BCS0 hardware acceptance — NOT QUALIFIED:** the automatic exercise path entered and panicked with an SMAP violation in `NativeDisplayOwner::picture()` during initial scanout snapshot / cache-policy engine-quiesce preparation. The photograph does not establish a BCS0 submit, retirement, data verification, final DMA state, cleanup, restore or quarantine outcome. These fields are UNKNOWN / NOT ESTABLISHED, not zero and not inherited from Run #66.

**Likely source cause (not hardware-PTE proven):** `N150Panel.inc` creates the kernel-address-space physical scanout mapping with `B_READ_AREA | B_WRITE_AREA`. Pinned x86-64 VM semantics preserve these user bits while adding kernel permissions; PTE construction sets `X86_64_PTE_USER` when `B_USER_PROTECTION` is present. The kernel's raw read from `area_info.address` in `picture()` can therefore fault under SMAP with AC clear. The actual live PTE was not captured. Full evidence and confidence boundaries are in `experiments/run002/evidence/CP37D-RUN92-HARDWARE-SMAP-PANIC.md`.

**Project scope:** BCS0 code and offline qualification are substantial but physical copy/fill is not accepted. Full 2D, GPU composition/present, accelerated rotation, RCS/3D, Mesa Iris/OpenGL, VCS/VDBox decode (H.264/HEVC/VP9/AV1), Media Kit/playback, recovery/soak and complete release remain NOT DELIVERED or NOT HARDWARE QUALIFIED.

**Receiving lead's first task (not executed here):** build a host-side production-path regression for separate supervisor-only kernel and app_server user views of the same panel backing, preserving WC, bounds, both picture(false)/picture(true), lifetime/lease and quarantine. Do not change driver code until the regression distinguishes the mechanism. No SMAP disable, skipped snapshot/compare or weakened VT-d/DMA/retirement/rollback.

**Stop boundary for this handoff:** no driver edits, builds, Actions, QEMU, physical boot or GPU command. Prior image authorization does not transfer to another physical attempt. Preserve the existing 90° policy, RC2, installed RenkuOS, firmware and all safety gates.

---

# Журнал разработки RenkuOS · Intel N150

Время записей по Екатеринбургу, UTC+5. Тесты разделены по среде выполнения. История до точки 32 сохранена в [RUN-STATE.md](RUN-STATE.md). [Текущее состояние](PROJECT-STATE.md).

## 20 декабря 2026 · RUN002 / R16

| Этап | Задача и решение | Результат и доказательство |
|---|---|---|
| R16-01 | Восстановление с 8e0c0fd1e3c6320aa132f993874873c04f7a9d95. Сверка входа | SHA-256 ZIP b93bc42d43a784769c06cf4eadeaabbefdb3cf5f555d447e7e41cdecf6629cb5. Файлы 12/12, совпадение исходников 106/106 |
| R16-02 | Поддержка прежнего и нового форматов VT-d, предел IOVA 39 бит | 30/59 → 59/59. Патч Team Lead в a964e80ca60a5e0f999db096e0d3ee18168df272. Повтор 19 программ с UBSan, EDU на AW 1 и 2 по две проверки |
| R16-03 | Linux i915 и IOMMU разделены. Локальный владелец ядра теперь выделяет только IGD, графический клиент получает IOVA | [Граница владения](experiments/run002/kernel/VTD-TAKEOVER.md). Не меняем общий DRHD, GART RC2, MIPI DSI и параметры BIOS |
| R16-04 | Сборка ядра и EFI, пробный минимальный образ | Jam прошёл. В следующей сборке компилятор отметил неинициализированный указатель bootPartition. Исправлен и проверяется до доступа. Для снимка ACPICA необходим буфер 4096 при длине DMAR 136, вызов исправлен |
| R16-05 | Новый поставщик v2, журнал этапов, контроль GT, снимок 9 216 000 байт | 7/7 с имитацией ядра. Успех, не-Live, GuC активен, потеря STOP, тайм-аут, изменение кадра, остановка ядра. Результаты имитации не переносятся на Chuwi |
| R16-06 | Первый Live USB с поставщиком, QEMU q35 TCG / OVMF | SHA-256 67a0fae8bc24fdb8edf00883d6e74c782cba2fb5845a8a3eaf3da6d415b48b3d. [Отчёт гостя](experiments/run002/evidence/R16-06-USB.txt). v2 загружен, modules=7f, live_usb=1, чужая плата, отправок нет. llvmpipe, четыре программных декодера, по три кадра |
| R16-07 | Сохранение эталонной RC2 отдельно | [Три SHA-256](experiments/run002/evidence/R16-RC2.sha256). Побайтовое совпадение по эталонным хешам. Установка не выполнялась |

### Реестр дефектов и решений

| Номер | Статус | Причина, действие и критерий закрытия |
|---|---|---|
| TL-RENKU-016 | Исправлен локально | AW не учитывал раздельные форматы. Два физических формата страниц таблиц проверены в EDU. Параметры Chuwi предстоит прочитать |
| TL-RENKU-017 | Исправлен в пакете | В R15 отсутствовал поставщик v2. Получено успешное разрешение всех семи проверок модулей в гостевом ядре |
| TL-RENKU-018 | Открыт | Фактическое состояние IGD неизвестно. Для приёмки нужны результат CSB и данных, равенство кадра, возврат домена, освобождение и аппаратный отчёт |
| TL-RENKU-019 | Открыт | В штатном FFmpeg отсутствует VA-API, llvmpipe исполняет GL. Для ускорения необходимы рабочий транспорт RCS/VCS, нативные драйверы и подтверждение завершения |

### Аппаратный журнал владельца

Новых запусков на 46D4 нет. Ранее подтверждены вывод RC2 и ручной поворот 90°. Аппаратная проверка RUN002 остаётся NOT_RUN. Для следующей записи сохранить SHA образа, способ загрузки, состояние панели, этап, результат копирования, заливки, возврата домена и оценку восстановления.

## RUN002 / R17 · Повтор архива и практический пересмотр
- Архив 8e0c0fd: SHA-256 b93bc42d43a784769c06cf4eadeaabbefdb3cf5f555d447e7e41cdecf6629cb5, 12/12 файлов. Базовые 18/18, сравнение 30/59 → 59/59; исправление уже в a964e80.
- Нативный BCS0 выбирает действующий UC для частных PPGTT-листьев из слотов 1–3. Нет перепрограммирования PAT/MOCS и ослабления DMA-проверок. Итоговый верификатор отдельно требует восстановление VT-d и сохранение изображения. Модель/компиляция не подтверждают физический запуск.
- [Финальный USB Live в QEMU/OVMF](experiments/run002/evidence/R17-USB-QEMU.txt): EFI valid, провайдер v2 найден, реальная загрузка виртуального USB, чужой GPU отклонён, NOT_RUN. Первый локальный образ писал реестр не в файл; в итоговом образе перенаправление проверено по извлечённому отчёту, а выбор пакета требует канонический блок. [Контрольные суммы, состав и тесты](experiments/run002/evidence/R17-BUILD.txt).


## 21 декабря 2026 · RUN002 / R17 · физическая приёмка Chuwi не пройдена

Источник: 06-CHUWI-R17-RU.md из комплекта владельца, решение Technical Team Lead от 20.12.2026. Дата события на фото отдельно не установлена; дата ниже — дата внесения записи. Исходный TXT не передан. Значения вручную переписаны Team Lead с фотографии, это не полный исходный отчёт.

| Поле | Результат владельца |
|---|---|
| Live R17 | Загрузка на физическом Chuwi состоялась |
| Hardware acceptance | FAILED |
| RUN002 | OPEN |
| candidate_execution | BLOCKED |
| phase | prior_tree |
| startup | -2147483633 |
| submitted_mask / verified_mask | 0 / 0 |
| prior_AW / selected_AW | unknown / 2 |
| teardown | 0 |
| GPU DMA / submission | 0 / 0 |
| Установка | HOLD; установленную RenkuOS не менять |
| Повтор R17 | Не требуется; не повторять |

На физическом устройстве подтверждены соответствующий PCI ID, EFI inventory (11 записей), DMAR и экранный scanout. Команда BCS0 не была отправлена. Поэтому этот прогон не проверяет BCS copy/fill, GPU retirement, возврат активного домена или производительность. teardown=0 отражает успешную очистку; это не доказывает, что домен ранее переключался. prior_AW=unknown не доказывает несовместимость старого формата таблиц.

Отчёт Team Lead перечисляет семь разных модельных условий, которые приводят к одной и той же видимой фазе prior_tree: корень не в EFI inventory; пересечение корня с RMRR; отсутствие резерва дочерней таблицы; посторонняя запись корня; неподдерживаемый старый AW; large page; изменение дерева при повторном чтении. Ни одно из этих условий пока не установлено как фактическая причина на ноутбуке.

Независимые результаты и границы доказательств: experiments/run002/evidence/R17-CHUWI-OWNER-REPORT.md. Сохранены также исходные R17 QEMU NOT_RUN и R17 build records; они не заменяют физический результат.

## RUN002 · дисциплина сохранения работы

С этого этапа каждый связный блок реализации сопровождается изменениями в GitHub в той же рабочей ветке:
- исходный код и тесты коммитятся вместе с обновлением RUN-LOG.md;
- RUN-STATE.md и PROJECT-STATE.md обновляются по итоговому состоянию, а не оставляются на предыдущем checkpoint;
- затронутый архитектурный раздел, qualification/evidence и инструкции восстановления обновляются при изменении соответствующего контракта;
- незавершённый или заблокированный результат записывается как незавершённый; гипотеза не становится причиной отказа без доказательства;
- перед каждым коммитом сверяется удалённый HEAD; используется только fast-forward/expected-SHA update в fix/intel-extreme-n150;
- main, установленная RenkuOS и физический запуск R17 не затрагиваются.

Этот документационный коммит не утверждает, что исправления TL-020/TL-022 интегрированы или прошли тесты. Подготовленные в предыдущей попытке Git blobs не вошли в дерево коммита и не считаются сохранённой реализацией. Их нельзя использовать как доказательство выполненной работы; изменения надо повторно внести на актуальную базу, с тестами и журналом.

## 21 декабря 2026 · CP36 WIP

| Checkpoint | Parent / commit | Changes | Verification |
|---|---|---|---|
| CP36-CI-01 | `6ad37a384037100e5f5d0fbecedf7a82af5bf10c` → `ce472c1421f84c51572f0f53ff7bbd4de0068bb4` | `.github/workflows/n150-live.yml`: removed automatic push trigger; Live job now requires manual workflow dispatch | GitHub ref and commit re-read; only one file changed; parent exact |
| CP36-P0-WIP | `ce472c1421f84c51572f0f53ff7bbd4de0068bb4` → `4b4d132c6c508afc16782d64dc761aaacf1f8230` | 20 files: typed VT-d first failure, separate cleanup/DMA/GPU states, v2 ABI, tests, R17 validator and staging include | GitHub ref, commit parent, changed files and seven critical blob SHA re-read |

### CP35 baseline path repair
Initial supplied replay stopped at FileNotFoundError before reading baseline inputs. Correct path is `reference-kit/evidence/blobs-cp35.tsv`; patches/expected outputs live under `reference-kit/review/`. The path-aware runner `experiments/run002/review/replay-cp35.sh` now validates asset layout independently of CWD. Extracted kit result: `CP35_PATHS_OK manifest_entries=221 review_inputs=5`. Full baseline replay: NOT_RUN (no local Git object database and no clean CP35 export in this execution environment).

### Test/build result
- New CP36 host test suite on commit `4b4d132...`: NOT_RUN.
- Existing partial focused snapshot tests in the earlier environment: historical PASS only; they are not results for this commit and are not credited here.
- Native RenkuOS x86_64 build: NOT_RUN.
- QEMU/physical hardware: no new run. R17 FAILED remains historical source of truth.
- Live ISO workflow: manual-only; no push-triggered run is intended.

Next: validate Platform46d4 grant first-failure paths, run host qualification, expand existing n150 native workflow to build the separate RUN002 targets, then execute one native runner build.

## CP36 native build baseline — run 50688939214

- GitHub Actions run: [50688939214](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50688939214), run number 6.
- Source branch/SHA: `fix/intel-extreme-n150` / `2c79b51df4d45823ca7bc64ecb36f31e3c01c888`.
- Job: `driver`, job ID `156411401461`, runner image `ubuntu-24.04`, result SUCCESS.
- Native cross-compiler image was pinned to `ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767`.
- RenkuOS source was pinned to `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Actual Jam targets built: `intel_extreme`, `intel_extreme.accelerant`, `intel_extreme_n150.accelerant`. Each produced an ELF64 x86-64 artifact.
- Artifact: `renku-n150-6`, ID `17390544874`, 205,894 bytes, ZIP SHA-256 `727d81e38afd01e9ab97300846c8cbef7313b740f32ee1e0130a9450170621d3`. All 12 entries in the embedded SHA256SUMS matched on independent download.
- The disposable `/tmp/RenkuTest` mock install/duplicate-protection/rollback checks passed. This did not modify the runner's RenkuOS or the owner's installed system.
- **Scope limitation:** this is a native build PASS for the existing RC2/accelerant targets, not a native build of the new CP36 RUN002 modules. Run #6 did not invoke the CP36 host-test suite, did not stage `n150_offscreen_review`, and did not compile `n150_run002`, `n150_platform_46d4_contract`, `n150_display_owner`, or `n150-candidate-report`.

The next workflow checkpoint expands the same serial native job to run the CP36 host suite, stage the separate RUN002 sources, and compile those five additional native targets. CP35 full baseline replay remains NOT_RUN because the review input ZIP is not yet committed in the branch; the earlier path-only check does not substitute for the baseline replay. Live ISO/QEMU remains manual-only; no Live run, new ISO, physical test or installation occurred.

## CP36 host test run 7 — failure and correction

- Run: [50689981394](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50689981394), branch SHA `3c45a8a618e560c7ec8d323a6b15c97944f54cfd`.
- CP36 host step failed with exit code 1 in `tests/run002_candidate_ledger.py:23`: `contradictory failed ledger was accepted`.
- Before that assertion, 61 PASS markers were emitted by the preceding offline C/C++ regressions and mock integrations. This is partial progress, **not** a host-suite PASS.
- CP35 baseline step and native build step were skipped because the host step failed. No native RUN002 build occurred on run 7.
- Root cause: both copy/fill status/result pairs were successful, but an outcome labelled `FAILED` was allowed with `elapsed_us=0`.
- Correction: the candidate text validator now rejects a successful pair with zero elapsed time, independently of the final outcome label. A new negative fixture covers that contradiction.
- Next: rerun the serial host+native workflow on the corrected commit. Do not count run 7 as accepted qualification.

## CP36 host test run 8 — ABI layout failure and correction

- Run: [50690217203](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50690217203), source SHA `0b1c903d9bca6a73f12e0b50530ed2c91c374788`.
- Result: CP36 host step failed with exit code 1. The preceding offline C/C++ regressions completed and the candidate ledger validator passed: 13/13 known negatives, 20 further contradictions rejected, 20/20 synthetic positive consistency controls, QEMU `NOT_RUN`.
- Failure: `tests/run002_platform_evidence.cpp` caught incorrect ABI assumptions. The v1 `phase` field is at offset 24 (not 16). The v2 payload fields total 108 bytes, but 8-byte structure alignment made `sizeof(n150_platform_status_v2)` equal 112. The old assertion had incorrectly required 108.
- Correction: preserve v1 at exactly 64 bytes; set v1 `phase` offset 24; explicitly add `reserved2` at v2 offset 108 so the 112-byte layout has no implicit tail padding. V2 validates both reserved words as zero. Compile-time assertions and host tests now check the full layout.
- Native RUN002 targets were not built on run 8 because the host step failed. No Live/QEMU/physical execution occurred.
- Next: run the serial host + native workflow against the corrected ABI commit; if host passes, inspect stage-source and native Jam results.

## CP36 host test run 9 — compile integration defects and correction

- Run: [50690434633](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50690434633), source SHA `778bc52a7c15d792c66bb4fcfa9508bd19df576f`.
- Result: CP36 host qualification failed with exit code 1. The v1/v2 ABI static assertions passed on this run. The ledger validator also passed all 13 CP35 negative examples, 20 further contradictory examples and 20/20 synthetic positive consistency controls; historical QEMU remains `NOT_RUN`.
- Compile failures in the new `coverageMatrix()` integration fixture: missing include for `decodeN150DmarV2`; local `bytes[136]` shadowed the 64 MiB fixture range constant; status enum conditional required explicit `int32_t` conversion. The native source also referenced `B_ERROR`, which is not declared in the pinned RenkuOS headers.
- Corrections: include `N150DmarProfile.h`; rename the local ACPI buffer to `dmarBytes`; cast both status alternatives to `int32_t`; use the already-supported `B_BAD_DATA` as the generic read/diagnostic error status.
- Baseline replay and native RUN002 build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: rerun on the corrected source commit. Any additional compiler or test failures must be recorded and fixed without weakening admission or DMA safety.

## CP36 host test run 10 — DMAR fixture capacity correction

- Run: [50690669874](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50690669874), source SHA `563e393765666315c4289bfc0c29f5fa8d5bb59d`.
- Result: CP36 host qualification failed with exit code 134 in the new `coverageMatrix()` integration fixture. Earlier steps had passed: v1/v2 layout compile assertions, ledger checks, VT-d synthetic transitions (233/233), and the existing four-level VT-d checks.
- Exact failure: the fixture requested a 136-byte DMAR snapshot while the mock ACPI provider intentionally requires the caller's capacity to be at least `RENKU_N150_DMAR_CAPACITY` (4096). This was a fixture-contract violation, not a DMAR decoder failure.
- Correction: allocate the 4096-byte bounded snapshot buffer, then independently assert that the provider reports the actual 136-byte descriptor length before decoding. No parser bound or production capacity was relaxed.
- Baseline replay and native build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: rerun on the corrected fixture commit and continue through all subsequent host checks.

## CP36 host test run 11 — provider diagnostics validation

- Run: [50690849613](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50690849613), source SHA `644c89dd56df683db3a27b76c2727b70c2f02904`.
- Result: CP36 host qualification failed with exit code 1. The previous abort from the mock DMAR snapshot capacity was fixed; the fixture now requests 4096 bytes and checks the actual 136-byte descriptor length.
- Host checks before the final integration fixture: candidate ledger checks passed; VT-d synthetic transitions passed 233/233; the four-level VT-d/parser tests passed. New provider cases 1–16 and 19–21 passed. Provider cases 17 (route lost) and 18 (root page reported VM-owned) failed the v2 snapshot validation assertion.
- The previous assertion did not print the snapshot fields, so the exact inconsistent field is not yet established. A diagnostic-only fixture change now prints v2 enum/status fields for those cases (no physical addresses, IOVAs or page-table data) so the next run can identify the mismatch.
- CP35 baseline and native RUN002 build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: use the printed v2 fields to correct the provider/validator contract and rerun the serial host suite.

## CP36 host test run 12 — v2 snapshot valid; provider fixture mismatch

- Run: [50691112986](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50691112986), source SHA `e2b46425a5160353fd28f04a7b3abc2f49b528b3`.
- Result: CP36 host qualification failed with exit code 1. The v2 snapshot-validation assertion itself no longer aborted; the diagnostic branch returned valid v2 records for provider cases 17/18, but a later expected-result predicate failed.
- Cases 17 and 18 are route lost after predecessor mapping and VM ownership of the prior root. Both cases must remain fail-closed; route loss may legitimately retain the owner lease and return `CleanupPending` instead of a clean `Stale`.
- A follow-up fixture update distinguishes route-loss retained cleanup from normal successful cleanup, prints the actual/expected failure code and stage plus each independent predicate, and flushes before the child process exits. No physical addresses, IOVAs or page-table data are printed.
- CP35 baseline and native RUN002 build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: use the per-predicate output to set the exact expected outcome for each case, then rerun the serial qualification.

## CP36 host test run 13 — early policy-stage VM refusal identified

- Run: [50691371258](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50691371258), source SHA `e9c3a2ec04944cbb04d65af83ec3cc6d980228c3`.
- Result: CP36 host qualification failed. Prior predecessor refusal fixtures 0–8 and 11 passed. The VM-owned fixture (index 10) reported first failure `TABLE_VM_OWNED` but at `acquire_policy`, not `prior_reservation`. That is consistent with the production order: `buildPolicy()` rejects the EFI/VM-owned range before the code reaches `N150_PRIOR` or selects an AW. The test incorrectly expected a later-stage root reservation check.
- Route-lost fixture (index 9) returned false before its per-fixture line was flushed; the debug print was still lost through child `_exit`. The current correction flushes the invalid-v2 and per-fixture diagnostic lines and prints actual phase, formatKnown and selectedAw fields.
- Correction: model the VM-owned case as an early fail-closed `acquire_policy` refusal, with no selected AW and the prior-tree phase not reached. Route-lost's actual cleanup state is still being established; no clean teardown is assumed from the earlier output.
- CP35 baseline/native build did not execute because host qualification failed. No Live/QEMU/physical execution occurred.

## CP36 host test run 14 — pre-publication VT-d quarantine clarified

- Run: [50691593137](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50691593137), source SHA `ffee0ed09edc31c337df825bd6f37c0d2853f4f8`.
- Result: CP36 host qualification failed only in the provider fixtures 17/18; ABI and ledger regressions were already passing.
- Route-lost (fixture 17) v2 diagnostics were valid in layout but rejected by the old cross-field rule: `failure=TABLE_ROUTE_LOST`, `stage=prior_table_read`, `native_status=-6`, `cleanup_status=-1`, `dma_transition=QUARANTINED`, `gpu_submission=NONE`, `verification=NOT_RUN`, `outcome=NOT_RUN`. This is a fail-closed VT-d/predecessor quarantine before any GPU submission. The candidate must remain NOT_RUN; the separate DMA state accurately says quarantined.
- VM-owned prior range (fixture 18) is correctly rejected earlier by `acquire_policy` during policy page scanning, before `N150_PRIOR` and before AW selection. It must not be reported as a later root-reservation failure.
- Correction: v2 now permits DMA quarantine with GPU submission NONE and candidate NOT_RUN. If a GPU command was published/uncertain, candidate outcome must still be QUARANTINED. Added ABI test for early VT-d quarantine and route-loss fixture expectation.
- CP35 pack: a single-layer `tar.xz` archive was built from the immutable extracted CP35 review inputs; SHA-256 `04f66b3d87c3cb00227cf3d409194ead62785e4405c945abed6888c86c30cf61`; manifest 221 entries, review assets 5. CI is updated to verify checksum, extract, and run full replay against the pinned CP35 git object tree.
- Next: execute the next serial runner to qualify the v2 transition, all provider cases, CP35 replay, and native RUN002 build. No Live/QEMU/physical execution.

## CP36 host test run 15 — quarantine test expectation correction

- Run: [50692637388](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50692637388), source SHA `980d09240844b99b7b91a9b3ce9febaee9688900`.
- Result: CP36 host qualification failed at `tests/run002_platform_evidence.cpp:95`. The previous C/C++ regressions and strict candidate-ledger validator had passed: 13/13 known negatives, 20 further contradictions rejected, 20/20 synthetic positive consistency controls, QEMU `NOT_RUN`.
- The failing assertion still expected `DMA_QUARANTINED + GPU_NONE + outcome=BLOCKED` to be invalid. That is not valid as a universal rule: a candidate may be blocked before GPU publication while the separate VT-d owner remains quarantined.
- Correction: accept the pre-publication case when `gpuSubmission=NONE` and verification is not complete; reject the same blocked outcome once GPU publication exists. The early VT-d `NOT_RUN` quarantine case is also retained.
- CP35 baseline replay and native build were skipped because the host step failed first. No Live/QEMU/physical execution occurred.
- Next: rerun on this ABI test correction. If host qualification passes, the same serial runner will verify the CP35 archive checksum, replay the 221-blob baseline and continue to native RUN002 build.

## CP36 host test run 16 — route-loss retention confirmed

- Run: [50692918943](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50692918943), source SHA `cb53cd69c299018c485bde84e60e8c49f757a41f`.
- Result: CP36 host qualification failed only in the route-lost provider fixture (index 9). The ABI v2 cross-field test now accepted pre-publication DMA quarantine correctly. Candidate-ledger tests and earlier VT-d transitions passed; predecessor refusal fixtures 0–8 and 10–11 passed; provider cases 1–16 and 18–21 passed.
- Actual route-lost state:
  - first failure `TABLE_ROUTE_LOST` at `prior_table_read`;
  - result `CLEANUP_PENDING`, native first status `-6`, cleanup status `-1`;
  - lease/display/power remain held;
  - old predecessor page mapping is released (`old_views=0`);
  - three VT-d MMIO register views remain retained (`register_views=3`) under quarantine;
  - no GPU command, no data pages and no second-level tables are published.
- The production state is fail-closed; the test incorrectly required `register_views=0`. Correct expectation is three retained register views until safe recovery is proven. This is not a successful cleanup.
- CP35 replay and native build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: update the one fixture predicate and rerun. If host qualification passes, execute CP35 baseline replay from the committed, checksum-verified review kit, then native RUN002 build.


## CP36 host test run 18 — second predecessor fixture was malformed

- Run: [50735117146](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50735117146), source SHA `bcbdf77a067b88e518e75250ac0898edf9b77d1e`.
- Result: host qualification failed with exit code 134 at `tests/run002_vtd_predecessor.cpp:56`, the shared typed-refusal assertion. The zero-root input correction was reached; the separate `hostBits=38` check remains intact.
- Diagnosis: the following test labelled “unaligned child page” supplied `(base+1)|1`. Bit 0 is the permitted present flag; after masking flags the address resolves to `base`, already retained as the root. The fixture therefore does not represent an unaligned child; parser logic classifies it as a cycle/alias.
- Test-only correction: exercise `InvalidPage` by passing raw root `base+1`. The parser rejects the unaligned raw page before any page-reader call. No parser validation is weakened or changed.
- All preceding host suites and provider fixtures completed before the predecessor executable aborted. CP35 replay and native RUN002 build were skipped by the workflow's fail-fast sequencing. No sanitizer error was reported before this assertion; this is not a full sanitizer qualification pass.
- The fix to the first invalid-root input is commit `bcbdf77a067b88e518e75250ac0898edf9b77d1e`, parent `ac3748c6f7f0a1329215fb4f2ff15a27d0c6b01f`. This follow-up commit separately repairs the invalid-page fixture and records run 18. No Live/QEMU/physical test was run.


## CP36 host qualification and CP35 replay path — run 19

- Run: [50735392014](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50735392014), source SHA `4c85fe5741e79e71fb34a8ba1a23d2b24b29dd97`.
- **Host qualification: PASS.** The complete `bash experiments/run002/run-host-tests.sh` step exited 0. This includes the negative/positive candidate-ledger checks, provider fixtures, typed VT-d predecessor refusal matrix, ABI v1/v2 checks, native reservation tests and the script's UBSan-enabled C++ test builds. The previously failing zero-root and invalid-page fixtures passed.
- CP35 archive sidecar verification: PASS; `sha256sum -c` reported `cp35-replay-inputs.tar.xz: OK` (archive SHA-256 `04f66b3d87c3cb00227cf3d409194ead62785e4405c945abed6888c86c30cf61`).
- **CP35 replay: NOT EXECUTED.** The replay script exited 2 before validating the 221-entry manifest because the workflow set `CP35_REFERENCE_KIT` to the extraction parent, while the archive's expected `reference-kit/` directory is nested below it. The failure text was `CP35 replay assets NOT_FOUND`; it is not a baseline failure or a PASS.
- Native RUN002 build was skipped because the CP35 step failed. No native build evidence was generated by run 19.
- Workflow correction: detect whether the extracted evidence directory is directly under the temporary directory or under `reference-kit/`, verify the required manifest and patch paths, capture the replay command's pipeline exit code explicitly, and save both the replay log and PASS/FAIL status in the run artifact. The host status printf is also corrected to emit an actual newline.
- This workflow/log correction is committed separately from test code. No Live/QEMU/physical run occurred; R17 hardware acceptance remains FAILED.


## CP36 host qualification / CP35 replay run 20 — replay harness variable escaping defect

- Run: [50735664324](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50735664324), source SHA `dedbc4b06d3370f80cf0420732402f6d88f7990c`.
- CP36 complete host qualification: PASS; the workflow's host step concluded SUCCESS. All prior checks, including candidate ledger, provider fixtures, VT-d predecessor negative matrix and ABI checks, ran successfully.
- CP35 archive checksum: PASS; the sidecar check reported `cp35-replay-inputs.tar.xz: OK`, SHA-256 `04f66b3d87c3cb00227cf3d409194ead62785e4405c945abed6888c86c30cf61`.
- CP35 replay itself: FAIL before baseline execution, exit code 2. Run #20 proved the extracted manifest and first patch were present, but `replay-cp35.sh` still printed `CP35 replay assets NOT_FOUND`.
- Exact root cause from source inspection: three shell expansions were escaped as literals (`\${CP35_REFERENCE_KIT:-}`, `\${CXX:-g++}`, and `\${src:-.}`). In particular, the first one caused the script to ignore the correctly exported environment variable and test a literal string as the kit root.
- Correction: remove only the unintended backslashes before the three dollar expansions. No manifest entry, baseline blob, expected output, source parser, or test was modified.
- Native RUN002 build was skipped because replay failed before baseline verification. No CP35 PASS and no native build PASS are claimed. No Live/QEMU/physical test occurred; R17 hardware acceptance remains FAILED.


### CP36 native Jam grist resolution — published WIP checkpoint

The pinned RenkuOS source commit is `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Its `build/jam/KernelRules` defines `KernelAddon` using the target argument unchanged; the pinned in-tree `src/add-ons/kernel/drivers/pty/Jamfile` declares the standard driver as `KernelAddon <driver>pty`. CP36 declares the report driver in the same form: `KernelAddon <driver>n150_run002`. The previous CI request used the ungristed spelling `n150_run002`, which did not identify that declared target.

The native workflow now first performs a Jam dry-run against the quoted gristed target `"<driver>n150_run002"`, records the planned action/output in `n150_run002-jam-target-dryrun.log`, and requires the plan to reference `Run002ReportDriver.cpp` and `n150_run002`. The actual eight-target Jam invocation requests the same gristed target. This changes neither the driver declaration nor the expected artifact list.

A strict output verifier now requires exactly one output per expected basename, ELF64 and x86-64 headers, required global symbols, versioned module-ID strings, and explicit shared-library dependencies for the accelerants/report utility. It records each discovered build-tree path plus file, ELF-header, symbol and dynamic-dependency reports in the uploaded artifact. This checkpoint is an implementation change only; native CI must still prove Jam resolution, output production and all checks. CP36 remains WIP until that evidence is published.


### CP36 Run #22 — Jam grist graph confirmed; dry-run capture corrected

Run #22 (`50748236108`, source `d22e2f77bf598dccd0cf449eb410c21149da9937`) reconfirmed CP36 host qualification PASS and CP35 baseline replay PASS. The Jam dry-run did **not** report an unknown target. It resolved `<driver>n150_run002`, compiled the planned `Run002ReportDriver.cpp` source and resolved the link destination to `objects/haiku/x86_64/release/add-ons/kernel/generic/n150_offscreen_review/n150_run002`. This directly confirms the grist-qualified driver target and its output path.

The run then stopped because the dry-run attempted to write its log to `../out` from inside the cross-compiler container. The host runner's `out/` directory is outside the container bind mount, so that path did not exist in the container. Jam's dry-run printed the planned command graph, but the shell stopped before the actual Jam build; therefore this run is **not** a native build PASS and produced no accepted native target files. Its partial artifact `renku-n150-22` (ID `17414928073`, 47,346 bytes; uploaded ZIP SHA-256 `33a24e1008bc2e98e116770a615346d55795adefd01a59e72155ad5a15237f1e`) is diagnostic only.

The workflow now captures the dry-run log in the mounted `generated/` directory, verifies the exact planned `n150_run002` output path, enables pipeline failure propagation inside the container, then copies the log to the artifact output after the container exits. The actual eight-target Jam invocation remains unchanged apart from requesting the gristed driver target.

## CP36 native build qualification ACCEPTED · 21.12.2026

Run #23 (GitHub Actions run ID 50748847915) on built source SHA 576ef2a35ce68816ff070a0e1133ae05247698a8 completed SUCCESS. CP36 host qualification and CP35 baseline replay both passed; the native x86_64 stage built all eight requested targets. The Jam grist issue is resolved by requesting <driver>n150_run002; the actual driver ELF exists at generated/objects/haiku/x86_64/release/add-ons/kernel/generic/n150_offscreen_review/n150_run002.

Independent artifact audit passed: renku-n150-23 (ID 17416300727, 483655 bytes), ZIP SHA-256 30b71c8744990e0765c5e7ed9dcca7d9ba344efd61ee5ace25e4d1e45c0816c0. All 69 internal SHA256SUMS entries verified. Eight outputs are ELF64 x86-64; the actual RUN002 driver exports all six required driver symbols and the misc/n150_run002 device name. Versioned module IDs and all required runtime dependencies were verified. Full per-file hashes, paths, ABI results and run metadata: [CP36-NATIVE-RUN23.md](experiments/run002/evidence/CP36-NATIVE-RUN23.md).

**Scope boundary:** this accepts the CP36 source/host/replay/native-build/artifact qualification only. RUN002 hardware qualification remains OPEN. The physical R17 hardware acceptance FAILED remains unchanged. No Live ISO, QEMU, physical laptop, installation, firmware or GPU test was run. RC2, installed RenkuOS and main remain untouched.


## 21 декабря 2026 · CP36 Run #24 — authoritative evidence reconciliation

Run #23 (50748847915, built source SHA `576ef2a35ce68816ff070a0e1133ae05247698a8`) был первой полной успешной CP36 native build qualification. Run #24 (50750119798, built source SHA `cfa9d6262ca5071b6479d209fc1af61c6925da2e`) повторил весь CP36 host qualification, CP35 baseline replay, native eight-target build и artifact publication на финальном SHA. CP36 host exit 0; CP35 replay exit 0/PASS; native build PASS; 8/8 ELF64 x86-64. Artifact `renku-n150-24`, ID 17415249807, 483803 bytes, SHA256 `5eebbb8b80e9e412b4afe69cc3fba49cc92d4d9110c3f96ef483dee87f2be526`; independent inner SHA256SUMS 69/69 PASS. Полная таблица восьми файлов, SHA-256, ABI, SONAME и dependencies находится в [CP36-NATIVE-RUN24.md](experiments/run002/evidence/CP36-NATIVE-RUN24.md). Исторический [CP36-NATIVE-RUN23.md](experiments/run002/evidence/CP36-NATIVE-RUN23.md) не переписывался.

Текущие сводки исправлены: TL-020 validator прошёл CP36 host qualification; TL-022 typed first-failure/v2 reporting path прошёл host fixtures и native compilation. Это не physical runtime acceptance и не hardware diagnostic result. Сохранены неизменными исторические промежуточные записи, где интеграция ещё была WIP/NOT_RUN.

Граница: CP36 build/host/replay/artifact qualification ACCEPTED; RUN002 hardware qualification OPEN; R17 hardware acceptance FAILED. Не было Live/QEMU, установки, перезагрузки, firmware/VT-d или физического испытания.


## CP37-C incremental checkpoint 1 — bounded BCS0 rectangle request encoder

- Branch: `fix/intel-extreme-n150`; base HEAD `969c6489a35e6832be01a730cfe08494547762ac`.
- Added the fixed v1 `BltRequest` contract to `experiments/run002/CopyPacket.h`: XRGB8888 only, Fill/Copy only, exact private backing size, independent source/destination pitches and offsets, and overflow-safe bounded rectangle validation.
- Added a `packBcsRing(..., BltRequest)` production overload in `experiments/run002/BcsRing.h`. It reuses the established private PPGTT allocations and emits the existing ordered completion trailer; it does not publish a ring tail or acquire hardware authority.
- Extended `tests/run002_blt_rect.cpp` and `tests/run002_ring.cpp` with request validation and exact packet-word assertions. Both tests are already included by `experiments/run002/run-host-tests.sh`.
- Tests: **NOT RUN in this checkpoint**. The C++ regression cases have been added but not compiled or executed here; no PASS is claimed.
- Safety: no GPU command was submitted; no DMA/VT-d/ownership/quarantine rule changed; no scanout or RC2 change.
- Next: connect this request to pinned source/destination staging and the existing `CopyJob` retirement/verifier path, then add surface/session handles and an actual user-space consumer.


## CP37-C incremental checkpoint 2 — pinned BLT staging and CopyJob integration

- Base HEAD: `d40239343f79f759a1708ff4a503ef68a0d67dcc`.
- Extended `PinnedCopyMemory` with kernel-side full-surface source/destination snapshots, fixed Fill/Copy staging, byte-exact full-buffer verification, source-preservation checks and destination guard verification.
- Extended the existing `CopyJob` with `prepareBlt()`. The normal `prepare/submit/poll/cleanup` state machine, private PPGTT mappings, DMA/VT-d admission, GGTT reservation, CSB, publication, retirement, and quarantine remain the owner path. The destination surface is updated only after actual retirement and complete pixel/guard verification.
- Added forwarding through `NativeCopySession` and `CandidateEngineOwner`; this remains one resident device owner, not one owner per file descriptor.
- Failure handling: a rejected/uncertain publication or timeout clears borrowed surface pointers. Quarantined private DMA backing is not released. Fill rejects a source pointer and is admitted only when the existing native-color-fill capability is qualified.
- Regression changes: `tests/run002_pinned.cpp`, `tests/run002_job-fixture.inc`, `tests/run002_job.cpp`, and `tests/run002_blt_rect.cpp`. They exercise independent pitches, fill/copy output, complete source preservation, guard corruption, invalid geometry, overlapping surfaces and unsupported fill.
- Tests: **NOT RUN in this checkpoint**. Host tests are wired into the existing runner, but no compile/run PASS is claimed.
- Safety: no MMIO/GPU submission was performed; no owner, DMA, VT-d, scanout or quarantine admission was weakened. No RC2 binary or installed RenkuOS was changed.
- Next: publish the versioned kernel rendering device/API and client adapter, then connect a concrete pinned RenkuOS offscreen consumer. BCS0 remains hardware-disabled absent a real qualified platform owner.


## CP37-C safety correction — borrowed surface lifetime on definite non-publication

- Base HEAD: `d3968833da3e0fc0f497a69c0fd83bdad15625ed`.
- `CopyJob::submit()` now drops the caller-owned destination reference immediately when dispatch proves that no ring publication occurred, even if subsequent GGTT/DMA cleanup returns `CleanupPending`.
- `CopyJob::close()` does the same for a prepared-but-unpublished request. Kernel-owned backing, GGTT reservation and DMA lease remain retained while cleanup is pending; only the caller's borrowed surface reference is cleared.
- Added a test-only state observation (`hasBorrowedSurface()`) and two mock regressions in `tests/run002_job.cpp`: cleanup-pending close and definite pre-publication refusal.
- Tests: **NOT RUN**. Local clone is blocked by DNS resolution; no PASS is claimed. These cases are included in the next sequential host workflow.
- No BCS submission, ownership or quarantine relaxation.


## CP37-C checkpoint 3A — versioned rendering device and protected surface handles

- Base HEAD: `d16a1be09bd1face217a117f30f42e4524559620`.
- Added versioned `RenderAbi.h` with fixed XRGB8888 Fill/Copy request IDs, fixed-size control ABI, backend state, and bounded logical surface descriptors.
- Added one resident `NativeRenderService` inside the existing `n150_offscreen_review` module. It obtains the exact candidate platform profile and routes rendering operations through the same single `CandidateEngineOwner` and `CopyJob`; failure to obtain ownership/admission remains fail-closed.
- Added the separate `n150_render` kernel device with per-open generation-tagged handles, per-open fixed surface slots, team checks, dimension/pitch metadata, bounded read/write transfer, cross-session rejection, stale-handle rejection, and no user-supplied GPU/physical/DMA address or command buffer.
- Added host ABI/rectangle boundary test `tests/run002_render_abi.cpp`; included in `run-host-tests.sh`.
- Tests: **NOT RUN**. Local clone failed DNS resolution. The next normal push will run the full serial host/CP35/native workflow; no PASS is claimed.
- Safety: device open/query/allocation does not imply BCS submission. BCS only starts on a validated operation through the retained platform owner. No DMA/VT-d, ownership, quarantine, scanout or RC2 policy changed.


## CP37-C checkpoint 3B — native user-space consumer and pinned app_server offscreen Fill

- Base HEAD: `56850b0b1835244254d47a11d9925c59ba97ff8c`.
- Added `render/n150-render-client.cpp`: opens the versioned device, allocates two independently dimensioned XRGB8888 surfaces (48×32 pitch 192 and 32×24 pitch 256), exercises Fill and Copy, independently compares complete destination buffers, verifies source preservation, and rejects out-of-range, cross-open, stale, double-free and reopen-generation handles.
- Added `render/N150-Render.PackageInfo` for the experimental driver/client package.
- Added `app_server/N150RenderAdapter.cpp/.h`. It restricts the consumer to small offscreen `B_RGB32` bitmaps, uses fixed kernel-owned surface handles, respects the current single-rectangle Painter clip, uploads a private staging copy, performs Fill, reads back the complete surface and compares against an independent reference before copying pixels back.
- Added a pinned RenkuOS patch for `DrawingEngine::GetSingleClippedFillRect` and `BitmapDrawingEngine::FillRect(BRect,const rgb_color&)`; the method routes only one-rectangle clipped offscreen fills through the new API. Other formats, multiple clip rectangles, unsupported geometry, unaligned hardware offsets, missing owner, failed submission or failed verification return to the original CPU implementation. The display HWInterface and scanout path are not modified.
- `boot/stage.sh` applies the app_server patch only to the exact pinned disposable RenkuOS checkout and stages the adapter into `src/servers/app/drawing`. The app_server drawing Jamfile is extended to compile the adapter.
- Added `tests/run002_app_server_adapter.py` and included it in the existing host runner.
- Tests: **NOT RUN** in this checkpoint; the next normal push will trigger the serial workflow. No PASS is claimed.
- Safety: no GPU command, Live R17, QEMU, physical laptop, installation, firmware or installed-RenkuOS modification occurred.


## CP37-C checkpoint 3C — integrated host/native build wiring

- Base HEAD: `eb76cb66e60ab29b049680821277c496358a656d`.
- Updated `experiments/run002/kernel/verify-native-outputs.sh` to require the separate `n150_render` driver, `n150-render-client` and pinned `app_server` outputs; verify module/service strings, driver entry points, client and app_server symbols/ABI strings, client dependency and the N150Render package manifest. The inventory now covers eleven native outputs.
- Updated `.github/workflows/n150.yml` while preserving the original serial `n150-build` concurrency and step order: full host suite first, CP35 replay second, then one native build. It dry-runs and builds `<driver>n150_render`, `n150-render-client` and `app_server`, and records the new Jam plan in the artifact.
- Host qualification step is renamed CP37-C and retains exact exit-code/log capture. No manual dispatch or parallel workflow is used.
- Updated the first-screen current status of `RUN-STATE.md`, `PROJECT-STATE.md` and `experiments/run002/QUALIFICATION.md`. Historical R17/CP36 records remain below the archive sections.
- Tests: **NOT RUN before this commit**. The first normal push of this integrated checkpoint will trigger the configured serial workflow; the first step executes `bash experiments/run002/run-host-tests.sh`. No PASS is claimed until the job reports it.
- Hardware: NOT RUN. The workflow only builds a disposable source tree and artifact; no Live, QEMU boot, physical GPU submission, installation, firmware or installed-system modification is part of this commit.


## CP37-C corrective source checkpoint — app_server identity-transform gate

- Base HEAD: `e47b48e898892ff938ed3a57657f09e0d3588b7a`.
- The Run #33 failure was caused by a missing identity-transform gate in `DrawingEngine::GetSingleClippedFillRect`; the static source-contract test correctly exposed that omission.
- The pinned app_server patch now rejects transformed geometry before attempting BCS0. Only identity-transform, single-rect-clipped offscreen `B_RGB32` fills may enter the native adapter. CPU drawing remains the fallback.
- The patch hunk counts are corrected to the actual context/insertion sizes; the test continues to require the real guard (the test was not relaxed).
- Run #33 results recorded above: overall host **FAIL**; preceding C/C++ regression programs emitted PASS; render ABI binary test / BLT rect test not reached; CP35/native build skipped.
- Next: a new serial workflow will run the entire host suite again, then CP35 replay, then the native build if both pass. No hardware run was performed.


## CP37-D / P0 — Run #34 native staging failure and app_server patch correction

- Workflow: [Run #34](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50870738703), run ID `50870738703`, source SHA `05b67623c30c1cd43f7b60bc6c40388b55bacaeb`.
- CP37-C host qualification: **PASS** (workflow step completed successfully).
- CP35 baseline replay: **PASS** (workflow step completed successfully).
- Native build: **FAIL during staging, before native compilation**. Exact error: `patch failed: src/servers/app/drawing/DrawingEngine.h:299`. No native compile result, native output inventory or qualified candidate artifact was produced.
- Root cause: `GetSingleClippedFillRect()` implementation was incorrectly included in the `DrawingEngine.h` diff even though `DrawingEngine::ConstrainClippingRegion()` is implemented in `DrawingEngine.cpp` in pinned RenkuOS `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Correction prepared: retain only the protected declaration in `DrawingEngine.h`; move the implementation to a separate `DrawingEngine.cpp` diff; retain `!fPainter->IsIdentityTransform()` exactly. `tests/run002_app_server_adapter.py` is strengthened to assert the implementation resides in the .cpp diff and the identity guard is present there.
- Local patch verification: `git apply --check` and `git apply` **PASS** against source excerpts fetched from the exact pinned RenkuOS commit. This is a targeted patch check, not a full checkout staging/native build. The full disposable-checkout staging and native compile are pending the next serial CI run.
- No Live, QEMU, physical GPU, installation, firmware or installed-RenkuOS operation occurred in Run #34.


## CP37-D Independent Audit Addendum — published source corrections · 22.12.2026

**Current branch:** `fix/intel-extreme-n150`  
**Repository:** `Cadiocto/Haiku-GPU`  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`  
**Current source HEAD after documentation update:** recorded by the commit containing this entry; previous implementation checkpoint: `6401766e0b1a1465aa7c45242e2a415cd61a5326`.

### Published implementation checkpoints

1. [`b6e725fe32e0028f41b0b9fc4b366a4efb409601`](https://github.com/Cadiocto/Haiku-GPU/commit/b6e725fe32e0028f41b0b9fc4b366a4efb409601) — strict candidate report ABI, v1/v2 validation and consistency, fail-closed missing diagnostics, candidate result validation, first-failure/cleanup fixtures, strict foreign-GPU guest parser and tests, separation of static HPKG checking from guest-report validation. The host runner was extended to include the new regressions.

2. [`6401766e0b1a1465aa7c45242e2a415cd61a5326`](https://github.com/Cadiocto/Haiku-GPU/commit/6401766e0b1a1465aa7c45242e2a415cd61a5326) — dedicated source-only and image-only staging helpers, one ordered `stage-bcs0.sh` entry point, isolated candidate selector, read-only capture, BCS0 native-output target verifier without stock `intel_extreme`, branch-guarded serial `n150-live.yml`, separate baseline-package verification and static contract tests.

The preceding agent checkpoint [`5004047b18a23fa0430c5abd579f85e3d13166d7`](https://github.com/Cadiocto/Haiku-GPU/commit/5004047b18a23fa0430c5abd579f85e3d13166d7) and all earlier history were preserved. No new branch, reset, rebase or force push was used.

### Audit disposition / source-level result

- **P0 report ABI:** defects confirmed and corrected in the published source. The frozen v1 layout remains 64 bytes; v2 remains 112 bytes. Production driver now requires real candidate result, platform v1 and platform v2; missing exercise state no longer produces synthetic `NOT_RUN`. The CLI validates all records and their consistency before printing a successful report.
- **P0 immutable first failure:** existing first-failure latch remains immutable. New fixtures cover prior-tree refusal followed by successful cleanup and by cleanup failure/quarantine; cleanup status is independent and masks remain zero before publication.
- **BCS0 owner isolation:** dedicated BCS0 Jamfile and module contain the single one-shot CandidateBootExercise/CandidateEngineOwner route; NativeRenderService registration/implementation is excluded. Shared private PPGTT needed by BCS PinnedCopyMemory remains; separate RCS renderer service and RCS-only targets are not staged.
- **Source/image staging:** split into source-only and image-only helpers with one ordered wrapper. EFI inventory only is applied in source staging; ACPI provider/header precede DMAR patch; PCI lease precedes VT-d AML; image stage requires completed BCS0 Jamfile; display candidate follows copied project N150Panel.inc; selector runs last. Markers reject repeat staging on an already modified disposable tree.
- **Laboratory payload:** BCS0 image path omits BufferLab, render service/client, RCS, OpenGL/codec/media smoke and app_server adapter. Pinned stock app_server remains a minimum OS server.
- **QEMU negative control:** source now requires explicit USB transport, OVMF, xHCI USB storage, standard foreign VGA, and strict complete NOT_RUN report parsing. This is implemented but not executed.
- **Package/guest separation:** static HPKG verifier checks membership and native-file equality plus the two accelerants; stock RC2 kernel driver is checked only from the separately archived Run #24 baseline. Guest report parser is independent.
- **Workflow:** existing `n150-live.yml` workflow identity preserved; manual dispatch, `n150-build` concurrency and authorized-branch guard are present. Actions dispatch permission was not exercised; no dispatch was made.
- **Physical safety gate:** candidate display attach automatically invokes the one-shot exercise. Physical boot is the hardware test, not a harmless diagnostic boot. Require separate Project Owner approval naming exact ISO filename, exact SHA-256 and one attempt only.

### Verification status — do not infer PASS from source presence

- Source reading, GitHub API ref/commit inspection and workflow metadata inspection: completed.
- New host C++/Python regression tests: **NOT RUN**.
- Host qualification: **NOT RUN on the new commits**.
- CP35 baseline replay: **NOT RUN on the new commits**.
- Disposable pinned-source staging: **NOT RUN**.
- Native Jam dry-run/build and ELF verification: **NOT RUN**.
- HPKG package membership and RC2 baseline comparison: **NOT RUN**.
- EFI/ESP verification: **NOT RUN**.
- QEMU/OVMF USB negative control: **NOT RUN**.
- ISO creation and SHA-256: **NOT RUN; no qualified ISO exists**.
- GitHub Actions dispatch/build: **NOT RUN**.
- Physical Chuwi BCS0 trial / GPU commands: **NOT RUN**.

Latest observed Actions at this checkpoint remain historical: Run #35 (50875380114) failed during native compilation in the renderer-only NativeRenderDriver target after host and CP35 passes; Run #34 (50870738703) failed earlier at app_server staging. No Action run was started by these source commits. Historical physical R17 remains **FAILED** and must not be repeated.

### Current decision

**NOT READY.** The source corrections and separate BCS0 preparation workflow are published, but no new tests, staging, build, package, ESP or QEMU evidence exists. No ISO is available for owner review. The next qualification requires a separate Team Lead authorization for sequential execution. Only after every software gate passes may the Project Owner separately authorize one single BCS0 attempt with the exact ISO filename and SHA-256. No automatic retries.



### CP37-D follow-up — v1 structural validity versus Live acceptance

A final contract review separated the validity of the frozen v1 status structure from the stronger QEMU USB acceptance policy. A structurally valid v1 may truthfully contain a partial seven-bit module inventory or `liveBoot=0`; these are diagnostic states, not malformed ABI. The v1 validator now checks that no bits outside the defined seven modules are set and that `liveBoot` is Boolean. The v1 report driver records each module actually found and leaves an unavailable module bit clear rather than discarding the entire valid v1 snapshot. The dedicated clean USB negative-control predicate and the guest parser still require `modules=7f` and `live_usb=1`; incomplete or non-Live reports therefore cannot pass QEMU acceptance.

Regression fixtures now cover a structurally valid partial/non-Live v1 that remains invalid for the clean USB control, and reject module bits outside the defined mask. These source and fixture changes are committed in follow-up checkpoint [`70d01cdf9f9c8dfbc715a54196663b0b93874ab8`](https://github.com/Cadiocto/Haiku-GPU/commit/70d01cdf9f9c8dfbc715a54196663b0b93874ab8). Host tests and all qualification gates remain **NOT RUN** on that commit.

## 22 декабря 2026 · CP37-D continuation / Patch 01 source integration

Starting remote HEAD: `a6153d7e043641256c994bb825f0cc86fbd898d2`. Единственная изменяемая ветка: `fix/intel-extreme-n150`.

- Independent fixes archive SHA-256: `5215e8deb19d7e9b9205899d13a5c55003162766ff86c35c3a66a35afef91e69`; archive manifest: 49/49 entries verified; overlay-to-FILES.tsv: 24/24 patched blob/SHA-256 pairs matched.
- Patch 01 source integration changes staging/source-image helpers, selector, static HPKG checker, image-input checker and existing `n150-live.yml`. Workflow identity, manual-dispatch model, branch guard and `n150-build` concurrency are retained. The workflow was not dispatched.
- `stage-image-bcs0.sh` was reconciled against the accepted a615 revision instead of replacing it blindly. The existing `from os import environ` / `environ.get(...)`, pinned `git describe --tags --match=hrev*` fallback and strict `hrev[0-9]+` validation remain. The broken `<driver>n150_run002` count check and duplicated heredoc tail are replaced by one exact count check and one stage marker. Writes to minimum/package/boot/launch/config are buffered until input and revision validation completes. This file is intentionally not byte-identical to the archive overlay because the current branch already contained the accepted environment fix and the correction adds the all-or-nothing write ordering.
- Static syntax review of the prepared Patch 01 overlay: `bash -n` on five shell scripts exited 0; Python AST parsing of two Python scripts exited 0. No staging helper was executed.
- Specialist archive PASS logs remain archive-only evidence. They are not qualification results for this branch.
- NOT RUN: host tests, CP35 replay, native Jam build, HPKG/ISO, QEMU/OVMF, GitHub Actions and physical/GPU operations. BCS0 Live is not READY; R17 hardware acceptance remains FAILED.

## 22 декабря 2026 · CP37-D continuation / Patch 02 probe and regression sources

Parent checkpoint: `18b66c6c6497db2687976939520df3db5e6a8f83`. Patch 02 adds strict BCS0 guest-capture validation, typed report-state v1 presence fixture and guest report rejection cases. The validator now requires the foreign-GPU NOT_RUN snapshot to have no EFI/DMAR/VT-d/boot-layout/DMA/owner authority, CPU-only native-pin probe success, blocker code 2, immutable empty owner state and an exact 18-record transcript with the two CLI exit records immediately before capture completion.

The C++ fixture now initializes the embedded v1 version and rejects a missing v1 snapshot version during merge. The Python fixture describes the new probe-only report and rejects altered blocker, DMA-owner, native-pin, platform, duplicate CLI-exit and control-character cases.

These are integrated test sources only. C++ compilation/execution, Python regression execution, host suite, CLI process compile/execution, CP35 replay, native build, package/ISO, QEMU/OVMF, Actions and physical/GPU operations are **NOT RUN** under current authorization. Specialist archive PASS logs remain evidence only for the archive overlay, not this remote branch.


## 22 декабря 2026 · CP37-D Patch 03 source checkpoint and source-level audit

Initial handoff remote HEAD: `eb93d9a887da1dc015416661ec90be956dca2c5c`. Patch 01 `18b66c6c6497db2687976939520df3db5e6a8f83` and Patch 02 `eb93d9a887da1dc015416661ec90be956dca2c5c` were already published in the allowed branch. During this audit, a subsequent GitHub ref read showed `55d88ab75c4ad4a69153d2ba7fb308581c022166`, with parent exactly `eb93d9a887da1dc015416661ec90be956dca2c5c`, message `CP37-D: integrate diagnostic ABI v3 and quarantine lifecycle fixes [skip ci]`. The source commit was already present remotely; this session did not create or replay it. The branch was re-read before the documentation commit.

The remote source checkpoint changes these 18 paths:

- `experiments/run002/boot/stage-source-bcs0.sh`
- `experiments/run002/kernel/CandidateBootExercise.cpp`
- `experiments/run002/kernel/CandidateBootLifecycle.h` (new)
- `experiments/run002/kernel/CandidatePlatformContract.h`
- `experiments/run002/kernel/CandidateReportState.h`
- `experiments/run002/kernel/FirstFailure.h`
- `experiments/run002/kernel/Platform46d4.cpp`
- `experiments/run002/kernel/PlatformEvidence.h`
- `experiments/run002/kernel/Run002ReportDriver.cpp`
- `experiments/run002/kernel/n150-candidate-report.cpp`
- `experiments/run002/kernel/stage-image-bcs0.sh`
- `experiments/run002/kernel/verify-native-outputs-bcs0.sh`
- `experiments/run002/run-bcs0-host-tests.sh`
- `tests/run002-vtd-native/flow.cpp`
- `tests/run002_candidate_lifecycle.cpp` (new)
- `tests/run002_report_contract.cpp`
- `tests/run002_report_process.cpp` (new)
- `tests/run002_report_process.py` (new)

### Source-level review

- Frozen ABI v1 remains 64 bytes; frozen ABI v2 remains 112 bytes. ABI v3 is a separate 128-byte `n150_platform_status_v3`, exposed through a separate read-only module ID and `RENKU_N150_READ_PLATFORM_V3`. v3 includes the v2 snapshot, version/size, `cleanupReported`, and a zero-required reserved field.
- The v2 validator now has an explicit cleanup-presence parameter. It accepts a typed first-failure `nativeStatus=INT32_MIN` because the first-failure validity rule is nonzero, not “not sentinel”. The old v2 diagnostic rejects a genuine cleanup `INT32_MIN` with `B_BAD_DATA`; v3 reports the raw signed status with `cleanupReported=1`. An unreported cleanup remains sentinel with `cleanupReported=0`.
- `FirstFailure.h` keeps the first typed failure immutable, rejects zero status, and stores the original signed status without substituting `-1`. `Platform46d4.cpp` keeps first cleanup failure separate from first failure; later cleanup success does not erase an earlier failure.
- `Run002ReportDriver.cpp` exposes v3 through the separate read-only view, cross-checks v1, v2/v3 and candidate result, and validates before copying to userspace. The CLI only uses the v3 fallback for the quarantined/non-representable v2 cleanup-INT32_MIN case, prints an invalid-report indication and exits nonzero; it does not turn the case into a successful NOT_RUN.
- `CandidateBootExercise.cpp` and `CandidateBootLifecycle.h` preserve owner/provider references when custody remains retained even if the local close returns success. The resulting teardown is `B_BUSY`; the module refuses uninitialization while those references remain. The static one-shot latch is not reset.
- The new lifecycle, report-process and provider-presence fixtures are source-only. The lifecycle fixture is a narrow policy model, not an instantiation of the kernel owner. No test claim is inferred from fixture presence.
- The source change also adds the lifecycle header to BCS0 staging, tightens image-stage boot-script hook checks/write ordering, and narrows native-output lookup to the expected native tree while requiring the v3 report module string. Those helpers/verifiers were read but not executed.
- Review scope did not establish runtime or hardware behavior. The BCS0 source boundary remains unchanged; no renderer/RCS/BufferLab path was enabled by this checkpoint.

### Verification and decision

No test or command execution was performed. Host C++/Python regressions, provider mock integration, CLI process tests, full host suite, CP35 replay, source/image staging, Jam dry-run/native build, ELF audit, HPKG/package checks, ESP, QEMU/OVMF, ISO generation, GitHub Actions and physical tests are all **NOT RUN**. Archive specialist PASS logs are not evidence for the integrated remote branch.

**Decision: NOT READY.** Patch 03 source is present and was reviewed at source level, but there is no executable qualification evidence. R17 remains hardware acceptance **FAILED**; do not repeat it. No BCS0 hardware run is authorized.



## 22 декабря 2026 · CP37-D offline pipeline unblock

Project Owner expanded authorization from a host-only attempt to the complete **offline** software pipeline. Starting remote HEAD was `202bcd632eebcce1490c5a524513359ba3b8bdbc`; its parent/source checkpoint is `55d88ab75c4ad4a69153d2ba7fb308581c022166`. Pinned RenkuOS source remains `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Only `fix/intel-extreme-n150` is authorized.

Added dedicated `.github/workflows/n150-offline-pipeline.yml` with a push trigger restricted to the authorized branch. GitHub's documented `push` event supports workflows present on a non-default branch; `workflow_dispatch` requires the workflow file on the default branch. The push-triggered workflow therefore avoids modifying `main` or depending on dispatch permissions. The legacy `n150.yml` push trigger was changed to manual-only to prevent the previous CP37-C pipeline from launching alongside this run. Existing `n150-live.yml` remains manual-only and was not dispatched.

The new workflow has one job and one concurrency group (`n150-build`). It orders Host Qualification, CP35 replay, disposable BCS0 staging, native Jam/minimum-anyboot build, ELF/RC2 verification, static HPKG checks, EFI/ESP verification, ISO creation, hash recording and evidence upload. The YAML and every embedded shell block passed syntax checks before publication. No QEMU/OVMF commands, guest boot, CandidateBootExercise invocation, GPU submission or physical-laptop action are part of this workflow. The ISO will remain unbooted.

At the time this workflow commit was prepared, no new qualification stage had yet executed. First Actions run and all stage results are recorded in the subsequent dated entry. R17 hardware acceptance remains **FAILED — DO NOT REPEAT**; any physical attempt still requires separate owner approval naming the exact ISO and SHA-256.


## 22 декабря 2026 · CP37-D Run #1 workflow checkout defect and correction

Dedicated offline workflow source commit: `be904970ce5bd2090a9101b391359468fa621274`. GitHub Actions Run #1, ID `51059438621`, on that commit failed at step `Checkout candidate branch`, before Stage 0 and before any qualification script ran. The action log shows the checkout ref was evaluated as a leading backslash followed by the commit SHA (`\\be904970...`) and checkout reported that no branch/tag with that name existed. All qualification stages were skipped; no test, replay, staging, build, package, ESP or ISO step ran. No run artifact was created.

Root cause: the workflow source contained a literal backslash immediately before every GitHub expression and every escaped shell parameter expression. The JavaScript raw-string generation retained the quoting backslashes rather than consuming them. The workflow source is corrected by removing only those unintended backslashes before dollar signs; the intended GitHub expressions and Bash expansions are now literal, e.g. `ref: ${{ github.sha }}`, `status=${PIPESTATUS[0]}`, and artifact names using `github.run_number`. No source code, host tests, baseline assets, staging logic, compiler flags, safety checks or project invariants were changed.

Run #1 is **workflow-integration failure only**, not a host-test failure. It provides no qualification evidence. A new sequential run will be started by the workflow-fix push; no job rerun or uncorrected retry was performed.


## 22 декабря 2026 · CP37-D Run #2 Host Qualification first failure

Workflow commit `8bdd9c31c2d38b5426007aae41b26eb921aca7b1`; GitHub Actions Run #2, ID `51059774250`. Stage 0 repository integrity passed on the exact candidate commit; pinned RenkuOS checkout and source-pin verification passed. Host test runner compiled and executed the configured C++ regression programs with `-fsanitize=undefined -fno-sanitize-recover=all`; the log records successful copy/packet/ring, DMAR/provider, VT-d, DMA admission, BCS owner/dispatch, report ABI, first-failure/quarantine lifecycle and native mock checks. The final host runner gate failed in `tests/run002_bcs0_contract.py:80`:

`AssertionError: unrelated image payload detected: N150RenderAdapter`

Root cause: the validator rejected every occurrence of the token `N150RenderAdapter` in the source of `stage-image-bcs0.sh`, but that helper contains one intentional negative existence assertion:
`test ! -e "$os/src/servers/app/drawing/N150RenderAdapter.cpp"`.
This assertion proves the renderer adapter is absent from the disposable image source; it is not an integration or package declaration. The contract test's blanket substring check therefore contradicted the required exclusion guard. The correction keeps and explicitly asserts this negative guard occurs exactly once, removes only that exact guard statement from the string used for forbidden-token scanning, and continues to reject all other occurrences of `N150RenderAdapter` and renderer wiring. No production source, staging implementation, safety invariant or expected hardware result is changed.

Run #2 host qualification is **FAIL / incomplete**, because the final contract script returned exit 1; therefore the overall Stage 1 is not PASS. All subsequent CP35/build/package/ISO stages were correctly skipped. No hardware commands were issued. Corrected regression test is queued for a fresh complete sequential host run.


## 22 декабря 2026 · CP37-D Run #3 second false-positive analysis

Workflow/test-fix checkpoint `ff9c99e80127cdfa4a13121cbca8e83d11276b60`; GitHub Actions Run #3, ID `51060164042`. Stage 0 and pinned RenkuOS verification passed. The full Host Qualification again reached the final `tests/run002_bcs0_contract.py` check and failed on `N150RenderAdapter`. Review of the exact stage-image source found a second deliberate exclusion guard not removed by the first correction: the Python heredoc includes a forbidden-payload regex containing `N150RenderAdapter`, used to reject renderer names from the staged Haiku package manifest. This is another negative guard, not payload integration.

The contract test correction is extended to require exactly one source-absence guard and exactly one package-forbidden regex, remove only those two exact guard expressions from the substring scan, and continue rejecting every other occurrence. This keeps both runtime staging protections intact and turns the regression test into an explicit check that both protections remain present. No production source, stage helper, package content, build inputs or safety invariants are modified. Run #3 remains Host Stage FAIL/incomplete; CP35 and subsequent stages were correctly skipped. The corrected test is committed for another sequential run.


## 22 декабря 2026 · CP37-D Run #4 Stage 3 first failure

Run #4, ID `51060579831`, source commit `0fcabae35d59a14794148b050a513994216d0272`: Stage 0 PASS, pinned RenkuOS checkout/hash PASS, Host Qualification PASS, CP35 replay PASS. The source staging helper completed and printed `CP37D_BCS0_SOURCE_STAGING=PASS`; the subsequent image staging then exited at its postcondition `expected exactly one initial_volumes_mounted launch hook`. Later native build/output/package/ISO stages were skipped.

Root cause confirmed from the pinned RenkuOS `data/launch/user` at `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d` (file blob `d15a4d19e37af21d06a32cebd39a994d951edcbf`): the `user-bootscript` job already has one `launch /bin/sh ~/config/settings/boot/UserBootscript` line and a closing brace. `stage-image-bcs0.sh` used a regex replacement that duplicated the entire launch command before appending `on initial_volumes_mounted`, instead of inserting only the event directive. The generated job therefore did not match the subsequent required launch/event/closing-brace structure.

Correction: capture indentation and launch command as separate regex groups, then replace with the preserved command followed by a separate indented `on initial_volumes_mounted` line. The host contract adds assertions for that exact replacement and rejects the previous duplicated-command pattern. The pinned RenkuOS source is not edited; the change is applied only in the disposable runner copy. No image was booted and no GPU action occurred. A sequential retest is pending.


## 22 декабря 2026 · CP37-D Run #5 contract assertion escaping defect

Run #5, ID `51061226255`, on commit `e11aef33b00a9941912aacdcdad4bff4ec275af2`. Stage 0, pinned source verification passed; the complete Host Qualification ran its C++/UBSan/mock/report matrix and stopped only at the newly added source assertion in `tests/run002_bcs0_contract.py:69`. The assertion literal contained two backslashes before `t`/`s` while the workflow helper source correctly contained one, so the exact-source comparison itself was invalid. The launch-hook production correction was not exercised because the suite stopped in this source-only gate.

Correction: construct the literal backslash using `chr(92)` in Python and build the expected source anchor/replacement from those characters. The test continues to require the corrected separate launch/event replacement and reject the previous duplicate-command replacement. This is a test-only adjustment; the `stage-image-bcs0.sh` fix from `e11aef33b00a9941912aacdcdad4bff4ec275af2` remains unchanged. Run #5 Stage 1 is **FAIL/incomplete**; CP35 and following stages were skipped. Retest pending.


## 22 декабря 2026 · CP37-D Run #6 Stage 3 launch-event scope defect

Run #6, ID `51061572214`, source commit `a974ea7f8eb3299d51644cd09285a6b8482c0d68`: Stage 0 PASS, pinned source PASS, Host Qualification PASS, CP35 replay PASS. The BCS0 source helper again printed `CP37D_BCS0_SOURCE_STAGING=PASS`. Image staging failed at the global assertion that `data/launch/user` contain exactly one `on initial_volumes_mounted` line.

The previous replacement is now correct, but the postcondition's scope was still wrong. Pinned RenkuOS `data/launch/user` already contains four such launch events for unrelated stock jobs/services (e.g. Tracker/Deskbar/LaunchBox/mail daemon), before the UserBootscript hook is added. Requiring exactly one in the entire file can never hold and would incorrectly treat legitimate stock launch behavior as a duplicate.

Correction: count the pre-existing event directives, perform the single anchored replacement, require the total count to increase by exactly one, then isolate the `job user-bootscript` stanza and require exactly one event inside that stanza immediately after the original launch command. The source contract now asserts these scope-aware checks and rejects the old whole-file `!= 1` check. No pinned RenkuOS source or stock job is changed. Native build/output/RC2/package/ESP/ISO steps remain skipped. A sequential retest is pending.


## 22 декабря 2026 · CP37-D Run #7 Stage 3 indentation matcher defect

Run #7, ID `51062134493`, source commit `afc8d7317724e2048ed5376d30e380a543f2d8c5`: Stage 0 PASS, pinned source PASS, Host Qualification PASS, CP35 replay PASS, BCS0 source staging PASS. Image staging again stopped in its launch-hook postcondition. The new event-count logic is now correct, but the job-stanza matcher reported `user-bootscript job stanza is missing`.

Root cause: the pinned `data/launch/user` nests `job user-bootscript` inside `target desktop`, so the job declaration is indented with a tab. The postcondition anchored `^job user-bootscript` and did not permit indentation. Correction changes only the stanza locator to `^[ \t]*job user-bootscript`; the event count delta and one-event-inside-stanza checks remain strict. The regression test now requires this indentation-aware matcher. No RenkuOS file or unrelated stock service is changed. Native build and later stages remain NOT RUN; sequential retest pending.


## 22 декабря 2026 · CP37-D Run #8 native build/RC2 PASS; Stage 6 output-permission failure

Run #8, ID `51062573830`, candidate/source SHA `08e4182a8559d4f75b78554da313347405fe52fe`, pinned RenkuOS SHA `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Stage 0 repository integrity PASS; Stage 1 Host Qualification PASS; Stage 2 CP35 baseline replay PASS; Stage 3 BCS0 source/image staging PASS; Stage 4 native Jam build for the nine authorized targets and `@minimum-anyboot` PASS; Stage 5 native output inventory and RC2 qualification PASS.

Stage 6 began but failed before package/ESP checks and before final ISO copy/hash. First actionable errors:
`find: .../generated.x86_64/build_packages/openssl3-3.5.7-1-x86_64/data/ssl/private: Permission denied`
and
`cp: cannot open .../generated.x86_64/haiku-minimum-anyboot.iso for reading: Permission denied`.
The native build container runs as root, leaving private directories and the anyboot ISO root-owned/mode-restricted in the runner workspace. This is a disposable workspace ownership issue, not a Jam build or driver/source failure. The ISO was generated by Jam within `os/generated.x86_64`, but was not copied to the published Live ISO path, hashed, packaged, or uploaded. No image was booted.

Correction: after a successful container build, the workflow runs `sudo chown -R "$(id -u):$(id -g)" "$PWD/os/generated.x86_64"` to return only the disposable generated tree to the runner user before native output/RC2 and package/ESP/ISO inspection. This preserves file modes and executable bits; it does not modify pinned source files. The diagnostics artifact upload no longer includes a second duplicate path for the same three logs already copied into `out/`. New sequential run pending.


## 22 декабря 2026 · CP37-D Run #9 accepted stages 0–5; Stage 6 EFI loader discovery defect

Run #9 / GitHub Actions ID `51065313718`, candidate SHA `a1c5716b803c60d4aa40680105672a83dd61e243`, branch `fix/intel-extreme-n150`. Repository integrity, Host Qualification, CP35 replay, BCS0 source/image staging, native RenkuOS Jam build (`@minimum-anyboot`) and native output/RC2 qualification all passed. Stage 6 failed during EFI helper/loader inventory before either the static HPKG verifier or `check-esp.sh` was invoked.

Exact first failure: `fat_shell` was found at `objects/linux/x86_64/release/tools/fat_shell/fat_shell`, but the workflow searched the native build tree for a standalone `BOOTX64.EFI` and found none. The Run #9 native Jam log independently records `BuildEFILoader objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi`. The pinned RenkuOS build creates `haiku_loader.efi`; the image rules then install it into the ESP as `EFI/BOOT/BOOTX64.EFI`. The error is a Stage 6 workflow filename/path assumption, not a native driver build defect.

Run #9 diagnostics artifact: `CP37D-BCS0-offline-evidence-9`, ID `17550716432`, 986117 bytes, ZIP SHA-256 `a2168a2a675e3831c78ef9e78c4c4f940dac40d1b83c498853836105063728ca`. The minimum-anyboot ISO was produced, copied to the run's disposable `out/RenkuOS-N150-BCS0-Live.iso`, and its type/size/hash commands ran before loader discovery failed. It was not qualified or published as the release artifact; the ISO upload step was skipped. HPKG and ESP validators were not executed. No ISO was booted.

Correction in this follow-up: Stage 6 discovers exactly one nonempty native `objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi`, records its path and SHA-256, preserves exact-count `fat_shell` validation, and passes the independently compiled native loader to `check-esp.sh`. The verifier itself is intentionally unchanged: it locates the ESP, extracts `EFI/BOOT/BOOTX64.EFI` with `fat_shell`, compares the extracted file byte-for-byte with the supplied native loader using `cmp`, and prints the native loader SHA-256. Static HPKG and ESP command invocations remain mandatory and fail-fast.

The Run #9 diagnostic warning about case-insensitive duplicate native build log names is also corrected. The full outer Docker/configure/Jam stream is now `BCS0-NATIVE-CONTAINER-SESSION.log`; the inner BCS0 Jam output is `BCS0-NATIVE-JAM-INNER.log`; the minimum-anyboot inner output is `BCS0-MINIMUM-ANYBOOT-INNER.log`; the dry-run has its own distinct name. None of the logs is discarded.

A new host-side contract regression is added to `tests/run002_bcs0_contract.py`, which is already invoked by `run-bcs0-host-tests.sh`. It asserts the native loader path and nonempty/exact-count checks, no native-tree `BOOTX64.EFI` search, the loader argument to `check-esp.sh`, the verifier's independent `cmp` and expected-loader SHA, mandatory fail-fast HPKG/ESP checks, and unique diagnostic log names. The existing renderer/RCS exclusion guards remain unchanged.

Pre-publication execution note: the current execution container has no mounted repository checkout and cannot resolve `github.com`; therefore the full C++/Python/UBSan host suite cannot be run locally against this branch before the push. The added contract will run as part of Stage 1 on the next sequential Actions run, before staging/build/package work. Source-level edit checks and isolated shell/Python syntax/contract checks are being run before publication.


## 22 декабря 2026 · Corrective publication sequencing note

The follow-up checkpoint `5bb637742ac6c0b3ff5322e7b5c75de306ad0130` included the host-side regression and updated journals, but remote blob verification showed that its workflow file was unchanged. This publication omission was detected immediately; it is not counted as a Stage 6 fix. It triggered Run #10 (`51070783764`) using the previous workflow snapshot. The workflow-only correction is now committed separately and uses the native `haiku_loader.efi` path. Run #10 must not be reported as validation of that correction; the next run after the workflow commit is authoritative.


## 22 декабря 2026 · CP37-D Run #11 Stage 6 build-tool runtime path failure

Run #11 / GitHub Actions ID `51071123841`, candidate SHA `a4e0817ef0550bef93d3e82919a564c5af647969`. Stage 0 repository integrity, Stage 1 Host Qualification, Stage 2 CP35 replay, Stage 3 BCS0 source/image staging, Stage 4 native Jam plus `@minimum-anyboot`, and Stage 5 native output/RC2 qualification all passed.

Stage 6 generated and copied `RenkuOS-N150-BCS0-Live.iso` (323813376 bytes; SHA-256 `e7bd6a61771d4fae30e3aa60cd1f2bf176ff3ffc610d45a3715520d6ac5dd95e`). It discovered the native loader `os/generated.x86_64/objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi` (SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`). The first failure occurred when `extract-anyboot-test.sh` launched `bfs_shell`: dynamic loader error `libroot_build.so: cannot open shared object file: No such file or directory`, exit 127. The native build log confirms that this dependency was created at `generated.x86_64/objects/linux/lib/libroot_build.so` (inner build log line: `File /src/generated.x86_64/objects/linux/lib/libroot_build.so`). Stage 6 had not put that directory on the runner's dynamic library path, so `bfs_shell` could not start. Consequently static HPKG and ESP validators did not execute; no byte-comparison PASS is claimed, and the Live ISO artifact upload was skipped. No ISO was booted.

Source review also found that the `check-esp.sh` redirection was stuck on the loader argument line after a backslash. It is split onto a separate shell line and added to the host contract regression.

Correction: Stage 6 now requires a nonempty `$g/objects/linux/lib/libroot_build.so`, exports that directory in `LD_LIBRARY_PATH` before invoking `bfs_shell`, `package` and `fat_shell`, and records `BUILD_TOOL_LIBRARY_PATH`. The loader/ESP call remains independent and uses the native `haiku_loader.efi`. The original `check-esp.sh` remains unchanged and still performs `cmp` against the independent native loader and reports its SHA-256. The Stage 6 regression now verifies runtime library setup and the correctly separated ESP pipeline. Run #11 remains **FAIL at Stage 6**; the ISO is generated but not qualified, not released, and unbooted.

Run #11 diagnostics artifact: `CP37D-BCS0-offline-evidence-11`, ID `17551414011`, 985605 bytes, ZIP SHA-256 `6c8aab6b7715e72338c191030333ca38cacbed093f0178a5c712a51c571616b1`.

## 22 декабря 2026 · CP37-D Run #12 BFS host-output creation failure

Run #12 / GitHub Actions ID `51074100415`, candidate SHA `427f7e97a912fe13e8f7a3c809ac9ee4a40f6abb`. Stage 0 repository integrity, Host Qualification (including Stage 6 contract assertions), CP35 replay, BCS0 source/image staging, native Jam/minimum-anyboot, and native output/RC2 qualification passed.

Stage 6 started `bfs_shell`, mounted the BFS partition, and found exactly one HPKG. It then failed while creating the host output file: `Failed to create '/home/runner/work/_temp/cp37d-pristine/haiku.hpkg': No such file or directory`. The Run #11 missing `libroot_build.so` error was resolved by the generated build-tools `LD_LIBRARY_PATH`.

Pinned `src/tools/fs_shell/command_cp.cpp` confirms that if source and target are regular files and the target already exists, `copy_entry()` opens the target with `FSSH_O_RDWR | FSSH_O_TRUNC` and copies bytes; if the target does not exist, it uses `HostFSDomain::CreateFile()`, which reaches `fssh_creat()` / build-lib `_kern_open(O_CREAT)`. The failure is isolated to that host-side create path, before package bytes are copied. The extraction helper now pre-creates an empty host target with Bash (`: > "$out/haiku.hpkg"`) and invokes the same pinned `bfs_shell cp` into that existing file. It requires the result to be nonempty before continuing. This changes only the host destination creation path; BFS reads and copies the package from the generated ISO, and the static HPKG verifier remains mandatory.

Run #12 ISO details: `RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `b031357a614a2235c4d22df39d595dabf492b98b6291796306b89ceccf7f4685`. Native loader: `os/generated.x86_64/objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi`, SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`. The loader path/hash were captured; ESP checker did not execute. Static HPKG validator did not execute because extraction failed. Release ISO artifact upload was skipped. No ISO was booted.

Run #12 diagnostics artifact: `CP37D-BCS0-offline-evidence-12`, ID `17552439903`, 986686 bytes, ZIP SHA-256 `490f0b6b089d6201c29e8c246822509824dec29250dba96a087ec1cf94ec08de`. Run #12 remains **FAIL at Stage 6**; the ISO is generated, not qualified, not released, and unbooted.
## 22 декабря 2026 · CP37-D Run #13 — host-domain HPKG extraction still fails

Run #13 / GitHub Actions ID `51079692450`, candidate `580818e2f1840f0eb0ee98e2116bc58c5cea599b`. Verified branch HEAD is the run's candidate SHA. Stage 0 repository integrity, Stage 1 Host Qualification, Stage 2 CP35 replay, Stage 3 BCS0 source/image staging, Stage 4 native Jam/minimum-anyboot, and Stage 5 native output/RC2 all passed. Stage 6 failed during `bfs_shell cp` to the host output `haiku.hpkg`: `Failed to create '/home/runner/work/_temp/cp37d-pristine/haiku.hpkg': No such file or directory`.

Run #13 includes the previous Bash pre-create workaround (`: > "$out/haiku.hpkg"`) and the host contract regression asserts its presence and ordering before `bfs_shell cp`. The runtime failure proves that pre-creating the file in Bash is not sufficient: the `fs_shell` HostFSDomain path still does not successfully open the existing absolute host path. In pinned `src/tools/fs_shell/command_cp.cpp`, `copy_entry()` tries `targetDomain->Open()` and, on any non-success result, falls through to `targetDomain->CreateFile()`; the final `Failed to create` message therefore does not identify whether the initial open, fstat, or host attribute-directory initialization failed. That subcall has not yet been instrumented, so no narrower root cause is claimed.

Run #13 generated but did not qualify or upload the ISO: `RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `4197069481b17df7e263d835c3934a960c0478914c37d1ad3313607e3b8e069e`. Native loader: `os/generated.x86_64/objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi`, SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`. HPKG static verification and `check-esp.sh` did not execute; the ISO artifact upload step was skipped. The diagnostics-only artifact was uploaded: ID `17556992427`, 988277 bytes, ZIP SHA-256 `a2d324976c538e48322e0c89e2deb3986598ca0b7b8bef93a088b82997bac70c`. No QEMU/OVMF or physical GPU stage ran; the ISO remains unbooted.

Recovery candidate: the pinned `fs_shell` command `cd :<host-path>` uses host `chdir()`. The extraction helper now changes the `bfs_shell` process working directory to the already-existing output directory and passes a relative host target (`:haiku.hpkg`) to `cp` in that same shell process, rather than passing the absolute runner-temp path. This is a path-resolution workaround candidate, not yet runtime-validated. The pre-create and nonempty-output checks remain. No package or ESP validation is skipped or weakened.

Publication note: this change is source-only and marked `[skip ci]`; no new Actions run is intended from this commit. A later offline retest must be separately authorized/started and must not upload the ISO until the Project Owner explicitly permits that artifact action.

## CP37-D Run #14–16 — актуальная точка 23.12.2026

**Удалённая ветка:** `fix/intel-extreme-n150`  
**Текущий проверенный HEAD до этой корректировки:** `64389e2e71dc50ad5f5fff9bb36a172c9e6c16a7` (parent `232b45fbc1bb8e4ec7388278218f6a91c8303c74`).  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.

- Run #14 / `51121212475`, SHA `8e9ee02f29bbd4d09cc9a88756c9b74b23afa12e`: Stage 1 FAIL из-за неверного escaping Python-строк для `${...}`. Исправление опубликовано в `f0b63632e6f4cbebd2a80155e6aeb9bdf62e982c`.
- Run #15 / `51123639729`, SHA `232b45fbc1bb8e4ec7388278218f6a91c8303c74`: Stages 0–5 PASS; Stage 6 FAIL при извлечении HPKG через host-domain.
- Run #16 / `51132248671`, job `157905779048`, SHA `64389e2e71dc50ad5f5fff9bb36a172c9e6c16a7`: Stages 0–5 PASS; Stage 6 FAIL в `HostNode::Init()` при `fs_fopen_attr_dir(fd)`. Bash pre-create файла, `cd :$out` и относительное имя `haiku.hpkg` отработали; отказ произошёл внутри generic host attribute backend.
- Диагностический artifact: `CP37D-BCS0-offline-evidence-16`, ID `17577949410`, 994445 bytes, SHA-256 `64fe5b0c5fdbb6955f2d5ab0e195fadeb89266f931f5d6d203cd71e41ef3c2a6`.
- Run #16 compile dry-run baked `HAIKU_BUILD_ATTRIBUTES_DIR="/src/generated.x86_64/attributes"` into host `libroot_build.so`. Docker exposed the checkout at `/src`, but Stage 6 launched `bfs_shell` on the outer runner without that container mount. The selected Linux backend is `fs_attr_generic.cpp` (xattr support disabled: `setfattr` unavailable). The backend expects the configured attribute base directory to exist and is strict about errors. Run #16's `B_ENTRY_NOT_FOUND` is consistent with the missing parent path, not proof that a regular file may omit its attribute directory.
- Решение о blanket exception для `B_ENTRY_NOT_FOUND` в `HostNode::Init()` ОТКЛОНЕНО. Ошибки доступа/атрибутов не подавлять; pinned source и GPU driver не менять.
- Исправление CP37-D: Stage 4 builds from the checkout's real runner-visible absolute path, while exposing the same checkout at both `/src` and that same absolute path inside Docker. Thus the compiled `HAIKU_BUILD_ATTRIBUTES_DIR` points to the exact directory the outer runner sees. Stage 4 and Stage 6 both verify the embedded macro path and directory accessibility. Это исправление build/runtime namespace, не изменение файловой системы RenkuOS.
- Временный ISO Run #16: `RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `0d8f632dabe3c07dd887fa8d54be045bd3a150d4218ef2a360d1be60bdeb5e18`. HPKG/ESP проверки не завершились; ISO artifact upload был skipped. ISO не загружался, не boot'ился. R17 остаётся FAILED — DO NOT REPEAT.
- Hardware acceptance: NOT AUTHORIZED / NOT RUN. No QEMU/OVMF, ISO boot, CandidateBootExercise, GPU submission or physical laptop test was performed.


## CP37-D Run #17 — correction of Host contract assertion · 23.12.2026

Run #17 / GitHub Actions ID `51152240478`, source `9e2f83352ec05a734a7772bc55a3343014e56de4`, job `157975530373`.

- Stage 0: PASS. Pinned RenkuOS checkout and verification: PASS.
- Stage 1: FAIL at `tests/run002_bcs0_contract.py:252`. The new contract looked for separate literal `test -d` and `test -w` commands, while Stage 6 implements the same fail-closed check as the compound Bash condition `[[ ! -d "$host_attribute_dir" || ! -w "$host_attribute_dir" ]]`. This was a test expectation defect, not an implementation/runtime failure.
- The C++/UBSan and preceding mock/regression checks completed before the final Python contract assertion. Overall Host Qualification remains FAIL until the corrected contract passes.
- Stages 2–6 and ISO artifact upload: SKIPPED. No native build was started by Run #17. No ISO was generated, booted or uploaded.
- Diagnostic artifact: `CP37D-BCS0-offline-evidence-17`, ID `17587341128`, size 6267 bytes, SHA-256 `dfc9d7e544721dec4a61e39cd5752e2e6ec360fd0250d7b4899c495c30ff5653`.
- Correction: assert the actual compound fail-closed condition; do not weaken the workflow preflight. The Stage 4 dual-mount/absolute-path code was not yet executed by Actions and remains awaiting the next full sequential run.

## 23.12.2026 · независимый разбор CP37-D Run #19

- Исходники Run #19 закреплены на `6e268b48eda68c2697744c929949714739bf33af`. База исправления в ветке `fix/intel-extreme-n150` имеет SHA `43a09ab4df7f9adf9d76eacb4461dc249a09bc44`. Между ними изменились только два файла рабочих процессов.
- Фото KDL, сохранённый нативный ELF и машинный код связывают Double Fault с записью в защитную страницу внутри `probe()`. Размер доступного ядрового стека — 16 384 байта; кадр прежней функции по GCC — 18 368 байт. Первичное исключение отдельно не снято.
- Причина: локальный `CopyJob` занимал 17 392 байта, включая `PinnedCopyMemory` с двумя эталонными буферами по 8192 байта. Диагностический модуль создавал его только для вызова `preflight`; в диагностическом `JobPlatform` все права отсутствовали.
- Исправление удаляет локальный `CopyJob` и вызывает ту же `probePlatform(snapshot)` напрямую. При результате `Ready` сохраняется прежний отказ `UnsupportedDevice`, поскольку прежний пустой `JobProof` также не мог пройти последующие проверки. `submissionEnabled=0`; production `CandidateBootExercise`, DisplayPublisher и пользовательские ABI не меняются.
- GCC ограничитель `-Wframe-larger-than=4096` добавлен в обе единицы трансляции. Ранее представленная независимая Linux/GCC проверка сообщила кадр `probe` 2720 байт после изменения и успешные host mock проверки. Нативный ELF Run #19 к этому исправлению не относится.
- Автоматический запуск упражнения уже подключён через `DisplayPublisher.inc::openOwnedPanel()`; загрузочный capture script только читает отчёты. Повторный запуск в capture не добавлять. Состояние реального выполнения упражнения при аварии Run #19 по имеющимся фото неизвестно.
- Run #19 и R17 не повторять. Новый Live может быть только подготовлен и передан на отдельное решение владельца; никакой физический boot не выполняется.

## 23.12.2026 · Run #21 diagnosis and native stack audit refinement

- Run #20 `51173469086` failed Stage 1 because the first version of the new source-contract assertion counted all path strings instead of only executable command lines. The assertion was corrected.
- Run #21 `51173857031` checked out intermediate commit `d7d26d4fb37d5269e59a017d10b1f561998acbd3`. That commit accidentally recreated the tree from the older baseline and therefore did not contain the complete stack fix. Its results are invalid for qualification; no BCS0 Live artifact was uploaded.
- Run #21 additionally exposed a separate Stage 4 workflow regression: `HAIKU_BUILD_ATTRIBUTES_DIR` was escaped with two literal backslashes, unlike the exact one-backslash quoting in successful Run #19. Jam produced the minimum-anyboot image, but the strict dry-run comparison failed. The workflow quoting is restored byte-for-byte from the known-good Run #19 lines; no broad check bypass was added.
- Run #22 `51175036100` was cancelled by the workflow concurrency group before execution. Run #23 `51175759615` was queued on commit `999820764e9937489df4c21468e2a09a00286447`; it is superseded by the follow-up commit that restores the known-good attribute quoting and strengthens native stack accounting.
- The Stage 5 stack scanner now includes the `n150_run002::openProbe()` frame, the explicit indirect-call return-address cost, and the direct in-module `probe()` chain. It still explicitly excludes syscall caller frames, imports and interrupt stack, so its result is a conservative scoped estimate rather than a proof of total kernel stack use.
- New host runtime tests compile and execute both production diagnostic CLI entry points with wrapped `open/read/ioctl/close` and verify the shared read-only device path. The probe differential test separately invokes the actual `probe()` callback under stubs and compares the complete v5 report against the pre-fix implementation.
- No new native ELF or Live has qualified yet. R17 and Run #19 remain prohibited from repetition. No emulator or physical test was performed.

## 23.12.2026 · Run #24 host-contract correction

- Run #24 `51176762470` stopped at Stage 1 in `tests/run002_probe_stack_contract.py`: two raw-regex literals were over-escaped and failed to match the actual capture command lines.
- This is a test-only false negative. Replace those regexes with direct normalized-line matching. The assertions still require exactly one invocation of each production diagnostic command; no validation is removed.
- Differential probe compilation, old/new stack comparison, and the wrapped runtime tests of both diagnostic CLIs have not yet executed in a successful CI run. Native ELF and Live are not yet qualified.

## 23.12.2026 · Run #25 differential probe test passed

- Run #25 `51177099530` passed the source-contract checks and executed the archive-derived differential probe harness.
- GCC 13.3 `-fstack-usage`: original `probe()` was 18,368 bytes in both `Run002Module.cpp` and `Run002Module.bcs0.cpp`; fixed versions are 2,752 bytes each (`dynamic,bounded`). The 4 KiB compile-time guard rejected both original source variants as expected.
- The harness compiled and invoked the actual module probe callback with three invalid-argument tests and six platform scenarios, each with display owner absent/present. Both fixed variants preserved the byte-identical complete v5 report from the original source for all scenarios. `RUN19_PROBE_STACK_REGRESSION=PASS`.
- Both source-contract checks passed, including common read-only `openProbe` path and one existing DisplayPublisher start.
- The newly added runtime CLI harness then failed to compile because its test driver used `std::puts` without `<cstdio>`. This does not indicate a product-source failure; add the missing header and rerun before accepting the two user-space diagnostic openings.
- No native ELF or Live has qualified. R17 and Run #19 are not to be repeated.

## 23.12.2026 · Run #26 runtime diagnostic fixture investigation

- Run #26 `51177364670` passed the source-contract and probe-stack differential tests exactly as Run #25, including 18,368→2,752-byte stack-frame reduction and complete v5 report equivalence.
- The production `n150-report` binary ran but rejected the host fixture as `invalid or incompatible no-submit report`. The kernel source-contract and direct probe callback tests passed; the remaining issue is isolated to the CLI runtime harness fixture or read wrapper.
- Add temporary fixture-field and read/EOF diagnostics to identify the exact invalid predicate before changing the fixture. Do not weaken the production report validator.
- Native build/ELF/Live remain unqualified.

## 23.12.2026 · Run #27 CLI read-wrapper diagnosis

- Run #27 `51177879970` again passed the stack differential and source-contract tests.
- The CLI fixture header was confirmed as v5/532 bytes with all bounded fields zero, but the `n150-report` path did not reach the wrapped read EOF callback, indicating the Linux compiler/linker selected a fortified or alternate read symbol rather than plain `read`.
- Extend the CLI harness to wrap `read`, `__read_chk` and `__read`, and record unresolved imports for the compiled production object. Keep strict validation and both command paths unchanged.

## 23.12.2026 · Run #28 shell quoting correction

- Run #28 `51178289951` passed the probe-stack differential test again. The diagnostic runtime script failed to parse because the attempted import-inventory line was malformed during its previous text rewrite.
- Replace the CLI check script with a complete clean version. It records unresolved `open/read/ioctl/close` imports and links wrappers for `read`, `__read`, and `__read_chk` without altering either production CLI.

## 23.12.2026 · Run #29 native build and stack-audit parser correction

- Run #29 `51178604436` passed Stage 0–4: repository integrity, pinned RenkuOS checkout, host qualification, CP35 baseline replay, BCS0 source/image staging, native Jam targets and minimum-anyboot build. Native kernel ELF outputs were produced from pinned RenkuOS.
- Stage 5 stopped in the stack audit, not in compilation. The previous disassembler parser summed every textual `sub rsp, immediate` as an unsigned allocation and misread a sign-extended negative immediate in an epilogue (`0xffffffffffffff80`) as a gigantic frame. The report's `probe_frame=2824` was already below 4 KiB; the false failure was in `platformCleanupFailed()`.
- Downloaded and independently inspected the actual five native kernel ELF files from diagnostic artifact `17598578905`. A corrected signed-RSP-depth scanner measured:
  - `n150_offscreen_review`: maximum frame 2,824 bytes; `probe()` 2,824 bytes; direct in-module probe chain 3,080 bytes.
  - `n150_run002`: maximum frame 312 bytes; `openProbe()` 56 bytes; `openProbe → probe` estimate 3,144 bytes, including one indirect-call return address.
  - `n150_display_owner`: maximum frame 1,288 bytes.
  - `n150_platform_46d4_contract`: maximum frame 1,288 bytes.
  - `intel_extreme_n150_candidate`: maximum frame 1,816 bytes.
- All five native modules are under the 4 KiB per-frame limit. The measured `openProbe → probe` estimate is below the 12 KiB scanner ceiling and leaves 13,240 bytes below the nominal 16 KiB stack size before the excluded external caller/import/interrupt context. This is a scoped ELF stack estimate, not a proof of total kernel stack consumption.
- The scanner now decodes signed x86 immediates, follows stack-pointer depth through ADD/SUB, PUSH/POP, RBP restoration, LEA and stack alignment, and self-tests negative sign-extended immediates.
- Run #29 did not reach Stage 6; no new Live ISO was produced. Its outputs are not ready for handoff. R17 and Run #19 remain prohibited from repetition.

## 23.12.2026 · CP37-D Run #30 completed — all offline stages PASS

## CP37-D Run #30 · 23.12.2026 · offline BCS0 package qualified

**OFFLINE_BCS0_PIPELINE=PASS. Hardware acceptance remains NOT CLAIMED.**

- Branch/source SHA: `7ea6c699516664233b97e42d0661efaeecce3861`.
- Pinned RenkuOS source: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- GitHub Actions: [Run #30 / 51181277334](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51181277334), all stages 0–6 PASS.
- New Live Artifact ID `17597724393`, name `RenkuOS-N150-BCS0-Live-30`; diagnostic artifact ID `17597459741`.
- ISO: `RenkuOS-N150-BCS0-Live.iso`, 323,813,376 bytes; SHA-256 `02a9e4255c8ad55e6dfc9dcbf7db58705503bde2b25709d0e3f122e97b2d3e9b`. Artifact ZIP SHA-256 `19c06fcf8bfd5eb3e66a0e55de5616167f1ed2e623aa6b2a18c5ff8c2dd628aa`.
- The downloaded ZIP was extracted independently; the ISO's calculated SHA-256 exactly matched the packaged checksum.
- Host differential regression: original `probe()` frame 18,368 B; fixed host frame 2,752 B for both full and BCS0 translation units. Old source rejected by the 4 KiB guard. Complete v5 report remained byte-identical across the 12 mock display/platform cases. Both production report CLIs completed wrapped read-only open/read/ioctl/close tests. Exactly one existing `DisplayPublisher::start_once()` path remains.
- Native ELF audit: `n150_offscreen_review` max/probe frame 2,824 B; probe direct in-module chain 3,080 B; `n150_run002` max frame 312 B and `openProbe()` frame 56 B; open-to-probe estimate 3,144 B including one indirect-call return address. Other module maxima: `n150_display_owner` 1,288 B; `n150_platform_46d4_contract` 1,288 B; `intel_extreme_n150_candidate` 1,816 B. All under the per-frame 4 KiB limit. Estimate excludes external syscall callers, kernel imports and interrupt stack; it is a scoped ELF measurement, not a proof of total kernel stack use.
- Nine ELF64 x86_64 targets verified; RC2 baseline 3/3 matched; both accelerants identical; EFI `BOOTX64.EFI` matched the compiled loader. Native loader SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`.
- ISO generation succeeded. ISO boot, QEMU/OVMF and physical GPU tests were NOT RUN. The ISO is prepared for separate owner-controlled hardware review; no physical attempt is authorised by this build result. Do not repeat R17 or Run #19.

## 23.12.2026 · Run30 recovery/integration и CP37-D Run #31

### Recovery / full Git checkout

- Recovery branch `run30-observation-integration-check-20261223`, final HEAD `768d4c809e6e85128e04ef65fdf982c47dee0ddd`. Recovery workflow had 9 runs: #1–#6 and #8 failed while workflow/patch transport/diff/publication were being corrected; #7 and final #9 succeeded. Accepted full-checkout evidence is run `51342353472`.
- `actions/checkout@v4`, `fetch-depth: 0`, exact event SHA/branch/origin, clean initial checkout, `git fsck --connectivity-only`, `git cat-file`, detached worktree at exact base `fc3b40f0f700c048a6ca8c551881e159ddba5472`: PASS.
- Patch SHA-256 `360e105fc20e82b5a87c7ec7518bfd1f945465330c12ddbef98177c96fdf612a`. Applied diff: 11 files, 806 additions, 37 deletions; exact path set; protected VT-d/DMA/RC2/rotation paths unchanged.
- Git regenerated diff differs from original patch serialization because executable mode `100755` was retained for `experiments/run002/run-bcs0-host-tests.sh` and `tests/run002-probe-stack/check-probe.sh`, while patch metadata stated `100644`. Contents/scope checked; executable bits preserved.
- Full checkout host suite: `bash experiments/run002/run-bcs0-host-tests.sh`, exit 0, 24 s. 27 fixtures; 14 malformed/contradictory idle reports rejected by both parsers; route parser and shell syntax PASS; `RUN30_HOST_ROUTE=PASS hardware=NOT_TESTED`.
- Evidence artifact ID `17665959809`, digest `bd93d1804de4b7515a563ca1b2d8fb891844e7e7928e2cb95c6b4dbc869dc367`.

### Production integration

- Production commit `246d6e1f61703b5b5becda35f3c9fd2f8653a707`, parent exactly `fc3b40f0f700c048a6ca8c551881e159ddba5472`. Remote comparison: 1 ahead / 0 behind; exact 11-file diff, +806/-37.
- Source changes add passive route status logging, bounded read-only observation of the existing result ledger and strict report parser/host fixtures. Source review confirms one existing `start_once()` path; no additional start/retry/submission path in changed publisher. Host harness uses mocks, no GPU engine/device/DMA backend.

### Run #31 production offline pipeline

- [Actions Run #31 / 51342645595](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51342645595), job `158617578448`, Ubuntu 24.04, source `246d6e1...`. All Stages 0–6 and both artifact uploads SUCCESS.
- Pin verified: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Host/UBSan/Python, CP35, BCS0 staging, native Jam/minimum-anyboot, output/RC2, HPKG, ESP and ISO stages PASS.
- ELF64 x86_64 9/9; RC2 accelerants 2/2 identical; baseline 3/3 matched; app_server preserved; stock kernel driver absent from candidate HPKG.
- ESP warning: two `fssh_open` attempts for `BOOTX64.EFI` returned `Bad file descriptor`; fallback created target, copied it, byte comparison against native loader passed. Keep the warning in future review.
- Native loader SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`.
- ISO artifact ID `17667127055`, ZIP digest `c98a9e4e4df0999ebeb453be15e4a2112300c528d2df31a5ad0ecf7eb94925fc`; evidence artifact ID `17667316887`, digest `b395d6c9c414393cbc39be3fc6f3e1ce874904c5b31be240873fdfc24798011e`.
- ISO `RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `df96a74b34e2a9f1133708a011e953af3a55782ca9ccdcca22f4f9dfa6c6fb94`. Downloaded/extracted ISO independently matched; 101/101 manifest entries matched.

### Hardware decision

- ISO boot, QEMU/OVMF and physical GPU are NOT RUN; hardware acceptance is NOT CLAIMED.
- One physical attempt on CHUWI MiniBook X N150 / `8086:46D4` is already authorized in handoff order §10. Use the exact ISO hash and `experiments/run002/evidence/CP37D-RUN31-HARDWARE-CHECKLIST-RU.md`; do not ask owner to reauthorize this one attempt. A failed/hung attempt must not be repeated without a new explicit authorization.
- Collect `RENKU-N150-RUN002.txt` and `RENKU-N150-ROUTE.txt` if automatically created. Missing route file/syslog marker is inconclusive. No manual probes/retries.
- `blocker_code=6` and the underlying Run #30 cause remain UNKNOWN. No physical BCS0 copy/fill, retirement, data verification or cleanup success is asserted. RCS/3D, Mesa/Iris/OpenGL, GPU composition/present/rotation and hardware video decode remain NOT QUALIFIED.

## 23.12.2026 · CP37-D Run #32 opened — predecessor-root ownership investigation

- Project Owner supplied Run #31 physical reports. The route reaches owner-module acquisition, PCI reservation, N150 device open, display attach and CandidateBootExercise entry; exercise returns `-2147483633` (`B_NOT_ALLOWED`).
- The typed first failure is `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY` at `prior_efi_inventory`; cleanup status 0; DMA transition NOT_STARTED; GPU submission NONE; verification NONE. This is a blocker before GPU execution, not a failed copy/fill.
- Remote production HEAD verified exactly as ordered: `61f60b244949daee047def0ade331d5734a5190e`; implementation checkpoint remains `246d6e1f61703b5b5becda35f3c9fd2f8653a707`; RenkuOS pin `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Initial inspection: `renku-efi-inventory.patch` currently selects EFI Reserved/NVS descriptors only; `BootReservationCheck.h` tests inventory coverage; `NativeTranslatedDma.cpp` and `Platform46d4.cpp` use VM page-state checks. Whether the actual root is outside the inventory and whether `PAGE_STATE_UNUSED` can be reused remain open questions pending pinned RenkuOS source audit.
- No production code changed. No tests or build run. No Run #32 ISO. Physical test is explicitly NOT RUN/not authorized.
- Continuous journal and root ownership audit published in `experiments/run002/evidence/CP37D-RUN32-LIVE-JOURNAL.md` and `CP37D-RUN32-ROOT-OWNERSHIP-AUDIT.md`.


## 24.12.2026 · CP37-D Run #64 opened — Run #63 predecessor decoder refusal

- Timestamp: 2026-12-23T20:37:48Z (UTC).
- Branch/remote HEAD verified through GitHub: `fix/intel-extreme-n150` / `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`. Last 10 branch commits were inspected; latest commit parent is `d17d2de65f4334915ac39b85edb88ad7b01ebe64`.
- Latest Actions run at checkpoint: Run #63, ID `51409085629`, source `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`, conclusion SUCCESS. Run #62 was cancelled and Run #61 failed. The workflow is explicitly BCS0-only.
- Run #63 owner hardware photo transcription: `LARGE_PAGE_UNSUPPORTED`, stage `prior_tree_decode`, native `-2147483632`, cleanup 0, DMA transition NOT_STARTED, GPU submission NONE, verification NONE. No GPU command was submitted.
- Source review located the unconditional `leaf & (1ULL << 7)` rejection in `VtdPredecessor.cpp::Walk::node()`. The function receives CAP.SAGAW only; SLLPS and ECAP.SC are not passed.
- Register provenance trace: target MMIO comes from validated `d.units[0]` (endpoint N150); `VtdRegisterLease::arm()` reads CAP/ECAP there; `NativeTranslatedDma::record()` forwards the lease values; `Platform46d4.cpp::record()` stores them in diagnostics.
- Intel VT-d Rev. 4.1 Tables 39–43 reviewed. Table 43 calls second-stage PTE bit 7 IGNORED, not PAT. Level 3 bit 7 is 1-GiB PS; level 2 bit 7 is 2-MiB PS; level 4 bit 7 is reserved zero. SLLPS and ECAP.SC must gate leaves/SNP.
- Attempted local remote Git transport: `git ls-remote https://github.com/Cadiocto/Haiku-GPU.git refs/heads/fix/intel-extreme-n150`; failed exit 128 because DNS could not resolve github.com. GitHub connected source/ref reads succeeded. No local worktree state is claimed.
- No code modifications, tests, native build, ISO generation or physical operation at this checkpoint.
- Next: update parser API and active-DRHD capability plumbing, build the positive/negative/ownership regression matrix, and run all existing host suites on GitHub Actions.



## CP37-D Run #64 — Actions attempt 1 failed in host mock · 24.12.2026

- UTC observed: 2026-12-23T20:53:52Z.
- Source commit: 8f68b3e7af25f64cf2a5773beed76bf7771bea3b; Actions run 51435281402 (Run #64), job `offline-bcs0`, conclusion FAILURE.
- Stages 0 and pinned RenkuOS checkout/verification passed.
- BCS0 host sequence ran multiple tests successfully; `VT-d synthetic transitions: 233/233 passed, 0 failed` and four-level VT-d tests passed.
- Stage 1 stopped compiling `tests/run002-vtd-native/check.sh`: `NativeTranslatedDma.cpp:360: error: 'dprintf' was not declared in this scope`. The new predecessor parser unit test and the added full project host suite were not reached.
- Run #64 artifact `CP37D-BCS0-offline-evidence-64`, ID 17705487111, size 4144 bytes; ZIP digest `a93edf55465a5b69488bafe65cfe1055783e7b7f07cd8ed73ee4014ef8815c07`.
- No Stage 2–6, native build or ISO; no physical access. Run #63 remains last successful BCS0 ISO run.
- Follow-up source fix guards the kernel-only `dprintf` with `#if defined(__HAIKU__)`; Run #65 will validate this correction.


## 24.12.2026 · Run #65 and VT-d inactive-entry correction

- 2026-12-23T21:02:18.576Z UTC checkpoint. Branch `fix/intel-extreme-n150`; source under Run #65 `7a8d220af2465f0615242aa9191f25a2d23ff336`.
- Actions Run #65 ID 51435908916: Stage1 (BCS0 host + full repository host) PASS; Stage2 CP35 replay PASS; Stage3 BCS0 source staging PASS; Stage4 native BCS0 Jam/minimum-anyboot still IN_PROGRESS at checkpoint. No Stage5/6 or ISO PASS yet.
- Run #64 source review found that an SS entry with R=W=0 is inactive per Intel VT-d Rev.4.1 §3.5 and must not be followed. A follow-up parser/test commit has been prepared: skip before address/reserved processing; prove child table not read or claimed. It will be validated by serialized Run #66, not by Run #65.
- Physical testing not performed. No full graphics-stack native build or hardware feature acceptance.


## 24.12.2026 · Run #65 full offline BCS0 qualification complete; Run #66 active

- UTC checkpoint 2026-12-23T21:06:34.299Z. Current branch HEAD `4c064aea9c1c634046da784999d6f9655dc2b61b`; current Actions Run #66 ID `51437411454`.
- Run #65 (ID `51435908916`, source `7a8d220af2465f0615242aa9191f25a2d23ff336`) concluded SUCCESS; stages 0–6 passed. Both BCS0 host checks and full repository host suite passed; CP35 replay, BCS0 staging, native BCS0 Jam/minimum-anyboot, native output RC2, HPKG/EFI/ESP and unbooted ISO passed.
- ISO size `323813376`, SHA-256 `3ae77425e9c59e46c17235fb5fdf7979e75b9331f06e07ba779777916dcbf4fd`; artifact ID `17706173314`, ZIP digest `494d06efda467cceca5c7e4296f726e87099b8733def2ee4dfc77c16937307ae`. Evidence artifact ID `17706292936`, ZIP digest `27183008719ecdabc8acc19bd805330084a5bb286ce665fa842cd6232c056aaf`.
- Run #65 image was not booted. No physical or emulator test. It predates the R=W=0 skip correction.
- Run #66 now tests that correction. Stages 0–3 PASS; Stage 4 native BCS0 Jam/minimum-anyboot IN_PROGRESS at this checkpoint.
- Full driver not delivered; RCS/3D/Mesa/media/compositor integration remains separate and unqualified.


## 24 декабря 2026 · Run #67 — Run66 MEMORY_POLICY_REJECTED

- Timestamp 2026-12-23T21:55:56.664Z UTC. HEAD ef6120939f7bdeef95462a829ea63837489f3d3c, parent 4c064aea9c1c634046da784999d6f9655dc2b61b.
- Run66 Actions 51437411454 completed SUCCESS, stages 0–6, source 4c064aea9c1c634046da784999d6f9655dc2b61b. ISO artifact 17705554328; inner ISO SHA-256 38a8bd0389d5ac4619e3f7b713fdca40e1a58f2a6d2123e1fd790afabe70491b. Evidence artifact 17708035376.
- Owner physical photo report: phase armed; prior_aw/selected_aw=2; MEMORY_POLICY_REJECTED at acquire_policy; native -2147483633; cleanup 0; DMA NOT_STARTED; GPU submission NONE; verification NONE.
- Source trace: CandidateBootExercise::launch -> CandidateEngineOwner::start -> NativeCopySession::start; forcewake passed, NativeCachePolicy::open failed, NativeGpuMmio::open and submit not reached. Exact internal cache branch absent from Run66 report.
- VM source semantics and Linux/FreeBSD/WhateverXe/Intel source pins and MOCS/PPAT findings are in experiments/run002/research and CP37D Run67 Live Journal.
- No code, tests, build, ISO or physical operation in this checkpoint. No acceptance guard weakened.
- Next: versioned diagnostic V4 and real host mock of NativeCachePolicy open/live.


## Run #68 — NativeCachePolicy V4 instrumentation authored · 2026-12-24

**Base HEAD:** `87f37e381d7c35be48797d8ce6791208ac68648d` (Run #67 / Actions 51447471465, SUCCESS).  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.  
**Status at this checkpoint:** implementation blobs authored and structurally reviewed; not yet committed, compiled, host-tested, natively built, or hardware-tested.

### Run66 first blocker remains unresolved

Run66 physical record remains `MEMORY_POLICY_REJECTED`, `acquire_policy`, `B_NOT_ALLOWED`, cleanup 0. Prior/selected AW=2, format known. DMA transition NOT_STARTED, GPU submission NONE, verification NONE. No live MOCS/PAT/L3CC raw values were reported. The actual inner NativeCachePolicy refusal remains UNKNOWN until a V4-equipped image is tested by the Project Owner. No acceptance guard or register programming sequence has been changed.

### V4 wire and evidence model

- V1 64 bytes, V2 112 bytes, V3 128 bytes are frozen and unchanged.
- V4 is a separate read-only ioctl and module, 248 bytes (V3 snapshot + version/size + 104-byte CachePolicyDiagnostic + two reserved words). The two reserved words explicitly satisfy the embedded V3 8-byte alignment; both must be zero.
- Per branch reasons cover BAR validation, the two distinct VM-managed BAR pages, owner checks before/after each map, mapping failures/null views, epoch/view failures, separate MOCS3/PAT0/L3CC3 mismatches, inter-sample instability by register, no common PAT, selected PAT becoming unusable, and cleanup error.
- BAR+0x4000 is one mapped page containing both global MOCS and PAT; diagnostics correctly name it MOCS/PAT and do not invent separate mapping failures. BAR+0xb000 is a distinct L3CC page.
- V4 stores signed mapping/native/cleanup results, VM page states, owner state, two bounded register samples, selected PAT, flags and cleanup-first-error. It does not expose BAR physical addresses, PFNs, or arbitrary memory dumps.
- Instrumentation keeps existing acceptance logic read-only: UC mapping remains UC; MOCS3=5, PAT0=3, L3CC3=0x10 and a common PAT are still required; forcewake or cache registers are not written.
- First cache-policy cause is immutable. Cleanup status and first cleanup error are separate fields; owner loss after a previously successful policy sample still prevents unmap and retains resources.

### Production path changed

- NativeCachePolicy open/live/close now accepts private injection callbacks for deterministic VM lookup, mapping, unmapping and register reads. Target defaults call the same production VM/MMIO APIs; host test compiles the actual NativeCachePolicy.cpp rather than a rewritten model.
- Cache evidence is forwarded through NativeCopySession → DmaSession → NativeTranslatedDma → the existing retained platform owner epoch and lock. No independent user-facing diagnostic module is consulted mid-operation.
- Candidate report driver supports V4 ioctl, candidate reporter emits one machine-readable V4 line, and report/guest validators preserve older V1/V2/V3 reports.
- BCS0 and full source staging add CachePolicyEvidence.h; BCS0 and full host scripts add a strict UBSan test of NativeCachePolicy.cpp.
- Deterministic cases cover success; invalid epoch/owner/BAR; both descriptor conflicts; owner loss at each map boundary; first/second map failure and null view; MOCS/PAT0/L3 mismatch; L3 and PAT/MOCS sample instability; stable no-common-PAT; selected PAT instability; post-sample owner loss/quarantine; cleanup failure and safe retry.

### Source research additions

- WhateverGreen `17a78749cde13c9fbb4151a6b217266f8c14a478` (2026-12-06); Lilu `05001c3997eb2d7f342ebf006068702732710e37` (2026-12-05). Pinned README describes WhateverGreen as a Lilu plugin that applies macOS GPU-selection/display/backlight/firmware and compatibility patches; Lilu is a macOS kext/process/framework patching platform with a plugin API. Neither is a portable Intel GPU execution driver or proof of 2D/3D/media acceleration.
- Mesa mirror snapshot `repo.or.cz/mesa.git@874418e5f76675444b6d3c9ef3fce68019c8a9fb`, commit record timestamp 2026-12-23. This is recorded as a mirror snapshot, not an asserted direct official GitLab API response.
- Intel media-driver remains pinned at `23f86d14d063add894e1dba98519823424071533`; libva `ef55beca983c7a6b0fa43ca6ae45a5a8e27a5a42`; gmmlib `9bb7b2c24ce5b1fce3c92c6f8de7e8cf8d8ae9a1`.
- Pinned media-driver explicitly registers PCI 0x46D4 as ADL-N. ADL-N uses TGL-LP-derived interface factories and its own SKU/WA init. Its sysinfo initialization expects KMD to supply EU counts and enabled VDBox/VEBox counts; current RenkuOS has no media engine query contract. No codec is hardware-qualified.

### Local environment and tests

- R3 package extraction and all SHA256 manifest entries passed.
- Full local Git checkout attempt failed because the execution environment could not resolve/reach GitHub. R3 is a selected-source evidence package, not a complete checkout; therefore no local C++ suite is claimed.
- Strict host scripts use g++ C++17, -Wall/-Wextra/-Werror and UBSan. New test is registered in the BCS0 and full host scripts but has not yet been executed.
- No GitHub Actions Run68, target build, ISO generation or hardware test has run at this checkpoint.

### Next action

Publish this source/test/staging/diagnostic change as one meaningful commit, then allow one serialized Actions workflow to run. Inspect exact job logs and fix compile/test failures before considering a new ISO candidate. Even if offline qualification passes, the V4 root cause is not known until the Project Owner runs the V4-enabled diagnostic image and returns its report. No hardware run is authorized by this agent.


## Event 0008 — Run68 Actions first attempt failed on header include · 2026-12-24

- Run68 commit: 2dea7078cb1f79f7b8a418363d43f1de9f38404f. Actions run #68 ID 51571306092, source SHA matched.
- Job offline-bcs0 ID 159390429806 failed at Stage 1 / CP37-D BCS0 host qualification. Stage 0 repo integrity and pinned RenkuOS checkout/verification passed.
- Exactly 19 BCS0 host fixtures passed before compilation stopped: layout, run002_copy, run002_packet, run002_ring, run002_dmar, run002_dmar_provider, run002_vtd_slt, run002_engine_topology, run002_linear_surface, run002_present_window, run002_probe, run002_probe_dmar, run002_dma_admit, run002_csb, run002_display_fence, run002_ggtt, run002_scanout_ggtt, run002_rotation, run002_timer.
- First failure: experiments/run002/DmaSession.h:5 includes CachePolicyEvidence.h, but the header lives under experiments/run002/kernel/. Existing IdentityDmaOwner test translation units include DmaSession.h from experiments/run002 and therefore cannot resolve the new relative path. The same include failed in both the tests and driver build translation units.
- Small correction authored: DmaSession.h now includes kernel/CachePolicyEvidence.h. No cache gate, register policy, or runtime acceptance condition changed.
- The new NativeCachePolicy open/live host test had not been reached yet. No Stage 2–6, native build, ISO or physical test ran.
- Artifact CP37D-BCS0-offline-evidence-68: ID 17762191114, 2446 bytes, SHA-256 3ced9de74ba0d88b7e5f816ec35f3edfce24581debd9ca3ad74e204eb726eff7.
- Next: publish the include-path fix and rerun only failed job 159390429806 in Run68. Do not start a parallel workflow or claim Stage 1 pass yet.


## Event 0009 — Run69 strict-compiler fixture correction · 2026-12-24

- Follow-up commit c1adb019f4ba6ea8825414f6212165d576a5a3a8 fixed Event0008 include path. New workflow Run #69 / ID 51571897777 executed this SHA.
- Stage0 integrity and pinned RenkuOS checkout passed. Stage1 ran the same 19 baseline BCS0 fixtures successfully, then strict g++ compilation stopped at tests/run002_native_cache_policy.cpp:130 with -Werror=unused-but-set-variable in the OWNER_CALLBACK_MISSING fixture. The unused local NativeCachePolicy object was created but the fixture intentionally uses a separate noOwner object.
- Test-only correction authored: remove the unused local variable. Owner-missing assertion remains unchanged; no production driver logic or warning flags changed.
- Run69 job offline-bcs0 ID 159392370940 failed at Stage1, before the new NativeCachePolicy executable could run. No Stage2–6, native build or ISO ran.
- Evidence artifact ID 17762457821, 2894 bytes, SHA-256 ba9c0b4cad88d2552b918ec201eaef33a95ab4b9ebbb493a6513f67a8f3e05b5.
- Correction will be committed and receive a new serial pipeline run; we will not rerun an old job against a stale source SHA.


## Run #71 source checkpoint — 2026-12-24

- Authorized branch: `fix/intel-extreme-n150`.
- Source commit: `cfe26aa5dce9af8c4e41cbbba75ca306a45db5f3`.
- Parent: `0db55d8ea9047e80fc50b586f987ceb55bed3b49`.
- Workflow: Run #71 / ID `51612128670`, triggered by this exact source commit. At this journal timestamp its status was `queued`; no conclusion was available.
- Run #70 / ID `51572380256` remains failed at Stage 1. Its exact first compiler error was `Platform46d4.cpp:472: n150_platform_status_v3 has no member named reserved2`. Stages 2–6 did not run; Run #70 produced no native build or ISO.
- The source checkpoint changes 28 files. It removes the invalid V3 `reserved2` write while preserving the 64/112/128-byte V1/V2/V3 ABI; adds and registers the read-only V4 provider; connects the cache-policy callback with explicit owner-epoch forwarding; pairs V4 provider acquisition and release; requires V3 and V4 from the new candidate CLI; tightens the guest report verifier; and stages the new headers/tests.
- Added/expanded fixtures execute the production `NativeCachePolicy.cpp`, the `DmaSession` callback factory, V4 owner-state accumulation, provider acquire/callback/release, V4 snapshot validation, CLI exit behavior and source-staging contracts. Strict flags and UBSan settings were retained.
- Local tests have **not** been run in this execution environment. No local repository checkout was present; a direct clone attempt failed because the container could not resolve `github.com`. This is not recorded as a test pass. Run #71 is the active runner qualification.
- No native Jam build, minimum-anyboot, HPKG, EFI/ESP, ISO, physical test or hardware acceleration result is claimed at this checkpoint.
- RC2 was not modified. The Project Owner retains all physical CHUWI testing authority.
- Current blocker: Run #71 results are pending. The Run #66 inner cache-policy refusal remains unproven until an Owner-controlled V4 report is obtained from a qualified image.


## Run #71 failure and Run #72 correction — 2026-12-24

- Run #71 / Actions ID `51612128670`, source SHA `cfe26aa5dce9af8c4e41cbbba75ca306a45db5f3`: Stage 0 repository integrity passed; pinned RenkuOS checkout and verification passed. Stage 1 failed in `tests/run002_native_cache_policy.cpp:124`; Stages 2–6 were skipped.
- Exact assertion: `!(m.last.validFlags&CACHE_VALID_SAMPLE0)`. The fixture had already called production `NativeCachePolicy::privatePat()`, which executes `live()` and correctly publishes SAMPLE0/SAMPLE1. The test incorrectly expected those flags to remain unset after the live sample. This was a fixture-order defect, not evidence that the production implementation cleared or fabricated samples.
- The runner log shows the preceding BCS0 host fixtures passed, and the native cache-policy production test compiled and executed before aborting with exit code 134. The later new V4 handoff/provider fixtures were not reached in Run #71.
- Run71 evidence artifact: ID `17779295636`; uploaded ZIP SHA-256 `5e695f67666d87b040d3627e8a60a5488e1fb7c6fdc8211803acd6b5f4d74126`.
- Correction: move the OPEN_COMPLETE/no-sample assertions to immediately after `open()`; then call `privatePat()` and explicitly require SAMPLE0, SAMPLE1, SAMPLE_STABILITY and SELECTED_PAT. Production predicates and warning flags were not weakened.
- Corrective source commit: `e882a8f368b268d517081e0d70c9afd3754fd8e9`, parent `e4524222f74aa64e3af58b0ecc8ed7da4e49e411`.
- Run #72 / Actions ID `51612717014` was created from that exact source SHA and is `in_progress` at this checkpoint.
- No Stage 2–6, native Jam build, minimum-anyboot, HPKG, EFI/ESP, ISO or physical test is claimed from Run #71.
- V4 integration host fixtures remain unconfirmed until Run #72 reaches them. Run #66 hardware root cause remains unresolved; physical testing remains Owner-controlled.



## Run #72 failure and Run #73 evidence-order correction — 2026-12-24

- Run #72 / Actions ID `51612717014`, source SHA `e882a8f368b268d517081e0d70c9afd3754fd8e9`: Stage 0 and pinned RenkuOS verification passed; Stage 1 failed in `tests/run002_native_cache_policy.cpp:120`; Stages 2–6 were skipped.
- Exact failing condition was the test expecting SAMPLE0 to remain unset immediately after successful `NativeCachePolicy::open()`. Source inspection established that `open()` itself calls `live(epoch)` before setting `CACHE_VALID_OPEN_COMPLETE`. Therefore the two bounded samples, sample-stability flag and selected PAT must already be present when OPEN_COMPLETE is published.
- Run72 artifact ID `17777904883`; uploaded ZIP SHA-256 `0a7a00bb207187f091fae750edd3fdd6542530b9a271484f32ceff067dc1c277`.
- Correction: `validCachePolicyDiagnostic()` now requires EPOCH, OWNER_CHECK, BAR, both VM slots, both mappings and views, SAMPLE0, SAMPLE1, SAMPLE_STABILITY and SELECTED_PAT before accepting OPEN_COMPLETE. The production-path test now expects those evidence flags immediately after open and before the subsequent explicit `privatePat()` read.
- Source commit: `22fbe49a12a0a54eef2c5bd846f17345c75be6c3`, parent `ab796808d0bff1a57ea649b5267980ce7f8825a9`.
- Run #73 / Actions ID `51613399063` was created from this exact source SHA and is `in_progress` at this journal timestamp.
- The V4 handoff/provider fixtures still have not been reached by a successful Stage 1. No native build, ISO or physical test is claimed.



## Run #74 — 2026-12-24
- Source SHA 7cb11d73dea923a1d92a81e83ae8d7ae2059aa7a; parent 6d75964acc4303fd36a997b00554b72b847a9d0f; Actions 51614037725. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: V2/V3 platform status helper declarations compiled before n150_platform_status_v2 was declared. Artifact 17780165587; SHA-256 3cca61b2a6660cf4e92da13177336e14ee3bb922ebc8f37c7a82103f3b1b7eb7. Run #75 reordered helpers after ABI types.

## Run #75 — 2026-12-24
- Source SHA 2d0b1c3394ab4b8479c988cee517cebdf8948fc1; parent 7cb11d73dea923a1d92a81e83ae8d7ae2059aa7a; Actions 51614692077. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: V4 provider fixture callback signature (void*, v4*) mismatched production signature (v4*). Artifact 17779434917; SHA-256 1120dc8f0df38f2176c94fd3ab3a9c2506e6da625053dd01fd865e27751ef5fa. Run #76 corrected the fixture callback signature.

## Run #76 — 2026-12-24
- Source SHA 909d21750536a0d00e951925b175c5febeb38889; parent 2d0b1c3394ab4b8479c988cee517cebdf8948fc1; Actions 51615015807. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: tests/run002_platform_provider_v4.py:51 expected obsolete literal assignments out->version=4 and out->size=sizeof(*out). This was a stale source-shape assertion. Artifact 17779823669; SHA-256 298f74c4699b3400ddfdcfec60e75b81fdf06f3e618554c6f797c11e891e6eee. Run #77 revised the fixture without removing lifecycle assertions.

## Run #77 — 2026-12-24
- Source SHA d53b507dff620c664faf958e6c90887cb6cc4e68; parent 909d21750536a0d00e951925b175c5febeb38889; Actions 51615349433. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: tests/run002_report_process.py cleanup_oom. V3 cleanup_reported=1 plus cleanup_native_status=INT32_MIN printed NOT_REPORTED, although explicit presence requires FAILED. Artifact 17779789347; SHA-256 f3830fa753ebcb7fb316b1be8791b9ee3d307801c6ed50185d13389303c7819a. Run #78 addressed explicit V3 presence but left a V2 compile issue.

## Run #78 — 2026-12-24
- Source SHA ee98bdd5e1cde5a90ac0d82e40a9c85e173bf23f; parent d53b507dff620c664faf958e6c90887cb6cc4e68; Actions 51615737743. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh.
- First failure: experiments/run002/kernel/n150-candidate-report.cpp:57:32, printV2 referenced x.cleanupReported outside scope; V2 has no cleanupReported member. Artifact 17780094013; SHA-256 a99cfd03fd5e4d4895b9cb7b12ddf025fbc99d948c2ffe5b79741801f753b07b. Run #79 split V2 sentinel and V3 presence semantics; no V1/V2/V3 ABI was changed.

## Run #79 — 2026-12-24
- Source SHA aa84a44585f8052c3c2e58e7e916c44a3a498dc4; parent ee98bdd5e1cde5a90ac0d82e40a9c85e173bf23f; Actions 51627994106. Stage 0 and pinned-source checkout/verification PASS. Stage 1 FAIL, Stage 2–6 skipped. Command: bash experiments/run002/run-bcs0-host-tests.sh; failing nested command: bash tests/run002-vtd-native/check.sh.
- V2/V3 report process checks, V1/V2/V3/V4 ABI, V4 provider, and NativeCachePolicy production open/live/close fixtures were reached and passed before the integrated translated-DMA flow matrix.
- First failure: normal flow profiles showed cmds=0, TES-ever=0, tables-held=0, released=0. NativeTranslatedHandoff::complete() requires V4 cachePolicy; tests/run002-vtd-native/flow.cpp omitted that callback. This was a test-fixture contract omission, not grounds to weaken production completeness.
- Artifact 17785301925, 5945 bytes; ZIP SHA-256 ba3f3e0e611bfd98520f5005cf98b51eeec68883b65232d577817a0e5a16f9bd; downloaded ZIP hash independently matched. Run #80 added the missing callback validating epoch 71 and validCachePolicyDiagnostic(evidence). No native Jam/HPKG/EFI/ESP/ISO or physical test.

## Run #80 — started 2026-12-24
- Source SHA 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c; parent aa84a44585f8052c3c2e58e7e916c44a3a498dc4; Actions 51628571049; job 159581914470.
- At 16:52 UTC: Stage 0 repository integrity PASS; pinned RenkuOS checkout and pinned SHA verification PASS; Stage 1 BCS0 host qualification IN_PROGRESS; Stages 2–6 pending. No conclusion or artifact is claimed.
- Command: bash experiments/run002/run-bcs0-host-tests.sh. Local suite is unrun because the container could not resolve github.com.
- Next: capture the completed Stage 1 result and first failure, or continue through stages 2–6 if Stage 1 passes.



## Run #80 — completed FAIL · 2026-12-24

- Source SHA 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c; parent aa84a44585f8052c3c2e58e7e916c44a3a498dc4; Actions 51628571049; job 159581914470.
- Stage 0 repository integrity PASS; pinned RenkuOS checkout and pinned SHA verification PASS; Stage 1 CP37-D BCS0 host qualification FAIL; Stages 2–6 skipped. Exact Stage 1 command: bash experiments/run002/run-bcs0-host-tests.sh; failing nested command: bash tests/run002-probe-stack/check-diagnostic-opens.sh. Host status: CP37D_BCS0_HOST_EXIT_CODE=134.
- Run #80 successfully passed the corrected translated-DMA handoff integration fixture, synthetic VT-d predecessor matrix, native reservation policy test, candidate report/process/ABI checks, V4 NativeCachePolicy production mock, and preceding host suite fixtures.
- The probe stack test printed old probe frame size 18,368 bytes and guarded compile diagnostics above the 4,096-byte limit as an expected regression baseline; new probe frame size was 2,752 bytes (dynamic,bounded), and RUN19_PROBE_STACK_REGRESSION=PASS. The two Run002Module guarded CLI scenario checks also reported PASS. Those stack diagnostics were not the terminal failure.
- First terminal failure: tests/run002-probe-stack/test-diagnostic-open.cpp:89 asserted "unexpected diagnostic ioctl". The production n150-candidate-report main reads boot result, V1, V2, V3 and V4 from the same read-only descriptor. Its wrapper handled only boot result, V1 and V2, so the valid V3 request was incorrectly rejected by the stale test fixture. This is a protocol coverage defect in the host wrapper; no production ioctl was removed or relaxed.
- Artifact 17786151097, size 7,658 bytes; ZIP SHA-256 ac163eac456513cf876598df22ca50ab2979be17edc14853b4a546d3a307e18e (downloaded artifact independently re-hashed and matched).
- No Stage 2–6, native Jam target, HPKG, EFI/ESP, ISO or physical test was completed in Run #80.

## Run #81 — started 2026-12-24

- Source SHA e4a048c36af68079c6dfacb5a9f17836389e0f9c; parent b23a04ceaba95d059c6af0f3686e888f628f7716; Actions 51629652282; job 159585535770.
- Source correction changes only tests/run002-probe-stack/test-diagnostic-open.cpp: model V3 and V4 ioctl payloads and validate exact sizes; assert boot result and V1/V2/V3/V4 each queried exactly once (5 candidate ioctls total); validate V3 and V4 structures.
- Run #81 was created at 2026-12-24 16:57:57 UTC. At 16:58 UTC Stage 0 passed and pinned RenkuOS checkout was in progress; Stage 1–6 pending. No result or artifact is claimed.
- Exact qualification command remains bash experiments/run002/run-bcs0-host-tests.sh. Next action: capture the full Run #81 Stage 1 outcome and first failure (or continue through stages 2–6 if it passes).



## Run #81 — completed FAIL · 2026-12-24

- Source SHA e4a048c36af68079c6dfacb5a9f17836389e0f9c; parent b23a04ceaba95d059c6af0f3686e888f628f7716; Actions 51629652282; job 159585535770.
- Stage0 repository integrity PASS; pinned RenkuOS checkout and pinned SHA verification PASS; Stage1 FAIL; Stages2–6 skipped. Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh.
- Run81's prior failure was fixed: tests/run002-probe-stack/check-diagnostic-opens.sh passed both production CLIs through V1/V2/V3/V4 queries on a read-only descriptor, including exact sizes and version validation. The stack regression also passed: old probe stack frame 18,368 bytes and new bounded frame 2,752 bytes.
- First remaining failure: integrated route host process. Python captured route-host.cpp:266, where __wrap_ioctl asserted op==RENKU_N150_READ_PLATFORM_V2 for scenario initial (process exit -6). The route mock returned V1, then asserted that every subsequent platform report ioctl must be V2. The current production candidate report additionally requests V3 and V4; thus the test wrapper was stale, not a production ioctl failure.
- Artifact 17786271968, size 8,779 bytes; ZIP SHA-256 3d7d2002b5a7673e09b6786b9050b39054790effa01cc2b5fb91b8e29f74e16a (downloaded ZIP independently re-hashed and matched).
- No Stage2–6, native Jam build, HPKG, EFI/ESP, ISO or physical test was completed.

## Run #82 — started 2026-12-24

- Source SHA bcdc2788dd2dedc166b119529b090feced6af028; parent 56eba70dd1bc331cf7fb61a2c4dc23d959d78f25; Actions 51630000517; job 159586697725.
- Only source change: tests/run002-probe-stack/route-host.cpp now models V3 and V4 ioctls from the same V2 snapshot, derives cleanupReported according to the V2 sentinel, emits version/size fields, and validates V3/V4 before returning them.
- Run82 created at 2026-12-24 17:00:13 UTC. At 17:00 UTC Stage0 passed and pinned RenkuOS checkout was in progress; Stage1–6 pending. No result or artifact is claimed.
- Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh. Next action is to capture Stage1 outcome and continue stages 2–6 only if it passes.



## Run #82 — completed FAIL · 2026-12-24

- Source SHA bcdc2788dd2dedc166b119529b090feced6af028; parent 56eba70dd1bc331cf7fb61a2c4dc23d959d78f25; Actions 51630000517; job 159586697725.
- Stage0 repository integrity PASS; pinned RenkuOS checkout and verification PASS; Stage1 FAIL; Stages2–6 skipped. Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh; nested failing test: tests/run002-probe-stack/check-route.py.
- Run82 advanced past the earlier fixture failures: diagnostic-open tested V1/V2/V3/V4 successfully; route-host now supplied validated V3/V4 status objects derived from the exact V2 snapshot. The route-host initial scenario reached the real classify-report parser.
- First failure: tests/run002-probe-stack/check-route.py:120, parse(initial) -> experiments/run002/kernel/classify-report.py:90, ValueError('invalid or inconsistent idle v1/v2'). The parser still used fixed positions lines[-7], lines[-6], lines[-5] and prefix lines[:-7], from the pre-V3 report grammar. Inserting the V3 record shifted the positions; V1/V2/V4 were no longer read from their actual records. This is a parser versioning defect, not evidence that the underlying report snapshots disagree.
- Artifact 17785128303, size 8,781 bytes; ZIP SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd (downloaded ZIP independently re-hashed and matched).
- No Stage2–6, native Jam build, HPKG, EFI/ESP, ISO or physical test was completed.

## Run #83 — started 2026-12-24

- Source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2; Actions 51630512626; job 159588363476.
- Only source change: experiments/run002/kernel/classify-report.py. The idle parser locates one unique V1, V2, V3, V4 and candidate record by prefix; checks protocol order; validates V1 against V2 and V2 against V3; and starts the probe-prefix slice immediately before V1 rather than relying on obsolete fixed tail offsets.
- Run83 created at 2026-12-24 17:03:17 UTC. At 17:03 UTC Stage0 passed and pinned RenkuOS checkout was in progress; Stage1–6 pending. No result or artifact is claimed.
- Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh. Next action is to capture Stage1 outcome and continue stages 2–6 only if it passes.



## Run #83 — Stage1 PASS; Stage2 IN_PROGRESS · 2026-12-24

- Source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2; Actions 51630512626; job 159588363476.
- Stage0 repository integrity PASS; pinned RenkuOS checkout PASS; pinned source verification PASS; Stage1 CP37-D BCS0 host qualification PASS. Stage2 CP35 immutable baseline replay is IN_PROGRESS at the 17:04 UTC checkpoint; Stages3–6 pending. No final result or artifact is claimed.
- The Stage1 run completed the report process, V4 provider/NativeCachePolicy and handoff fixtures, translated-DMA host flow, synthetic VT-d predecessor matrix, reservation policy checks, probe stack regression, read-only diagnostic-open V1–V4, route-host V1–V4 and strict classify-report idle validation.
- Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh. No physical reads, DMA transition or GPU submission was performed; all relevant checks are host/synthetic.
- Run82 first failure was a stale fixed-offset parser assumption after V3 insertion; Run83 replaced positional selection with unique prefix records and explicit V1/V2/V3 consistency.
- Current branch has a documentation-only commit 24a728ababd78552ad14269e8d696c17ad475dd2 after the qualified source SHA; workflow remains pinned to 4426dbf1bbf714d4759313f10dc643ef0dc46edf.



## Run #83 checkpoint — Stage2 and Stage3 PASS; Stage4 IN_PROGRESS · 2026-12-24 17:05 UTC

- Source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf; Actions 51630512626; job 159588363476.
- Verified job steps: Stage0 PASS; pinned RenkuOS checkout/verification PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 disposable BCS0 source/image staging PASS; Stage4 native BCS0 Jam/minimum-anyboot IN_PROGRESS; Stage5–6 pending.
- This is the first return to Stage4 after the consecutive Stage1 failures in Runs #71–82. No Jam target completion, native output inventory, HPKG, EFI/ESP, ISO or hardware qualification is yet claimed.
- No Actions artifact was listed at the previous check; later-stage output has not been published yet.



## Run #83 — completed FAIL at Stage4 · 2026-12-24

- Source SHA: 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent: de6f3af72d9275583b73d934b3b04eac3d18fed2.
- Actions Run #83: 51630512626; job 159588363476.
- Stage0 repository integrity PASS; pinned RenkuOS checkout and hash verification PASS; Stage1 CP37-D BCS0 host PASS; full-project host suite PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0-only disposable source/image staging PASS; Stage4 native BCS0 Jam targets/minimum-anyboot FAIL; Stage5–6 skipped.
- Exact host commands: `bash experiments/run002/run-bcs0-host-tests.sh` and `bash experiments/run002/run-host-tests.sh`; both status files in the evidence artifact report exit code 0. Stage4 exact target invocation: `jam -q -j4` over the nine registered BCS0 target names and `jam -q -j4 @minimum-anyboot` (the first native Jam invocation failed).
- Artifact ID 17786807458, name `CP37D-BCS0-offline-evidence-83`, 75,839 bytes; SHA-256 `57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936`. Downloaded ZIP SHA-256 independently matched GitHub's artifact digest.
- First native compile error: `experiments/run002/kernel/Run002ReportDriver.cpp:180:10`, ambiguating new declaration `status_t releasePlatformReportV4(void*)`; older declaration at line 159 was `void releasePlatformReportV4(void*)`. The V4 access adapter requires `int32_t (*release)(void*)`, so the stale void overload also triggered invalid function-pointer conversion. Strict `-Werror` then reported the new typed acquire/release overloads unused. Linker errors for absent objects were downstream of this source compilation failure.
- Root cause: a previous simple get_module/put_module helper pair remained above the newer cookie-backed `PlatformReportV4ModuleLease` implementation. The simple helper pair bypassed the held-state bookkeeping and was no longer used.
- No Stage5 native output inventory/RC2, Stage6 HPKG/EFI/ESP/ISO, or hardware test was completed.

## Run #84 — started 2026-12-24

- Source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; parent: db3332eca6ebc00c7b1652f939bddc944a0387ee.
- Actions Run #84: 51631553376; job 159591846793.
- Source changes: `experiments/run002/kernel/Run002ReportDriver.cpp` deletes the obsolete raw acquire/release helpers and duplicate include, retaining only the cookie-scoped typed callbacks. `tests/run002_platform_provider_v4.py` now asserts one typed acquire and one typed release, absence of the stale void/raw overload, successful-acquire held-state preconditions and state clearing only after successful put_module.
- At 17:09 UTC: Stage0 repository integrity PASS; pinned RenkuOS source checkout IN_PROGRESS; remaining steps pending. No Stage1 or Stage4 result is claimed yet.
- Next action: capture the complete Run84 Stage1 and native Stage4 results; fix any first compiler/test failure without weakening ABI or safety assertions.



## Run #84 checkpoint — Stage1–3 PASS; Stage4 IN_PROGRESS · 2026-12-24

- Source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; parent: db3332eca6ebc00c7b1652f939bddc944a0387ee. Run #84 is pinned to this exact source SHA.
- Actions Run #84: 51631553376; job 159591846793.
- Verified Actions step outcomes and completion times: Stage0 repository integrity PASS (17:09:51 UTC); pinned RenkuOS checkout PASS (17:09:51–17:10:17); pinned SHA verification PASS (17:10:17); Stage1 BCS0 host + full-project host PASS (17:10:17–17:11:10); Stage2 CP35 immutable baseline replay PASS (17:11:10–17:11:52); Stage3 disposable BCS0 source/image staging PASS (17:11:52–17:11:53); Stage4 native Jam targets/minimum-anyboot IN_PROGRESS since 17:11:53; Stages5–6 pending.
- Exact host commands: `bash experiments/run002/run-bcs0-host-tests.sh` and `bash experiments/run002/run-host-tests.sh`; both passed in Run84. Stage4 exact targets: nine registered BCS0 Jam targets via `jam -q -j4`, followed by `jam -q -j4 @minimum-anyboot`. No native compile result yet.
- Run83 failure/fix are recorded immediately above. Run84 removed obsolete `status_t acquirePlatformReportV4(void*,n150_platform_report_v4_info**)` and `void releasePlatformReportV4(void*)`; only cookie-scoped typed `status_t` callback pair remains. Regression assertions are in `tests/run002_platform_provider_v4.py`.
- At 17:13 UTC Actions still reports Stage4 active. No Stage4 output/error, Stage5–6 result, native image, HPKG, EFI/ESP, ISO or physical test is claimed.
- The branch now has documentation-only commit `800bd8b552073345eeafb4aa900921d09d878e70` after the source commit; the workflow run remains pinned to `6791affc2d567e61c7f335d0e54d21e1857015cc`.



## Run #84 — final successful offline BCS0-only qualification — 2026-12-24

- Repository: Cadiocto/Haiku-GPU; branch fix/intel-extreme-n150.
- Exact source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; source parent: db3332eca6ebc00c7b1652f939bddc944a0387ee.
- Pinned RenkuOS/Haiku source SHA: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d; runner recorded RENKUOS_WORKTREE=clean.
- Actions Run #84: 51631553376; job 159591846793; conclusion SUCCESS; job started 2026-12-24 17:09:48 UTC and completed 2026-12-24 17:22:31 UTC.
- Stage 0 repository integrity: PASS.
- Pinned RenkuOS checkout and hash verification: PASS.
- Stage 1 CP37-D BCS0 host qualification: PASS. Evidence: CP37D_BCS0_HOST_EXIT_CODE=0, CP37D_BCS0_HOST=PASS, CXX_UBSAN=PASS, PYTHON_REGRESSIONS=PASS.
- Full-project host suite: PASS. Evidence: FULL_PROJECT_HOST_EXIT_CODE=0, FULL_PROJECT_HOST=PASS.
- Stage 2 CP35 immutable baseline replay: PASS; CP35_BASELINE_REPLAY_EXIT_CODE=0.
- Stage 3 BCS0 disposable source/image staging: PASS; BCS0_SOURCE_STAGING_EXIT_CODE=0.
- Stage 4 native Jam targets and minimum-anyboot: PASS; NATIVE_BCS0_BUILD_EXIT_CODE=0 and MINIMUM_ANYBOOT_BUILD=PASS.
- Stage 5 native output inventory and RC2: PASS; NATIVE_OUTPUT_RC2_EXIT_CODE=0.
- Native output inventory: 9/9 ELF64 x86-64 targets passed.
- RC2 baseline: 3/3 matched.
- RC2 accelerants: 2/2 identical.
- Native BCS0 stack audit: PASS. Evidence: n150_offscreen_review functions=403, max fixed frame/probe frame=2,824 bytes, estimated direct in-module probe chain=3,080 bytes, kernel usable stack=16,384 bytes, reserve=4,096 bytes. Measurement scope excludes imports, syscall callers and interrupt stack.
- Stage 6 HPKG/EFI/ESP/ISO: PASS. STATIC_HPKG=PASS, EFI_ESP=PASS, LIVE_ISO_GENERATION=PASS. Package check: STOCK_KERNEL_DRIVER_IN_HPKG=ABSENT and APP_SERVER=PRESERVED. EFI BOOTX64.EFI matches compiled loader; loader SHA-256 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19.
- Final status: OFFLINE_BCS0_PIPELINE=PASS; NATIVE_BCS0_BUILD=PASS; NATIVE_OUTPUT_RC2=PASS; STATIC_HPKG=PASS; EFI_ESP=PASS; LIVE_ISO_GENERATION=PASS.

### Artifacts and hashes

ISO: RenkuOS-N150-BCS0-Live-84.iso
- Size: 323,813,376 bytes.
- ISO SHA-256: 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf.
- GitHub artifact ID: 17786348843; artifact name: RenkuOS-N150-BCS0-Live-84.
- ZIP SHA-256: 032cb5faa81b10e6e2038ef7f6abdd3f3a8e17db9227e4d575aec5b35974dd54.

Diagnostics:
- GitHub artifact ID: 17787631200; artifact name: CP37D-BCS0-offline-evidence-84.
- ZIP SHA-256: a21be95b29b89d94c8d66f0220473502adb1b0e80f3895ffe7157827f08043e5.

Both artifact ZIP archives were downloaded and SHA-256 checked against the GitHub artifact digests. The ISO was streamed from the downloaded ISO artifact ZIP and independently hashed; its digest matched 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf. No ISO bytes were changed.

### Explicit non-claims

- ISO generated: YES.
- ISO boot: NOT_RUN.
- QEMU/OVMF: NOT_RUN.
- Physical CHUWI GPU test: NOT_RUN.
- Hardware acceptance: NOT_CLAIMED.
- Hardware 2D/3D and media decode: NOT_QUALIFIED.

Run #84 proves an offline BCS0-only native build, package, EFI/ESP and unbooted ISO pipeline. It does not prove that the ISO boots, that the physical N150 GPU accepts a submission, or that hardware 2D/3D/media decode work.

### Owner-controlled next step

The Project Owner will independently check ISO #84 on CHUWI. The expected Owner return is a hardware report containing:
1. exact ISO SHA-256 verification, boot media/firmware mode, boot result, whether the desktop was reached, and relevant kernel logs;
2. complete read-only n150-report output with PCI identity, DMAR/DRHD/RMRR/address width and EFI inventory;
3. complete read-only n150-candidate-report output including platform_v1, platform_v2, platform_v3, cache_policy_v4 and candidate_execution;
4. complete V4 branch evidence: reason/stage/item, valid flags, native/map statuses, owner and sample stability states, selected PAT, VM MOCS/PAT and L3CC states, sample0/sample1 MOCS3/PAT/L3CC values, cleanup status and first cleanup error;
5. exact first_failure/failure_stage/native_status/cleanup_status/dma_transition/gpu_submission/verification/outcome values.

The candidate report obtains V1–V4 status records through read-only diagnostic ioctls. The report must not be interpreted as a DMA transition or GPU submission. No DMA or submission is authorized by this documentation checkpoint.

The Run #66 MEMORY_POLICY_REJECTED blocker remains open until the Owner's new V4 report identifies the exact refusal branch. Do not weaken VT-d/DMA, DMAR/RMRR, PCI lease, PFN pinning/lifetime, GGTT/PPGTT, cache-coherency, submission/retirement, rollback or quarantine safeguards. Future hardware submission requires separate explicit Owner approval.



## Run #85 — Gen12 cache-table lifecycle implementation — 2026-12-25

- Source SHA 24dbddfd67d8839c7ed8b04e561b140c3e7736c0, parent 90230c4ba6c5bd1437379b5045c24602f1a899bd; Actions Run #85 51674361676.
- Changed 12 files: cache-policy evidence, cache-policy implementation/interface, DmaSession, NativeTranslatedDma, NativeCopySession and four regression/contract tests.
- Run #85 Stage0 PASS, pinned RenkuOS checkout and hash PASS. Stage1 FAIL at tests/run002_native_mmio.cpp:181: -Werror=unused-variable for obsolete l3Regs. The preceding baseline BCS0 host fixtures passed. Later Stage1 tests were not run. Stages2–6 skipped.
- Artifact 17803977431, 2,579 bytes, SHA-256 cbd63365df22d45dcd0f2464f14561ba134d87bf90f803cbd30a23d8ef1bb5d2.

## Run #86 — cache-policy fixture correction and test-model failure — 2026-12-25

- Source SHA d54bb2bd286db9fa3be76112d38f8d82aa2698fd, parent 24dbddfd67d8839c7ed8b04e561b140c3e7736c0; Actions Run #86 51674721371.
- Changed two test files: removed the unused MMIO pointer; the drift test now supplies the required all-engine quiesce callbacks; added ownership-loss-during-initialization quarantine coverage.
- Stage0 and pinned RenkuOS verification PASS. Stage1 passed the native MMIO fixture, NativeCachePolicy production open/live/close test, DmaSession cache-policy handoff, V4 provider acquire/release and registration fixtures. Synthetic VT-d transitions reported 233/233 passed; translated integration modes reported 18/18 passed for 3-only, 4-only and both-old4.
- Stage1 then failed in tests/run002-vtd-native/flow.cpp, where generic create_area() asserted !f.active even for the separate display snapshot area. The new NativeTranslatedDma::drop() correctly re-parks engines while the new VT-d root is active before restoring the predecessor. The fixture incorrectly treated display snapshot storage as DMA backing/SLPT storage. The failure was in host simulation, not physical hardware.
- Stages2–6 skipped. Artifact 17804502348, 6,154 bytes, SHA-256 5c684c7581f8ceb88ca6dca1304a5fff44cdaf82725da5e36b99b42b08bb4871.

## Run #87 — display snapshot lifetime model correction — 2026-12-25

- Source SHA aa18dda0dae8e80d64f9237e5a61e106eafa20ee, parent d54bb2bd286db9fa3be76112d38f8d82aa2698fd; Actions Run #87 51675314702.
- Only tests/run002-vtd-native/flow.cpp changed. The mock now tracks pictureLive independently, allows the short-lived display snapshot area when the translated root is active, and retains !f.active for DMA backing and SLPT allocations. Owner release asserts no display snapshot remains.
- Actions last observed: Stage0 PASS, pinned RenkuOS checkout IN_PROGRESS, Stage1–6 pending. No qualification result is yet claimed.


## Run #87 — display snapshot fixture fix; LostPark still fails — 2026-12-25

- Source SHA `aa18dda0dae8e80d64f9237e5a61e106eafa20ee`, parent `d54bb2bd286db9fa3be76112d38f8d82aa2698fd`; Actions Run #87 `51675314702`, job `159737322417`.
- Only `tests/run002-vtd-native/flow.cpp` changed. The test now independently tracks the display snapshot area and permits it while translated VT-d root is active, while keeping DMA payload and SLPT allocation inactive-only.
- Stage0 and pinned checkout/hash passed. The previous Cold and ChangedPicture cases now pass. LostPark case 4 remains FAIL; other provider cases passed and 233/233 synthetic VT-d transitions passed. Stage2–6 skipped.
- Artifact `17803563471`, 6,011 bytes, SHA-256 `073a1424bad321fef6da9cc353dd309fc0e77878f4704ca2cb04d59a6cdbc0ce`.

## Run #88 — deterministic RCS STOP timeout test model — 2026-12-25

- Source SHA `cf47eaf309f04ba4e8614f66b8596d96c4b53877`, parent `c7e69f437a5b840b24fc5b38a6c0eba5363f91d9`; Actions Run #88 `51676064838`, job `159739807275`.
- Only `tests/run002-vtd-native/flow.cpp` changed. The LostPark fixture was changed from writing `0x200` (which is IDLE, not STOP failure) to a controlled RCS non-idle response during the second park, after translated-root activation. The expected quarantine now includes pinned DMA/SLPT, display snapshot, display ownership and power ownership.
- Stage0 and pinned RenkuOS verification passed. Stage1 stopped at compile: `modelPost()` referenced `loseRcsStop` before the Fixture declaration; no Stage2–6.
- Artifact `17805047415`, 4,269 bytes, SHA-256 `6f00285df31bfe9c269ff88f60d3b1ed7798eb80b369e776d0af36068bbe4d2b`.

## Run #89 — fix test-model flag scope — 2026-12-25

- Source SHA `264ff8eedf031e9c8b5334e7d32badb4fe5db253`, parent `cf47eaf309f04ba4e8614f66b8596d96c4b53877`; Actions Run #89 `51676439658`, job `159741037091`.
- Only `tests/run002-vtd-native/flow.cpp` changed. The LostPark control flag is now a global fixture switch visible to `modelPost()`, reset per provider case and enabled only after successful translation activation.
- Stage0 and pinned checkout/hash passed. Synthetic predecessor and reservation tests preceding the contract passed. Stage1 then failed at `tests/run002_bcs0_contract.py:382`: the static check expected `!fCacheParkAttempted`, while production's equivalent early-return guard uses `|| fCacheParkAttempted) return false;`. Stages2–6 skipped.
- Artifact `17803764140`, 6,879 bytes, SHA-256 `774ea317f664766c15e23ab9c36f32645e25b19852b463088ad9c953bc8fe206`.

## Run #90 — Stage1–3 PASS, Stage4 native build IN_PROGRESS — 2026-12-25

- Source SHA `7705ae5edef52e1c8caeb76910c62c01b8a7d5bd`, parent `264ff8eedf031e9c8b5334e7d32badb4fe5db253`; Actions Run #90 `51676769046`, job `159742119425`.
- Changed only `tests/run002_bcs0_contract.py`: it now checks the production's actual early-return guard, `|| fCacheParkAttempted) return false;`.
- Stage0 PASS; pinned RenkuOS checkout and hash PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0 source/image staging PASS.
- Stage4 exact native Jam targets/minimum-anyboot was IN_PROGRESS at this journal checkpoint. Stage5 native output inventory/RC2 and Stage6 HPKG/EFI/ESP/ISO were still pending.
- No new ISO, hardware result, DMA transition, GPU submission, retirement or data verification is claimed yet.


## Run #91 — MMIO bounds/park hardening; native stage failure — 2026-12-25

- Source commit: 462b89dfaa2a551fc192591166d13354b45e08d7; parent bcaac320afef0427f75522dee128fffbee01b2d4.
- Files: NativeEnginePark.cpp/.h; NativeForcewake.cpp/.h; new NativeMmioPage.h; run-bcs0-host-tests.sh; new tests/run002_native_engine_park.cpp; extended tests/run002_native_mmio.cpp.
- Stage0–3 PASS, Stage1 host qualification PASS including production NativeEnginePark and NativeForcewake paths and existing NativeCachePolicy table/rollback/handoff fixtures.
- Stage4 FAIL: source staging omitted NativeMmioPage.h, causing NativeForcewake.cpp fatal include-not-found. Later missing-object linker errors cascaded from that compile failure. Stage5–6 skipped; no Run91 ISO.
- Diagnostics artifact 17840788974; ZIP SHA-256 d6c0d21ed349c51634e8f93ef7deed4b4649b70ecabed6087c58e2cfebb2ea12.
- Run91 did not change RC2, pinned RenkuOS source, workflow or physical hardware. No physical GPU execution occurred.


## Run #92 — header staging correction; qualification active — 2026-12-25

- Staging correction commit: d21536d3e067db588e43c2033e6e4b57cb590930; parent 462b89dfaa2a551fc192591166d13354b45e08d7.
- Changed only experiments/run002/boot/stage-source-bcs0.sh: NativeMmioPage.h added to the existing BCS0 kernel_files staging manifest.
- Actions Run #92: 51767905819; source SHA d21536d3e067db588e43c2033e6e4b57cb590930; Stage0–3 PASS, Stage1 host suite PASS, Stage2 CP35 replay PASS, Stage3 BCS0 staging PASS; Stage4 native Jam/minimum-anyboot IN_PROGRESS at the last check; Stage5–6 pending.
- No Run92 ISO, artifact hash, native target inventory or physical acceptance is claimed until the Actions run completes.


## Run #90 final resolution — 2026-12-25

Run #90 Actions 51676769046 finished SUCCESS, all Stages 0–6 PASS. ISO SHA-256 b7f2241fd3515123e332d9f27d09befbe16dc9331c56b67f69bfb35c782e30cf (artifact 17805521661). Diagnostics artifact 17804499110, ZIP SHA-256 652765f12eeef604c106272627ba33081650aab9f1e8fc140e26c78ae3f61132. The earlier IN_PROGRESS observations in this journal are historical snapshots; this final resolution supersedes them.


## Run #91 root-cause closure — 2026-12-25

Run #91 / Actions 51767196474, source 462b89dfaa2a551fc192591166d13354b45e08d7, passed Stages0–3 and Stage1 host tests; Stage4 failed at NativeForcewake.cpp:9 because the new NativeMmioPage.h was absent from experiments/run002/boot/stage-source-bcs0.sh kernel_files list. Subsequent linker missing-object diagnostics were downstream effects. Diagnostics artifact 17840788974; ZIP SHA-256 d6c0d21ed349c51634e8f93ef7deed4b4649b70ecabed6087c58e2cfebb2ea12.

The corrective staging commit d21536d3e067db588e43c2033e6e4b57cb590930 adds NativeMmioPage.h to the existing disposable-source copy manifest. It changed only experiments/run002/boot/stage-source-bcs0.sh. Run #92 then passed Stage3 and built all native targets at Stage4.


Run #92 — FINAL SUCCESS, all offline stages 0–6 PASS.

- Actions Run: 51767905819; job: 160038111120; URL: https://github.com/Cadiocto/Haiku-GPU/actions/runs/51767905819
- Build source SHA: d21536d3e067db588e43c2033e6e4b57cb590930; parent: 462b89dfaa2a551fc192591166d13354b45e08d7.
- Pinned RenkuOS source SHA: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.
- Stage0 repository integrity PASS; pinned source verification PASS.
- Stage1 CP37-D BCS0 host suite PASS (exit 0, CXX_UBSAN PASS, Python regressions PASS); full-project host suite PASS.
- Stage2 CP35 immutable baseline replay PASS.
- Stage3 BCS0 source/image staging PASS, including staging NativeMmioPage.h.
- Stage4 native Jam targets and minimum-anyboot PASS.
- Stage5 native inventory/RC2 PASS: 9/9 native ELF64 x86-64 targets; RC2 baseline 3/3 matched; RC2 accelerants 2/2 identical; native BCS0 stack audit PASS.
- Stack evidence: n150_offscreen_review functions=425, max fixed frame=2,824 bytes, estimated direct in-module probe chain=3,080 bytes, kernel usable stack=16,384 bytes, reserve=4,096 bytes. Imported functions, syscall callers and interrupt stack are excluded from this measurement.
- Stage6 static HPKG PASS; STOCK_KERNEL_DRIVER_IN_HPKG=ABSENT; APP_SERVER=PRESERVED; EFI/ESP PASS; compiled loader matches BOOTX64.EFI; Live ISO generation PASS.
- EFI loader SHA-256: 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19.

ISO: RenkuOS-N150-BCS0-Live-92.iso; size=323,813,376 bytes; SHA-256=f88b6f422a0cca7d704de8b348f6e80aeef15b8dd0df529ecb613dbd61518c24.
ISO artifact ID=17841927126; artifact ZIP SHA-256=366c2b911d20f7c073fe471f971e25d044791ac34eba8a8569659717ede914fd.
Diagnostics artifact ID=17841803949; diagnostics ZIP SHA-256=4b794a77b7cc148548588215d651feff200022175ece4b9dc2d9a399dbac616c.
Both ZIP digests were independently recomputed from downloaded archives and matched GitHub artifact digests. The ISO was extracted from the downloaded ZIP; its actual SHA-256 and 323,813,376-byte length matched the embedded SHA file and the artifact manifest.

Mandatory limit: ISO_BOOT=NOT_RUN; QEMU_OVMF=NOT_RUN; PHYSICAL_GPU=NOT_RUN; HARDWARE_ACCEPTANCE=NOT_CLAIMED. ISO is generated for separate Project Owner hardware review. This run proves offline BCS0 build/package/image qualification only.



---

## Owner physical Run #92 — evidence record · 2026-12-25

- Private evidence: owner-supplied KDL photograph; original photo, readable copy, proof files and diagnostic ZIPs remain in the private MASTER HANDOFF ZIP. No photo or raw dump is published to GitHub.
- Visible fault: `SMAP violation user-mapped address ... touched from kernel ...`; exception `0xe`, error code `0x1`; thread `app_server`, CPU 2.
- Visible call chain: `n150_display_owner::picture` → `n150_platform_46d4_contract::park` → `NativeTranslatedDma::parkForCachePolicy` → `NativeCachePolicy::quiesce` → `NativeCachePolicy::open` → `NativeCopySession::start` → `launch` → candidate `device_open`.
- ELF proof: diagnostics #84/#90 match 2/8 stack frames, #92 matches 8/8; five `n150_offscreen_review` frames share bias `0x8076b000`. At `picture+0xeb`, instruction `mov (%rcx),%ecx` reads `src[i]`; the destination write follows at `0xee5`; the compare branch reads at `0xf00`. This is strong #92 module attribution, not proof of ISO/USB hash.
- Source path: `N150Panel.inc` uses `map_physical_memory(..., B_ANY_KERNEL_ADDRESS | B_WRITE_COMBINING_MEMORY, B_READ_AREA | B_WRITE_AREA, ...)`; the app clone uses `vm_clone_area(..., B_READ_AREA | B_WRITE_AREA, ..., info->panel_area, true)`. `DisplayPublisher.inc` passes `panel_area` to attach; `NativeDisplayOwner.cpp` stores it as `sArea`; `picture()` obtains `area_info.address` and directly dereferences it.
- Pinned RenkuOS source `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`: `vm.cpp::fix_protection()` adds kernel permissions without clearing the supplied user permissions; x86-64 `PutPageTableEntryInTable()` sets `X86_64_PTE_USER` for `B_USER_PROTECTION`; `arch_int.cpp` diagnoses a present kernel page fault with SMAP on and AC clear. For fully wired device-cache areas, `vm_clone_area()` propagates the source memory type to the clone. This is a strong source-level explanation, not a captured live PTE.
- Ordering: `Platform46d4::park()` calls `picture(..., false)` before `sEngines.begin()`; `NativeCachePolicy::quiesce()` invokes park before cache-table snapshot/programming. The stack is still inside `NativeCachePolicy::open()`; table snapshot/programming is not shown to have been reached. The normal paired `verifyOperation()` / BCS submit occurs after successful session start; the photograph does not establish a submit or completion.
- Run #92 state: automatic exercise path entered; SMAP panic in initial picture snapshot / quiesce. BCS submit/result, DMA final state, cleanup, restoration, retirement, final comparison and quarantine are UNKNOWN / NOT ESTABLISHED. Do not infer them from Run #66.
- Confidence: binary identity high (8/8); failing instruction direct; mapping-permission explanation high-confidence source correlation; live PTE, CR2, precise mapping base, runtime area lifetime, written-USB digest and post-panic hardware state are unobserved.

### Physical history (only preserved evidence; do not infer missing fields)

| Attempt | Owner evidence | Established result | Missing / limit |
|---|---|---|---|
| R17 | Historical report | Hardware acceptance FAILED | Do not repeat |
| #19 | Historical report | Double Fault in `probe()`; distinct kernel-stack issue | Not the Run #92 SMAP fault; do not repeat |
| #30 | Owner photos/report | Desktop reached; candidate execution NOT_RUN; blocker_code 6 | Desktop does not prove acceleration |
| #31 | Owner report in journals | Automatic route reached candidate exercise; `-2147483633`; journal points at prior EFI inventory / prior-root reservation | No accepted DMA/submit/data result |
| #63 | Owner photo report | `LARGE_PAGE_UNSUPPORTED/prior_tree_decode/-2147483632`; cleanup 0; DMA NOT_STARTED; GPU submission NONE; verification NONE | No GPU command |
| #66 | Owner photo report | `MEMORY_POLICY_REJECTED/acquire_policy/-2147483633`; cleanup 0; DMA NOT_STARTED; GPU submission NONE; verification NONE; prior/selected AW=2 | No raw MOCS/PAT/L3CC; inner cause unknown |
| #84 | Owner report in delivery/architecture journals, associated with #84 qualification | 8086:46D4/subsystem 1E50:8039; DMAR 2 DRHD + 1 RMRR, AW39; BAR maps and owner held; stable MOCS3 samples `0x31`; PAT0–3 all `0x03`; L3CC pair `0x00170013`; `MEMORY_POLICY_REJECTED/acquire_policy/-2147483633`; cleanup 0; DMA NOT_STARTED; submission NONE; verification NONE | Full V4 `reason/item` and written-USB hash absent |
| #85–#89 | CI/host/model | Table lifecycle source and synthetic tests evolved; attempts failed in test/harness/static checks | No additional physical result is preserved |
| #90 | #90 ISO artifact/source | Offline stages 0–6 passed | No owner physical attempt proven by reviewed materials |
| #91 | Failed source run | Stage4 failed: `NativeMmioPage.h` omitted from disposable staging; no ISO | No physical attempt |
| #92 | Owner KDL photograph | SMAP panic; 8/8 stack compatibility with #92 ELF set | No written-USB hash or final hardware report; DMA/submit/cleanup/restore unknown |

### Run #84 cache-policy evidence and #85–#90 changes

Run #84's stable live samples differ from the Gen12 i915 reference profile recorded in the architecture assessment: i915 source profile uses MOCS3 `0x05`, PAT `[3,1,2,0,3,3,3,3]`, and L3CC pair1 `0x00100030`; the owner photo showed MOCS3 `0x31`, PAT0–3 `0x03`, L3CC pair `0x00170013`. The available record does not preserve the full V4 reason/item, so MOCS3 mismatch is a strong candidate based on the original predicate order, not a proven enum/reason. Host mocks model many rejection cases (owner/epoch/BAR, VM descriptors, map failure/null mapping, mismatches, instability, no common PAT, post-sample owner loss and cleanup quarantine); they are not physical observations. Run #85 added a 64-MOCS/8-PAT/32-L3CC snapshot/program/readback/restore lifecycle and all-engine park under owner/forcewake; production-path host evidence passed later in Run #90 Stage1. No physical table initialization is proven by Run #92: the stack reaches picture during quiesce before table snapshot/programming.

### The one next task (not executed in this handoff)

Build a host-side production-path regression for the panel-area permission split before proposing a driver edit.

Inspect `N150Panel.inc`, `DisplayPublisher.inc`, `NativeDisplayOwner.cpp/.h`, `NativeScanout.cpp/.h`, `DisplayOwnerState.h`, and pinned RenkuOS `vm.cpp`, `X86PagingMethod64Bit.cpp`, `X86VMTranslationMap64Bit.cpp`, `arch_int.cpp`. Prove a supervisor-only kernel reader mapping and legal app_server shared view of the same physical framebuffer, identical WC memory type, exact 4800×1920 bounds/alignment, both picture(false) and picture(true), stable backing/lifetime, lease/revocation and quarantine on partial failure. Stop before a patch if pinned VM semantics cannot preserve the required alias/cache/lifetime contract, if the fixture does not exercise the production mapping boundary, or if any proposed change disables SMAP, drops a snapshot/compare, weakens VT-d/DMA/retirement/restore/quarantine. Any future hardware attempt needs a new one-image Owner authorization and verified ISO hash.

