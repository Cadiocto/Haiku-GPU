# 26.12.2026 · Chuwi N150 · Live №96 · два эпизода в накопленном журнале

Первый эпизод A. Комплект EARLY, ROUTE, RUN002 и syslog согласован. Профиль соответствует e428e7bd85db639e1ae90601aee507802553a08b. SHA образа не записан самим отчётом. Вывод появился. GOP post_vm и post_modules 0, SMAP включён. Композиция рабочего стола отключена. Экран в парном сравнении совпал. Очистка OK. Аппаратное ускорение не подтверждено. Повтор №96 не нужен.

Восемь окон разрешены, все проверены, пригодного плана нет. Длительность от prepare до return 168959 мкс. Переключение домена и отправка команд не начинались. Первое окно 127 не дало четырёх соседних страниц контекста. Статистика 512 проверенных записей с нулём свободных относится только к последнему окну. Оставшиеся шесть не описаны отдельно. Нельзя считать все 4096 слов занятыми или свободными. Физические значения и владельцы не известны. Модель воспроизводит строки prepare и windows и 88 из 91 полей при 0, 2304 и 2688 нулевых словах.

В эпизоде A отдельно заметны отказы запуска media_server, загрузки libgame.so, libmedia.so, libscreensaver.so и libmail.so, ACPI и таймаут PS/2. Причинная связь с GGTT не установлена. Личный журнал не публикуется.

## Дополнение по R96-345

В накопленном syslog две последовательности загрузки. Первые 101 отобранная строка совпали с первым снимком. Эпизод A входит в новый отчёт, считать его ещё раз нельзя. Разделители post_vm в исходной нумерации syslog находятся на строках 176 и 2145. В каждом эпизоде ровно один вход в exercise, один возврат и один комплект итогов. Восьмисекундный пассивный сбор не добавил новых строк проверки.

| Наблюдение | A | B |
|---|---:|---:|
| Строки enter → windows | 1754–1764 | 3787–3802 |
| elapsed_us | 8115187 | 8128566 |
| return_us − prepare_us | 168959 | 169213 |
| Проверено окон | 8/8 | 8/8 |
| Подано / проверено операций | 0 / 0 | 0 / 0 |

Оба эпизода завершились BLOCKED, APERTURE_UNAVAILABLE на acquire_policy, reason=plan_ggtt, preflight=ready. selected=none, reserve=none. Четыре соседних места контекста и ещё три для остальных объектов одним планом получить не удалось. До переключения домена и отправки дело не дошло. Статус операций по умолчанию 1/1 не доказывает попытку их выполнения. Снимки экрана до и после в каждом отчёте совпали, очистка OK. Нет признаков истечения бюджета подготовки и отдельного лимита 90 мс на submit/poll. Исправление позднего claim в TL06 закрывает другой случай модели.

Пассивная проверка B зафиксировала соответствие 11/11 файлов на диске эталонам, извлечённым из ISO №96 с SHA-256 97efe2319a6b684cd7614e022d782a9fd9e81410048fb8c7c7537030f4e4fa7a. В памяти ядро не хешировалось. В обеих выборках app_server использовал intel_extreme_n150.accelerant, vmstat показал 16381747200 байт свободной памяти и needed=0. Это не даёт прав на пространство GGTT. В двух загрузочных последовательностях видны включение SMAP и успешные стадии GOP.

ROUTE пометил две строки windows как ambiguous. Для совмещённого журнала это ожидаемо. Отдельно воспроизведён дефект ожидания в старом скрипте. Если после полного A от B есть только вход, старые признаки позволяют завершить опрос за один проход. На тех же данных B без A было четыре прохода и missing. Сверка RUN002 B с n150_final и n150_timing B возможна, так как оба реальных комплекта полностью записаны. В дальнейшем нужна привязка всех маркеров к одной загрузке и попытке.

По 26 пакетам №96 найдено 17 прямых зависимостей без файла с таким именем у 15 из 402 проверенных пользовательских ELF. Отсутствуют libgame.so, libmedia.so, libmail.so, libscreensaver.so и libGL.so.1. Конфигурация запуска упоминает отсутствующие media_server и cddb_lookup. Это отдельный дефект минимального Live. Отсутствие libGL.so.1 замечено статически у screen_blanker.

В A после отказа GPU видны сбои USB, 46 сообщений о невозможности обратной записи, ошибки синхронизации FAT и размонтирования. В B отмечен сбой транзакции xHCI во время exercise. Эти записи не доказывают причину отказа GGTT и не позволяют однозначно определить проблемный носитель. Повторный запуск или повтор записи на том для диагностики не требуется.

## Эпизод A · сокращённые строки

