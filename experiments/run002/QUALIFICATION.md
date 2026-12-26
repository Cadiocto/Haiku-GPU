## 2026-12-26 19:33 +05 · RUN002 CP37-D · TL08 · Офлайн-квалификация завершена, сборка Live

GitHub 49e0f57bce535dd6a97e544e5e6457b7cfc19bcf поверх 4d9350b781efa316940f5a275fb7eee8888222d6 и df00440d3525e909260b3320ba65e92b313f8a76. Сверены 595/595 файлов. Обе серии host прошли. Следом один CP37-D BCS0 Offline Pipeline и проверка обоих артефактов. Все образы HOLD до отдельного решения.

## 2026-12-26 19:30 +05 · RUN002 CP37-D · TL08 · Владение, ожидания и подтверждение результата

Объединил наблюдения времени GT, Media, Engine Park и VT-d. Добавил сверку окна выдачи, границы Busy и обязательное подтверждение семи позиций ядром. №97 и №98 HOLD. Следом завершаю обе хостовые серии и проверку анализаторов.

## 2026-12-26 19:17 +05 · RUN002 CP37-D · TL08 · Восстановление и воспроизведение

№97 и №98 остаются на HOLD. SHA-256 ISO №98 b83cdde6d482243ab3bfe26c02e7a400fd36100aba2cdd953f3fc995e6f5fb6b. Ветка fix/intel-extreme-n150, GitHub df00440d3525e909260b3320ba65e92b313f8a76. Начата интеграция ggtt-gate/v3. Следом проверка владения, времени, квитанции ядра и хостовая квалификация.

## 2026-12-26 17:59 +05 · TL07 · Live №98 собран, передан на независимую приёмку

[GitHub Actions №98](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51949677542) · [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51949677542/artifacts/17913610213) · [Доказательства](evidence/TL07-98-REVIEW/README.md). Исходники 53140a5fb808de7fefd1b05a94935b351f4ae0fa. ISO 323 813 376 байт, SHA-256 b83cdde6d482243ab3bfe26c02e7a400fd36100aba2cdd953f3fc995e6f5fb6b. Сборка и статическая проверка прошли. До независимого решения TL и владельца HARDWARE HOLD. №97 не загружать.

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

[Результат владельца](evidence/TL06-OWNER96.md) — два эпизода одного накопленного журнала, оба BLOCKED, plan_ggtt, 8/8 без плана в каждом, GPU NONE, DMA NOT_STARTED, очистка OK. База 675953dfe453373b2110ca389376147b10003baa. Новый приоритет — выделение GGTT с подтверждённым владельцем. №93–96 не повторять. Остальные аппаратные этапы ожидают допуска.

Сверены 11 файлов на диске. Исправить завершение опроса ROUTE по старой загрузке и недостающие зависимости Live. USB/FAT требуют отдельного разбора. Нет доказательства их причинной связи с отказом GGTT.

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

Проверка содержимого внутри защищённой операции дополняет исключительное право записи. Непрерывное исключение остальных писателей и фактическую задержку на устройстве ещё предстоит оценить. Успех модели не разрешает аппаратное ускорение.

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

[Итог аппаратной попытки и поздний отчёт](evidence/CP37D-RUN93-OWNER.md). SMAP включён, GOP 0/0, picture=equal. Поздний результат BLOCKED за 8,009491 с, startup=0, cleanup=OK. Отправка отсутствует, DMA не переключалась. V4 reason=none. Общий код MEMORY_POLICY_REJECTED скрывает точное место отказа. Следующий шаг — подготовка задания, GGTT и исправление автосбора. Допуск №93 использован.

## 2026-12-26 · RUN002 / CP37-D · TL02 · BCS0 Live №93 собран, ожидается независимая проверка образа

[CP37-D BCS0 Offline Pipeline №93](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426), попытка 1, успешно. Источник сборки ea61158ef29da6b7bb40bfa09c5d893daecb6c65, дерево 517d1e312fbc9d33916d3644bdc00833ee2fff82. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17876818352) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17877296132) сверены с GitHub. RenkuOS-N150-BCS0-Live.iso, 323813376 байт. SHA-256 `d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851`.

105 контрольных сумм, ядро с GOP, 9/9 ELF, RC2, HPKG и ESP проверены на хосте. Документация после сборки отделена от исходного SHA. ISO_BOOT, QEMU_OVMF, PHYSICAL_GPU — NOT_RUN. Последний физический результат — SMAP PANIC №92. Не повторять №92. Следующий шаг — решение независимого TL по конкретному SHA-256 №93 и отдельный допуск владельца. Подробности в experiments/run002/evidence/TL02-BUILD.md.

Jam подтвердил `objects/haiku/x86_64/release/system/kernel/revisioned/kernel_x86_64` в os/generated.x86_64. SHA-256 этого файла на Stage 5 и ядра из HPKG на Stage 6 и при повторном разборе ISO совпал — `2c941bd0353f44ea98c58f8dba1a0f0b0f2283dcc7757c5d7ac8c81abd40c370`. Проверены точка входа ELF64, три маркера GOP в PT_LOAD, определения службы и обеих фаз инициализации. В BFS том N150CandidateLab. Блок live-capture-bcs0.sh в UserBootscript совпал с исходником, запуск по initial_volumes_mounted указан однократно.

При повторном чтении без монтирования найден один системный haiku-r1~beta6_hrev60072_3340_dirty-1-x86_64.hpkg, SHA-256 90c752254a972a5f4169ad9dd7e1bc6aa0a0edc536ac03d8c43278c475bec074. Сверены 3467 путей, app_server, относительная ссылка на единственный intel_extreme_n150_candidate, отсутствие штатного intel_extreme и байты всех девяти целей. RC2 №24 — три эталона совпали, обе библиотеки ускорителя в пакете совпали побайтно. ELF, символы и зависимости проверены повторно. Максимальный фиксированный кадр 2824 байта, оценка openProbe → probe 3144 из 12288 байт. Импортированные функции, внешние вызовы и прерывания в оценку не входят.

В журнале fat_shell два открытия ещё не созданного выходного файла на хосте дали Bad file descriptor, затем штатное создание и cmp прошли. Прямое чтение цепочки FAT в ESP подтвердило EFI/BOOT/BOOTX64.EFI и SHA-256 собранного загрузчика `8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19`. Систему не загружали. ISO_BOOT=NOT_RUN, QEMU_OVMF=NOT_RUN, PHYSICAL_GPU=NOT_RUN, GOP_REAL_REGISTRATION=NOT_TESTED, HARDWARE_ACCEPTANCE=NOT_CLAIMED.

Физически остаются открытыми регистрация службы, отсутствие повторения SMAP PANIC №92, поворот RC2, состояние VT-d, выполнение и восстановление после единой отправки Copy + Fill с раздельной проверкой. До независимого решения по этому образу испытаний нет. 3D и декодирование не проверялись.

---

## 2026-12-26 · RUN002 / CP37-D · TL02 · сверка поставленного ядра GOP

TL01 принят независимым TL на Linux. Владелец разрешил CI для незагруженного BCS0 Live. Принятое дерево 95b4452925c2ff3f639dd252ced07c2a29356f28 опубликовано в fix/intel-extreme-n150 как 869d535184e81ecf6489ce0f4d62f26ec1a3b074. В этом изменении добавлены контроль ядра в haiku.hpkg внутри ISO и диагностика post_vm и post_modules. Проверки хоста пройдены. Нативный результат ожидается. Последний физический результат #92 SMAP PANIC. Загрузка на Chuwi без отдельной приёмки конкретного SHA-256 закрыта.

Stage 5 сохраняет SHA-256 независимого revisioned/kernel_x86_64 после minimum-anyboot. Stage 6 извлекает kernel_x86_64 из haiku.hpkg проверяемого ISO, сверяет хеш, формат, точку входа в исполняемый сегмент и три маркера в загружаемых сегментах. В debug.cpp обе ошибки инициализации при активной панели отзывают допуск до сообщения в журнал. Наличие строк не доказывает регистрацию.

На pin 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, module.cpp blob e8ef93c3d74895468e93687dca87820e1ccf8952, строки 2225–2237 и 2251–2294, B_KEEP_LOADED оставляет резидентную ссылку сверх ссылки вызывающего. После успешного qualified профиль владеет одной ссылкой контракта до uninit. Корректная отдача не обнуляет счётчик. Внешний put_module не возвращает статус uninit. Синтетическая ошибка вложенного put не воспроизводит штатный путь. Контракт и загрузчик модулей не менялись. Сохранены RC2, поворот, SMAP, VT-d, отдельные результаты единой пары и карантин.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 · возврат ссылок и итоговые регрессии

| Проверка | Результат хоста |
|---|---|
| Возврат ссылок | 9 отказов на 621fc88 ошибочно допускали успех. В текущем коде 3 отказа до публикации и 6 после дают карантин |
| Сквозной путь | 32 сценария через первое открытие, фактического владельца, подготовленный код панели и CLI. Синтетическое устройство в RAM |
| Регрессии | BCS0, полный набор, CP35, маршрут запуска последовательно rc=0 |
| Независимые решения | Ожидается ревью TL. Нативная сборка, QEMU, физический Live, установленная система и аппаратное исполнение не проверены |

