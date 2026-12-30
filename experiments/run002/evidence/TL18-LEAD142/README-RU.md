# RenkuOS · Intel N150 · Независимая приёмка Live №142

30 декабря 2026 г. · RUN002 / CP37-D · TL18 · Technical Team Lead

**HOLD для физической загрузки на Chuwi MiniBook X N150.** Целостность поставки подтверждена. Проверка на ноутбуке, установка и полная аппаратная приёмка остаются открыты. Для №142 запуск не рекомендован даже без нажатия ярлыка. Сохранить установленную RC2 и поворот.

## Что удалось проверить

[Actions №142](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52694197211), попытка 1. [Исходники](https://github.com/Cadiocto/Haiku-GPU/commit/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5) `299f56b47f4bbfd1f05661b79519e3eb1ed6eac5`, дерево `8604eaf4277f6df71bf65c1fa589e9dde9508848`. [Коммит отчёта](https://github.com/Cadiocto/Haiku-GPU/commit/b14c5d43d2b68672a3a8e553162a0011b968df5b) `b14c5d43d2b68672a3a8e553162a0011b968df5b` следует за сборкой. От передачи №15 до отчёта семь коммитов. RenkuOS/Source закреплена на `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.

| Объект | Результат независимой сверки |
|---|---|
| [Нативные компоненты](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52694197211/artifacts/18219381621) | ZIP SHA-256 `0d94a99d72609c46b8b1ae7e13c4cb3c532407ce60876c9f0e664b96eb255119` |
| [Доказательства](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52694197211/artifacts/18221023725) | ZIP SHA-256 `07792f9bb927e572f5f6fd10d4e1f9ad24234452fad843d099633069bbaa584e` |
| [Архив ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52694197211/artifacts/18221800886) | ZIP SHA-256 `98d246c870a8e0518db71a02af14348cf7a9a4fff6966da245437b338d946495` |
| Распакованный ISO | 323 813 376 байт. SHA-256 `94c9f6c73da11e04e13ada2eb5a29b7d12caeca219d143b3df01f341faf40894`. Копия владельца и файл GitHub совпали побайтно. Все 162 записи SHA256SUMS совпали. |
| Содержимое Live | EFI совпал с хешем загрузчика. 52 активных пакета. 486 пользовательских и 177 системных ELF, 1 686 разрешённых зависимостей. Все 11 целевых файлов совпали с окончательным набором из архива доказательств, оба accelerant RC2 неизменны. Проверены 36 файлов, 5 ссылок частного стека, 19 файлов ручной серии, включая точное совпадение обоих сценариев с GitHub. |
| Различия промежуточного этапа | В отдельном native-desktop с IMAGE=EXCLUDED три из семи ELF отличаются от финальных файлов. Это n150_render, n150_offscreen_review и n150_platform_46d4_contract. Для заключения использованы окончательные двоичные файлы из образа и offline-evidence. |
| Загрузки QEMU/OVMF | Повторно разобраны обе сохранённые записи гостя и результаты 10 программных проб. 1 740 800 проверенных RGB-пикселей без ошибок, 35 840 пикселей softpipe, 60 программных кадров для семи потоков. Новых виртуальных загрузок не выполнялось. |
| HEVC | В [player-host.log](https://github.com/Cadiocto/Haiku-GPU/blob/b14c5d43d2b68672a3a8e553162a0011b968df5b/experiments/run002/evidence/TL18-CODE15/player-host.log) 1 800 + 1 800 кадров на CPU, VCS=NOT_RUN. Минутные прогоны самостоятельно не повторялись. |

[Нативное задание](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52694197211/job/163077938217) и [задание Live](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52694197211/job/163093736232) успешны. Ветка workflow_dispatch пропущена штатно для push. Предыдущий физический результат №115 относится к трём внеэкранным операциям Fill → Copy → Fill. Для №142 аппаратных данных нет.

## 1. Завершение сеанса до выключения

**Блокирует загрузку.** На первом открытии дисплея [DisplayPublisher](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/owner/DisplayPublisher.inc#L139-L166) может вызвать [startDesktop](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/NativeRenderService.cpp#L1099-L1168) с Fill 64×32. До ручного подтверждения возможны также [Fill и Copy 16×8](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/app_server/desktop-verified.patch#L95-L160) и [работа окон](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/app_server/desktop-window.patch#L186-L209). Ярлык управляет отдельной серией. Метка AUTOSTART=0 в проверке приложений не исключает раннюю работу BCS0.

В проверенном пути последняя ссылка на дисплей вызывает [unbindPanelOwner](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/owner/DisplayPublisher.inc#L64-L105), затем [stopDesktop](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/NativeRenderService.cpp#L1170-L1211). Закрытие обычного render-файла само по себе только уменьшает счётчик. [TRoster](https://github.com/RenkuOS/Source/blob/1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d/src/servers/registrar/TRoster.cpp#L1403-L1418) относит app_server к системным процессам, которые [сохраняются до перехода в ядро](https://github.com/RenkuOS/Source/blob/1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d/src/servers/registrar/ShutdownProcess.cpp#L1727-L1752). В [system_shutdown](https://github.com/RenkuOS/Source/blob/1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d/src/system/kernel/shutdown.cpp#L14-L34) флаг gKernelShutdown устанавливается перед завершением процессов при reboot. При poweroff этот цикл отсутствует.

Если восстановление отложено до этого момента, [NativeCopySession](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/NativeCopySession.cpp#L236-L265) требует успешного [входа в восстановление](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/NativeTranslatedDma.cpp#L236-L248). [Платформа](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/Platform46d4.cpp#L127-L181) при уже установленном флаге отклоняет вход. Проверены и исходные условия, и соответствующие участки итоговых ELF. На Linux с подставным дисплеем исходные функции raw/enter/leave разрешили вход и выход до флага, отклонили поздний вход и отклонили выход, когда флаг появился между входом и выходом. Это проверка условий, фактическое зависание или сбой на Chuwi не установлены.

Тест [desktop-verdict.inc](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/tests/run002-tl18/desktop-verdict.inc#L168-L190) сам вызывает stopDisplay. Штатный [конец ручного сценария](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/app_server/N150-Run.sh#L1078-L1082) формирует архив при работающем дисплее. По этому архиву нельзя подтвердить окончательное восстановление GGTT, VT-d и DMA при выключении.

## 2. Iris и пропуск последующих испытаний

**Блокирует объединённую проверку.** В [эталоне №19](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52574405754/artifacts/18168020889) и [№20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52576358375/artifacts/18169200489) клиент на CPU даёт в обоих циклах следующий префикс.

| Запрос | Размер | Слот | Объекты | Результат проверки слота №142 |
|---|---:|---:|---:|---|
| render, инициализация | 448 | 0 | 4 | Допустим |
| compute, инициализация | 360 | 1 | 4 | Допустим |
| render, первая отрисовка | 2464 | 0 | 12 | Отклонён |

Хеши версий Mesa и libdrm совпадают. Исходник iris-client.cpp изменился между эталоном и №142. На новом клиенте нужна свежая трасса. Достижение третьего запроса на физической машине остаётся гипотезой.

[NativeRcsFile](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/NativeRcsFile.h#L296-L307) передаёт слот. [irisControlSlot](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/rcs/RcsContext.h#L29-L32) после первого запроса принимает только 1. При достижении [этой проверки](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/NativeRcsIrisSession.h#L159-L177) отказ происходит на этапе profile до выдачи нового задания. [Скрипт образа](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/app_server/N150-Run.sh#L735-L770) ожидает для третьего запроса слот 1 и отказ command. [Независимый анализ успешного результата](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/research/tl18-coordination/owner-13/review-suite.py#L640-L669) также требует 1. Штатная модель подставляет именно этот слот.

Дополнительный Linux-тест использует исходный предикат слотов, сценарий №142 и модель с подтверждённым закрытием файла. Контроль даёт семь вызовов проверки потоков. Изменение только числа объектов с 11 на 12 оставляет семь. Изменение только слота, только этапа или подстановка всех параметров трассы дают ноль. После Iris_state_uncertain пропущены текстуры, семь пользовательских видеопотоков и Mixed. Ранний отдельный VCS0 IP может выполняться до GL. Число вызовов не показывает число декодирований GPU.

## 3. Границы аппаратного видео и композиции

[stageAvcProbe и delegateMedia](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/NativeMediaPort.inc#L53-L82) обслуживают ограниченные AVC High IDR/I/P. После ручной пробы возможны ещё восемь кадров клиента и восемь в частном окне. Счётчики VD0 должны образовать 3 → 11 → 19 с подтверждением данных и возврата. HEVC Main/Main10 и VP9 0/2 требуют собственных первичных подтверждений. Для [AV1](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/NativeMediaAuthority.h#L20-L32) не квалифицирован статус AVP ревизии 00.

Во время владения VD0 запросы BCS [откладываются](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/kernel/NativeRenderService.cpp#L874-L883). Восьми кадров 256×144 с копированием через RAM и 16 оконных операций недостаточно для оценки плавности 1080p с аудио. [Анализатор](https://github.com/Cadiocto/Haiku-GPU/blob/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5/experiments/run002/research/tl18-coordination/owner-13/review-suite.py#L943-L964) оставляет одновременную работу движков неизмеренной. Прозрачность, масштабирование, поворот на GPU, длительные видео и время реального показа требуют самостоятельных результатов.

## Порядок повторной проверки

Сначала устранить зависимость освобождения от позднего закрытия дисплея и проверить оба пути выключения. Затем согласовать слоты Iris, обработку отказов и независимый анализ на текущих трассах. Работу над видео и композицией продолжать параллельно. Следующий допуск относится только к отдельно проверенному ISO. Подробное [поручение исполнителю](01-AGENT-RU.md), [проверки](TESTS.md), [результаты воспроизведения](checks/replay.log) и [проверка условий восстановления](checks/stop.log).