```text
n150_final outcome=1 startup=0 teardown=0 elapsed_us=8115187 submitted=0 verified=0 copy=1/1 fill=1/1
n150_prepare reason=plan_ggtt preflight=ready ggtt=no_context checked=512 zero=0 occupied=512 unstable=0 unavailable=0 longest=0 metadata=0
n150_platform_final first=APERTURE_UNAVAILABLE stage=acquire_policy native=-2147483633 phase=engine_restore dma=NOT_STARTED picture=1
n150_cleanup_final cleanupReported=1 status=0
n150_execution_final merged=1 gpu=NONE verification=NONE
n150_cache_final v4=1 valid_flags=0001ffff reason=none stage=none
n150_scanout_final cause=0
n150_timing start_us=7790370 prepare_us=10358789 submit_us=0 poll_us=0 return_us=10527748 budget_us=90000
n150_windows allowed=8 tried=8 first=127 selected=none skip=no_context reserve=none
platform_v1=valid version=1 modules=7f live_usb=1 phase=engine_restore engine_mask=17 failed_engine=0 parked=1 domain_restored=0 picture=equal cap=01c0000c40660462 ecap=0000029a00f0505e prior_aw=2 selected_aw=2 format_known=1
platform_v2=valid version=2 size=112 reserved=0/0 v1_modules=7f v1_live_usb=1 v1_phase=engine_restore v1_engine_mask=17 v1_failed_engine=0 v1_parked=1 v1_domain_restored=0 v1_picture=equal v1_cap=01c0000c40660462 v1_ecap=0000029a00f0505e v1_prior_aw=2 v1_selected_aw=2 v1_format_known=1 first_failure=APERTURE_UNAVAILABLE failure_stage=acquire_policy native_status=-2147483633 cleanup_status=OK cleanup_native_status=0 dma_transition=NOT_STARTED gpu_submission=NONE verification=NONE outcome=BLOCKED
platform_v3=valid version=3 size=128 cleanup_reported=1 reserved=0 first_failure=APERTURE_UNAVAILABLE failure_stage=acquire_policy native_status=-2147483633 cleanup_status=OK cleanup_native_status=0 dma_transition=NOT_STARTED gpu_submission=NONE verification=NONE outcome=BLOCKED
cache_policy_v4=valid version=4 size=248 reason=none stage=none item=none valid_flags=0001ffff native_status=0 map_mocs_pat_status=0 map_l3cc_status=0 owner_state=1 sample_stability=1 selected_pat=3 vm_mocs_pat_state=4294967295 vm_l3cc_state=4294967295 sample0_mocs3=00000005 sample1_mocs3=00000005 sample0_pat=00000003/00000001/00000002/00000000 sample1_pat=00000003/00000001/00000002/00000000 sample0_l3_pair=00100030 sample1_l3_pair=00100030 cleanup_status=0 cleanup_first_error=-2147483648
scanout_detail_v1=valid version=1 cause=none
candidate_execution=BLOCKED startup=0 teardown=0 copy_status=1 copy_result=1 color_fill_status=1 color_fill_result=1 submitted_mask=0 verified_mask=0 elapsed_us=8115187
```

## Эпизод B · сокращённые строки

```text
n150_final outcome=1 startup=0 teardown=0 elapsed_us=8128566 submitted=0 verified=0 copy=1/1 fill=1/1
n150_prepare reason=plan_ggtt preflight=ready ggtt=no_context checked=512 zero=0 occupied=512 unstable=0 unavailable=0 longest=0 metadata=0
n150_platform_final first=APERTURE_UNAVAILABLE stage=acquire_policy native=-2147483633 phase=engine_restore dma=NOT_STARTED picture=1
n150_cleanup_final cleanupReported=1 status=0
n150_execution_final merged=1 gpu=NONE verification=NONE
n150_cache_final v4=1 valid_flags=0001ffff reason=none stage=none
n150_scanout_final cause=0
n150_timing start_us=7610998 prepare_us=10175946 submit_us=0 poll_us=0 return_us=10345159 budget_us=90000
n150_windows allowed=8 tried=8 first=127 selected=none skip=no_context reserve=none
platform_v1=valid version=1 modules=7f live_usb=1 phase=engine_restore engine_mask=17 failed_engine=0 parked=1 domain_restored=0 picture=equal cap=01c0000c40660462 ecap=0000029a00f0505e prior_aw=2 selected_aw=2 format_known=1
platform_v2=valid version=2 size=112 reserved=0/0 v1_modules=7f v1_live_usb=1 v1_phase=engine_restore v1_engine_mask=17 v1_failed_engine=0 v1_parked=1 v1_domain_restored=0 v1_picture=equal v1_cap=01c0000c40660462 v1_ecap=0000029a00f0505e v1_prior_aw=2 v1_selected_aw=2 v1_format_known=1 first_failure=APERTURE_UNAVAILABLE failure_stage=acquire_policy native_status=-2147483633 cleanup_status=OK cleanup_native_status=0 dma_transition=NOT_STARTED gpu_submission=NONE verification=NONE outcome=BLOCKED
platform_v3=valid version=3 size=128 cleanup_reported=1 reserved=0 first_failure=APERTURE_UNAVAILABLE failure_stage=acquire_policy native_status=-2147483633 cleanup_status=OK cleanup_native_status=0 dma_transition=NOT_STARTED gpu_submission=NONE verification=NONE outcome=BLOCKED
cache_policy_v4=valid version=4 size=248 reason=none stage=none item=none valid_flags=0001ffff native_status=0 map_mocs_pat_status=0 map_l3cc_status=0 owner_state=1 sample_stability=1 selected_pat=3 vm_mocs_pat_state=4294967295 vm_l3cc_state=4294967295 sample0_mocs3=00000005 sample1_mocs3=00000005 sample0_pat=00000003/00000001/00000002/00000000 sample1_pat=00000003/00000001/00000002/00000000 sample0_l3_pair=00100030 sample1_l3_pair=00100030 cleanup_status=0 cleanup_first_error=-2147483648
scanout_detail_v1=valid version=1 cause=none
candidate_execution=BLOCKED startup=0 teardown=0 copy_status=1 copy_result=1 color_fill_status=1 color_fill_result=1 submitted_mask=0 verified_mask=0 elapsed_us=8128566
```