---

## 2026-12-26 · RUN002 / CP37-D · TL01 TEAM + A1 · интеграция на Linux

| Проверка | Доказательство и предел |
|---|---|
| Панель | WC 0x10, GOP 0x30 в ядре, отдельный клон после share. Две порчи флагов остановлены до чтения |
| Консоль и VM | 27 сценариев, шесть отказов исходной реализации и восемь возвратов дефекта. На Linux подменены системные службы |
| DMA и GPU | Модель одной публикации, реальные построители команд и таблиц, симуляция перемещений и CSB. Успех 3/3, повреждение Copy 3/2, Fill 3/1. Пара с неопределённым LOAD остаётся в карантине 0/0 |
| Диагностика | Каналы V1–V4 сохранены. Отдельная причина отказа экрана, CLI 2 для противоречий. Состояние VERIFIED допустимо с нулевой маской при позднем отказе экрана |
| Цель | Текущая проверка ограничена хостом. Успех модели не даёт разрешения. Последний физический исход #92 без изменений |

---

## 2026-12-26 · RUN002 / CP37-D · локальный кандидат после #92

| Уровень | Зафиксированный результат |
|---|---|
| История | #92 завершил CI, затем физический SMAP PANIC. Результат #84 по MOCS3 отдельный |
| Доступ к панели | Старый #92 и база 0x03 → rc=92 до чтения. Кандидат 0x10 → rc=0. Возвращённый дефект → 92 |
| RAM и клон | 2250 страниц, 2 304 000 слов, 6 изменений, 35 сценариев, из них 14 с PROT_NONE |
| Управление и отчёт | 35 сценариев поставщика в модели, включая 4 через CandidateBootExercise. Правильный отказ читается, противоречия отбрасываются |
| Кэш и VT-d | Отказ каждой из 104 записей проверен с возвратом при живом владении. Утрата владения удерживает ресурсы. 233/233 синтетических перехода |
| Регрессии | BCS0 host, full host и CP35 вернули 0. Нового нативного результата нет |
| Аппаратура | **HOLD**. GOP имеет право записи. Работа BCS0, 2D, композиции, Mesa Iris и декодирования на целевой машине не доказана |

[Подробности проверки](evidence/CP37D-SMAP-HOST-2026-12-26.md).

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



# CURRENT QUALIFICATION OVERLAY — AFTER OWNER PHYSICAL RUN #92

This overlay supersedes older IN_PROGRESS and owner-boot-pending summaries without deleting history. Run #92 CI remains a successful offline BCS0 build; the later owner physical attempt is a separate SMAP panic.

| Workstream | Latest truthful status | Evidence | Closure criterion |
|---|---|---|---|
| Repository / pin integrity | PASS at Run #92 build SHA; physical update is docs-only | Stage0, pinned source | Keep branch and pin verified for each change |
| Host/model qualification | PASS in Run #92 | Stage1 BCS0 + full-project host suites; CXX_UBSAN/Python PASS | Add production-path SMAP/panel-area regression |
| Native BCS0 build / minimum-anyboot | PASS for `d21536d...` | Run #92 Stage4 | Rebuild only after approved code fix |
| RC2 immutable comparison | PASS offline: baseline 3/3; accelerants 2/2 identical | Run #92 Stage5; RC2 untouched | Retain exact binary match in future qualification |
| HPKG / EFI / ESP / ISO | PASS offline; ISO physically panicked | Run #92 Stage6 and ISO hash report | Rebuild after fix; separate physical authorization |
| M0 ownership / VT-d / cache / forcewake | Substantial code/host tests; physical Run #92 panicked in cache-policy quiesce; transition and cleanup UNKNOWN | #84 cache refusal; #85 table lifecycle; #90 host PASS; #92 stack | Supervisor-only picture path, lifecycle proof, then owner-controlled hardware evidence |
| M1 BCS0 copy/fill | Native code builds; physical submit/retire/data result NOT ESTABLISHED | No successful physical BCS0 submit record in #92 photo | Real submit, publication proof, retirement and pixel verification |
| M2 full 2D | PARTIAL / NOT DELIVERED | Partial XRGB8888 fill/copy only | Complete accelerant API/format/clipping/overlap/sync/lifecycle and physical tests |
| M3 display/composition | NOT QUALIFIED | display-owner and scanout helpers; no accepted app_server composition/present | Real desktop composition, modes/present/pageflip/fences and recovery tests |
| Rotation / 90° policy | Existing policy preserved; accelerated output not physically qualified | Existing source/patch and host evidence only | Prove complete presentation/rotation path without changing owner policy |
| M4 RCS/3D | NOT DELIVERED / NOT HARDWARE QUALIFIED | Context/PPGTT/staging and synthetic host models only | Real RCS submit/retire, parser/engine safety, shader/image correctness, reset/quarantine |
| M5 Mesa Iris/OpenGL | NOT DELIVERED | No accepted RenkuOS Iris winsys/kernel userspace ABI | Stable BO/VM/exec/sync ABI, Iris build, real GL context/shader test |
| M6 H.264 / HEVC / VP9 / AV1 decode | NOT DELIVERED / NOT HARDWARE QUALIFIED | VAAPI/FFmpeg helpers only; no accepted VCS/VDBox command engine | Prove engine/firmware, codec support, submit/retire and decoded output separately per codec |
| M7 Media Kit / playback | NOT DELIVERED | No qualified hardware decode-to-display path | Media Kit integration, end-to-end playback, frame/CPU/drop metrics |
| M8 recovery / soak / release | NOT DELIVERED | No physically accepted image or sustained workload | Reset, modeset, suspend/resume, recovery, memory pressure, soak and reproducible full-stack release |

Source presence, host mocks, native ELF, HPKG and ISO creation do not qualify a hardware capability. Each claim requires real engine/workload evidence, correct output, completion/retirement and safe cleanup on the exact target. No such BCS0 result is established by the Run #92 panic.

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

# Qualification current state — Run #84 final · 2026-12-25

Run #84 / Actions 51631553376 completed SUCCESS against source SHA 6791affc2d567e61c7f335d0e54d21e1857015cc (pinned RenkuOS SHA 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d). All offline Stages 0–6 PASS: Stage1 BCS0 host and full-project host; Stage2 CP35 baseline; Stage3 BCS0 staging; Stage4 native Jam/minimum-anyboot; Stage5 native inventory/RC2; Stage6 static HPKG/EFI/ESP/ISO. Workflow/job ended 2026-12-24 17:22:31 UTC.

Native outputs: ELF64 x86-64 9/9; RC2 baseline 3/3 matched; RC2 accelerants 2/2 identical; native stack audit PASS. HPKG PASS, app_server preserved, stock kernel driver absent. EFI/ESP PASS, BOOTX64.EFI matches compiled loader. ISO generation PASS.

ISO: RenkuOS-N150-BCS0-Live-84.iso; 323,813,376 bytes; SHA-256 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf.
ISO artifact 17786348843; ZIP SHA-256 032cb5faa81b10e6e2038ef7f6abdd3f3a8e17db9227e4d575aec5b35974dd54.
Diagnostics artifact 17787631200; ZIP SHA-256 a21be95b29b89d94c8d66f0220473502adb1b0e80f3895ffe7157827f08043e5.
Downloaded ZIP hashes and SHA-256 of ISO streamed from the ISO artifact were independently verified.

Strict limits: ISO boot NOT_RUN; QEMU/OVMF NOT_RUN; physical CHUWI GPU test NOT_RUN; hardware acceptance NOT_CLAIMED; hardware 2D/3D, Mesa/Iris/OpenGL and hardware media decode NOT_QUALIFIED. This is a successful offline BCS0-only qualification, not full driver acceptance.

Last Owner physical blocker remains Run66 MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE; verification NONE; outcome BLOCKED. The blocker stays open until Project Owner boots ISO #84 and returns the read-only n150-report plus full candidate-report V1/V2/V3/V4. V4 reason/stage/item, valid flags, mapping/native statuses, owner/sample stability, selected PAT, VM MOCS/PAT/L3CC state, both samples and cleanup fields are required. No physical test was run by this executor; future DMA or GPU submission requires separate explicit Owner approval.

# Current qualification overlay — 2026-12-24 17:13 UTC

Run #84 / Actions 51631553376, source 6791affc2d567e61c7f335d0e54d21e1857015cc: Stage0 and pinned checkout/hash verification PASS; Stage1 CP37-D BCS0 and full-project host suites PASS; Stage2 CP35 immutable replay PASS; Stage3 BCS0 source/image staging PASS; Stage4 native Jam/minimum-anyboot IN_PROGRESS since 17:11:53 UTC; Stage5–6 pending. Source fix removes duplicate/unpaired V4 acquire/release helpers. No native image or ISO result yet.



## Run #84 checkpoint — Stage1–3 PASS; Stage4 IN_PROGRESS · 2026-12-24

