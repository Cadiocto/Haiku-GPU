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
