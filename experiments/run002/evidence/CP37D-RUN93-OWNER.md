# RUN002 · CP37-D · испытание владельца №93 · 26 декабря 2026 года

Одна попытка Chuwi MiniBook X N150, Intel 8086:46D4 rev 00, 1E50:8039. Владелец указал №93. Имя USB-тома, GOP V3 и целевой драйвер в syslog согласуются со сборкой. Отдельная сумма записанной флешки не предъявлена. [CI №93](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426), код ea61158ef29da6b7bb40bfa09c5d893daecb6c65, ISO d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851.

## Физические наблюдения

* В журнале 184, 187, 1607 видны post_vm=0, включение SMAP, post_modules=0. Строки 1763–1771 подтверждают резервирование, GOP 1200×1920×32 stride 4800, сохранение scanout pipe 0, открытие, attach и модуль упражнения. Есть снимок работающего рабочего стола. Паника №92 в этом сеансе не повторилась. Плавность и полный набор тестов поворота не измерены.
* Ранний RUN002 получил NOT_RUN, затем RUNNING. Последняя из шести выборок RUNNING, end=window, result=1 v1=1 v2=0 v3=0, exit 2. ROUTE заканчивается на exercise_enter. Строка 1772 syslog фиксирует вход, 1775 возврат -2147483633 (B_NOT_ALLOWED), 1776 desktop is not composited. Причинной связи с соседними USB-сообщениями нет в предоставленных данных.
* Поздний результат LATE93.txt, 1718 байт, SHA-256 17f586ee5a4dca09743b626420c62dac1f2ce16eb8683dd158a3bcfe48cf875b. BLOCKED, startup=0, teardown=0, copy_status=1, color_fill_status=1, обе маски 0, elapsed_us=8009491. Подтверждены MEMORY_POLICY_REJECTED, acquire_policy, B_NOT_ALLOWED, cleanup=OK, dma_transition=NOT_STARTED, gpu_submission=NONE, verification=NONE. До активации DMA дело не дошло. domain_restored=0 не свидетельствует об ошибке восстановления.
* Фаза engine_restore, engine_mask=0x17, parked=1 отражает факт остановки в истории, picture=equal, scanout_detail cause=none. Чтение и сравнение кадра состоялись. V4 reason=none, valid_flags=0x1ffff, selected_pat=3, одинаковые пары MOCS3=0x05, PAT=03/01/02/00, L3=0x00100030. Первичного отказа MOCS, как в №84, здесь не зафиксировано.

## Вердикт TL

BOOT OBSERVED, COPY + FILL BLOCKED BEFORE SUBMIT. Драйвер в CandidateBootExercise.cpp:137–139 подставляет общий код для Blocked и StageFailed при отсутствии более ранней причины. В этом сеансе зафиксирован именно Blocked. Инициализация прошла. Точный предикат, остановивший подготовку, текущий отчёт не различает. Приоритет TL03 — prepareGuarded, preflight, discover, допускаемые слоты GGTT, planGgtt, stillOwned. Исправить диагностику первого отказа и раннее закрытие окна. Не считать свободными занятые или неизвестные PTE. Повтор №93 не нужен. Физический запуск нового ISO потребует отдельного решения владельца и TL.