- Source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; parent: db3332eca6ebc00c7b1652f939bddc944a0387ee. Run #84 is pinned to this exact source SHA.
- Actions Run #84: 51631553376; job 159591846793.
- Verified Actions step outcomes and completion times: Stage0 repository integrity PASS (17:09:51 UTC); pinned RenkuOS checkout PASS (17:09:51–17:10:17); pinned SHA verification PASS (17:10:17); Stage1 BCS0 host + full-project host PASS (17:10:17–17:11:10); Stage2 CP35 immutable baseline replay PASS (17:11:10–17:11:52); Stage3 disposable BCS0 source/image staging PASS (17:11:52–17:11:53); Stage4 native Jam targets/minimum-anyboot IN_PROGRESS since 17:11:53; Stages5–6 pending.
- Exact host commands: `bash experiments/run002/run-bcs0-host-tests.sh` and `bash experiments/run002/run-host-tests.sh`; both passed in Run84. Stage4 exact targets: nine registered BCS0 Jam targets via `jam -q -j4`, followed by `jam -q -j4 @minimum-anyboot`. No native compile result yet.
- Run83 failure/fix are recorded immediately above. Run84 removed obsolete `status_t acquirePlatformReportV4(void*,n150_platform_report_v4_info**)` and `void releasePlatformReportV4(void*)`; only cookie-scoped typed `status_t` callback pair remains. Regression assertions are in `tests/run002_platform_provider_v4.py`.
- At 17:13 UTC Actions still reports Stage4 active. No Stage4 output/error, Stage5–6 result, native image, HPKG, EFI/ESP, ISO or physical test is claimed.
- The branch now has documentation-only commit `800bd8b552073345eeafb4aa900921d09d878e70` after the source commit; the workflow run remains pinned to `6791affc2d567e61c7f335d0e54d21e1857015cc`.

# Current qualification overlay — 2026-12-24 17:09 UTC

Run #83 / Actions 51630512626 passed Stage0, pinned source verification, Stage1 BCS0 and full-project host suites, Stage2 CP35 replay and Stage3 source staging. Stage4 native Jam/minimum-anyboot failed compiling Run002ReportDriver.cpp because an obsolete void releasePlatformReportV4 overload conflicted with the status_t callback required by PlatformReportAccess.h. Artifact #17786807458 (75,839 bytes), SHA-256 57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936; downloaded hash matched.

Run #84 / Actions 51631553376, source 6791affc2d567e61c7f335d0e54d21e1857015cc, job 159591846793: Stage0 PASS; pinned source checkout IN_PROGRESS at 17:09 UTC; further stages pending. The source fix removes the unpaired V4 helpers and adds static regression checks to tests/run002_platform_provider_v4.py. No native build result yet.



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

# Current qualification overlay — 2026-12-24 17:05 UTC

Run #83 / Actions 51630512626: Stage0 PASS; pinned RenkuOS checkout/verification PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0-only source/image staging PASS; Stage4 native Jam/minimum-anyboot IN_PROGRESS; Stage5–6 pending. No new native output/ISO or hardware result yet.



## Run #83 checkpoint — Stage2 and Stage3 PASS; Stage4 IN_PROGRESS · 2026-12-24 17:05 UTC

- Source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf; Actions 51630512626; job 159588363476.
- Verified job steps: Stage0 PASS; pinned RenkuOS checkout/verification PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 disposable BCS0 source/image staging PASS; Stage4 native BCS0 Jam/minimum-anyboot IN_PROGRESS; Stage5–6 pending.
- This is the first return to Stage4 after the consecutive Stage1 failures in Runs #71–82. No Jam target completion, native output inventory, HPKG, EFI/ESP, ISO or hardware qualification is yet claimed.
- No Actions artifact was listed at the previous check; later-stage output has not been published yet.

# Current qualification overlay — 2026-12-24 17:04 UTC

Run #83 / Actions 51630512626 source 4426dbf1bbf714d4759313f10dc643ef0dc46edf: Stage0, pinned RenkuOS checkout and verification PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay IN_PROGRESS; Stages3–6 pending. The report versioning, route-host and strict parser regressions all passed in Stage1. No native image/ISO or hardware result yet. Latest Owner physical report remains Run66 MEMORY_POLICY_REJECTED before DMA/submission.



## Run #83 — Stage1 PASS; Stage2 IN_PROGRESS · 2026-12-24

- Source SHA 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2; Actions 51630512626; job 159588363476.
- Stage0 repository integrity PASS; pinned RenkuOS checkout PASS; pinned source verification PASS; Stage1 CP37-D BCS0 host qualification PASS. Stage2 CP35 immutable baseline replay is IN_PROGRESS at the 17:04 UTC checkpoint; Stages3–6 pending. No final result or artifact is claimed.
- The Stage1 run completed the report process, V4 provider/NativeCachePolicy and handoff fixtures, translated-DMA host flow, synthetic VT-d predecessor matrix, reservation policy checks, probe stack regression, read-only diagnostic-open V1–V4, route-host V1–V4 and strict classify-report idle validation.
- Exact Stage1 command: bash experiments/run002/run-bcs0-host-tests.sh. No physical reads, DMA transition or GPU submission was performed; all relevant checks are host/synthetic.
- Run82 first failure was a stale fixed-offset parser assumption after V3 insertion; Run83 replaced positional selection with unique prefix records and explicit V1/V2/V3 consistency.
- Current branch has a documentation-only commit 24a728ababd78552ad14269e8d696c17ad475dd2 after the qualified source SHA; workflow remains pinned to 4426dbf1bbf714d4759313f10dc643ef0dc46edf.

# Current qualification overlay — 2026-12-24 17:03 UTC

Run #83 / Actions 51630512626 uses source 4426dbf1bbf714d4759313f10dc643ef0dc46edf. Stage0 PASS; pinned RenkuOS checkout IN_PROGRESS; Stage1–6 pending. Run82 passed the diagnostic-open and route-host V3/V4 fixtures, then the classify-report parser failed because its fixed negative line offsets had not been updated after V3 insertion. Run83 changes the parser to locate unique records by prefix and enforce V1/V2/V3 consistency. Latest physical Owner evidence remains Run66 MEMORY_POLICY_REJECTED before DMA/submission.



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

# Current qualification overlay — 2026-12-24 17:00 UTC

Run #82 / Actions 51630000517 uses source bcdc2788dd2dedc166b119529b090feced6af028. Stage0 PASS; pinned RenkuOS checkout IN_PROGRESS; Stage1–6 pending. Run81 corrected the diagnostic-open fixture and passed that test, then failed at route-host.cpp:266 because that wrapper accepted only V2 and did not model the production CLI's V3/V4 ioctl requests. Run82 updates that route fixture with versioned V3/V4 snapshots and validators. Latest physical Owner evidence remains Run66 MEMORY_POLICY_REJECTED before DMA/submission.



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

# Current qualification overlay — 2026-12-24 16:58 UTC

Run #81 / Actions 51629652282 uses source e4a048c36af68079c6dfacb5a9f17836389e0f9c. Stage0 PASS; pinned source checkout was IN_PROGRESS; Stage1–6 pending. Run #80 failed Stage1 after the read-only candidate CLI test wrapper lacked V3/V4 ioctl cases. Run81 updates only the test wrapper and validates all V1–V4 query paths. Latest hardware evidence remains Owner Run66: MEMORY_POLICY_REJECTED before DMA/submission.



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

# Qualification status overlay — 2026-12-24 16:52 UTC

Run #80 / Actions 51628571049 is in Stage 1 at source SHA 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c. Stage 0, pinned RenkuOS checkout and pin verification have passed. Run #79 failed Stage 1 in tests/run002-vtd-native/check.sh because the integration mock omitted the newly mandatory V4 cachePolicy callback. Run #80 supplies the callback with epoch and validCachePolicyDiagnostic assertions. No Stage 2–6 result is available yet. Full M0–M8 acceptance remains open; last Owner physical result is Run #66 MEMORY_POLICY_REJECTED before DMA/submission.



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

## CP37-D Run #64 — first automated attempt · 2026-12-24

**FAIL — host harness diagnostic portability; parser suite not yet reached.**

| Stage | Result | Evidence |
|---|---|---|
| Repository integrity | PASS | Run 51435281402, source 8f68b3e7af25f64cf2a5773beed76bf7771bea3b |
| Pinned RenkuOS checkout | PASS | SHA 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, clean |
| Stage 1 BCS0 host | FAIL | Host mock compile: NativeTranslatedDma.cpp:360 dprintf not declared |
| Existing tests before failure | PARTIAL PASS | VT-d transition suite 233/233; four-level VT-d/AW checks; preceding BCS0 tests |
| New predecessor parser test | NOT_REACHED | Harness stopped compiling NativeTranslatedDma.cpp in native flow |
| Full project host suite | NOT_REACHED | Comes after BCS0 suite |
| Native Jam / package / EFI / ISO | SKIPPED | Stage 1 failed |
| Physical hardware | NOT_RUN | Owner-controlled |

Run #64 diagnostic artifact ID 17705487111; size 4144 bytes; ZIP SHA-256 a93edf55465a5b69488bafe65cfe1055783e7b7f07cd8ed73ee4014ef8815c07. Corrective kernel-only `dprintf` guard is being published. Run #63 remains the last successful ISO (BCS0 only).

