# RenkuOS · Intel N150 · независимая приёмка Live №148

31 декабря 2026 · RUN002 / CP37-D · TL18 · Chuwi MiniBook X · 8086:46D4

**Сборку и целостность ISO принимаю. Физический запуск №148 откладываю.** Александр, этот образ на флешку не записывай. Оставь установленный RC2. В Live возможен запуск BCS0 до нажатия кнопки. В проверке смены контекстов Iris воспроизводится отказ уже на шестом запросе. Проверка нового образа должна дать полезный результат за один запуск на ноутбуке.

[Поручение Dot](01-DOT-RU.md) · [Команды и условия повторения](TESTS-RU.md) · [GitHub Actions №148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678) · [Отчёт Dot](https://github.com/Cadiocto/Haiku-GPU/blob/4cb9b62c90c7ec10fa329555f7feb4b2549ac59b/experiments/run002/evidence/TL18-16/DOT-LIVE148-20261230.md)

## Какой образ проверен

- Исходники [b76af168dd48ec9fbed5582053f9ed7c1940cc90](https://github.com/Cadiocto/Haiku-GPU/commit/b76af168dd48ec9fbed5582053f9ed7c1940cc90), дерево `d03934e55231e9555fbf1111749cc7a0c2d54547`, RenkuOS/Source `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Отчёт и журналы Dot опубликованы позже в `4cb9b62c`.
- Независимо скачан [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678/artifacts/18274595994), SHA-256 `17a95c5e57284012744b5938de9493e90f2fb83003fe311cfe2f96e456b4d3b0`.
- Полностью прочитан распакованный `RenkuOS-N150-BCS0-Live.iso`, 323 813 376 байт. **SHA-256** `e09c4491c7289b1276c334e5c1e34c3055c5450bb49eaa4bc766807bd960d0ad`. Совпадение с CI.
- REVIEW от Dot, SHA-256 `e4e0fba1f20e813579781a37407edfe09069e456528e755a3e50794c3d25572b`. Внутренний манифест 11/11. Отчёт и четыре журнала совпали с GitHub. После наложения SOURCE.patch на файлы из `f88bcffcc8d774dbba134ec9044cee13b8747a06` содержимое 40/40 файлов совпало с объектами сборки. Журналы сверены отдельно.

## Что удалось воспроизвести

| Проверка | Результат и границы |
|---|---|
| [Чтение ISO](iso.log) | Сверены 162 записи Live, 86 native и 7+14 оконного стенда. Проверены EFI из FAT12, BFS, 3 735 путей HPKG, ядро с маркером ранней остановки, 11 ELF, app_server и n150_desktop_run, 36 файлов VA и 5 ссылок. Сценарий N150-Run.sh побайтово совпал с исходником. |
| [Сравнение с RC2](rc2-lead.log) | У исходного артефакта 69 сумм верны. Три эталонных файла совпали, оба accelerant также совпали с нативными. В Live есть новый код владельца дисплея. Установленную ОС не трогали. |
| [Стек](native-stack-lead.log) | Повторный статический аудит прошёл, 1 358 функций и [20 тестов анализатора](stack-test.log). Учитывать исключения в конце лога, в том числе внешние вызовы и прерывания. |
| [Остановка](shutdown.log) | В ядре есть маркер. Модель раннего вызова до gKernelShutdown прошла 52 сценария. Старый дефект порядка завершения №142 повторно не предъявляю. Реальный STOP и освобождение на N150 ещё предстоит проверить. |
| CI и QEMU | Native и offline успешно, отдельная job bcs0-live пропущена. Изучены журналы двух загрузок OVMF, 13/13 проб с rc=0, 1 740 800 проверенных RGB-пикселей без расхождений. В обеих гостевых системах нет 46D4, candidate_execution=NOT_RUN, dma_transition=NOT_STARTED, gpu_submission=NONE. Тимлид не перезапускал QEMU, физического испытания не было. |

## Два основания оставить №148 на стенде

**1. Проба до действия владельца.** При первом подходящем открытии дисплея [DisplayPublisher.inc](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/owner/DisplayPublisher.inc#L150-L165) может вызвать `desktop->start`. В [NativeRenderService.cpp](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/kernel/NativeRenderService.cpp#L1190-L1235) есть аппаратный Fill 64×32 вне экрана. [Патч app_server](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/app_server/desktop-verified.patch#L38-L56) добавляет проверку Fill/Copy. Ярлык запускает дальнейшие испытания. Ожидание на рабочем столе и параметр AUTOSTART=0 видеоплеера не гарантируют отсутствие отправок BCS0. Вывод сделан по коду и составу образа, факт выполнения на ноутбуке неизвестен.

[Ранний STOP](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/boot/N150BeforeShutdown.inc) допускает ограниченное ожидание закрытия клиентов. При аварии [сценарий](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/app_server/N150-Run.sh#L1507-L1550) может пропустить FINISH. Пока ресурс занят или изолирован после сбоя, [stopLocked](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/kernel/NativeRenderService.cpp#L1269-L1339) может вернуть B_BUSY. Требуется воспроизводимый выход из этих состояний с подтверждением возврата ресурсов. Физического зависания №148 мы не наблюдали.

**2. Ограничение повторной отрисовки Iris.** На [восьми трассах](iris-guard.log) из [Iris №40](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280969) по 35 XREQ выполнена изолированная проверка условий допуска из исходников №148. Предыдущие завершения и ресурсы смоделированы благоприятно. В каждом случае первый отказ **именно этой проверки** приходится на смену контекста 5 → 6.

- [Файловый уровень](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/kernel/NativeRcsFile.h#L266-L301) предусматривает длинную цепочку. [Сеанс](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/kernel/NativeRcsIrisSession.h#L166-L175) при смене контекста требует согласования с [writerTransition / readerTransition](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/kernel/NativeRcsIrisBacking.h#L113-L140), рассчитанными на 2 → 3 и 4 → 5. Проверить также [ограничения общей сцены](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/rcs/RcsContext.cpp#L491-L503) и строки 682–686, 872–875.
- Для cold-renew возможен более ранний отказ. В пятом запросе 1 680 байт, а [expandReader](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/kernel/NativeRcsIrisBacking.h#L391-L408) ожидает 1 288 байт перед преобразованием в 1 704. Это отдельная гипотеза для полной проверки команд. Режимы uncompressed и cold-renew нужно исследовать раздельно.
- Проверены условия перехода, без запуска команд, симуляции всех проверок памяти или работы GPU. [Отдельный тест](return.log) на синтетических логах распознал четыре чистых отказа и отклонил все четыре варианта с потерянным RETURN. Успешное освобождение после отказа не засчитывается как отрисовка.

## Что ещё открыто

| Направление | Что подтверждено и чего не хватает |
|---|---|
| 2D и композиция | №114/115 подтвердили операции BCS0 вне экрана. В №148 есть перенос непрозрачных областей, [часть работы остаётся на CPU](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/app_server/PACING-RU.md#L5-L13). При передаче движка [возможен DEFERRED и submitted=0](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/kernel/NativeRenderService.cpp#L960-L973). Нужны данные по окнам, прокрутке, перекрытию, повороту и пропущенным кадрам при одновременном видео. |
| OpenGL | Mesa/Iris собраны под Haiku. Открыты повторные кадры RCS0, вывод обычного GL-приложения и контроль результата на экране. |
| H.264 | В [нативной реализации](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/render/RenderAvcMfx.h#L55-L63) видны P/I. Подготовка ссылок B в модели не завершает нативное декодирование B. |
| HEVC и VP9 | Собраны пути HCP, имеются программные эталоны Main/Main10 и 0/2. Завершение VCS0, содержимое поверхности и её показ на N150 пока не подтверждены. |
| AV1 | [AVP отключён для Haiku](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/kernel/NativeVcsContext.h#L48-L73). [Сценарий](https://github.com/Cadiocto/Haiku-GPU/blob/b76af168dd48ec9fbed5582053f9ed7c1940cc90/experiments/run002/app_server/N150-Run.sh#L1063-L1074) не принимает AV1 без проверяемого подтверждения конкретного кадра. |
| MediaPlayer | Включены частная сборка и стенды. Плавность 1080p24/30/60, синхронизация звука и совместная работа с рабочим столом на физическом дисплее ещё не измерены. |

**Следующий шаг** — Dot продолжает реализацию по поручению. Допуск единого диагностического Live и окончательная приёмка драйвера — два решения. Для первого нужны проверенные на стенде запуск, выполнение сценариев и возврат. Данные с ноутбука получаем после допуска.
