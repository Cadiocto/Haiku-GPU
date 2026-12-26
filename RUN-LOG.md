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