---

## CP37-D Run #64 — qualification reconciliation · 2026-12-24

**IN_PROGRESS — decoder source audit. No Run #64 implementation or test result claimed.**

| Area | Status | Evidence / boundary |
|---|---|---|
| Run #63 offline BCS0 | PASS | Actions 51409085629; exact source fc17c6284c824c891b2d7fa9949a0a9007d9cd00; stages 0–6 and artifact uploads passed |
| Run #63 unbooted ISO | PASS (image only) | SHA-256 ca1066f3b2878a41cd92dc7d15898cd04ea49eea512a64dcd0419f7ed329f8ee |
| Run #63 physical predecessor decode | BLOCKED | Owner photo transcription: LARGE_PAGE_UNSUPPORTED at prior_tree_decode; cleanup 0; DMA NOT_STARTED; GPU submission NONE; verification NONE |
| Run #64 source audit | IN_PROGRESS | Level-independent bit-7 rejection located; CAP/ECAP chain traced to dedicated IGD DRHD; decoder lacks SLLPS and SC inputs |
| Run #64 implementation/tests | NOT_STARTED | No source change or test run at checkpoint |
| Run #64 native build / ISO | NOT_RUN | Existing workflow is BCS0-only; not full-driver evidence |
| Full 2D / desktop composition | NOT_QUALIFIED | No real hardware BCS0 copy/fill acceptance yet; full 2D path not accepted |
| RCS/3D / Mesa-Iris/OpenGL | NOT_QUALIFIED | No hardware RCS or graphics workload evidence |
| Media hardware decode | NOT_QUALIFIED | No media engine workload evidence |
| Physical Run #64 | NOT_RUN / Owner-controlled | No hardware exercise by executor |

Historical Run #31/32 entries below remain intact.
# RUN002 qualification boundary

## CP37-D Run #32 — predecessor-root ownership engineering stage · 23.12.2026

**IN_PROGRESS — investigation opened; no implementation or qualification result claimed.**

| Requirement | Status | Current evidence |
|---|---|---|
| Run #31 pre-submit failure evidence | PASS | Owner photos; typed first failure `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY`; DMA NOT_STARTED / GPU NONE |
| Exact EFI descriptor class covering RTADDR | NOT_STARTED | Not present in current report; pinned handoff trace pending |
| Pinned RenkuOS EFI-to-VM ownership trace | IN_PROGRESS | Source inspection pending |
| `PAGE_STATE_UNUSED` exclusivity and reuse semantics | NOT_STARTED | Must be proven from pinned VM allocator source |
| Race-free predecessor-page retention design | NOT_STARTED | No design selected |
| Linux / Windows / FreeBSD / WhateverXe / N100 research | NOT_STARTED | No research claimed yet |
| Ownership and predecessor-tree regression tests | NOT_STARTED | No Run #32 test run |
| Full host qualification | NOT_RUN | No Run #32 test run |
| Offline stages 0–6 / new Live ISO | NOT_RUN | No Run #32 workflow |
| Physical CHUWI qualification | NOT_RUN | Not authorized by Run #32 |

Run #31's existing offline PASS and ISO hash remain valid for that earlier source revision only. They are not Run #32 evidence.

Live records: [journal](evidence/CP37D-RUN32-LIVE-JOURNAL.md) · [audit](evidence/CP37D-RUN32-ROOT-OWNERSHIP-AUDIT.md).

---


## CP37-D Run #31 · offline qualification · 23.12.2026

**OFFLINE QUALIFICATION PASS; HARDWARE QUALIFICATION NOT RUN.**

| Stage | Evidence | Result |
|---|---|---|
| Production source integration | `246d6e1f61703b5b5becda35f3c9fd2f8653a707`, parent `fc3b40f0f700c048a6ca8c551881e159ddba5472` | PASS; 11 files, +806/-37 |
| Full checkout / patch | Recovery run `51342353472`; patch SHA `360e105fc20e82b5a87c7ec7518bfd1f945465330c12ddbef98177c96fdf612a` | PASS |
| Host qualification | Exit 0; 27 fixtures; 14 contradictory/incomplete idle cases rejected by both parsers | PASS; hardware NOT_TESTED |
| CP35 / staging / Jam / minimum-anyboot | Production Run #31 `51342645595` | PASS |
| Native output / RC2 | ELF64 x86_64 9/9; RC2 accelerants 2/2 identical; baseline 3/3 matched | PASS |
| HPKG | Static package; app_server preserved; stock kernel driver absent in candidate HPKG | PASS |
| EFI/ESP | `BOOTX64.EFI` byte-compared with native loader after fallback creation | PASS with retained `fssh_open` warning |
| ISO | 323813376 bytes; SHA-256 `df96a74b34e2a9f1133708a011e953af3a55782ca9ccdcca22f4f9dfa6c6fb94`; 101/101 manifest | PASS, unbooted |
| Physical CHUWI | No Run #31 boot/exercise result yet | NOT RUN |

Run #31: https://github.com/Cadiocto/Haiku-GPU/actions/runs/51342645595

Artifacts: ISO `17667127055` (`c98a9e4e4df0999ebeb453be15e4a2112300c528d2df31a5ad0ecf7eb94925fc`); evidence `17667316887` (`b395d6c9c414393cbc39be3fc6f3e1ce874904c5b31be240873fdfc24798011e`); full-checkout evidence `17665959809` (`bd93d1804de4b7515a563ca1b2d8fb891844e7e7928e2cb95c6b4dbc869dc367`).

ESP warning: two first-path `fssh_open` calls on `BOOTX64.EFI` reported `Bad file descriptor`; fallback creation/copy and byte comparison passed. Do not omit this diagnostic from future reviews.

One physical CHUWI attempt is already authorized by Project Owner handoff order §10. Use the exact ISO hash and `evidence/CP37D-RUN31-HARDWARE-CHECKLIST-RU.md`. Do not repeat a failed/hung attempt without new explicit authorization.

Not qualified: BCS0 physical execution/retirement/data verification/restore; full 2D; RCS/3D; Mesa/Iris/OpenGL; GPU desktop composition/present/rotation; hardware video decode.

---
Scope: RenkuOS x86_64, Intel 8086:46D4 / subsystem 1E50:8039 / revision 0.
The hardware observations in v3 apply only to that boot. No saved BIOS or
VT-d value grants a lease. An absent provider means no hardware command can
be published. A software pass is not an engine pass.

| Direction | Source implementation | Native RenkuOS compilation | Integrated runtime | Enabled on hardware | Confirmed on Chuwi |
|---|---|---|---|---|---|
| RC2 fixed scanout and manual 90° | Unchanged | The three release binaries are unchanged | Original kernel driver and accelerants in Live | As in stock RC2 | Initial display and manual rotation passed earlier; no new install |
| Display/render owner | Alternative exact-SKU display publisher, early exclusive candidate PCI reservation, ECAM/PCI config/D0 gate and exact stolen scanout backing checks | Yes, separate candidate | Observer loaded in Lab; alternative publisher deliberately not loaded or installed with stock RC2 | No verified common PM/VT-d/scanout tenure | No |
| Native staging / DMA | Root-only bounded RAM staging + independent domain-checked pinned DMA path with native read-only DRHD adapter gated by a separate native AML/VT-d gate plus independent firmware-retention authority | Yes | QEMU exercised pinned RAM and cross-open rejection. No IOMMU mappings from the Lab node | DMA submission disabled | No |
| BCS0 copy / fill | Guarded UC GGTT transaction, pinned context image, PC/PM and forcewake guards, mandatory HWSP/CSB bind and detach, ELSQ, live read-only PAT/MOCS, CPU cache maintenance and data validation; direct Gen12.0 XY_COLOR_BLT separately gated; constant-source BLT fallback remains | Yes | The sources share one kernel controller; registered 46D4 profile reports BLOCKED without independently retained platform authority | No | No |
| 3D RCS / PPGTT | Pinned RCS workload, private PPGTT, one held RCS PPGTT/ring/LRC set, transactional GGTT and retained armed pages, post-sync and exact pixels; general multi-PD/PT builder linked separately | Yes | Fixed workload is staged code only; no physical RCS execution. Native VM allocator, general builder and RCS context are not in the boot-tested version | No | No |
| Mesa Iris / OpenGL | Existing Mesa/BGLView integration; no native Iris memory/exec/fence ABI yet | Mesa software + GL test compiled | llvmpipe exercised in QEMU; no Iris driver | No | No |
| Desktop GPU composition / present | CPU compositor, rotation & pacing patches, separately compiled streaming CPU rows; no native GPU compositor or flip pipeline | CPU path compiled | CPU fallback verified in the prior Lab, packaged in v5 | No | No |
| H.264 hardware decode | Media Kit VAAPI opt-in, safe CPU format renegotiation and frame transfer; native libva, FFmpeg and GmmLib; no runtime media KMD/iHD backend | Yes, separate native libva/libavutil/libavcodec; not packaged | Prior QEMU software synthetic smoke only | No | No |
| HEVC hardware decode | Same boundary as H.264 | Yes, separate native libva/libavutil/libavcodec; not packaged | Prior QEMU software synthetic smoke only | No | No |
| VP9 hardware decode | Same boundary as H.264 | Yes, separate native libva/libavutil/libavcodec; not packaged | Prior QEMU software synthetic smoke only | No | No |
| AV1 hardware decode | Same boundary as H.264 | Yes, separate native libva/libavutil/libavcodec; not packaged | Prior QEMU software synthetic smoke only | No | No |
| MediaPlayer / Falkon / 1080p60 | Media Kit packet/format/transfer groundwork; Falkon's QtWebEngine decode backend unchanged | Native Media Kit and MediaPlayer | Only small synthetic Media Kit streams verified; no playback throughput or panel FPS claim | No | No |
| Recovery | No submission without ownership, pin retention on uncertain HWSP/CSB, and candidate boot excluded from standard image | Yes | Lab rejects foreign hardware and preserves RC2; CPU stage uses true native kernel memory | No physical reset/timeout qualified | No |

