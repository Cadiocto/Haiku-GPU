# 2026-12-27 21:04 +05 · RUN002 CP37-D · испытание №107 завершено · M1 FAILED до перехода из Legacy

Chuwi MiniBook X N150, Intel 8086:46D4. [Однократный допуск](TL13-TL107/README.md) использован. [Live №107](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52126885866), коммит сборки `f777182339ceba76d58944814a0417a4d15b6550`, эталонный SHA-256 ISO `ffea62f1776dcf78ce17def33ab5ae309adf9eddd197de98e21bf1e99c89f1a1`. Принадлежность №107 по передаче владельца и формату отчёта. Хеш загруженного носителя сессия не измеряет.

## Физический результат

Одна сессия EARLY, RUN002, ROUTE, syslog. Ранний RUNNING, затем FAILED. В [№105](TL12-OWNER105.md) ядро предложило семь позиций, но драйвер остановился с legacy_unsupported до закрепления. В №107 из 138 подходящих предложены семь, окно 30 проверено по всем 512 записям, получено ggtt=leased, резерв освобождён. PTE не переписывались. Показатели eligible относятся к разным загрузкам.

Обезличенные поля из ROUTE, подтверждённые в журнале ядра

```text
grant source=kernel allocation=issued inventory=11776 eligible=138 pages=7 ranges=1 v=4
scan4 z=0 np=253 p=11523 guard=23 deny=11615 same=0 run=1 free=138 span=5 saved=7 change=0 miss=0 last=0 tail=0
windows allowed=1 tried=1 first=30 selected=30 skip=none reserve=released
prepare reason=map_pinned preflight=ready ggtt=leased checked=512 zero=0 occupied=512 unstable=0 unavailable=0 longest=0 metadata=253
submission mode=legacy init_stop=0 stage=admission reason=engine words=0 attempt=0 posted=0 retired=0 sampled=1 stop=0 idle=1 pte=0/0 cancel=0 sq_restored=0 ring=0 binding=0.capture.csb
cold csb_lo=7 csb_hi=112 eq_invalid=1 mask_all=0
```

Первая общая причина ENGINE_PARK_REJECTED на dma_transition. Точное место capture.csb. Сработала проверка снимка до adopt. Переключения режима не было. dma_transition=NOT_STARTED, gpu_submission=NONE, verification=NONE, submitted_mask=0, verified_mask=0. Copy и Fill не исполнялись. Отсутствие результата не является ошибкой исполнения этих операций. SMAP включён, GOP прошёл обе стадии, картинка при сравнении совпала, cleanup_status=OK. app_server сообщил об отсутствии композиции.

## Причина остановки и пределы вывода

[NativeEnginePark.cpp](../kernel/NativeEnginePark.cpp#L145) при захвате считывает младшие 16 бит BCS0+0x3a0. [CandidateBootExercise.cpp](../kernel/CandidateBootExercise.cpp#L280) выводит два сырых байта. 7 и 112 дают 0x7007. В строке 152 проверяется равенство целых байтов при индексе меньше 12. К этому моменту проверены отключённое пустое кольцо и выравнивание HWS. Проверка SQ и переключение ещё впереди. Пара не удовлетворяет условию драйвера. Не установлено, что она означает в исходном Legacy и можно ли из неё безопасно продолжать.

[Linux i915, intel_lrc_reg.h](https://codebrowser.dev/linux/linux/drivers/gpu/drm/i915/gt/intel_lrc_reg.h.html#69) определяет 12 позиций и маски 0x000f и 0x0f00. В таком разборе write=7, read=0, оставшиеся 0x7000 этими масками не описаны. Простое маскирование не даёт равенства. [reset_csb_pointers](https://codebrowser.dev/linux/linux/drivers/gpu/drm/i915/gt/intel_execlists_submission.c.html#2804) программно задаёт позиции после получения управления. Этот пример не устанавливает смысл входного значения 46D4 после EFI. Нельзя считать 112 индексом, подменять пару на 7/7 либо приравнивать её к подтверждению пустой очереди.

## Повтор проверки

На Linux в дереве исходников ISO оба разбора завершились с rc=0. Совпадают сессия, итог и место отказа. D задаёт частный каталог владельца. Сырые журналы и SID в Git не входят.

```sh
python3 -B experiments/run002/kernel/classify-candidate.py "$D/RENKU-N150-RUN002.txt" --early "$D/RENKU-N150-EARLY.txt" --route "$D/RENKU-N150-ROUTE.txt" --syslog "$D/syslog" --mode-detail
python3 -B experiments/run002/kernel/classify-candidate.py --kernel-only "$D/syslog"
```

Отдельно проверены две производственные функции на моделях Linux с UBSan. [Скрипт воспроизведения](TL13-TL107/replay-owner107.py) запустить по абсолютному пути командой python3 -B из корня чистого дерева f777182. Он временно дополняет стенды и проверяет только условие отказа с остальными синтетическими входами. rc=0. При положительном контроле разрешение смены режима намеренно отзывается на следующей границе. Bind тестируется отдельно. На реальном ноутбуке до него не дошли.

```text
MOCK capture=7007 csb_refusal=1 admission_callback=0 no_switch=1
MOCK capture=0007 csb_refusal=1 admission_callback=0 no_switch=1
MOCK capture=0707 csb_refusal=0 admission_callback=1 no_switch=1
MOCK separate_bind=7007 accepted=0 writes=0
MOCK separate_bind=0007 accepted=0 writes=0
MOCK separate_bind=0707 accepted=1 writes=4
```

## Приоритет TL14

1. Добавить 0x7007 к сквозной регрессии из Legacy при STOP=0, IDLE=1, eq_invalid=1, mask_all=0. Прежняя матрица TL из 12 равных пар покрывала только выбранные согласованные значения. На этом устройстве прочитана другая комбинация.
2. Установить формат и применимость CSB_PTR до и после принятия BCS0 на 46D4. Разделить исходный снимок, права и условия инициализации собственной очереди, активную проверку и безопасное завершение. Не ослаблять защиту чужого состояния. Если нужны дополнительные показания, включить их в следующую полезную итерацию.
3. Проверить одновременно NativeEnginePark, BcsDeviceState, BcsPollingBinding, NativeGpuMmio, модель устройства, отчёты и валидаторы shell/Python. Воспроизведение одного отказа и разрешение одной проверки не доказывают рабочий переход. Проверить отказ до публикации и положительный путь с одной отправкой и восстановлением ресурсов. До этого аппаратная приёмка M1 открыта. Повтор №107 не нужен.
