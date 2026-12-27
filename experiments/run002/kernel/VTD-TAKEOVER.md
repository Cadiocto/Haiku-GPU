## 2026-12-26 · RUN002 / CP37-D · TL01 TEAM + A1 · интеграция на Linux

Рабочие и восстановительные операции имеют отдельные удержания под тем же поколением экрана. До ARM при исходном TES=0 нет квалификации адресов за GGTT. До CONFIRM нет снимка и записи политики. При потере права отката или неизвестной публикации ресурсы остаются у резидентного владельца. Возврат требует подтверждения завершения, снятия GGTT, восстановления своего корня и политики, последнего сравнения и освобождения всех владельцев. Подробности в [TL01](../evidence/TL01-GOP.md).

---

# R16 · Передача выделенного DRHD ядру RenkuOS

Статус на 20.12.2026. Ядро проверенного Live впервые разрешило и загрузило `generic/n150_platform_46d4_contract/v2`. Подтверждение на физическом 46D4 отсутствует. Исторический аудит до R16 оставлен ниже для сравнения.

## Решения по архитектуре

В [Linux v6.16](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/i915_pci.c) ADL-N использует профиль ADL-P. [Intel IOMMU](https://github.com/torvalds/linux/blob/v6.16/drivers/iommu/intel/iommu.c) устанавливает домены и выполняет инвалидацию. [Код GEM](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/i915_gem_gtt.c#L26-L60) подготавливает DMA scatterlist. [GGTT](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/gt/intel_ggtt.c) потребляет DMA-адреса. [PCI BSM](https://github.com/torvalds/linux/blob/v6.16/arch/x86/kernel/early-quirks.c) поколения 11+ читается парой dword из конфигурации, см. [0xc0/0xc4](https://github.com/torvalds/linux/blob/v6.16/include/drm/intel/i915_drm.h).

В закреплённой версии RenkuOS готовый менеджер Intel IOMMU отсутствует. В экспериментальном образе функции ядра разделены между Platform46d4, NativeVtdOwner и NativeTranslatedDma. Первый владеет сроком допуска, второй контролирует записи AML, третий проводит переход на отдельный домен и выдаёт адреса GPU. Первый открывший дисплей кандидат запускает ровно одно задание до выдачи отображения приложению. Резервирование PCI выполняется перед n150_open. Модуль отчёта только читает результаты.

| Требование | Как оно реализовано |
|---|---|
| Защита памяти и старого дерева | Проверка актуальных DMAR и EFI, состояния VM, старого RTADDR и каждого дочернего узла, резервов RMRR и scanout. Ограниченный IOVA, права RO/RW, отдельные таблицы и точечные отображения. Общий DRHD только читается. Любое неизвестное состояние запрещает переключение |
| Независимость ширины адресов | AW=1 или 2 выбирается по SAGAW/MGAW текущего IGD. Сохранены предел IOVA в 39 бит и независимая проверка старого AW. Закрепление RAM само по себе не даёт устройству адрес |
| Владение и питание | Ядро связывает допуск с реально смонтированным пакетным BFS N150CandidateLab на USB. Проверяются точный идентификатор, нулевая ревизия, ECAM, D0, границы BAR, единственный издатель панели, AML/PCI и остановка ОС. Повторный запуск в этой загрузке закрыт |
| Инициализация до переключения | После фиксации страниц и таблиц под GT/render forcewake проверяются GuC и его DMA, маски движков, media wake. Требуются холодные кольца и отсутствие ошибок. STOP_RING с подтверждением MODE_IDLE устанавливается на присутствующих движках, состояние проверяется до и после записей. Сверка с [i915 stop_cs](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/gt/intel_engine_cs.c), [forcewake](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/intel_uncore.c) и [GuC](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/gt/uc/intel_guc_reg.h) |
| Только установленный домен допускает работу | После проверки нового корня и TES владелец возвращает проверенные неактивные движки к исходному состоянию STOP. Отправка разрешена только на BCS0. Перед возвратом прежнего корня владелец снова паркует движки. Одна фиксированная пара в закрытом контексте. [i915 CSB](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/gt/intel_execlists_submission.c) служит источником протокола. Соблюдается барьер до возврата DMA. Требуются подтверждение переключения, синхронизация кэша, байты и защитные области |
| Выход | Восстановление HWSP, GGTT, STOP и режима BCS до возврата старого дерева. Следом восстановление состояния движков и сравнение 9 216 000 байт поверхности. Неподтверждённое завершение или потеря владения удерживает зависимые ресурсы. Повторной отправки и принудительного reset нет |

## Допущения и границы

Доверенная UEFI после передачи управления соблюдает [DMAR и контракт платформы Intel](https://cdrdv2-public.intel.com/831418/vt-directed-io-spec.pdf). Доверенная сборка имеет одного владельца IGD, посторонние привилегированные программы не пишут через произвольные физические отображения. DMAR opt-in, ExitBootServices и согласованные чтения по отдельности не дают блокировки SMM. Для произвольной модифицированной прошивки такой гарантии у драйвера нет. Если замечено нарушение границ, дальнейшие операции запрещены. Блокировки ядра действуют на поддерживаемые пути ОС. Имя тома и USB ограничивают среду исполнения, криптографической аттестации загрузки нет.

В этом опыте исключены активное состояние TES при входе, queued/scalable takeover, включённый GuC, непустая очередь, переиспользованные страницы прошивки и неподходящая политика кэша. Это границы холодного запуска текущего драйвера. Они не являются общими требованиями i915. Для активного домена потребуется участие прежнего владельца и сохранение всех потребителей. Отключение защиты памяти для обхода отказа запрещено. Реальные значения определяются на ноутбуке, типовой CAP или успешный запуск 46D1 в алгоритм не входят.

## R17 · Какие ограничения не относятся к требованиям i915

- В [i915 GEM](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/i915_gem_gtt.c#L26-L60)
  отображение выдаёт Linux DMA API; [i915 GGTT](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/gt/intel_ggtt.c)
  получает DMA-адрес. [Intel IOMMU](https://github.com/torvalds/linux/blob/v6.16/drivers/iommu/intel/iommu.c)
  владеет доменами отдельно от графики. Одноразовая замена и возврат RTADDR
  при работе firmware scanout — не требование Gen12, а следствие экспериментальной
  архитектуры RenkuOS. Не переносить этот переход на каждый BO или кадр.
  Следующая архитектурная ступень после проверки первого запуска — удерживать
  один домен всё время жизни единственного владельца IGD, отдавать графике
  только pin/map/unmap с подтверждённым завершением. Не заменять текущего
  владельца неизвестной активной трансляции и не трогать общий DRHD.
- В [i915 intel_gtt.c](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/gt/intel_gtt.c)
  i915 сам размещает типы кэша в PAT, включая UC в слоте 3. Для частных
  PPGTT-страниц не нужен именно этот номер. Кандидат теперь использует
  устойчивый UC из уже действующих слотов 1–3, фиксирует его на всю эпоху,
  повторно проверяет перед отправкой и при снятии ресурсов, не пишет PAT/MOCS.
  GGTT PAT0 и MOCS3 в командном потоке остаются прежними: другие значения
  не квалифицированы. Исчезновение выбранного UC не даёт сменить слот под
  опубликованной таблицей.
- Отличать защитные инварианты (изоляция памяти и scanout, корректный IOVA,
  разделение таблиц, отсутствие второго владельца, drain и подтверждение
  CSB перед освобождением) от границ минимального эксперимента (USB-only,
  один запуск, только холодный legacy VT-d, без GuC, пустые выделенные GGTT
  слоты). Последние можно заменить реализацией соответствующей стадии, но
  нельзя просто убрать из холодного пути: он не сохраняет живой планировщик.

## Исторический аудит до R16

# RUN002: integrated-graphics-only VT-d takeover

The exact rev-2 DMAR decoder in `N150DmarProfile.h` requires a single
segment-0 endpoint 00:02.0 in the first DRHD, INCLUDE_PCI_ALL with IOAPIC/HPET
scopes in the second, and a single GPU RMRR. The result is a routing inventory,
not native ownership. Chuwi v3 saw GSTS=0x40000000 on both units once; it did
not capture their quiesced register state or rule out firmware activity.
Keep the identity path closed in the current Live.

| Phase / actor | Ownership actually established / missing |
|---|---|
| UEFI and GOP before CPU handoff | Firmware owns boot-time configuration, including possible VT-d setup. [UEFI ExitBootServices](https://uefi.org/specs/UEFI/2.10/07_Services_Boot_Services.html#efi-boot-services-exitbootservices) ends boot services, not runtime services or platform management execution. Pinned RenkuOS `src/system/boot/platform/efi/arch/x86_64/arch_start.cpp:109–149` retries the map key and enters the kernel, with no IGD-specific VT-d/GT ownership transfer. |
| RenkuOS kernel and drivers | No Intel IOMMU bus manager or kernel device DMA-domain API was found in the pinned `src/system/kernel` and `src/add-ons/kernel/bus_managers`. VM `B_FULL_LOCK` and `get_memory_map` retain CPU RAM and return physical addresses, not a requester-specific DMA map. The experimental PCI manager owns managed configuration/D0 and prevents a second Intel driver; the ACPICA fence covers known OS-side AML/GAS/config/PM writers. Neither stops SMM nor proves exclusive access from other privileged code. |
| Candidate owner before submission | `CandidateVendorProfile.cpp::qualified` loads the lower contract; without it, no vendor callbacks are returned. `NativeVtdOwner::hold` requires that provider and the AML fence; `NativeIdentityBackend.cpp` uses protected resources and live remapper reads. `NativeForcewake.cpp` establishes GT/render wake separately and `NativeCachePolicy.cpp` validates live PAT/MOCS. Forcewake does not give the requester a private DMA domain. |
| Engine running or uncertain | GPU can autonomously fetch GGTT, ring, context and PPGTT and post data. Neither closing the handle nor revoking software admission proves those reads and writes stopped. Require actual CSB switch-away, idle/empty queue, no fault, ordered completion and cache visibility; restore HWSP and GGTT, then revoke DMA and release pages. Quarantine on uncertain completion. |

[VT-d architecture](https://cdrdv2-public.intel.com/831418/vt-directed-io-spec.pdf)
distinguishes second-level host physical address width (validated against
platform and remapper capabilities), IOVA/AGAW, and Intel graphics virtual
addresses (GGTT/PPGTT). The 39-bit test aperture is not 48-bit PPGTT
qualification and does not widen device DMA. [Linux intel IOMMU](https://github.com/torvalds/linux/blob/v6.16/drivers/iommu/intel/iommu.c)
owns DMA domains and handles device-scoped reserved regions; [i915 GGTT](https://github.com/torvalds/linux/blob/v6.16/drivers/gpu/drm/i915/gt/intel_ggtt.c)
consumes DMA-addressed scatterlists, not assumed CPU physical addresses.
[OpenIndiana ADL-N matrix](https://github.com/Cadiocto/WhateverXe-MiniBook-X-N150/blob/a40a4ea9d5807eb0521639d48c67463cc0d875b2/gpu-n150/docs/ADLN_PORTING_MATRIX.md)
supports separate limits and a runtime fuse census for media; it does not
qualify the RenkuOS kernel or give permission to enable engines.

A prospective qualified takeover touches only the explicit IGD DRHD, not the
INCLUDE_PCI_ALL unit. Before any store: prove that only 00:02.0 routes through
it; establish documented authority to replace root/context and preserve the
effective GPU RMRR, boot scanout, and any firmware-dependent mappings; prove
live legacy capabilities and cache coherence/mode. Preserve exact original
state with a quiescence policy across the handoff. A retained VT-d context
should map only verified resources, including the original display/firmware
ranges where needed, plus owned BCS pins. It needs real context-cache/IOTLB
invalidation and write drain before any page can be freed. A per-device domain
limits DMA by that requester; it cannot protect an MMIO/GT takeover against
arbitrary privileged firmware writes. Linux assumes a supported/trusted
platform and does not infer a firmware lease from GSTS or a PCI ID.

`VtdSecondLevel.h` now builds a detached legacy VT-d second-level image for
that alternative: 39-bit IOVA, explicit 4 KiB RO/RW leaves, independently
bounded host PA, no present holes, no PA aliases or table-as-payload mappings.
It does not acquire or install a context and is never called by the identity
path. The missing kernel boundary is the device-scoped boot transfer and
activation/restore/invalidation owner to replace the absent provider checked
by `CandidateVendorProfile.cpp::qualified`. To change the decision, implement
that owner and verify effective preserved mappings, remapper state and
firmware/GT cooperation without any writes to the other DRHD. QEMU can then
check an emulated VT-d invalidation/rollback path, but only real Chuwi can
qualify takeover with scanout preserved. Another v2–v5 snapshot cannot.

Checkpoint 25 packages the second-level image in real native pinned pages,
and emits a detached legacy root with exactly one context entry for requester
00:02.0. It has no operation to publish the root. Reject host-page aliases,
including root/context backing accidentally selected as DMA payload. A
failed pre-installation discard retains the area. Native compilation and
a mock VM checked allocation, image bytes, all five partial map failures
and deferred discard; no remapper walked these tables. The boot-owner gap
and qualification criteria above remain unchanged.

## Scoped register transaction (checkpoint 26)

The experimental copy session now uses `DmaSession`. The chosen translated
route shares only the retained scope (PCI/config, display, AML/firmware and
fresh DMAR), not the identity address calculation or TES=0 policy. Its
`mapPinnedPage` returns a distinct IOVA from the proved aperture, and
`seal` activates staged mappings before GGTT/PPGTT or submission. Live
RMRR and scanout backing must be independently reserved/verified by the
handoff owner. Their identity ranges are merged only where the actual
address and policy match; active scanout inside the RMRR is mapped once.
BARs, ECAM, both DRHD windows, stolen memory and RMRR stay out of BCS
private allocation. The table allocator rejects all table/data collisions.

The native code maps only the dedicated DRHD writable. The register backend
checks legacy mode, capability and drain support and initiates SRTP,
context-cache invalidation and IOTLB invalidation with read/write draining,
and then TES. It checks the resulting status and exact root. After
ordered engine retirement, HWSP detach and GGTT restoration, it runs
drain/invalidation again, restores the formerly cold DRHD to its original
root and TES, and proves the restored state before returning payload/table
pins. A failed or uncertain transaction quarantines the epoch and preserves
pins; it does not attempt blind recovery. The inclusive DRHD is never
programmed, including if its own TES is enabled. This narrow transaction
refuses initially active IGD translation, scalable roots, QI/IR or
unqualified capabilities rather than overwriting them.

QEMU 10.0.13 q35 + emulated Intel IOMMU + EDU: the same register code
installed a dedicated fixture root for simulated requester 00:03.0,
performed a DMA copy with PA distinct from IOVA, and restored the original
root and TES. An independent run tried writing a read-only leaf, left that
page unchanged, and confirmed the error blocked restore and retained the
root. This is actual DMA in the emulator, not a graphics execution, boot of
RenkuOS with the candidate, or proof of IGD scanout custody. Test fixture
has no RenkuOS driver alias and no access to disks or a network. Format
references: [VT-d register chapter](https://cdrdv2-public.intel.com/831418/vt-directed-io-spec.pdf),
[Linux v6.16 Intel IOMMU registers](https://github.com/torvalds/linux/blob/v6.16/drivers/iommu/intel/iommu.h),
[QEMU EDU device](https://www.qemu.org/docs/master/specs/edu.html) and its
[QTest protocol](https://www.qemu.org/docs/master/devel/qtest.html).

The lower kernel firmware contract is now explicitly version 2:
`CandidateVendorProfile.cpp::qualified` still refuses without
`generic/n150_platform_46d4_contract/v2`. A positive provider must
certify ownership of the old root and mappings and reserve them, validate
the fresh RMRR and current scanout against the boot memory map, prove an
isolated IOVA aperture and effective host PA width, and demonstrate
requester quiescence through both switch and rollback. It must not
derive any of this from TES, the historical OI fixture, lack of an ACPI
writer, or the successful EDU test. Until that platform-specific provider
and proof exist, the candidate cannot publish commands on Chuwi.

Checkpoint 27 further separates the platform host-width limit from the
translated address selected for a BO. The grant's host width cannot exceed
the live DMAR host width. The observed legacy root page must be confirmed as
reserved, is rejected if it conflicts with preserved identity mappings or the
private IOVA window, and is forbidden both as payload and in the new native
table arena. Both guarded source pages of the BCS pair are read-only to the
translated requester; destination, control pages and page tables keep the
rights needed for execution. The identity lane keeps its bytewise proof and
does not claim page-level VT-d enforcement. QEMU's separate RO test exercises
the underlying enforcement; the BCS job's mapping roles are covered by the
mock native job, not QEMU graphics.

## EFI reservation handoff and predecessor checks (checkpoint 28)

The x86_64 loader emits the optional renku/n150/efi-reservations/v1 boot item
only from the successful ExitBootServices memory map. The kernel imports it
via an aligned private copy, retaining the existing kernel argument ABI.
Archival replay, OVMF normal boot, an older EFI loader and an injected stale
map key plus incompatible inventory version exercise the distinction.
BootReservationCheck.h is used by the native translated acquire path with
the freshly decoded DMAR, retained scanout and the actual preceding RTADDR.
Absence, conflict or invalidity refuses this path without affecting RC2.

The native cold legacy path now walks the former root/context/second-level
tables for exact requester 00:02.0. It accepts a deliberately bounded subset,
rejects unexpected requester entries, cycles, aliases and non-4K formats,
and never follows a data leaf. Every table-page read requires an exact
firmware-reserved boot range, no conflicting display or device region,
independent platform retention and a page not on the native VM allocator's
usable lists. The old table set may not supply payload or a new VT-d table
backing page. Exact bytes are rechecked before going active and before
return; after accepted acquire unexpected change latches a refusal instead
of attempting blind restoration.

These checks do **not** prevent firmware from writing. The missing v2
provider must independently prove that no firmware/other kernel actor can
use or rewrite the dedicated IGD route, and that BCS/RCS/media and other
non-display requests can be parked across both TES transitions while
permitted firmware/scanout ranges remain usable. A compliant UEFI memory
map, an idle observation, DMAR opt-in, or earlier EDU IOVA success cannot
supply this proof. No provider is registered based on those observations.
See the [UEFI Boot Services contract](https://uefi.org/specs/UEFI/2.10_A/07_Services_Boot_Services.html)
and the [ACPI system address map](https://uefi.org/htmlspecs/ACPI_Spec_6_4_html/15_System_Address_Map_Interfaces/uefi-getmemorymap-boot-services-function.html).

Checkpoint 29 checks every 4 KiB page of the RMRR and scanout against the
RenkuOS VM allocator, rejecting a live RAM page even in the middle of an
otherwise reserved span. This runs in addition to the fresh EFI memory map,
exact native scanout and retained custody predicates; it cannot supply the
missing independent firmware/engine exclusion.

## Transition hardening and ordering (checkpoint 30)

Before every DRHD store the register transaction revalidates the expected
RTADDR/GSTS pair, identity and capabilities, fault state, completed command
bits, protected-memory state when implemented, and the independently held
park. It also checks the predecessor after syncing the new tables, after
activation and before dropping them on return. A mismatch after an uncertain
mutation retains the backing pages. The [VT-d registers
specification](https://cdrdv2-public.intel.com/831418/vt-directed-io-spec.pdf)
defines RTPS as completion state for SRTP, not proof of exclusivity.

Earlier BCS startup could clear STOP_RING/change execlists mode before
translated DMA had been activated, or postpone restoring those changes until
after rolling DMA back. Opening and finding GGTT slots is now read-only.
The queue may make its temporary BCS cold-mode changes only after the DMA
mapping is sealed. Cleanup restores HWSP, GGTT and BCS mode before the DMA
owner may restore TES/RTADDR. A partially attempted mode change is restored
even if no GGTT entry was written; uncertain cleanup retains pinned memory.

A host integration fixture connects production translated DMA, CopyJob,
BcsContext, BcsDispatch and GgttReservation. It models the OS mappings and
engine, validates both packet rectangles and source/destination data, and
tests early close, successful and partial results, missing CSB retirement,
lost DMA ownership and GGTT restoration failure. It does not execute a
hardware GPU command. The separate QTest EDU fixture tests the remapper.

## 46D4 custody assessment

| Requirement | Status / enforcing component |
|---|---|
| EFI boot services stopped | UEFI-defined after a successful ExitBootServices. Covers boot services, not an exclusion of SMM or later firmware paths. |
| Platform-initiated DMA scope at transfer | VT-d DMAR flag bit 2 advertises restriction to RMRR **at transfer** on a conforming platform. Does not confer a lock on DRHD register programming or prove a drained graphics engine. |
| Exact PCI requester and OS writer exclusion | Candidate PCI reserve plus D0/config gate; AML write/sleep gates for the known mappings. No common DRHD writes; no competing RC2 kernel driver in the candidate package. |
| Legacy predecessor mapped and still reserved | Kernel checks the real prior root and every dependent table before dereferencing; type and complete spans come from the actual EFI boot, separately excluded from usable VM RAM. Table identity and comparison are observations, not custody. No boot-side header carries physical authority. |
| BCS0 queue ordering enforced by the kernel | Opens read-only and selects free slots before seal; after seal only fixed private context/GGTT/job packets; restores queue backing and BCS mode before VT-d return. Doesn't park RCS, VCS or VECS outside this scheduler, or stop arbitrary GT traffic. |
| Whole transition safe for panel/RMRR under exclusive custody | **Not established**. Need a board/firmware-specific documented owner for writes to the dedicated DRHD and a confirmed method to bar and drain non-display requesters throughout both transitions while RC2 scanout traffic remains permitted. Current DMAR or QEMU cannot prove it. |

The old RTADDR may only be preserved/read as a reserved *legacy* root after
validated custody. An early-kernel takeover would avoid relying on a
firmware table only if the boot contract explicitly relinquishes that
dedicated unit, rejects all stale references, and allows the kernel to
maintain its own ROOT/TES for the boot lifetime without losing scanout.
Neither the reserved-range manifest nor opting in via a boot flag provides
that permission. The missing result is a board-specific firmware ownership
guarantee (e.g. validated handoff documentation for this exact firmware and
an implementation that enforces requester parking). A read-only screen/DMAR
snapshot cannot replace it. Do not write firmware settings or publish the
v2 provider based on an assumption.

Sources: [Intel VT-d section 8.1 DMAR flag](https://cdrdv2-public.intel.com/671081/vt-directed-io-spec.pdf#page=156),
[UEFI 2.10 section 7.4.6](https://uefi.org/specs/UEFI/2.10/07_Services_Boot_Services.html#efi-boot-services-exitbootservices).

The actual Chuwi candidate now rejects empty/partial v2 callback tables
before acquiring display or DMA resources; it does not reroute to identity
DMA. Prior identity-policy tests remain separate. The kernel's submodules
are located through the prefix of the packaged ELF add-on
`generic/n150_offscreen_review`; the v2 provider at R15 remained an independent,
then-unimplemented authority. Its R16 implementation and limits are above.

## TL10 · BCS0 return barrier

Admission rejects an enabled ring. After one completed paired LOAD the
platform accepts either the original disabled tuple or the owned ring with
its exact encoded tail, drained head and a stable control word. See
[Gen12 evidence and restrictions](../research/TL10-GEN12.md).
The return token binds this evidence to the lease generation. With all
clients stopped, STOP and idle become prerequisites for HWSP detach and
GGTT rollback. The parked state must survive through VT-d restore including
synchronous context and IOTLB invalidations with read and write drain.
Disagreement retains the dependencies. There is no retry of the LOAD.
The internal platform ABI is v5, profile v4. GGTT v4 and report V1–V4
remain unchanged. The automatic exercise still allows only one pair.

## TL11 publication and withdrawal

For the one-shot candidate, reject a legacy initial GFX_MODE before
publishing the translated root. Neither possible post-LOAD value of
RING_CTL is a precondition the owner can establish in advance. The
original BootReceipt still requires a retired LOAD for restored=7.

The additional SubmissionTrace records actual stores, binding checks,
SQ restoration and cancellation separately. It is never an authority.
The managed MMIO owner retains all 16 initial SQ dwords, requiring eight
invalid entries. Guarded writes match a shadow image, HWS_PGA, empty
CSB and evidence, firmware reset, ring, idle and PTEs through LOAD.
The final time sample follows those checks. Each attempt remains under
the resident owner, the screen epoch and its power and translation
leases. Multiple reads cannot establish exclusion by themselves.

Only a still-owned attempt with no LOAD store and an unchanged idle
device may close by withdrawal. A failed proof is final. A positive
proof consumes the dispatch ticket but leaves the DMA mapping pinned.
Park using the exact disabled entry ring under recovery authority.
After verified STOP, remove the driver's Valid bit first and restore
only the dwords actually changed. Recheck all 16, restore HWSP and CSB,
restore and invalidate GGTT, return the previous translation root and
its invalidations, and release the screen last. Successful completion
uses the same stopped SQ return after the independent CSB, nonce and
pixel proof. A failed park, lost writer or ambiguous LOAD retains custody.

See ../research/TL11-PUBLICATION.md for register evidence. Exercise the
current tree with bash tests/run002-vtd-native/check.sh --with-joined.
The test-only host interposition marks the actual write32 call and the
accepted pin inside it. The former third-ENTER trigger has been removed.