Remaining hardware-specific boundary: establish a single publisher and real
device/PM ownership in the mutually exclusive Chuwi boot, revalidate VT-d
and protected scanout backing under that owner, qualify cold BCS setup and
safe restoration, then run one guarded 4096-byte copy and one fill with
independent retirement. RCS, Iris and decode additionally need their own
native engines, a real renderer ABI and a functioning native VA backend.
Software tests and read-only reports do not remove these requirements.

### Checkpoint 24
Native candidate BCS0 builds two guarded BLTs in one cold submission. Each
result is reported only after proven retirement and teardown. Live firmware
custody and physical execution remain BLOCKED. Detached VT-d SLPT construction,
OI geometry/media replay and the report clock correction are host verification,
not evidence of translation or physical GPU success. No new ISO was made.

### Checkpoint 25
Native x86_64 builds include detached VT-d table ownership and MediaPlayer
presentation-deadline/recycle changes. The host GmmLib test checked actual
linear semiplanar offsets and pitches; the native smoke was linked, not run.
No live root installation, GPU submission, native MediaPlayer runtime or
hardware codecs were qualified. RC2 and V5 remain unchanged.

### Checkpoint 26
Archive regression and native x86_64 build passed. QEMU Q35/EDU demonstrated
non-identity DMA, restore and read-only fault/quarantine on its Intel IOMMU
model. It did not boot or use the Chuwi GPU. Production remains fail-closed
on the missing Chuwi v2 platform handoff; hardware acceleration and a new
Live ISO are not qualified.

### Checkpoint 27
BCS input pages are read-only in the translated path, the predecessor VT-d
root is independently excluded, and the exact ADL-N candidate can read
geometry/media fuse topology under native GT wake. [Linux Gen12 forcewake
range and use](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/intel_uncore.c),
[media fuse semantics](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/gt/intel_engine_cs.c)
and [PCI inventory ceiling](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/i915_pci.c)
are architectural checks. No RCS/VCS submission or application capability is
granted by fuse bits or by the native compile.

### Checkpoint 28
Native OVMF guest tests assert the new EFI boot item and its safe absence
under an old loader and an incompatible inventory after a real stale-map
retry. The same normal QA image preserves RC2 binaries. This is native
boot/VM evidence, not a graphics execution. The Chuwi firmware/GT
handoff remains unqualified. A local QA anyboot is not the final Live.

### Checkpoint 29
The release condition for a CPU-only buffer clone now revokes and deletes
the view in the client's address space before deleting its kernel backing.
The final single-guest OVMF run confirmed the formerly failing release,
software GL and software Media Kit. No GPU execution is implied. The
additional per-page VM reservation validator is host-tested and native linked.

### Checkpoint 30
The reviewed VT-d fix passes 121/121 transition and 17/17 expanded
integration fixtures, native x86_64 link and QEMU EDU. The expanded fixture
models BCS engine writes and receipts, not physical hardware. RC2 remains
unchanged and the independent physical takeover precondition is not met.

### Checkpoint 31
The rebuilt candidate Lab ISO was inspected and booted in QEMU/OVMF.
The original reported module-path failure is fixed: the actual guest
execution ledger now says NOT_RUN on the foreign GPU, and zero commands
were sent. Only one Intel kernel driver is packaged, the two RC2
accelerants compare byte-for-byte, and the original RC2 kernel driver is
retained separately. Software GL and all four tiny Media Kit fixtures
passed. This is not a qualifying Chuwi Live or hardware acceleration.



### CP37-C source implementation status · 21 December 2026

| Direction | Source implementation in CP37-C | Native compile / host qualification | Runtime / physical evidence |
|---|---|---|---|
| BCS0 bounded 2D Fill/Copy | Fixed XRGB8888 `BltRequest`, independent source/destination pitches, staging snapshots, full-buffer verifier and existing `CopyJob` dispatch/retirement path | Run #33 host suite **FAIL** at the app_server identity-transform source-contract assertion; preceding C++ regressions emitted PASS, render-ABI executable test and BLT rect test were not reached, CP35/native build skipped | No GPU command or hardware retirement; gate remains closed unless exact platform owner passes |
| Native render API / surfaces | Separate `n150_render` v1 device, per-open generation handles, bounded surface metadata and transfers, one resident owner service | ABI host fixture is wired; Run #33 compiled the ABI test but did not execute it because the earlier app_server source-contract assertion failed; rerun pending | No app or hardware API execution yet |
| app_server offscreen Fill | Pinned `BitmapDrawingEngine::FillRect` hook; single clipped `B_RGB32` offscreen rectangles only; full readback comparison before CPU bitmap update | App server and adapter source are staged into the pinned source tree; target compile is wired; Run #33 did not reach native build because host qualification failed; rerun pending | CPU fallback is preserved; no GPU output has been observed on Chuwi |
| User-space renderer | Native `n150-render-client` exercises fill/copy, unequal pitches, complete pixel buffers and negative handle cases | Jam target and strict ELF audit are wired; **NOT RUN** | User-space binary not run on RenkuOS |
| RC2 / 90° rotation | No release binary changes; offscreen-only hook does not modify display HWInterface or scanout | Baseline hashes are historical CP37-B Run #32 evidence | No new install or physical test |

CP37-C remains source implementation only until the upcoming sequential host + CP35 + native build workflow completes. A successful build will not establish GPU execution. Physical BCS0/RCS0, Mesa/Iris selection, GPU composition/rotation and hardware iHD decoding remain separately unqualified.

## Physical R17 update · 20 December 2026

The owner subsequently booted the R17 Live image on the physical Chuwi MiniBook X N150. Hardware acceptance FAILED. The owner-visible execution ledger was candidate_execution=BLOCKED, phase=prior_tree, startup=-2147483633, submitted_mask=0, verified_mask=0, prior_AW=unknown, selected_AW=2, teardown=0. No BCS0 command was submitted. Therefore R17 does not establish hardware 2D, engine retirement, active domain change, or acceleration. This physical result supersedes the earlier "NOT_RUN on Chuwi" statements in the historical R16/R17 notes; those notes remain preserved as dated history.

The exact report source and evidence limitations are recorded in R17-CHUWI-OWNER-REPORT.md. The seven prior_tree conditions in the Team Lead replay are simulated diagnostic cases; none is proven to be the laptop's actual cause. Do not retry R17.

### Checkpoint 32 · CP36 WIP · 21 December 2026

GitHub WIP source is `4b4d132c6c508afc16782d64dc761aaacf1f8230`. The separate Live/ISO workflow no longer runs automatically on development pushes.

Typed VT-d predecessor failure reasons, immutable first-failure and separate cleanup/DMA/GPU reporting have been staged with an ABI v2 (112 bytes; v1-compatible 64-byte prefix; explicit reserved words at offsets 104 and 108). The v2 structure also has a verification-state field and cross-field validation. The host fixtures and candidate-ledger validator were added to the existing host runner.

**Not yet qualified:** host tests on the exact WIP commit and native x86_64 build have not run. CP35 path check found the correct manifest/review locations (221 manifest entries), but the complete baseline replay is NOT_RUN until the baseline git objects and full input kit are available in a runner. No new QEMU, Live ISO, installation or physical test. R17 physical acceptance remains FAILED.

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


## CP36 authoritative Run #24 — accepted build qualification

Run #23 was the first complete successful native build (Run ID 50748847915, source SHA 576ef2a35ce68816ff070a0e1133ae05247698a8). Run #24 (ID 50750119798) repeated CP36 host qualification, CP35 baseline replay, eight-target native compilation, ELF/symbol/dependency checks and artifact upload against the final CP36 evidence source SHA cfa9d6262ca5071b6479d209fc1af61c6925da2e. Run #24 is therefore the current/authoritative CP36 build qualification reference. The prior Run #23 evidence is historical and was not changed.

