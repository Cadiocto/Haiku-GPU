# RUN002 CP37-D TL13-J · повторная проверка BCS0

Проверен коммит `108dbbb64bdc6a82075947cb71b9d3254d2bc4cc`. Это внутренняя проверка исходников и отдельный эксперимент Linux host. Независимый допуск владельцу не выдавался.

## Результат

На TL13-J воспроизведён пропуск проверки соседней записи GGTT при последнем чтении времени. На шаге 4 модель записала LOAD после изменения PTE 511 вне семи выделенных слов. Для этой версии требуется исправление и повторное испытание.

* `experiments/run002/kernel/NativeGpuMmio.cpp`, строки 905–906, 1181–1193 и 1225–1228. Перед чтением часов вызывается neighbours, после него проверяются holds и семь слов. В `experiments/run002/boot/N150GateCore.h`, строки 852–856, HOLDS не включает pageMatches(g,true).
* Минимальный повтор в копии `tests/run002-vtd-native/flow.cpp`. В ветке TL13_WAIT только `const guard11::Sample test{"late_neighbour",guard11::LatePte,511}; one(LegacyValid,SwitchNormal,&test,4);`. Использованы собранные объекты модели ql, отдельно скомпилированный flow.cpp с g++ -O0 и запуск TL13_OWNER105=1 TL13_WAIT=1. До исправления получено `TL11_GUARD step=4 check=late_neighbour wrote=1 words=4 loads=1`, затем сработал assert в tl11-submission.inc, строка 143.
* Отдельная экспериментальная копия NativeGpuMmio.cpp добавляет проверку neighbours в publicationIntact перед stagedIntact. С тем же тестом получено `wrote=0 words=4 loads=0`, `stage=before_load reason=pte`, `pte=7/0 active=1 released=0`. Для интеграции требуется проверить каждый из пяти шагов и бюджет времени. Репозиторий в этом эксперименте не изменялся.

## Остальные выводы

* Разрешённый вход Legacy достигает записи GFX_MODE[3] после STOP всех доступных движков, проверки исходного изображения и права на новую работу. Контроль времени перед fAdmit закрывает ранее найденное окно отзыва. HWSTAM в принятом режиме сохраняется полностью маскированным. Однократный владелец оставляет Execlists и резерв PCI до перезагрузки. Временная конфигурационная аренда PCI возвращается отдельно.
* CSB с 12 позициями начинается с курсора 11. Проверяются два события конкретного тега, память HWSP и младший байт MMIO-курсора 1. После парковки сохраняется точное совпадение обоих байтов. В просмотренных журналах модели leg_ok0 и leg_ok1 включают ровно четыре слова, один подтверждённый LOAD, retirement, возврат 7/7 и отдельную проверку Copy и Fill. Отказы 0xf00f и 0x0102 фиксируют исходные байты, исполнение не подтверждают.
* Сверены [i915, reset_csb_pointers и enable_execlists](https://codebrowser.dev/linux/linux/drivers/gpu/drm/i915/gt/intel_execlists_submission.c.html#2804), [регистры](https://codebrowser.dev/linux/linux/drivers/gpu/drm/i915/gt/intel_engine_regs.h.html#72) и [завершение Gen12](https://codebrowser.dev/linux/linux/drivers/gpu/drm/i915/gt/gen8_engine_cs.c.html#731). Время реального устройства, значения холодных CSB и HWSTAM на конкретном N150 и физическое завершение команд остаются неизвестными. Испытание №105 их не предоставило.
