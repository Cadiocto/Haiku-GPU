# Частота CS_TIMESTAMP на 46D4

Сервис один раз сохраняет строку `N150_RCS_RATE` в журнале ядра.
В двух уже существующих вызовах `NativeEnginePark::sampleRender` он читает
CTC_MODE и, только при выбранном генераторе, RPM_CONFIG0. В это время
удерживаются GT и Render forcewake, BCS0 и RCS0 остановлены, обе страницы
BAR0 уже отображены как UC. Каждый результат сохраняется после повторной
проверки владения и состояния движков. Первая половина пары, оставшаяся
после неполной передачи, при следующей остановке заменяется новой.

| Поле | Значение |
| --- | --- |
| `gen` | Поколение дисплейной аренды для сверки с `N150_BCS_PCI` и `N150_BCS_WORK` |
| `ctc0`, `ctc1` | Бит 0 CTC_MODE по 0xa26c. Ноль выбирает опорный генератор |
| `rpm0`, `rpm1` | Биты 5–1 RPM_CONFIG0 по 0xd00, с сохранением позиций |
| `nominal_hz` | Частота в Гц при совпадении измерений. Ноль означает, что частота не определена |

Значение 4294967295 обозначает недоступное или пропущенное чтение.
Для CTC_MODE[0] = 1 Linux использует TIMESTAMP_OVERRIDE по 0x44074.
Эта страница находится за пределами отображений данного владельца,
поэтому сервис оставляет частоту неопределённой. Новых отображений,
запросов пробуждения и записей в регистры здесь нет.

В режиме генератора RPM_CONFIG0[5:3] выбирает 24, 19.2, 38.4 или 25 МГц
для кодов от 0 до 3 соответственно. Коды 4–7 не поддерживаются.
RPM_CONFIG0[2:1] выбирает делитель 8, 4, 2 или 1. Источник и делитель
проверяются по отдельности, в том числе когда две разные комбинации
дают одинаковое число Гц.

## Сверка после запуска

`owner-13/review-suite.py` заново вычисляет частоту по журналу из
`N150-Results.zip`. Поле `rcs_rate.status` показывает, попал ли номинал в
пересечение двух диапазонов, полученных из трёх отсчётов RCS0.
Возможны `IN_RANGE`, `OUT_OF_RANGE`, `NOMINAL_ONLY`, `UNSTABLE`,
`OVERRIDE_UNMAPPED`, `UNAVAILABLE` и `RESERVED`. При отсутствии строки
`rcs_rate` имеет значение null. Расхождение требует проверки частоты и
источника времени. Результат сравнения относится только к наблюдаемой
остановке. Он не меняет статус фиксированного рисунка, не заполняет
`NativeIrisIssuer` и не выдаёт приложению полномочия.

## Проверенные исходники

[Linux 8d3ae592](https://github.com/torvalds/linux/commit/8d3ae59288f1e7d58d76558a6ee96d533bc5019f)
сопоставляет [46D4](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/include/drm/intel/pciids.h#L690-L695)
с [профилем ADL-P](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/drivers/gpu/drm/i915/i915_pci.c#L860-L862)
и [Gen12](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/drivers/gpu/drm/i915/i915_pci.c#L681-L688).
[GETPARAM](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/drivers/gpu/drm/i915/i915_getparam.c#L189-L190)
возвращает частоту, вычисляемую по
[gen11_read_clock_frequency](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/drivers/gpu/drm/i915/gt/intel_gt_clock_utils.c#L31-L85).
Определения [CTC_MODE](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/drivers/gpu/drm/i915/gt/intel_gt_regs.h#L882-L886),
[RPM_CONFIG0](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/drivers/gpu/drm/i915/gt/intel_gt_regs.h#L32-L41)
и [TIMESTAMP_OVERRIDE](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/drivers/gpu/drm/i915/i915_reg.h#L728-L732)
сверены с [таблицей forcewake Gen12](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/drivers/gpu/drm/i915/intel_uncore.c#L1361-L1393).
Смежная строка `N150_RCS_TOPO` использует [пары EU и маску DSS Gen12](https://github.com/torvalds/linux/blob/8d3ae59288f1e7d58d76558a6ee96d533bc5019f/drivers/gpu/drm/i915/gt/intel_sseu.c#L254-L293).