- RenkuOS source: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Pinned cross compiler: `ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767`.
- Artifact `renku-n150-24`, ID `17415249807`, size `483803`, ZIP SHA-256 `5eebbb8b80e9e412b4afe69cc3fba49cc92d4d9110c3f96ef483dee87f2be526`.
- Host exit 0; CP35 replay exit 0/PASS; native build PASS; 8/8 ELF64 x86-64; inner checksum verification 69/69 PASS.
- Detailed eight-output hashes, RUN002 driver ABI/SONAME and dynamic dependency evidence: [CP36-NATIVE-RUN24.md](evidence/CP36-NATIVE-RUN24.md).

CP36 build/host/replay/artifact qualification is ACCEPTED. RUN002 hardware remains OPEN and R17 hardware acceptance remains FAILED. No physical or Live/QEMU testing occurred.


### Run #33 failure disposition

The serial workflow reached the host runner and emitted PASS results from the preceding C/C++ suites, then failed exactly at `tests/run002_app_server_adapter.py:12` because `n150-render-appserver.patch` lacked the identity-transform guard asserted by the test. The next source commit adds the guard to the actual production helper. Run #33 did not complete host qualification; the render-ABI executable and BLT rectangle test were not reached, and CP35/native build were skipped. The uploaded diagnostic artifact is not a qualified native build.


## CP37-D / Run #34 staging failure

Run #34 (GitHub Actions run ID 50870738703, source SHA `05b67623c30c1cd43f7b60bc6c40388b55bacaeb`) completed the full host suite successfully and completed CP35 baseline replay successfully. The native build step then failed before invoking native compilation: `git apply` reported `patch failed: src/servers/app/drawing/DrawingEngine.h:299`.

The patch's second implementation hunk was assigned to `DrawingEngine.h`, but the pinned RenkuOS source defines `DrawingEngine::ConstrainClippingRegion()` in `DrawingEngine.cpp`. P0 correction keeps `GetSingleClippedFillRect()` declaration protected in the header and moves its implementation into a separate `DrawingEngine.cpp` diff. The implementation retains the identity-transform guard `!fPainter->IsIdentityTransform()`. The existing app_server source test is strengthened, not weakened, to check the diff path and guard.

A targeted `git apply --check` and apply test against the exact affected source excerpts retrieved from pinned RenkuOS commit `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d` passed. This is not a full disposable checkout staging run. Run #34 produced no native compile PASS, native target inventory or accepted candidate image.

## CP37-D hardware-qualification boundary

The next image is a separate minimum-anyboot BCS0-only candidate. It must include the EFI reservation handoff, native PCI lease, ACPI DMAR/MCFG provider, VT-d AML hooks, exact-board candidate display owner, platform contract, existing one-shot CandidateBootExercise, and read-only report driver. It must not include or invoke the CP37-C `n150_render` device/service/client or app_server renderer; it does not depend on RCS0, Iris/Mesa, OpenGL composition or media decode. QEMU is a foreign-GPU negative safety control and must leave candidate execution NOT_RUN with zero submitted mask.

ISO hardware-test readiness remains **NOT READY** until all P5 gates are evidenced, including host PASS, CP35 PASS, critical native compilation, strict ELF/dependency and candidate package checks, ESP and QEMU checks, exact RC2 accelerant hash comparison and complete v2 capture. No physical execution is authorized before that gate.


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


## CP37-D Patch 01 · source-only integration status · 22.12.2026

Patch 01 staging/workflow/package sources are integrated at the current source checkpoint. This is not a qualification PASS. Static syntax checks on the prepared overlay only: five `bash -n` checks and two Python AST parses exited 0. Source/image staging was NOT RUN; host tests, CP35 replay, native build, package/ISO, EFI, QEMU/OVMF and physical hardware remain NOT RUN under current authorization. R17 remains hardware acceptance FAILED. Patch 02 and Patch 03 remain pending.


## CP37-D Patch 02 · probe and regression source integration · 22.12.2026

The strict foreign-GPU guest validator, CP37 report merge fixture and guest-report malformed-state cases are integrated. The validator requires an exact 18-line report transcript, the probe-only blocker state, no DMAR/VT-d/boot-layout/ownership authority, a CPU-only pin proof, an untouched owner/engine state, and final report exit records. The test sources are not execution evidence. C++/Python test execution, host qualification, CLI process qualification, CP35 replay, native build, package/ISO and QEMU/OVMF remain **NOT RUN**. Hardware remains OPEN; historical R17 remains FAILED.


## CP37-D Patch 03 · ABI v3 / INT32_MIN / quarantine source review · 22.12.2026

