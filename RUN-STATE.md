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

Владелец уже испытал №101. [Факты одной загрузки и следующий шаг](experiments/run002/evidence/TL09-OWNER101.md). Ядро сообщило no_context при inventory=60928 и eligible=0. До GPU команд не дошло. Физический повтор №101 не требуется. На a9766200 разработка исправления TL09 ещё не зафиксирована.

Продолжить с текущего HEAD. Начать с проверки адресации GGTT по scanout и парного теста выдачи при одинаковых ненулевых PTE с разными правами. Реализовать действительный путь от ядра до BCS0 и восстановления, затем квалифицировать новый Live. Модель Full и NonPresent на №101 уже сопоставлена с журналом. Оригиналы доступны в закрытом комплекте TL09.

## 2026-12-26 19:57 +05 · RUN002 CP37-D · TL08 · Live №101, передача на независимую проверку

Сборка 3192bac85c7ad7d50d2d746018a8ce70ced4dcfd, Actions 51962375985, 16/16. ISO 323 813 376 байт, SHA-256 91bc346a4119a75105092686c5cd7bb9b41913a1c5e02a8695c799f1ccd47572. Проведены модель, нативная сборка и статическая проверка. №97 и №98 запрещены. №101 HOLD до независимого решения TL и владельца. Реальное исполнение BCS0 на N150 остаётся открытым.

## 2026-12-26 19:48 +05 · RUN002 CP37-D · TL08 · №101 на нативном этапе

GitHub 3192bac85c7ad7d50d2d746018a8ce70ced4dcfd, дерево d72df1d5cbff8238112157b141786a35efd1a7bf, 596/596. Actions 51962375985 прошёл Stage 0–3. Продолжается Stage 4. Образы и аппаратные запуски HOLD.

## 2026-12-26 19:38 +05 · RUN002 CP37-D · TL08 · Actions №100, вывод оценки стека

В tests/run002-panel/run.sh фильтр шести строк теперь дочитывает всю таблицу. Все проверки защиты и pipefail сохранены. Изменён только вывод теста. Следующий запуск после завершённого №100. Допуск HOLD.

## 2026-12-26 19:36 +05 · RUN002 CP37-D · TL08 · Actions №99, корректировка хостового теста

Сборка f59a6e69d10773e72c0420e944745f2f5bd94158 остановилась на Stage 1. В отрицательных примерах 17 и 23 добавлен явный тип пустых структур. Код Live и проверки результата сохранены. Следом повтор обеих серий и одна сборка. Запуск на Chuwi HOLD.

## 2026-12-26 19:33 +05 · RUN002 CP37-D · TL08 · Офлайн-квалификация завершена, сборка Live

GitHub 49e0f57bce535dd6a97e544e5e6457b7cfc19bcf поверх 4d9350b781efa316940f5a275fb7eee8888222d6 и df00440d3525e909260b3320ba65e92b313f8a76. Сверены 595/595 файлов. Обе серии host прошли. Следом один CP37-D BCS0 Offline Pipeline и проверка обоих артефактов. Все образы HOLD до отдельного решения.

## 2026-12-26 19:30 +05 · RUN002 CP37-D · TL08 · Владение, ожидания и подтверждение результата

Объединил наблюдения времени GT, Media, Engine Park и VT-d. Добавил сверку окна выдачи, границы Busy и обязательное подтверждение семи позиций ядром. №97 и №98 HOLD. Следом завершаю обе хостовые серии и проверку анализаторов.

## 2026-12-26 19:17 +05 · RUN002 CP37-D · TL08 · Восстановление и воспроизведение

№97 и №98 остаются на HOLD. SHA-256 ISO №98 b83cdde6d482243ab3bfe26c02e7a400fd36100aba2cdd953f3fc995e6f5fb6b. Ветка fix/intel-extreme-n150, GitHub df00440d3525e909260b3320ba65e92b313f8a76. Начата интеграция ggtt-gate/v3. Следом проверка владения, времени, квитанции ядра и хостовая квалификация.

## 2026-12-26 17:59 +05 · TL07 · Live №98 собран, передан на независимую приёмку

[GitHub Actions №98](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51949677542) · [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51949677542/artifacts/17913610213) · [Доказательства](experiments/run002/evidence/TL07-98-REVIEW/README.md). Исходники 53140a5fb808de7fefd1b05a94935b351f4ae0fa. ISO 323 813 376 байт, SHA-256 b83cdde6d482243ab3bfe26c02e7a400fd36100aba2cdd953f3fc995e6f5fb6b. Сборка и статическая проверка прошли. До независимого решения TL и владельца HARDWARE HOLD. №97 не загружать.

## 2026-12-26 17:49 +05 · TL07 · Исходники опубликованы, сборка №98

Рабочая ветка обновлена до 53140a5fb808de7fefd1b05a94935b351f4ae0fa обычным продвижением поверх cce01f8083634df8914269b01ea018ee36269603. GitHub Actions 51949677542, попытка 1. Аппаратный допуск закрыт.

## 2026-12-26 17:44 +05 · TL07 · Офлайн-квалификация завершена, ожидается нативный Live

После исправлений обе полные проверки прошли. Точные сравнения времени, привязка SID и проверка одного результата пары вошли в штатный набор. Прежний №97 остаётся на HOLD. Ни одного аппаратного наблюдения TL07 пока нет.

## 2026-12-26 17:41 +05 · TL07 · Регрессия размера CopyJob устранена

Время последнего наблюдения становится временем доказательства только после retire. Восстановлен прежний размер CopyJob 17 392 байта. Проверены обе версии probe и их отчёты. Запущена повторная квалификация перед публикацией. Оборудование не использовалось.

## 2026-12-26 17:36 +05 · TL07 · Контроль таймера, SID и возврата GGTT

В код интегрированы непрерывный отсчёт 90 мс, проверка SID до профиля, запрет повторной попытки и подтверждение одной отправки с проверенным возвратом семи позиций. На модели пройдены все 119 расположений. Следующий этап — полная офлайн-квалификация. Физический запуск HOLD.

## 2026-12-26 17:31 +05 · TL07 · Решение TL по №97 и проверка начального исправления

№97 остаётся на HOLD. Стенд TL принял выделение GGTT, фактическое исполнение на Chuwi неизвестно. Воспроизведены нарушения монотонности при старте и первом опросе. Идёт доработка времени, SID и проверки отчётов. Аппаратных запусков нет.

## 2026-12-26 16:51 +05 · TL06 · Live №97 проверен по двум артефактам

Сборка №97 от 26.12.2026, исходники GitHub `aa4108ab9a170df04b6eb9378e0d0283e008e738`. ISO 323813376 байт, SHA-256 `55cfa9764b2bafb823a2c36bbca8d3ac60fd43e6e97b7d63d6d739beb59f6117`. Статика пройдена. Запуск на Chuwi и приёмка HOLD до решения TL и владельца. На устройстве не проверены выдача VA, BCS0, сохранение кадра и возврат. Повтор №93–96 исключён.

## 2026-12-26 16:30 +05 · TL06 · BCS0 на точном выделении ядра

Кандидат к последовательной сборке. Офлайн-проверки пройдены. На Chuwi доступность адресов и работа BCS0 остаются неизвестными. Повтор №93–96 исключён. HOLD до решения TL и владельца.

## 2026-12-26 16:30 +05 · TL06 · Единая сессия EARLY, RUN002 и ROUTE

Устранено объединение разных попыток в отчёте. Ограничения на аппаратные действия остаются. В модели подтверждены новые журналы, испытание Live ожидает решения TL и владельца.

## 2026-12-26 16:29 +05 · TL06 · Передача EFI и реестр GGTT ядра

EBS и владение адресами разделены. Ядро выдаёт точную маску на один запрос. Оценка по хосту, реальное пространство Chuwi неизвестно. Нужна проверка интеграции и нового образа. HOLD.

## 2026-12-26 16:26 +05 · TL06 · Стек, проверка загрузчика и состава образа

Модель стека прошла 10 групп тестов. На №96 подтверждены 4648 байт до decodeLayout и 2536 до discover. Аппаратный допуск HOLD.

## 2026-12-26 16:25 +05 · TL06 · Состав Live и зависимости

Изменения минимального Live проверены на закреплённых входах 1bc93cc8 и отрицательных моделях. Образ ещё не собран. Физический статус HOLD.

## 2026-12-26 16:12 +05 · TL06 · Передача A2 и воспроизведение

№96 заблокирован до DMA. Начато разделение владения экраном, допуска к странице таблицы и выдачи адресов в ядре. Аппаратный статус HOLD.

## 2026-12-26 · TL06 · оба эпизода №96 завершены до отправки

[Результат владельца](experiments/run002/evidence/TL06-OWNER96.md) — два эпизода одного накопленного журнала, оба BLOCKED, plan_ggtt, 8/8 без плана в каждом, GPU NONE, DMA NOT_STARTED, очистка OK. База 675953dfe453373b2110ca389376147b10003baa. Новый приоритет — выделение GGTT с подтверждённым владельцем. №93–96 не повторять. Остальные аппаратные этапы ожидают допуска.

Сверены 11 файлов на диске. Исправить завершение опроса ROUTE по старой загрузке и недостающие зависимости Live. USB/FAT требуют отдельного разбора. Нет доказательства их причинной связи с отказом GGTT.

## 2026-12-26 · TL05 · Восстановление теста probe из ZIP

Исходники №96 и результаты CI не менялись. При воспроизведении из ZIP на Linux все деревья Git совпали. В прогонах BCS0 с пустой историей команда git archive не нашла 43a09ab (rc=1). Добавлен шаг импорта закреплённого probe-base.pack с контролем дерева. Объект есть в исходном комплекте TL05. Предыдущий коммит передачи `43594c2bf71ed6e5a54fb11db271b249472d39b9`. Проверка ISO остаётся статической, физический статус HOLD.

## 2026-12-26 · TL05 · Передача №96 на независимую проверку

[Комплект TL05-96-REVIEW](experiments/run002/evidence/TL05-96-REVIEW/README-RU.md) сопровождает [Live №96](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903838073). Исходники сборки `e428e7bd85db639e1ae90601aee507802553a08b`, журналы после проверки `72e49eddbad484477c6b735e946174b0bc09dc40`. ISO 323813376 байт, SHA-256 `97efe2319a6b684cd7614e022d782a9fd9e81410048fb8c7c7537030f4e4fa7a`. Загрузка HOLD до решения TL и владельца.

Ветка дополнена только журналами и доказательствами, сборка не менялась. После проверки 609/609 файлов исходного локального архива прервалась связь с хостом до передачи. Для скачивания через ZIP GitHub восстановлены проверенные патчи, результаты и опись файлов. Воспроизведение трёх разностей по данным GitHub совпало с целевыми файлами на всех 7 + 50 + 5 путях. Полный вывод CI доступен в [диагностике](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903813028). Упомянутые в предыдущей записи каталоги replay/ и logs/ относятся к исходному локальному архиву. Порядок проверки варианта GitHub приведён в комплекте.

## 2026-12-26 14:21 UTC+5 · TL05 · Live №96 собран, проверен без загрузки

[GitHub Actions №96](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563), запуск 51925663563, попытка 1, прошли 16/16 шагов. Сборка `e428e7bd85db639e1ae90601aee507802553a08b` на дереве `c8ca61e291b6e76e63fc15d0dd22bda0f7df44ea`. ISO 323813376 байт, SHA-256 `97efe2319a6b684cd7614e022d782a9fd9e81410048fb8c7c7537030f4e4fa7a`. Собран и проверен статически. Ожидается независимое ревью TL. Физический запуск, установка и повтор №93–95 не выполнялись. Аппаратный статус HOLD до решения TL и владельца.

## 2026-12-26 14:04 UTC+5 · TL05 · Кандидат к сборке после проверки на Linux

GitHub b0ac84c2c264927405e57c3b72e6a59cd17d443c соответствует эталону TL05. Изменения драйвера прошли локальный прогон. Нативный ISO и поведение N150 ещё не проверены. Установка и загрузка HOLD.

## 2026-12-26 13:57 UTC+5 · TL05 · Владение GGTT и границы перехода VT-d

Реализован одноразовый выбор до восьми 2-МиБ окон под общей арендой PCI, экрана и VM. Сохраняются рабочие RC2, GOP, поворот, SMAP и VT-d. Текущий статус — проверка на хосте, допуск на загрузку отсутствует.

## 2026-12-26 · RUN002 / CP37-D · TL05 · №95 BLOCKED до submit

Одна Live-проба завершена. GOP 0/0, SMAP включён, picture=equal, cleanup OK. В единственном окне GGTT 0 нулевых слов из 512, metadata=281, plan_ggtt/no_context. DMA NOT_STARTED, GPU NONE, submitted=0, verified=0. Повтор №93–95 не требуется. Далее выбор одного доказанно доступного окна на уровне владельца. Тестовая модель пока не подключена к драйверу. См. experiments/run002/evidence/TL05-OWNER95.md.

---

## 2026-12-26 · RUN002 / CP37-D · TL04 · Live №95 · сборка и статическая проверка завершены · ожидание TL

[CP37-D BCS0 Offline Pipeline №95](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51916233674), run 51916233674, попытка 1, 16/16. Исходники 662dacad8348ce8064dae0e5d09394bf2507798e, дерево 2b91d91332f53144f14bc23208dee8d115349919. Один Live 323813376 байт, SHA-256 `3230d967a02dab2aebfe63fd0489b3618b4c9ec0b2174c256e25ef3b0b534f46`. Журнальный коммит только фиксирует результат. Образ не загружался. №93 и №94 не использовать. Нужна независимая приёмка TL до решения о физическом запуске №95. Причина №93 UNKNOWN, аппаратная пара Copy и Fill не проверена.

## 2026-12-26 · RUN002 / CP37-D · TL04 · Ссылки отчётов и квалификация кандидата

Кандидат TL04 подготовлен для одного штатного запуска CP37-D. Исправлен ложный успех при потере ссылки на отчёт, сохранены 39 штатных трасс и отдельная проверка 8 новых. Локальные BCS0 Host, Full Host, CP35, GOP и VT-d пройдены. Физическая причина №93 UNKNOWN. №93 и №94 не загружать. Новый Live требует отдельной приёмки TL.

## 2026-12-26 · RUN002 / CP37-D · TL04 · Неполная установка и возврат GGTT

Семь фактических слов сверяются с состоянием подтверждённых записей на каждом этапе, включая частичный возврат, инвалидацию и конечную выборку. Потеря подтверждения записи блокирует дальнейшее использование. Linux host 252/252 по двум непоследовательным планам. Нативный кандидат пока не выпущен. №93 UNKNOWN, №93 и №94 HOLD.

## 2026-12-26 · RUN002 / CP37-D · TL04 · Срок отправки и сквозные отказы

Локальный Linux host. Повторены 27/27 сумм задания, контроль №94 и три патча TL04. На модели закрыты выход за 90 000 мкс внутри последней защиты LOAD и опоздание сверки экрана. Включены восемь независимых сквозных отказов. №93 UNKNOWN, №93 и №94 HOLD, аппаратных выводов нет. Далее проверка частичного возврата GGTT и ссылок отчётов.

## 2026-12-26 · RUN002 / CP37-D · TL03 Live №94 HOLD · TL04 локальный патч

№94 прошёл проверку артефактов. Аппаратный допуск не выдан из-за воспроизводимой потери контроля над адресами GGTT в модели после prepare. №93 и №94 не загружать. Физическая причина блокировки №93 по-прежнему UNKNOWN. Аппаратная отправка BCS0 на Chuwi не подтверждена.

Исправление TL04 проверяет семь фактических PTE под действующей защитой владельца. Контроль после prepare на старом коде дал 4 слова дескрипторов и 1 LOAD, на патче 0 и 0. Пройдены 168 сценариев нижней модели, отдельно 5 сквозных сценариев карантина. Нового нативного образа с этим патчем нет. Следующий шаг — интеграция Coding Agent, проверка времени и возврата ссылок, затем один кандидат CP37-D и отдельная приёмка TL.

Восстановление по публичной базе 2244d600d69e97bd53c2309920ec3325c7e68759 с проверкой нового HEAD. Патчи TL04 из одного архива применяются один раз. После интеграции сверь текущий RUN-LOG.md.

---

## 2026-12-26 · RUN002 / CP37-D · TL03 · Live №94 · сборка и статическая проверка завершены

[CP37-D №94](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51908062022), попытка 1, успешно 16/16 шагов. Сборочный коммит a5c501525cbfb943715f1b827cc4ddc75462c107. ISO 323813376 байт, SHA-256 4aff349d043b3aaa222a45dd0b2bda451d687b07f44b0d9f3eae8784521edbe1. Ожидается независимое решение Technical Team Lead по этому образу. №93 повторно не загружать. Физическая причина его блокировки UNKNOWN. На Chuwi выполнение Copy + Fill ещё не подтверждено.

---

## 2026-12-26 · RUN002 / CP37-D · TL03 · Подготовка BCS0, итог ядра и поздний сбор

Кандидат TL03 собран в исходниках на базе GitHub 7d0ce217fb1d7a3871bbbcc9d4c9584715448bc8 (индекс после b2fc1bbf3fe5466337cda2479f191b3a4a6f5bfe с решением TL и owner evidence). Воспроизведены и исправлены ошибки доступа GGTT и потери диагностики. Подтверждён один LOAD на успешной модели. Для Chuwi причина №93 остаётся UNKNOWN, физическое выполнение пары не доказано. Далее единый CP37-D через push, без загрузки устройства.

---

## 2026-12-26 · RUN002 / CP37-D · TL03 · Проверка индекса GGTT и воспроизведение №93

Воспроизведены и ранний INVALID, и неоднозначный BLOCKED до отправки. Применён точный TL03-index.patch, исключена промежуточная адресация вне узкого отображения PTE. Физическая причина №93 остаётся UNKNOWN. Следующий шаг — сохранить отказ подготовки до очистки и дождаться терминальной записи без повторной команды.

---

