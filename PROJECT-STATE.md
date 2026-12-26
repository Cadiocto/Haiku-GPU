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

[№101 на Chuwi](experiments/run002/evidence/TL09-OWNER101.md) дошёл до рабочего стола и остановил упражнение до отправки. M1 открыта. Сейчас нужен механизм владения и выделения GGTT для BCS0. Дальнейшие цели по [M2–M8](experiments/run002/evidence/FULL-DRIVER-DELIVERY-ROADMAP.md) включают ускоренный 2D, композицию рабочего стола, RCS и Mesa Iris, VDBox и декодирование H.264, HEVC, VP9, AV1, плавное воспроизведение и комплексную проверку. Текущая сборка подтверждает только нативную сборку ограниченного пути BCS0.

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

Техническая приёмка образа завершена. Аппаратный результат ожидается.

На момент решения загрузок ISO, QEMU/OVMF и физических испытаний №93 нет. Проверка BCS0 может начаться до рабочего стола. Только отдельный Live USB на Chuwi MiniBook X N150 без установки, без изменения BIOS, SMAP и VT-d. Один запуск, остановка при первом сбое или неясном результате. Следующая точка — исходные RUN002, ROUTE при наличии и syslog либо фото первой ошибки от владельца. Отсутствие повторной паники №92, регистрация GOP, поворот, Copy, Fill и восстановление VT-d требуют проверки на ноутбуке. Подробности и критерии в RUN-LOG.md.

## 2026-12-26 · RUN002 / CP37-D · TL02 · BCS0 Live №93 собран, ожидается независимая проверка образа

[CP37-D BCS0 Offline Pipeline №93](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426), попытка 1, успешно. Источник сборки ea61158ef29da6b7bb40bfa09c5d893daecb6c65, дерево 517d1e312fbc9d33916d3644bdc00833ee2fff82. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17876818352) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17877296132) сверены с GitHub. RenkuOS-N150-BCS0-Live.iso, 323813376 байт. SHA-256 `d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851`.

105 контрольных сумм, ядро с GOP, 9/9 ELF, RC2, HPKG и ESP проверены на хосте. Документация после сборки отделена от исходного SHA. ISO_BOOT, QEMU_OVMF, PHYSICAL_GPU — NOT_RUN. Последний физический результат — SMAP PANIC №92. Не повторять №92. Следующий шаг — решение независимого TL по конкретному SHA-256 №93 и отдельный допуск владельца. Подробности в experiments/run002/evidence/TL02-BUILD.md.

---

## 2026-12-26 · RUN002 / CP37-D · TL02 · сверка поставленного ядра GOP

TL01 принят независимым TL на Linux. Владелец разрешил CI для незагруженного BCS0 Live. Принятое дерево 95b4452925c2ff3f639dd252ced07c2a29356f28 опубликовано в fix/intel-extreme-n150 как 869d535184e81ecf6489ce0f4d62f26ec1a3b074. В этом изменении добавлены контроль ядра в haiku.hpkg внутри ISO и диагностика post_vm и post_modules. Проверки хоста пройдены. Нативный результат ожидается. Последний физический результат #92 SMAP PANIC. Загрузка на Chuwi без отдельной приёмки конкретного SHA-256 закрыта.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 · возврат ссылок и итоговые регрессии

Локальные TL01 и A1 передаются на независимую техническую приёмку. Графический вывод RC2 и поворот сохранены в исходниках. Устранены воспроизводимые на Linux ложные допуски GOP, выдача работы после отзыва, противоречия диагностики и ложный успех при ошибке возврата ссылок. Проверено 32 сквозных сценария на моделях, в том числе одна публикация Copy + Fill, ошибки данных по отдельности и завершение после отзыва. BCS0 host, full host, CP35 и route дали rc=0.

**Физический статус без изменений.** Последний запуск #92 закончился SMAP PANIC. Ближайшая непроверенная граница — нативная компоновка и фактическая регистрация сервиса при загрузке точного ядра. Сохранены ограничения по платформе, памяти, прошивке, VT-d и допуску. Новые испытания требуют отдельного решения Project Owner после ревью.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 TEAM + A1 · интеграция на Linux

**Последний физический результат #92 остаётся SMAP PANIC.** Локальный родитель ed4e6b4 и штатные пути RC2 сохранены. Трансформация восьми файлов RenkuOS для кандидата вводит управление GOP до VM, проверку истории выдач и подтверждение экрана под той же арендой после проверки TES=0. Стенд с подготовленной панелью и программным устройством дошёл до раздельной проверки результатов и повёрнутого пользовательского вывода. Данные этого стенда относятся только к Linux.

Остаются проверка поздних ошибок освобождения, итоговый replay, независимое решение TL. Нативная линковка, реальные PTE, SMP/WC, доступность принятых диапазонов, аппаратный возврат VT-d, подтверждение BCS0 и изображения не проверены. M2–M7 отражены в [плане](experiments/run002/evidence/FULL-DRIVER-DELIVERY-ROADMAP.md). Разрешений на дальнейшие этапы нет.

---

## 2026-12-26 · RUN002 / CP37-D · локальный кандидат после #92

**Последний физический результат — #92 SMAP PANIC. BCS0 Copy + Fill на N150 не квалифицированы.** На основе `9d918c8958950957d04bda238fe0ca122ef23ce5` подготовлен локальный патч и стенды. Независимую приёмку проводит Technical Team Lead. Изменений в удалённой ветке от исполнителя нет.

Устранён воспроизводимый дефект флагов исходной области. Проверены отдельный RW-клон, сохранность кадра между окнами park, возвращение владения, V4 и остановка при неопределённости. Рабочий RC2 и поворот 1200×1920 → 1920×1200 сохранены в исходниках. У закреплённой ОС есть пишущая консоль GOP. Без доказанного исключения записи аппаратный путь остаётся закрытым.