**Source checkpoint:** [`55d88ab75c4ad4a69153d2ba7fb308581c022166`](https://github.com/Cadiocto/Haiku-GPU/commit/55d88ab75c4ad4a69153d2ba7fb308581c022166) on `fix/intel-extreme-n150`, parent `eb93d9a887da1dc015416661ec90be956dca2c5c`. Patch 01 and Patch 02 are ancestors and were not reapplied. The source commit was observed on the remote branch during this audit; the present entry records a read-only source review, not a test result.

### Diagnostic ABI contract

| Interface | Contract | Status |
|---|---|---|
| Platform v1 | Frozen 64-byte layout and existing ioctl | Preserved by source |
| Platform v2 | Frozen 112-byte layout and existing ioctl | Preserved by source |
| Platform v3 | Separate 128-byte snapshot; v2 snapshot + version/size + `cleanupReported` + reserved | Integrated in source |
| First-failure native status | Any nonzero signed `int32_t`, including `INT32_MIN` | Integrated in source |
| Cleanup presence/status | v3 presence bit distinguishes no report from a reported raw `INT32_MIN` | Integrated in source |
| Legacy v2 cleanup `INT32_MIN` | Refuse ambiguous v2 snapshot with `B_BAD_DATA` | Integrated in source |

The v3 interface is a separate read-only report module and separate ioctl; it does not add fields to v1/v2 or grant a GPU/display lease. Validators check version, exact structure size, presence-bit range, reserved word, embedded v1/v2 status and candidate-result consistency. The first-failure latch remains immutable and retains exact signed status. Cleanup status is independent; the first nonzero cleanup error is not overwritten by later cleanup success.

### Quarantine lifecycle

The boot exercise now computes an effective close status. If the platform reports retained custody and the local owner close returns `B_OK`, teardown is elevated to `B_BUSY`; owner and provider references remain resident, module uninitialization remains blocked, and no retry is introduced. This is a source-level control-flow finding, not a runtime proof. The added lifecycle fixture models this policy but was not run and does not instantiate the kernel owner.

### Source review and remaining evidence

The source review covered the v3 structure/validator, first-failure latch, cleanup callbacks and snapshot view, report ioctl/CLI, candidate owner close/unload path, translated-DMA release path, added fixtures, BCS0 staging declaration, image-stage checks and native-output verifier. No source test, compile, script or runtime was executed.

- C++/Python regression and provider mock fixtures: **NOT RUN**.
- Host qualification: **NOT RUN**.
- CP35 baseline replay: **NOT RUN**.
- Source/image staging helpers: **NOT RUN**.
- Native Jam build / ELF verification: **NOT RUN**.
- HPKG membership / RC2 baseline comparison: **NOT RUN**.
- ESP / EFI verification: **NOT RUN**.
- QEMU/OVMF USB negative control: **NOT RUN**.
- ISO generation / SHA-256: **NOT RUN; no qualified ISO exists**.
- GitHub Actions: **NOT RUN**.
- Physical Chuwi / BCS0 attempt: **NOT RUN and not authorized**.

**Qualification decision: NOT READY.** Source integration is not build, host, guest or hardware acceptance. R17 hardware acceptance remains **FAILED** and must not be repeated. The physical attempt remains a separate Project Owner approval gate.



### CP37-D offline BCS0 software pipeline · 22 December 2026

The Project Owner authorized offline qualification through generation of an **unbooted** BCS0-only Live ISO. The dedicated workflow `.github/workflows/n150-offline-pipeline.yml` uses one serial job with fail-fast stage ordering. The old CP37-C `n150.yml` push trigger is disabled to avoid competing builds. The existing `n150-live.yml` full live/boot workflow is not dispatched.

| Stage | Required evidence | Status at workflow integration |
|---|---|---|
| Host Qualification | Actual C++ compile/run, Python regressions and UBSan; final host marker | PENDING |
| CP35 baseline replay | Frozen CP35 manifest and replay scripts exit 0 | PENDING |
| BCS0 source staging | Pinned RenkuOS SHA, source/image markers, BCS0-only inventory | PENDING |
| Native build | Exact BCS0 Jam targets and `@minimum-anyboot` with pinned OCI compiler | PENDING |
| Native output / RC2 | Nine ELF64 x86-64 targets, required symbols/dependencies, RC2 accelerant baseline | PENDING |
| HPKG / EFI / ESP | Static package membership/content and RC2 checks; EFI loader byte match | PENDING |
| Live ISO generation | Exact ISO filename, size, SHA-256 and artifact metadata | PENDING |

QEMU/OVMF, candidate boot, CandidateBootExercise, physical execution and GPU submissions are explicitly excluded. Building the minimum-anyboot image does not execute it. R17 remains **FAILED** and must not be repeated. Even if every offline stage passes, the result can only be `OFFLINE BCS0 LIVE ISO: QUALIFIED FOR SEPARATE HARDWARE REVIEW`; it cannot be reported as hardware accepted.


#### Workflow integration attempt 1

Run #1 (`51059438621`) failed in `actions/checkout` before Stage 0 because the workflow emitted an invalid checkout ref with a leading backslash before the expanded `github.sha`. Every qualification stage was skipped and no artifacts were produced. This is not a host qualification failure and supplies no stage PASS/FAIL evidence. The workflow-only correction removes unintended backslashes before dollar expressions. Retest pending; all offline qualification stages remain NOT RUN.


#### Workflow integration attempt 2 — host contract false positive

Run #2 (`51059774250`), candidate source SHA `8bdd9c31c2d38b5426007aae41b26eb921aca7b1`: Stage 0 repository integrity PASS; pinned RenkuOS source checkout and hash verification PASS. Host runner compiled/executed the configured C++/UBSan checks and intermediate Python/mock/report tests successfully. The final `tests/run002_bcs0_contract.py` assertion failed because its forbidden-token substring scan saw the single intended negative existence guard for `N150RenderAdapter.cpp` in `stage-image-bcs0.sh`. The stage's purpose is to assert the renderer adapter file is absent, so the static test was over-broad. Fix keeps the negative guard and requires it exactly once, then scans the remaining script for forbidden renderer references. Host stage overall: **FAIL / incomplete**, not PASS; CP35 and subsequent stages were skipped. Retest pending on the corrected test commit.


#### Workflow integration attempt 3 — second negative-guard false positive

Run #3 (`51060164042`) passed Stage 0 and pinned source verification, then failed at the same final contract validator. In addition to the negative source-file existence assertion, `stage-image-bcs0.sh` includes a Python package-manifest forbidden-token regex that names `N150RenderAdapter` so it can reject an accidental renderer package payload. The first test fix excluded only the file-absence line, not this second intentional negative guard. The updated regression now requires both guards exactly once, excludes only their exact source strings from the forbidden substring scan, and rejects any other renderer-adapter mention. Production staging remains unchanged. Host Stage remains FAIL/incomplete; retest pending.


#### Workflow integration attempt 4 — launch-hook staging defect

Run #4 (`51060579831`) passed repository integrity, pinned source, full Host Qualification and CP35 replay. BCS0 source staging printed `CP37D_BCS0_SOURCE_STAGING=PASS`; the following image helper failed its launch-hook postcondition. The pinned baseline `data/launch/user` contains a single UserBootscript launch line in the `user-bootscript` job. The staging replacement mistakenly duplicated that launch command before appending the event directive. Correction captures indentation and launch command separately and inserts the event directive on its own line. The host source-contract test now asserts the intended replacement. No pinned RenkuOS file or generated image was committed. Native build and later stages remain NOT RUN; retest pending.


#### Workflow integration attempt 5 — over-escaped test assertion

Run #5 (`51061226255`) passed Stage 0 and pinned source verification, then failed at the newly added contract source assertion in `tests/run002_bcs0_contract.py:69`. The assertion expected two literal backslashes but the corrected helper contains one. All preceding C++/UBSan/mock/report checks ran again; the final host gate did not pass. The assertion is rewritten to construct expected backslashes with `chr(92)`, keeping the exact-source regression and rejecting the broken replacement. The image-staging helper correction is unchanged. CP35 and later stages were skipped; retest pending.


#### Workflow integration attempt 6 — overly broad launch-event count

Run #6 (`51061572214`) passed Stage 0, pinned source, full Host Qualification and CP35 replay. BCS0 source staging printed PASS; image staging failed because the postcondition required exactly one `initial_volumes_mounted` event across the entire stock `data/launch/user` file. The pinned source already contains four legitimate events in unrelated stock service/job stanzas. The corrected helper stores the baseline count, requires exactly one new event, and scopes the exact-one assertion to the `user-bootscript` job. The source contract asserts the new logic and forbids the old whole-file count check. Native Jam/build and subsequent stages remain NOT RUN; retest pending.


#### Workflow integration attempt 7 — nested launch job indentation

Run #7 (`51062134493`) passed Stage 0, pinned source, full Host Qualification and CP35 replay; BCS0 source staging printed PASS. The launch-event count now correctly accounts for existing stock directives, but image staging could not find `job user-bootscript`. In pinned RenkuOS, that job is nested under `target desktop` and therefore begins with a tab. The matcher is corrected to allow leading spaces/tabs before the job declaration; the per-job single-event and exact launch/event order checks remain. No pinned source changes. Native Jam/build and subsequent stages remain NOT RUN; retest pending.


#### Workflow integration attempt 8 — generated output ownership

Run #8 (`51062573830`) passed Host, CP35, source/image staging, native Jam BCS0 targets plus `@minimum-anyboot`, and native output/RC2 checks. Stage 6 failed before static package/ESP checks when runner-side `find` could not traverse a root-owned OpenSSL private output directory and `cp` could not read root-owned `haiku-minimum-anyboot.iso`. The ISO was generated in the build tree but not copied to the release output path, hashed or uploaded. The container runs as root; the workflow now performs a post-build `sudo chown -R` on only the disposable `generated.x86_64` directory to make outputs readable by the runner. No chmod, source change, package content rewrite or ISO execution. Retest pending.


#### Workflow integration attempt 9 — incorrect native EFI loader filename

Run #9 (`51065313718`) passed Stage 0–5: repository integrity, Host Qualification, CP35 replay, BCS0 source/image staging, native Jam BCS0 targets plus `@minimum-anyboot`, and native output/RC2 qualification. Stage 6 failed at EFI inventory. The workflow searched for `BOOTX64.EFI` in the native build tree; it found no such file, while the actual native output is `objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi` (confirmed by the Run #9 build log: `BuildEFILoader .../haiku_loader.efi`). The image builder installs that loader in the ESP under the standardized `EFI/BOOT/BOOTX64.EFI` name.

Run #9 diagnostics artifact ID `17550716432`, 986117 bytes, SHA-256 `a2168a2a675e3831c78ef9e78c4c4f940dac40d1b83c498853836105063728ca`. The ISO was copied and its type/size/hash recorded in disposable output before loader inventory failed. Static HPKG and ESP validators did not run; release ISO upload was skipped. No hardware/ISO execution occurred.

The follow-up Stage 6 now requires exactly one nonempty native `haiku_loader.efi`, records its path/hash, preserves exact `fat_shell` inventory, and passes the native loader to the unmodified `check-esp.sh`. That verifier independently extracts ESP `BOOTX64.EFI` and uses `cmp` against the supplied native loader; it also prints the native expected-loader hash. Both HPKG and ESP validators remain mandatory. Host regression coverage was added for all of these conditions and for distinct full outer/inner build log names. Run #9 remains **FAIL at Stage 6**; this correction is not retroactive qualification evidence.


#### Follow-up publication sequencing note

The regression/journal checkpoint `5bb637742ac6c0b3ff5322e7b5c75de306ad0130` did not include a changed workflow blob; it still searched for standalone native-tree `BOOTX64.EFI`. This was caught by checking the committed blob before further qualification. Run #10 (`51070783764`) is consequently an old-workflow run, not a loader-fix retest. A separate workflow commit now carries the native-loader path and diagnostic naming correction. Await the subsequent corrected run for Stage 6 evidence.


#### Workflow integration attempt 11 — build-tools shared library path

Run #11 (`51071123841`) passed Stage 0–5. Stage 6 copied the unbooted ISO (`323813376` bytes, SHA-256 `e7bd6a61771d4fae30e3aa60cd1f2bf176ff3ffc610d45a3715520d6ac5dd95e`) and found native loader `os/generated.x86_64/objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi` (SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`). The BFS extraction helper then failed because `bfs_shell` could not load `libroot_build.so`; the native Jam log places it at `generated.x86_64/objects/linux/lib/libroot_build.so`. The Stage 6 shell now verifies that library and exports its directory in `LD_LIBRARY_PATH` for `bfs_shell`, `package` and `fat_shell`. The malformed ESP redirection line was corrected and is covered by the host contract test. Neither HPKG nor ESP verification ran in Run #11, and no byte comparison PASS is claimed. Diagnostics artifact ID `17551414011`, 985605 bytes, SHA-256 `6c8aab6b7715e72338c191030333ca38cacbed093f0178a5c712a51c571616b1`. ISO remains unbooted; Run #11 Stage 6 FAIL.

#### Workflow integration attempt 12 — BFS shell host output file creation

Run #12 (`51074100415`) passed Stage 0–5, including the corrected native loader and build-tools library path. Stage 6 started `bfs_shell`, mounted the BFS partition, found one package, then failed at host output file creation: `Failed to create '/home/runner/work/_temp/cp37d-pristine/haiku.hpkg': No such file or directory`. The static HPKG checker and ESP checker did not run; no ESP byte-comparison PASS exists.

The unbooted ISO was copied and hashed: 323813376 bytes, SHA-256 `b031357a614a2235c4d22df39d595dabf492b98b6291796306b89ceccf7f4685`. The native loader hash remains `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`.

Pinned `command_cp.cpp` confirms that when both source and target are regular files, `copy_entry()` opens the target with `FSSH_O_RDWR | FSSH_O_TRUNC` and writes the source into the existing file; a missing target invokes `HostFSDomain::CreateFile()` and `fssh_creat(O_CREAT)`. The helper now pre-creates the empty host target with Bash before the unchanged `bfs_shell cp` operation, then verifies that the output became nonempty. This changes only the host-side target creation path; package bytes are still read from the generated ISO through the pinned fs shell. Regression coverage requires precreation to happen before the copy command.

Diagnostics artifact ID `17552439903`, size 986686, SHA-256 `490f0b6b089d6201c29e8c246822509824dec29250dba96a087ec1cf94ec08de`. Run #12 remains **FAIL** pending a new end-to-end pass; ISO remains unbooted.
#### Workflow integration attempt 13 — absolute host-domain target failure

Run #13 (`51079692450`) passed Stage 0–5 and failed at Stage 6 after `bfs_shell` mounted the candidate BFS image. The error was `Failed to create '/home/runner/work/_temp/cp37d-pristine/haiku.hpkg': No such file or directory`. The Bash pre-create (`: > "$out/haiku.hpkg"`) was present and the Host Qualification source-contract assertion passed, but fs_shell still did not successfully open the existing absolute host target. Static HPKG and ESP validators did not run.

The ISO was generated, not uploaded or booted: 323813376 bytes, SHA-256 `4197069481b17df7e263d835c3934a960c0478914c37d1ad3313607e3b8e069e`. Native loader SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`. Diagnostics artifact ID `17556992427`, size 988277, SHA-256 `a2d324976c538e48322e0c89e2deb3986598ca0b7b8bef93a088b82997bac70c`.

Source review shows pinned `command_cp.cpp` falls from `targetDomain->Open()` into `CreateFile()` for any non-success; current logs do not distinguish the internal failing subcall. Candidate recovery changes the same fs_shell session to `cd :$out`, then uses relative target `:haiku.hpkg`. The Bash pre-create and nonempty check remain. This is source-only, not runtime evidence; no new run is launched from the `[skip ci]` publication.

#### Workflow integration attempts 14–16 — host attribute storage namespace failure

Run #14 (`51121212475`, source `8e9ee02f29bbd4d09cc9a88756c9b74b23afa12e`) failed Stage 1 because a Python regression literal incorrectly escaped shell `${...}` expressions. The test expected a literal backslash that was not present in the script. Commit `f0b63632e6f4cbebd2a80155e6aeb9bdf62e982c` corrected the Python literals.

Run #15 (`51123639729`, source `232b45fbc1bb8e4ec7388278218f6a91c8303c74`) passed Stages 0–5 and failed Stage 6 while copying the HPKG to a host output path.

Run #16 (`51132248671`, job `157905779048`, source `64389e2e71dc50ad5f5fff9bb36a172c9e6c16a7`) again passed Stages 0–5 and failed Stage 6 in pinned `HostNode::Init()` while opening the host attribute directory. Runtime markers proved the host target file pre-creation and host `cd` were successful. The final status was `B_ENTRY_NOT_FOUND` (`-2147459069`).

The Run #16 native Jam dry-run shows that `src/build/libroot/fs_attr.cpp` was compiled with `HAIKU_BUILD_ATTRIBUTES_DIR="/src/generated.x86_64/attributes"`. The Linux build-host had no `setfattr`, so the generic `fs_attr_generic.cpp` backend was selected. The native build container mounts the repository at `/src`, while Stage 6 launches `bfs_shell` directly on the outer runner. The configured `/src/generated.x86_64/attributes` path therefore belongs to the container namespace and is not guaranteed to exist on the outer runner. This explains the failure without changing the semantics of optional per-file attributes.

The proposed blanket exception for `B_ENTRY_NOT_FOUND` in `HostNode::Init()` is rejected. The correction changes Stage 4 to mount the same checkout at `/src` and at its real runner-visible absolute path, and runs `configure` from that absolute path. The generated `HAIKU_BUILD_ATTRIBUTES_DIR` is consequently shared between container build and outer-runner execution. Stage 4 and Stage 6 now verify the exact compile-time macro path and directory availability/writability. The pinned source, GPU driver, attribute semantics, RCS exclusion and renderer guards remain unchanged.

Run #16 diagnostics artifact: `CP37D-BCS0-offline-evidence-16`, ID `17577949410`, size 994445 bytes, SHA-256 `64fe5b0c5fdbb6955f2d5ab0e195fadeb89266f931f5d6d203cd71e41ef3c2a6`. Temporary unqualified ISO: `RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `0d8f632dabe3c07dd887fa8d54be045bd3a150d4218ef2a360d1be60bdeb5e18`. HPKG/ESP validation did not complete; release ISO upload was skipped. No ISO boot, QEMU/OVMF, CandidateBootExercise, GPU submission or physical hardware execution occurred. R17 remains FAILED — DO NOT REPEAT.


#### Workflow integration attempt 17 — contract assertion shape mismatch

Run #17 (`51152240478`, source `9e2f83352ec05a734a7772bc55a3343014e56de4`, job `157975530373`) passed Stage 0 and pinned RenkuOS checkout verification. Stage 1 completed its C++/UBSan and preceding regression work, then failed at `tests/run002_bcs0_contract.py:252`. The newly added source contract searched for separate literal `test -d "$host_attribute_dir"` and `test -w "$host_attribute_dir"` commands. The actual Stage 6 implementation uses the equivalent fail-closed compound Bash condition `[[ ! -d "$host_attribute_dir" || ! -w "$host_attribute_dir" ]]`. Correct the assertion to match the actual condition; do not change or weaken the workflow check.

Stages 2–6 and ISO upload were skipped. Run #17 did not enter the native build stage, so the shared absolute attribute-directory fix has not yet been runtime-tested. Diagnostic artifact `CP37D-BCS0-offline-evidence-17`, ID `17587341128`, 6267 bytes, SHA-256 `dfc9d7e544721dec4a61e39cd5752e2e6ec360fd0250d7b4899c495c30ff5653`. No ISO was generated or booted; no QEMU/OVMF or hardware activity occurred. R17 remains FAILED — DO NOT REPEAT.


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



## Run #85–#87 qualification update — 2026-12-25

Run #85 51674361676 (source 24dbddfd67d8839c7ed8b04e561b140c3e7736c0) failed Stage1 at a strict-compiler unused-variable error in tests/run002_native_mmio.cpp:181; Stage0 and pinned RenkuOS verification passed. No Stages2–6 executed; no native outputs or ISO.

Run #86 51674721371 (source d54bb2bd286db9fa3be76112d38f8d82aa2698fd) passed Stage0/pinned-source verification and the cache-policy production mock, native MMIO, handoff and V4 provider tests. It failed later in the synthetic VT-d integration harness because flow.cpp prohibited its display-snapshot area while the new translated VT-d root was active. This test restriction is incorrect for the separate display comparison buffer; DMA payload and SLPT allocations remain inactive-only. No Stages2–6 or ISO.

Run #87 51675314702 (source aa18dda0dae8e80d64f9237e5a61e106eafa20ee) changes only this host test model, tracking the display snapshot's lifetime independently and preserving the inactive-only rule for DMA payload/SLPT allocations. Last observed: Stage0 PASS, pinned-source checkout IN_PROGRESS, Stage1–6 pending.

Current qualification remains NOT_ACCEPTED. Run #84 was offline BCS0-only and the Owner's physical report still shows MEMORY_POLICY_REJECTED before DMA/submission. No hardware acceleration claim, new ISO, physical test or GPU submission is made by Runs #85–#87.


## Run #87–#90 qualification status — 2026-12-25

Run87 (Actions 51675314702, source aa18dda0dae8e80d64f9237e5a61e106eafa20ee) fixed the test harness display snapshot allocation; LostPark provider case 4 remained failing. Artifact 17803563471; SHA-256 073a1424bad321fef6da9cc353dd309fc0e77878f4704ca2cb04d59a6cdbc0ce.

Run88 (Actions 51676064838, source cf47eaf309f04ba4e8614f66b8596d96c4b53877) attempted deterministic RCS STOP timeout modeling but failed compiling because modelPost referenced loseRcsStop before Fixture. Artifact 17805047415; SHA-256 6f00285df31bfe9c269ff88f60d3b1ed7798eb80b369e776d0af36068bbe4d2b.

Run89 (Actions 51676439658, source 264ff8eedf031e9c8b5334e7d32badb4fe5db253) corrected the test flag scope; Stage1 stopped at a stale static string assertion in run002_bcs0_contract.py:382. Artifact 17803764140; SHA-256 774ea317f664766c15e23ab9c36f32645e25b19852b463088ad9c953bc8fe206.

Run90 (Actions 51676769046, source 7705ae5edef52e1c8caeb76910c62c01b8a7d5bd): Stage0, pinned source verification, Stage1 CP37-D BCS0 host, Stage2 CP35 baseline replay and Stage3 BCS0 staging PASS. Stage4 native Jam/minimum-anyboot IN_PROGRESS at last check; Stage5–6 not run yet. Do not claim a new ISO or hardware qualification.