## 2026-12-26 · TL02 · №93 загружен, Copy + Fill заблокирован до отправки · TL03

[Итог аппаратной попытки и поздний отчёт](experiments/run002/evidence/CP37D-RUN93-OWNER.md). SMAP включён, GOP 0/0, picture=equal. Поздний результат BLOCKED за 8,009491 с, startup=0, cleanup=OK. Отправка отсутствует, DMA не переключалась. V4 reason=none. Общий код MEMORY_POLICY_REJECTED скрывает точное место отказа. Следующий шаг — подготовка задания, GGTT и исправление автосбора. Допуск №93 использован.

## 2026-12-26 · TL02 · Принят образ №93 для одной диагностической загрузки владельцем

[Actions №93, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426) · исходники `ea61158ef29da6b7bb40bfa09c5d893daecb6c65`. Допуск TL действует только для RenkuOS-N150-BCS0-Live.iso, 323813376 байт, SHA-256 `d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851`.

Сверено 518/518 файлов дерева `517d1e312fbc9d33916d3644bdc00833ee2fff82`. В следующем коммите `959e5c04ea3e5e847d45f1e138446ed77ea8e3f1` изменены только пять документов. Пересборка для текущего допуска не требуется.

На момент решения загрузок ISO, QEMU/OVMF и физических испытаний №93 нет. Проверка BCS0 может начаться до рабочего стола. Только отдельный Live USB на Chuwi MiniBook X N150 без установки, без изменения BIOS, SMAP и VT-d. Один запуск, остановка при первом сбое или неясном результате. Следующая точка — исходные RUN002, ROUTE при наличии и syslog либо фото первой ошибки от владельца. Отсутствие повторной паники №92, регистрация GOP, поворот, Copy, Fill и восстановление VT-d требуют проверки на ноутбуке. Подробности и критерии в RUN-LOG.md.

## 2026-12-26 · RUN002 / CP37-D · TL02 · BCS0 Live №93 собран, ожидается независимая проверка образа

[CP37-D BCS0 Offline Pipeline №93](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426), попытка 1, успешно. Источник сборки ea61158ef29da6b7bb40bfa09c5d893daecb6c65, дерево 517d1e312fbc9d33916d3644bdc00833ee2fff82. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17876818352) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17877296132) сверены с GitHub. RenkuOS-N150-BCS0-Live.iso, 323813376 байт. SHA-256 `d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851`.

105 контрольных сумм, ядро с GOP, 9/9 ELF, RC2, HPKG и ESP проверены на хосте. Документация после сборки отделена от исходного SHA. ISO_BOOT, QEMU_OVMF, PHYSICAL_GPU — NOT_RUN. Последний физический результат — SMAP PANIC №92. Не повторять №92. Следующий шаг — решение независимого TL по конкретному SHA-256 №93 и отдельный допуск владельца. Подробности в experiments/run002/evidence/TL02-BUILD.md.

---

## 2026-12-26 · RUN002 / CP37-D · TL02 · сверка поставленного ядра GOP

TL01 принят независимым TL на Linux. Владелец разрешил CI для незагруженного BCS0 Live. Принятое дерево 95b4452925c2ff3f639dd252ced07c2a29356f28 опубликовано в fix/intel-extreme-n150 как 869d535184e81ecf6489ce0f4d62f26ec1a3b074. В этом изменении добавлены контроль ядра в haiku.hpkg внутри ISO и диагностика post_vm и post_modules. Проверки хоста пройдены. Нативный результат ожидается. Последний физический результат #92 SMAP PANIC. Загрузка на Chuwi без отдельной приёмки конкретного SHA-256 закрыта.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 · возврат ссылок и итоговые регрессии

**На независимое ревью TL. Только Linux host.** Локальный родитель 621fc888bd02924404dd9c4773bea7a5af406c39. Контрольные точки ed4e6b4 и 9d918c8 входят в историю fix/intel-extreme-n150. Для восстановления взять REVISION и TREE из поставки и выполнить bash replay/check.sh в отдельной распаковке. В GitHub изменений от исполнителя нет.

Утрата подтверждения put_module при получении профиля или возврате аренды не допускает успешного итога. Девять новых отказов проверены. Оба хостовых набора, CP35 и маршрут вернули 0. [Детали и предел](experiments/run002/evidence/TL01-GOP.md). Неподтверждённое владение остаётся BLOCKED, неопределённое состояние после действий требует карантина. Нового физического результата нет. Публикация, CI и следующие этапы закрыты.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 TEAM + A1 · интеграция на Linux

Ветка fix/intel-extreme-n150. Удалённая точка 9d918c8958950957d04bda238fe0ca122ef23ce5, локальный родитель ed4e6b463593582c5c49a1f202eed85c6c331406 сохранён. Локальная интеграция консоли, владельцев, отчётов и стендов. Точный коммит определяется по первому добавлению [записи TL01](experiments/run002/evidence/TL01-GOP.md). Старые указания ниже относятся к своим датам.

BCS0 на хосте прошёл. В одном задании отдельные результаты Copy и Fill. Без доказательства поколения и диапазонов до снимка упражнение блокируется. При неизвестной публикации владелец и память остаются в карантине. Следующий контроль касается ошибок возврата ссылок. Ожидается независимое ревью. Публикация и все запуски на целевой платформе закрыты.

---

## 2026-12-26 · RUN002 / CP37-D · локальный кандидат после #92

**Ожидает независимого ревью. Аппаратный допуск закрыт.** Ветка `fix/intel-extreme-n150`, удалённая база `9d918c8958950957d04bda238fe0ca122ef23ce5`. Последний собранный код #92 — `d21536d3e067db588e43c2033e6e4b57cb590930`. После успешной CI на Chuwi зафиксирована SMAP PANIC. В этой точке изменён только локальный кандидат и его проверки. Старые разрешения на загрузку истекли.

Первичная область WC теперь запрашивает 0x10, приложение получает отдельный RW-клон. Первый отказ запрещает новую работу. Проверки через границы park и откат, BCS0 host, full host и CP35 завершились на Linux. **Остаётся блокировка** — штатный GOP допускает запись и клонирование, нет гарантированного исключения консоли. Защита отклоняет упражнение до записи таблиц и смены корня VT-d. #84 требует отдельной проверки MOCS3.

Восстановление из частного ZIP ревью через `bash replay/check.sh`. SHA локальной точки в `REVISION` пакета и в `git rev-parse HEAD` восстановленного дерева. [Проверки, ограничения и восстановление](experiments/run002/evidence/CP37D-SMAP-HOST-2026-12-26.md). Продолжать с проверки патча и протокола исключения записи. Публикация, сборки и аппаратура остаются закрыты.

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

## CURRENT PROJECT STATE — RUN #92 COMPLETE · 2026-12-25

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


The older Run #92 IN_PROGRESS block below is a timestamped interim observation and is superseded by this final successful completion record. Historical Run #85–#91 entries remain preserved.

---

## CURRENT EXECUTION CHECKPOINT — RUN #92 IN PROGRESS · 2026-12-25

Repository: Cadiocto/Haiku-GPU  
Branch: fix/intel-extreme-n150  
Current source SHA: d21536d3e067db588e43c2033e6e4b57cb590930  
Source fix commit: 462b89dfaa2a551fc192591166d13354b45e08d7  
Staging correction commit: d21536d3e067db588e43c2033e6e4b57cb590930  
Pinned RenkuOS source: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d

Run #90 (Actions 51676769046, source 7705ae5edef52e1c8caeb76910c62c01b8a7d5bd) is FINAL SUCCESS, all offline Stages 0–6 PASS. Its ISO SHA-256 is b7f2241fd3515123e332d9f27d09befbe16dc9331c56b67f69bfb35c782e30cf; ISO artifact 17805521661. Diagnostics artifact 17804499110, ZIP SHA-256 652765f12eeef604c106272627ba33081650aab9f1e8fc140e26c78ae3f61132. Run90 was offline BCS0-only qualification; ISO boot, QEMU/OVMF and physical GPU remain NOT_RUN.

Run #91 (Actions 51767196474, source 462b89dfaa2a551fc192591166d13354b45e08d7) passed Stage0–3 and Stage1 host qualification, then Stage4 failed because NativeMmioPage.h was absent from the disposable RenkuOS source staging list. The header was copied into the source module in the follow-up staging fix. Run91 diagnostics artifact 17840788974, ZIP SHA-256 d6c0d21ed349c51634e8f93ef7deed4b4649b70ecabed6087c58e2cfebb2ea12. Cascading linker missing-object errors are not separate root causes.

Run #92 / Actions 51767905819, source SHA d21536d3e067db588e43c2033e6e4b57cb590930, is IN_PROGRESS. Stage0 repository integrity PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0 source/image staging PASS; Stage4 native Jam/minimum-anyboot IN_PROGRESS; Stages5–6 pending. No Run92 native inventory, ISO or hardware outcome is claimed until the workflow finishes.

MMIO register-location correction: Intel i915 v6.16 defines FORCEWAKE_ACK_RENDER_GEN9=0xD84, VDBOX ACK at 0xD50+n*4 and VEBOX ACK at 0xD70+n*4. These are BAR page 0 (BAR+0x0000), not BAR+0xD000. BAR+0xD000 would be the wrong MMIO address. Production hardening now enforces 4-KiB bounds and BAR-page-to-DWORD index checks rather than relocating these accesses incorrectly.

Physical qualification remains Owner-controlled. Latest Owner physical blocker still reports MEMORY_POLICY_REJECTED/acquire_policy/-2147483633, cleanup 0, DMA NOT_STARTED, GPU_SUBMISSION NONE, verification NONE. No physical CHUWI test was performed by this executor. RC2 and pinned RenkuOS source remain immutable. Full 2D/display composition, RCS/3D, Mesa/Iris/OpenGL, VCS/VDBox decode, Media Kit, recovery/soak and full release remain unfinished.

---

## CURRENT PROJECT STATE — RUN #84 COMPLETE · 2026-12-25

Run #84 is a successful offline BCS0-only qualification. This closes the offline pipeline only; it does not claim that the ISO booted or that physical GPU acceleration was exercised.

- Repository: Cadiocto/Haiku-GPU
- Branch: fix/intel-extreme-n150
- Source SHA used by Run #84: 6791affc2d567e61c7f335d0e54d21e1857015cc
- Source parent: db3332eca6ebc00c7b1652f939bddc944a0387ee
- Previous documentation checkpoint / branch HEAD before this update: 3db14f653089e3f9c9793528746ad909d0c65a1e
- Pinned RenkuOS/Haiku source: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
- Actions Run #84: 51631553376; job 159591846793; workflow conclusion SUCCESS; job completed 2026-12-24 17:22:31 UTC.
- Workflow: https://github.com/Cadiocto/Haiku-GPU/actions/runs/51631553376

### Run #84 final stage matrix

| Stage | Result | Verified scope |
|---|---|---|
| Stage 0 | PASS | Repository integrity |
| Pinned RenkuOS checkout / hash | PASS | Exact pinned commit, clean worktree |
| Stage 1 | PASS | CP37-D BCS0 host suite and full-project host suite |
| Stage 2 | PASS | CP35 immutable baseline replay |
| Stage 3 | PASS | Disposable BCS0 source/image staging |
| Stage 4 | PASS | Native BCS0 Jam targets and minimum-anyboot |
| Stage 5 | PASS | Native output inventory and immutable RC2 qualification |
| Stage 6 | PASS | Static HPKG, EFI/ESP verification and Live ISO generation |
| Artifact uploads | PASS | ISO artifact and offline diagnostics artifact |

Stage timing from the Actions job:
- Stage 1: 17:10:17–17:11:10 UTC.
- Stage 2: 17:11:10–17:11:52 UTC.
- Stage 3: 17:11:52–17:11:53 UTC.
- Stage 4: 17:11:53–17:22:22 UTC.
- Stage 5: 17:22:22–17:22:23 UTC.
- Stage 6: 17:22:23–17:22:25 UTC.
- ISO artifact upload: 17:22:25–17:22:28 UTC.
- Diagnostics upload: 17:22:28–17:22:29 UTC.

### Native output and RC2 evidence

- Native ELF64 x86-64 targets: 9/9 PASS.
- RC2 immutable baseline: 3/3 matched.
- RC2 accelerant binaries: 2/2 identical.
- Native BCS0 stack audit: PASS.
- Probe fixed frame: 2,824 bytes; estimated direct in-module chain: 3,080 bytes; kernel usable stack: 16,384 bytes with 4,096-byte reserve. Audit scope excludes imported functions, syscall callers and interrupt stack.
- Static HPKG: PASS; stock kernel driver absent from the package; app_server preserved.
- EFI/ESP: PASS; EFI BOOTX64.EFI matches the compiled loader. Loader SHA-256: 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19.
- RC2 reference: Run 50750119798, artifact renku-n150-24; reference SHA256SUMS PASS and accelerant manifest 2/2 identical. RC2 itself was not modified.

### Generated ISO and artifacts

ISO filename: RenkuOS-N150-BCS0-Live-84.iso
ISO size: 323,813,376 bytes
ISO SHA-256: 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf

ISO artifact:
- Artifact ID: 17786348843
- Name: RenkuOS-N150-BCS0-Live-84
- ZIP SHA-256: 032cb5faa81b10e6e2038ef7f6abdd3f3a8e17db9227e4d575aec5b35974dd54
- Downloaded archive SHA-256 independently matched; SHA-256 of the ISO streamed from that archive independently matched the ISO digest above.

Diagnostics artifact:
- Artifact ID: 17787631200
- Name: CP37D-BCS0-offline-evidence-84
- ZIP SHA-256: a21be95b29b89d94c8d66f0220473502adb1b0e80f3895ffe7157827f08043e5
- Downloaded archive SHA-256 independently matched.

### Mandatory qualification limits

- ISO generated: YES.
- ISO boot: NOT_RUN.
- QEMU/OVMF: NOT_RUN.
- Physical CHUWI MiniBook X N150 GPU test: NOT_RUN.
- Hardware acceptance: NOT_CLAIMED.
- Hardware 2D acceleration: NOT_QUALIFIED.
- Hardware RCS/3D acceleration: NOT_QUALIFIED.
- Mesa/Iris/OpenGL hardware rendering: NOT_QUALIFIED.
- Hardware video decode / media decode: NOT_QUALIFIED.
- Full desktop composition and media stack: NOT_QUALIFIED.

Run #84 is strictly an offline BCS0-only build/package/ISO qualification. Nine valid native ELF outputs and two unchanged RC2 accelerants do not demonstrate that BCS0 has been exercised on the physical GPU, and do not demonstrate full 2D/3D or media functionality.

### Open physical blocker and Owner handoff

The last physical Owner evidence remains Run #66:
- first_failure=MEMORY_POLICY_REJECTED
- failure_stage=acquire_policy
- native_status=-2147483633
- cleanup_status=0
- dma_transition=NOT_STARTED
- gpu_submission=NONE
- verification=NONE
- outcome=BLOCKED

This blocker remains OPEN until a new Owner hardware report from ISO #84 is received and the exact V4 cache-policy refusal branch is identified. No cache-policy threshold, MOCS/PAT/L3CC acceptance rule or isolation rule may be weakened to make the report pass.

Next action belongs to the Project Owner: independently verify the ISO hash, boot ISO #84 on the CHUWI and return a read-only hardware report. The expected report includes the complete n150-report output and candidate-report V1/V2/V3/V4 output, particularly the V4 cache_policy_v4 record:
- reason, stage and item;
- valid_flags and native_status;
- map_mocs_pat_status and map_l3cc_status;
- owner_state and sample_stability;
- selected_pat and VM MOCS/PAT and L3CC states;
- both MOCS3 samples, all PAT sample words and both L3CC pair samples;
- cleanup_status and cleanup_first_error;
- candidate_execution and exact first failure/stage.

Also retain device identity (8086:46D4 / subsystem 1E50:8039), DMAR/DRHD/RMRR/address-width evidence, EFI inventory, boot result, kernel logs and whether the desktop was reached. The diagnostics are read-only; do not infer submission or DMA from a successful probe. No physical test was run by this executor.

After the Owner report, classify the actual V4 refusal before proposing a narrowly scoped M0 fix. Any future DMA transition or GPU submission requires separate explicit Owner approval. Then continue M0/M1 physical BCS0 qualification, full 2D and display composition, RCS/3D, Mesa/Iris/OpenGL, VCS/VDBox hardware decode, Media Kit integration, recovery/soak and full release work. The current pipeline and ISO remain BCS0-only.

Documentation-only checkpoint: the next commit must modify only the nine requested Markdown files. Do not modify source files, workflow files, RC2, generated ISO or artifact contents.

## CURRENT EXECUTION STATE — 2026-12-24 17:13 UTC · Run #84

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Candidate source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; parent db3332eca6ebc00c7b1652f939bddc944a0387ee. Branch HEAD currently includes documentation-only continuation commit 800bd8b552073345eeafb4aa900921d09d878e70; Run84 checks exact source SHA 6791aff.
- Run #84 / Actions 51631553376, job 159591846793: Stage0 repository integrity PASS; pinned RenkuOS checkout PASS; pinned SHA verification PASS; Stage1 CP37-D BCS0 host suite PASS; full-project host suite PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0 disposable source/image staging PASS; Stage4 native Jam targets/minimum-anyboot IN_PROGRESS at 17:13 UTC; Stage5–6 pending.
- Stage1 finished 17:11:10 UTC; Stage2 finished 17:11:52; Stage3 finished 17:11:53; Stage4 started 17:11:53. The latest Actions job response still reports Stage4 active with no conclusion; the log endpoint does not expose a partial native log while the job remains active.
- Run #83 / Actions 51630512626, source 4426dbf1bbf714d4759313f10dc643ef0dc46edf: Stage0–3 PASS, including BCS0 host and full-project host suites, CP35 replay and source staging. Stage4 failed on duplicate V4 release callback declarations in Run002ReportDriver.cpp; Stage5–6 skipped.
- Run83 artifact #17786807458, 75,839 bytes; SHA-256 57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936. Downloaded ZIP SHA-256 independently matched; status files confirm BCS0 host PASS, full-project host PASS, CP35 replay PASS, source staging PASS, native build FAIL.
- Run84 source fix removes stale raw acquire/release V4 helpers from experiments/run002/kernel/Run002ReportDriver.cpp and leaves only cookie-backed typed status_t callbacks with held-state/refcount management. tests/run002_platform_provider_v4.py asserts no stale raw/void overload and exactly one typed callback pair. Run84 Stage1 PASS confirms the new static regression and the full host suites.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local suite result is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native output inventory, HPKG, EFI/ESP or ISO has been qualified. Current pipeline remains BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Stage4; then Stage5 native output inventory and immutable RC2 comparison; then Stage6 HPKG/EFI/ESP/BCS0 Live ISO. Continue M0–M8 and obtain Owner-controlled physical evidence separately.