Ближайшая цель M1 остаётся прежней. Затем нужны видимая 2D-композиция, 3D с Mesa Iris, декодирование и вывод H.264, HEVC, VP9, AV1. Эта точка не меняет готовность этих направлений. [Проверки, ограничения и восстановление](experiments/run002/evidence/CP37D-SMAP-HOST-2026-12-26.md).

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

# RenkuOS · Chuwi MiniBook X N150 · состояние проекта

## CP37-D Run #32 — старт расследования predecessor-root ownership · 23.12.2026

**Run #31 physical Live result: BLOCKED before DMA transition. Run #32 investigation IN_PROGRESS. No new physical boot authorized.**

- Owner evidence confirms device/PCI reserve/display attach/exercise entry succeeded; `CandidateBootExercise` returned `B_NOT_ALLOWED` (`-2147483633`) at first failure `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY`, stage `prior_efi_inventory`.
- Run #31 report: EFI inventory valid (11 records / 3,088 bytes) but `authority=none`; `cleanup_status=0`; `dma_transition=NOT_STARTED`; `gpu_submission=NONE`; `verification=NONE`. This is a pre-submit admission block, not a failed GPU job. `blocker_code=6` remains a separate unknown.
- Run #32 started at remote HEAD `61f60b244949daee047def0ade331d5734a5190e`; source implementation checkpoint remains `246d6e1f61703b5b5becda35f3c9fd2f8653a707`; pinned RenkuOS `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Current source audit lead: EFI collector selects only non-runtime Reserved/NVS; coverage checks descriptor classification; page preflight reads `vm_lookup_page()/PAGE_STATE_UNUSED`. Actual RTADDR descriptor type and allocator exclusivity are NOT YET PROVEN.
- No implementation changes, host tests, Run #32 build or ISO yet. Full source/EFI/VM audit and cross-platform research are in progress.
- Live journal: [CP37D-RUN32-LIVE-JOURNAL.md](experiments/run002/evidence/CP37D-RUN32-LIVE-JOURNAL.md) · Root ownership audit: [CP37D-RUN32-ROOT-OWNERSHIP-AUDIT.md](experiments/run002/evidence/CP37D-RUN32-ROOT-OWNERSHIP-AUDIT.md).

---

## АКТУАЛЬНОЕ СОСТОЯНИЕ — CP37-D Run #31 · 23.12.2026

**Source integration PASS · full-checkout host qualification PASS · offline BCS0 pipeline PASS · ISO OFFLINE-QUALIFIED / NOT BOOTED.**

- Последний source/code commit: `246d6e1f61703b5b5becda35f3c9fd2f8653a707` (parent `fc3b40f0f700c048a6ca8c551881e159ddba5472`). После него выполнены только документационные commits; source code checkpoint не менялся.
- Production branch: `fix/intel-extreme-n150`; RenkuOS pin: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Run #31 Actions `51342645595`: все offline stages 0–6 PASS. ISO `RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `df96a74b34e2a9f1133708a011e953af3a55782ca9ccdcca22f4f9dfa6c6fb94`.
- Full-checkout host suite: exit 0; 27 route fixtures; 14 incomplete/contradictory idle reports rejected; explicit `hardware=NOT_TESTED`.
- HPKG/RC2/native output/EFI/ESP/manifest: PASS. ESP logs retain two initial `fssh_open` errors for `BOOTX64.EFI`; fallback creation/copy and byte comparison with compiled loader passed.
- ISO boot, QEMU/OVMF and physical GPU are NOT RUN. Hardware acceptance is NOT CLAIMED. One physical attempt on CHUWI MiniBook X N150 / 8086:46D4 is already authorized in handoff order §10. Use the exact ISO hash and `experiments/run002/evidence/CP37D-RUN31-HARDWARE-CHECKLIST-RU.md`; no repeat after failure/hang without fresh explicit authorization.
- `blocker_code=6` and the historical Run #30 cause remain UNKNOWN. No BCS0 physical execution/retirement/data verification/restore is claimed. 2D/3D, Mesa/Iris/OpenGL, GPU compositor/rotation and hardware video decode remain NOT QUALIFIED.

