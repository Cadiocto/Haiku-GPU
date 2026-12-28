# TL17 · Проверка совместной сборки

Сверка с 6b74819bb8d201cd23582e37355d4d40587114af и локальными
NativeTranslatedDma.h и NativeVtdImage.{cpp,h} из TL17-AW. На Linux x86_64
обнаружено несовпадение между списком Jam из 10 целей и двумя записями
отчёта о девяти. Список для проверки стека содержал пять модулей, хотя
n150_render уже входил в сборку. Подмена ранее скопированного
RenderTransaction.h строкой `#error stale shared header` проходила
stage-live-service.py. Результат до исправления сохранён в before.log.

Новая проверка сравнивает имена реально запрошенных целей Jam и каждого
прошедшего аудит ELF. Отчёт использует их фактическое количество.
Определение шестого модуля для стека требует совпадения v3 на обоих концах
ABI, включая точный нулевой разделитель. В прежней ветви без службы
остаются пять модулей. Контроль разрешает только четыре заранее размещённых
общих заголовка с побайтовой сверкой. В этапе ESP сохраняются обе копии ISC
из активных пакетов и их SHA-256 в диагностике package-static/ISC.

Повтор на Linux с GCC 14.2 и C++17 завершён с кодом 0. KIT указывает
на распакованный комплект. Сводные строки записаны в after.log.

```sh
python3 -B tests/run002_bcs0_contract.py
python3 -B tests/run002_native_stack_test.py
python3 -B tests/run002_live_closure.py
python3 -B tests/run002_guest_report_bcs0.py
python3 -B tests/run002-tl17/live-inputs.py "$KIT/reference/host/os-parts" "$KIT/reference/host/renku-media"
```

Проверена подготовка реального плоского каталога модуля командами
stage-source-bcs0.sh с существующими Linux-заглушками служб ОС. Компилируются
Run002Module, NativeRenderDriver, NativeRenderService и CandidateBootExercise.
Стек измерен на хостовом ELF драйвера. YAML разобран PyYAML, девять блоков
run проверены bash -n. Сборка нативного ELF, извлечение из настоящего
HPKG, запуск QEMU и испытание оборудования локально не выполнялись.