## CURRENT EXECUTION STATE — 2026-12-24 17:09 UTC · Run #84

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; parent: db3332eca6ebc00c7b1652f939bddc944a0387ee. Branch HEAD at this checkpoint is the same source commit; Run #84 uses it exactly.
- Run #84 / Actions 51631553376, job 159591846793: Stage0 repository integrity PASS; pinned RenkuOS source checkout IN_PROGRESS at 17:09 UTC; pinned hash verification and Stage1–6 pending. No result or artifact is claimed yet.
- Run #83 / Actions 51630512626, source 4426dbf1bbf714d4759313f10dc643ef0dc46edf, job 159588363476: Stage0 PASS; pinned checkout/verification PASS; Stage1 CP37-D BCS0 host PASS; full-project host suite PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 disposable BCS0 source/image staging PASS; Stage4 native Jam/minimum-anyboot FAIL; Stage5–6 skipped.
- Run83 artifact #17786807458, 75,839 bytes, SHA-256 57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936. Downloaded artifact was independently hashed and matched. Its status files confirm BCS0 host PASS, full-project host PASS, CP35 replay PASS, staging PASS, native build FAIL.
- First Stage4 compiler error: experiments/run002/kernel/Run002ReportDriver.cpp:180, duplicate releasePlatformReportV4(void*) declaration. A stale earlier helper at line 159 returned void, while the actual cookie-managed callback returns status_t/int32_t as required by PlatformReportAccess.h. This caused invalid callback conversion and -Werror unused-function errors for the typed acquire/release pair. Subsequent linker missing-object errors are cascading effects.
- Run84 source commit removes the obsolete raw get_module/put_module acquire/release overloads and keeps only the cookie-backed typed callback pair with held-state and paired module reference handling. tests/run002_platform_provider_v4.py now guards against reintroducing unpaired overloads and verifies held/clear semantics.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local suite result is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native output inventory, HPKG, EFI/ESP or ISO has been qualified. Current pipeline remains BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run84 Stage1 and retry Stage4 at exact SHA. Only after Stage4 passes may Stage5 RC2/output inventory and Stage6 HPKG/EFI/ESP/ISO run. Continue M0–M8; no physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 17:05 UTC · Run #83

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Run #83 source SHA: 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2. The branch has later documentation-only commits; Run83 remains pinned to this source SHA.
- Run #83 / Actions 51630512626, job 159588363476: Stage0 repository integrity PASS; pinned RenkuOS checkout and verification PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0-only disposable source and image staging PASS; Stage4 exact native BCS0 Jam targets and minimum-anyboot IN_PROGRESS at 17:05 UTC; Stage5–6 pending.
- Stage1 passed all host/synthetic V1/V2/V3/V4 report, V4 provider/NativeCachePolicy, handoff, translated-DMA flow, VT-d predecessor, probe-stack, diagnostic-open, route-host and strict parser checks.
- No Stage4 result, native target inventory, HPKG, EFI/ESP or ISO is yet claimed. This is the first run since #67 to reach the native Jam stage. Run83 artifact listing was empty at the previous check.
- Run #82 / Actions 51630000517 failed Stage1 because classify-report.py used fixed negative offsets from the pre-V3 grammar; artifact 17785128303 SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite pass is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- Runs #71–#83 have not produced a new qualified native image/HPKG/EFI/ESP/ISO. Existing pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Stage4; then Stage5 native inventory/RC2 and Stage6 HPKG/EFI/ESP/ISO. Continue M0–M8, and keep physical GPU/DMA testing Owner-controlled.

## CURRENT EXECUTION STATE — 2026-12-24 17:04 UTC · Run #83

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Run #83 source SHA: 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2. The branch also has a later documentation-only commit 24a728ababd78552ad14269e8d696c17ad475dd2; Run83 remains pinned to the source SHA above.
- Run #83 / Actions 51630512626, job 159588363476: Stage0 repository integrity PASS; pinned RenkuOS checkout and verification PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay IN_PROGRESS at 17:04 UTC; Stages3–6 pending.
- Stage1 passed after fixing three stale V1–V4 report assumptions in sequence: test-diagnostic-open modeled V1–V4; route-host modeled V3/V4; classify-report locates V1/V2/V3/V4/candidate by unique prefix and verifies order plus snapshot consistency. V1/V2/V3 ABI sizes/offsets remain frozen; V4 remains separate.
- Run #82 / Actions 51630000517 failed Stage1 because classify-report.py used fixed negative line offsets from the pre-V3 grammar; artifact 17785128303, 8,781 bytes, SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd, download hash matched.
- No artifact from Run83 was listed at this checkpoint; Stage2 is still running. No native Jam/HPKG/EFI/ESP/ISO qualification has occurred after Stage1 yet.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite pass is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- Runs #71–#83 have not produced a new qualified native image/HPKG/EFI/ESP/ISO. Existing pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Stage2; proceed only through the serialized stages at the exact source SHA. Then continue M0–M8 and obtain Owner-controlled physical validation. No physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 17:03 UTC · Run #83

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current code SHA under qualification: 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2. Run #83 checks this exact SHA.
- Run #83 / Actions 51630512626, job 159588363476: Stage0 repository integrity PASS; pinned RenkuOS checkout IN_PROGRESS at 17:03 UTC; source verification and Stage1–6 pending.
- Run #82 / Actions 51630000517, job 159586697725: Stage0 and pinned source verification PASS; diagnostic-open V1–V4 and route-host V3/V4 fixture progressed past their former failures; Stage1 nevertheless FAIL; Stages2–6 skipped. The new first failure was tests/run002-probe-stack/check-route.py:120 calling classify-report.py, which raised ValueError('invalid or inconsistent idle v1/v2').
- Root cause: classify-report.py used fixed negative line offsets for V1/V2/V4 and a prefix slice ending at the old line count. V3 had been inserted into the candidate report without updating those positional assumptions; the parser selected the wrong lines. Run #83 changes the parser to locate unique V1/V2/V3/V4/candidate records by prefix, verify order, then enforce V1=V2 and V2=V3 snapshot equality.
- Run #82 artifact 17785128303, 8,781 bytes; ZIP SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd (downloaded ZIP hash matched).
- Run #81 had already corrected diagnostic-open to pass V1–V4. Run #82 added the route-host V3/V4 callback; no production ioctl was removed or bypassed.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite pass is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native image/HPKG/EFI/ESP/ISO is qualified by Runs #71–#83. The pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run #83 Stage1 while keeping report consistency and V1–V4 validation strict; continue serialized qualification and M0–M8 implementation. No physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 17:00 UTC · Run #82

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current code SHA under qualification: bcdc2788dd2dedc166b119529b090feced6af028; parent 56eba70dd1bc331cf7fb61a2c4dc23d959d78f25. Run #82 checks this exact SHA.
- Run #82 / Actions 51630000517, job 159586697725: Stage0 repository integrity PASS; pinned RenkuOS checkout IN_PROGRESS at 17:00 UTC; source verification and Stage1–6 pending.
- Run #81 / Actions 51629652282, job 159585535770: Stage0, pinned source verification and the corrected diagnostic-open V1–V4 test PASS; Stage1 nevertheless FAIL; Stages2–6 skipped. The next stale mock was tests/run002-probe-stack/route-host.cpp:266, whose __wrap_ioctl accepted only READ_PLATFORM_V2 after returning V1, while the production candidate CLI correctly queried V3 and V4 as well.
- Run #81 artifact 17786271968, 8,779 bytes; ZIP SHA-256 3d7d2002b5a7673e09b6786b9050b39054790effa01cc2b5fb91b8e29f74e16a (downloaded ZIP hash matched).
- Run #82 modifies only tests/run002-probe-stack/route-host.cpp: it returns versioned V3/V4 views derived from the exact V2 snapshot, sets cleanupReported from the V2 sentinel, and validates V3/V4 structures. No kernel behavior or ABI layout changed.
- Run #80's V4 translated-DMA integration fixture and predecessor decoder tests passed; the first failure moved to read-only CLI test wrappers only.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite pass is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native image/HPKG/EFI/ESP/ISO is qualified by Runs #71–#82. The pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run #82 Stage1 while keeping V1–V4 report semantics strict; then continue serialized qualification and M0–M8 implementation. No physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 16:58 UTC · Run #81

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current code SHA under qualification: e4a048c36af68079c6dfacb5a9f17836389e0f9c; parent b23a04ceaba95d059c6af0f3686e888f628f7716. Run #81 uses this exact SHA.
- Run #81 / Actions 51629652282, job 159585535770: Stage 0 repository integrity PASS; pinned RenkuOS checkout IN_PROGRESS at 16:58 UTC; Stage 1 and later stages pending.
- Run #80 / Actions 51628571049, job 159581914470: Stage 0 and pinned-source verification PASS; Stage 1 FAIL (exit 134); Stages 2–6 skipped. The V4 translated-DMA integration fixture added in #80 passed. The first failure was tests/run002-probe-stack/check-diagnostic-opens.sh: test-diagnostic-open.cpp treated the production candidate CLI's V3 ioctl as unexpected because the wrapper only modeled boot result/V1/V2, although the CLI already requests V1–V4.
- Run #80 artifact 17786151097, 7658 bytes; ZIP SHA-256 ac163eac456513cf876598df22ca50ab2979be17edc14853b4a546d3a307e18e (downloaded ZIP hash matched).
- Run #81 extends the read-only CLI test wrapper with V3/V4 structures, exact size checks, one request per version and V3/V4 validators. Source file: tests/run002-probe-stack/test-diagnostic-open.cpp. No production ABI or kernel behavior changed by this correction.
- Run #79 separately corrected V2 sentinel versus V3 cleanupReported semantics; Run #80 then fixed the required cachePolicy callback omission in translated-DMA integration tests.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite result is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native image/HPKG/EFI/ESP/ISO is qualified by Runs #71–#81 so far. The pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run #81 Stage 1 without weakening report/version checks; continue the serialized pipeline and full M0–M8 implementation. No physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 16:52 UTC · Run #80

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current source commit under qualification: 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c; parent: aa84a44585f8052c3c2e58e7e916c44a3a498dc4. This is the source SHA checked out by Run #80.
- Run #80 / Actions 51628571049, job 159581914470: IN_PROGRESS at Stage 1 — CP37-D BCS0 host qualification. Stage 0 repository integrity PASS; pinned RenkuOS checkout and verification PASS. Stage 2–6 are pending, not passed.
- Run #79 / Actions 51627994106, source aa84a44585f8052c3c2e58e7e916c44a3a498dc4: Stage 1 FAIL after the report-process/V4 fixtures passed; the integrated translated-DMA flow fixture rejected all normal profiles because its test handoff omitted the newly mandatory V4 cachePolicy callback. This was corrected in source commit #80 by supplying an epoch-checked callback that validates CachePolicyDiagnostic.
- Run #79 diagnostic artifact: ID 17785301925, ZIP SHA-256 ba3f3e0e611bfd98520f5005cf98b51eeec68883b65232d577817a0e5a16f9bd (downloaded ZIP independently re-hashed and matched).
- First Run #78 blocker is corrected: V2 uses its legacy INT32_MIN sentinel; V3 uses the explicit cleanupReported bit and treats a reported INT32_MIN as FAILED. V1/V2/V3 ABI declarations were not changed. The process regressions reached and passed in Run #79 before the later integration-flow failure.
- Local execution limitation: this environment has no successful repository checkout because DNS resolution for github.com failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. Therefore no local repository git status or local host-suite result is claimed. Runner Stage 0 verifies a clean worktree for each exact candidate SHA.
- Latest physical Owner evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0, DMA NOT_STARTED, GPU submission NONE. No physical test was run by this executor.
- No new native image/HPKG/EFI/ESP/ISO is qualified by Runs #71–#80 so far; Run #79 Stage 2–6 were skipped and Run #80 has not reached them. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run #80 Stage 1 without weakening expectations; then address every remaining failure and allow the serialized stages to run. Continue M0–M8; no physical exercise without Owner authorization.

## CP37-D Run #67 — Run66 MEMORY_POLICY_REJECTED diagnosis opened · 2026-12-24

**Branch:** fix/intel-extreme-n150  
**Source HEAD:** `ef6120939f7bdeef95462a829ea63837489f3d3c`  
**Parent:** `4c064aea9c1c634046da784999d6f9655dc2b61b`  
**Run66:** SUCCESS offline BCS0 stages 0–6; physical run BLOCKED before DMA/GPU submission.  
**Run67 status:** source trace and primary-source research in progress.  

### Run66 evidence reconciled

- Actions 51437411454, source 4c064aea9c1c634046da784999d6f9655dc2b61b, conclusion SUCCESS, stages 0–6.
- ISO artifact 17705554328; ZIP SHA-256 aa1451f1759acdc634f059c582189f67021c63e47442c89d3f7d0af732df49d0; inner ISO 323813376 bytes, SHA-256 38a8bd0389d5ac4619e3f7b713fdca40e1a58f2a6d2123e1fd790afabe70491b.
- Evidence artifact 17708035376, ZIP SHA-256 1b99c3c6b56639e95206a8b69e13f3052f1d6fb315087ea95abf2b9e6514c28a.
- Owner photographs: phase armed; prior_aw=2; selected_aw=2; format_known=1; first_failure MEMORY_POLICY_REJECTED; failure_stage acquire_policy; native_status -2147483633 (B_NOT_ALLOWED); cleanup_status 0; candidate_execution BLOCKED; DMA NOT_STARTED; GPU submission NONE; verification NONE.
- This confirms predecessor decode and register arm advanced beyond the previous Run63 large-page failure. It does not confirm DMA transition or a submitted GPU command.

### Exact source trace and unresolved branch

- CandidateBootExercise.cpp::launch() invokes CandidateEngineOwner::start().
- CandidateEngineOwner.cpp::start() invokes NativeCopySession::start().
- NativeCopySession.cpp lines64–74: NativeForcewake acquire succeeds; the powered/exclusive BCS0 owner is rechecked; then NativeCachePolicy::open() is called. A non-B_OK result is mapped to N150_FAIL_STAGE_ACQUIRE_POLICY / N150_FAIL_MEMORY_POLICY_REJECTED. NativeGpuMmio::open() is after this point and was not reached.
- CandidateBootExercise maps JobStatus::Blocked/StageFailed to the same summary and B_NOT_ALLOWED, so the public Run66 report cannot identify the inner cache-policy predicate.
- NativeCachePolicy.cpp open() has independent rejection points for epoch/owner/BAR validity; VM descriptor states at BAR+0x4000 and BAR+0xb000; map_physical_memory return; null view; and live() sample/owner validation. live() samples MOCS3, PAT0..3, and LNCFCMOCS1 twice, selects a common UC PAT index, validates the fixed tuple and rechecks owner. No current V4 subreason exists.
- The exact failing inner branch remains UNKNOWN. No guard was modified.

### VM source semantics verified against pinned RenkuOS

- RenkuOS Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, src/system/kernel/vm/vm_page.cpp, vm_lookup_page() line3149: returns NULL outside the physical page-descriptor array range, otherwise returns the corresponding vm_page slot.
- headers/private/kernel/vm/vm_types.h lines181–193 define page states, including PAGE_STATE_UNUSED.
- src/system/kernel/vm/vm.cpp lines2277–2369: vm_map_physical_memory creates a device cache, maps the area, requests arch_vm_set_memory_type with the selected memory type (B_UNCACHED_MEMORY in this driver), then maps pages. It can fail before the mapping is established.
- A NULL vm_lookup_page result is not proof of RAM ownership conflict or proof of safety outside the managed descriptor range. The existing State()!=UNUSED guard is preserved pending exact evidence.

### Primary-source pins and initial findings

- Linux v6.6 ffc253263a1375a65fa6c9f62a893e9767fbebfa; v6.16 038d61fd642278bab63ee8ef722c50d10ab01e8f; current 86d355d34e65da9a2d131bbebaa247b6b049823a.
- FreeBSD drm-kmod a6dd136bda189c218af82fb446a7f3f7b1ae32ab; its README says the DRM drivers are Linux source ported using LinuxKPI.
- WhateverXe 6a928354b034fa6f43eafba795d0293a6d8ea37c; WhateverXe-Graphics 85767abfcebaa200b4fee22a1a198d08c9bdb1b0.
- Intel media-driver 23f86d14d063add894e1dba98519823424071533; libva ef55beca983c7a6b0fa43ca6ae45a5a8e27a5a42; gmmlib 9bb7b2c24ce5b1fce3c92c6f8de7e8cf8d8ae9a1.
- Linux Gen12 MOCS entry3 = Base-Uncached: control 0x5 and L3CC 0x10. GEN12 global MOCS offsets, PAT index offsets and L3CC register packing are documented in research docket. Linux TGL PPAT default slots0..7 are 3,1,2,0,3,3,3,3. These are initialization references, not Run66 raw live values; no programming or policy broadening is authorized.
- Exact Mesa GitLab revision and exact ADL-N forcewake request/ack pair verification remain open.

### Files published in this checkpoint

