# 2026-12-27 17:58 +05 · RUN002 CP37-D · испытание №105 проведено · M1 BLOCKED на входе BCS0

Владелец передал данные одной физической сессии Chuwi MiniBook X N150, Intel 8086:46D4. [Однократный допуск](TL12-REVIEW105.md) использован. Повтор №105 без изменений не требуется. Сопоставление с [Live №105](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52102619739) по контексту запуска и формату отчётов. Сама сессия не измеряет SHA-256 носителя. Проверен код сборки `1fc967a3e32f2faba25226fc45d267890d91b14f`.

## Что изменилось на устройстве

| Контрольная точка | [№101](TL09-OWNER101.md) | №105 |
|---|---|---|
| Предложение ядра GGTT | no_context, 0 подходящих | issued, 136 подходящих, предложено 7 |
| Первая преграда | acquire_policy / no_grant | admission / legacy_unsupported |
| Временное DMA | NOT_STARTED | NOT_STARTED |
| Команды и проверка | 0 / 0 | 0 / 0 |

В №105 ядро просмотрело 11 776 позиций. В окне 30 сохранены семь исходных значений. Драйвер дошёл до проверки режима, но до окончательного закрепления позиций не дошёл. В [NativeGpuMmio.cpp](../kernel/NativeGpuMmio.cpp) вызов offer предшествует discover, а claim выполняется позднее. Отсюда совместимы allocation=issued, selected=none и reserve=denied. PTE не переписывались. Нулевые маски и отсутствие LOAD означают, что ни Copy, ни Fill аппаратно не проверялись.

Обезличенные строки ROUTE, совпадающие с потоком ядра

```text
grant source=kernel allocation=issued inventory=11776 eligible=136 pages=7 ranges=1 v=4
scan4 z=0 np=247 p=11529 guard=23 deny=11617 same=0 run=1 free=136 span=5 saved=7 change=0 miss=0 last=0 tail=0
windows allowed=1 tried=1 first=30 selected=none skip=engine reserve=denied
submission mode=legacy init_stop=0 stage=admission reason=legacy_unsupported words=0 attempt=0 posted=0 retired=0 sampled=1 stop=0 idle=1 pte=0/0 cancel=0 sq_restored=0 ring=0 binding=0
```

[NativeGpuMmio::snapshot](../kernel/NativeGpuMmio.cpp#L744) классифицирует исходное GFX_MODE[3]=0 как legacy. Это режим движка в момент измерения. В [coldInactive](../kernel/NativeGpuMmio.cpp#L346) управляемый путь отвергает его до смены домена и до записи PTE. Значение engine_busy_before объединяет разные причины и при idle=1 не доказывает занятости. [NativeCopyController](../kernel/NativeCopyController.cpp#L35) передаёт общий результат ENGINE_PARK_REJECTED / dma_transition. Ошибка переключения VT-d не зарегистрирована. Тайм-аута исполнения нет, submit_us=0 и poll_us=0.

Обе стадии GOP прошли, SMAP включён, attach успешен. Сравнение изображения дало picture=equal, очистка OK. app_server загрузил intel_extreme_n150 и сообщил об отсутствии композиции. Ускорение рабочего стола, Iris и видео не испытывались.

## Воспроизводимость

На Linux, из корня коммита сборки, путь D указывает на каталог с четырьмя файлами. Обе команды завершились с rc=0. Sessions matched, capture complete, syslog matched. Ядро отдельно подтвердило BLOCKED по той же причине. Две копии syslog побайтно совпали. Исходные журналы владельца и SID исключены из публикации.

```sh
python3 -B experiments/run002/kernel/classify-candidate.py "$D/RENKU-N150-RUN002.txt" --early "$D/RENKU-N150-EARLY.txt" --route "$D/RENKU-N150-ROUTE.txt" --syslog "$D/syslog"
python3 -B experiments/run002/kernel/classify-candidate.py --kernel-only "$D/syslog"
```

## Приоритет TL13 для Coding Agent

1. Закрепить эту комбинацию GGTT v4 и начального режима legacy как сквозную регрессию. Сохранить отдельную причину отказа режима, чтобы не путать её с загрузкой движка или ошибкой DMA.
2. Проверить чтение GFX_MODE для 46D4 и реализовать поддержанный жизненный цикл BCS0 из этого состояния. Сверить Intel PRM и инициализацию i915 с [анализом возврата](../research/TL12-RETURN.md). Снятие проверки legacy само по себе не решает [проблему оставшегося RING_VALID](TL11-REVIEW103.md). Его состояние после команды на этом Chuwi ещё неизвестно.
3. Подтвердить владение и корректное завершение либо безопасное удержание при неопределённости. В модели воспроизвести оба исхода CTL после команды, вход с legacy и регрессии Execlists. Для положительного пути нужны одна отправка, две независимые проверки, восстановление SQ/HWSP, семи PTE, VT-d и экрана. Сохранить RC2, поворот, GOP и SMAP. Следующий физический опыт — по отдельному допуску к новому хешу.