[Run #31 offline evidence](experiments/run002/evidence/CP37D-RUN31-OFFLINE.md) · [Одноразовый аппаратный чек-лист](experiments/run002/evidence/CP37D-RUN31-HARDWARE-CHECKLIST-RU.md) · [RUN-LOG](RUN-LOG.md)

---

## CP37-D Run #19 · 23.12.2026 · RUN002 OPEN

**Физическая загрузка закончилась Double Fault. Приёмка провалена. BCS0 UNKNOWN. Установка HOLD.**

[Свидетельство владельца и разбор ELF](experiments/run002/evidence/CP37D-RUN19-OWNER.md) · [Журнал](RUN-LOG.md)

В обоих вариантах диагностического модуля исключён локальный CopyJob. На Linux x86_64 с заглушками расход стека probe по GCC снизился с 18368 до 2720 байт. Штатный набор хост-проверок прошёл. В нативном ядре изменение ещё не проверено. Далее нужны проверка нового ELF и обоих диагностических открытий в гостевой системе, включая итоговый отчёт. Повтор Run #19 и R17 не запрашивать. Нового разрешения на физическую загрузку нет.

## Предыдущие записи до получения данных Run #19


**RUN002 OPEN · CP37-D OFFLINE PIPELINE AUTHORIZED · RUN #17 STAGE 1 FAILED ON NEW CONTRACT ASSERTION · ABSOLUTE ATTRIBUTE-PATH FIX NOT YET EXECUTED · R17 hardware acceptance remains FAILED · 23.12.2026**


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

- Repository/branch: `Cadiocto/Haiku-GPU` / `fix/intel-extreme-n150`. During this audit the independently checked branch moved from `eb93d9a887da1dc015416661ec90be956dca2c5c` to source checkpoint [`55d88ab75c4ad4a69153d2ba7fb308581c022166`](https://github.com/Cadiocto/Haiku-GPU/commit/55d88ab75c4ad4a69153d2ba7fb308581c022166); the latter is a remote commit whose parent is `eb93d9a887da1dc015416661ec90be956dca2c5c`. This session did not create that source commit; it was already present when the ref was re-read.
- CP37-D ancestry: Patch 01 [`18b66c6c6497db2687976939520df3db5e6a8f83`](https://github.com/Cadiocto/Haiku-GPU/commit/18b66c6c6497db2687976939520df3db5e6a8f83) and Patch 02 [`eb93d9a887da1dc015416661ec90be956dca2c5c`](https://github.com/Cadiocto/Haiku-GPU/commit/eb93d9a887da1dc015416661ec90be956dca2c5c) are already in the branch history. Neither was reapplied.
- Patch 03 source integration is present at `55d88ab75c4ad4a69153d2ba7fb308581c022166`: separate read-only platform-report v3 module/ioctl, v3 snapshot validation, CLI reporting for unrepresentable v2 cleanup status, exact signed native status handling, immutable first-failure and retained-owner lifecycle guard. Regression source files and host-runner wiring are present but NOT RUN.
- ABI invariants: v1 remains 64 bytes and unchanged; v2 remains 112 bytes and unchanged; v3 is a separate 128-byte diagnostic extension with `cleanupReported` and reserved-field validation. Existing v1/v2 ioctl identifiers are retained; v3 uses `RENKU_N150_READ_PLATFORM_V3`.
- `INT32_MIN` is accepted as a genuine nonzero first-failure native status. A real cleanup `INT32_MIN` is distinguished from “not reported” only by v3 presence; the v2 diagnostic path fails closed with `B_BAD_DATA` when it cannot represent that distinction.
- Quarantine lifecycle: if platform custody is retained while local owner close returns `B_OK`, the effective teardown remains `B_BUSY`; owner/provider handles stay held and module uninitialization remains blocked. The candidate attempt remains one-shot; no retry or extra submission is introduced.
- Source-level review covered the v3 ABI/validation, provider callback bookkeeping, report module and CLI path, candidate close/unload path, the cleanup/translated-DMA release path, lifecycle/report fixtures, and the changed BCS0 staging/verifier sources. This is a source review only, not executable qualification.
- Pinned RenkuOS source remains `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. BCS0 remains restricted to the exact 8086:46D4 / subsystem 1E50:8039 / revision 0 path; stock RC2, installed RenkuOS, firmware and display rotation are not to be changed.
- Run #9 (`51065313718`, SHA `a1c5716b803c60d4aa40680105672a83dd61e243`) passed Host, CP35, BCS0 staging, native RenkuOS Jam build/minimum-anyboot and native output/RC2 qualification. Stage 6 failed only at EFI loader inventory: native `BOOTX64.EFI` was incorrectly searched for; the native output is `objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi`. HPKG and ESP validators were not invoked. The Run #9 ISO was copied and size/hash recorded in disposable output, but not released or booted. The follow-up changes native-loader discovery/argument, tests independent `check-esp.sh` byte comparison, preserves fail-fast HPKG/ESP calls and resolves case-insensitive duplicate build logs. Run #9 remains Stage 6 FAIL until a new full sequential run passes.
- Historical Run #35 (50875380114) and Run #34 (50870738703) remain failures of their respective earlier source revisions; they are not results for `55d88ab75c4ad4a69153d2ba7fb308581c022166`.
- **Hardware status:** R17 remains FAILED. No BCS0 hardware attempt was authorized or performed; do not repeat R17. Any future physical attempt requires separate Project Owner approval of the exact ISO filename and SHA-256, with one attempt only.


## РЕШЕНИЕ

**NOT READY.** Source work is published; qualification evidence is absent. Do not install or boot the candidate. Keep `main`, RC2 binaries, firmware and installed RenkuOS untouched.

## Следующий этап — CP37-D offline pipeline authorized

The Project Owner authorized sequential offline qualification through an unbooted BCS0-only Live ISO. The dedicated workflow `.github/workflows/n150-offline-pipeline.yml` runs on pushes only to `fix/intel-extreme-n150` and contains one serial job: host C++/Python/UBSan tests → CP35 replay → disposable pinned-source BCS0 staging → exact native Jam targets and minimum-anyboot → native ELF/RC2 checks → static HPKG and EFI/ESP verification → ISO hash and artifact publication.

The legacy `n150.yml` push trigger is disabled (manual-only) so a CP37-D push cannot launch the former CP37-C build concurrently. `n150-live.yml` remains manual-only and is not dispatched. The offline workflow contains no QEMU/OVMF installation, guest boot, CandidateBootExercise invocation, GPU submission or physical action.

First run status at this document revision: **PENDING**. Each stage must stop the sequence on failure and preserve logs/exit status. An ISO generated by this pipeline remains unbooted and is only eligible for a separate hardware review. R17 remains **FAILED — DO NOT REPEAT**. Physical execution still requires a separate Project Owner authorization naming the exact ISO filename and SHA-256.
## Архив предыдущих состояний

# RenkuOS • Intel Extreme N150 • RC2

## DONE
Ветка fix/intel-extreme-n150. Исходная ревизия RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.
В импорте 6e946720541c76fcbe74d6b9ceba782ad34d7323 проверены все 41 Git blob по UPSTREAM.txt.
Устройство 8086:46d4 с подсистемой 1e50:8039 получает отдельный режим при открытии драйвера.
До инициализации GART проверяются параметры загрузчика, область консоли, границы BAR2 и активная первичная плоскость Intel.
Модуль отображает только размер кадра, сохраняет аппаратные настройки и предоставляет собственный accelerant с одним B_RGB32 режимом.
Остальные платы используют исходный путь. Никакой записи в регистры дисплея из нового пути нет.

## IN PROGRESS
RUN002 открыт: добавлены нативное владение и связка BCS, но физическая отправка закрыта. В точном Live v5 QEMU подтвердил нативный pin/изоляцию буферов и программные GL/Media Kit; три бинарника RC2 совпадают. См. [RUN-STATE.md](RUN-STATE.md) и [квалификацию](experiments/run002/QUALIFICATION.md). На установленной RenkuOS владелец подтвердил первичный вывод RC2 и ручной поворот 90°. Это не проверка ускорения, повторных холодных стартов, ввода, сна или отката.

Checkpoint 24: BCS0 может проверять две независимые внеэкранные операции одним cold-контекстом и одной отправкой. Linux-проверки и нативная линковка пройдены, запуск 46D4 остаётся BLOCKED. Подготовлен конструктор отсоединённых таблиц VT-d; установки домена нет. См. [границу владения](experiments/run002/kernel/VTD-TAKEOVER.md).

Checkpoint 25: нативное закрепление отделённого legacy VT-d root/context/SLPT и проверка шага плюс смещений NV12/P010. MediaPlayer собран с повторной проверкой срока показа после ожидания и копирования, и освобождением буферов при отключении. Это не включает аппаратное декодирование.

Checkpoint 26: парный BCS0 больше не зависит от прямой адресации DMA. Нативный отдельный VT-d путь собран; тот же код переключил домен, выполнил DMA PA≠IOVA и вернул старый корень в QEMU/EDU. Физический допуск закрыт отсутствующим контрактом передачи владения Chuwi.

Checkpoint 27: источник BCS0 защищён от записи в отдельном домене, прежний корень VT-d исключён из новой памяти. Добавлено нативное чтение fuse-топологии RCS/VCS/VECS под владением GT. Наличие движков не включает Iris или iHD.

Checkpoint 28: EFI и ядро RenkuOS передают резервы успешной карты загрузки, подтверждено в госте OVMF. Нативный translated acquire сверяет живой DMAR, scanout и прежнее дерево VT-d. Передача полномочий и первая команда на физическом Chuwi остаются BLOCKED.

Checkpoint 29: проверяется весь резерв по VM; отзыв CPU BO после read-only клона исправлен и прошёл в QEMU. Нативный EFI и программные тесты не открывают аппаратный допуск.

Checkpoint 30: проверки состояния VT-d между командами и старых таблиц до/после активации; временный режим BCS0 теперь меняется после seal и возвращается до TES. 121 тест переключения, 17 сквозных модельных сценариев и QEMU EDU пройдены. Физический Chuwi остаётся BLOCKED.

Checkpoint 31: собран и проверен фактический состав отдельного кандидата. Исправлен путь загрузки подмодулей, OVMF отчёт NOT_RUN на чужом GPU, нулевая отправка. Chuwi остаётся BLOCKED до независимого firmware/GT handoff.

## DEFECTS
На штатном Live при нуле портов возможна замена поверхности на 1024x768 без перенастройки физического дисплея.
Старый журнал не позволяет установить состояние плоскости в момент сбоя. Автоматический fallback не проверен.

## HYPOTHESES
Панель уже настроена прошивкой. Предполагаются линейный 1200x1920 XRGB8888 и один активный primary plane.
60 Гц используются только как метаданные. Состояние отдельных GGTT PTE, DSI и действительная частота не измерены.

## TEST RESULTS
Linux PASS для tests/layout.cpp и python3 tests/hooks.py с подменой вызовов ОС, включая 1000 повторов установки режима.
Проверены отказ при повторной установке и отказ удаления изменённого модуля на макете тома Linux.
Физический вывод и ручная ротация RC2 — PASS в первоначальном тесте владельца по отчёту от 19.12.2026; ввод, восстановление и повторные циклы — NOT TESTED.

## NEXT STEPS
Сохранить проверенный intel_extreme_n150.accelerant; дальнейшие аппаратные испытания проводить на отдельно загружаемом кандидате, а не изменением рабочей установки.
Проверить журнал N150 при отказе. Динамическая DSI-инициализация, энергосбережение и GPU-ускорение остаются открытыми задачами.

## RECOVERY
Отключить тестовый носитель. Для удаления загрузиться с исходного носителя и запустить rollback из той же версии архива.

## BUILD STATUS
RenkuOS x86_64 driver build PASS. Baseline 50499808549, prototype 50500093195, RC2 50500405889.
Build SHA 7f37a995857d97157937f076dc76c5148ee702ea
[Actions](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50500405889)
[RC2](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50500405889/artifacts/17314902419)
ZIP sha256:e0d90a8efe94fbb769a9ee8c7dbd7a082deaa0e7898f89cd84cc72b86ac0bc05. Проверены SHA-256 архива и 10/10 записей.
В комплекте три ELF64 и тестовые скрипты. Драйвер собран отдельно. Статус Live ISO ниже.

## Live ISO • RC2 • 19.12.2026
Первые две попытки 50501085238 и 50502572668 остановились после сборки на правах доступа при проверке и копировании. Исправлен экспорт одного файла ISO.
[Run 50503716690](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50503716690) SUCCESS, job 155832462842, commit f268c82c25471c4937182ab6b0f7e83127d5db3f.
[RenkuOS-N150-RC2-Live.zip](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50503716690/artifacts/17315839270) • sha256:27fc7370a591e6cc065b316c6aea9e92de59da6b632bccc0988ffca8553faf84
RenkuOS-N150-RC2-x86_64-anyboot.iso • 690814976 bytes • SHA256 fa85b05ba7d77ccfc98af3b15b7234766115f0c69654e346a1d6c597192a850b
Контрольные суммы ZIP и ISO сверены после скачивания. Из BFS и HPKG прочитаны файлы внутри образа, проверена ссылка dev/graphics/intel_extreme.
- intel_extreme SHA256 4fbeb22eb915e263711c11ac7942e1b7b370df7025e0827453f6738fcae4aa61
- intel_extreme_n150.accelerant SHA256 6f279a1acce635da39331988c823aee0a705e9792f02d3ee63207db784820ef4

Совпадение RC2 подтверждено. QEMU pc TCG с CD, баннер ядра через 5 секунд, 60 секунд без наблюдаемых маркеров сбоя. Сам прогон QEMU не проверял UEFI USB или физическую панель. Отдельная более поздняя проверка владельцем подтвердила первичный вывод и ручной поворот RC2.
Для Live достаточно записать ISO как образ на отдельную флешку. Скрипт установки не нужен. При проблемах извлечь USB и загрузиться в прежнюю ОС.

## RUN002 · кандидат с раздельной загрузкой
- **DONE / BUILD STATUS:** добавлены реальная блокировка конфигурации/D0 в кандидатном PCI bus manager, взаимно исключающий выбор Intel-драйвера для Live, нативная связка HWSP/CSB с BCS0/GGTT и WB cache. Исходники RC2 и оригинальные релизные бинарники не изменены. Хеши отдельных нативных сборок: `experiments/run002/evidence/CANDIDATE-NATIVE-BUILD.txt`.
- **TEST RESULTS:** локальный Linux UBSan, media negotiation и переключение манифеста PASS. На физическом N150 ускорение ещё не проверено. Более ранний QEMU v5 относится только к сохранённому v5.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** общий PCI fence не гарантирует неизменность VT-d или ACPI; физическая защита scanout и контекст 46D4 требуют квалификации. RCS/Iris, desktop GPU и аппаратное декодирование не готовы.
- **NEXT STEPS / RECOVERY:** связать реальный MCFG/ECAM, GPU/DMA и ACPI с защищённой плоскостью и завершением BCS0; не ставить кандидат в рабочую RenkuOS. При дальнейших Live испытаниях обычный RC2 остаётся путём отката.

## RUN002 · сегмент PCI, защищённый scanout и контекст RCS
- **DONE / BUILD STATUS / TEST RESULTS:** локально слинкованы кандидатные ACPI MCFG/DMAR, PCI ECAM/D0, native scanout lease, BCS session и отдельный RCS context. Host UBSan и нативная сборка не считаются аппаратным приёмочным тестом; хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R2.txt`.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** расхождение PCI/ECAM, stolen, PTE или VT-d должно блокировать использование DMA. Независимая аппаратная аренда VT-d/ACPI и квалификация движков 46D4 ещё отсутствуют. Нет нового аппаратного запуска, Mesa Iris, GPU-композиции или VAAPI decode.
- **NEXT STEPS / RECOVERY:** завершить native firmware/engine ownership под отдельной загрузкой, затем один содержательный Live для проверки ускорения. Оригинальный RC2 и сохранённый ISO не тронуты.

## RUN002 · kernel owner, GGTT, solid BLT и многотабличная VM
- **DONE / BUILD STATUS / TEST RESULTS:** общая кандидатная связка владельца, проверка GGTT из реального MMIO интерфейса, отдельный 32-bit BCS color packet, native pinned render VM и ускоренный CPU staging поворота. Локальный Jam/UBSan PASS, SHA в `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R3.txt`. Это отдельные нативные компиляции; не новый ISO или физический запуск.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** без подтверждённых в первой квалификации VT-d/GT/engine полномочий работа с железом остаётся закрытой; нет рабочего Iris, GPU композиции или аппаратного video backend.
- **NEXT STEPS / RECOVERY:** продолжить реальный VT-d/ACPI и cold/retire owner до допуска BCS; собрать только содержательный Live с защищённым запуском. Рабочий RC2 и последний верифицированный Live v5 неизменны.

## RUN002 · ACPICA fence и жизненный цикл кандидатной проверки
- **DONE / BUILD STATUS / TEST RESULTS:** локально слинкованы реальный RenkuOS AML/PM fence, слой VT-d, cold BCS и автоматический copy/fill запуск в отдельном Intel Extreme при наличии квалифицированного kernel profile. Linux UBSan прошёл; контрольные суммы `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R4.txt`.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** никакой допустимый профиль firmware и состояния 46D4 не включён, следовательно ускорение ещё не включено. Аппаратные 2D/3D, композиция и video не подтверждены.
- **NEXT STEPS / RECOVERY:** проверить настоящего владельца firmware/GT, затем единый содержательный Live с аппаратной проверкой. Не изменять RC2 и не требовать повтор v3.

## RUN002 · native VA/FFmpeg и живой PAT/MOCS допуск
- **DONE / BUILD STATUS / TEST RESULTS:** локально слинкованы проверяемый BCS cache guard, CPU BO mapping, libva 2.22.0 и экспериментальные libavutil/libavcodec с native VA веткой четырёх кодеков. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R5.txt`. Это отдельные сборки, не физический запуск или новый ISO.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** запуск BCS остаётся закрыт без профиля физического 46D4. Media и Iris ждут реальный render/exec/fence KMD и перенос iHD; наличие ELF/VAAPI не является аппаратным pass.
- **NEXT STEPS / RECOVERY:** встроить проверяемый аппаратный provider в отдельный Live, только после этого давать владельцу носитель. Оригинальный RC2 без изменений.

## RUN002 · квалификация аппаратного профиля и ABI приёмки
- **DONE / BUILD STATUS / TEST RESULTS:** модуль профиля 46D4, независимые аппаратные условия retirement и явный v2 ledger местно слинкованы и проверены Linux UBSan. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R6.txt`.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** без нижнего платформенного контракта считаем запуск блокированным, а не успешным; физического PASS нет. Условия и источники `experiments/run002/kernel/ADMISSION-46D4.md`.
- **NEXT STEPS / RECOVERY:** построить реальный firmware/VT-d owner; один полезный кандидат Live после безопасного выпуска. Оригинальный RC2 не меняется.

## RUN002 · GmmLib, композиционные BLT и защищённая RCS память
- **DONE / BUILD STATUS / TEST RESULTS:** локально слинкованы RenkuOS GmmLib 22.5.5, ledger и нативные 2D/RCS компоненты. Linux layout/UBSan PASS, нативные SHA `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R7.txt`. Физического pass нет.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** настоящий VT-d/firmware authority остаётся обязательным для BCS; Iris/композиция/iHD и hardware decode не включены. Назначение upstream PCI 46D4 известно, но Linux DRM нельзя выдавать за RenkuOS transport.
- **NEXT STEPS / RECOVERY:** закончить нижний platform provider и один квалифицирующий Live, не присылать повторный снимок v3/v5. Исходные RC2 бинарники вне этого контура.

## RUN002 · глубина обхода VT-d
- **DONE / TEST RESULTS**. Патч Team Lead поверх 8e0c0fd интегрирован. Оба формата проходят Linux и QEMU/EDU при сохранении предела 39 бит. Нативная сборка начата в отдельной копии RenkuOS.
- **IN PROGRESS / NEXT STEPS**. Подключить платформенный модуль, остановку двигателей команд и автоматический отчёт к единственному Live-драйверу. Физических результатов нет. RC2 не меняется.

## R17 · Архитектурный пересмотр холодного Live
- Рабочая ветка продолжена с R16, а не с 8e0c0fd. Патч AW уже в a964e80; исходный архив и сравнение повторно проверены. Модуль платформы v2 не заменён макетом.
- Нативный BCS0 больше не требует размещения UC именно в PAT3. Частный PPGTT берёт стабильный UC из действующих слотов 1–3. GGTT PAT0 и MOCS3, защита памяти, порядок обратного перехода и исходный RC2 сохранены.
- [Разбор i915 и VT-d](experiments/run002/kernel/VTD-TAKEOVER.md#r17--какие-ограничения-не-относятся-к-требованиям-i915): стабильный домен ядра на весь срок владения IGD вместо переключения RTADDR для каждого задания. Холодный Live не получает полномочий на смену чужого активного домена.
- Проверка отчёта требует согласованной пары BCS, восстановления VT-d, подтверждённого экрана и формата таблиц. На физическом N150: BCS0 NOT_RUN; RCS/Iris, GPU-композиция, iHD и приложения на аппаратном пути NOT TESTED. Программные GL и декодирование не засчитываются.
- Финальный образ проверен с USB-загрузкой в QEMU: [контрольные суммы и состав](experiments/run002/evidence/R17-BUILD.txt). [Инструкция R17](experiments/run002/boot/R17-LIVE-RU.md) нужна только для первой физической проверки BCS0, не для установки.

## CP36 implementation WIP · 21.12.2026

Рабочая ветка `fix/intel-extreme-n150`, база CP35 `6ad37a384037100e5f5d0fbecedf7a82af5bf10c`.  
Публикация WIP: `4b4d132c6c508afc16782d64dc761aaacf1f8230` (parent `ce472c1421f84c51572f0f53ff7bbd4de0068bb4`). Добавлены typed VT-d predecessor failure reasons, immutable first-failure latch, отдельные cleanup/DMA/GPU state, v2 reporting ABI (112 bytes; v1 prefix 64 bytes), regression fixtures и ledger validator. Host suite для этого commit ещё не запущена; native build NOT_RUN.

Автоматический push-trigger Live ISO/QEMU выключен отдельным commit `ce472c1421f84c51572f0f53ff7bbd4de0068bb4`; Live workflow оставлен только для явного `workflow_dispatch`.

CP35 replay: исходный лог завершился FileNotFoundError до baseline. Manifest фактически расположен в `reference-kit/evidence/`, review patches и expected outputs — в `reference-kit/review/`. Исправлен путь в replay harness; extracted-kit `--check-paths` подтвердил 221 manifest entries и пять review assets. Полный baseline replay NOT_RUN: текущая среда не имеет локального Git object database/clean 221-file export. Ошибку пути не выдавать за baseline failure.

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


## CP36 execution checkpoint — run 18 failure and predecessor fixture correction

- Branch `fix/intel-extreme-n150`; run [50735117146](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50735117146), source `bcbdf77a067b88e518e75250ac0898edf9b77d1e`, failed in the host qualification step (exit 134).
- The zero-root negative case now passes the parser's `InvalidInput` precondition: the test passes root address 0. The independent 38-bit host-address-width rejection remains unchanged.
- The next negative case exposed a second malformed fixture. `(base+1)|1` is a root-table entry with the present bit set; the parser masks the low attribute bits and resolves it back to the already-read root page. That is a cycle/alias condition, not an invalid page address.
- Correction: the `InvalidPage` fixture now passes a raw, non-page-aligned root address `base+1`, which is rejected by the parser's page validation before the reader is called. Production parser code and fail-closed checks are unchanged.
- Run 18 had passed the earlier host suites and provider fixtures before the predecessor suite reached this assertion. CP35 replay and native RUN002 build were skipped because the complete host script did not exit 0.
- The initial zero-root fix is committed as `bcbdf77a067b88e518e75250ac0898edf9b77d1e` (parent `ac3748c6f7f0a1329215fb4f2ff15a27d0c6b01f)); this correction and the run-18 evidence are being committed separately. No Live/QEMU/physical test was run. Historical R17 remains FAILED.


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


## Актуальная CP36 qualification reference — Run #24 · 21.12.2026

Последняя и авторитетная build/host/replay/artifact qualification: GitHub Actions Run #24 (ID 50750119798), built source SHA `cfa9d6262ca5071b6479d209fc1af61c6925da2e`, artifact `renku-n150-24` (ID 17415249807). Host qualification exit 0, CP35 replay PASS, native build PASS, 8/8 ELF64 x86-64, artifact SHA256 и внутренние 69/69 checksum подтверждены. Run #23 (SHA `576ef2a35ce68816ff070a0e1133ae05247698a8`) остаётся первой успешной полной нативной сборкой и сохранён как историческая запись. Run #24 повторил полную квалификацию на финальном SHA; подробности и восемь хешей — [Run #24 evidence](experiments/run002/evidence/CP36-NATIVE-RUN24.md).

**Текущая граница:** CP36 build/host/replay/artifact qualification ACCEPTED; RUN002 hardware qualification OPEN; R17 hardware acceptance FAILED. Старые утверждения о неинтегрированных TL-020/TL-022 отражают статус соответствующего исторического этапа и не являются текущим состоянием. TL-020 прошёл host qualification; TL-022 прошёл host fixtures и native compilation, но physical runtime diagnostics ещё не проверены. Не повторять R17. Никаких Live/QEMU/physical/install действий в CP36 не выполнялось.


## CP37-D / 22.12.2026 · Patch 01 source integration checkpoint

Patch 01 is the current integrated source block on top of `a6153d7e043641256c994bb825f0cc86fbd898d2`. Patch 02 (probe/regression tests) and Patch 03 (diagnostic ABI v3/CLI) remain pending until their own ordered commits. The staging correction preserves the accepted `environ` import and pinned revision fallback and writes the image-stage marker once only after the staging mutations have passed input checks. Static syntax checks were performed on the prepared overlay only; source staging was not run. No host tests/build/replay/Actions/QEMU/hardware actions were performed. Do not treat archive specialist PASS logs as current branch qualification.


## CP37-D / 22.12.2026 · Patch 02 integrated / qualification NOT RUN

Patch 01 staging/workflow/package sources and Patch 02 probe/report regression sources are now integrated. Patch 03 diagnostic ABI v3/CLI remains pending. Patch 02 tightens the guest negative-control transcript to the exact no-authority NOT_RUN state and adds missing-v1-version plus malformed transcript regressions. All new C++/Python tests remain NOT RUN; do not infer integrated PASS from independent specialist archive evidence.


## CP37-D workflow publication correction · 22.12.2026

An intermediate commit (`5bb637742ac6c0b3ff5322e7b5c75de306ad0130`) published the new host regression and journal updates but accidentally retained the previous offline workflow blob. Remote verification caught this immediately. Run #10 (`51070783764`) was triggered on that intermediate commit and therefore does not contain the loader fix. The separate workflow correction replaces the native `BOOTX64.EFI` search with exact native `haiku_loader.efi` discovery and distinct full/inner diagnostic log names. The next corrected Actions run, not Run #10, is the Stage 6 retest.


## CP37-D Run #11 follow-up · 22.12.2026

Run #11 passed Host/CP35/staging/native build/output+RC2. Stage 6 discovered the native `haiku_loader.efi` (SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`) and generated/copied `RenkuOS-N150-BCS0-Live.iso` (`323813376` bytes; SHA-256 `e7bd6a61771d4fae30e3aa60cd1f2bf176ff3ffc610d45a3715520d6ac5dd95e`). It stopped before HPKG/ESP verification because `bfs_shell` lacked runtime access to `libroot_build.so` under `generated.x86_64/objects/linux/lib`. This is a Stage 6 tool environment issue, not native driver compilation. Workflow now exports the generated build-tools library path, preflights the file, and fixes the ESP command redirection. The ISO is not qualified or released and remains unbooted. R17 remains FAILED.

## CP37-D Run #12 follow-up · 22.12.2026

Run #12 passed Host/CP35/staging/native Jam/output+RC2. Stage 6 launched bfs_shell successfully, mounted BFS, found the package, then hit a host file create failure when writing `haiku.hpkg` via HostFSDomain `fssh_creat(O_CREAT)`. Pinned `command_cp.cpp` provides a normal existing-file route: when source and target are regular files, it opens the target with `O_RDWR|O_TRUNC` and copies bytes. The extraction helper now creates the empty output with host Bash first, then uses the unchanged BFS-shell copy into the existing file and checks that it is nonempty. HPKG and ESP verifiers did not run in Run #12. ISO `RenkuOS-N150-BCS0-Live.iso`: 323813376 bytes, SHA-256 `b031357a614a2235c4d22df39d595dabf492b98b6291796306b89ceccf7f4685`; loader SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`. Not qualified, not released, unbooted. R17 remains FAILED.
## CP37-D Run #13 — Stage 6 host-domain failure · 22.12.2026

Run #13 passed Host, CP35, source staging, native Jam/minimum-anyboot and native output/RC2, then failed at host-side package extraction in Stage 6. The prior `: > "$out/haiku.hpkg"` pre-create workaround is present in the tested commit, but `bfs_shell cp` still returned `Failed to create ... No such file or directory`. This disproves the assumption that Bash precreation alone makes the target usable through the fs_shell HostFSDomain. The exact failing internal subcall is not surfaced by current diagnostics.

Next source-only candidate performs `cd :$out` inside the same `bfs_shell` process and copies to relative target `:haiku.hpkg`; it retains pre-create and nonempty checks. This candidate is not yet runtime-qualified. Run #13 ISO `RenkuOS-N150-BCS0-Live.iso`: 323813376 bytes, SHA-256 `4197069481b17df7e263d835c3934a960c0478914c37d1ad3313607e3b8e069e`. Native loader SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`. Neither HPKG nor EFI/ESP validation ran; no ISO artifact upload, QEMU/OVMF or physical boot occurred. R17 remains FAILED.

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



## RUN #85–#87 — Gen12 cache-policy repair and VT-d park-test correction · 2026-12-25

Current branch checkpoint: aa18dda0dae8e80d64f9237e5a61e106eafa20ee (parent d54bb2bd286db9fa3be76112d38f8d82aa2698fd). Run #87 Actions 51675314702 is in progress from this exact SHA. Stage0 repository integrity passed; pinned RenkuOS checkout is in progress; Stage1–6 have not yet produced results.

Run #84 Owner hardware evidence remains BLOCKED before DMA/submission:
MEMORY_POLICY_REJECTED / acquire_policy / -2147483633 / cleanup=0 / DMA=NOT_STARTED / GPU_SUBMISSION=NONE / verification=NONE / outcome=BLOCKED.
The two MOCS3 samples are stable at 0x31; PAT0–3 are all 0x03; L3CC pair is 0x00170013. The Owner photo report also records successful BAR mappings, owner-held status and stable samples. These observations do not prove the register instance or its initialization state.

Run #85 implementation commit 24dbddfd67d8839c7ed8b04e561b140c3e7736c0 added a Gen12 table initialization lifecycle for 64 global MOCS entries, 8 GPU PAT entries and 32 L3CC pair registers; owner-gated all-engine quiesce; full snapshot/write/readback/restore; V4 evidence flags; PAT3 UC selection; and corrected VT-d park/unpark lifecycle. It changed 12 source/test files. Run #85 / Actions 51674361676 failed Stage1 at compile time only: tests/run002_native_mmio.cpp:181, unused l3Regs under -Werror. Stages2–6 were skipped. Evidence artifact 17803977431, ZIP SHA-256 cbd63365df22d45dcd0f2464f14561ba134d87bf90f803cbd30a23d8ef1bb5d2.

Run #86 test-only follow-up commit d54bb2bd286db9fa3be76112d38f8d82aa2698fd changed two tests: removed the unused pointer, wired the drift fixture to the required quiesce callbacks and added owner-loss-during-table-write quarantine coverage. Run #86 / Actions 51674721371 passed Stage0 and pinned checkout, compiled and passed the cache-policy production mock, native MMIO fixture, DmaSession handoff, and V4 provider tests, then failed in the separate tests/run002-vtd-native/flow.cpp fixture. The test mock's generic create_area() assertion incorrectly required !f.active for the display snapshot buffer used by the second all-engine park, while the new VT-d lifecycle correctly re-parks after the translated root is active and before restoring the predecessor. DMA data and SLPT allocation must still require inactive state. Stages2–6 were skipped. Evidence artifact 17804502348, ZIP SHA-256 5c684c7581f8ceb88ca6dca1304a5fff44cdaf82725da5e36b99b42b08bb4871.

Run #87 source checkpoint aa18dda0dae8e80d64f9237e5a61e106eafa20ee changes only tests/run002-vtd-native/flow.cpp: it tracks the display snapshot area independently, permits that bounded snapshot allocation while the translated root is active, and continues to reject DMA backing/SLPT allocation while active. The release fixture now requires the snapshot area to have been deleted. This is a mock-lifecycle correction, not a driver safety relaxation. No Stage1 result is available yet.

Upstream Gen12 reference: Linux i915 commit a79543c10b2022bbe6bc557a4c2f945f3b959e9e, files gt/intel_mocs.c, gt/intel_gt_regs.h, gt/intel_gtt.c, gt/intel_gtt.h, intel_uncore.c. Gen12 profile used by i915: MOCS3 0x05, PAT [3,1,2,0,3,3,3,3], LNCFCMOCS1 0x00100030; Gen12 PPGTT PAT bits remain at PTE[3], PTE[4], PTE[7]. For ADL-N Gen12 IP below 12.55, 0xB024 is the plain uncore GEN9_LNCFCMOCS(1) register, not XEHP MCR. i915 forcewake ranges identify 0x4000–0x51ff as GT and 0xB000–0xB3ff as render. These upstream semantics are source-qualified, not yet physical N150 qualification.

No new ISO exists. No physical CHUWI test was performed. No GPU submission, retirement or data verification is claimed. RC2, pinned RenkuOS source and workflow definitions are unchanged. The cache-policy and park lifecycle changes remain subject to the full Stage1–6 pipeline and a separate Owner-controlled physical qualification.


## RUN #87–#90 — test-model corrections and native qualification progress · 2026-12-25

Current branch source checkpoint for Run #90: `7705ae5edef52e1c8caeb76910c62c01b8a7d5bd`; Run #90 / Actions `51676769046` is executing this exact SHA. Stage0, pinned RenkuOS checkout/hash, Stage1 host suite, Stage2 CP35 replay and Stage3 source/image staging have passed. Stage4 native Jam/minimum-anyboot is in progress. Stage5–6 have not run yet.

Run #87 / Actions `51675314702`, source `aa18dda0dae8e80d64f9237e5a61e106eafa20ee`: the display snapshot allocator fixture was corrected; provider cases Cold and ChangedPicture passed, but LostPark (case 4) still failed. Artifact `17803563471`, ZIP SHA-256 `073a1424bad321fef6da9cc353dd309fc0e77878f4704ca2cb04d59a6cdbc0ce`.

Run #88 / Actions `51676064838`, source `cf47eaf309f04ba4e8614f66b8596d96c4b53877`: Stage1 compile stopped because `modelPost()` referenced the `Fixture::loseRcsStop` member before the Fixture type was declared. This was a test-model compile error; no Stage2–6. Artifact `17805047415`, ZIP SHA-256 `6f00285df31bfe9c269ff88f60d3b1ed7798eb80b369e776d0af36068bbe4d2b`.

Run #89 / Actions `51676439658`, source `264ff8eedf031e9c8b5334e7d32badb4fe5db253`: Stage1 failed in `tests/run002_bcs0_contract.py:382`, because the static test expected literal `!fCacheParkAttempted` while the production guard is `|| fCacheParkAttempted) return false;`. This is a stale string assertion; no runtime source behavior was changed in this attempt. Artifact `17803764140`, ZIP SHA-256 `774ea317f664766c15e23ab9c36f32645e25b19852b463088ad9c953bc8fe206`.

Run #90 / Actions `51676769046`, source `7705ae5edef52e1c8caeb76910c62c01b8a7d5bd`: the static contract now checks the actual early-return quarantine guard. Stage0 PASS; pinned source verification PASS; Stage1 CP37-D BCS0 host suite PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0 staging PASS; Stage4 native Jam/minimum-anyboot is still IN_PROGRESS at this checkpoint. No Stage5/6 result, native artifact inventory, HPKG, EFI/ESP or ISO is claimed yet.

The Run84 physical blocker remains: `MEMORY_POLICY_REJECTED/acquire_policy/-2147483633`, cleanup 0, DMA not started, no submission, no verification. The Run85 cache-table implementation has passed its production-path host fixtures in Run86/87 and is now included in the fully passing Stage1 of Run90; physical N150 register semantics and actual BCS0 command execution remain unqualified. No physical CHUWI test has been performed by this executor.