- experiments/run002/research/OPEN-SOURCE-COMPARISON.md
- experiments/run002/research/ADLN-MOCS-PAT-PPAT-AUDIT.md
- experiments/run002/research/ADLN-FORCEWAKE-ENGINE-TOPOLOGY-AUDIT.md
- experiments/run002/research/RCS-MESA-IRIS-OPENGL-AUDIT.md
- experiments/run002/research/MEDIA-VDBox-VAAPI-AUDIT.md
- experiments/run002/research/HAIKU-APPSERVER-MEDIAKIT-INTEGRATION-AUDIT.md
- experiments/run002/research/LICENSING-PROVENANCE.md
- experiments/run002/research/FULL-DRIVER-GAP-MATRIX.md
- experiments/run002/evidence/CP37D-RUN67-LIVE-JOURNAL.md

### Not performed yet

No Run67 source modification, test, native build, ISO generation or hardware run. No physical CHUWI operation is authorized by this order beyond the already-completed Run66.

### Next action

Add a versioned cache-policy V4 diagnostic subreason channel while preserving public v1/v2/v3 layouts and all acceptance checks. Distinguish VM descriptor conflict, owner loss, mapping failure (with returned native status), null mapping, MOCS/PAT/L3 mismatch, no common PAT, read instability and owner loss after sampling. Build an actual open/live host mock and forcewake host mocks, run focused/local/full host tests, then one serialized GitHub pipeline.

## CP37-D Run #66 — inactive R/W entry fix under qualification · 2026-12-24

