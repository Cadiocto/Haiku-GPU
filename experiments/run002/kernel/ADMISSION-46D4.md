## TL14 F9–F10 · контроль GT

Собираются вместе platform_46d4_contract/v8, candidate_46d4_profile/v7 и display_owner/v7, scanout-gate/v3 и ggtt-gate/v4. Submission остаётся v1 размером 160 байт. Для TL14 требуется [поле gt и подтверждение закрытия](../research/TL14-GT.md). Версия и SID клиента сверяются с ядром. Совместное использование старого производителя n150_origin и нового сборщика журнала приводит к отклонению ROUTE.

## TL14 F3 · действующая редакция

[Условия проверки reset, CSB и возврата](../research/TL14-CSB.md#tl14-f3--актуальный-однократный-протокол-46d4) заменяют правила TL13 и TL14 E для нового кандидата. Собственный старт 0, события 1 и 2, контроль HWSP tail=2 и полного слова до и после STOP. TL13 и E ниже относятся к историческим отчётам.

## 2026-12-27 · RUN002 / CP37-D · TL13 · однократное владение BCS0

Для нового кандидата нужны совместно собранные scanout-gate/v3, ggtt-gate/v4, display_owner/v7, platform_46d4_contract/v7 и candidate_46d4_profile/v6. Версии ниже относятся к предыдущим этапам. Бинарные модули разных сборок не смешивать. Номер версии записи submission остаётся 1, размер 160 байт. Исторический отказ legacy_unsupported разбирается как отсутствие аппаратной отправки. Для допуска исходного Legacy требуется отдельное решение резидентного владельца. Подробности и ограничения указаны в [описании жизненного цикла](../research/TL13-LEGACY.md).

На этапе Activate до проверки исходной привязки сохраняется наблюдение n150_cold. csb_lo и csb_hi дают два младших байта регистра относительно BCS0 +0x3a0. eq_invalid передаёт исходный бит 0 EL_STATUS_LO, в Legacy его смысл для состояния Execlists не предполагается. mask_all отражает только равенство исходного HWSTAM полному набору единиц. Поля не содержат адресов или дескрипторов. Наблюдение не участвует в принятии решения, не добавляет чтений MMIO и не заменяет проверку разрешения.

Запись выводится с SID после n150_submission и до n150_timing. Неподдерживаемые позиции сохраняются в отчёте при отказе до переключения. Для совершившегося или неопределённого перехода исходные значения обязаны совпадать и находиться в диапазоне от 0 до 11. Запись необязательна для старых журналов, а также при отказе до выборки. В ROUTE она сохраняется как cold. classify-candidate.py проверяет совпадение с исходным syslog, если тот предоставлен. В режиме --kernel-only для неуспешной сессии проверяется и выводится та же строка. Наличие сырых значений не подтверждает исполнение.

Физические исходные значения CSB и HWSTAM для №105 неизвестны. Варианты 0xf00f и 0x0102 служат отрицательными тестами, не считаются результатом наблюдения на N150. Контрольные команды выполняются из корня проекта через bash tests/run002-vtd-native/check.sh --return-only.

Для исходного legacy при capture.hws, capture.csb, capture.sq и activate.* снимок уже сделан. При capture.image его ещё нет. При capture.engine отказ возможен до чтения курсора или на повторном сравнении. После принятия режима отказ фазы capture невозможен. Для отказа Legacy до первой записи активации причина owner возможна лишь при отзыве разрешения на activate.engine.

Непосредственно после выборки времени перед каждым из четырёх слов SQ и LOAD под той же блокировкой повторно проверяются полномочия, питание, подтверждение перевода VT-d, контроль кеширования, выбранное окно, семь PTE и соседние 505 записей, GuC, состояние BCS0, SQ, HWSP и память подтверждения. Проверка HOLDS сама по себе не подтверждает неизменность соседей. Повторные чтения не заменяют исключительное владение. Это не жёсткая гарантия длительности доступа к MMIO. Контроль времени после записи и запрет повтора при неясном результате сохраняются. Удлинение критического участка на N150 ещё не измерено.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 TEAM + A1 · интеграция на Linux

Согласованная связка scanout-gate/v3, display_owner/v6, contract/v4 и candidate_46d4_profile/v3. Старый поставщик не допускается. Сначала TAKE, затем подтверждение неизменных групп GGTT при доказанном TES=0, затем первый снимок. Получение клона необратимо запрещает новое упражнение. При неполном доказательстве сохраняется отказ до первого опасного действия. См. [интервал консоли](../boot/GOP-INTERVAL.md).

---

## 2026-12-26 · CP37-D · условия доступа к кадру

Обязательны согласованные display owner v5, platform contract v3 и candidate profile v2. Интерфейсы отчётов остаются прежними. Первое открытие сериализовано до клона. Нужен гарантированный запрет конкурирующих записей на всём интервале от первого park до возврата. По закреплённым исходникам консоль имеет RW и CLONEABLE. Проверка exclusive отклоняет этот случай. После отказа новая работа закрыта, для восстановления требуется сохранное владение. Детали и пределы проверки приведены в [записи CP37-D](../evidence/CP37D-SMAP-HOST-2026-12-26.md).

---

# Candidate 8086:46D4 submission admission

This is an experimental kernel path for subsystem 1E50:8039, revision 0,
not an option in the stock RC2 release. PCI identification by itself supplies
no power, DMA, GGTT, or execution ownership.

| Boundary | Enforced here | Not inferred |
|---|---|---|
| Device and panel | The separate Intel candidate reserves the PCI function first. The PCI/D0 gate compares raw segment-0 ECAM with the bus manager. A single RC2 primary plane, BAR2 offset, stable GGTT PTEs and actual stolen backing are rechecked. | Matching a PCI ID does not prove a panel or secure ownership. |
| Platform contract | `generic/n150_offscreen_review/candidate_46d4_profile/v1` exists and checks an independently retained kernel contract against exact BARs, ECAM, freshly parsed DMAR, and scanout. The separate generic/n150_platform_46d4_contract/v2 is packaged only in the candidate Live. | A saved diagnostic, copied N100 data, or AML write exclusion cannot prove SMM and other non-ACPICA writers are out of the picture. |
| DMA | The native AML veto spans the retained platform epoch and IGD-only root exchange. The identity backend rechecks both live remappers. Pinned pages cannot alias BARs, RMRR, stolen or scanout. | GSTS.TES=0 is only a hardware state, not permission to change translation or release pinned buffers. |
| Power / cache | Native PCI config fence and held GT/render forcewake acknowledgements; read-only PAT and MOCS validation before BCS. | No global PAT/MOCS programming, no display re-init, no blind reset. |
| Mapping and submission | Retained GGTT window, exact zero PTEs, private PPGTT, qualified context and fenced hardware status page before ordered ELSQ stores. | An invalid-looking PTE is not a reservation. |
| Retirement | Remove external callbacks that merely restated “retired”. Real native EIR/ESR + stable empty/idle evidence, fresh CSB activation and switch-away, ordered breadcrumb, nonce, WB cache sync and the guarded data check. Recheck protected scanout once before marking retirement, then restore HWSP before PTEs. | Idle alone or a single cookie/bit does not constitute execution or correct pixels. |
| Recovery | Before any published descriptor, exact guarded rollback. After uncertain publication/retirement, retain context, pins, PTEs and parent locks rather than attempting an unqualified reset. Terminal restart remains possible. | Neither forced bus reset nor speculative page unpin is safe on this board. |

The old circular dependency between the platform's “idle/retired” answers and
the driver's own retirement observations is removed. The contract only
grants resource custody; observations come from native mappings and the job.
The platform does not perform GPU retirement or accept an ioctl to bless a report.
Candidate startup avoids packager aliasing one Intel driver over the other.

The R16 USB image selects one driver and a kernel-only lease. Platform46d4
uses a trusted, conforming firmware boundary, documented in VTD-TAKEOVER.
Engine parking and the programmed DRHD are separate from that assumption.
The boot report distinguishes module loading, platform checks, execution
and data verification. QEMU VGA is never an eligible device.

Sources: [Intel VT-d architecture](https://cdrdv2-public.intel.com/831418/vt-directed-io-spec.pdf),
[Intel UEFI/IOMMU DMA mapping](https://www.intel.com/content/dam/develop/external/us/en/documents/intel-whitepaper-using-iommu-for-dma-protection-in-uefi-820238.pdf),
[i915 ADL-N IDs](https://github.com/torvalds/linux/blob/v6.16/include/drm/intel/pciids.h),
[i915 execlists](https://github.com/torvalds/linux/blob/v6.6/drivers/gpu/drm/i915/gt/intel_execlists_submission.c),
and the pinned RenkuOS PCI, ACPICA and VM sources used by the local build.

See [the scoped takeover audit and implementation boundary](VTD-TAKEOVER.md).

## TL14 E · историческая редакция до F3 · раздельная проверка CSB

В однократном Legacy помимо согласованных пар допускаются только два дополнительных снимка при исходном EQ invalid. Это 0x7007 из №107 и контроль 0x0007. Самого значения недостаточно. Требуются прежние проверки всех движков, STOP, IDLE, кольца, HWS, SQ, прав и повторных чтений. Уже работающий Execlists такой допуск не получает. После подтверждения режима под STOP и повторной проверки полномочий владелец программирует CSB_PTR и проверяет W=11. Только ответ с R=0 либо R=11 и нулём вне масок допускается по умолчанию. Сохранение неизменённых 0x7000 допустимо лишь для первого снимка 0x7007. Любое дальнейшее изменение этих разрядов запрещено. Привязка собственного HWS и повторная инициализация требуют точного совпадения с подтверждённым рабочим значением. На завершении W=1 подтверждается двумя событиями текущего контекста и HWSP, после STOP повторно проверяются события и возвращается рабочая точка W=11. Исходные байты Legacy остаются наблюдением.

Версия 14 в строке cold требует следующую строку csb. Поля raw, seed, bind, load, done, tail, stop, exit, mask передают исходное слово, подтверждение первой записи, привязку, наблюдение перед LOAD, завершение, последний хвост HWSP, снимок при парковке, контрольную запись при снятии привязки и младшее слово CSB_INTERRUPT_MASK. Число 65536 означает отсутствие наблюдения. Вывод отложен до выхода из критических секций. Исходные отчёты без расширения остаются читаемыми. Отказ после инициализации может удерживать ресурсы, любые результаты оцениваются вместе с записью submission и исходом задания. См. [сопоставление PRM и реализаций](../research/TL14-CSB.md).
