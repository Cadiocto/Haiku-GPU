# TL17-AZ · Диагностика Live №120 и проверка состава joined

[Сборка 52329209164](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52329209164), попытка 1. GitHub выдал только [диагностику 18066111355](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52329209164/artifacts/18066111355) размером 1435491 байт. Контрольная сумма скачанного ZIP совпала. Дерево и SHA указаны в BCS0-BUILD.txt. Публикация ISO пропущена.

Две лицензии ISC реально различаются. Оба файла data/licenses/ISC обычные, с режимом 0644. В haiku-r1~beta6_hrev60072_3340_dirty-1 размер 739 байт, в libass-0.17.5-2 размер 693 байта. Оба SHA-256 и сравнение в BCS0-ESP-VERIFY.log. Следующий конфликт в data/licenses/Speex. Прежняя проверка остановилась, встретив speexdsp после speex. Содержание этих двух файлов в диагностике отсутствует.

Вводится строгое правило для двух известных имён и версий пакетов. Текст, содержимое, тип, режим, вложения и владельцы сверяются. Требуется независимое сохранение всех четырёх уведомлений в диагностике. Новая проверка на неполную пару Speex до правки завершилась с кодом 1. После правки проверены обе перестановки, различные и одинаковые тексты, посторонние пакеты, версия, пути, типы и режимы. Выполнены из корня проекта под Linux, rc 0.

```bash
python3 -B tests/run002_live_closure.py
python3 -B tests/run002_bcs0_contract.py
python3 -B tests/run002_native_stack_test.py
python3 -B tests/run002_guest_report_bcs0.py
python3 -B tests/run002-tl17/live-inputs.py "$KIT/reference/host/os-parts" "$KIT/reference/host/renku-media"
```

[Проверки общего сервиса, заголовков и отчёта](../TL17-AO/joined/README-RU.md). Требуются точные списки Jam и ELF из десяти имён. Девять старых целей не включали n150_render. Для контроля без службы сохранён отдельный workflow_dispatch.