**Current branch HEAD:** `4c064aea9c1c634046da784999d6f9655dc2b61b` (Run #66 source).  
**Run #66 Actions:** `51437411454`, current status IN_PROGRESS. At this checkpoint Stage 0–3 PASS, Stage 4 exact native BCS0 Jam targets/minimum-anyboot IN_PROGRESS. Stage 5/6 not yet reported.

### Last completed build: Run #65

- Actions Run #65 ID `51435908916`, source `7a8d220af2465f0615242aa9191f25a2d23ff336`, conclusion SUCCESS; all Stages 0–6 PASS.
- BCS0 host suite PASS, CXX UBSan PASS, Python regressions PASS; full repository host suite PASS. The synthetic predecessor decoder matrix passed on this version, including 3-/4-level trees, bit 7 at PTE, 2-MiB/1-GiB leaves, capabilities, permissions as then tested, invalid formats, page ownership and recheck.
- CP35 baseline replay PASS; BCS0 source staging PASS; native BCS0 Jam and minimum-anyboot PASS; nine ELF64 x86-64 targets; RC2 baseline 3/3; accelerants 2/2 identical; native stack audit PASS; HPKG static checks and EFI/ESP verification PASS.
- Run #65 ISO artifact ID `17706173314`; ZIP size 323,825,984 bytes; GitHub ZIP digest `sha256:494d06efda467cceca5c7e4296f726e87099b8733def2ee4dfc77c16937307ae`. Inside: ISO size 323,813,376 bytes; SHA-256 `3ae77425e9c59e46c17235fb5fdf7979e75b9331f06e07ba779777916dcbf4fd` (matched extracted manifest and independent sha256sum). Evidence artifact ID `17706292936`; ZIP digest `sha256:27183008719ecdabc8acc19bd805330084a5bb286ce665fa842cd6232c056aaf`.
- Both artifact ZIP archives passed `unzip -t`. The ISO was not booted. No QEMU/OVMF or physical GPU test. Hardware acceptance remains NOT_CLAIMED.
- Note: the evidence ZIP's internal `SHA256SUMS` references the complete runner `out/` tree; the ISO artifact does not contain all 103 referenced files, so full-tree manifest verification was not attempted locally. The ISO digest and both artifact ZIP digests were independently verified.

### Current correction under Run #66

Intel VT-d Rev.4.1 §3.5: an SS entry with R=W=0 is not used to reference another paging entry or map a page. Run #64 source commit `4c064aea...` now skips it before any level/address/reserved-field processing; the new test proves an inactive child table is never read or retained. Run #65 predates this correction and does not qualify it. Run #66 Stage 1 has passed on the corrected source; Stage 4 remains in progress.

**Full product status: NOT DELIVERED.** The pipeline still builds a BCS0-only image. RCS/3D, Mesa/Iris, hardware media decode, full 2D and compositor/present are not physically qualified.

---

## CP37-D Run #65 — intermediate runner state + R/W=00 source correction queued · 2026-12-24

**Latest source HEAD at checkpoint:** `7a8d220af2465f0615242aa9191f25a2d23ff336`. The following R/W=00 parser correction is prepared in the next commit and is NOT part of the current Run #65 source.

- Run #65 Actions ID `51435908916`, source `7a8d220af2465f0615242aa9191f25a2d23ff336`: Stage 1 host qualification PASS, Stage 2 CP35 immutable baseline PASS, Stage 3 BCS0 source/image staging PASS. Stage 4 exact native BCS0 Jam targets and minimum-anyboot was still in progress at this checkpoint. Stage 5/6 and ISO result are not yet claimed.
- Stage 1 now includes both the existing BCS0 host contract suite and the full repository host suite as separate checks; the complete Stage 1 job passed.
- A follow-up spec review caught an additional decoder issue: VT-d Rev.4.1 §3.5 says R=W=0 second-level entries are not used to reference tables or map memory. The first parser revision would follow such a pointer. The next commit skips inactive entries before address/format handling and tests that the child PFN is neither read nor retained.
- Run #66 is expected to validate that follow-up through the serialized Actions group. Do not mix it with the Run #65 source currently building.
- Product status remains NOT DELIVERED. Current Jam build is BCS0-only; RCS/3D/media/compositor native acceptance remains unqualified.

---

## CP37-D Run #64 — first Actions qualification attempt failed in host harness · 2026-12-24

**Current source:** `8f68b3e7af25f64cf2a5773beed76bf7771bea3b` (decoder implementation commit).  
**Actions:** Run #64 / ID `51435281402` / [workflow](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51435281402) — **FAIL**.  
**Failure boundary:** Stage 1 BCS0 host qualification; checkout and Stage 0 repository integrity passed; pinned RenkuOS checkout and verification passed.

- BCS0 host test sequence executed many existing tests successfully, including VT-d synthetic register transitions `233/233` and the existing four-level VT-d image/AW tests.
- Failure occurred compiling `tests/run002-vtd-native/check.sh` harness translation unit: `experiments/run002/kernel/NativeTranslatedDma.cpp:360: error: 'dprintf' was not declared in this scope`.
- This is a host-mock portability defect in the newly added kernel diagnostic. It does not indicate parser regression failure or a hardware failure.
- The parser's new `tests/run002_vtd_predecessor.cpp` stage had not yet been reached; the full project host suite had not started.
- Stage 2–6 were skipped. No native Jam build, no HPKG/EFI/ISO and no physical hardware exercise occurred.
- Diagnostic artifact: `CP37D-BCS0-offline-evidence-64`, artifact ID `17705487111`, size 4,144 bytes, uploaded ZIP SHA-256 `a93edf55465a5b69488bafe65cfe1055783e7b7f07cd8ed73ee4014ef8815c07`.
- Corrective change: guard the kernel-only `dprintf` with `#if defined(__HAIKU__)`; keep the bounded level/index diagnostic in the actual Haiku kernel build while allowing the POSIX host mock to compile.
- Next: publish the guard as a normal follow-up commit, run the serialized pipeline again, then inspect the parser suite and full host suite before any claim of qualification.
- Run #63 remains the last successful offline ISO run. It remains BCS0-only and did not pass physical predecessor decode.
- Product status remains **NOT DELIVERED**; no 2D/3D/Mesa/media/desktop hardware acceptance.
## CP37-D Run #64 — state reconciliation and decoder audit opened · 2026-12-24

**Current status: SOURCE AUDIT IN_PROGRESS. No parser patch, test run, native build or ISO is claimed yet.**

- Branch: `fix/intel-extreme-n150`; verified remote HEAD: `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`.
- Pinned RenkuOS source remains `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Run #63 / Actions `51409085629`: completed SUCCESS on the exact HEAD above. This is the historical BCS0-only offline pipeline, not full-driver qualification.
- Run #63 ISO: `RenkuOS-N150-BCS0-Live-63`, 323,813,376 bytes, SHA-256 `ca1066f3b2878a41cd92dc7d15898cd04ea49eea512a64dcd0419f7ed329f8ee`; ZIP digest is a different value and must not be conflated.
- Owner's physical Run #63 photo transcription: `LARGE_PAGE_UNSUPPORTED` at `prior_tree_decode`; cleanup OK; DMA transition NOT_STARTED; GPU submission NONE; verification NONE; outcome BLOCKED. This is a pre-submit predecessor decode refusal, not failed GPU work.
- Immediate source lead: `VtdPredecessor.cpp::Walk::node()` treats bit 7 as PS at every level. Level-1 PTE must not be treated as a superpage; level-3/2 PS has capability- and format-dependent meaning.
- CAP/ECAP are read by `VtdRegisterLease::arm()` from the MMIO page passed for the validated dedicated endpoint IGD DRHD. `NativeTranslatedDma::record()` publishes that same lease's CAP/ECAP; `Platform46d4.cpp::record()` stores them in the report. Decoder currently receives SAGAW only, not SLLPS or ECAP.SC.
- Official VT-d Rev. 4.1 Table 43 calls second-stage PTE bit 7 IGNORED, not PAT. The parser must accept it as a non-PS bit; do not mislabel it as PAT. SLLPS[0]=2-MiB, SLLPS[1]=1-GiB, valid encodings 0/1/3; 1-GiB implies 2-MiB. ECAP.SC gates leaf SNP bit 11. Tables 39–43 define level-specific formats.
- GitHub branch history and Actions were re-fetched: latest commit is `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`; Run #63 is the latest run, preceded by Run #62 cancelled and Run #61 failed. No newer source commit was observed.
- Local `git ls-remote` was attempted and failed with DNS resolution error for github.com (exit 128). GitHub repository content and refs remain readable through the connected GitHub integration; no local checkout or clean local working-tree claim is made.
- Read-only review so far: `AGENTS.md`, state documents, Run32 live journal/ownership audit, `VtdPredecessor.cpp/.h`, `VtdWalk.h`, `VtdRegisterLease.cpp/.h`, `NativeTranslatedDma.cpp/.h`, `Platform46d4.cpp`, parser/AW/native-flow tests, `VtdSecondLevel.h`, existing host-test scripts and BCS0 workflow.
- No code files changed. No tests were run. No physical hardware operation was performed or authorized.
- Next: implement level-aware pointer/leaf validation and explicit CAP.SLLPS + ECAP.SC flow; add deterministic synthetic tests; include the full existing host suite as well as BCS0 qualification; then run the serialized Actions pipeline and verify artifacts.

# RUN002 · CP37-D BCS0-only Live preparation · 23.12.2026

## CURRENT STATE — CP37-D Run #32 · 23.12.2026

**OWNER HARDWARE EVIDENCE INGESTED. PREDECESSOR-ROOT OWNERSHIP AUDIT IN_PROGRESS. NO RUN #32 ISO / NO PHYSICAL TEST.**

- Production branch/verified HEAD: `fix/intel-extreme-n150` / `61f60b244949daee047def0ade331d5734a5190e` (exact match to Run #32 order).
- Source implementation checkpoint: `246d6e1f61703b5b5becda35f3c9fd2f8653a707`; subsequent HEAD `61f60b244949daee047def0ade331d5734a5190e` is documentation-only.
- Pinned RenkuOS: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Run #31 physical report: first failure `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY`, stage `prior_efi_inventory`, native `B_NOT_ALLOWED`; cleanup 0; DMA transition NOT_STARTED; GPU submission NONE; verification NONE.
- Route succeeded through owner module, PCI reserve, device open, display attach and exercise entry; `exercise_return=-2147483633`.
- Run #32 Stage A IN_PROGRESS. Initial audit sees descriptor classification and `PAGE_STATE_UNUSED` preflight but has not yet proved EFI descriptor type, allocator lifecycle or atomic reservation semantics.
- Do not expand EFI allowlists, infer ownership from inventory or page state, or run physical CHUWI. No new source commit, host test, production workflow or ISO yet.
- Journal: [LIVE-JOURNAL](experiments/run002/evidence/CP37D-RUN32-LIVE-JOURNAL.md); audit: [ROOT-OWNERSHIP-AUDIT](experiments/run002/evidence/CP37D-RUN32-ROOT-OWNERSHIP-AUDIT.md).

---


## CURRENT STATE — CP37-D Run #31 · 23.12.2026

**OFFLINE PIPELINE PASS. ISO OFFLINE-QUALIFIED / NOT BOOTED. PHYSICAL BCS0 NOT RUN.**

- Production source checkpoint: `246d6e1f61703b5b5becda35f3c9fd2f8653a707`, parent `fc3b40f0f700c048a6ca8c551881e159ddba5472`. Subsequent branch commits are documentation-only; no source files changed after this checkpoint.
- Pinned RenkuOS: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Run #31 Actions `51342645595`: Stages 0–6 PASS; ISO `RenkuOS-N150-BCS0-Live.iso`, size `323813376`, SHA-256 `df96a74b34e2a9f1133708a011e953af3a55782ca9ccdcca22f4f9dfa6c6fb94`.
- Full-checkout host qualification exit 0; 27 fixtures; 14 contradictory/incomplete reports rejected; hardware NOT_TESTED.
- HPKG/RC2/EFI/ESP and 101-entry manifest PASS. ESP log retains two `fssh_open` `Bad file descriptor` attempts followed by a successful fallback creation/copy/byte comparison.
- Physical test already authorized once by Project Owner handoff order §10. Follow `experiments/run002/evidence/CP37D-RUN31-HARDWARE-CHECKLIST-RU.md`; use exact image hash. No repeat after failure/hang without fresh explicit authorization.
- Do not repeat R17 or Run #19; do not treat `blocker_code=6` as root cause; no GPU acceleration/video decode claims without device evidence.

Next: receive and analyze the output of the one authorized CHUWI attempt. Stop after any Double Fault, hang or incomplete failure; do not retry.

---
## CP37-D Run #19 · 23.12.2026 · RUN002 OPEN

**Физическая загрузка закончилась Double Fault. Приёмка провалена. BCS0 UNKNOWN. Установка HOLD.**

[Хронология и результаты](RUN-LOG.md) · [Свидетельство владельца](experiments/run002/evidence/CP37D-RUN19-OWNER.md)

В диагностическом probe удалён локальный CopyJob размером 17 392 байта. Проверка нового нативного ELF и двух read-only открытий обязательна до передачи Live владельцу. Повтор Run #19 и R17 запрещён. Физическая приёмка не заявляется.

## Предыдущие записи до получения данных Run #19


[Хронология и результаты](RUN-LOG.md) · [Состояние проекта](PROJECT-STATE.md) · [Qualification](experiments/run002/QUALIFICATION.md) · [Физический отчёт R17](experiments/run002/evidence/R17-CHUWI-OWNER-REPORT.md)

## ТЕКУЩЕЕ СОСТОЯНИЕ — CP37-D / RUN #17 STAGE 1 FAIL: HOST CONTRACT EXPECTED TWO SEPARATE TEST COMMANDS INSTEAD OF THE ACTUAL COMPOUND FAIL-CLOSED CHECK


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

- Repository: `Cadiocto/Haiku-GPU`; only authorized branch: `fix/intel-extreme-n150`. Source checkpoint: [`55d88ab75c4ad4a69153d2ba7fb308581c022166`](https://github.com/Cadiocto/Haiku-GPU/commit/55d88ab75c4ad4a69153d2ba7fb308581c022166), parent `eb93d9a887da1dc015416661ec90be956dca2c5c`. The remote ref was first observed at `eb93d9a887da1dc015416661ec90be956dca2c5c`, then independently re-read at `55d88ab75c4ad4a69153d2ba7fb308581c022166`; this session did not create the source-integration commit.
- Patch ancestry is continuous: Patch 01 `18b66c6c6497db2687976939520df3db5e6a8f83` → Patch 02 `eb93d9a887da1dc015416661ec90be956dca2c5c` → Patch 03 `55d88ab75c4ad4a69153d2ba7fb308581c022166`. Patch 01/02 were preserved and not replayed.
- ABI: v1 remains 64 bytes; v2 remains 112 bytes; v3 adds a separate 128-byte diagnostic snapshot, ioctl `RENKU_N150_READ_PLATFORM_V3`, an explicit `cleanupReported` presence bit and a zero-validated reserved word. Existing v1/v2 layouts and ioctl IDs are unchanged.
- First failure: latch is immutable, accepts any nonzero signed `nativeStatus` including `INT32_MIN`, and does not fabricate a replacement status. Cleanup is tracked separately; first cleanup failure is retained. The legacy v2 diagnostic refuses an ambiguous actual cleanup `INT32_MIN`; v3 preserves the raw signed value and its presence bit.
- Quarantine: a retained platform/DMA owner is not unloaded merely because local `close()` returns `B_OK`. The effective teardown becomes `B_BUSY`; owner/provider references remain held, uninitialization is refused, and the one-shot candidate is not retried.
- Source review only: v3/provider/CLI/report cross-checks, native status and cleanup bookkeeping, retained lifecycle and destructor ownership, and related fixtures/staging declarations were read. No compile, script, mock, test, staging, or runtime verification was performed.
- RenkuOS source pin remains `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Keep the BCS0-only boundary; no renderer/RCS/BufferLab expansion, RC2 change, firmware change, or installed-system modification.
- CP37-D Run #9 (`51065313718`, candidate `a1c5716b803c60d4aa40680105672a83dd61e243`) passed Stage 0 repository integrity, Stage 1 Host Qualification, Stage 2 CP35 replay, Stage 3 BCS0 source/image staging, Stage 4 native Jam plus `@minimum-anyboot`, and Stage 5 native output/RC2. Stage 6 failed before static HPKG/ESP validation because it searched for native-tree `BOOTX64.EFI`; the actual native artifact is `objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi`. Run #9 diagnostics artifact: `CP37D-BCS0-offline-evidence-9`, ID `17550716432`, 986117 bytes, ZIP SHA-256 `a2168a2a675e3831c78ef9e78c4c4f940dac40d1b83c498853836105063728ca`. The ISO was copied and its type/size/hash recorded in disposable output, but it was not qualified or uploaded as the release artifact. HPKG and ESP verifiers did not execute. Follow-up fixes Stage 6 to use the independent native loader, adds host contract assertions, and assigns unique outer/inner build log names. Run #9 remains FAIL; new run evidence is required.
- Physical: R17 hardware acceptance is **FAILED** and must not be repeated. No new BCS0 physical attempt has been authorized or performed. Candidate boot is the one-shot hardware test and requires separate Project Owner authorization.


## AUTHORIZED NEXT GATE — CP37-D OFFLINE PIPELINE (WORKFLOW CORRECTED)

Project Owner authorization now covers sequential Host Qualification → CP35 replay → disposable BCS0 source/image staging → native RenkuOS Jam build → native output/RC2 qualification → HPKG/EFI/ESP checks → Live ISO generation and hashing. No additional approval is required between these offline stages.

The dedicated pipeline is one GitHub Actions job under concurrency group `n150-build`; a failed stage blocks all later stages. The legacy CP37-C push workflow was changed to manual-only. The full `n150-live.yml` workflow remains manual-only and is not invoked. No QEMU/OVMF, guest boot or ISO execution is included.

Run #1 is not a qualification run: checkout stopped before Stage 0, and all qualification steps were skipped. The unintended backslash before Actions/Bash expressions was removed in the workflow correction. The next push will create a fresh serial attempt. The staging helper now needs its launch-hook correction retested; the output ISO must remain unbooted. Offline success is not hardware acceptance. A separate Project Owner approval naming the exact ISO filename and SHA-256 is mandatory before any physical attempt. R17 remains **FAILED — DO NOT REPEAT**.
## АРХИВНАЯ СВОДКА R16 (сохранена без изменения исторического содержания)



[Хронология и результаты](RUN-LOG.md) · [Проект](PROJECT-STATE.md)

## DONE
Воспроизведено ревью 8e0c0fd. Внедрены AW=1/2, ядро с границей Live USB, действующий поставщик v2, удержание движков, сравнение изображения и автоматический отчёт.

## IN PROGRESS
Идёт квалификация кандидатного Live. Отдельно проверяются отсутствие модуля, отказ при неполном наборе функций, стадии старта BCS0, графика и медиапоток.

## DEFECTS
Расхождение форматов старых и новых таблиц исправлено. Остались неизвестны CAP/ECAP Chuwi, состояние таблиц прошивки, PAT/MOCS и состояние движков после холодной загрузки. Ускорение рабочего стола и видео не подтверждено.

## HYPOTHESES
Платформа соблюдает DMAR и сохраняет границу ответственности ОС после загрузки. Аппаратной блокировки SMM у драйвера нет. Для допуска обязательны проверки на каждом старте, описанные в VTD-TAKEOVER.md.

## TEST RESULTS
До исправления 30/59, после 59/59. Проверки поставщика 7/7 на имитации системных служб. EDU 4/4. Нативный Live USB в OVMF загрузил v2, modules=7f. Чужой GPU, NOT_RUN. На N150 запусков не было.

## BUILD STATUS
Локальная x86_64 сборка ядра, EFI и @minimum-anyboot прошла. Контрольная сборка для QEMU, физической приёмки нет. GitHub Actions не запускались.

## NEXT STEPS
Проверка отрицательного образа, текущего обработчика BCS и конечного пакета. Сохранять отдельные результаты графики и видео. Не открывать пользовательские очереди или ввод команд в этом Live.

## RECOVERY
Сверить HEAD ветки с журналом. Прочитать актуальные документы и исходники поставщика. Сохранить последующие изменения. История ниже отражает соответствующие промежуточные сборки. Обычная загрузка без USB возвращает установленную систему.

## Исторические записи до R16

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

## Checkpoint 11 · DMAR и разделение адресного пространства DMA
- **DONE (N150, фото отчёта v2):** точное устройство подтверждено; прежний вывод RC2 (boot_layout, boot_area, active_scanout) подтверждён. DMAR отклонён, blocker 3, аппаратные команды не выполнялись. Фото не содержит фактическую ревизию таблицы этой загрузки. Установленный режим ручного поворота 90° не менялся.
- **DONE (исторический образец + Linux):** проверены 20 SHA-256 входного архива. На отдельно сохранённой таблице с того же ноутбука старый парсер отверг исправную ревизию 2; контроль с исправленной только ревизией и контрольной суммой принял структуру. Исходный профиль ACPI прошёл тест провайдера и 17 моделей до/после. Применён предоставленный патч; ABI v3 (504 байта) даёт stage/status и оставляет не полученные значения unknown. Штатный разбор вне probe по-прежнему принимает только ревизию 1. Историческая таблица и отчёт владельца не входят в Git/образ.
- **IN PROGRESS (DMA/GGTT):** нативный распределитель проверяет область, ширину, исключения и уникальность **всех** закреплённых физических страниц до обращения к DMA mapper. Независимо проверяет адреса устройства до записи образа PPGTT. Не считает физический адрес IOVA. При частичном отказе сначала отзывает mappings, затем снимает pin; повторяемый teardown сохранён. Источник живых исключений и владелец domain/GGTT/BCS0 ещё отсутствуют.
- **DONE (отдельный Media Kit candidate):** после copyback не выдаёт кадр при неуспешном receive, отсутствии scaler или неполном выходе; ошибку не кеширует как готовый кадр. Подстановка CPU-плоскостей при задержке deinterlace не является аппаратным декодированием. Отдельный native ffmpeg plugin, не входит в v3; синхронизация interlaced PTS и runtime воспроизведения требуют проверки.
- **DEFECTS / BLOCKED:** текущая ревизия DMAR и оба состояния VT-d с физического v3 пока неизвестны. Даже blocker 6 означает отсутствие квалифицированного владельца DMA, а не допуск на GPU. BCS/RCS, аппаратная композиция, Iris/OpenGL и VA-API с Falkon на N150 пока не подтверждены.
- **HYPOTHESES:** историческая ревизия 2 объясняет возможный отказ парсера v2, но другой отказ snapshot в RenkuOS не исключён. Ожидаемые при том же профиле: parsed, revision=2, DRHD=2, RMRR=1, address_bits=39. Использовать обе строки DRHD и GSTS вместе со статусом плоскости. Не делать вывод о владении из снимка.
- **TEST RESULTS / BUILD STATUS:** штатный Linux UBSan PASS, включая отказ при позднем пересечении host reserved (ноль вызовов mapper) и позднем пересечении IOVA (ноль записей PTE). Mock точных нативных методов Media Kit PASS; локальный native ffmpeg 6.1.5-2 plugin с патчем слинкован. QEMU v2 диск проверенно не засчитывается verifier v3. Сборка минимального v3 в отдельном чистом исходном дереве; результаты QEMU v3 и упаковки фиксируются отдельно. Actions не запускались.
- **NEXT STEPS:** подтвердить отчёт v3 на Chuwi; если parsed, разобрать обе строки DRHD и исключения, после чего квалифицировать удерживаемый нативный домен, reservation/retirement и контекст. Не ослаблять проверку при иных данных v3. Сравнить Media Kit candidate с теми же software samples; backend не включать без нативного API.
- **RECOVERY:** ничего не устанавливать. Для восстановления обычной работы извлечь тестовую флешку и загрузить установленный RC2. BIOS, IOMMU и PCI ID не менять.

## Checkpoint 12 · N150Probe v3 и независимый app_server
- **DONE / BUILD STATUS:** отдельный ISO из чистого RenkuOS/Source 1bc93cc; 323813376 байт, SHA-256 `4d1720aa152cbfd49ef7c9cf5b4632612791dc7af4fbcca5e97d501bcea6af84`. Извлекли haiku.hpkg из самого anyboot: три RC2 совпали побайтно, внутри читатель и связка v3, совместимый ACPICA v1. См. `experiments/run002/evidence/PROBE-V3-BUILD.txt`. Actions не запускались.
- **DONE (независимо):** программный таймер app_server сохраняет 60-Гц фазу при обычной задержке планировщика и переустанавливает дедлайн после сильного запаздывания, не засчитывая его как vblank. Linux: 3600 циклов с шумом планировщика, тайм-аут, уход с retrace, опоздание и переполнение. Нативный app_server x86_64 скомпилирован отдельно, в ISO v3 не входит. Это не аппаратная композиция и не замер производительности.
- **IN PROGRESS / NEXT STEPS:** одно новое физическое испытание v3 с отдельного USB. Вернуть `RENKU-N150-RUN002.txt` с рабочего стола; повтор v2 не нужен. При parsed проверить все DRHD/GSTS, область вывода и исключения, затем квалифицировать постоянный kernel owner. Если translation включена, нужна привязка устройства к проверяемому IOMMU domain и проверяемые IOVA mappings. Если выключена, всё ещё нужны native pin/ownership, защищённый GGTT, контекст и доказанная retirement. Не менять настройки.
- **DEFECTS / HYPOTHESES:** 2D copy/fill, RCS/OpenGL, аппаратная композиция и четыре video codecs **BLOCKED** для аппаратной публикации. Реальный N150Probe v3 **NOT TESTED**. Необходимы физическое подтверждение и проверка владельцев; успешное чтение DMAR не снимает блокировку. Для VAAPI дополнительно отсутствует нативный device/driver API, штатный FFmpeg 6.1.5-2 без device backend; это не ограничение самого GPU.
- **RECOVERY:** только отдельный носитель; не устанавливать с этого образа. Вернуться к рабочему RC2, извлекая USB. Повторить диагностику v3, если отчёт не завершён, не ослабляя защиту.
- **TEST RESULTS (QEMU): PASS.** QEMU 10.0.13, OVMF, q35/TCG, штатный VGA, сеть отключена, только копия ISO. Загружен `/dev/misc/n150_run002`, гостевой UserBootscript автоматически сохранил файл на Desktop. Отчёт v3 извлечён из BFS по имени и совпал побайтно с результатом scan-verifier: чужой GPU отклонён, DMAR not_run, capture=complete, submission_enabled=0, blocker=2. Реальный гостевой диск v2 тем же v3-verifier не принят. ВМ с неподдерживаемым GPU не проверяла живой путь VT-d или аппаратный рендер.

## Checkpoint 13 · физический v3, удержание памяти и единый Lab Live
- **DONE (физический Chuwi, фото):** v3 опознал 46D4/1E50:8039 stepping 0, разобрал живой DMAR rev2 (2 DRHD, 1 RMRR, 39 бит). Оба блока на снимке имели TES=0; RTPS установлен. Boot area и active_scanout подтверждены, stride 4800. Blocker 6, права и сохранность backing не подтверждены. Источник — расшифровка фото владельца, не исходный TXT. Повторять v2/v3 для этих полей не нужно. Приватный отчёт, файл DMAR и физические адреса в Git или ISO не включены.
- **DONE (независимо):** ревизия 2 ограничена профилем платы и разделена с read-only отчётом. Нативный identity DMA lease удерживает один эпохальный снимок, требует доказанных segment/PM/scanout и родительского владельца, защищает MMIO, stolen, RMRR, страницы вывода и блокирует повторную работу после смены TES. CopyJob проверяет живость этой аренды во время отправки/retirement. Транзакция семи PTE GGTT предусматривает точное восстановление, верификацию и запрет освобождения при неопределённом состоянии.
- **DONE (независимо):** нативный B_FULL_LOCK staging для private RCS PPGTT и рисования, добавлена двухступенчатая post-sync запись в приватную страницу. При проверке обязательны доказанное завершение, CPU-видимость, свежая метка и полный результат по пикселям. Публикация RCS не включена и не подтверждена.
- **DONE (независимо):** добавлены Media Kit opt-in VA-API device negotiation и программный smoke для H.264/HEVC/VP9/AV1. Штатный runtime не имеет VAAPI device backend; это не доказывает аппаратную неспособность Intel. Falkon использует собственный стек, не получил аппаратный backend. В Live включён экспериментальный app_server (CPU-поворот и pacing) и MediaPlayer, Mesa software, FFmpeg copyback с проверками.
- **IN PROGRESS:** Lab Live считывает новые read-only данные активной GGTT, а не просит повторить v3. Проба ABI v4 проверяет BAR/GGC, снимает PTE существующей плоскости дважды, отмечает точную причину отказа и не выводит физические адреса. Установка в рабочую ОС запрещена; тестовая отправка не открыта. Сборка для QEMU локально, без CI.
- **DEFECTS / BLOCKED:** штатный RC2 старый display-only драйвер: не участвует в PCI reservation и не даёт долгой блокировки для ACPI/SMM, suspend и GGTT. Удерживаемый нативный поставщик этого права не подключён, не квалифицированы context 46D4, forcewake, cache flush и CSB retirement. Даже две стабильные выборки не устраняют гонку. Первый физический 4096-byte copy/fill, RCS/Iris, GPU desktop и аппаратные декодеры **NOT TESTED**; публикация **BLOCKED**.
- **HYPOTHESES:** identity DMA возможен на проверенном N150 при строго удержанном режиме TES=0, но не следует из фотографии. GGTT физические backing и reservations нужно доказать повторно под единым kernel owner. Не брать физические адреса из исторической таблицы и не считать виртуальный PCI domain RenkuOS доказательством ACPI segment.
- **TEST RESULTS / BUILD STATUS:** входные контрольные суммы 6/6; воспроизведены фото и 11 синтетических сценариев. Linux UBSan: защита MMIO/RMRR/scanout, конфликт владельцев, смена VT-d, семь неясных GGTT записей/откатов, закрытие клиента, 4092 BCS jobs в модели, n150 RCS 4 варианта и 16 частичных отказов pin/DMA. Media Kit и VAAPI negotiation мок-проверки PASS. QEMU, нативная сборка и реальные физические испытания фиксируются отдельно.
- **NEXT STEPS:** завершить проверку одного Lab Live; не отправлять промежуточный образ на Chuwi ради старых полей. Подключать настоящий совместный владелец RC2/рендера с блокировкой смены scanout и DMA-маршрута; затем квалифицировать BCS copy и отдельный RCS, render/present API, Iris и видео. Не заменять эти этапы программным рендером.
- **RECOVERY:** установленный RC2 и его три оригинальных бинарника не меняются. Для выхода из эксперимента извлечь USB и загрузиться в установленную RenkuOS. Не менять BIOS/IOMMU/PCI ID.

## Checkpoint 14 · объединённый Lab Live собран и проверен
- **BUILD STATUS · PASS:** одна итоговая для этого этапа сборка `RENKU-N150-RUN002-LAB-LIVE.iso`, 323813376 байт, SHA-256 `a299deeaec73551aff7d23f519129979b319f1a398898acd8068a25e7321e5dc`. Собрана локально в закреплённом дереве; артефакты и контрольные суммы в `experiments/run002/evidence/LAB-LIVE-BUILD.txt`. Системные пакеты проверены из BFS самого образа. Все три RC2 совпали побайтно. GitHub Actions не запускались.
- **TEST RESULTS · QEMU PASS:** QEMU 10.0.13 / q35+TCG / OVMF, стандартный VGA, сеть выключена, только отдельная копия ISO. Автоматический отчёт v4 извлечён из Desktop после прогона и побайтно совпал с выводом verifier. Без 46D4 отчёт отвергает GPU, не считывает GGTT и сохраняет `submission_enabled=0`. Старый v3 диск не засчитывается verifier v4.
- **TEST RESULTS · программно:** BGLView нарисовал и проверил пиксели через **llvmpipe**, не Iris. Media Kit штатно декодировал и проверил 3 синтетических кадра для каждого H.264, HEVC, VP9 и AV1. FFmpeg сообщил `vaapi_device_type_compiled=0`; это не аппаратный прогон и не тест 1080p60. Во второй одноразовой копии включена программная композиция через настройки; app_server поднял композицию и программный таймер. Не замеряли фактическую частоту панели или пропуски на N150.
- **IN PROGRESS / DEFECTS:** физический v3 PASS для сохранения вывода и снимка DMAR; физический Lab v4 **NOT TESTED**. Аппаратные 2D copy/fill, 3D/OpenGL, композиция и четыре декодера остаются **BLOCKED** для включения. PTE-учёт и RCS receipt в пакете не получают аппаратных полномочий.
- **NEXT STEPS:** прежде чем давать владельцу новый тест, подключить одного реального владельца render/display/VT-d на этом устройстве, квалифицировать удержание GGTT, рендер-контексты и завершение. Lab собран в одном файле, но новый тест Chuwi сейчас не запрашиваем. Повторять v3 не надо.
- **RECOVERY:** рабочий RC2 без изменений; установка или изменение BIOS из Lab запрещены.

## Checkpoint 15 · нативный display owner, BCS backend и Lab v5
- **DONE · исходники:** отдельный альтернативный вариант intel_extreme собирается из фиксированного пути RC2, регистрирует точный 46D4 у общего модуля владения и берёт совместимую PCI reservation. Освобождение последнего display handle отзывает токен до снятия mapping; при неопределённом рендере ресурсы/запрет повторного захвата удерживаются. Вариант не подменяет штатный RC2 и не пакуется для автозагрузки. Legacy PCI reservation не замораживает ACPI/SMM или IOMMU.
- **DONE · исходники:** в нативном ядре связаны независимый IdentityDmaOwner, транзакция GGTT, фиксированный BCS0 контекст и точные ELSQ stores. Контроллер требует настоящего внешнего владельца и engine start/detach; при восстановлении сначала отсоединяется HWSP, затем отзывается GGTT. Добавлены UC window/TLB posting read, ограниченный forcewake GT/render без reset, и область CPU WB flush. CopyJob проверяет активацию и переход в idle по свежему CSB, а не только биты из отчёта. Неверный CSB/epoch и неясная доставка переводят запрос в карантин.
- **DONE · нативная интеграция Lab:** /dev/misc/n150_buffer_lab использует B_FULL_LOCK, отдельные поколения handle для каждого открытия, ограниченные CPU read/write/free. Это реальная память ядра и ABI для staging, не DRM и не исполняющий render node. Автоотчёт v5 проверяет нативный pin и отдельно указывает состояние программного display gate.
- **DEFECTS / BLOCKED:** текущий установленный RC2 отображает GOP и не регистрирует владельца, новое устройство Lab не даёт прав на отправку. Нет подтверждённых удерживаемых VT-d/PM у живого 46D4, квалифицированного reset/start-detach BCS0, физического первичного контекста и CSB. Не создавать фиктивное полномочие из v3 или подстановки 46D1.
- **TEST RESULTS / BUILD STATUS:** Linux UBSan плюс нативные компиляции на закреплённом RenkuOS; QEMU и SHA точной финальной сборки фиксируются отдельно. Аппаратные тесты не запускались.
- **NEXT STEPS:** завершить закрепление switch/PM и DMA под одним владельцем, безопасное cold engine start/detach и live qualification актуальной плоскости/GGTT. После первой фактической BCS операции отдельно вводить RCS/DRM-compatible render path и native video KMD. Нативный Lab не предлагать как аппаратную квалификацию.
- **RECOVERY:** установленный RC2 и его три оригинальных бинарника не изменяются; кандидат никогда не загружать рядом с RC2. Не требовать повторов проб v2/v3.

## Checkpoint 16 · нативная загрузка v5, границы аппаратной приёмки
- **BUILD STATUS · PASS:** локальный Native Lab `RENKU-N150-RUN002-LIVE-V5.iso` (323813376 байт), SHA-256 `b91f7639d2397879bce345de25c8c2f0f542266d88ffe74ba50402cceccb7461`. Хеши всех трёх RC2 совпали побайтно при извлечении из ISO. Альтернативный display owner kernel add-on собран отдельно и в Live не установлен. См. `experiments/run002/evidence/LIVE-V5-BUILD.txt`.
- **TEST RESULTS · QEMU:** OVMF q35+TCG без диска владельца или сети. Давший результат гостевой файл извлечён из BFS по имени, а не угадывался чтением сырых секторов: отчёт игнорирует несовместимый GPU, `native_pin_selftest=1`, `buffer_lab=PASS`; реально закреплены CPU-страницы, проверены границы и чужие handle. Нативный owner module загружен, display publisher отсутствует, submission=0. OpenGL llvmpipe и 3 software-кадра каждого H.264/HEVC/VP9/AV1 прошли с новым FFmpeg pump. Это не аппаратный прогон.
- **DONE · следом, не в проверенном ISO:** отдельные нативно слинкованные объекты multi-PD/PT PPGTT с защищёнными read-only holes и HWSP/CSB bind с точным восстановлением. Linux UBSan проверяет отсутствие записи при исчерпании пула/alias, границы VA, BCS курсоры, неизвестное состояние и захват forcewake по имитации. Без подтверждённого provider эти объекты не участвуют в запуске железа.
- **IN PROGRESS / DEFECTS:** настоящая физическая готовность BCS0, RCS/Iris, GPU desktop и H.264/HEVC/VP9/AV1 остаётся **NOT TESTED**. Forcewake + GGTT backend не получает права писать от read-only v3. Проблема не в отсутствии PCI ID: требуется подтверждённый единый владелец, устойчивые live VT-d/PM, реальный защищённый scanout и квалификация safe startup/detach на N150. Разбивка по направлениям: `experiments/run002/QUALIFICATION.md`.
- **NEXT STEPS:** утвердить совместимый с RC2 device/PM provider, который действительно держит аппаратный маршрут и может доказать cold-state, attach/detach и возврат после зависания. Первый старт только для 4KiB copy и fill вне scanout с проверяемым CSB/ownership, затем отдельная квалификация RCS, Iris/нативного render API и video backend. Не повторять v2/v3 и не выдавать v5 как аппаратно готовый ISO.
- **RECOVERY:** установленный RC2 без изменений, тестовый носитель не запрашивался; никакого Codex/Work/субагентов, GitHub Actions или платных CI-запусков.

## Checkpoint 17 · раздельный кандидат, PCI/D0 и нативное управление временем жизни
- **DONE:** кандидат берёт настоящее PCI reservation до чтения дисплея; при закрытии отзывает клиентские клоны, а при карантине удерживает отображение, reservation и модуль. Переключатель minimum Live заменяет ровно один Intel kernel driver, сохраняет оба RC2 accelerant и отклоняет повторное применение. Новый ISO не собран.
- **DONE:** кандидатный PCI bus manager сериализует записи конфигурации 00:02.0 и удерживает наблюдаемый D0, BAR, GGC и PCI command; смена значения блокирует дальнейшее использование эпохи. Display owner берёт эту аренду только для рендера; решение PCI/PM не является доказательством ACPI segment или VT-d/SMM.
- **DONE:** нативный BCS session координирует удержание DMA, forcewake, окно GGTT и очередь. ELSQ отказывает, пока приватный HWSP не установлен и прочитан обратно. CSB/HWSP восстанавливаются до отзыва PTE; CPU cache очищается на приватных WB страницах, не на scanout. Нужен реальный общий провайдер для удержания VT-d, эксклюзивного idle execlists и доказанного GPU writeback/retirement.
- **DONE (независимо):** RCS удерживает закреплённые batch/target/receipt после возможной отправки; перед отпусканием нужны switch-away, GPU writeback, nonce и пиксели. VAAPI пересогласование Media Kit выбирает подходящий CPU формат при отсутствии VAAPI, не чужой аппаратный backend. Нативно скомпилировано; драйвер Iris и аппаратный video backend не появились.
- **TEST RESULTS / BUILD STATUS:** Linux UBSan с имитированными MMIO. FFmpeg 6.1.5-2 adapter и проверка состава манифеста PASS. RenkuOS PCI, candidate, owner, offscreen kernel и ffmpeg нативно слинкованы; хеши в `experiments/run002/evidence/CANDIDATE-NATIVE-BUILD.txt`. Свежего QEMU/Chuwi прогона нет, прежний Live v5 не изменён. CI и внешние агенты не запускались.
- **IN PROGRESS / DEFECTS:** SW PCI gate не удерживает ACPI/SMM, не сертифицирует DMAR, физическое backing или idle/reset/power GT. Copy/fill, RCS/Iris, композиция и decode на железе **BLOCKED / NOT TESTED**.
- **HYPOTHESES / NEXT STEPS:** доказать адресный сегмент живым MCFG/ECAM, защитить физический stolen/scanout и проверить native VT-d и ACPI переходы в общей аренде; только затем включать BCS0, потом RCS и native video. Избегать неподтверждённых записей/реинициализации, не повторять v3.
- **RECOVERY:** установленный RC2 и релизные бинарники неизменны. Кандидат отдельно; не устанавливать и не включать одновременно с RC2.

## Checkpoint 18 · фактические границы PCI segment/scanout, identity adapter и RCS context
- **DONE:** кандидатный PCI guard сопоставляет чтения реального пина 00:02.0 через bus manager с read-only ECAM из уникального MCFG segment 0. ACPICA выдаёт bounded snapshot с парными Get/Put; новый путь не доверяет номеру виртуальной шины. PCI и ECAM должны совпасть в D0, BAR, классе, subsystem, GGC и BDSM. Аренда выдаёт проверенный диапазон stolen.
- **DONE:** держатель панели подтверждает точный RC2 stride, физическую BAR2-область и один primary plane; двойное чтение всех 2250 GGTT PTE допускает только уникальные backing-страницы внутри проверенного stolen carveout. Проверка перед/после и при запросе владельца; сдвиг панели или подмена PTE отзывает эпоху. Это не удержание SMM. Родная связка IdentityDmaOwner берёт свой epoch у дисплея, использует эти исключения и реальные read-only DRHD mappings, требует независимой аренды режима VT-d. Ни v3, ни отсутствие отдельного VT-d драйвера не удовлетворяют этот контракт.
- **DONE:** в самостоятельном направлении 3D добавлен 64-KiB Gen12 RCS0 LRC/пакет с фиксированным приватным batch, отдельными WA и контекстом, проверкой всех alias с PPGTT. Не заимствует квалификацию 46D1. RPCS/WA/AUX и реальная готовность контекста должны прийти от владельца 46D4. Запуск RCS не включён.
- **TEST RESULTS / BUILD STATUS:** нативные acpi/pci/candidate/owner/BCS/RCS ELF слинкованы. Linux UBSan проверяет смешанный ECAM/PCI, дрейф эпохи, выход/alias backing, сдвиг плоскости, позиции регистров RCS, недопустимый 46D1 и пересечение BO. Хеши: `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R2.txt`. Новый образ, QEMU, Chuwi, CI и внешние агенты не запускались.
- **DEFECTS / IN PROGRESS:** нет утверждённого источника удержания VT-d/ACPI/SMM, безопасного RCS/BCS cold-state и аппаратного retirement. Не включать отправку через read-only состояние. Аппаратные BCS, RCS/Iris, композиция и декодирование не подтверждены.
- **HYPOTHESES / NEXT STEPS:** подтвердить в выбранном Live независимое исключение VT-d и non-flat CCS/PAT, выбрать минимальный защищённый GGTT диапазон и квалифицировать удержание cold BCS0 под реальным Forcewake. Отдельно нужен рендер-ABI для Iris и VA/Intel Media, не связывать их статус с CPU decode.
- **RECOVERY:** RC2 и сохранённый Live v5 неизменны. Новый образ не собирать, пока он не сможет продвинуть аппаратную квалификацию. Не заменять RC2 и не повторять пробу v3.

## Checkpoint 19 · end-to-end kernel glue, доказуемый fill и render VM
- **DONE:** кандидатный owner связывает родные PCI/display/DMAR/DMA с BCS session; scanout берётся из удержанного отображения, а не от клиента, и перепроверяется после switch-away. MMIO в разрешённом диапазоне GGTT сам дважды проверяет PTE; допускаются только нулевые слова, включая транзакционную перепроверку до записи. Сохраняет чужую запись с present=0 и ненулевыми битами.
- **DONE:** отдельный Gen12.0 BCS `XY_COLOR_BLT` для 32-bit offscreen fill (в отличие от >=12.50 FAST_COLOR). Двойной допуск от engine profile и владельца. Source намеренно содержит инверсию цвета, поэтому программная подмена копированием не пройдёт. CPU cache операции теперь охватывают обе страницы каждого guarded source/destination.
- **DONE (независимо):** настоящий нативный B_FULL_LOCK render VM для частных BO и многотабличного PPGTT, bounds/alias/exclusion, CPU sync и удержание после публикации до retirement. Это не пользовательский Iris/DRM API. В экспериментальном app_server оптимизирован CPU поворот: потоковые записи только целых cache lines, частичные края через memcpy, sfence до следующего тайла. Это не GPU-composition и не доказательство FPS.
- **TEST RESULTS / BUILD STATUS:** локальные native offscreen и app_server ELF слинкованы. Linux UBSan: BAR/GGTT, RCS/BCS, нативная VM на эмулированном VM API, пиксельные guards, 16384 окна на SSE2 и scalar, видео adapter/pump. См. `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R3.txt`. Физических результатов и нового QEMU/ISO нет.
- **DEFECTS / IN PROGRESS:** нет положительного физически квалифицированного native provider, удерживающего режим VT-d/ACPI для N150, а также доказанного BCS cold execlists/retirement. Аппаратные 2D/3D, композиция и decode остаются заблокированы для публикации. Не подменять authority статусами PCI, QEMU, llvmpipe или CPU FFmpeg.
- **HYPOTHESES / NEXT STEPS:** чтобы открыть первый BCS copy/fill, связать защищённый remapper и сделать trusted cold/retire provider под единым владельцем; подтвердить состояние firmware и context на Chuwi в отдельном Live только когда эти механизмы смогут сработать. Для RCS/Iris и аппаратного видео нужны отдельные runtime engines, ABI и libva/iHD. Ни повтор v3, ни новый диагностический ISO не устраняют этот блокер.
- **RECOVERY:** штатный RC2 и Live v5 не изменены; не устанавливать кандидат, не загружать два Intel драйвера. Код и тесты сохранены на рабочей ветке, платный CI, Codex и Work не использованы.

## Checkpoint 20 · удержание VT-d со стороны ОС и запуск кандидатной проверки
- **DONE:** на стороне RenkuOS нативный ACPICA fence блокирует запись AML SystemMemory и GAS в оба DRHD, релевантные BAR/ECAM, AML PCI/config-port и управляемый переход сна на время аренды. Учитывает уже начатые операции и немедленно отзывает права при S5/reset, не лишая аварийного выключения. NativeVtdOwner соединяет его с внешним подтверждаемым владельцем firmware/прочих writers; удержание ACPI не принимается за исключение SMM или за IOMMU domain. Аренда без положительного внешнего владельца не допускает DMA.
- **DONE:** BCS проверяет аппаратные EIR/ESR, режим, idle/очередь отдельно от CSB и кадрового результата. Добавлен обратимый cold execlists mode (только маски режима и STOP_RING, если профиль квалифицирован; без GT-reset). Ранний detach не аннулирует доказательство позднего завершения. Версия исходников не подтверждает конкретные PAT/MOCS/индиректные WA N150.
- **DONE:** кандидатный Intel Extreme после публикации панели реально вызывает ограниченную `start → prepare → submit → poll → close` последовательность: фиксированный offscreen copy и независимый direct color fill, только если загружен отдельно квалифицированный kernel profile. Отсутствие профиля не портит видеовывод и не ведёт к MMIO/DMA writes. При неизвестном завершении временные ресурсы и module ref остаются на месте до перезагрузки. Read-only результат подготовлен для общего Desktop-отчёта; опции userspace не включают отправку.
- **DEFECTS / IN PROGRESS:** подтверждённого профиля железа в сборке нет: необходим firmware/writer hold, фактическое состояние BCS0 и надёжное teardown на 46D4. Физический запуск, Iris/3D, GPU композиция, libva/iHD и hardware decode не подтверждены.
- **TEST RESULTS / BUILD STATUS:** ACPI/PCI, candidate Intel Extreme, нативная связка BCS, драйвер и CLI отчёта слинкованы. Linux UBSan проверяет AML admission/in-flight/terminal и MMIO cold/retire. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R4.txt`. Не проводились новые QEMU, Chuwi, CI или сборка ISO.
- **HYPOTHESES / NEXT STEPS:** доказать применимость firmware и hardware engine на узнаваемой 46D4 без превращения чтения GSTS в допуск; сохранить тот же общий ABI видео/рендера для дальнейшей интеграции Mesa/iHD. Ни повтор v3, ни новый read-only ISO не проверят факт исполнения.
- **RECOVERY:** штатный RC2 и сохранённый v5 без изменений; кандидат отдельный и не ставится в установленную RenkuOS.

## Checkpoint 21 · нативные VA/FFmpeg и проверяемые GPU cache attributes
- **DONE · BCS:** под удержанным GT/render forcewake введена read-only проверка живого PAT0/PAT3, Global MOCS3 и L3 MOCS3, со сверкой до/после и липким отзывом после дрейфа. Приватный PPGTT использует проверенный UC PAT3; GGTT по-прежнему проверяет WB PAT0. Ни одного глобального PAT/MOCS store. Native guard не принимает таблицу другого драйвера без проверки и не подменяет профиль.
- **DONE · render:** CPU staging ABI получил process-owned read-only mapping закреплённого BO без утечки хвоста, со снятием mapped aliases перед освобождением. Старый ABI и capability сохраняются. Нативно слинкован, GPU DMA и submit пользователю недоступны; не Linux GEM.
- **DONE · media:** реальный libva 2.22.0 с SONAME/версией символов собран для RenkuOS. Native VA frontend проверяет дескриптор, 46D4 и флаги VM/context/retirement/media до создания дисплея; отвергает буферную лабораторию и не выбирает stock iHD. FFmpeg 6.1.5 native VA transport скомпилирован для H.264/HEVC/VP9/AV1, минимальные `libavutil.so.58` и `libavcodec.so.60` слинкованы отдельно. Media Kit штатные библиотеки не заменены. Falkon backend не изменён.
- **TEST RESULTS / BUILD STATUS:** native links и ELF NEEDED/SONAME PASS, host VA core negative/FD lifecycle PASS, Linux UBSan и emulated MMIO PASS. `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R5.txt`. Сборка не подтверждает VA device creation, Mesa/Iris, исполнение команд или декодирование. QEMU/Chuwi с новыми объектами не запускались.
- **IN PROGRESS / DEFECTS:** кандидатный BCS ждёт квалифицированный 46D4 firmware/engine профиль; программные ACPI/PAT проверки не доказывают, что прошивка удержана. Для аппаратного видео всё ещё нужны native runtime KMD, механизмы media engine и совместимый iHD/GmmLib. Не упаковывать stock Linux iHD или маленький FFmpeg как готовое обновление.
- **HYPOTHESES / NEXT STEPS:** доказать допустимый cold BCS0 с сохранением scanout, изолированный копирующий/заливающий запуск и retirement; затем validation RCS и рабочая таблица требований native KMD для Mesa/iHD. Один аппаратно полезный Live вместо повтора v3.
- **RECOVERY:** RC2 и сохранённый v5 остаются неизменными. Новый ISO не создан, CI/Work/платные сборки не использовались.

## Checkpoint 22 · модуль профиля 46D4 и аппаратная приёмка без ложного PASS
- **DONE:** реализован и слинкован `generic/n150_candidate_46d4_profile/v1`. Методы VT-d платформы связывают реальный epoch с DD/BAR/ECAM, DRHD из живого DMAR и выделенным GGTT диапазоном, проверяют удержание и защищённое освобождение. Самостоятельного положительного firmware контракта в сборке нет: профиль не выдаёт полномочия по снимку GSTS.
- **DONE:** устранён круг вокруг внешних callbacks «retired/visible». Нативные forcewake/PAT/BCS, EIR/ESR, стабильный idle и пустая очередь, свежие CSB, ordered breadcrumb, WB sync, данные, recheck scanout и корректная очистка вместе подтверждают итог. MMIO в переходе лишь задерживает вывод, видимая ошибка запрещает retirement.
- **DONE:** отдельный ABI отчёта v2: NOT_RUN, BLOCKED, RUNNING, HARDWARE_PASSED, FAILED, QUARANTINED; старый «complete» не засчитывается. Отсутствие профиля или частичный запуск не даёт PASS. PASS только после обоих реальных publish/verify и teardown.
- **TEST RESULTS / BUILD STATUS:** локальные native ELF и Linux UBSan PASS; хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R6.txt`. QEMU и физический N150 не запускались, штатный RC2 неизменён.
- **DEFECTS / IN PROGRESS:** модуль профиля не заменяет нижний platform contract, который должен реально исключать firmware/SMM и конкурирующих GPU/VT-d writers либо предоставлять квалифицированные нативные IOVA mappings. Аппаратные 2D/3D/композиция/декодирование **BLOCKED / NOT TESTED**.
- **HYPOTHESES / NEXT STEPS:** документированный аудит `experiments/run002/kernel/ADMISSION-46D4.md`. Проверка без доверенного нижнего владельца ничего не докажет о GPU; не делать повтор v2–v5. Независимые нативные media зависимости продолжаются отдельно.
- **RECOVERY:** не ослаблять AML/PCI/VT-d/engine barriers. При неизвестном завершении сохранять все mappings до перезагрузки. RC2 остаётся путём отката.

## Checkpoint 23 · 2D прямоугольники, удержание RCS и native GmmLib
- **DONE · 2D:** фиксированные offscreen copy/fill используют общий ограниченный упаковщик линейных 32-bit прямоугольников, разные pitches и строгие границы BO. Запрещены перекрывающиеся объекты, scanout и raw user batches. Это не новый compositor backend.
- **DONE · 3D:** приватные RCS PPGTT, ring и LRC теперь выделяются одним B_FULL_LOCK набором из 33 физических страниц под одной DMA-арендой. Без успешного context/GGTT bind arm запрещён; частичная запись сохраняет ledger, GGTT отзывается раньше DMA. Общая транзакция BCS/RCS проверяет все 17 RCS PTE, никогда не занимает ненулевой PTE даже с clear present. Исполнение шейдеров на GPU не утверждается.
- **DONE · media:** GmmLib 22.5.5 портирован и нативно слинкован с SONAME 12 и неисполняемым стеком. У upstream iHD 24.4.4 уже есть 46D4; точные зависимости Linux DRM→native KMD описаны в `experiments/run002/media/gmmlib/README.md`. Сохранены libva/FFmpeg; iHD ещё не портирован, H.264/HEVC/VP9/AV1 на GPU не запускались.
- **DONE · отчёт:** валидатор уточняет per-job result/verified и отказывает синтетическому foreign GPU в HARDWARE_PASSED; архивный отчёт не выдаёт полномочия. Старый «complete» не засчитывается.
- **TEST RESULTS / BUILD STATUS:** native offscreen и CLI отчёта, GmmLib и отдельный layout-smoke ELF слинкованы. Linux ADL-N NV12/P010 CPU layout PASS; UBSan, PTE rollback, 2D geometry и RCS pin fixtures PASS. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R7.txt`. QEMU/Chuwi с этими компонентами не запускались.
- **DEFECTS / IN PROGRESS:** нет нижнего платформенного контракта, который действительно держит VT-d/firmware/GT на 46D4; кандидат сообщает BLOCKED, не отправляет команды. Iris, GPU-композиция и iHD требуют нативного render/exec/fence и безопасного bring-up видеодвижков.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** проверить настоящий контракт с Chuwi или реализовать отдельный квалифицированный IOMMU domain; затем собрать один содержательный Live с аппаратными тестами. Рабочий RC2 и сохранённый v5 не изменены. Диагностический ISO, Codex, Work и платный CI не запускались.

## Checkpoint 24 · один холодный BCS0 запрос и точная граница VT-d
- **DONE:** два отдельных линейных участка copy/color в частном PPGTT с промежуточным canary, общим ordered completion и отдельной проверкой результатов. Одна загрузка ELSQ вместо повторной cold-привязки; нет reset и нового доступа к scanout. Неопределённый результат не освобождает память.
- **DONE:** воспроизведено расхождение elapsed_us=0 (31/32), исправлен Python classifier (32/32); нулевое время не допускает HARDWARE_PASSED. Проверен приложенный архив 16/16, OpenIndiana a40a4ea: 2 304 000 пикселей × 2 (CPU), 1542 синтетических ответа VA, статический iHD inventory 29+21. Эти тесты не выполняют DSI и GPU.
- **DONE:** конструктор отделённых VT-d SLPT формата legacy с отдельными ограничениями IOVA и host PA, правами RO/RW, без alias и self-map. Не устанавливает root/context и не объявляет владение. Разбор UEFI, IOMMU, PCI/ACPICA и GT: `experiments/run002/kernel/VTD-TAKEOVER.md`.
- **TEST RESULTS / BUILD STATUS:** локальные UBSan (включая разные отказы copy/fill, тайм-аут, повтор и закрытие) и нативная Jam линковка. SHA в `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R8.txt`. Физический запуск, новая QEMU загрузка и ISO не выполнялись.
- **DEFECTS / IN PROGRESS:** нет владельца установки/возврата отдельного IGD VT-d домена с сохранением RMRR и scanout. Ни DMA, ни физические 2D/RCS/Iris, композиция и decode ещё не разблокированы. Не использовать образ v5 как аппаратную квалификацию.
- **HYPOTHESES / NEXT STEPS:** проквалифицировать dedicated DRHD, scoped root/context и инвалидацию, собрать один кандидат с реально доступными операциями. Media/Falkon и GPU-композицию не засчитывать по зависимости или CPU-тестам.
- **RECOVERY:** RC2 `src`/`headers` и прежний образ не изменены; не загружать оба Intel драйвера, не трогать второй DRHD, BIOS и физическую установку.

## Checkpoint 25 · нативное закрепление таблиц VT-d и видеобуферы
- **DONE · DMA:** реальные B_FULL_LOCK таблицы legacy VT-d, отдельные PA для root/context и SLPT, ровно один requester 00:02.0, исключение alias с payload, обратимое удаление неподключённой области. Тест через эмулированный VM API: пять сбоев get_memory_map, ошибка освобождения, проверка всех остальных root/context entries. Native Jam PASS. В live remapper не устанавливались.
- **DONE · MediaPlayer:** повторная проверка срока кадра после ожидания/копирования, отдельный отказ слишком раннего/позднего кадра, проверка размера foreign buffer и освобождение предыдущего отображённого буфера согласно его фактическому владельцу. Stop/disconnect не должен передавать старый кадр; при отключении сначала убираются очередь и отображённый буфер, затем возврат группе. Это путь CPU/отображения, не VCS. Патч только для отдельной сборки Live. Граница late проверена на Linux, фактическое воспроизведение новым бинарником не запускалось.
- **DONE · GmmLib:** проверяются реальные offset и pitch обеих плоскостей NV12/P010 по четырём размерам. Linux PASS, RenkuOS layout-smoke ELF слинкован. Это описание линейной поверхности, а не аппаратные surfaces/tiling/CCS. iHD, Mesa Iris и Falkon не подключены.
- **TEST RESULTS / BUILD STATUS:** native offscreen/MediaPlayer/GmmLib PASS (линковка), полный Linux UBSan PASS; `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R9.txt`. QEMU и физический N150 не запускались с этим кодом. CI Run ID / Job ID: нет.
- **DEFECTS / IN PROGRESS:** нет квалифицированного boot-owner, которому разрешено активировать отдельный IGD DRHD, сохранить RMRR/scanout и проверить инвалидирование/откат. Приёмка 2D/3D/GPU-композиции/четырёх HW-кодеков не проведена.
- **HYPOTHESES / NEXT STEPS:** аппаратно полезный ISO требует надёжной границы activation/quiesce, теста отката и первой проверяемой BCS отправки. Само наличие pinned таблиц и компиляция не открывают путь. Не просить повтор старых проб.
- **RECOVERY:** RC2 `src`/`headers`, три бинарника и сохранённый v5 сверены. Другой репозиторий не изменён; платный CI, Codex и Work не использованы.

## Checkpoint 26 · contiguous RMRR, нативный DMA lease и реальное DMA в модели
- **DONE:** патч Team Lead интегрирован. Архив SHA 13/13 и исходные pins 40/40; старый лимит 4097/17408 дескрипторов воспроизведён. Непрерывное описание: 17408/17408 PTE, соседние пустые, 39 страниц с root/context; 512 эквивалентностей, 408618 листьев, 41 коллизия отклонена. Архивный дамп в Git/Live не включён.
- **DONE:** Candidate, NativeCopySession и NativeCopyController выбирают разрешённый ядром путь хранения DMA-эпохи. Строгий identity (TES 00/10/01/11 = Ready/Stale/Stale/Stale) сохранён, переведённая ветка принимает только собственный корень и проверенный IOVA. Seal до GGTT, точная защита PTE и удержание DMA до её возврата. RMRR/scanout строятся из удержанной свежей геометрии, слияние только совпадающих identity отображений.
- **DONE:** отдельный VT-d lifecycle (SRTP, регистровые context/IOTLB invalidate и drain, TES, отказ новых команд при потере владения, штатное восстановление исходного cold root). При сомнении остаются pinned payload/root. Второй DRHD вне записи. Тот же регистровый код прошёл QEMU EDU: DMA PA≠IOVA, restore; RO запись отклонена и дала карантин. Это QTest без драйвера N150 и без загрузки ОС.
- **TEST RESULTS / BUILD STATUS:** native локальная Jam, полный Linux UBSan, архивные ASan+UBSan (без LeakSanitizer), отдельно QEMU 10.0.13. См. `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R10.txt`.
- **DEFECTS / IN PROGRESS:** нет Chuwi provider `generic/n150_platform_46d4_contract/v2`. Не доказано владение старым DMA root, writers вне ОС, стабильность реального scanout/RMRR и безопасная парковка requester при переключении. BCS, RCS, Iris, app_server GPU composition и 4 аппаратных кодека не квалифицированы.
- **HYPOTHESES / NEXT STEPS:** доказать или реализовать перенос владения при загрузке, включая проверку памятных диапазонов прошивки, и тогда проверять реальное парное BCS0 в едином Live. Новый повтор диагностик отсутствующую гарантию не создаст.
- **RECOVERY:** RC2 исходники/бинарники и старый V5 неизменены. Нет новых ISO, установок, CI, Work или Codex.

## Checkpoint 27 · жёсткие права BCS и фактическая топология media/3D
- **DONE · DMA/2D:** выбранный host PA ограничен шириной актуального DMAR. Проверена принадлежность прежнего RTADDR boot-резерву; его страница не может стать BO, новой таблицей или частью допущенного отображения. Две страницы source BCS0 в translated режиме read-only; проверяются права при seal до GGTT и два независимых результата пары. Прямой режим не заявляет защиты VT-d.
- **DONE · 3D/media:** точное чтение GEOMETRY_DSS и VDBOX/VEBOX fuse words, BAR0 только read-only под удерживаемым GT wake. Отказ на чужой PCI ID, нестабильных/недоступных регистрах. Сохраняются физические индексы VCS0 и VCS2, не выдаётся codec support из fuse bits. Это нативная подготовка RCS/Iris/iHD, а не работа декодера.
- **TEST RESULTS / BUILD STATUS:** локальные Jam x86_64 и Linux UBSan PASS; без новой сборки ISO и без физического запуска. Фактическое QEMU EDU DMA и изоляция относятся к уже сохранённому checkpoint 26, а не к GPU. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R11.txt`.
- **DEFECTS / IN PROGRESS:** по-прежнему нужен квалифицированный провайдер загрузки Chuwi, который докажет исключение незаявленных DMA/GT writers, корректную сохранность старых таблиц, зарезервированной памяти, scanout и парковку при смене домена. Без этого 2D остаётся BLOCKED; 3D, Mesa, GPU-композиция, iHD и четыре аппаратных декодера также не готовы.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** встроить доказуемый boot handoff для точного 46D4 и квалифицировать пару BCS0 без смены установленной RC2. Не повторять старую диагностику и не отдавать образ, останавливающийся до GPU submit. Три оригинальных ELF и прежний v5 сохранены.

## Checkpoint 28 · EFI → ядро и проверка прежнего VT-d дерева
- **DONE · EFI:** ревью 19 файлов, target/source pins, ASan/UBSan replay. Патч на RenkuOS/Source 1bc93cc; локально собраны EFI x86_64, ядро и временный QA anyboot. BOOTX64.EFI в ESP побайтно совпал. Гость OVMF с новым EFI: valid, 10 записей / 3088 байт; со старым EFI: missing; со специально устаревшим ключом (наблюдаемый EFI_INVALID_PARAMETER + успешный повтор) и несовместимой версией карты: missing. Все три завершили сбор отчёта, чужой GPU отклонён, submission_enabled=0. Никаких физических адресов в новой строке отчёта.
- **DONE · DMA:** интегрирован BootReservationCheck в реальный translated acquire. Старые root/context/table pages проверяются до установки/возврата: полный ограниченный обход неактивного legacy дерева без чтения содержимого листовых страниц, признаки прежнего RTADDR, исключение из выдаваемых областей и exact read-back. Различаются наличие резерва и удержание со стороны firmware. Не снимать блокировку при несовпадении.
- **DONE · media:** FFmpeg copyback проверяет перекрытие Y/UV, переполнение указателя и выравнивание 10-bit плоскостей; допускает общую память у неперекрывающихся плоскостей. Нативный Media Kit plugin собран. Это защитная часть VA/iHD, не аппаратный decode.
- **TEST RESULTS / BUILD STATUS:** локальные Jam x86_64 и Linux UBSan PASS; OVMF QA не подтверждает N150. Хеши и точные измерения в experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R12.txt. Три бинарника RC2 сохранены, установленная система не тронута.
- **DEFECTS / IN PROGRESS:** подтверждённый нижний Chuwi generic/n150_platform_46d4_contract/v2 не зарегистрирован. Нужен проверенный независимый способ исключить SMM/других писателей и остановить неэкранные обращения на время смены домена, не прерывая текущий вывод. Резерв EFI и моментальный TES этого не доказывают. Физические 2D/RCS, Iris, GPU-композиция, iHD/H.264/HEVC/VP9/AV1 и Falkon не готовы.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** проверить документированную схему передачи полномочий для конкретной ревизии Chuwi, затем настоящий результат пары BCS0 и откат. Не предлагать временные OVMF образы владельцу. Рабочий поворот RC2, RC2 binaries, V5 и оригинальный репозиторий RenkuOS неизменны. GitHub Actions/Work/Codex не использованы.

## Checkpoint 29 · все страницы резерва и нативный отзыв пользовательского BO
- **DONE · DMA:** каждый PA внутри RMRR и scanout проверяется по спискам VM, а не только начало/конец. 17 408 страниц проверены на Linux, включён отдельный отказ при доступной VM странице внутри диапазона. Это локальная реализация, не обнаружение или доказательство резервов Chuwi.
- **DONE · render:** в нативном тесте CPU BO обнаружен отказ FREE после успешного read-only clone. Удаление выполнялось относительно kernel team вместо владельца отображения. Алиасы сначала отзываются, затем VM удаляет вид в адресном пространстве клиента, после этого освобождается исходная память. Повторный FREE отклоняется; добавлена проверка, что прежняя area больше недоступна.
- **TEST RESULTS / BUILD STATUS:** локальные Jam x86_64 + полный Linux UBSan PASS. Повторная одиночная OVMF загрузка: EFI valid, чужой GPU rejected, submission 0, CPU buffer-lab PASS после исправления, llvmpipe и четыре CPU Media Kit теста прошли. Это не GPU, Iris, VCS или аппаратные кодеки; сборки не использовали CI.
- **DEFECTS / IN PROGRESS:** подтверждение Chuwi firmware/GT custody, парковки движков и аппаратный результат с сохранением экрана всё ещё BLOCKED. RUN002 открыт. Временный QA образ не выдаётся как аппаратный Live.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** владелец v2 должен независимо подтверждать способность заморозить всех писателей выделенного DRHD и менять TES при сохранении проводимых образом обращений. Не подменять доказательство новым снимком. Оригинальный RC2/V5 остаются средством отката, исходники выпуска и установленная система не изменены.

## Checkpoint 30 · отказ на дрейфе VT-d и порядок BCS0
- **DONE · исправление Team Lead:** воспроизведено 49/121 и 7/11 на 140ed63; после патча 121/121 и 11/11. RTADDR/GSTS и параметры сверяются перед каждой записью; старые таблицы повторно проверяются после синхронизации, активации и возврата. Незавершённый или неоднозначный переход сохраняет области.
- **DONE · BCS0:** open/discover читают, но не снимают STOP_RING. Подготовка режима возможна только после seal; возврат HWSP/GGTT/режима идёт до переключения VT-d назад. Частично настроенный BCS0 отзывается и без записи GGTT. Не считать это остановкой физического GT или защитой от firmware.
- **TEST RESULTS / BUILD STATUS:** интеграция модели расширена до 17/17: парное копирование/заливка, пропущенная заливка, отсутствие CSB, потеря DMA, отмена до LOAD и отказ отката GGTT. Используется реальный код драйвера с моделью устройства/VM. Полный UBSan, локальная Jam x86_64 и оба QEMU EDU сценария PASS. См. experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R14.txt.
- **DEFECTS / IN PROGRESS:** нет квалифицированного Chuwi provider v2 для исключения независимых firmware/DMA/GT писателей и остановки физических запросов без потери scanout. Не выдавать EFI/RMRR/PMR snapshot, тесты QEMU или kernel scheduling fence за владение. Iris, GPU-композиция, iHD, аппаратные кодеки и Play/Falkon не квалифицированы.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** проверить конечную упаковку экспериментального кандидата отдельно от релизных бинарников, оставляя аппаратный запуск закрытым. Три оригинальные RC2 бинарника, настройки поворота и установленная система сохранены. Платный CI/Work/Codex не использованы.

## Checkpoint 31 · настоящий Live-состав проверен, найден дефект загрузки модулей
- **DONE · нативная загрузка:** первая упаковка отдельного Intel-кандидата реально вернула invalid_or_unavailable; ядро не находило подмодуль отчёта. Исправлены lookup-имена exercise/profile под фактический ELF generic/n150_offscreen_review. V2 остаётся отдельным обязательным провайдером. Кандидат больше не переводит пустой или частичный handoff в прямой DMA. Базовые тесты режима identity оставлены и проходят отдельно.
- **DONE · упаковка:** отбор экспериментального драйвера проверяет наличие автоматического отчёта. В последнем QA ISO BOOTX64.EFI совпал с нативной сборкой. Извлечённый haiku.hpkg содержит ровно один экспериментальный Intel kernel driver, оба RC2 accelerant и отчёт; старый Intel kernel driver отсутствует в пакете, но сохранён отдельно с исходным SHA-256. Сверены ELF.
- **TEST RESULTS / BUILD STATUS:** QEMU/OVMF загрузил именно этот QA ISO: EFI valid, чужой GPU rejected, candidate_execution=NOT_RUN, submission_enabled=0, capture=complete. CPU buffer-lab, llvmpipe и четыре коротких software Media Kit теста прошли. Итоговый Linux UBSan: 121/121 переходов, 18/18 интеграционных сценариев. Локальная Jam, без CI. SHA и результаты в experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R15.txt.
- **DEFECTS / IN PROGRESS:** подтверждённый generic/n150_platform_46d4_contract/v2 не готов; не зарегистрирован как выдающий полномочия. Нужен гарантированный механизм Chuwi для удаления независимых писателей к выделенному DRHD и удержания всех неэкранных запросов через переключение и откат при работающем scanout. На физическом N150 2D/3D/Iris/GPU-композиция и iHD не запущены; MediaPlayer/Falkon на hardware decode не проверены.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** сопоставить доказательства для точной версии прошивки, затем одна парная внеэкранная проверка BCS0, CSB, результат, GGTT/TES, вывод и корректный откат. QA ISO не раздавать как образ для аппаратной проверки. Установленный RC2/90° и старый V5 не изменены; не повторять старые замеры вместо подтверждения владения.

## Checkpoint 32 · исправление AW из независимого ревью 8e0c0fd
- **DONE**. 12/12 SHA256SUMS, 106/106 исходных Git blob. Отдельная проверка прежнего AW, выбор нового по живому CAP, только PML4[0], IOVA ниже 2^39. Сравнение заголовка VtdWalk.h после stage-source PASS.
- **TEST RESULTS**. Исходный тест 18/18. Расширенный 30/59 до исправления и 59/59 после. compare.sh сверил полный вывод и обратное применение. check.sh прошёл 19 программ, переходы 233/233. QEMU 10.0.13 EDU для AW=1 и AW=2 выполнил DMA PA≠IOVA и восстановление, в отдельных запусках запретил запись по RO и оставил ошибочный домен в карантине. Полный run-host-tests.sh PASS.
- **BUILD STATUS / IN PROGRESS**. Локальный Jam x86_64 в отдельном дереве 1bc93cc8, без CI. Первая попытка остановилась на отсутствии тегов shallow checkout и m4. Восстанавливаем сборку с записанной ревизией hrev60072+3340 и локальными инструментами.
- **DEFECTS / HYPOTHESES**. Прошлая версия требует отсутствующий модуль v2. CAP чужих N150 ничего не доказывает о Chuwi. Реальная аппаратная пара не запускалась.
- **NEXT STEPS / RECOVERY**. Реализовать узкий владелец выделенного DRHD и GT с отказом до переключения при неполном handoff. Поставлять отдельно от работающего RC2, сохранить поворот 90°.

## Checkpoint 33 · R16, последующее состояние репозитория
- **DONE / BUILD STATUS:** 1475a1edd685f8fcfc79f024f0d0f3e52c5be1c1 добавил Live-only поставщик v2 и отдельное парное упражнение; нативные ядро, EFI и USB. Подробности и результаты в RUN-LOG.md, записи R16-01…07.
- **TEST RESULTS / DEFECTS:** QEMU USB загрузил провайдер и отклонил сторонний GPU. Физических отправок нет; не путать с QTest EDU или программной отрисовкой.
- **HYPOTHESES / IN PROGRESS / NEXT STEPS / RECOVERY:** проверить безопасность и исполнимость на точной машине, оставив загрузку RC2 без USB. Режимы RCS, GPU-композиции и видеодекодирования не принимать без подтверждения движков.

## Checkpoint 34 · R17, запуск с наблюдаемой политикой кэша
- **DONE:** сверены 12/12 файлов архива; воспроизведены 106/106 git blobs, исходные 18/18, сравнение 30/59 → 59/59. Изменения a964e80 сохранены, повторного наложения нет. Выбор UC для PPGTT перенесён с шаблона i915 на живой кэш-профиль. Выбранный слот не переопределяется после подготовки. Проверка внешнего отчёта отвергает ложный HARDWARE_PASSED без фактических полей платформы, экрана и выбранного AW.
- **TEST RESULTS / BUILD STATUS:** локальная нативная Jam x86_64 на 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, Linux UBSan, QTest EDU AW 1 и 2. Для обоих AW реальный DMA в эмуляторе прошёл с PA≠IOVA и восстановлением, попытка записи в RO привела к отказу и сохранению корня. Это не выполнение BCS0.
- **DEFECTS / IN PROGRESS:** штатный RC2 физически подтверждён ранее; R17 на 46D4 ещё не запускался. Нужен замер живого допуска, парных BCS-команд, их CSB, данных и полного отката. На физическом устройстве RCS/Iris, GPU-композиция и iHD не подтверждены.
- **HYPOTHESES / NEXT STEPS:** переносить графические BO на постоянный процесс владения IGD, не делать захват VT-d частью отправки каждой команды. Первый физический эксперимент проверяет только BCS0. Условия холодного приёма остаются отказоустойчивыми; не обходить проверку firmware/GT при отказе.
- **RECOVERY:** установленный RC2, исходники релизного драйвера, три исходных бинарника и поворот 90° не изменены. Никаких CI, Codex или Work.
- **BUILD STATUS · финальная квалификация USB:** R17 с кодом 50b6871 загружен через QEMU xHCI/OVMF; EFI совпал с нативным загрузчиком, извлечённые экспериментальные драйвер и v2 совпали с нативными ELF. Старый Intel-драйвер в Live отсутствует; оба accelerant побайтово совпадают с RC2. Отчёт: modules=7f live_usb=1, NOT_RUN и не было отправок. [SHA и результаты](experiments/run002/evidence/R17-BUILD.txt). [Порядок первого физического запуска и отката](experiments/run002/boot/R17-LIVE-RU.md).

## CP36 WIP · 21.12.2026

**Published branch:** `fix/intel-extreme-n150`  
**Remote HEAD at checkpoint:** `4b4d132c6c508afc16782d64dc761aaacf1f8230`  
**Parent:** `ce472c1421f84c51572f0f53ff7bbd4de0068bb4`  
**CP35 base:** `6ad37a384037100e5f5d0fbecedf7a82af5bf10c`

Ветка содержит WIP CP36 TL-022/TL-020: typed predecessor refusal matrix; immutable first failure; separate native/cleanup/DMA/GPU diagnostic channels; v2 ABI with v1 prefix; strict ledger parser and regression fixtures. Path resolution for CP35 replay has a verified `--check-paths` pass (221 manifest entries + five review assets).

**Not yet qualified:** complete host tests on this exact branch SHA, native x86_64 module build, artifact inspection. CP35 baseline replay remains NOT_RUN until the complete baseline Git objects and review kit are available in a runner. Live ISO/QEMU push trigger is manual-only. No installation or hardware test.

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


## CP36 Run #24 — актуальная build qualification · 21.12.2026

GitHub Actions Run #24 / ID 50750119798 завершился SUCCESS на built source SHA `cfa9d6262ca5071b6479d209fc1af61c6925da2e`. CP36 host exit 0, CP35 replay exit 0/PASS, native build PASS, 8/8 ELF64 x86-64. Artifact `renku-n150-24`, ID 17415249807, 483803 bytes, ZIP SHA256 `5eebbb8b80e9e412b4afe69cc3fba49cc92d4d9110c3f96ef483dee87f2be526`; внутренние SHA256SUMS 69/69 PASS. Run #23 на SHA `576ef2a35ce68816ff070a0e1133ae05247698a8` был первой полной успешной сборкой; Run #24 повторил полную квалификацию на финальном SHA. Подробное доказательство: [CP36-NATIVE-RUN24.md](experiments/run002/evidence/CP36-NATIVE-RUN24.md).


## CP37-D / 22.12.2026 · Patch 01 source integration checkpoint

Patch 01 is the current integrated source block on top of `a6153d7e043641256c994bb825f0cc86fbd898d2`. Patch 02 (probe/regression tests) and Patch 03 (diagnostic ABI v3/CLI) remain pending until their own ordered commits. The staging correction preserves the accepted `environ` import and pinned revision fallback and writes the image-stage marker once only after the staging mutations have passed input checks. Static syntax checks were performed on the prepared overlay only; source staging was not run. No host tests/build/replay/Actions/QEMU/hardware actions were performed. Do not treat archive specialist PASS logs as current branch qualification.


## CP37-D / 22.12.2026 · Patch 02 integrated / qualification NOT RUN

Patch 01 staging/workflow/package sources and Patch 02 probe/report regression sources are now integrated. Patch 03 diagnostic ABI v3/CLI remains pending. Patch 02 tightens the guest negative-control transcript to the exact no-authority NOT_RUN state and adds missing-v1-version plus malformed transcript regressions. All new C++/Python tests remain NOT RUN; do not infer integrated PASS from independent specialist archive evidence.


## CP37-D Run #9 disposition and Stage 6 follow-up · 22.12.2026

The Team Lead accepted Run #9 Stage 0–5 as PASS. Stage 6 remains FAIL because the native build emits `haiku_loader.efi`, not a standalone `BOOTX64.EFI`; the latter exists only after ESP image construction. No package/ESP validator ran in Run #9. The next run must execute both and prove the extracted ESP loader equals the independently compiled native loader. R17 remains FAILED — DO NOT REPEAT. ISO remains unbooted; hardware review remains a separate authorization gate.


## Follow-up publication correction · 22.12.2026

The regression/documentation checkpoint `5bb637742ac6c0b3ff5322e7b5c75de306ad0130` did not contain the intended workflow blob update; remote inspection immediately detected that `n150-offline-pipeline.yml` still had the old `BOOTX64.EFI` search. That push started Run #10 (`51070783764`) against the old workflow snapshot. Run #10 is not a retest of the loader correction. A workflow-only follow-up commit now applies the loader discovery and unique diagnostic log names. The shared `n150-build` concurrency group preserves one active pipeline at a time; the next corrected run must be observed separately.


## CP37-D Run #11 result · 22.12.2026

Run #11 (`51071123841`, source `a4e0817ef0550bef93d3e82919a564c5af647969`) passed Host, CP35, source staging, native Jam/minimum-anyboot and output/RC2. Stage 6 generated/copied the ISO (`RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `e7bd6a61771d4fae30e3aa60cd1f2bf176ff3ffc610d45a3715520d6ac5dd95e`) and recorded native loader `os/generated.x86_64/objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi` (SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`). It then failed because `bfs_shell` could not resolve the generated build-time library `libroot_build.so` at `generated.x86_64/objects/linux/lib`. The HPKG and ESP validators did not execute; release artifact upload skipped. Follow-up exports the generated Linux build-library directory in `LD_LIBRARY_PATH` and corrects the ESP output redirection line. R17 remains FAILED — DO NOT REPEAT. ISO unbooted.

## CP37-D Run #12 result · 22.12.2026

Run #12 (`51074100415`, candidate `427f7e97a912fe13e8f7a3c809ac9ee4a40f6abb`) passed Host, CP35, source staging, native Jam/minimum-anyboot and native output/RC2. Stage 6 started `bfs_shell`, mounted the image and found the package, then failed while creating the host output `haiku.hpkg` through the fs_shell host-domain O_CREAT path. No HPKG verifier or ESP byte comparison ran; release artifact upload skipped. Follow-up pre-creates the empty host target with Bash so pinned fs_shell `cp` opens/truncates an existing file, copies the package bytes from the ISO, and then the script requires nonempty output. Run #12 remains Stage 6 FAIL; ISO generated but unqualified/unbooted.
## CP37-D Run #13 disposition · 22.12.2026

Run #13 (`51079692450`, SHA `580818e2f1840f0eb0ee98e2116bc58c5cea599b`) passed Stages 0–5 and failed at Stage 6 during `bfs_shell cp` to the host-side `haiku.hpkg`: `Failed to create ... No such file or directory`. The Bash pre-create workaround was present and its static host contract passed, but the fs_shell HostFSDomain still failed to open/create the target. Static HPKG and ESP validators did not run. ISO generated (`323813376` bytes, SHA-256 `4197069481b17df7e263d835c3934a960c0478914c37d1ad3313607e3b8e069e`), not uploaded or booted. Native loader hash `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`. Diagnostics artifact ID `17556992427`, size 988277, SHA-256 `a2d324976c538e48322e0c89e2deb3986598ca0b7b8bef93a088b82997bac70c`.

A source-only recovery candidate switches the fs_shell host working directory with `cd :$out` and uses a relative host target `:haiku.hpkg` in the same process. This avoids repeating the failed absolute target form. Runtime status remains unverified; no Actions run is launched from the `[skip ci]` commit.

## Latest correction · 23.12.2026

Branch head `999820764e9937489df4c21468e2a09a00286447` includes the stack patch and host tests. The next commit restores the exact known-good Stage 4 attribute quoting and includes `openProbe` in the native stack budget. The intermediate Run #21 did not qualify the patch; no valid patched native ELF or Live ISO exists yet. R17 and Run #19 are not to be repeated. Hardware acceptance remains NOT CLAIMED.

Run #24 stopped in host source-contract validation because its two command-line match regexes were over-escaped. Replacing them with exact stripped-line prefix counts; all downstream host differential/runtime checks and native stages remain unverified.

Run #25 host source contract passed. Differential probe regression passed: old stack frame 18,368 bytes; fixed frame 2,752 bytes for both BCS0 and full module variants; report v5 bytes identical across all mock scenarios; old build rejected by 4 KiB guard. Runtime CLI harness compile hit missing <cstdio> only. Re-run after test-only include correction. Native ELF/Live remain unqualified.

## Run #29 · native build PASS, native stack audit parser corrected

The pinned native Jam build and minimum-anyboot passed. The first native stack audit false-failed because it treated sign-extended negative RSP immediates as unsigned allocations. The five actual native ELF files from artifact `17598578905` were independently re-audited with signed stack-pointer tracking: probe frame 2,824 B, direct probe chain 3,080 B, openProbe frame 56 B and open-to-probe chain estimate 3,144 B; the maximum function frame in the other modules was 1,288 B, 1,288 B and 1,816 B. All are below 4 KiB. This is scoped ELF evidence and excludes imports, syscall callers and interrupt stack. Run #29 stopped before Stage 6, so there is no new Live ISO. The corrected scanner is committed separately for a clean sequential rerun.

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



## Current execution overlay — Runs #85–#87 · 2026-12-25

- Current exact branch HEAD: aa18dda0dae8e80d64f9237e5a61e106eafa20ee, parent d54bb2bd286db9fa3be76112d38f8d82aa2698fd.
- Run #87 / Actions 51675314702 uses that exact SHA. Stage0 PASS; pinned source checkout IN_PROGRESS at last check; Stage1–6 pending.
- Run #85 / Actions 51674361676: FAIL Stage1 compile at tests/run002_native_mmio.cpp:181, unused l3Regs; Stage2–6 skipped. Artifact 17803977431; ZIP SHA-256 cbd63365df22d45dcd0f2464f14561ba134d87bf90f803cbd30a23d8ef1bb5d2.
- Run #86 / Actions 51674721371: FAIL Stage1 inside the Linux-only VT-d integration flow mock. Cache-policy production tests, native MMIO, handoff and V4 provider tests passed. flow.cpp incorrectly prohibited display snapshot allocation while active VT-d root was installed; this is being repaired without allowing active DMA payload or SLPT allocation. Artifact 17804502348; ZIP SHA-256 5c684c7581f8ceb88ca6dca1304a5fff44cdaf82725da5e36b99b42b08bb4871.
- Run #87 changes only tests/run002-vtd-native/flow.cpp to distinguish the temporary display snapshot area from DMA/SLPT allocations and verify that the snapshot is released. No result yet.
- Run #84 Owner blocker remains open. No DMA transition, GPU submission, retirement, data verification or physical acceptance is claimed.


## Run #90 live state — 2026-12-25

- Exact source SHA: `7705ae5edef52e1c8caeb76910c62c01b8a7d5bd`; branch `fix/intel-extreme-n150`.
- Actions Run #90: `51676769046`; job `159742119425`.
- Stage0 repository integrity PASS.
- Pinned RenkuOS checkout and SHA verification PASS.
- Stage1 CP37-D BCS0 host qualification PASS.
- Stage2 CP35 immutable baseline replay PASS.
- Stage3 BCS0 source/image staging PASS.
- Stage4 native Jam targets/minimum-anyboot IN_PROGRESS at last check.
- Stage5 native inventory/RC2 PENDING; Stage6 HPKG/EFI/ESP/ISO PENDING.
- Run87 failure was LostPark provider case 4 after the display-snapshot fixture correction. Run88 failed test compilation due use of a Fixture member before type declaration. Run89 failed the static contract's literal substring expectation. Exact causes and artifacts are in RUN-LOG.md.
- Run84 Owner physical blocker remains OPEN; no DMA or GPU submission was performed.
