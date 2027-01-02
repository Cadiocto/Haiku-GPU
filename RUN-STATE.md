## 2027-01-02 · RUN002 / CP37-D · TL18 · исправления после физической №165

Новый блок после физической №165: устранена потеря первичного статуса, задержка журнала/повторная попытка без изменения проверок допуска; исправлены VFR metadata и ложный GL draw PASS. Host PASS; нужен один serial [desktop session] [ram session] native/Live, затем exact evidence и независимое решение. Первый физический локальный код неизвестен; №165 не повторять. [Отчёт](experiments/run002/evidence/TL18-PHYSICAL165/DOT-FIRST-REFUSAL-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · физическая проверка №165

Точная физическая №165: START BLOCKED, BIND NOT_RUN; возврат CPU-пути подтверждён, штатный полный owner release не подтверждён. Второй запуск блокирован в той же загрузке. Сохранить №165, повтор не нужен. Интегрировать диагностическое исправление и устойчивое сохранение первого доказательства, проверить нативно. [Отчёт](experiments/run002/evidence/TL18-PHYSICAL165/DOT-OWNER165-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · объединённый Live №165

№165 точный единый RAM Live ISO получен и проверен, host/native/package/OVMF×2 PASS, физические цели NOT_TESTED/BLOCKED. Передать [отчёт/образ](experiments/run002/evidence/TL18-LEAD159/DOT-LIVE165-RU.md) тимлиду на независимую приёмку; удерживать точный образ до решения владельца. RUN002 открыт. Не запускать повторный CI без нового дефекта.

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление статической проверки №164

№164 нативные бинарники linked, CI FAIL при статической проверке split _StopRamPanel; Live skipped. Исправлен strict same-method verifier, реальные ELF replay PASS. Следом один serial [desktop session] [ram session]; exact RGB/QEMU/ISO review. [Детали](experiments/run002/evidence/TL18-LEAD159/DOT-NATIVE164-REPAIR-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление RAM Live №163

№163 дошла до второй disposable QEMU загрузки, strict BView readiness FAIL, ISO не опубликован. Исправлен режим обычного экрана в RAM app_server; 17 host cases PASS, новый foreign 0 ioctl и selected Query fail-closed. Следующая serial сборка [desktop session] [ram session]; exact RGB/QEMU/ISO review. [Детали](experiments/run002/evidence/TL18-LEAD159/DOT-LIVE163-REPAIR-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление RAM Live №162

№162 native/host/staging/build PASS, Live не опубликован из-за ошибочной классификации kernel panel. Исправлено без изменения GPU-кода, pinned cmp включён в RAM profile. Следом один serial [desktop session] [ram session]; exact package/boot/QEMU/ISO review. [Детали](experiments/run002/evidence/TL18-LEAD159/DOT-LIVE162-REPAIR-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление RAM Live №161

№161 native PASS, Live FAIL до упаковки. Воспроизведён и исправлен несовместимый boot fixture/profile, библиотека сохраняет строгий машинный отчёт. Следующий шаг: одна последовательная сборка [desktop session] [ram session], проверка реального ISO, exact cmp, QEMU, независимый review. [Детали](experiments/run002/evidence/TL18-LEAD159/DOT-LIVE161-REPAIR-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · подключение единого RAM Live профиля

После №160 подключён RAM профиль Live pipeline на новой ревизии. Один общий запуск с [desktop session] [ram session], не повторять старую диагностическую сборку; проверить actual native/ISO/foreign QEMU и exact cmp provider, затем независимый review. [Детали](experiments/run002/evidence/TL18-LEAD159/DOT-RAM-LIVE-INTEGRATION-RU.md). RC2 сохранён, физический тест только по отдельной приёмке.

## 2027-01-02 · RUN002 / CP37-D · TL18 · выбор RAM комплекта при упаковке

Native №160 PASS. Новый opt-in --ram-profile в реальном packager и обязательные проверки build-desktop; source staging и ELF route подтверждены на host и native160. Далее подключить согласованное staging к Live workflow, проверить actual image/boot/QEMU и cmp; не смешивать прежний и RAM комплект. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-RAM-PACKAGE-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · №160 нативный комплект управления RAM

№160 PASS на a8eb820, [оригинальный артефакт](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53266298954/artifacts/18454526949), связанные app_server.control/n150_desktop_run.control/n150_suite_report.control/candidate.ram, kernel и сервис скомпонованы. Полный точный RAM pair/data повтор. Дальше интеграция совместимого RAM профиля Live без смены RC2, включая 7f55000 launcher recovery и /bin/cmp, остальные аппаратные блокеры открыты. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-NATIVE160-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · RAM · восстановление ярлыка

#160 продолжает исходный a8eb820. Новый блок RAM-ярлыка сохранён отдельно без CI: 79+6 host, 6/73/79/4 return, exact stage PASS; обязательная проверка в build-desktop. Для будущего RAM Live проверить /bin/cmp и полный комплект одной ревизии. RC2/поворот неизменны, physical NOT_RUN. [Отчёт](experiments/run002/evidence/TL18-LEAD159/DOT-LAUNCHER-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · LEAD159 · восстановление host-стенда

База 502e32d, исправление check-ram-suite.py от тимлида принято после точного replay. Команды и SHA в [DOT-REPAIR-RU.md](experiments/run002/evidence/TL18-LEAD159/DOT-REPAIR-RU.md). Нативная проверка нужна на совместной ревизии; предыдущий №159 FAIL, Live SKIPPED. №16 — Coding Agent, диалог достиг лимита; общий HEAD и журналы сохраняют его работу. Следующий шаг — проверить ram-suite, ram-data, ram-return, desktop native и точные артефакты; функциональный Live остаётся открытым.

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · от копии AVC до подготовки bitmap и Sync

Локальный FFmpeg 6.1.5 a44ab442 с патчами проекта, dav1d 1.5.1 и частным libva. Пройдены check-direct-native.sh, N150_TEST_COPY=only и N150_TEST_VLD_MINUTE=only. Новая запись и исходный av60-model.log.xz совпадают по 3600 парам. Включены ASan/UBSan, detect_leaks=0. Повтор и ограничения в app_server/DIRECT-PLAYER-RU.md.

[Вход 065775474e](https://github.com/Cadiocto/Haiku-GPU/commit/065775474e2778169dccad3096afe4f23f1f825c)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · окно N150 GPU Test и дочерние процессы

Повтор из корня `python3 -B tests/run002-tl18-desktop/window-launch/check.py`. Пять случаев пройдены в Linux с ASan+UBSan, detect_leaks=0. В журнале window-launch.log видна фактическая последовательность. Нативная [№159](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53128610537) продолжает сборку.

[Вход ea244b7cfe](https://github.com/Cadiocto/Haiku-GPU/commit/ea244b7cfe2c86b6d8c1e9201cef132747b14e1c)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Нативная №158 принята по составу, одно окно через цикл активации и возврата

Следующий срез связывает одно BWindow до диалога, после ram_bind и после возврата CPU. Сценарий проверяет ответы от одного приложения и потока, неверные RGB и подмена окна исключают Release PASS. Исправлен порядок поиска n150_suite_report после Jam. Запрошена отдельная нативная проверка с обновлённым пулом Iris, комплектом RAM, app_server.control и утилитами. Скрипт integration/reproduce-ram-inputs.sh проверяет одиннадцать манифестов.

[Вход 6a789fcbb1](https://github.com/Cadiocto/Haiku-GPU/commit/6a789fcbb118a909d8697a3faf699c44e87a09c5)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Размер частного пула по двум полноэкранным сериям Iris №47

NativeFrameArena увеличивает входной резерв Iris до 4608 страниц с теми же условиями владения. Пул 7808 страниц, отдельно четыре защитные. Работа совместной модели RCS и VCS с Iris и ветви без поставщика прошла по четыре сеанса. Для режима с видеотаблицами после отсутствующего va_version.h взяты подготовленные заголовки libva 1.22 из дерева сборки. Профиль проверен повторно.

[Вход 83540fa8ab](https://github.com/Cadiocto/Haiku-GPU/commit/83540fa8ab5f6d22b96f47cf6f820ecf15351397)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Контроль комплекта и независимая проверка возврата по ZIP

Срез e6800eac прошёл все девять групп host --full. Оконный [№43](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53124392370) PASS, семь SHA и проверка 22 кадров на llvmpipe. Независимый Iris [№47](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53127073532) начат на d43d99a2. Сборка №158 не включает проверяющий.

[Вход d43d99a236](https://github.com/Cadiocto/Haiku-GPU/commit/d43d99a2367161329074a6466eec387eb7b066eb)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Наблюдение за расходом памяти Iris при повторном открытии EGL

Штатный iris-client --texture-software на llvmpipe проверил 524288 пикселей малых кадров и 9216000 полноэкранных. Генератор для модели скомпилирован, без тестового окружения код 77. На копии входов Mesa 236dab66 подготовка прошла. Анализатор отклонил 25 пропусков в модельном наборе из Iris №46.

[Вход b2de418157](https://github.com/Cadiocto/Haiku-GPU/commit/b2de41815747a845178fa85945b22a0ecb40c0e2)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Запуск по ярлыку и подтверждение новых кадров после возврата

На хосте прошли 73 архива RAM, аварийное завершение после команды активации и 152 сценария прежнего профиля. Проверены 11 сценариев устройства с ASan и UBSan, четыре прогона M2 с 28 модельными возвратами. LeakSanitizer отключён в данной среде. Стандартный набор и RC2 сохранены. Сборка №158 не содержит новых скриптов и контроллера.

[Вход 059d01fb12](https://github.com/Cadiocto/Haiku-GPU/commit/059d01fb12f1c6110928bb9892050368288cdd7d)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Явная активация в app_server

[15 сценариев](experiments/run002/evidence/TL18-16-156/ram-control.log) на Linux прошли с командой и методом окна. Отдельно проверен синтаксис двух единиц на заголовках ОС с заменой FreeType. Нужна следующая нативная проверка и разделённая хронология загрузки и ручного запуска. В №158 этой команды ещё нет.

[Вход e6800eac1e](https://github.com/Cadiocto/Haiku-GPU/commit/e6800eac1e5b40ae8261afa701e4344b8c200d52)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Клиент RAM через fCardFD и нативная проверка пары

[№157](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53121482014) на a96757b6 успешна. Контейнер артефакта e3b182f049298cd28cf36473d684be40ed45f05763b33ba69441824aa5e1b1c8. Проверены ELF, kernel_x86_64, frame_buffer_console.o и app_server.bound. Девять групп host --full прошли. Новая сборка проверяет дополнительно RAM-клиент, драйвер, владельца v9 и звук.

[Вход aaa536ca17](https://github.com/Cadiocto/Haiku-GPU/commit/aaa536ca178ffc8a0d726ab079b70a2772ecd0af)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Драйвер панели RAM с отложенным Start

[Проверен штатный код службы](experiments/run002/evidence/TL18-16-156/ram-driver.log) через обработчики устройства на модели. До Start ноль LOAD, после Start одна проба, затем рабочие сценарии M2. Отдельно проверены отказ bind, отмена, ноль кадров, двойной клик, выход без Stop и повтор при BUSY.

[Вход e8da98ac36](https://github.com/Cadiocto/Haiku-GPU/commit/e8da98ac367947cc42b6ad5b48dedd991f5bbfc2)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · N150Player · фаза звука и границы повторов

[Регрессии звука](experiments/run002/evidence/TL18-16-156/pcm-interval.log) на Linux прошли. Для 24, 30 и 60 кадр/с ошибок на границах и при разбиении 44,1 кГц не найдено. Результат на микшере ноутбука и фактический дрейф A/V неизвестны.

[Вход 1282b26f63](https://github.com/Cadiocto/Haiku-GPU/commit/1282b26f6396c777d0727ddf1a234c51583535dc)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Связка NativeDisplayOwner v9, RAM и службы рендера

[11 проверок владельца](experiments/run002/evidence/TL18-16-156/v9-final.log) и [28 возвратов службы](experiments/run002/evidence/TL18-16-156/v9-service-summary.log) прошли на модели. Запускать SANITIZE=address,undefined bash tests/run002-panel/check-ram-owner.sh и N150_TEST_RAM_OWNER=1 bash tests/run002-tl18/check.sh. Нужен фактический вызов app_server через файл панели.

[Вход f7fc4a4926](https://github.com/Cadiocto/Haiku-GPU/commit/f7fc4a49266c179fe9abbf3754172703209d76fe)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Публикация после поворота и программного курсора

На модели RAM подтверждено совпадение 9 216 000 байт при 90° и 270° с двумя настройками композиции. Сохранены CPU-откат и обязательный новый полный кадр. Подключение файла драйвера, режим 0° и работа во время активации остаются в разработке.

[Вход b00f6dda63](https://github.com/Cadiocto/Haiku-GPU/commit/b00f6dda63cb1cd238e4d210b20646a16d005c60)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Вывод RAM при удерживаемой панели

На модели проверены публикация 16×16, остальная панель, прерывание после одной строки и последовательность возврата. Вызов владельцем, передача через app_server и реальное перемещение окна ещё нужны. №157 собирает предыдущий cpu-display/v1.

[Вход a96757b6c1](https://github.com/Cadiocto/Haiku-GPU/commit/a96757b6c1d4e83af40598548633345cdfc4dfc8)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Iris · результат второго кадра и поздняя привязка окон

Запрошена нативная проверка компонентов и независимые эталоны на совмещённом дереве. Оригинальный путь Live не переключён. Проверить новую сборку, байты ядра и оба ELF, затем связать доверенный RAM-транспорт с активатором и остановкой. Не разрешать запуск последующих Iris по успешным предикатам пикселей. Требуются независимая проверка входных объектов и команд и восстановление состояния.

[Вход 9a073dedc8](https://github.com/Cadiocto/Haiku-GPU/commit/9a073dedc82d337db8df0cce7ddbf20607e06e1d)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · N150Player · фаза PCM при 44,1 и 48 кГц

Следующая полная нативная пересборка частного приложения должна включить обновлённый аудиотракт. Фазу для скорости 1× проверяем по абсолютной позиции после seek. Для других скоростей оставлен исходный расчёт. Системные MediaPlayer и HDA не менялись.

[Вход 88040c19cd](https://github.com/Cadiocto/Haiku-GPU/commit/88040c19cdd53749377a78d51c1e094822571cc2)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Закреплённый снимок RAM и возврат консоли

Доступ к физическому клону закрыт на срок регистрации RAM. До drain нельзя выполнить TAKE. Отказ до TAKE, остановка до CONFIRM и подтверждённый возврат проверены с полным новым кадром и двумя правками. Следующий шаг — связать API ядра с доверенным инициатором в display owner и app_server. Автоматический путь существующего профиля пока не переключён.

[Вход 48b605fef7](https://github.com/Cadiocto/Haiku-GPU/commit/48b605fef7cd5df352d112915c248fc69633375a)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Новый кадр CPU после FINISH

После раннего отказа до CONFIRM и обычного FINISH отдельный курсор принимает новый полный кадр и две области. Старый курсор остаётся закрытым. Следующий шаг — подключить частный снимок, контролируемый владельцем, и явное включение без физического клона. Не путать тест передаваемого снимка с работающим рабочим столом.

[Вход f6c325b94e](https://github.com/Cadiocto/Haiku-GPU/commit/f6c325b94e63f0036624936a6f32bc4856a619a3)

## 2027-01-01 · RUN002 / CP37-D · TL18 · Dot · native №156 PASS

DONE: №156 run 53023278734 job 164181474351 SUCCESS; Live SKIPPED. Exact 24fc0c2/tree7ca4eb5c. ZIP 22 456 678 bytes SHA/CRC+95 output/stream SHA, 328 Direct source SHA PASS. IRIS.sha256 восстановлен, строгий старый context-loader CORRUPT_TEXTURE/PANEL PASS; corrected client bytes match. Native desktop/tile profile PASS, 22 tile sources, 180 service manifest (2 expected build stamps reconstructed), 32 desktop manifest same, NativeTileDefaults.o compiled; epoch17 and 88 037 600 model pixels PASS. Private FFmpeg6 exact crop and mixed close host PASS; native Direct package/dispatch/static dependency closure PASS, system symbols deferred to ISO. CPU41 SUCCESS, 21 SHA, 7 MKV byte-identical №40. [Отчёт SHA/ссылки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD154/DOT-NATIVE156-RU.md).

IN PROGRESS / DEFECTS: trusted RAM publisher/late explicit click/restore, native Iris #6–7 verified path, mixed BCS/VCS and physical decoding/desktop/panel/audio unqualified. TEST RESULTS: host/model and native compile/static PASS; target execution/GPU/panel/audio NOT_RUN; physical #115 only 3 offscreen BCS0 operations. HYPOTHESES: independently owned kernel snapshot and real lifecycle/return, verified command and resource validation, no weakened memory ownership. BUILD STATUS: №156 finished, Live HOLD, no new build without substantive change. NEXT STEPS: actual already-open window before activation, confirmed visible accelerated change after click, new CPU update after exit; verified Iris next frames and video ownership/qualification. RECOVERY: all four journals updated, exact source/build evidence and SHA, RC2 and rotation preserved. RUN002 OPEN.

## 2027-01-01 · RUN002 / CP37-D · TL18 · Dot · native №155 и исправление EGL

DONE: CPU40/Iris45 PASS, 194 SHA, 51/51 трасса Iris совпала, повтор history4/4 и 282 mutations refused. Native №155 job 164164106193 FAILURE, Live SKIPPED; архив SHA/CRC+88 hashes и 328 Direct sources PASS; desktop/Mesa native compile, NativeTileDefaults.o и точные 22/22 tile inputs PASS, epoch 17/88 037 600 model pixels PASS; private FFmpeg6 crop 10 exact/14 refusal, mixed close 38 negatives и MediaPlayer/decoder ELF link PASS. EGL failure: корректный rejection последнего alpha byte без ранее обязательной точной диагностики; Direct зависим от отсутствующей IRIS.sha256. Восстановлены точные diagnostics independent pixel predicates, без ослабления проверок; исходный полный host entrypoint с pinned Mesa/libdrm (22 source files), context-loader и UBSan rc0, derived no-op byte-identical. [Отчёт, логи и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD154/DOT-NATIVE155-REPAIR-RU.md).

IN PROGRESS / DEFECTS: один последовательный components-only rebuild исправления, без повторного CPU Iris capture. Trusted RAM publisher/explicit click/owner return, Iris #6–7 native verified path, смешанная BCS/VCS очередь и физическое декодирование не квалифицированы. TEST RESULTS: host/model and native desktop/Mesa/Direct link PASS, №155 overall FAIL, target/GPU/panel/audio NOT_RUN; physical #115 only offscreen three BCS0 commands. HYPOTHESES: сохранить независимую проверку и безопасные ownership/return criteria. BUILD STATUS: Live HOLD, ожидается native retry. NEXT STEPS: проверить exact новый артефакт и компоненты, продолжить независимо доступный рабочий код; не выпускать диагностический ISO вместо функционального. RECOVERY: сохранены все 4 журнала, RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · LEAD154 replay и исправления

DONE: архив тимлида CRC/SHA 16/16, exact base 7f09d43, полный REPLAY_154=PASS (rc0). Интегрирован native-profile.patch (единый tile/VP9 compile profile), проверены 22 staged inputs, tile on/off mock compile PASS. Реальные дефекты исправлены: FrameClient stale completion после rotation/DEFERRED (17 controls), независимый Iris pixel oracle/fresh pre-draw receipt (4 false positive устранены), bounded mixed MediaPlayer window close (38 host negatives), точный NV12/P010 crop copyback (10 exact, 5 old wrong, 14 refused, 18 734 976 bytes). Полные host desktop/GL/mixed/video regressions PASS. [Отчёт, исходники, SHA и replay](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD154/DOT-INTEGRATION-RU.md).

IN PROGRESS / DEFECTS: trusted RAM publisher/explicit click/owner return, Iris #6–7 kernel verified admission/retirement, 35 requests/16 frames, mixed hardware BCS/VCS, four actual video profiles remain blocked/unqualified. HYPOTHESES: real independent kernel snapshot + verified lifecycle, trusted command/resource validation + matching actual hardware result, preserve exclusive ownership until verified safe handoff. TEST RESULTS: host/model/software render PASS; native new build pending, target execution/GPU/panel/audio NOT_RUN; physical #115 only 3 offscreen BCS0 operations. BUILD STATUS: request one components-only native+independent CPU references, Live HOLD. NEXT STEPS: monitor native, verify exact artifact source/ELF/SHA, resolve concrete failures and continue independent development; no unsupported grants/changes to RC2. RECOVERY: previous code retained, four journals updated, all evidence in TL18-LEAD154. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · native №154 PASS, Live HOLD

DONE: №154 run 52999329527 job 164101278738 SUCCESS, Live SKIPPED. Оригинальный ZIP 22 369 403 байт, SHA/CRC+91 output SHA, 328 Direct source SHA PASS. Exact 9069097 / tree a24284a2. Независимый pinned desktop stage воспроизвёл 32/32 итоговых SHA; cursor alpha и transaction rotation входят в нативную сборку; exact 6 video sources и N150AVPlayback.h совпали. Mandatory verified-late-host oracle 88 037 600 и terminal/close watchdog PASS. Console/kernel ELF64 проверены, native target execution=0. [Отчёт SHA/ссылки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-NATIVE154-RU.md).

DEFECTS / IN PROGRESS: доверенный RAM publisher/click/return, реальный второй кадр Iris №6–7, native Media Kit STOP/Release не квалифицированы. HYPOTHESES: сохранить собственную kernel RAM без alias, реальный owner lifecycle/restore и независимое доказательство восстановленного состояния контекста/ресурсов; не расширять допуск по номеру/длине. TEST RESULTS: CPU/model/native compile PASS; hardware GPU/scanout/audio новой ревизии NOT_RUN. Physical #115 только offscreen BCS0 Copy/Fill. BUILD STATUS: №153/154, CPU39/Iris44 PASS, Live HOLD; новая сборка не требуется без следующего рабочего изменения. NEXT STEPS: содержательная реализация двух реальных маршрутов с сохранённой защитой, затем единый функциональный Live для независимой приёмки. RECOVERY: сохранены исходники, 4 журнала, exact SHA, RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · native №153 PASS и следующий checkpoint

DONE: №153 run 52994812223 job 164086162893 SUCCESS, Live SKIPPED. Оригинальный ZIP 22 366 139 байт, SHA/CRC +90 output sums и 328 direct sources PASS. Exact 54a57e8 / tree 37e5fc34. Нативный console source независимо воспроизведён из pinned RenkuOS и совпал; ELF64 console object/kernel SHA PASS, шесть actual final MediaPlayer source hashes совпали, terminal model PASS. Два пути GL source одинаковы с Git. [Отчёт SHA/ссылки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-NATIVE153-RU.md).

IN PROGRESS: поздний ea26239 (cursor alpha, транзакционный RAM rotation, ограниченный isolated AV close) не входит в №153. Добавлены реальные обязательные host regressions в native workflow, stage-only PASS + полный pinned late oracle. Запрошена одна последовательная native сборка, предыдущая завершена. DEFECTS: trusted RAM publisher/click/return и Iris #6–7 по-прежнему blocked. TEST RESULTS: CPU/model/native compile PASS; GPU/scanout/audio/target execution NOT_RUN; последнее physical evidence только BCS0 offscreen №115. BUILD STATUS: components only, Live HOLD. NEXT STEPS: проверить новую сборку и её точные исходники/бинарники, продолжать безопасную интеграцию аппаратных путей. RECOVERY: сохранены все журналы и проверенные SHA; RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · независимая разработка во время №153

DONE: CPU window №39 SUCCESS (21 SHA), Iris №44 SUCCESS (173 SHA; 51/51 traces совпали с №43; 12 новых GL controls). Три дополнительных реальных исправления готовы: cursor alpha (1520/1520 старых неправильных → 0/1520), сохранение рабочего RAM backbuffer при неудачном повороте и отказе lock (4 failure controls, оба профиля), ограниченное 10s завершение изолированного AV suite (7 blocked phases и 7 close variants, fail-closed), legacy host parser исправлен. Полный combined verified compositor 88 037 600 model oracle pixels и check-direct-native.sh PASS. [Отчёт](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-FOLLOWUP-RU.md).

IN PROGRESS / DEFECTS: Native №153 run 52994812223 ещё проверяет 54a57e8; этот checkpoint позднее и не квалифицирован нативно. Не запускать конкурирующую production-сборку. Реальный RAM publisher/click/return и Iris №6–7 blocked, KDL metadata не является транспортом. Media Kit native STOP/Release/обычная shutdown policy, GPU/панель/аудио NOT_RUN. TEST RESULTS: host CPU/model PASS, QEMU/Live NOT_RUN. NEXT STEPS: дождаться №153 и проверить artefacts; исправить конкретные ошибки, добавить обязательный watchdog host check в native-direct build и запустить один последовательный native для checkpoint. RECOVERY: сохранены все 4 журнала, exact patches/логи; RC2 и поворот неизменны. RUN002 OPEN, Live HOLD.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · private MediaPlayer lifecycle, GPU-independent qualification

DONE: `a795dbe` (24 blobs) опубликован и проверен. Private terminal lifecycle MediaPlayer исправлен: stop/release обоих графов, отказ от повторного START мёртвого графа, безопасное повторное открытие, устранена гонка старого producer с новым графом (10ms bounded lock, identity check, без ложного EOF). Точный overlay из шести исходников №152, независимый stage-only и повтор root — все шесть итоговых SHA совпали; host UBSan, 29 предыдущих producer сценариев PASS. Нативный STOP/Release реальных threads и audio ещё NOT_RUN. Desktop: 10560 guard clips + полный tiled suite PASS; оптимизация с неустойчивым p99 отклонена, код поворота сохранён. System suite 152, result index/ZIP PASS; Iris client/readback/Mesa-present software PASS и новая точная CPU capture подготовлена. Native desktop build дополнительно сохраняет уже компилируемые console object/kernel ELF с source SHA и не создаёт ISO. [Подробности](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-INTEGRATION-RU.md).

IN PROGRESS / DEFECTS: доверенный RAM publisher/кнопка/возврат и Iris №6–7 до lease остаются открытыми. Хранение истории и пассивный примитив проверены, но активный маршрут не подтверждён. TEST RESULTS: host/model/software GL PASS, native новой ревизии запрашивается, target/GPU/scanout/audio NOT_RUN; physical только ограниченный BCS0 №115. BUILD STATUS: одна [components only] native + независимые CPU window/Iris reference, Live HOLD. NEXT STEPS: дождаться и проверить SHA и actual staged code, устранить новые ошибки, продолжать аппаратные маршруты. RECOVERY: сохранены исходники, команды, все четыре журнала, RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · TL18-LEAD152 replay и подготовка следующего native

DONE: HEAD b07d1d88 / дерево d164b9ad проверены; оригинальный CPU Iris43 CRC/SHA, replay.sh rc=0 (162 исходника, 171 trace SHA). Два предложения тимлида интегрированы: диагностическая история 4/4, 52/52 некорректных метаданных отклонены, пассивные строки 2 304 000 пикселей и 3833 интервала в RAM-модели, отказ при Shared/Revoked. Реальный GL consumer finish исправлен: 10 старых дефектов, 12 исправленных software GL случаев, 4 серии по 16 кадров с resize PASS. Модель фактического owner-stop 17/17, без нового completion при повторе; два native Direct payload №151/152 и шесть устаревших/подменённых вариантов проверены. [Отчёт и команды](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/DOT-REPLAY-RU.md).

IN PROGRESS / DEFECTS: доверенный RAM publisher и атомарный переход по кнопке отсутствуют; Iris №6 всё ещё отклоняется до lease, №7 и последующие не подтверждены. История не авторизует исполнение. HYPOTHESES: сохранить живое состояние и доказать реальный lifetime без расширения допуска. TEST RESULTS: CPU/model/software GL only, физический N150 не запускался. BUILD STATUS: native новой ревизии NOT_RUN, Live HOLD. NEXT STEPS: интеграция независимых исправлений, свежая CPU trace и последовательная нативная проверка. RECOVERY: сохранены исходники, тесты, SHA, RC2/поворот неизменны. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · независимая приёмка №151–152 · Live HOLD

№152 принята как сборка компонентов. Точка Dot 78209f70. В experiments/run002/evidence/TL18-LEAD152 выполнить bash replay.sh BASE I43 с отдельным чистым снимком 78209f70 и распакованным артефактом 18319755659. Предложения для истории Iris и вывода RAM проверены изолированно. Dot интегрирует переход после кнопки, возврат через владельца в том числе при нуле кадров, запросы №6–7 с проверкой пикселей, продолжение до 35, оконную композицию и видео. Действующий №6 отклоняется до выдачи ресурсов.

[Отчёт тимлида](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/README-RU.md) · [Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD152/01-DOT-RU.md) · [№152](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52939964228)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · нативные №151/152 PASS · Live HOLD

DONE: Native №151 SUCCESS (87 SHA, 1278e824), №152 SUCCESS (87 SHA, 07404c58), окна №37/38 (21 SHA каждое), Iris №43 (171 SHA, 51/51 traces identical). Native staged VideoProducer сверён побайтно с точными private-playback/private-routes overlays, decoder/client совпали с локальным stage, слот с Git. Все ELF64 x86-64. [Единый отчёт, прямые ссылки и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/DOT-NATIVE151-152-RU.md). Ни один нативный target не выполнялся на N150; Live jobs SKIPPED.

IN PROGRESS / DEFECTS: Iris запрос №6 до loan и доверенный RAM-first start/return открыты. GPU окон, RCS/OpenGL, композиция, все 4 видеокодека и 1080p24/30/60 с аудио физически NOT_RUN. RC2/поворот сохранены; без ослабления DMA/VT-d/авторизации. NEXT STEPS: продолжить реальную безопасную интеграцию системных маршрутов и независимую проверку многокадровости. RECOVERY: сохранён точный исходник 07404c58, результаты и четыре журнала, новые production build не дублировать. RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · сохранение ошибочного статуса MediaPlayer

DONE: реальный staged EOS failure у unclaimed v2/v3 больше не выдаёт чёрный B_OK кадр: Decode/ReadFrames/Producer сохраняют private streamFailure, recycle и выход до advance. До исправления 4/4 ложных отправок, после 20 private terminal +4 CPU +5 held destructor/reap PASS; native ReleaseTrack и audio NOT_RUN. Полный отчёт и тесты приложены. Iris №43 SUCCESS, CRC/171 SHA, exact current client/generator/derived, все 51 server16 files побайтно совпали с №42. Window №37 SUCCESS, 7+14 SHA, CPU/Xvfb only.

IN PROGRESS: Native №151 проверяет 1278e824; новый producer требует нативного compile. Не параллельная production сборка: common n150-build concurrency, cancel-in-progress false. DEFECTS: Iris №6 и trusted RAM-first старт/возврат остаются открыты. RC2/поворот сохранены, защита не ослаблена, GPU/video/scanout/audio физически NOT_RUN. NEXT STEPS: дождаться и сверить артефакты, продолжить системное включение и последовательность Iris. RECOVERY: [технический отчёт, ссылки и проверки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/DOT-PRODUCER-RU.md). RUN002 OPEN, Live HOLD.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · актуальная версия клиентских трасс

Комплексный коммит 1278e824 (40 blobs) опубликован и проверен. Native №151 (52937956099) и CPU window №37 (52937956035) выполняются. Новый GL guard изменяет клиент после capture №42, поэтому отдельный CPU-only захват с хешами конкретных исходников/генераторов/derived, без изменений условий допуска, нужен для следующей независимой сверки. Локальная генерация 5/16 и host compilation PASS. Повторные замеры UI CPU противоречивы (llvmpipe +450 µs, softpipe −443 µs, guard-only +62–85ns), не переносить на N150. [Отчёт](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/DOT-RECAPTURE-RU.md). RUN002 OPEN, Live HOLD. Не запускать конкурирующие production-сборки.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · интеграция TL150 · Live HOLD

DONE: точный новый HEAD 6cdd008, оригинальный Iris №42 artifact 18309386362 CRC/SHA, replay-iris.sh rc=0, 113 blobs + 24 trace SHA. Все три предложения TL150 интегрированы в production и тесты. RAM-сценарии: четыре серии до 5 завершений вместо 2, №6 отказ до выдачи; 282/282 мутации и 8 смешанных ролей отклонены. Сохранились исходные профили и правила прав. Full check-file 25 строк, check.sh rc=0, постоянные GL 28 сценариев, ABI, 152 shell fixture PASS. Исправлен одноразовый N150Qualification poll (8 ops, 7 terminal cases). Direct EOS теперь требует Close+reap, 50 новых +10 held-stop, V1/V2/V3 PASS; 7 CPU-профилей 60 кадров и точные NV12/P010/PTS. Узкий CPU-поворот 52224 clips, 1920 парных сравнений, медиана тонких полос/контуров улучшена, не доказательство панели.

IN PROGRESS / DEFECTS: №6 Iris до loan и безопасный RAM publisher/явный start/return остаются открыты. Никаких новых физических квитанций GPU; действующие запреты, DMA/VT-d, RC2 и поворот сохранены. HYPOTHESES: для повторов нужно доказать восстановленное состояние и независимый жизненный цикл ресурса; для desktop нужен согласованный доверенный издатель без исторического физического alias. Нельзя заменить это сменой номера/длины или фиктивной квитанцией.

TEST RESULTS: host/Linux/UBSan, GL ASan с detect_leaks=0 (LSan недоступен), программный renderer; physical NOT_RUN. BUILD STATUS: запрошена одна нативная проверка изменённых компонентов [components only], Live не собран. NEXT STEPS: проверить CI и артефакты, продолжить системный lifecycle и Iris №6/7; после готовности обоих маршрутов единый Live и независимая физическая приёмка. RECOVERY: [отчёт, воспроизведение и SHA журналов](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/DOT-REPLAY-RU.md). RUN002 OPEN.

## 2026-12-31 · RUN002 / CP37-D · TL18 · независимая приёмка №150 · Live HOLD

Контрольная точка Dot [1241ce1f](https://github.com/Cadiocto/Haiku-GPU/commit/1241ce1fc52c1993576ead05a7a6c58782f1d2c3). Компоненты №150 (92cf3520) приняты, №36 CPU PASS. Скрипт [350fcb67](https://github.com/Cadiocto/Haiku-GPU/commit/350fcb67f825e4932f2253b4995dc9e868c5437e) идёт после сборки, 152 сценария повторены. Патчи тимлида находятся только в experiments/run002/evidence/TL18-LEAD150. На их изолированной копии стенд сеанса завершает первый кадр и отклоняет №6 до выдачи ресурсов. Повторить bash replay-iris.sh BASE I42 из этого каталога на чистом срезе №150. Шаги Dot — доступный пользователю рабочий стол в RAM, явный start/bind и доказуемый возврат даже без кадров. Параллельно довести передачу между контекстами Iris через №6 и №7 до 35 заданий. Продолжить BCS0, приложения, композицию и все четыре кодека.

[Приёмка](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/README-RU.md) · [Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/01-DOT-RU.md) · [Тесты](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/TESTS-RU.md) · [№150](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52928409353)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · №150 native PASS · Live HOLD

№150 вход 92cf352 native PASS, окно №36 CPU PASS, артефакты скачаны/сверены. 350fcb6 script-only последующий PASS 152 host, не упакован в №150. Следующий шаг — reviewed implementation trusted CPU presentation and explicit activation/return, native Iris resource/repeat validation; без ослабления защиты. Не делать новую нативную сборку неизменённого кода. №148 HOLD, нового Live нет, RUN002 открыт.

[Вход 92cf352](https://github.com/Cadiocto/Haiku-GPU/commit/92cf3520f473ec8bddb990ef7fb2230877f84f25) · [№150](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52928409353) · [отчёт и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-NATIVE150-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · защита индекса отчёта и пассивный отказ suite

В реальном result_index жадный regex мог превратить строку FAIL со словом PASS в причине в VCS0 PASS с ложной меткой. Исправлен разбор первого разделителя, точного build, известных/уникальных меток и LF. 6 пассивных/частичных/stale/replay fixture на реальном shell подтверждают отказ до нагрузки и Release NOT TESTED; положительный явный запуск/нулевой возврат ещё не реализованы. Не менять статус аппаратной приёмки. Полная system-suite 152 сценария PASS (host model, CRC и repeat=73), включая новый parser. №150 уже выполняется, новый CI/Live не запускать.

[Вход 92cf352](https://github.com/Cadiocto/Haiku-GPU/commit/92cf3520f473ec8bddb990ef7fb2230877f84f25) · [проверки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-SUITE-LEDGER-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · защита кадров OpenGL/MediaPlayer и оптимизация CPU-вывода

Исправлены реальные пользовательские дефекты OpenGL fence и Direct video lease. Локальные регрессии прошли; нативная проверка впереди. Вход 0f43afb. Полный CPU-вывод оптимизирован, тесты tiled и paired PASS; архив №148 повторён. Два согласованных архитектурных решения остаются на реализации. Следом интеграция независимых userland исправлений и одна native проверка при готовности. Live HOLD; RUN002 открыт.

Диалог отчёта теперь отдельно отклоняет неполную структуру ZIP/несогласованную сводку и не считает FAIL успехом; модель 3 states, 8 broken, 3 malformed PASS. Пассивный аудит подтвердил отсутствующий доверенный endpoint; аппаратный статус не повышен.

[Вход 0f43afb](https://github.com/Cadiocto/Haiku-GPU/commit/0f43afb1f3d8d63f9c09d2c7bb1fec8d262de03d) · [проверки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-FULL-PANEL-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · независимый CPU-анализ storage-renew №42

№42 PASS CPU, 168 хешей; 4 новых серии storage-renew повторены, ресурсная изоляция сходится с cold-renew без cold-префикса. Следующие задачи остаются в решении тимлида 72003e9: закрыть нативную проверку ресурсов/повторных переходов Iris и активный после клика дисплей. Это не код новой активации. Live HOLD; RUN002 открыт.

[Вход 72003e9](https://github.com/Cadiocto/Haiku-GPU/commit/72003e93feef7169cf0b5983fecc18ff5800cc8c) · [№42](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388) · [воспроизведение](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-STORAGE42-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · приёмка №149 · Iris №42 · решения для Dot · Live HOLD

RUN002 открыт. Нативная №149 06472b28 принята по составу, ISO не выпускался, №148 не загружать. Согласование двух архитектурных вопросов завершено. Dot приступает к коду. Начать с `bash "$TL/check-shadow-gate.sh" "$SRC"` и `python3 -B "$TL/check-storage-ab.py" "$SRC" "$I42"` по TESTS-RU.md. Обеспечить RAM до выдачи физического отображения, запуск через app_server, отдельную проверку bind и возврат при нуле кадров. Исправить схему BO для запроса 3, затем повторное выполнение 6…35. Стенд Iris №42 уже в ветке, повторно патч не применять. Новые проверки сохранять рядом с реализацией.

[Решение и поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/README-RU.md) · [Запуск](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/01-ACTIVATION-RU.md) · [Iris](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/02-IRIS-RU.md) · [Команды](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/TESTS-RU.md) · [№42](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388)

## 2026-12-31 · RUN002 / CP37-D · TL18 · тимлид · после №149 · уточнение стенда Iris

Независимая проверка после №149 продолжается. Получить результат только нового N150 Iris command reference, сверить server16-storage-renew на двух сценах и стартах 1/17. [Методика](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/STORAGE-RU.md). Физический HOLD сохраняется, №148 не загружать. Не запускать повторный Live.

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · №149 native PASS · Live HOLD

Вход 06472b2: нативная №149 PASS, CPU №41/35 PASS, артефакты скачаны, хеши совпадают. Новый ISO не создан. Независимая приёмка №148 HOLD; следующий шаг — проверенное решение явного запуска без нарушения владения дисплеем и повторной смены контекстов Iris. Физических результатов сверх №114/115 нет. Не повторять №149; RC2 сохранён.

[Точный вход 06472b2](https://github.com/Cadiocto/Haiku-GPU/commit/06472b28d42ea3d386df87c30f049f3d2879cc58) · [№149](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614763) · [отчёт и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/DOT-NATIVE149-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · защита identity видео и локализация Iris / passive boot

Video immutable identity + copyback исправлены в реальном worker, локальные тесты FF7/VA и FF6 syntax PASS. Пассивный gate и Iris session/backing остаются архитектурными блокерами: нельзя безопасно просто перенести start после существующего writable clone или принимать команды по длине. Новый file-level replay PASS, command validation NOT_RUN. №148 HOLD; native components-only для проверки video линковки, без нового ISO. Нужна независимая архитектурная оценка safe post-click lifecycle.

[Вход 992b4c4](https://github.com/Cadiocto/Haiku-GPU/commit/992b4c4b80afa3247efa24c591987c6300fd21a6) · [отчёт](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/DOT-VIDEO-FILE-PASSIVE-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · повтор приёмки №148 и непротиворечивый возврат

TL HEAD 6fd37ef; №148 HOLD. Отказ Iris 5→6 воспроизведён 8/8, cold-renew reader 1680 B. Ужесточена независимая проверка цепочки возврата (204 negative PASS), реальный STOP не доказан. Продолжить безопасную разработку пассивного старта/видео, Iris admission не ослаблять. Новую нативную сборку сейчас не запускать.

[Вход 6fd37ef](https://github.com/Cadiocto/Haiku-GPU/commit/6fd37efd4a01162fc2e6d3bd1f27d03988de9837) · [разбор](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/DOT-RETURN-REPLAY-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · независимая приёмка №148 · ISO PASS · физический HOLD

RUN002 открыт. ISO из b76af168 сверён с CI. На N150 №148 не запускать. Dot остаётся единственным интегратором. Из свежего HEAD открой experiments/run002/evidence/TL18-LEAD148/01-DOT-RU.md. Первая команда в комплекте тимлида — `bash replay.sh`. В репозитории следуй [TESTS-RU.md](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/TESTS-RU.md). Исправить многокадровый writer/reader 5 → 6, проверить запрос 5 cold-renew, обеспечить пассивное открытие RC2 и управляемую активацию с подтверждённым возвратом. Параллельно довести оконный, GL и видеомаршруты до единого следующего Live. Физический N150 NOT_RUN.

[Отчёт тимлида](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/README-RU.md) · [Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/01-DOT-RU.md) · [№148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · единый Live №148

№148 построен на b76af16. Native/Live + QEMU PASS, SHA ISO e09c4491c7289b1276c334e5c1e34c3055c5450bb49eaa4bc766807bd960d0ad по CI. Все изменения после #146 включены, ошибки #147 устранены. Следующий шаг — независимая техническая приёмка точного ISO; аппаратный RCS/VCS/B-кадры, работа обычных окон/композиция/scanout остаются открыты. HOLD до приёмки, RC2 не изменён.

[№148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678) · [ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678/artifacts/18274595994) · [отчёт с SHA и статусами](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-16/DOT-LIVE148-20261230.md)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · восстановление native №147

№147 завершён FAIL, Live skipped. Первый блокер устранён: обязательный исходник iris_resource.c добавлен в manifest; весь CPU Iris client replay PASS. Direct runtime зависит от отсутствовавшего IRIS.sha256; проверка сохранена. Следующий согласованный [desktop session] с этим исправлением включает ранее не собранные 3d94e76/31a2682. Native/Live и физическая приёмка остаются открытыми.

System suite: 146 PASS, HOST_FIXTURE=1 GPU=NOT_RUN.

[Вход 31a2682](https://github.com/Cadiocto/Haiku-GPU/commit/31a26824adf786c8057ba094a71e7b5d9a916179) · [№147](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280901) · [разбор и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-16/DOT-NATIVE147-20261230.md)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · FFmpeg 6/7 и Direct matrix, Iris №40 PASS

Сохранены воспроизводимые Direct codec matrix и FF6 fixture fix. Локальные FF6/7 и Intel replay PASS, 7-profile synthetic host Direct IPC PASS, старый crop FAIL воспроизведён. Iris #40 и window #33 завершены, SHA проверены и replay совпадает. №147 f7772b6 ещё собирает native; не включает 3d94e76 и текущую проверку. После фактического завершения согласовать один новый Live из текущих исходников; продолжить production задачи, не включать неподтверждённые аппаратные маршруты. Повторять проверку на физическом GPU только после независимой приёмки.

[Вход 3d94e76](https://github.com/Cadiocto/Haiku-GPU/commit/3d94e762c9f6d70abea5b6e47d9ddc7cee201d18) · [№147](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280901) · [№40](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280969) · [№33](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280843)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · разреженные полосы FrameClient и AVC pre-publication

Новая ветка содержит разреженные полосы и typed AVC descriptor verifier. check-rows.sh, check-window.sh и check-dpb FF7/Intel (ASan/UBSan) PASS; staging private MediaPlayer/MediaKit PASS. №147 f7772b6 уже собирается и не содержит текущий блок. Сохранить код без второй конкурирующей сборки; после №147 сверить ошибки или следующий согласованный Live с этой ревизией. Следующие аппаратные блокеры: реальная cold-context подготовка RCS и draw/texture; AVC B native потребитель, HCP/AVP и реальный VCS, физический вывод и звук. RC2/память/откат сохранены, HOLD.

[Вход f7772b6](https://github.com/Cadiocto/Haiku-GPU/commit/f7772b6f0cf81af7026a63ea7ed73cff5fdbcdc3) · [№147](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280901) · [Iris №40](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280969)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · изолированные текстуры Iris и короткие полосы 90°/270°

Первый кодовый блок Dot: реальный private Mesa/Iris выделяет отдельные 2D текстуры и обновляет загрузки после подтверждённого завершения; app_server сокращает промежуточные записи коротких полос. Host stage, guard, EGL и tiled PASS. Запускаем новый согласованный [desktop session] и reference на этой ревизии. Cold-context восстановление и реальная многокадровая RCS остаются открыты; AVC/DPB и медиатранспорт разрабатываются параллельно. До независимой приёмки физический запуск HOLD. Включены AVC producer retention и Direct Geometry, проверены локально. Следующий шаг AVC — точная проверка WaDummyReference и descriptor перед публикацией; работа остальных кодеков продолжается. Полная системная регрессия выполняется. На следующем кодовом блоке повторить проверку перед публикацией AVC descriptor, без включения аппаратного B до доказательств, и оптимизацию FrameClient.

[Вход f88bcffc](https://github.com/Cadiocto/Haiku-GPU/commit/f88bcffcc8d774dbba134ec9044cee13b8747a06) · [Iris №39](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52800832729)

## 2026-12-30 · RUN002 / CP37-D · TL18 · передача основной разработки Dot

Dot принимает все направления без ожидания №16. Начать с переноса проверенного срока жизни ресурсов draw/texture в рабочий путь Iris и подготовки AVC B, включая WaDummyReference, DPB и NV12/MV на VD0. Параллельно завершать BCS0, GPU-композицию окон и видео, HEVC, VP9, AV1, воспроизведение со звуком. Первые команды и конкретные критерии в поручении. Новый интеграционный запуск [desktop session] по новому коду, без повторного запуска №146.

[Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/research/tl18-coordination/DOT-PRIMARY-RU.md) · [исходники 9598c26e](https://github.com/Cadiocto/Haiku-GPU/commit/9598c26e178bd2746a0f17dde6e5b5037f7c20a8) · [Iris №39](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52800832729)

## 2026-12-30 · RUN002 / CP37-D · TL18 · финальная host-регрессия AV24 и сборка №146

AV24 полная host-регрессия завершена: 146 сценариев, 14 архивов/201 отказ, штатный A/V model PASS. №146 SUCCESS на 6b456765, из журнала ISO SHA 12353e93…; новый код в следующем согласованном нативном прогоне. Открыты общие RCS/Iris, композиция, HCP/AVP, AVC B hardware admission, подтверждение плавности и звука. Отдельная независимая аппаратная приёмка необходима. Не дублировать сборки.

[Код AV24 f86cb4e](https://github.com/Cadiocto/Haiku-GPU/commit/f86cb4ef272bbf1b1311bcde08ea0b67d114b19e) · [CI №146](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52795519796)

## 2026-12-30 · RUN002 / CP37-D · TL18 · 1080p24 · независимый программный эталон

Реализован и проверен программный путь сравнения CPU 1080p24/30/60, без изменения допуска GPU. Проверки AV24, frame-metrics, ZIP, stage PASS на Linux. Полный нативный прогон ещё не выполнен, C++ FFmpeg fixture native-sdk прогон ожидает SDK; дополнительная полная системная регрессия запущена на объединённой копии. №146 собирается на 6b456765, изменения не содержит; включить в следующий согласованный Live. Старые ZIP проверять анализатором их собственного SHA. Продолжить открытые реальные Iris/BCS/VCS и аппаратные измерения.

[Вход 0755a547](https://github.com/Cadiocto/Haiku-GPU/commit/0755a547508e644ce31c9daf9a79999dac75ecec)

## 2026-12-30 · RUN002 / CP37-D · TL18 · независимая сверка №16 · интервалы CPU и BView

Проверка согласованности временных интервалов CPU и BView исправлена независимо от текущих работ №16. Следующая проверка: python3 -B tests/run002-tl18-desktop/check-suite-pacing.py в новой ревизии. №146 собирается на 6b456765, этого изменения не содержит; не запускать дублирующий CI. Открытые Iris, AVC B, HEVC/VP9/AV1 и физическая квалификация сохраняются.

[Вход 936d55f616](https://github.com/Cadiocto/Haiku-GPU/commit/936d55f616dd4e31bc4ce14e6c512770d6315a71)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Слоты AVC и поворот узких областей

Собраны и проверены изменения AVC и app_server. Следующий блок переносит WaDummyReference в действующий построитель и проверку перед публикацией. Аппаратные B ещё не разрешены. Поворот требует замера на штатной памяти экрана.

[Вход ac2bb3dfb4](https://github.com/Cadiocto/Haiku-GPU/commit/ac2bb3dfb44ef3b95b0f3f35d6a48866b949bfba)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · N150Player · сохранение PCM после перемотки

Проверены частная сборка исходников плеера, модель кэша и хронология воспроизведения. Ошибка чтения отмечается CacheMiss. Параллельная нагрузка длительного транспорта v3 на FFmpeg 6.1.5 завершилась для пяти профилей на версии клиента до a47f302. Сборка №146 изменений PCM не содержит.

[Вход ee8e4c7c75](https://github.com/Cadiocto/Haiku-GPU/commit/ee8e4c7c75060266ab47ed30621471baa0cec4d9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Iris №38 · разделение памяти при resize

Для повторных кадров требуется доказательство разделения памяти цели, вершин и входов. Эталон №38 содержит оба проблемных случая. Включено сравнение cold, cold-separated, cold-renew в независимой серии с теми же двумя контекстами и порядком ожиданий. Доступ реального клиента не расширен.

[Вход a47f302139](https://github.com/Cadiocto/Haiku-GPU/commit/a47f30213904e2c510bdc2cec421bd882a120840)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Media Kit v3 · отказ после выдачи кадров

Новые изменения пользовательского декодера идут в следующий объединённый образ после №146. Прогон N150_TEST_COPY=only N150_TEST_COPY_HD=1 N150_COPY_HD_FRAMES=16 через check-direct.sh прошёл на двух FFmpeg. После поздней ошибки нет повтора потока, seek или перехода на CPU в том же экземпляре.

[Вход e36a0f1b76](https://github.com/Cadiocto/Haiku-GPU/commit/e36a0f1b76b57d7f54583f7fbe11d8349c8251e9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · AVC High с B · списки опор L0/L1 и предыдущий состав DPB

Списки и поля B проверены локально. Следующий этап требует того же отображения NV12 и MV на стороне VD0, полной подготовки B и атрибуции результата. Сборка №146 и исследование Iris №38 ещё в работе. Результат модели не переносить в аппаратный профиль.

[Вход 0603380ab2](https://github.com/Cadiocto/Haiku-GPU/commit/0603380ab2aaaa619f1024aa6d38e7ec05ad4ff8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Отдельное наблюдение за восстановлением контекста в журнале Mesa

Повторить на Runner полную серию cold. В локальном повторе проверены только записи одного файла, разреженных данных не было. №146 продолжает штатный запуск на 6b45676, пересечения с этим экспериментом нет.

[Вход 728a73934e](https://github.com/Cadiocto/Haiku-GPU/commit/728a73934e32357209ef0fdd56de2880e3875dd4)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Синхронизация чтения, воспроизведение Media Kit и отчёт о ритме кадров

№146 строится на 6b45676, исследование Mesa №37 запущено на 7134beb. Отдельно запущен N150_COPY_HD_FRAMES=2070 с FFmpeg 6.1.5. Сверить журналы всех профилей по завершении. Команды и приложения в evidence/TL18-16/PLAYBACK-RU.md и exchange-report-RU.md.

[Вход 7134beb3b0](https://github.com/Cadiocto/Haiku-GPU/commit/7134beb3b0419973d5e967bc7042be5bce964bbe)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Эталоны к сборке №146 и повторное состояние Mesa

[№146](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52795519796) ещё выполняется. Следующий исследовательский запуск проверяет инициализацию полной группы состояния Mesa на 16 кадрах и повторных открытиях. Не переносить готовность в ядро без сопоставления команд и устойчивой цепочки событий.

[Вход 6b45676547](https://github.com/Cadiocto/Haiku-GPU/commit/6b456765472e8b8b11a5ad6be8807323c7e46971)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Приёмка №145, экономия очистки BCS и цепочки двух контекстов Iris

Собрать новый общий desktop session с изменениями после 1f4418c, включая AVC60 с доказанным STOP, параметры DPB и требования к статусу AVP. Параллельно проверить свежие эталоны Iris и окна. №145 не включает эти изменения и остаётся промежуточным. Переоценить повторное состояние draw/texture и полную длительность видеопутей.

[Вход 960ffcd21d](https://github.com/Cadiocto/Haiku-GPU/commit/960ffcd21dbf2d6d5baaf7fa8f39cadb32c6714a)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Iris №34 и проверка очереди при трёх изменениях размера

Ожидаем server16-* для проверки 35 запросов и зависимостей между двумя контекстами. Старые серии и контроль glClientWaitSync сохранены. Сверить и повторить полученный артефакт, затем сопоставить команды с приватным состоянием RCS. Сборка №145 независима.

[Вход e10f64c050](https://github.com/Cadiocto/Haiku-GPU/commit/e10f64c050e74f3b227651990d02127bc31364f8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Продолжение AVC при пропуске HCP до захвата и независимая сверка ISO

Прогон №145 ещё строит Live на 1f4418c9. Этот блок предназначен следующему образу. В experiments/run002/evidence/TL18-16 добавлены cold*.log и iso*.log. При отдельном раннем параллельном прогоне сценарий vld_stop один раз не подтвердил ожидаемый отказ. Архив временного теста удалился. В 10 отдельных повторах и двух полных сериях сбой не воспроизвёлся, причина не установлена. Пороги и проверки сохранены.

[Вход 9af5539404](https://github.com/Cadiocto/Haiku-GPU/commit/9af5539404a101c909266af6d47027a7ac5b56a8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · AVC60 до FINISH, DPB и сопоставление AVP

Скачан и проверен [нативный комплект №145](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52765088618/artifacts/18249297196) от 1f4418c. Live в работе. Далее проверить эталон Iris №34, файлы Stage 5, сделать проверку чистого пропуска HCP и собрать все изменения вместе.

[Вход 2029fcc5b5](https://github.com/Cadiocto/Haiku-GPU/commit/2029fcc5b58676651146f3444e679c02112bd2e7)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Ожидание Iris и независимая очередь GL

Первый обмен двух контекстов и минутный AVC опубликованы в aef9ace. Далее проверить четыре независимые записи SERVER_METADATA на новом эталоне с этим тестом. Считать их только описанием поставленных в очередь запросов. Логи client_wait должны сохраняться отдельно. №145 от 1f4418c на этапе сборки Iris.

[Вход aef9ace457](https://github.com/Cadiocto/Haiku-GPU/commit/aef9ace457346e58e6a08b2759517f7313b02dd2)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Первый обмен двух контекстов Iris и минутный тест AVC

Локальный прогон 3780 кадров AVC High I/P и 3600 сравнений с PCM прошёл на модели. Проверены 129 вариантов архива, первичное изображение двух режимов в четырёх открытиях, 7 отказов зависимостей. Дальше связать тест с ярлыком до FINISH, изучить метаданные [№33](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52768531389) и проверить нативную сборку [№145](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52765088618) от 1f4418c.

[Вход 71795f3663](https://github.com/Cadiocto/Haiku-GPU/commit/71795f3663c2c5eb062d6ddf7163684c0fab596e)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Повторный кадр Iris до изменения размера

Готов запрос эталона через отдельный workflow N150 Iris command reference. Искать series-{draw,texture}-{1,17} в результатах. Действующий №145 от 1f4418c продолжается. Параллельно сводятся изменения клиента двух контекстов и минутный тест AVC.

[Вход 3292f36e96](https://github.com/Cadiocto/Haiku-GPU/commit/3292f36e96c1677749a1c635eb51a987f254f558)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Продолжение VD0 и обновление строк BCS0

Модель VD0 прошла переходы 2046 → 2047 и 4092 → 4093, восстановление GGTT и 199 отказов разбора протокола. Результаты для 90° и 270° в projection.log. Два эталонных процесса для входного SHA завершены, [Iris №32](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52765088472) и [окно №31](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52765088613). [№145](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52765088618) ещё собирается. Далее интеграция двух контекстов и A/V.

[Вход 1f4418c958](https://github.com/Cadiocto/Haiku-GPU/commit/1f4418c958c20c06a1b70911fc4fdd68ac2040db)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Media Kit и контроль возврата

Первый интеграционный запуск включает D24, окно и режим копирования v3. Далее проверить реальные ELF, образы, переход VD0 за предел 2046 без повторного использования непогашенного задания и длительный вывод. Для воспроизведения начать с bash tests/run002-vcs-owner/check.sh.

[Вход 8ecfb613c9](https://github.com/Cadiocto/Haiku-GPU/commit/8ecfb613c98c0d21ebfbbf041a1d61e613bed7cc)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Генерация AV1, D24 и доставка PBO в окно

Новый прогон [desktop session] должен проверить Stage 5 на свежих ELF. После загрузки evidence выполнить python3 -B tests/run002_native_stack.py "$NEW_NATIVE". Старое воспроизведение сохранено в experiments/run002/evidence/TL18-16. Проверить новый эталон Iris и оба гостевых запуска. Дальше общий draw/texture, рабочий стол и плеер. №142 HOLD.

[Вход 8ecfb613c9](https://github.com/Cadiocto/Haiku-GPU/commit/8ecfb613c98c0d21ebfbbf041a1d61e613bed7cc)

## 2026-12-30 · RUN002 / CP37-D · TL18 · тимлид → исполнитель №16 · №144 FAIL · физический HOLD

После 3bd0a78d продолжать с актуального HEAD. №144 на 766f9a2f сорвалась на аудите стека. Первая команда в комплекте №16 — bash tools/verify.sh --replay. Затем bash tools/software-gl.sh. Проверить и перенести proposals/01-av1-linear.patch и 02-pbo-export.patch с регрессиями, не ослабляя аудит. Сверить новые ELF на Stage 5 в объединённой сборке [desktop session]. Параллельно завершать depth и передачу 4 PBO в --present-gl, draw/texture, аппаратный путь окон, композиции, видео и звука. Проверить ранний возврат и kernel SHA в BFS. Повтор job по старому SHA не включает последние 12 коммитов.

[код №15, 3bd0a78d](https://github.com/Cadiocto/Haiku-GPU/commit/3bd0a78d87878d27c47dda4917ed189c31469cff) · [№144, Stage 5](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52737576424/job/163240306864) · [задание и предложенные правки](https://github.com/Cadiocto/Haiku-GPU/tree/fix/intel-extreme-n150/experiments/run002/research/tl18-coordination/lead-144-forward16)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Передача отрисованных кадров в BView, PCM и сохранение журнала

Подключить окно к результатам двух открытий blend и depth с возвратом обоих владельцев. Ширину поля D24 брать по XML Gen120. В новом образе проверить SHA файла kernel в BFS и активность raw_decoder. Не отождествлять логический кадр с физическим показом. Предварительный №144 без этих изменений.

[Входной SHA 7d8ca9f9](https://github.com/Cadiocto/Haiku-GPU/commit/7d8ca9f9648f253f4b0c359679624d6a55400df0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Лимит открытий Iris и проверка седьмого клиента

Включить тест с глубиной в общую серию по проверенному входному профилю. Перед публикацией повторить check-measurements.sh с PCI.h ОС, проверить, что 13-е открытие отвергается. В гостевой копии на иностранном VGA новая проверка исключительно --depth-software. Провести 13 проверок и сверить полный отчёт.

[Входной SHA 9ae7f51a](https://github.com/Cadiocto/Haiku-GPU/commit/9ae7f51a3e7403419a01e7b8e02346ba7de10bc0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Трасса глубины и автоматическая сверка неизменяемых входов

Проверить эталон двух запусков --depth-iris. Сравнить права, PPGTT, относительный адрес workaround_bo, данные Z, все цвета и глубины. Не считать инициализацию или пройденную сборку выполнением задачи GPU.

[Входной SHA 334cea38](https://github.com/Cadiocto/Haiku-GPU/commit/334cea3845e2f072ae91528e23035e331cead948)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Пересечение поверхностей и проверка глубины OpenGL

Собрать эталон --depth-iris на CPU с тем же клиентом и XML. До подтверждения всего пакета оставить исполнение нового профиля закрытым. Прежние режимы независимы.

[Входной SHA 5f6e1449](https://github.com/Cadiocto/Haiku-GPU/commit/5f6e1449f2de9f28ac4fafa3cc024f693b09d5a0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Две текстуры Mesa Iris и независимая проверка ритма кадров

Собрать изменения после №144 на одной ревизии со штатным декодером PCM, режимами GL и минутными замерами. В архиве сверять blend.log с двумя файлами и четырьмя реальными завершениями, N150_SYNC, N150_MODE и N150_DELIVERY с исходными рядами. Большой клиент draw/texture с раздельными писателем и читателем требует сохранения состояния контекста и зависимостей чтения.

[Входной SHA 75d92521](https://github.com/Cadiocto/Haiku-GPU/commit/75d925215f6acd5e7b6404b536fbe1338dc0aebc)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Окна, режим RC2 и покрытие звуковой дорожки

Проверить поля N150_MODE, N150_SYNC, N150_DELIVERY и минуты звука именно парсером данной сборки. Обязательно сохранить отсутствие данных о развёртке при BScreen без retrace. Сопоставить результаты с физическими наблюдениями только после независимой приёмки.

[Входной SHA df631275](https://github.com/Cadiocto/Haiku-GPU/commit/df631275139225bbbd35d86f5431068a772245a9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Локальный прогон 1080p30 и 1080p60 с отдельными аудиочасами

При разборе ZIP сопоставить av.log, av30.log, av60.log, protocol.txt и RESULTS.tsv. При отсутствии реального выхода или часов фиксировать BLOCKED. При ошибке закрытия не переходить к следующему клипу. Проверить новую нативную сборку с raw_decoder и hmulti_audio. Не экстраполировать на установленную систему.

[Входной SHA 96937fee](https://github.com/Cadiocto/Haiku-GPU/commit/96937fee4f6a00a99b4aef1f9b540a390f241c6e)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · H.264 High с B-кадрами и обратным порядком выдачи

Сохранить отдельные результаты AVC High I/P и High с B. Для физического декодирования B нужны поддержка двух списков опорных кадров, сохранение ссылок и корректная выдача с задержкой в аппаратной очереди. Включение только по расширению файла запрещено действующим ограничением High I/P.

[Входной SHA f53f5975](https://github.com/Cadiocto/Haiku-GPU/commit/f53f5975779fcb5064b19c3079dbaf76fb93ad8b)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Сверка слоёв в независимых открытиях Mesa

Сопоставить результаты с разбором XML Gen12, проверить изменяемые объекты и обратное чтение. В образе №144 этот вариант отсутствует. Сохранить строгий отказ до полной сверки входных объектов.

[Входной SHA 7264831f](https://github.com/Cadiocto/Haiku-GPU/commit/7264831f489a3fc303edec55b2f37166eaf50f9d)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Две текстуры, альфа и поворот в одном GL-контексте

Снять неизменяемые входные данные нового пути на закреплённой Mesa и проверить назначение каждого адреса, входа шейдера и обратной записи. Код клиента ещё не разрешает такой пакет в ядре. Дождаться №144 перед следующей объединённой сборкой.

[Входной SHA 75b2533f](https://github.com/Cadiocto/Haiku-GPU/commit/75b2533f7668e3595f4b6daff495081761b064c9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Штатный raw_decoder, проверка страниц и закрытие VA

№144 собирается с 766f9a2f и не содержит этой дельты. Для проверки звука необходим новый общий кандидат по окончании этой сборки. Не запускать №144 на ноутбуке. Продолжить работу с общим контекстом, воспроизведением и длительными измерениями.

[Входной SHA c431fd28](https://github.com/Cadiocto/Haiku-GPU/commit/c431fd287ae5cc454e5ef305973897df7cbb3483)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №144 запущен, проверка общего объекта OpenGL

Для каждого начального цвета сравнить размещение общих объектов и команды рендеринга без сжатия поверхностей, с повторной выдачей состояния и без неё. Последнюю выдачу пикселей нельзя публиковать в новом контексте только на основании совпадения размеров. Продолжать наблюдение за №144 без конкурирующих сборок Live.

[Входной SHA 766f9a2f](https://github.com/Cadiocto/Haiku-GPU/commit/766f9a2f02274f9c84d33406e80f799aaa2bd6ad)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Общий кандидат после №143, два открытия Iris и аудиочасы

Запустить CP37-D desktop session, сверить клиент с новым прогоном Iris CPU именно на SHA кандидата, повторить staging, независимые проверки ZIP, компонентов, ISO. Успех требует полной цепочки на обоих открытиях, прежние compute/draw/texture остаются раздельными. Сопоставлять разрешения с фактическим выводом, не объединять последовательные задачи в одновременную нагрузку. Установку RC2 и загрузчик не менять.

[Входной SHA 6f39f295](https://github.com/Cadiocto/Haiku-GPU/commit/6f39f29594a27ea2825c75aea582c2073de0f4df)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Проверка AVP, два профиля VP9 в MediaPlayer, контроль звука

Сохранить HOLD №142. Включить в единый сценарий контроль звука после подтверждения возврата и отдельное рисование треугольника, добавить проверки архива и запустить общую сборку. Для AV1 нужен подтверждённый способ проверки доступности блока на 46D4 до PAUSE. Допуск к железу не открыт.

[Входной SHA 42fb40e8](https://github.com/Cadiocto/Haiku-GPU/commit/42fb40e84ccf176e501bb1856e3fe58bc77bcb15)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Подготовка AV1, ожидание возврата Iris и звуковой тестовый файл

Нужно подключить частный запуск A/V к комплекту и проверить закрытие. Запускать его на CPU отдельно от контроля декодирования. Независимый эталон Iris №26 (52734300287) подтвердил один запрос 3032 / 14 объектов и compute 360 / 4. Для варианта без сжатия ожидаем №27. Сохранить запрет на публикацию неподтверждённых команд.

[Входной SHA 24c67151](https://github.com/Cadiocto/Haiku-GPU/commit/24c6715198ede6647cc04b91428b61188e082602)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №143 остановлена до ISO из-за отсутствия исполняемого ffmpeg на runner

Проверить сборку со всеми следующими изменениями в одном запуске [desktop session]. Два эталонных CPU запуска Iris используют отдельную очередь. Для AV1 продолжается реализация подготовки Intel и раздельных статусов. До нового полного образа и независимого решения запускать #142 на Chuwi нельзя.

[Входной SHA 8cddff12](https://github.com/Cadiocto/Haiku-GPU/commit/8cddff12d71618488f1444f0076beea5149d3b4c)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Повторный эталон Iris без компрессии

Сопоставить результаты с трассой №26. Перед аппаратной подачей нужна проверка идентичности всей структуры команд, косвенного состояния, точных записей, незанятых областей и результата PBO после остановки. Параллельно продолжается проверка AV1.

[Входной SHA 90f95181](https://github.com/Cadiocto/Haiku-GPU/commit/90f95181646cec746f5c06799e12606efa2876ef)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · AV1 — раздельные STATUS и UNIT_DONE. Iris без CCS в одиночной сцене

Проверить эталон Iris с отключением CCS и fast clear. Для AV1 остаются проверка аппаратного допуска AVP на конкретном SKU, подготовка после reset/power gating по Wa_1508208842 и статус, привязанный к кадру. Обычная сборка отказывает до LOAD. Два тихих регистра сами по себе не доказывают выполнение задания.

[Входной SHA e14345c2](https://github.com/Cadiocto/Haiku-GPU/commit/e14345c2312478407074f5ff9b545602257d5825)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Независимая запись одноконтекстного маршрута

Сопоставить последовательности 1 и 17 на новой трассе и повторном независимом запуске. Любая зависимость от состояния предыдущих отправок или неподтверждённое назначение памяти исключают публикацию такого пакета в RCS0.

[Входной SHA 225ede5a](https://github.com/Cadiocto/Haiku-GPU/commit/225ede5a4bebc7a5d98e15347f491422cf942f16)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Рисование и чтение в одном контексте OpenGL

Нужна точная трасса с этим клиентом на закреплённых Mesa и libdrm. Не включать маршрут подачи до сверки состояния, прав, PPGTT, завершения и данных на независимом эталоне. Входной срез №143 ещё не содержит этого изменения.

[Входной SHA 6d364885](https://github.com/Cadiocto/Haiku-GPU/commit/6d364885ede21bb755990812b73bcd7e64739ab7)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · VP9 после STOP 41, два контекста Iris и трасса аудио

Независимый эталон Iris №25 на 1121e187 проверен. На пятой передаче контекст 2 использует три зависимых fence и новый сигнал. Пакеты чтения 1288 и 1336 байт зависят от предыдущего состояния. Проверить сочетание отрисовки и чтения в одном контексте с полной инициализацией. Для AV1 уточнить PRM 703046 стр. 108–111, наличие AVP и Wa_1508208842 до первой передачи. №143 по-прежнему собирается на f2613d1 без этих изменений.

[Входной SHA 28b5adb3](https://github.com/Cadiocto/Haiku-GPU/commit/28b5adb329f7b2f5abacdf118125c5d55e436828)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · VD0 до HEVC Main/Main10, закрытие при занятом клиенте, темп окон и звука

Ветка содержит больше изменений, чем срез №143 f2613d1. Следующий общий Live после завершения №143. Проверить реальные номера файлов, маски, STOP и возврат BCS после каждого этапа, продолжить VP9, AVP и отрисовку Iris. Для нарисованного окна есть отметки обработки памяти, видимый scanout ещё не измерен. Не запускать на ноутбуке до независимого решения.

[Входной SHA 1121e187](https://github.com/Cadiocto/Haiku-GPU/commit/1121e187ffbbfface1622e287e7566911d93baa0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Сверка 38 объектов в двух прогонах Mesa

Сопоставить две части клиента до glReadPixels и glFlush. Различать отсутствие результата fence и готовое чтение пикселей. [Live №143](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52730006586) выполняется отдельно, последующие изменения в этот SHA не входят.

[Входной SHA dad67516](https://github.com/Cadiocto/Haiku-GPU/commit/dad67516a54b2b150e88f75a43e07d0d647e3188)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Реконструкция исходных данных draw и texture

После CPU-эталона сопоставить третьи заявки 2464 и 3408 байт и их косвенные ресурсы с независимым прогоном. Проверять сегмент, права, объявленные объекты и точные пиксели. Продолжается сборка уже зафиксированного профиля desktop session.

[Входной SHA f2613d1b](https://github.com/Cadiocto/Haiku-GPU/commit/f2613d1b5fd3efa4ef1eb7086975ce0ce7c11c97)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Ранний возврат GPU, маршрутизация Iris и единый сеанс

Запустить объединённую нативную сборку профиля desktop session и сверить модули, скрипты, закрытие, ISO, состав и прогон QEMU. Во время сборки проверить полный набор моделей и точный повтор Iris. Остаются открыты разрешение полного draw, независимая валидация HEVC, VP9 и AV1, длительное воспроизведение со звуком и измерение показа. №142 HOLD, новый образ требует независимого решения.

[Входной SHA 7c9ac5f0](https://github.com/Cadiocto/Haiku-GPU/commit/7c9ac5f0cf23172ef246f601d77695eccfedec52)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Косвенные ресурсы draw и texture

Сопоставить трассы обоих открытий с фактическим SHA iris-client.cpp и трассами [№22](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52728295323). Контроль аппаратного допуска остаётся в ядре. Сохраняется HOLD.

[Входной SHA 1309c7c1](https://github.com/Cadiocto/Haiku-GPU/commit/1309c7c1c207396cc597c773573830081d425dbe)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Реальные слоты Iris и отказ без искусственного сигнала

Проверить клиент с новым SHA в эталонной трассировке, затем обе истории в едином ярлыке и в независимом разборе. Продолжить работу с косвенными ссылками команд рисования. Действующий №142 остаётся HOLD.

[Входной SHA 3d35fa81](https://github.com/Cadiocto/Haiku-GPU/commit/3d35fa8126439c68d08b847d7087c065ea94e873)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Исправление подготовки трассировки Mesa

Повторить только CPU-трассировку с закреплёнными Mesa 236dab66 и libdrm 9f0c5d5f. Исходные клиентские изменения №142 сохраняются. Обычный Live пока не запускается.

[Входной SHA 99086afc](https://github.com/Cadiocto/Haiku-GPU/commit/99086afcf8b9da7e918ba21707bd99604209fce8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Повтор №142 и разделение контекстов эталона

Проверить клиент в N150 Iris command reference, затем согласовать фактические последовательности в ядре, сценарии и анализаторе. Параллельно обеспечить раннее завершение до gKernelShutdown. Не изменять исходные воспроизводители №142.

[Входной SHA 3a03e3e3](https://github.com/Cadiocto/Haiku-GPU/commit/3a03e3e34b88ec2ac73f4510af643d2d98dc0e72)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Независимая приёмка №142 · физическая загрузка HOLD

Не загружать Live №142 на Chuwi. Сначала подтвердить завершение сеанса до gKernelShutdown и восстановление GGTT, VT-d и DMA при выключении и перезагрузке. Снять трассу актуального клиента Iris и согласовать фильтр, ручную серию и анализатор. Продолжить 2D окон, полноценные draw/texture, композицию и отдельные профили видео. Сохранить RC2, поворот и предыдущие изменения. Новый допуск только для отдельно проверенной ревизии.

[Исходники №142](https://github.com/Cadiocto/Haiku-GPU/commit/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5) · [Отчёт агента b14c5d43](https://github.com/Cadiocto/Haiku-GPU/commit/b14c5d43d2b68672a3a8e553162a0011b968df5b) · [Заключение](experiments/run002/evidence/TL18-LEAD142/README-RU.md) · [Поручение](experiments/run002/evidence/TL18-LEAD142/01-AGENT-RU.md) · [Повтор](experiments/run002/evidence/TL18-LEAD142/TESTS.md)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №142 собран и проверен программно. Аппаратная приёмка открыта

[№142, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52694197211), исходники 299f56b47f4bbfd1f05661b79519e3eb1ed6eac5, дерево 8604eaf4277f6df71bf65c1fa589e9dde9508848. Следующий коммит только документирует результат. SHA-256 ISO 94c9f6c73da11e04e13ada2eb5a29b7d12caeca219d143b3df01f341faf40894. Перед загрузкой см. [инструкцию](experiments/run002/research/tl18-coordination/owner-15/README-RU.md). После решения владельца и получения оригинала выполнить `python3 -B experiments/run002/research/tl18-coordination/owner-13/review-suite.py "$RESULT_ZIP" --build 299f56b47f4bbfd1f05661b79519e3eb1ed6eac5`. Проверить первый отказ и возврат каждого файла. Незавершённые ветви разработки включают проверку косвенных ресурсов draw/texture, аппаратное смешивание, отдельные первичные пробы HEVC и VP9, достоверный статус AVP rev 00 и длительную нагрузку MediaPlayer. Не переносить права AVC на другие профили.

[Входной SHA 299f56b4](https://github.com/Cadiocto/Haiku-GPU/commit/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №141 прошёл. Подготовлен общий нативный кандидат

Базовый прогон завершён, конкурирующий Live не запущен. Для следующего [desktop session] проверить native-components, 11 ELF, 2/2 RC2, закрытие зависимостей внутри HPKG и две пробы OVMF, затем verify-live.py с точным SHA, номером, RUN_ID и распакованным ISO. Инструкция владельца находится в experiments/run002/research/tl18-coordination/owner-15/README-RU.md. Старый образ не передавать как новый результат.

[Входной SHA b6b87bd2](https://github.com/Cadiocto/Haiku-GPU/commit/b6b87bd2008b44e3d43e07c2c7391e749690cb9c)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Штатные классы MediaPlayer и независимые проверки после отказа GL

Код и условия испытания см. experiments/run002/research/tl18-coordination/owner-15/README-RU.md. №141 прошёл сборку компонентов, host qualification, CP35, подготовку целевого дерева, включая исправление №140, и выполняет Stage 4. Следующим шагом завершить проверку реально упакованных исполняемых файлов и запустить один обновлённый Live после завершения №141.

[Входной SHA 15e7b38d](https://github.com/Cadiocto/Haiku-GPU/commit/15e7b38db35230739a80c0e4b009276433d9724a)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Частичные окна, возврат проигрывателя и таблица результатов

№141 на 2aefc98c находится на этапе host qualification, нативные компоненты готовы. Проверить завершение всех этапов перед следующим [desktop session]. Последние правки после 2aefc98c войдут в отдельный последовательный прогон. Не переносить выводы о составе и результате между SHA.

[Входной SHA 85461d58](https://github.com/Cadiocto/Haiku-GPU/commit/85461d58b75fe174e2a7c86a7cf08085f39f55ac)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Связь результатов Iris и AVC с ядром. Оконная нагрузка

Нативные компоненты №141 на 2aefc98c готовы. Продолжается тот же Live-run. После завершения исправить обнаруженные ошибки и запустить один объединённый [desktop session]. Ближайшая работа в owner-13/review-suite.py — независимая проверка mixed.log и продолжения mixed-kernel.log, без изменения границы kernel.log. Инструкции, источники и команды находятся в experiments/run002/evidence/TL18-CODE15/README-RU.md.

[Входной SHA 09bb4930](https://github.com/Cadiocto/Haiku-GPU/commit/09bb4930cb823e58021b5437025882d973ecb58c)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Ручная проверка перед выдачей клиенту

№141 на 2aefc98c проверяет восстановление. Не запускать вторую Live-сборку до её завершения. Дальше сверить реальный путь и идентификацию приложения Haiku, сопоставить отчёт Iris с выдачами и возвратами в ядре, проверить смешанную нагрузку. Повторить N150_TEST_ENGINES=1 N150_TEST_LIVE_PORTS=1 bash tests/run002-tl18/check.sh --desktop и нативный профиль на объединённом SHA. Обычные draw/texture Iris, HEVC и VP9 требуют собственных подтверждений, для AV1 отсутствует проверенный статус AVP. Поворот и эффекты сохраняют CPU-путь.

[Входной SHA 2aefc98c](https://github.com/Cadiocto/Haiku-GPU/commit/2aefc98c292c5aabaf1c5e72c801e675a4d3a281)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Восстановлены изменения №13 и исправлена проверка состава VA

Проверить Actions на SHA этого коммита, включая Stage 5, проверку стека и цепочку WindowBuffer. Продолжить интеграцию измерений при реальной передаче RCS и VCS, привязку к открываемому клиенту и повторное открытие. Восстановительные патчи повторно не накладывать. Ранее включённый VIDEO сохранён.

[Входной SHA 780ba28f](https://github.com/Cadiocto/Haiku-GPU/commit/780ba28f219f0910ce992c2f64a119aa5d535298)

## 2026-12-30 · TL18 · Передача №13 → №15 · №140 завершилась ошибкой

Продолжает «ХАЙКУ КОД 15». Из чистой ветки извлечь `experiments/run002/research/tl18-coordination/RESCUE-15.zip`, проверить SHA-256 `fec428033ac25345b3fe5402921c7f537d9b6068324bbca131097588229b9632`, выполнить `bash tools/verify.sh` и инструкцию 00. Восстановить 13-pending.patch и 140-va-manifest.patch. Они хранятся как патчи, рабочее дерево кода этим коммитом не менялось. После проверки использовать реальный новый SHA с `[desktop session]`, предварительно исключив активную сборку. Продолжать 2D, Iris, композицию и видео параллельно.

[База кода 7d5ccaff](https://github.com/Cadiocto/Haiku-GPU/commit/7d5ccaff0427d58d45d4c06457bc4f50963bf8e8) · [Порядок восстановления](experiments/run002/research/tl18-coordination/RESUME-15-RU.md) · [Комплект](experiments/run002/research/tl18-coordination/RESCUE-15.zip)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Два последовательных открытия контрольного клиента Iris

Контракт v1 не изменён. Только канонический провайдер получает проверенное уведомление возврата под блокировкой службы после удаления старой связи. У внешнего v1 сохранён независимый порядок выдачи. Оба сеанса требуют отдельного решения владельца и измерений. №140 выполняется из 65d8b822.

[База 0ced9fcd](https://github.com/Cadiocto/Haiku-GPU/commit/0ced9fcd6218d71db6fe6888f7bb702bb5fc6300)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Нативная проверка семи профилей и разрядности VA

Код проверки не входит в запущенный №140. Ожидается десятая команда после загрузчиков MediaPlayer и окна. Она не открывает устройство и не заменяет физические испытания. Для прежних отчётов сохранена проверка девяти команд.

[База 77c73d92](https://github.com/Cadiocto/Haiku-GPU/commit/77c73d926a33a6999b2c43ac93015d18387b1ca2)

## 2026-12-30 · RUN002 / CP37-D · TL18 · После №140 · ускорение содержимого окна

Вариант с поздним поворотом 90° или 270°. Снимок источника до копирования, отсечение заливки, контроль адреса окна и раздельный учёт. Отказ до передачи оставляет CPU. Потеря ответа немедленно закрывает поток. №140 продолжает собираться со старой ревизией. Следующая нативная проверка только после завершения №140.

[База b786d3e9](https://github.com/Cadiocto/Haiku-GPU/commit/b786d3e9d03b1e70b426f8a3e10cfc459f4de00a)

## 2026-12-30 · RUN002 / CP37-D · TL18 · После запуска №140 · ручной запрос при занятом движке, AVP

[№140](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52597848681) на 65d8b822 выполняется без прерывания. Успешна отдельная программная проверка окна №26. Следующий объединённый запуск нужен для проверенного пути буфера окна и точного измерения вклада разных стадий в BCS0.

[База 65d8b822](https://github.com/Cadiocto/Haiku-GPU/commit/65d8b8223ba01181441ba1fa009fc130144ced66)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №139 · исправление проверки стека и единый запуск №140

База запуска №139 — 9672620c32ccd324dc07ef01263791b4109c3993. Текущий код разделяет обход верхних уровней PPGTT и листьев. Восстановлена повторная сверка прежних verify.txt. Уточнена проверка клиентских ELF, наличия пакета dav1d, приложения Screen и источников показаний. Обновлён тест VCS для нового признака отказа до LOAD. После завершения №139 запускается единая сборка с профилем desktop. Допуск аппаратного Iris, политики отдельных кодеков, фактическое исполнение и производительность на плате не установлены.

[База c8c86be5](https://github.com/Cadiocto/Haiku-GPU/commit/c8c86be5a0807c9bf36110288557dcd70373dc9f)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №140 · отказ RCS до LOAD и надёжность архива

№139 оставлена в процессе, её результаты недостаточны для аппаратной приёмки. Новая версия обрабатывает перенос строки syslog на 8136 байтах, задержку до 6 с и отказ до запуска движка. Повторять задание GPU для ожидания журнала запрещено.

[База 8274ed22](https://github.com/Cadiocto/Haiku-GPU/commit/8274ed22fe2d7e59cb8fd2d6203f84769462837f)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №140 · контроль пути FFmpeg и резерв AV1

№139 продолжает сборку исходников 9672620c. Изменения сохранены для следующего объединённого запуска. Репозиторий videolan/dav1d закреплён на 42b2b24fb8819f1ed3643aa9cf2a62f03868e3aa. Установка ограничена приватной библиотекой, в образ включены исходники и лицензия.

[База 9d8bd3d5](https://github.com/Cadiocto/Haiku-GPU/commit/9d8bd3d5db1a7239d836e374ca00373b0e4bb859)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Фиксированные пробы · возврат при холодном Legacy

Модель проверяет на одном открытом файле последовательный отказ RCS0 и VD0 до первого LOAD. Приложение различает legacy и cold_el, проверяет отсутствие отправки, возврат того же клиента и следующий BCS0. При потере подтверждения или несогласованности прекращает новые операции. После предыдущего checkpoint запущены обе полные регрессии run-bcs0-host-tests.sh и run-host-tests.sh. Сборку №139 не прерывать.

[База 53e50220](https://github.com/Cadiocto/Haiku-GPU/commit/53e5022009b98716f4ef71776acf4fa9c7bf45b9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Одна загрузка · измерения RCS и VD0

Для следующей сборки после №139. Использовать owner-13/review-suite.py из той же ревизии вместе с media/check-vd0-observation.py. Прочитана одна ротация syslog, повторный SID, потеря маршрута, чужой процесс или неполный STOP отклоняются. Два уже имеющихся отображения CTC_MODE и RPM_CONFIG0 позволяют сверить номинал с интервалами счётчика. Для источника override возвращается OVERRIDE_UNMAPPED, дополнительная область не отображается. Проверки без публикации прав. Документация в rcs/RCS-CLOCK-RU.md и media/VD0-OBSERVATION-RU.md.

[База 5e467818](https://github.com/Cadiocto/Haiku-GPU/commit/5e467818e4f0b71756257483d1c987809937260e)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Композитор · полноразмерный NV12 и P010

Изменения рассчитаны на следующую сборку после №139. В новом клиенте `--texture-software` и `--texture-iris` по 4 полноразмерных теста плюс 32 исходных. В аппаратном режиме теперь требуются 36 подтверждений RCS с двумя независимыми открытиями. Время в IRIS_TEXTURE_METRICS относится только к 32 малым кадрам. Отчёт и проверяющую программу брать из одной ревизии.

[База 13365b08](https://github.com/Cadiocto/Haiku-GPU/commit/13365b08e523d0be26ebc93f3e6fa28725d77183)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №13 · привязка ролей к модулю платформы и проверка архива

После 2477b9f7 продолжается [№139](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52586905442) без её отмены или дубля. В ближайшей общей сборке проверить слоты 4–6 нативного ELF и архив утилитой `python3 -B experiments/run002/research/tl18-coordination/owner-13/review-suite.py N150-Results.zip --build ПОЛНЫЙ_SHA`. Сохранить отчёт без автоматического аппаратного вердикта. Физических результатов новой версии пока нет.

[База 2477b9f7](https://github.com/Cadiocto/Haiku-GPU/commit/2477b9f7d9dc41a235938a2bf58fec5e74d093a1)

## 2026-12-29 · RUN002 / CP37-D · TL18 · После запуска №139 · сверка результатов

[№139](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52586905442) на 9672620c не прерывать. Исправления относятся к следующей объединённой ревизии. Для приёмки №139 HOLD до проверки и пересборки. Срок получения реального GPU-результата зависит от измерений на устройстве.

[База 9672620c](https://github.com/Cadiocto/Haiku-GPU/commit/9672620c32ccd324dc07ef01263791b4109c3993)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №139 · единое приложение на Live

Запрашивается единственная нативная сборка [desktop session] по окончании №138. В образ включаются семь MKV с полными CPU-эталонами, программа проверки, отдельная утилита метрик и создания ZIP, графический запуск. Ожидается N150-Results.zip. По готовности требуется сверка ISO и состава пакета. RC2 не устанавливать и не заменять.

[База 904eb20e](https://github.com/Cadiocto/Haiku-GPU/commit/904eb20e79f3dc5fb47c89ab754b8b7d7fb5fd01)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №138 · исправлен анализ стека, квитанции №139

На текущих исходниках прошёл live-inputs.py с -fstack-protector-strong -fcf-protection=full -fstack-clash-protection. Запуск №139 после интеграции общего приложения. В N150_VIDEO_FIRST можно выбрать первый профиль при повторной загрузке.

[База ec27fa89](https://github.com/Cadiocto/Haiku-GPU/commit/ec27fa89eac05d2884863cbd0570ee991bb3bbbf)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №139 · эталоны OpenGL и VIDEO

[№138](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52576358273) components SUCCESS, offline-bcs0 FAIL на Stage 1. В joined-objects проверка стека вернула conflicting stack states at drainFiles() 4024. ISO не создан. Идёт проверка причины, 139 ещё не запущена.

[База 0b571c25](https://github.com/Cadiocto/Haiku-GPU/commit/0b571c2515d2067ea18643a5289e6ce9c56c4890)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №139 · AV1 и обрыв кадра

Целевая сборка остаётся единой. №138 components SUCCESS, Live в работе. Добавлены проверки пользовательского пакета в существующий прогон Media Kit. Физические результаты №115 не расширены.

[База f6e3757c](https://github.com/Cadiocto/Haiku-GPU/commit/f6e3757c86353bf3852fa223110ca7c3f909b3e0)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · настоящий show_existing_frame и один буфер чтения на сессию

Проверены совместные исходники 13 и VIDEO 14. [№138](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52576358273) ещё выполняется на 5310e035 без VIDEO. Текущий коммит не стартует параллельную сборку. В следующем Live нужны тракт из 77452d34, буфер чтения и полная проверка обеих конфигураций. В каталоге tl18-coordination добавлен verify-live.py для сверки исходников, HPKG, RC2, двух загрузок и хеша распакованного ISO.

[База 77452d34](https://github.com/Cadiocto/Haiku-GPU/commit/77452d34de265ea718624cb13bd1451df87a53a7)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · принят VIDEO от №14 на системной базе №138

Смена исполнителя пользовательского видео с №12 на №14. Публикация и системная интеграция остаются у №13. Окончательный VIDEO.zip получен из Библиотеки владельца. Зафиксированы только его 13 путей и журналы. Проверенный черновик VIDEO-14 повторно не применялся. Не запускать вторую production-сборку параллельно №138. После её завершения объединить проверку показа старого кадра без нового декодирования и сделать общий Live. Аппаратные данные для независимых поставщиков по-прежнему отсутствуют.

[База 5310e035](https://github.com/Cadiocto/Haiku-GPU/commit/5310e035e3b4ac44c441c01dba1c59f5f1f5b33c)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · исправление после №137 и поставщики Iris и видео

Интегратор 13. Нужны результат компонентов, точный BUILD образа, ELF и состав HPKG, два протокола OVMF, Direct и SHA-256 ISO. VIDEO.zip не поступал, семь путей №12 оставлены без изменений. Для новых отчётов подготовлены [сборщик и проверка](experiments/run002/research/tl18-coordination/owner-13/README-RU.md). Решение о запуске остаётся за владельцем. Таблицы поставщиков собраны отдельно от загружаемого модуля рабочего стола. Они не добавляют роли по умолчанию. До независимых измерений VD0/STOP/MOCS3/PAT/AUX и эталонного вывода, изоляции RCS и назначения клиента внешний процесс по-прежнему должен получить отказ.

[База e7af5e24](https://github.com/Cadiocto/Haiku-GPU/commit/e7af5e24ab15ceaec36ff3b238cf52b2a291f5ed)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · Iris с полными буферами и окно №24

[№137](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52573662675) выполняется на 2efdd5a3, без новых правок. Затронут только стенд Iris, отдельный запуск CPU не запускает сборку образа. Дождаться результата, проверить client-context.txt, сверить экспорт программы.

[База 2efdd5a3](https://github.com/Cadiocto/Haiku-GPU/commit/2efdd5a35fb6f108151c78dfbb0862dc2c4af59c)

## 2026-12-29 · RUN002 / CP37-D · TL18 · Общий рабочий стол, повторные запросы Iris и файловая сессия VP9

Сверить фактический SHA и номер Actions по этому коммиту [desktop session], не дублировать. В Live нужны проверки HPKG, двух запусков и Direct. Новый NativeMediaGrant фиксирует подтверждённое разрешение с момента open. Внешние media_authority/v1 и iris_authority/v1 ещё требуют квалифицированных источников. Без них FFmpeg останавливается на open. Пользовательская часть №12 не включена, VIDEO.zip пока не передан. Сохранены TEAM-RU и семь его файлов.

[База 3fad6fa2](https://github.com/Cadiocto/Haiku-GPU/commit/3fad6fa2a09c77cd97fb35ea8a7d595a3dd22ab5)

## 2026-12-29 · RUN002 / CP37-D · TL18 · Передача №13 и контрольная программа Iris

Проверить CPU Iris на этом SHA. После проверки 65536 байт по двум трассам и эталону сохранить артефакт для дальнейшей квалификации. Сборка Live запускается отдельно после объединения изменений. Сохранены семь файлов и каталог тестов VIDEO за №12. Полученный RESCUE-13.zip проверен. Правки RCS, модели, рабочего стола и нативной сессии VCS пока в работе.

[База f17b99a6](https://github.com/Cadiocto/Haiku-GPU/commit/f17b99a6f16d4179f730e1f1d6276e7be7051d80)

## 2026-12-29 · RUN002 / CP37-D · TL18 · передача интеграции и проверка замечаний VIDEO

Продолжить с актуальной вершины. В коде уже есть CopyRegion и обновление изменённых строк. Сверить [№136](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52558325881) на cf885fd6, на момент проверки native-components успешен, offline-bcs0 выполнялся. Не дублировать запуски. До следующей объединённой сборки проверить восстановленные черновики Iris, завершить квалифицированный доступ к VCS и удержание опорных поверхностей. Работать независимо от ожидания VIDEO.zip, границы 12 сохранить. В TEAM-RU.md роль 11 наследует 13.

[Передача 11 → 13 и восстановленные исходники](experiments/run002/research/tl18-coordination/RESUME-13-RU.md) · [База кода](https://github.com/Cadiocto/Haiku-GPU/commit/e4704d04a197cfb457d442badb32afa6140ef7ab)

## 2026-12-29 · RUN002 / CP37-D · TL18 · Пакетная прокрутка и перемещение, границы VIDEO

№136 на cf885fd6 проходит Stage 4. Следом проверить состав HPKG, две загрузки и Direct. Для №137 в работе короткие диспетчеризации Iris, поставщики аппаратных разрешений и единая квалификация. Не ждать VIDEO.

Все семь путей VIDEO и tests/run002-tl18-video/ свободны для 12 на 76db8f83327c453116d12519558be420f28243dd. ХАЙКУ КОД 11 сохраняет незавершённый RCS отдельно, отвечает за систему, приёмку патча на актуальной базе, Actions и единый Live. Правила из research/tl18-coordination/TEAM-RU.md приняты. База [76db8f83](https://github.com/Cadiocto/Haiku-GPU/commit/76db8f83327c453116d12519558be420f28243dd).

## 2026-12-29 · RUN002 / CP37-D · TL18 · разделение работы над системой и видео

11 продолжает интеграцию и проверку iris_authority, media_authority и аппаратного завершения. Изменения GGTT v4 сохранить. 12 работает параллельно на собственном BASE_SHA с пользовательской частью декодера. Сначала H.264, параллельно HEVC, VP9, AV1. Если имеются незавершённые правки в выделенных файлах, 11 фиксирует занятые пути, а 12 начинает с независимых тестов. Перед приёмом VIDEO.zip сверить пути и SHA. Actions и общий Live ведёт 11.

[Зоны ответственности и передача VIDEO](experiments/run002/research/tl18-coordination/TEAM-RU.md) · [База решения](https://github.com/Cadiocto/Haiku-GPU/commit/1b0465385c2ca391f8d683e98d45bdd4eb056d9f)

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · единое правило GGTT v4 для десктопа, RCS и VCS

Сверить состав Live №136 и продолжить подготовку №137. Нужна проверка полномочий Iris и AVC, класса нагрузки и фактического аппаратного возврата.

Устранено требование нулевого исходного слова в окнах RCS0 и VCS0. Точные исходные значения сохраняются только в уже защищённой странице GGTT. Не допускаются активные, LM, stolen/GOP, BCS и запись 511. Условия VT-d и единственного владельца сохранены. База [abfb8ba7](https://github.com/Cadiocto/Haiku-GPU/commit/abfb8ba75535120a251fb0c1b48c553c1df26d94).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · меньше передаваемых данных в окне N150Player

№137. Проверить выдачу GGTT для RCS и VCS на непустой неактивной карте, проверить возможность квалификации в Live, завершить интеграцию серий Mesa.

Для полумасштабного вывода в 960×540 прямой путь из VAImage в две RG-текстуры уменьшает объём GL с 3 133 440 до 2 073 600 байт на кадр. Поддержаны NV12 и P010. Сохранены общий путь и резервная отрисовка. База [65c7077e](https://github.com/Cadiocto/Haiku-GPU/commit/65c7077e4f289892a9f916d5a8be1043700b1533).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · отложенный возврат файлов после последнего вызова devfs

Проверить нативный размер стека и первый объединённый Live. При неустранимой ошибке устройства ресурсы останутся удержанными до перезагрузки.

NativeRenderDriver.cpp учитывает закрытые файлы при отложенном возврате ресурсов. Сначала ограниченный повтор очистки, затем возврат при следующем открытии или выгрузке. Неопределённый результат устройства сохраняет ссылки и занимает одно из восьми мест. База [8d4824a6](https://github.com/Cadiocto/Haiku-GPU/commit/8d4824a631c304c94b05c9198f8547c840580a15).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · корректное прерывание открытия Iris и проверка состава №136

Завершить обработку единственного VFS free под нагрузкой, проверить встроенные Direct и обе гостевые загрузки. №136 не содержит изменений после cf885fd6.

При отзыве полномочий между проверками открытия очищается неопубликованная привязка. При отказе уже привязанного порта сериал больше не выдаётся. Проверка доступности видеосервиса в файле стала атомарной. Полномочия и передача роли остаются под sLock. База [7f316b7f](https://github.com/Cadiocto/Haiku-GPU/commit/7f316b7ff5973fe5c5a3a7d6946294b5098de6fc).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · Live-сервис, повторные клиенты Iris и порт видео

Проверить отказ при прерывании открытия, учёт занятых файлов при final free, политику media под блокировкой. Подтвердить нативные ELF и Live при следующей сборке. Нет аттестованных поставщиков iris_authority и media_authority.

Файловые обработчики Iris и media перенесены из отдельного REL в дерево desktop Live. Сохранены 120 байт ABI v7. Модуль media_port/v1 на 48 байт сверяет родительский сервис и удерживается на время файла. Политики внешних клиентов отдельно, без поставщика доступ к ускорению закрыт. Восемь чистых повторных открытий Iris на модели. База [7174dc6c](https://github.com/Cadiocto/Haiku-GPU/commit/7174dc6cb63701f12e13dff27cb4daf7ca8b1136).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Отдельный отчёт рабочего стола и пустой M2

Проверить интеграцию со сборщиком владельца, обе загрузки и ветвь на физической модели панели. Успешный захват и статус клонирования сами по себе не подтверждают исполнение приложения или скорость работы интерфейса.

Профиль cf885fd6 и следующих desktop запускает единственную проверочную заливку 64×32 при desktop_start. Для этого профиля в modules[] зарегистрирован gN150BootReport без start_once. Применять к нему ожидание четырёх операций M2 ошибочно. У №136 ещё старый отчёт. База [f02a788d](https://github.com/Cadiocto/Haiku-GPU/commit/f02a788d7d2434ea0898cdd9dedcac398415704f).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Оконный GLSL для NV12 и P010

После разгрузки стенда повторить 1080p60. Проверить новую программу внутри следующего образа, реальный RCS и VCS, время ожидания вывода и частоту пропусков.

В [№136](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52558325881) на cf885fd6 этапы 6 и 7 успешны, включая сборку EGL-клиента после исправления №135. Эта оптимизация подготовлена после фиксации №136. Физических результатов нет. База [4bd2fd3f](https://github.com/Cadiocto/Haiku-GPU/commit/4bd2fd3f821c4b242adcb8a2788f21703f68e82a).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Маршрут VP9/AV1 и подтверждённая трасса Iris №17

Принять №136 по всем стадиям. Включить порты Iris и VCS в следующий профиль с сохранением ABI v7. Разделить отчёты M2 и desktop, подтвердить реальный вывод до объявления кодеков.

[CPU Iris №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52557699131) на f2d838cf SUCCESS. Сверены 33/33 записей, архив 18160297172 SHA256 10353488c7bd664a43b2be68611be0f472fdb61e22aa07f8c775a75d49a5a4c5. [Объединённый №136](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52558325881) на cf885fd629e5c62f1627120dd35f82fc81490bf9 уже запущен, текущие изменения будут только в следующей сборке. База [cf885fd6](https://github.com/Cadiocto/Haiku-GPU/commit/cf885fd629e5c62f1627120dd35f82fc81490bf9).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Объединение после №135 и широкая прокрутка DrawingEngine

После сборки проверить DIRECT_LIVE_INPUT и DIRECT_LIVE_ROUTES, девять запусков в госте, обе загрузки, SHA распакованного ISO. До получения результатов присутствие библиотек не означает выполнение операций на N150.

Следующий единый запуск с Direct внутри Live, без установки отдельного HPKG. Применены 6cfaad40 и e7092d35, исправление EGL 7ac36867, контроль частных загрузчиков 28096118, повторы Iris b260a266, AVC/HEVC 6bf6ec6e. Аппаратные результаты №114 и №115 и RC2 сохранены. База [6bf6ec6e](https://github.com/Cadiocto/Haiku-GPU/commit/6bf6ec6e8c520067c42f6822b96497dfb6df5f2e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Частный транспорт AVC и HEVC от FFmpeg 6 до владельца VCS

В Live v7 нет поставщика media_authority/v1. Для частной таблицы требуются проверенные на физическом 46D4 семейства, завершение и вывод. Текущий барьер VCS составляет 2046 тегов. Для VP9/AV1 продолжить отдельную проверку поверхностей и состояния.

Ветка с интеграцией 6cfaad40 и e7092d35. NativeMediaAuthority, NativeMediaDesktop, NativeMediaPort, NativeRenderService, RenderMediaFile/Session, renku_iHD, staging, tests/run002-tl17, tl18 и media-file. RC2 и правила адресации не менялись. База [f2d838cf](https://github.com/Cadiocto/Haiku-GPU/commit/f2d838cff0f3020328cbfc2c59b741f74f909708).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Mesa XML и проверка 40 объектов повторной отправки

Сверить новые DRAW_SOURCE, IRIS_REPEAT_INPUTS и client-context в отдельной задаче Iris, затем сопоставить с исполнителем RCS. Снимки объектов не публикуются.

Исправление CPU №16. В research/tl18-iris изменены layout.py, capture.sh, client-capture.sh, snapshot.c. Добавлены test-primitive.py и repeat-inputs.py. Применяется только к эталонной задаче без устройства. База [9572f402](https://github.com/Cadiocto/Haiku-GPU/commit/9572f4027025952e8cc17cc3967574c20459a4d9).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct 1080p60 и серия коротких команд Iris №16

Повторить фиксацию с реальными 40 объектами и разделить XML по биту расширения. Сократить хвост задержки передачи видео, пока 60 fps не достигнуты.

[CPU №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52554561756) FAIL на выборе двух форм 3DPRIMITIVE в XML у байта 1324. Архив 18157903750 SHA256 568b46c16eda81ec131dd1bf4b1447306ce4c612744347d8bdb17c2fd272df4d. GPU не исполнялся. База [b260a266](https://github.com/Cadiocto/Haiku-GPU/commit/b260a266ba4e3966c793a356303b9c41f9e45fcf).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris в одном контексте и разбор двух отказов №135

Далее проверить короткую форму CPU Iris №16 по снимкам, повторить объединённый запуск с Direct и девятью гостевыми вызовами. Для настоящего RCS нужны владелец, физические таблицы и завершение на N150.

На 0df7807e [№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889) FAIL. Архив 18160295151 SHA256 25f404a4e7459a402e2b8882c8ce483519da3df8e8716d9bb3a55c0d93057fa4. Ошибка loader.py:183 помешала созданию native-iris/IRIS.sha256. Direct после успешной линковки остановлен именно на отсутствии этого файла. Исправление 7ac36867 уже в ветке. Live не запускался. RC2 не менялся. База [28096118](https://github.com/Cadiocto/Haiku-GPU/commit/28096118b38774f564078d718745294fa7704b91).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct · запуск двух проверок нативных загрузчиков из гостя

Проверить нативные ELF через verify-direct.py --require-loaders, метки DIRECT_LIVE_INPUT и DIRECT_LIVE_ROUTES, девять запусков и DIRECT_LOADERS=PASS в госте. Не устанавливать второй Direct HPKG.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1. Кросс-сборка libdrm, EGL и Iris успешна. Ошибка клиентского шага учитывается отдельно. Новые проверки предназначены для следующего объединённого образа. База [358dd751](https://github.com/Cadiocto/Haiku-GPU/commit/358dd7513632bc6988a82b5f9206f398d3413374).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Рабочий стол · переход к композиции после ручного поворота

Проверить нативный профиль на полной сборке app_server. Начальная проба требует временных 9216000 байт сверх памяти клиента. Поэтому поздний режим отделён от базового. Переход не должен менять выбор пользователя или глобальную настройку.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889) ещё собирает независимые компоненты. В него не входят поздний поворот и исправление теста клиента. RC2 и сохранённый поворот остаются без изменений. База [7ac36867](https://github.com/Cadiocto/Haiku-GPU/commit/7ac3686757ba49499b6b771d570c6675375074d5).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №135 · проверка третьего вызова iris-client

Дождаться всех журналов №135 и проверить точную причину в iris.log. Продолжить со следующими ошибками кросс-сборки до запуска следующего общего профиля.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889/job/162595845464), попытка 1, 0df7807e. Шаг 7 сообщил об ошибке, независимые шаги не прерывались. Конкурирующего запуска нет. База [a99b5f9a](https://github.com/Cadiocto/Haiku-GPU/commit/a99b5f9a4ae41861f76dbd80866cf2f7882eebf1).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · проверка устройства, времени и изоляции получателя

Сопоставить результаты с источниками целевого владельца. Подтверждение изоляции обязательно извне. Не заменять статистику сбросов счётчиком фаз BCS. Без данных владельца такой допуск не открывается.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, 0df7807e. Шаг 7 остановлен, остальные проверки компонентов продолжаются. Локально воспроизведено устаревшее ожидание двух запусков в loader.py. Исправление проверяется отдельно. База [0d36afbf](https://github.com/Cadiocto/Haiku-GPU/commit/0d36afbf709041c88ddacaf86c1449e23f44d2d1).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VP9 и AV1 · чтение последнего завершённого слота VCS

Подключить к общему владельцу, проверить независимые отчёты VCS по каждому профилю, сброс и обычные файлы. Нативные QUERY и LIMITS не расширены. Нужна проверка VD0, журналов ошибок, вероятностей и CDF после фактического исполнения.

После старта [№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, 0df7807e. Этот код в его ISO отсутствует. Очередь и преобразование работают на RAM с заполнением поверхности Tile Y эталоном CPU. Проверка не подтверждает аппаратное декодирование. База [6ed3c3fe](https://github.com/Cadiocto/Haiku-GPU/commit/6ed3c3fe28939370cb33e330adf26043dc55b2fa).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · первые кадры и повторные запросы из исходника клиента

Сверить последовательность после второго задания, набор BO, VA, права, состояния, зависимость от предыдущих результатов и запись завершения. Открывать следующие слоты только для проверенных переходов. Для аппаратного клиента необходима трасса с целевой системы.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, остаётся единственной нативной сборкой. Отдельная проверка исходников Mesa на CPU не меняет Live и не предоставляет допуск RCS. База [4dcb5ef1](https://github.com/Cadiocto/Haiku-GPU/commit/4dcb5ef1a7cc2c14db472a8b956c0e91fedf6a1d).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · привязка поставщика очереди к открытию и закрытию файла

В Live провайдер не включён. Для включения нужны подтверждённые характеристики устройства, изоляция, программа из целевой сборки и проверенный владелец. Исполнитель ограничен двумя начальными заданиями. При незавершённом закрытии unbindPanelOwner удерживает панель без повторной попытки.

После старта [№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, 0df7807e089ae18cfc72564ce01712900f735674. Данный блок ещё не входит в эту сборку. [Окна №22](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812933) прошли, [архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812933/artifacts/18157671740) SHA-256 f4f45980145a4c54e5fc62afa73f99d0ee46f40e765f0cace0eb26f4ae4ba196, проверены 7+14 сумм, 112 кадров и 224 поворота на CPU. База [0df7807e](https://github.com/Cadiocto/Haiku-GPU/commit/0df7807e089ae18cfc72564ce01712900f735674).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Общий профиль Live · композиция с проверкой пикселей перед включением

Проверить нативный app_server и его копию внутри HPKG по COMPOSITOR_ELF, Direct по DIRECT_LIVE_INPUT и DIRECT_LIVE_ROUTES. Сверить SHA-256, пути, обе загрузки и семь запусков клиента. Не устанавливать второй Direct HPKG. Автоматический выбор композиции требует поворота 90° или 270° до Desktop::Init. Для позднего поворота продолжается отдельная работа.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) и [Iris №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936) завершены успешно. Запрошена одна новая нативная сборка. Работа на физическом 46D4 не подтверждена. RC2, безопасный режим, сохранённый выбор пользователя и поворот не изменены. База [bbe7612f](https://github.com/Cadiocto/Haiku-GPU/commit/bbe7612fe90462e1e53e2da671cac49792880a19).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Mesa Haiku · подключён EGLImage и добавлен седьмой тест гостя

В общем Live проверить одну строку с 6534 байтами и 8 изображениями, код 0 и фактическую работу нового пути в Haiku softpipe. Не засчитывать это как аппаратную композицию, RCS или общий буфер VCS.

[Iris №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936), попытка 1, 21cd8d16eb040dd0e3a62752669c3d3b07ec7450, [архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936/artifacts/18156352907) SHA-256 326a73503868fb58fb816d1f262626730d8801ad6c0b6f9a7c74503a78f35329. Все 19 записей проверены. Отдельная проверка API на CPU прошла, нативная линковка и запуск новых методов ещё впереди. База [726b67ff](https://github.com/Cadiocto/Haiku-GPU/commit/726b67ff995404ab08d6498d9f8a061dce4a935c).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №134 · обе загрузки QEMU прошли, образ сверен

Следующий единый Live включает Direct из 6cfaad40 и изменения после №134. Проверить DIRECT_LIVE_INPUT и DIRECT_LIVE_ROUTES, наличие одного комплекта Direct и точную привязку библиотек в образе. Новый клиент EGLImage подготовлен отдельно. Сохранить RC2, поворот и запрет автоматической установки.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470), попытка 1, исходники 1b47c9406b11940ab64c69883e980210b35fa1f4, дерево e0cc2a562703563382eb87f11e3481e0100cb722, RenkuOS 1bc93cc8. [Архив ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/artifacts/18156603846), SHA-256 образа `da7ce5e3e5e289b8cf39761037d845e96b24cd32c0b133be49bdbce1cf318685`, 323813376 байт. Аппаратное испытание не проводилось. RC2 не менялся. База [e24181f4](https://github.com/Cadiocto/Haiku-GPU/commit/e24181f4a156da562f3aae8b3b4142e2381f7429).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Клиент Iris · обмен плоскостями Y и UV через EGLImage

Встроить проверенные методы в частную сборку Mesa. Проверить результат на нативном клиенте и исключить выдачу программного адаптера за Iris.

Проверка с CPU-загрузкой и чтением. Устройство, передача через VCS, scanout и аппаратное исполнение RCS не подтверждены. Старый Direct №134 повторно проверен на 68 входах и эталонной базе №132. База [413cdd90](https://github.com/Cadiocto/Haiku-GPU/commit/413cdd90aceff7a74898e18362424eef0430c779).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct · время показа и непрерывный повтор AVC

Остаются задержки после чтения и при высокой загрузке. Сравнить время и объёмы копий при выводе в BView с этими показателями, сохранить статистику пропусков.

Закрытая группа кадров AVC, программный эталон, модель VLD, llvmpipe и PCM в файл. Нативный вывод, звук и декодирование не измерялись. [Iris №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936) проверяет API EGL на CPU отдельно от [№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470). База [21cd8d16](https://github.com/Cadiocto/Haiku-GPU/commit/21cd8d16eb040dd0e3a62752669c3d3b07ec7450).

## 2026-12-29 · RUN002 / CP37-D · TL18 · EGLImage из GL_TEXTURE_2D на одном экране Gallium

Проверить сборку методов с заголовками Mesa 236dab66 на GitHub, затем встроить в закрытый EGL Haiku и проверить клиент с двумя контекстами.

Изолированная проверка API на CPU. Этап 4 Live №134 продолжается. RC2 и поворот без изменений. База [60a9302e](https://github.com/Cadiocto/Haiku-GPU/commit/60a9302e3e24bb6e1bbe8488b5e8051172b82da3).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Видеотекстуры и повторные выдачи EGLImage

Подключить создание и импорт двухмерных текстур в частной Mesa для Haiku. Проверить два независимых контекста, время жизни и отказ для недопустимых уровней. Импорт буфера от декодера без копий не подтверждён.

На общем дереве с 6cfaad40 и e7092d35 объединены правки N150VideoSession, direct-worker и video.cpp. В поддерживающем контексте доступно повторное использование пар EGLImage. Путь VAImage сохраняется, учитываются обе передачи даже при последующей ошибке. У №134 интерфейса создания изображений в Haiku EGL ещё нет. База [d8d6b2fd](https://github.com/Cadiocto/Haiku-GPU/commit/d8d6b2fdbc8c2b16818b6a28c0739a68be7d9125).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Видимые участки BView и смешанная композиция окон

Сохранены изменения тимлида 6cfaad40 и e7092d35. После объединения повторены проверка загрузчика с архивом №134 и прежним ISO №132, проверка клиента Iris, ASan/UBSan --visible, обычный клиент и BRegion. Встроенный Direct ожидается в следующей сборке после №134.

desktop-visible.patch встраивает передачу до 16 участков непрозрачной заливки одним запросом. Композитор проверяет покрытие повреждения, не публикует неполную сцену и оставляет CPU только неподтверждённую часть. RC2, поворот и штатная настройка рабочего стола сохранены. База [e7092d35](https://github.com/Cadiocto/Haiku-GPU/commit/e7092d35bd8dea0d68939abe007296b501436a03).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Повторная проверка архивов №133 и №134

Исполнителю синхронизировать текущий HEAD вместе с [6cfaad40](https://github.com/Cadiocto/Haiku-GPU/commit/6cfaad409ee355af5cba71f6d24d103cf499a6e6). Продолжать разработку владельцев BCS/RCS/VCS и композиции параллельно с №134. По готовности проверить ISO №134 и повторить replay-direct134.sh с этим ISO. Затем один новый `[desktop session]` с текущей веткой. Проверить встроенный N150Player по DIRECT_LIVE_INPUT и DIRECT_LIVE_ROUTES. Не запускать вторую production-сборку одновременно с №134.

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct в desktop Live, HEVC I/P, окно и Iris

Исполнителю TL18 синхронизировать ветку перед следующей отправкой. Дождаться результата уже выполняющейся [№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) на 1b47c940 и изучить ошибки. Следующий единый запуск с маркером `[desktop session]` должен включать эти изменения. Сверить DIRECT_LIVE_INPUT и DIRECT_LIVE_ROUTES, установленные пути, обе загрузки и SHA ISO. Не устанавливать второй Direct HPKG поверх встроенных файлов.

Параллельно довести подключение реальных владельцев к рабочему столу, Iris и VCS, доказать результат работы каждого движка, сохранить VT-d, RC2 и оба поворота. Кандидат не принят на физический запуск. [Протокол и команды](experiments/run002/evidence/TL18-DIRECT-LIVE/validation.md).

База [1398fa52](https://github.com/Cadiocto/Haiku-GPU/commit/1398fa52c04d04c402012adbf4526debca59d377).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №134 собрал нативные компоненты и пакет Direct

Дождаться результата загрузок Live. При успехе повторить проверку зависимостей Direct на ISO №134, затем проверить манифесты, два отчёта, EFI, HPKG и SHA-256 образа. Параллельного запуска нет.

[Задание 162559699376](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/job/162559699376) успешно на попытке 1, SHA 1b47c9406b11940ab64c69883e980210b35fa1f4, дерево e0cc2a562703563382eb87f11e3481e0100cb722. [Архив 18155720626](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/artifacts/18155720626), SHA-256 b1d7d2a3b110fc5e70963f7456f07fb26c79f7dc01cb722b87444846e139513f. [Live](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/job/162576017666) выполняется. База [26a16818](https://github.com/Cadiocto/Haiku-GPU/commit/26a168185980a9c2f0a0e8a47fffbdcfd2de8ed2).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Завершение Iris без пользовательского ожидания

Для нативного соединения издателю нужен выделенный экземпляр generic/dpc/v1, измеренная конфигурация устройства и разрешённый файл. На N150 предстоит проверить планировщик, выдачу, пиксели и возврат. RC2 и поворот не затронуты.

В частном профиле NativeRcsIrisPort ставит обработчик в отдельную очередь до выдачи работы. При отказе очереди выполнение не начинается. Между опросами блокировка экрана свободна. Завершение для файла выдаётся один раз. В обычной Live-сборке провайдер не зарегистрирован. База [f3e8a16c](https://github.com/Cadiocto/Haiku-GPU/commit/f3e8a16c1a339baccddc24e2b2a732143a14fd0e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct без чтения отброшенных кадров

Измерить серии пропусков и p99 в длительном воспроизведении без инструментирования, отдельно проверить паузу, seek, конец и переоткрытие на 46D4. Синхронизацию с реальным аудиовыходом ещё предстоит измерить.

N150DirectDisplay, Worker и Slot пропускают чтение и загрузку в GL для кадров, отброшенных после WAIT. Следующий кадр готовится заранее в пределах одного периода, максимум 50 мс. Срок показа сохраняется. RC2 и поворот не затрагиваются. База [69dd3891](https://github.com/Cadiocto/Haiku-GPU/commit/69dd389131d09085c5d4e380b159237b265b231d).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Цвет SDR и размеры кадра в Media Kit и N150Player

Повторить измерение времени кадра на целевой системе. Нужна проверка GL на Iris, вывода на панель и реальных данных NV12 и P010 от VCS.

Run002VideoConvert, Run002YuvDisplay, N150VaTransfer и AvPlaneUpload учитывают полный и ограниченный диапазоны BT.601 и BT.709. Добавлены обработка краёв и поддержка 854×480. Поля crop, ещё не применённые в Media Kit, остаются на штатном пути. Поворот и RC2 сохранены. База [90bf0b84](https://github.com/Cadiocto/Haiku-GPU/commit/90bf0b846dc346301517e1063a820503710d65fb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Сериализация Iris и поток кадров

Проверить нативную сборку частного объекта и поведение владельца, когда пользовательский процесс не ожидает завершения. Прогнать целевой клиент в Haiku только при доступном устройстве и сверить реальные RCS с эталоном.

Частный профиль N150_DESKTOP_IRIS_PORT разделяет резервирование памяти до запуска рабочего стола и разрешение конкретного файла после получения поколения. До привязки нет доступа. Ожидание файла уступает блокировку рабочего стола между проверками. RC2, поворот и состав установленной системы сохранены. База [719dd916](https://github.com/Cadiocto/Haiku-GPU/commit/719dd9161807d19c44d68eefb222891eff327963).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Занятый движок и продолжение 2D после паузы

Синхронизировать callbacks Iris и рабочий стол. Между проверками ожидающего задания отпускать блокировку рабочего стола. Подтвердить повторные кадры на настоящей панели.

Для валидного REGIONS при подтверждённой паузе BCS владелец возвращает DEFERRED до обмена данными. Клиент проверяет весь ответ, оставляет текущую область CPU и на следующем кадре заново читает источник. Номер задания не расходуется. Потеря ответа или расхождение прерывает поток. Формат структуры 592 байта, RC2 и поворот сохранены. База [7a049e4d](https://github.com/Cadiocto/Haiku-GPU/commit/7a049e4d30fe0793cd7a74c9d5c62fc1512ce2e4).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Фрагменты окон и время подготовки слоя

Добавить однозначный ответ до отправки BLT для занятого владельца, проверить пропуск без остановки потока и потерю ответа. Повторить измерения на реальном app_server. Снижение p99 на устройстве не установлено.

N150FrameClient за один проход подготавливает разрозненные непрозрачные COPY при совпадающих координатах чистых буферов. Сверяются все 9216000 байт. Ограничение N150_LAYER_ADMISSION_US оставлено выключенным по умолчанию. RC2 и оба поворота сохранены. База [d492ea60](https://github.com/Cadiocto/Haiku-GPU/commit/d492ea60cf9565a732261b01ac9c1a93b1f3089a).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct и непрерывность воспроизведения после задержки

Отдельно измерить обычную сборку проигрывателя без санитайзеров, очереди звука и показа при 24 и 30 кадрах в секунду и длительную нагрузку. На устройстве нужна независимая проверка звукового выхода и кадров панели.

В N150DirectSlot и direct-video.patch исправлен переход с кадра 12 к 19 после задержки на 320 мс. Разрешено догонять поток при точном числе пропущенных кадров от 1 до 15. Предварительные кадры не публикуются. Правила перемотки и штатный CPU-путь сохранены. База [0ea0a85e](https://github.com/Cadiocto/Haiku-GPU/commit/0ea0a85ebe6116912ffb0cc06bb03c4273adf328).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Сверка таблиц AV1 и статуса Gen12

Проверить аппаратный статус и вывод AV1 по документации конкретного поколения, отдельно сопоставить контрольные кадры FFmpeg с поверхностями декодера. Не засчитывать повтор одного чтения как доказательство правильности пикселей.

В Intel media-driver 24.4.4 метод ReadAvpStatus для Gen12_Base оставлен заглушкой. Общий код использует 0x2b08, однако маска и смысл нулевого результата для 46D4 не доказаны. Опрос этого регистра оставлен в модели. В обычной сборке AV1 отклоняется до записи контекста. RC2, поворот и публичные возможности сохранены. База [bd780880](https://github.com/Cadiocto/Haiku-GPU/commit/bd78088013025f89c6f32ea86e2969aaf12f6d63).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Владелец Iris и возврат управления рабочему столу

До подключения к сервису синхронизировать обратные вызовы файла с блокировкой владельца. Проверить конкуренцию с кадрами 2D и отказ до выдачи работы. Публичный rcs ещё отключён.

NativeRcsIrisPeer связывает две последовательные выдачи NativeRcsIrisSession с CandidateEngineOwner, паузой BCS, выдачей страниц и возвратом RCS. Сборка №134 на 1b47c940 ещё выполняется и не содержит этот код. RC2 и поворот сохранены. База [4f6f2b16](https://github.com/Cadiocto/Haiku-GPU/commit/4f6f2b167208b339f59cca5630fe2d984c98f870).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Очередь VCS для VP9 и AV1

Проверить смысл статуса AVP и записей CDF, затем связать очередь с частным транспортом. На 46D4 отдельно нужна сверка NV12 и P010 с эталоном.

Изолированная очередь формирует пакет HCP или AVP и проверяет его до отправки. Статус VCS, видимость памяти и пиксели на 46D4 пока не подтверждены. Публичные маски, RC2 и поворот сохранены. Сборка №134 выполняется на 1b47c940 без этих правок. База [dfb34ff0](https://github.com/Cadiocto/Haiku-GPU/commit/dfb34ff0573b77f9a7308158b53025db3823fb54).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №134 запущен · сверка компонентов HCP

Проверить нативные компоненты №134, профиль peer/v3, изолированный объект и упаковку. Запущены полные локальные наборы host и BCS0 на том же SHA. Отдельно дорабатывается выдача RCS0 через CandidateEngineOwner.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) и [окна №21](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351447), attempt 1, SHA 1b47c9406b11940ab64c69883e980210b35fa1f4, tree e0cc2a562703563382eb87f11e3481e0100cb722. Новый исходный код после завершения №133. Не дублировать. База [1b47c940](https://github.com/Cadiocto/Haiku-GPU/commit/1b47c9406b11940ab64c69883e980210b35fa1f4).

## 2026-12-29 · RUN002 / CP37-D · TL18 · HEVC Main/Main10 от FFmpeg до закрытой очереди

Проверить импорты и экспорты в новых нативных libva, libavutil и renku_iHD. Затем сверить desktop, отдельный объект владельцев и HPKG. Для Live остаётся штатный v7 без автоматического запуска. Аппаратный статус, контроль пикселей и плавность на 46D4 не приняты.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) завершён с ошибкой упаковки и не повторялся. [Оконный №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325626) SUCCESS. Новая нативная проверка объединяет исправление упаковщика, peer/v3, изолированный объект владельцев, изменения 2D и частный HEVC. База [041bdaf9](https://github.com/Cadiocto/Haiku-GPU/commit/041bdaf993021a8bce93d95f22459112fea99c19).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №133 · исправлена среда упаковки Direct

Проверить нативный package create и содержимое HPKG на следующем запуске. Сохранены полноценное добавление файлов и проверка лицензий. Режим создания пустого build-пакета не применяется. Последний успешный Live остаётся №132.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) attempt 1, SHA 1e28e9525d37d0c0ed6231e871a2c7baeccd8743, tree 72f691ab4994ce406371231c9d5536a5d052ef0d. Job 162535554067 FAIL, live 162555757010 skipped. [Архив 18150759261](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493/artifacts/18150759261) SHA-256 761a4f47e6cdeb8731b792379f00272d6ec966a8ba89a57c244b133e30770e48 перепроверен. ISO №133 нет. База [9d247d62](https://github.com/Cadiocto/Haiku-GPU/commit/9d247d625dfcea4d359fc6f6530128a074ee58f5).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · отдельное владение при очистке последнего файла

Связать выдачу и возврат с CandidateEngineOwner, в том числе при отказе до отправки и потере владения. Не открывать обработчик для неподтверждённой программы или произвольного клиента.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) продолжает проверку отдельной программы Direct после нативного рабочего стола. Поддержка peer/v3 и эти изменения появятся только в следующей сборке. База [f04dbc31](https://github.com/Cadiocto/Haiku-GPU/commit/f04dbc3168f2eb452b4c1e9a9920ea592aabdb8e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Повторная выдача RCS0 · peer/v3

Довести связку с NativeRcsIrisSession. Перед очисткой VM потребуется заново получить исключительное владение страницами. Переход на peer/v3 требует проверки двух ELF в новой нативной сборке.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) использует peer/v2, его проверять инструментами из исходного коммита. Ветка теперь требует согласованную пару модулей peer/v3. Сервис v7, установка RC2 и геометрия экрана не менялись. База [3a490fa7](https://github.com/Cadiocto/Haiku-GPU/commit/3a490fa7107fdd11aabca2418c8e8b8dfc238994).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Адреса поверхностей VP9 и AV1 · выдача владельца

Собрать полный пакет кадра и проверить передачу состояния вероятностей и CDF между завершёнными кадрами. Проверить аппаратный статус и пиксели. Текущий пул рассчитан на девять поверхностей 1920×1088, девять UHD не помещаются.

Проверено на хосте. Передача команды LOAD выключена, STOP и MOCS3 проверены моделью. Публичная маска осталась прежней. В [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) этих изменений ещё нет. База [2ca3f9ad](https://github.com/Cadiocto/Haiku-GPU/commit/2ca3f9ad7d928b396de0d3c85108206e8783c491).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Отдельная компиляция владельцев и полный контрольный ввод Iris

Проверить сборку n150_private_controls.o на следующем нативном запуске после №133. До активации остаются подтверждение повторных выдач RCS, политика доступа и вывод на устройстве.

[Iris №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52537621842) attempt 1 SUCCESS, SHA 0ac3e1c1a7e4b14817f7973984f635b3bdf32ae1 tree 0fb5720232eab53986e203968d2fa2ab6a41eff3. [Архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52537621842/artifacts/18150119793) SHA-256 f89734a32d6a30be6c1b6b5909a2e8c91ac95721ecf1b68cc54a0fa661c592d2, проверено 18/18. Это CPU no-op без RCS0. База [5360c645](https://github.com/Cadiocto/Haiku-GPU/commit/5360c645c9c04838a2ef5c886c251ed14454e389).

## 2026-12-29 · RUN002 / CP37-D · TL18 · app_server · перекрытия и стоимость небольших изменений

Исследовать регрессии p99 на плотной заливке и отдельных запусках сдвигов. Сопоставить удержание блокировки с реальным ожиданием других потоков, затем проверить совмещённую нагрузку видео и окон на N150.

Сравнение с 1e28e952 на Linux, два порядка AB/BA и два ядра виртуального хоста. [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) собирается на прежнем коде. Перенос результатов на частоту панели пока невозможен. База [544794e7](https://github.com/Cadiocto/Haiku-GPU/commit/544794e76b64f7750a8d5cf91deeed359fc5e4cf).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Личный видеоканал AVC IP и HEVC HCP

Следующий шаг — отдельно проверить компиляцию закрытого варианта в SDK Haiku и связать маску 32 с частным libva. Нужны проверенная политика выдачи, ограничение времени остановки соседних очередей и независимый контроль аппаратного выхода.

Штатный render_service/v7 без регистрации, active_codecs=0. Вариант N150_DESKTOP_MEDIA_FILE имеет отдельный внутренний интерфейс media_file/v1. В [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) этих изменений ещё нет. База [0ac3e1c1](https://github.com/Cadiocto/Haiku-GPU/commit/0ac3e1c1a7e4b14817f7973984f635b3bdf32ae1).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Mesa Core · два полных набора входов

Сверить источник, 26 начальных объектов, обе последовательности завершения и очистку каталога. При расхождении изучить первое несовпадение. Аппаратная регистрация остаётся выключенной.

Только research/tl18-iris и журналы. Параллельный [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) продолжает собственную нативную сборку. Новая проверка работает на процессоре без устройства. База [22b5c604](https://github.com/Cadiocto/Haiku-GPU/commit/22b5c604b0367aab491c22b51d5547ae5cd4d01f).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · полное начальное содержимое GEM

Следующим изменением добавить изолированный сбор входов в no-op Mesa для сравнения с модельными шаблонами. Пользовательские возможности и регистрация не изменены.

Оба локальных набора run-host-tests.sh и run-bcs0-host-tests.sh на 1e28e952 завершились с кодом 0. [Нативный №133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) проверяется отдельно. Новые правки пока в тестах. База [c4584793](https://github.com/Cadiocto/Haiku-GPU/commit/c458479382e11753cb0a6da4f0ff16c3745670e8).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · от EXECBUFFER2 до подтверждения возврата окна

Сравнить исходные writable-объекты реальной Mesa с тестовым начальным состоянием. Для подключения нужны закреплённый эталон на Haiku, проверка топологии и изоляции на устройстве, расписание обслуживания и повторное предоставление RCS через реального владельца. Служба остаётся закрытой для произвольных команд.

[Iris №13](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52535439860) attempt 1 SUCCESS, 957bb405e91435a2e2338aa31391387610776f29, tree c8c51061fe0d473d175009acbda42e079f79a035. [Архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52535439860/artifacts/18150138031) SHA-256 0e35281476a9ff1c6b8aeaeba283341cb067a583be3314f5743e767cdf1b11b2, повторно сверены 18/18. Linux, no-op, GPU=NOT_RUN. №133 строится из более раннего 1e28e952. База [1da2d314](https://github.com/Cadiocto/Haiku-GPU/commit/1da2d3145147e0027c2b633a7fb6d2c032a5b1a3).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VP9 и AV1 · очередность тайлов и опорных кадров

Привязать PIPE_BUF_ADDR_STATE, MV, сегменты, CDF и линейные буферы к проверенным страницам владельца, проверить MOCS3, статус устройства и результат пикселей. Маски и ABI не расширены.

Статус VCS=NOT_RUN, обратное обновление энтропии моделируется. Частный код ещё не подключён к выдаче задач устройству. Нативный [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) запущен раньше этой группы. База [c60ce9aa](https://github.com/Cadiocto/Haiku-GPU/commit/c60ce9aaa8ba0d486446bd2ea5f0acbc6655e6bd).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Проверка второго старта до запуска проб

Проверить нативные ELF peer/v2 из №133, сопоставить отчёты обеих загрузок. Локальная пересборка FFmpeg 6.1.5 с Direct, отдельным renku-ip и семью профилями на исходниках №133 прошла. Применён имитатор подтверждений, VCS не запускался.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) и [Iris №13](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52535439860), попытки 1, ещё выполняются. Эти изменения идут после их исходников. Профиль рабочего образа, RC2 и host-валидатор без изменений. База [957bb405](https://github.com/Cadiocto/Haiku-GPU/commit/957bb405e91435a2e2338aa31391387610776f29).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris с двумя независимыми компиляциями Core

Проверить context.txt в новом архиве, оба исходных набора и отсутствие сырого кода в артефакте. При ошибке зафиксировать первое расхождение. Дальше соединить выбор клиента с последовательными выдачами и возвратом.

[Live №133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) attempt 1, 1e28e9525d37d0c0ed6231e871a2c7baeccd8743, дерево 72f691ab4994ce406371231c9d5536a5d052ef0d. [Модель окна №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325626) идёт отдельно. База [ac87b070](https://github.com/Cadiocto/Haiku-GPU/commit/ac87b07049939f4211aa1c5f2149645d897aa2bb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Импорт полных снимков Mesa в RAM-стенд

Подключить два разных процесса компиляции Mesa в изолированной проверке CPU. Сравнить пять хешей и эталон программы, не переносить из временного каталога команды и шейдер. Параллельная нативная сборка уже идёт.

[Live №133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) attempt 1, 1e28e9525d37d0c0ed6231e871a2c7baeccd8743, дерево 72f691ab4994ce406371231c9d5536a5d052ef0d. [Модель окна №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325626) идёт отдельно. База [1e28e952](https://github.com/Cadiocto/Haiku-GPU/commit/1e28e9525d37d0c0ed6231e871a2c7baeccd8743).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris в окне NativeRcsDesktop и объединённая нативная проверка

Единственная новая сборка desktop session после завершения №132 объединяет peer/v2, Direct, HEVC, полосы кадра и управляющую пару Iris. Проверить первый сбой или изъять и проверить все артефакты. Далее требуются реальная регистрация владельца и независимый эталон программы из целевой сборки.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f80. [ZIP 18149177710](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149177710) SHA-256 b51790068f3355dc1e2ca3430f471eaed6d81bdeb0a60583def0ce7d68a5bb0f. Распакованный ISO 323 813 376 байт, SHA-256 861896170ad614e00903f1c1509cda55dbb58b929801ea22cae757b18e8d7cd5. База [bf3cde0e](https://github.com/Cadiocto/Haiku-GPU/commit/bf3cde0edf97958776560f9b6d230bc07680e261).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Явный режим I/P для частного N150Player

Для следующей сборки проверить цель с 53 импортами, частный FFmpeg и новый конструктор IP. В №132 активен обычный путь Media Kit и частный пакет этого коммита ещё отсутствует. Физических результатов нет.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f80. [ZIP 18149177710](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149177710) SHA-256 b51790068f3355dc1e2ca3430f471eaed6d81bdeb0a60583def0ce7d68a5bb0f. Распакованный ISO 323 813 376 байт, SHA-256 861896170ad614e00903f1c1509cda55dbb58b929801ea22cae757b18e8d7cd5. База [575e780c](https://github.com/Cadiocto/Haiku-GPU/commit/575e780c2c4750b4acef5bc1ce218ac1df233630).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Две загрузки №132 и проверка пропуска строк после внешних правок

Проверить сам загруженный [образ №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149177710), затем собрать новую объединённую редакцию с peer/v2, Direct, Iris и изменениями 2D. В №132 эти последние изменения не включены.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) SUCCESS, attempt 1, 09d01f803e53f2d320b766a0626863e031137cce. [Журналы 18149109787](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149109787) SHA-256 21be1bc12d86498ce0c066c835c2b3cc67ade500118d6309125a7560fc248f52. База [66cab730](https://github.com/Cadiocto/Haiku-GPU/commit/66cab730379567412af145e528ef63ab1fc5693a).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Общий бюджет AVC и HCP и повторная выдача VCS

Собирать обе стороны peer/v2 вместе. Установка реальных обработчиков и кодеки пока не объявлены. Дальше проверить текущий нативный комплект, соединить рабочие очереди и разрешение сессии, получить независимый вывод кадров. Старый клиент пробы остаётся одноразовым.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 прошёл этап 5 на 09d01f80. В том составе peer/v1, этот коммит переводит внутренний контракт на peer/v2. RC2 и поворот не затрагиваются. База [2dde6ee6](https://github.com/Cadiocto/Haiku-GPU/commit/2dde6ee66e5a3e268e2532510477a09e9dbb3f87).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Пара Iris через RcsExeclist и возврат после STOP

Следующий шаг подключает к очереди реальные захват и возврат 18 записей NativeRcsDesktop вместо тестового поставщика страниц. Нужны привязка процесса, прошедшая квалификацию программа и аппаратный сеанс. Общий провайдер не зарегистрирован.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 прошёл CP37-D, этап 4 идёт на 09d01f80. Этот код не входит в №132. База [abb8d395](https://github.com/Cadiocto/Haiku-GPU/commit/abb8d3951dabc501e541ced73f824afe83424b43).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Пропуск неизменённых строк после двух повторов

Найти причину регрессии при полной замене 540 строк. Проверить чередование полных и частичных обновлений, смену сессии, поворот и неуспешный возврат. Отдельно проверить передачу Iris через RcsExeclist.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 собирает 09d01f80. Полный bash experiments/run002/run-bcs0-host-tests.sh на fdb56d63 завершён с CP37D_BCS0_HOST_QUALIFICATION=PASS. Новые строки проверены отдельно. База [435358a1](https://github.com/Cadiocto/Haiku-GPU/commit/435358a1d79c9ab45d0d5df2bb6bffaa08503378).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Частный Media Kit для приложения Direct

На следующем нативном запуске проверить новую сборку, package create, отдельный renku_n150_direct-0.1.0-1-x86_64.hpkg и реальный выбор модуля приложением. В №132 этого пакета ещё нет. Режим renku-ip не выбирается автоматически.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f803e53f2d320b766a0626863e031137cce, дерево 88df8197ab4c27c3ee90cf41c83315af4094c835. [Нативный архив 18147309418](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18147309418) SHA-256 5b5e1ea36a17b401b82fb891bef43d2dff3fd8597e6b3c869dfec21a5e143853. База [be13838f](https://github.com/Cadiocto/Haiku-GPU/commit/be13838f8c71cd8067fbcd9bb0c974b6799a6e6e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Core без pbuffer убирает посторонние отображения AUX

Подключить два запроса к диспетчеру RCS с независимым наблюдением HWSP, STOP и потерей подтверждения. Требуются доверенный образ программы из целевой сборки и проверка фактического клиента в Haiku. Общий провайдер пока не зарегистрирован.

[CPU Iris №12](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52529470373) attempt 1, 6c6eb51767de62768866c82cafbc3b390d020acf. [Архив 18146954184](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52529470373/artifacts/18146954184) SHA-256 bac3d743c2881e5bfcb4f63fd4b246922862221e7fb6ab32fadcbcf38fbbf2eb. [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) эту правку пока не содержит. База [a108f20a](https://github.com/Cadiocto/Haiku-GPU/commit/a108f20ac532c428bca42a5063e15f07934f3446).

## 2026-12-29 · RUN002 / CP37-D · TL18 · HEVC Main и Main10 в очереди NativeVcsDesktop

Следующий этап соединяет планирование до seal с NativeFrameArena и повторной выдачей peer. Общая маска по-прежнему нулевая. Компоновку рабочего пути, параметры кэша, питание, реальный статус HCP и результат NV12/P010 на 46D4 ещё требуется подтвердить.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, исходники 09d01f80. Этот код в его образ не попадёт. Тестовые регистры и кадры не дают аппаратного допуска. База [15dad38a](https://github.com/Cadiocto/Haiku-GPU/commit/15dad38af3799aaba17c833608709fa56c1a92d0).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Возврат полос по строкам и замер задержки после повторов

Проверить цену первого изменения после повторов и исключить ожидание на потоке окна. В совмещённом дереве проходят тесты рабочих буферов и отказов, измерения на реальном экране ещё впереди.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 прошёл native без этого изменения. Физические RC2 и Chuwi остаются без изменений. База [386b7d9a](https://github.com/Cadiocto/Haiku-GPU/commit/386b7d9afba4cff41bfa52f1c85b51bf904b2430).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Нативные компоненты №132 и явный выбор renku-ip

Выполняется offline-bcs0, за этапом 5 проверить v1 непосредственно в HPKG и обе загрузки. У VCS active_codecs=0. Дальше перенести HCP, замеры рабочего стола и отдельную упаковку Direct, проверить повтор Iris [№12](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52529470373).

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f803e53f2d320b766a0626863e031137cce, дерево 88df8197ab4c27c3ee90cf41c83315af4094c835. [Нативный архив 18147309418](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18147309418) SHA-256 5b5e1ea36a17b401b82fb891bef43d2dff3fd8597e6b3c869dfec21a5e143853. База [6c6eb517](https://github.com/Cadiocto/Haiku-GPU/commit/6c6eb51767de62768866c82cafbc3b390d020acf).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris №11 разделил Core и ES, повтор без поверхности

probe.c и capture.sh добавляют два запуска Core без поверхности, независимые начальные данные, один исходник GLSL. Проверить AUX, программу и идентичность метаданных. Убрать создание pbuffer только в вычислительной части клиента при подтверждении. FFmpeg и HCP тестируются отдельно.

[№11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52527424549) attempt 1, fb7788deff866cec7fdf7043b4b6b32685803876. [Архив 18147567075](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52527424549/artifacts/18147567075) SHA-256 a9e9e0c172449e625677d8dc778d3b7cdba03965770b63701629835019628635. [Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) независимо продолжает 09d01f80. База [fdb56d63](https://github.com/Cadiocto/Haiku-GPU/commit/fdb56d635a23773675676b1f75f2a980292e697b).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Оконный клиент Direct и сборка с закрытым комплектом FFmpeg

Отдельно проверить загрузку частного ffmpeg средствами Media Kit, нативную линковку, состав HPKG и запуск рабочего процесса. Переход на CPU разрешён до отправки первого пакета. В текущей сборке нет аппаратного подтверждения оконного вывода.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 всё ещё на 09d01f80. Изменения предназначены для следующего объединённого запуска. База [c5b67df9](https://github.com/Cadiocto/Haiku-GPU/commit/c5b67df95488205b1453c1cb5548c9edfdf6351b).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Отдельный дисплей VA для H.264 I/P

Далее явно выбрать renku-ip при открытии частным FFmpeg 6, проверить символы сборки и границы перехода на CPU. Новый оконный клиент и подключение HCP пока в отдельных рабочих деревьях.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 собирает 09d01f80. Этот код в нём отсутствует. RC2 и поворот сохранены. База [57f7a263](https://github.com/Cadiocto/Haiku-GPU/commit/57f7a263e643c1eff3cfeb40366e1d267b3e5538).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Прямой поворот до 16 областей, измерение повторов и изменений

В сравнении с WORK замечена регрессия изменённых кадров на загруженном хосте. Требуется повтор с чередованием и раздельным CPU-временем. Измерения хоста не являются p95 и p99 ноутбука, профиль не включён по умолчанию.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, выполняется. [Iris №11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52527424549) на fb7788de проверяет исправление №10. RC2 и оба направления поворота сохранены. База [fb7788de](https://github.com/Cadiocto/Haiku-GPU/commit/fb7788deff866cec7fdf7043b4b6b32685803876).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Привязка снимка состояния Mesa к конкретному запросу

Проверить заново обе пары процессов на отдельном CPU runner. Не считать вывод первого задания №10 проверкой Core GL. Учитывать отдельные типы BO при сравнении с целевым клиентом.

[Iris №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52525614225) на 52d3b7c9, попытка 1, FAIL. [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80 продолжается отдельно. RC2 без изменений. База [86203e26](https://github.com/Cadiocto/Haiku-GPU/commit/86203e2641d3e5cac97b6be7b75af2e8a4ae7dab).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VP9 и AV1 · фильтры, тайлы и перенос вероятностей

Следующий шаг — соединение состояния с очередью VCS и подтверждением записи устройством. AV1 superres исключён, VP9 intra_only reset=2 отклонён из-за отсутствия исходного frame_context_idx в VA. Отдельно исправить чтение снимков разных запросов Iris.

В [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, этих правок нет. Отдельный [Iris №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52525614225) остановился при чтении размера состояния второго задания. RC2 и поворот сохранены. База [53a22f4c](https://github.com/Cadiocto/Haiku-GPU/commit/53a22f4c718994e7df6f77be8c09f4252db7ccba).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Привязка двух слотов Iris к завершению предыдущего задания

Для этого узкого профиля владелец должен удерживать доверенный эталон программы. В тесте применён неисполняемый образец. Регистрации полного RcsFileProvider нет. Нужны данные целевой компиляции и испытания на устройстве. Документация rcs/LIFECYCLE.md.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, выполняется без изменений этого блока. Нет аппаратного вердикта. RC2 и поворот сохранены. База [93fb9807](https://github.com/Cadiocto/Haiku-GPU/commit/93fb9807e90b7ef79a71329b8463219381e49222).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Проверка отчёта перед запуском гостевых программ

Нужно проверить две загрузки и сверить сохранённый результат в BFS. В Live используется bash. В контрольном dash обычный read пропускает внедрённый NUL, поэтому независимый хост проверяет исходные байты.

В [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, этого изменения нет. Строгая проверка на хосте остаётся обязательной. RC2 и поворот не затронуты. База [ea79b003](https://github.com/Cadiocto/Haiku-GPU/commit/ea79b0039f735b110fb72f0a457c9a8aa926f6eb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VAImage в видеотекстуры и программное восстановление AV1

Прямой путь и N150VaTransfer пока проверены в стенде. Следующий шаг — сверить компиляцию и точку входа частного приложения, удержание при смене формата и закрытии. Коммит не меняет выбранную конфигурацию текущей сборки.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, выполняется. [Iris №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52525614225) на 52d3b7c9, попытка 1, отдельный контроль на CPU. RC2 и поворот сохранены. База [52d3b7c9](https://github.com/Cadiocto/Haiku-GPU/commit/52d3b7c94075ae4ffeb403780ba08ab71b190def).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Сравнение управляющего compute в GL Core и ES

Следующий шаг — сверить core-layout.txt и layout.txt с доступными в RcsContext ролями BO и флагами. Проверить состояние AUX, состав программы и привязку к слоту. Целевая трасса Haiku не получена.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, собирает компоненты. [Оконный контроль №19](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524933959), попытка 1, PASS. RC2 без изменений. База [5d2ab722](https://github.com/Cadiocto/Haiku-GPU/commit/5d2ab722393c4832a09eb270b30d7cdaccfaa7a6).

## 2026-12-29 · RUN002 / CP37-D · TL18 · HEVC Main и Main10 через контракт владельца VCS

Нужно подключить реальный статус HCP и отдельное размещение буферов к NativeVcsDesktop. До подтверждения на N150 профиль не объявлять. Параллельно продолжаются интеграция вывода VAImage, VP9/AV1 и проверка RCS0.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) запущена на 09d01f803e53f2d320b766a0626863e031137cce, дерево 88df8197ab4c27c3ee90cf41c83315af4094c835, попытка 1. Этот блок в неё не входит. RC2 и поворот сохранены. База [09d01f80](https://github.com/Cadiocto/Haiku-GPU/commit/09d01f803e53f2d320b766a0626863e031137cce).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Восстановление отчёта desktop после №131 и проверка активных пакетов

Следующий шаг — сверить нативные артефакты и первую гостевую загрузку на новом SHA. Требуются корректные v1–v4 и NOT_RUN без GPU на чужом VGA. Сохраняются задачи по RCS0, HCP, VP9/AV1 и выводу видео. Direct пока собирается отдельно.

Предыдущая [№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) завершилась на попытке 1. В очередь отправляется новый [desktop session]. Драйвер RC2, ускорители и поворот не изменены. Допуска на физический запуск пока нет. База [fa9b97d9](https://github.com/Cadiocto/Haiku-GPU/commit/fa9b97d90ad90861cbdd8322edf95e2229b0ca87).

## 2026-12-29 · RUN002 / CP37-D · TL18 · BCS REGIONS, профиль Iris №9 и цепочка AVC IDR → P → P

Дальше восстановить чтение отчёта, исключив запуск прежнего теста из desktop. Нативный архив №131 18140679887 SHA256 30b6aa67699bd6cc17faaa2bdeb9968ffa5cef4f13bbc965159416d1a36886ff, диагностический 18142434776 SHA256 d9230d6be3ef1a35d67e1fb0758744ad7e9e96b87d60d5ff2928a3e8269c4631. Идёт работа над передачей VAImage и HCP.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) на 20744597, попытка 1, FAIL в первой загрузке QEMU. В профиле desktop не зарегистрирован candidate_boot_exercise/v1. Live не опубликован. RC2 и поворот сохранены. База [868447b4](https://github.com/Cadiocto/Haiku-GPU/commit/868447b44497dc20d219075005939e140f55c115).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Проверка плотной выдачи BCS0 и последовательные кадры AVC

Провести последовательность IDR → P → P через ручную команду и NativeVcsEngine. Результат с ошибками MFX не может становиться опорой. Следом проверить время жизни и вызов из Media Kit. В Iris сверить [№8](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52514110607) с [№9](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52514750841).

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876), попытка 1, кросс-сборка Mesa прошла. В этой версии отдельного запуска Live нет. RC2, поворот и прежняя физическая точка №115 сохранены. База [9d10d632](https://github.com/Cadiocto/Haiku-GPU/commit/9d10d6324c601a6a2246a49a0e908f0a9749bb44).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Повтор Mesa с изменённой синхронизацией AUX на CPU

Сверить запрос и ожидание по 0x4208 в layout.txt, состояние таблиц, поверхности и подтверждение завершения. Проверить число и размеры BO обоих запросов до переноса в ядро.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) выполняется, попытка 1. Изменены только материалы стенда. RC2 сохранён. База [c0d5fb17](https://github.com/Cadiocto/Haiku-GPU/commit/c0d5fb176d709e746078a58e0f1843fd1148af2d).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Выбор физического движка для AUX в Iris

Для контрольного сравнения отдельно перенести выбор движка в prepare.py стенда Iris. До получения новой трассы не запоминать старое смещение 488 в качестве требования к ABI.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) выполняется без изменений этой серии, попытка 1. RC2 не менялся. База [57560e1d](https://github.com/Cadiocto/Haiku-GPU/commit/57560e1d275ef8b23190211aaf793ea6400520fb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Обе группы из WORK включены в исходники

Не применять desktop.patch и iris.patch повторно. Продолжить проверку плотной выдачи после STOP, очереди AVC, регистров ожидания и [Iris №8](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52514110607). Вести отдельный учёт физического исполнения.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) на 20744597, попытка 1, дошла до кросс-сборки Mesa. Этот коммит пропускает CI во избежание дубля. RC2 и поворот сохранены. База [f155d079](https://github.com/Cadiocto/Haiku-GPU/commit/f155d079dc2f11c1c6a0211c226d117cbef95df8).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Операнды и косвенные ресурсы Iris

Проверить отдельный запуск N150 Iris command reference, затем OPERANDS, STATE_HASH, STATE и возможные STATE_UNRESOLVED. Оригинальные 15 файлов независимо перенесены в чистое рабочее дерево и проходят локальные тесты.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) выполняется, попытка 1 на 20744597. Изменён только отдельный эксперимент Mesa без доступа к GPU. RC2 сохранён. База [5d2e74bb](https://github.com/Cadiocto/Haiku-GPU/commit/5d2e74bb7878aded2658454624f9d2ec485bb8f6).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Передача «ХАЙКУ КОД 11» и восстановление 15 файлов

Открой [задание](experiments/run002/evidence/TL18-CODE11/01-AGENT-RU.md). В чистом клоне задай D=experiments/run002/evidence/TL18-CODE11/wip и выполни git apply --check --index --whitespace=error "$D/iris.patch" "$D/desktop.patch". Проверь отличия от base.txt, затем переноси с тестами. В WORK из нового ZIP оба уже восстановлены. Проверь итог №131, первый отказ и нативный путь. Параллельно доведи RCS0, рабочую очередь VCS и подключение BCS0 к окнам.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) идёт на момент записи, попытка 1, [20744597](https://github.com/Cadiocto/Haiku-GPU/commit/207445979a8cfdb780d714878ea48e0efc840ba4), профиль [desktop session]. Два черновика хранятся как патчи и не входят в исполняемый код №131. Новая запись журналов не запускает дубль. До аппаратной приёмки остаются интеграция, проверка результатов и измерения на N150.

## 2026-12-29 · RUN002 / CP37-D · TL18 · Приёмка №130 и исправление анализа стека

База 8269489b1c6efe6b8dbf57166b5f54d1fda5fc84. Для следующей нативной проверки выбран профиль [desktop session]. Найти запуск по SHA исправления, проверить native-components → offline-bcs0 Stage 5 → bcs0-live. Не дублировать. Параллельные 15 файлов Iris и 2D сохранены отдельно, в сборку исправления не включены.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для 368bd93f238e68f0356a95deafb8c748361b4ee7 завершилась с ошибкой на этапе 5. [Архив проверки](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059/artifacts/18136559683) и [нативные компоненты](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059/artifacts/18135508024) скачаны, оба SHA-256 сверены. Live пропущен. Физических запусков не было. RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · HEVC Main и Main10 от 128×80 до 4K

Проверена подготовка команд HCP и памяти. Требуется связать приватные диапазоны данных, адреса NV12/P010 и MV с владельцем NativeVcsEngine до публикации задания. Параллельные изменения RcsContext и ядра 2D ещё не вошли в коммит.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Группы тайлов AV1 и VP9 в частном VA

Включить изменения в следующий кандидат. Заголовок Run002VldTiles.h копируется в worker и проверяется в архиве исходников. На №129 его собственная версия test_private_va.py прошла на двух файлах RenkuOS, изменённый iris-client из новой ревизии правильно отвергнут при проверке старого артефакта. HEVC, RCS и 2D ещё вне этого коммита.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Границы 61 команды Iris

Следующая проверка CPU должна определить операнды LRI, регистр ожидания и базы синтетической задачи. В работе отдельно от этой публикации находятся RcsContext, HEVC, VP9, AV1, проверка 2D и общие тесты.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка EGL в каждом процессе и старт регистратора

Изменения после начала №130. Включить в следующий общий запуск. Контроль №6 в работе, проверить layout.txt. Правки HEVC и VP9/AV1 остаются вне этого коммита.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Две отправки на закреплённой версии Iris

Повторить только CPU-эталон с независимым разбором по XML команд Mesa. Проверить layout.txt и порядок команд. Параллельные правки гостевого режима и видео ещё не входят в коммит.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повторное измерение p95 и времени потока

Вторая серия 1728 кадров завершена. Рабочие изменения в гостевых проверках и новых видеоформатах сюда не включены. Следом сверить независимые данные XREQ/XPIPE и N150_REQ обеих отправок программной сборки Iris №5.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Время жизни BO тестового устройства Mesa

Запрос отдельного программного теста. Проверить iris.txt с помощью python3 -B experiments/run002/research/tl18-iris/check.py. Дождаться двух полных XEND, N150_END и XSTOP. Параллельная работа над HEVC, VP9 и AV1 ещё вне этого коммита.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Перенос библиотек C++ в сборку Mesa

Запрос [desktop session] из этого коммита. Проверить GitHub Actions по SHA, шаг 8, runtime-export.log, runtime-link.log, оба ELF, готовность Live и QEMU. Отдельно исправляется счётчик ссылок вспомогательного Linux drm-shim, рабочая ветка драйвера его не загружает.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368), попытка 1, [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Шаги 6/7/9/10 прошли. На шаге 8 HAIKU_CXX_HEADERS и HAIKU_SYNC_UAPI прошли, iris_kmd_backend.c собран. При линковке libEGL_n150.so.1.0.0 (1366/1366) ld не нашёл -lstdc++. Live пропущен. [ZIP 18133567584](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368/artifacts/18133567584) скачан, SHA-256 9cadca66a300e2a05c6cf17f7bb0e4bd5f33eb6b5ad1e22ddb432c0e1548c8ca, source.txt, IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256 сверены. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. RC2, поворот и физические результаты №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повторное использование участков и смешанная нагрузка

Проверка побайтного совпадения 16 участков под блокировкой буфера. Оставшиеся полосы и поворот обязательны. Очищаем только затронутые области после проверки, при любой ошибке повторяем полную инициализацию. Незакоммичены экспорт целевой библиотеки и ранняя проверка связи Mesa. Дальше bash tests/run002-iris/runtime.sh и интегральная сборка.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368), попытка 1, [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Шаги 6/7/9/10 прошли. На шаге 8 HAIKU_CXX_HEADERS и HAIKU_SYNC_UAPI прошли, iris_kmd_backend.c собран. При линковке libEGL_n150.so.1.0.0 (1366/1366) ld не нашёл -lstdc++. Live пропущен. [ZIP 18133567584](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368/artifacts/18133567584) скачан, SHA-256 9cadca66a300e2a05c6cf17f7bb0e4bd5f33eb6b5ad1e22ddb432c0e1548c8ca, source.txt, IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256 сверены. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. RC2, поворот и физические результаты №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Отдельная сессия для процесса VA

Сборка №129 на предыдущем v6 прошла шаг 7 и не прошла шаг 8. Ждём итоговый журнал. После исправления собирать согласованные render_service/v7 и vcs_avc_idr/v3. Отдельно в работе клиентское повторное использование областей и смешанная нагрузка.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, шаги 6 и 7 успешны, ошибка целевой Mesa, другие проверки выполняются. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Linux Iris №4](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52493950124) на fcfc0604 проверяет связку с Gallium.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Взвешенные опоры H.264 High

Следующий кандидат должен собрать согласованную пару vcs_avc_idr/v3 и проверить её в Live. Отдельно в работе режим смешанной нагрузки и разрешение доступа процессу VA. Контроль готовности через tests/run002-vcs-owner/check.sh и media/test-avc-idr.sh.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, шаги 6 и 7 успешны, собирается целевая Mesa. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Linux Iris №4](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52493950124) на fcfc0604 проверяет связку с Gallium.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Linux Mesa 25.3.6 и прямое связывание Gallium

Повторить отдельный CPU-эксперимент с обоими tools. Сверить четыре библиотеки через ldd, CPU и iris.txt. Отдельно готовится проверка допуска процесса VA, взвешивания AVC и смешанной нагрузки.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, шаги 6 и 7 успешны, собирается целевая Mesa. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Последовательные кадры H.264 High с одной опорой

Проверить нативный профиль на следующем запуске после №129. Внутренний модуль vcs_avc_idr/v2 требует одновременной сборки обоих участников и новых verify.py и verify-native-outputs-bcs0.sh. Вне коммита ещё исследуются нагрузка рабочего стола и взвешивание опоры.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Программный эксперимент №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213) на 0410e684 отдельно проверяет формирование команд Iris.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка всех битов конечной записи RCS

Далее проверить точный профиль post-sync в отчёте N150 Iris command reference №3. Завершить интеграцию группы NativeVcs в отдельном коммите. Сверить первую ошибку либо артефакт №129 по окончании.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Программный эксперимент №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213) на 0410e684 отдельно проверяет формирование команд Iris.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Частичная композиция фрагментированных окон

В следующую нативную сборку добавить эти изменения. Повторить tests/run002-tl18-desktop/check-regions.sh и tests/run002-tl18/check.sh. Отдельно в работе уточнение RCS и последовательность AVC. На ноутбуке позднее первыми проверить desktop_start, desktop_bind и ACQUIRE.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Программный эксперимент №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213) на 0410e684 отдельно проверяет формирование команд Iris.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Формат PIPE_CONTROL Gen12.0 и чистый повтор №128

Проверить контейнерную задачу Iris этого коммита, продолжить проверку конечной записи в RcsContext.cpp и интеграцию фрагментов 2D с AVC. Чистое дерево №129 проверяется отдельно.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка входа Linux в контейнере

Запустить следующий повтор с обновлённой сверкой заголовков PIPE_CONTROL. Нативный №129 продолжает работу. Дополнения 2D и AVC отдельно.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повтор проверки Iris в чистом Ubuntu

Смотреть только задачу N150 Iris command reference этого коммита и параллельную нативную №129. Дополнения 2D и AVC пока в работе.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Владение контекстом EGL и изоляция программной проверки

Проверить сборку в контейнере после изменения входа research/tl18-iris. Этот клиент следует включить в следующий нативный кандидат, он новее №129. В разработке отдельно фрагменты 2D и последовательный AVC.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Сверка запросов и позиций PIPE_CONTROL

Проверить отдельный N150 Iris command reference, затем iris.txt и inputs.txt. При отказе открыть артефакт и первый сбой. Исходники и тесты самостоятельного запуска в research/tl18-iris. Независимые продолжения EGL, 2D и AVC ещё в работе.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Отдельная проверка формирования запросов Iris

Этот коммит регистрирует задание только для экспериментов в research/tl18-iris. Следом разместить туда сборку и сверку, проверить артефакт. Нативный запуск не дублировать. В работе отдельно EGL, 2D и AVC.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Совместный кандидат после №128 и защита опорных кадров

Проверить очередной push n150-offline-pipeline.yml без дубля. Первые точки контроля — новые IRIS_CLIENT_ELF и HAIKU_SYNC_UAPI, затем все ошибки из iris-native.log, семь ELF и второй гостевой запуск. Сохранены все подготовленные изменения. Следующие работы по 2D, AVC и EGL продолжаются отдельно.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404), попытка 1, [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Базовые компоненты, рабочий стол и Direct прошли. Первый сбой на шаге 7 в tests/run002-iris/loader.py, не найден include/drm-uapi/drm.h. Шаг 8 и Live пропущены. Скачан и сверен [ZIP 18131184353](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404/artifacts/18131184353), SHA-256 49925384f490b187fcf6fb1d6253330af375cbffd5de6d3d0dfa58b2ef8f2b05. Проверены source.txt, семь ELF и DIRECT.sha256. verify-desktop-run.py --native-dir подтвердил BView и render_service/v6 у трёх модулей. Набор входов и независимый шаг 8 исправлены в 36586586. [Окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) прошло. RC2, поворот и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Нативная пара BView и проверка вывода

После №128 выполнить verify-desktop-run.py для n150_desktop_run и app_server с --native-dir. Отдельно в работе видео. Требуется новый прогон с итоговыми бинарниками и обеими загрузками QEMU.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, шаг 6 прошёл, ошибка на шаге 7, шаг 8 пропущен, ждём журнал и остальные результаты. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка клиента и ELF на этапе сборки

Для повторения запустить tests/run002-iris/check-native.py client с новым iris-client и libraries с каталогом lib. Сверить импорты с реальными результатами №128 и следующей сборки. Вне коммита ещё ведутся правки BView и медиа.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, шаг 6 прошёл, нативная проверка ещё выполняется. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Завершение RCS и возврат данных

Продолжить проверку №128 и интеграцию частного ELF. В работе отдельно остались файлы Mesa, app_server, гостевых проверок и видео. Воспроизведение через tests/run002-iris/check-file.sh с двумя путями к include/drm.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Корень PPGTT и адрес пакета для каждого контекста Iris

Далее связать последнюю запись fine-fence с поколением файла и подтверждением вытеснения до возврата данных, проверить испорченное назначение и повтор. Ждём №128. Отдельно в работе пакет гостя и Media Kit.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Полный набор заголовков для проверки EGL

На №128 проверить результат шага 7 по журналу после завершения. Следующая сборка проверит 16 входов и независимый шаг 8. При наличии действующего экспорта SDK проверить оба манифеста. Если клиент не дошёл до экспорта, извлечь тот же HPKG из базовой сборки. Палитра тестов BView, исправление seek и подготовка контекста RCS продолжаются вне коммита.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Сверка версии сервиса и результатов гостя

Следить за заданием 162378957305, проверить отдельно синтаксис UAPI, библиотеки Mesa и очистку рабочего каталога. Не запускать повторный pipeline до результата. Этот коммит меняет отчёт следующего запуска. На №128 сохраняется старая надпись V5 в шаблоне, реальный ELF обязан содержать v6.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Исправления №127, резервирование VCS и общий кандидат

Проверить запуск с [desktop session] на этом коммите, шаги 6–11 и затем Live при успехе. Сверить четыре кода UAPI, результат сборки и очистки, ABI v6 и артефакты. С рабочего дерева включены все текущие изменения. Для восстановления взять ветку, выполнить tests/run002-iris/check-headers.py, tests/run002-vcs-owner/check.sh и проверку профиля с N150_CHECK_DESKTOP=1.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585/job/162362891360) 4a9e8299, попытка 1, FAILURE. Артефакт 18128869404, SHA-256 c98bfc4f7ddcf1344369f380947b0041a43cc346cad6c20f2fff940d27db4f21 проверена. Шаги 6/7/10 прошли. HAIKU_CXX_HEADERS=PASS, stdlib.h найден. Шаг 8 остановился на iris_fence.c, include/drm-uapi/sync_file.h:18, отсутствует sys/ioccom.h. На шаге 9 NATIVE_DESKTOP_COMPONENTS=PASS, затем rm получил Permission denied при очистке generated.x86_64. Проверены IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256. Live пропущен.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Контрольное окно BView и частный загрузчик EGL

После исправления №127 требуется проверить загрузчик, --software и BView на реальном госте. Инструкции PACING-RU.md и LIFECYCLE.md. Продолжается работа с резервированием пула VCS.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585/job/162362891360) 4a9e8299, попытка 1, FAILURE. Артефакт 18128869404, SHA-256 c98bfc4f7ddcf1344369f380947b0041a43cc346cad6c20f2fff940d27db4f21 проверена. Шаги 6/7/10 прошли. HAIKU_CXX_HEADERS=PASS, stdlib.h найден. Шаг 8 остановился на iris_fence.c, include/drm-uapi/sync_file.h:18, отсутствует sys/ioccom.h. На шаге 9 NATIVE_DESKTOP_COMPONENTS=PASS, затем rm получил Permission denied при очистке generated.x86_64. Проверены IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256. Live пропущен.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Отдельный клиент EGL в desktop service v6 и разбор №127

Исправить заголовок SYNC_IOC_MERGE для Haiku в Mesa и владельца временного каталога в build-desktop.sh. Затем объединить текущую проверку BView, исправления загрузки EGL и VCS и запустить один профиль [desktop session].

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585/job/162362891360) 4a9e8299, попытка 1, FAILURE. Артефакт 18128869404, SHA-256 c98bfc4f7ddcf1344369f380947b0041a43cc346cad6c20f2fff940d27db4f21 проверена. Шаги 6/7/10 прошли. HAIKU_CXX_HEADERS=PASS, stdlib.h найден. Шаг 8 остановился на iris_fence.c, include/drm-uapi/sync_file.h:18, отсутствует sys/ioccom.h. На шаге 9 NATIVE_DESKTOP_COMPONENTS=PASS, затем rm получил Permission denied при очистке generated.x86_64. Проверены IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256. Live пропущен.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Пул поверхностей AVC и выбор декодера Media Kit

Далее обеспечить полное резервирование до фиксации плана VT-d и смену корней с подтверждённым завершением у физического владельца. Он пока принимает только диагностическую цель AVC High IDR. Изменения BView, гостя и EGL ещё в работе.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 собирает Mesa. Пул проверен с модельным владельцем. Аппаратные P/B, HEVC, VP9, AV1 и показ не подтверждены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Частная память Iris в профиле рабочего стола

Для повтора N150_TEST_ENGINES=1 N150_TEST_IRIS=empty bash tests/run002-tl18/check.sh, затем заменить empty на 1. На данном этапе gN150RenderService.rcs пуст. Открыть путь к изолированному клиенту EGL при регистрации полноценного исполнителя и проверить разграничение app_server. Параллельные работы BView, Mesa и VCS вне этого коммита.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 прошла шаги 6 и 7, выполняет 8. Сборка не содержит эту дельту. Прежняя физическая точка №115. Установка и испытания устройства не выполнялись.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Завершение RCS при закрытии и новое поколение VM

В Linux выполнялись tests/run002-iris/check-file.sh, TL18-CROSS/trace/replay.py и tests/run002-iris/check.sh, код 0. Для воспроизведения под ptrace экспортировать ASAN_OPTIONS=detect_leaks=0 во всей оболочке. Первый отдельный запуск replay остановил LeakSanitizer из-за ptrace. Далее проверить реальные определения профиля Live и подключение провайдера. Вне коммита дорабатываются VCS и BView.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 выполняется отдельно, компоненты без ISO. RC2 и физический результат BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Контексты Iris, проверка 3D и вычислений

Сборка с профилем desktop session должна проверить частный загрузчик и выполнить --software в QEMU. Ручная проверка --compute-iris и сбор N150_IRIS_TRACE описаны в experiments/run002/rcs/LIFECYCLE.md. Открыты повторное использование VM и независимые изменения VCS.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) для 4a9e8299 ещё выполняется и не включает эту дельту. Нативный Iris, RCS0 и показ на панели не подтверждены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повтор вывода и измерение обновлений рабочего стола

Новый app_server учитывает частичные переносы и возврат на CPU. См. experiments/run002/app_server/PACING-RU.md. Для повтора запустить bash tests/run002-pacing/check.sh с аргументами по инструкции. Вне коммита остаются работы по Iris и VCS.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 ещё собирает компоненты, шаг 6. Изменения после этого SHA ожидают интегрированной сборки. RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Срок показа, повторная привязка и опорные кадры

Для HOST=$KIT/reference/host повторить N150_STREAM_ASAN=1 ASAN_OPTIONS=detect_leaks=0 bash tests/run002-stream/check.sh "$HOST" и bash tests/run002-tl18-desktop/check-direct.sh "$HOST" "$KIT/reference/iris/renku". Далее проверить пул декодирования в NativeVcsEngine и MediaSession. В работе отдельно изменения Iris и измеритель показа.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 выполняется отдельно, этих изменений там нет. На N150 проверены только прежние BCS0. RC2 не менялся.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Передача изменённых прямоугольников

Из корня с KIT выполнить N150_TEST_ENGINES=1 N150_TEST_IRIS=1 N150_OS_PARTS="$KIT/reference/host/os-parts" SANITIZE=address,undefined ASAN_OPTIONS=detect_leaks=0 bash tests/run002-tl18/check.sh и N150_TEST_ENGINES=1 N150_TEST_IRIS=1 bash tests/run002-tl18/check.sh --long. Проверить завершение №127. Отдельно готовятся медиа, GL, обновление счётчиков.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 ещё выполняется. Данный коммит войдёт в следующую сборку. Новых ISO, измерений на панели и изменений установленного RC2 нет.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Перенос видимых областей окон в BCS0

Пока идёт №127, воспроизвести на Linux из корня проекта с HOST из передачи. SANITIZE=address,undefined ASAN_OPTIONS=detect_leaks=0 N150_TEST_ENGINES=1 N150_TEST_IRIS=1 N150_OS_PARTS="$HOST/os-parts" bash tests/run002-tl18/check.sh. В работе отдельно сокращение трафика, PTS, GL и счётчики показа.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) собирает 4a9e8299, [окна №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265568) PASS. Этот коммит сохранён без второго запуска CI. RC2 и полученный владельцем результат №115 без изменений.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Заголовки C++, Iris и поверхности v1

Проверить push [components only] [desktop check] этого коммита, шаг сборки Iris, HAIKU_CXX_HEADERS и out/native-mesa/headers-cpp.log. Затем проверить оба дополнительных задания desktop/direct. В работе отдельно остаются композиция, PTS и GL. Продолжение локально — python3 tests/run002-iris/check-headers.py.

[№126, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477989931) на 6c55b5bd завершена с ошибкой cstdlib:79, libdrm 2.4.134 найдена, Live пропущен. [Окна №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477990037) PASS на хосте. RC2, поворот и физический BCS0 №115 сохранены. Аппаратные рабочий стол, OpenGL и видео остаются открыты.

## 2026-12-29 · RUN002 / CP37-D · Передача в «ХАЙКУ КОД 10»

Продолжать поверх актуального HEAD. Сначала проверить №126, не создавать дубль. Пока runner занят, воспроизвести tests/run002-iris/check-file.sh, исправить обработку неверного ID в Run002StreamClient и проверить фактический состав профиля рабочего стола. Сохранены все 27 путей старого WIP, 10 объектов совпадают и 17 изменены. Повторно старый слой не применять.

[Задание](experiments/run002/evidence/TL18-NEXT/01-AGENT-RU.md) · [изменения 6c55b5bd](https://github.com/Cadiocto/Haiku-GPU/commit/6c55b5bd5d83a7940a500e9a95fc29d18d062e6a) · [компоненты №126](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477989931) · [окна №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477990037). Уточни текущий результат на GitHub.

## 2026-12-29 · RUN002 / CP37-D · TL18-NEXT · Передача после «ХАЙКУ КОД 9»

Проверь Actions коммита TL18-NEXT [components only] и его артефакт. При выполнении не дублируй сборку, продолжай независимые тесты. Из корня выполни bash experiments/run002/evidence/TL18-NEXT/check-haiku-pkgconfig.sh . и bash tests/run002-iris/check-file.sh. Не применяй старый wip.patch.xz. Все 27 путей уже присутствуют в 128aaaf3.

[Передача и регрессия](experiments/run002/evidence/TL18-NEXT/README-RU.md). База [128aaaf3](https://github.com/Cadiocto/Haiku-GPU/commit/128aaaf342ea85bb50a0f73501ff38ac3c353619), дерево ff1e202b143235edbb22fbb25ac236aeeebf4486.

## 2026-12-29 · RUN002 / CP37-D · TL18-CROSS · Независимая сверка Iris, кадров и видео

Следующая работа параллельно TL18. Сверить трассу приватной Mesa 25.3.6 с Linux-контролем, проверить workaround по личности BO, отдельные render и compute, состояние до завершения и контроль результата. Удерживать связь приложения с поверхностями до конца показа. Для Media Kit проверить недействительный ID поверхности, точность исходных PTS, затем каждый кодек отдельно. Не дублировать действующую сборку. Базы Renku 87e75b0da39ac0fc98d1610bb8b3b2c9f26b1fa0, OI 23496f665f88cc4532a569b520abb2e005ac488b.

[Материалы и регрессии](experiments/run002/evidence/TL18-CROSS/README-RU.md). Основное задание TL18 продолжается.

## 2026-12-29 · RUN002 / CP37-D · TL18-AG · Проверяемая сцена через GEM

Контрольный клиент и поставщик фиксированной сцены пока не регистрируются в службе. Обнаружен отдельный дефект флага WRITE служебной страницы в CPU-трассе Mesa. До включения RCS проверяем назначения, две последовательные отправки и запрет повышения прав других объектов.

База [f2a22c04](https://github.com/Cadiocto/Haiku-GPU/commit/f2a22c041f37a73f66aa5988418a34ab1f380f6e), дерево `53a4a34944796364f75c8ccae1e210485e46f67c`. Физический запуск не проводился.

## 2026-12-29 · RUN002 / CP37-D · TL18-AF · Совместный план памяти BCS, RCS, Iris и VCS

Один и тот же владелец подтверждает приостановку BCS, эпоху и назначение исполнителя. Возврат BCS запрещён, пока заёмщик держит VM или снимок. В качестве следующего шага Owner потребовал до любого исполнения RCS проверить три записи PIPE_CONTROL на +128 в workaround_bo и последовательность render → compute.

База [87e75b0d](https://github.com/Cadiocto/Haiku-GPU/commit/87e75b0da39ac0fc98d1610bb8b3b2c9f26b1fa0), дерево `93a2409b6e03ea2fe6d9d28fec807534ec42b0b7`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AE · Изолированные страницы для объектов Iris

Функция reserve изменяет только незапечатанный план той же эпохи. Успех требует проверки физических диапазонов, отказ оставляет ресурсы у владельца до discard. Следующий шаг — включить выделение в общую транзакцию до seal, затем провести тест с BCS, RCS и VCS.

База [46572cbc](https://github.com/Cadiocto/Haiku-GPU/commit/46572cbccf3b716751bbf52888474c1c1d91db9d), дерево `b012320817a9a2829e74be0652702bd6c83b1c36`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AD · Ручной клиент в Live и сопоставление результатов трёх очередей

Подготовка Live проверяет две программы, их контрольные суммы и активный пакет. TL17 сохраняет 10 целей, TL18 получает 11. Для RCS нужно ровно 1024 пикселя, для VCS — независимая сверка Y и UV без расхождений. Нативный HPKG пока не получен.

База [b761e639](https://github.com/Cadiocto/Haiku-GPU/commit/b761e639b9e6693fd60be40f4e73e346f6504fee), дерево `6a411cc207e7472fe2d8b3bb75cec2a47284b1cf`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AC · Сверка полноразмерного кадра за один проход

Результаты joint-fast и long-fast в evidence/TL18-PEERS. В двух регрессиях ранее сработала проверка литерала из трёх модулей. Контракт теперь проверяет все три старые позиции и условный четвёртый модуль TL18. Повтор обеих регрессий в работе. №125, job 161969227687, ещё на Checkout pinned reference system.

База [093c0bc0](https://github.com/Cadiocto/Haiku-GPU/commit/093c0bc0a92c18066b8c147c213abdbc84b9705a), дерево `69a0d48626ae71eede10d57931c2e20051cc54fc`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AB · Таблицы адресов заданий Iris

Разделены входные BO и изменяемые результаты, после завершения копируются только разрешённые RW объекты. До появления отдельной закреплённой области и проверки команд привязка service->rcs остаётся пустой.

База [b39f54d0](https://github.com/Cadiocto/Haiku-GPU/commit/b39f54d07bc37d26510899c0aa24b12b31b3c206), дерево `901f9d579537f28f1c56b36fd53abd1c15f0370b`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AA · Сверка IDR и исправление старой поставки

Скрипт старой ветви внутри kernel/stage-source.sh копировал драйвер без RenderMediaSession.h и зависимостей. Добавлены пять заголовков VLD, CandidateBootLifecycle.h и NativeMmioPage.h. RC2 не менялась.

База [2b6cfe46](https://github.com/Cadiocto/Haiku-GPU/commit/2b6cfe46cc6906030847eb8b4649b6af16c59af9), дерево `6aeca5b667062f223160da37e3c28be63ba9a09f`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-Z · Переход Iris на следующий буфер

Iris сбрасывает batch в iris_batch.c сразу после отправки. Разрешено создать, отобразить и заполнить следующий свободный BO. Активные или закрытые имена не переиспользуются. Второй EXECBUFFER2 ждёт точную квитанцию предыдущего в пределах срока.

База [0d1c15e1](https://github.com/Cadiocto/Haiku-GPU/commit/0d1c15e15a03eb571e780e251d634286a36e9740), дерево `b12b50fd14c077c595044c76fe5f06d6848f051c`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-Y · Однократная сцена RCS0 через активный дисплей

Профиль для ADL-N использует два замера 9134/9138/913c, проверенный MOCS/PAT, AUX_INV 4208 до и после. RPCS 0x80041000 только при одном слайсе и живом DSS. Сверено с i915 v6.6 intel_sseu.c, intel_engine_regs.h, intel_lrc.c, gen8_engine_cs.c. Допуск привязан к этой замкнутой сцене. Защита возврата RCS и VCS действует до последнего парка.

База [c4d72e5c](https://github.com/Cadiocto/Haiku-GPU/commit/c4d72e5cb3b573d1bd9ff349ee90a5c44dff737e), дерево `a86dc4db1a2a79157005ddb7a4514f1fce41ea21`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-X · BView и измеритель app_server

Обычный BView вызывает app_server. Измеритель не открывает GPU. Подтверждение привязано к процессу и установленному файлу packagefs, цифровую подпись клиент не проверяет. Отдельно измеряются Sync, задержки до проверенного чтения, CPU и фактические пиксели. Для панели ещё нужны физические измерения.

База [711ca6fc](https://github.com/Cadiocto/Haiku-GPU/commit/711ca6fc3c4b466afd494b34f954997d31e18cc3), дерево `9e6f6d7581f6b1261c23ebbae0b03a539663d82e`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-W · Фиксированный H.264 High IDR из сессии рабочего стола

Добавлена цепочка NativePeerSession → NativeVcsPark → runVcsPicture → gN150VideoEngine → сверка Y и UV → unbind → stop → возобновление BCS. Сохранено подтверждение завершения VD0 для итогового парка. Ожидается явный вызов из app_server. Профили общего декодирования по-прежнему закрыты.

База [21daa5dc](https://github.com/Cadiocto/Haiku-GPU/commit/21daa5dcaa8a1d99c0940676be8b3dca68351758), дерево `2a6094c5bde38c369bf087e8acd5e59b0e75ed7b`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-V · Синхронизация и срок жизни GEM

Добавлены GEM_BUSY, GEM_WAIT, GET_RESET_STATS по callback владельца, REG_READ только для RCS_TIMESTAMP|1, сверка старшего слова дважды. До завершения хранилище закрытого буфера удерживается. Повторный syncobj не получает чужой сигнал.

База [06311c25](https://github.com/Cadiocto/Haiku-GPU/commit/06311c25660e1fa6a5c93c7d2382f3fb7dcd67cd), дерево `d825b89b90c929395e6d0a88737d011c9d3b7450`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-U · Проверка дескрипторов EGL и Iris

Кеш bufmgr привязан к open file description, устранены три выхода с удерживаемым mutex. Сверяем поколение до и после frame, дубликат winsys, PCI из открытого устройства, без второго открытия. Сборка №125 на 9e6e5df4 не включает эти изменения.

База [7468ee2a](https://github.com/Cadiocto/Haiku-GPU/commit/7468ee2a657a7d1b1d8e4df3cd9ba4e4b24cf190), дерево `3d6aba2139b9fd26ccb0481e819abcb5efcdbe4b`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-T · Завершение VCS0 и возврат шести страниц

VCS0 принимает только пустое исходное кольцо или точный завершённый LOAD с tag, CSB и HWSP. Следом передать акт в платформенный парк и выполнить фиксированный кадр.

База [265aa48b](https://github.com/Cadiocto/Haiku-GPU/commit/265aa48b48dc208f880e744b1238e3854e1b2970), дерево `27ec50dac18145de80996687ba4ac9acec6bfd5f`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-S · Передача управления после BCS

Удерживаем внешний Work и снимок BCS0, включаем STOP для всех движков, передаём одно UC-отображение внутри ядра. Контроль остальных движков остаётся активным. Второй захват, BCS и close на этот период заблокированы. Следующий шаг — VCS-провайдер и точное подтверждение возврата после LOAD.

База [0012e2aa](https://github.com/Cadiocto/Haiku-GPU/commit/0012e2aaf40d4af4bd47e3891dbec2e4839c3d51), дерево `d2f01e97aee624c7a1547d1b03e9f1c58f1407f6`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-R · Пространство адресов Iris на открытом дескрипторе

Зафиксирована VM 1 до release, новые VM с 2. GPU VA ограничены kVaLimit (39 бит), указатели процесса отдельно. Следом проверяем открытие EGL и владение движками в интервале между BCS.

База [1a8fe7a0](https://github.com/Cadiocto/Haiku-GPU/commit/1a8fe7a00ff13836783a260c080aa5695f52ddcd), дерево `94c942bae14c62f415041680a9082592c3383bbf`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-Q · нативные цели и совместимость Mesa и FFmpeg

В Haiku по умолчанию EIO отрицательный и ENOMEM равен INT_MIN. Для Mesa и libdrm согласованы знак ошибок и привязка posix_error_mapper. Зафиксирован llvm-config, добавлена проверка фактических импортов EGL. Шаги Jam без упаковки и без запуска на устройстве. После завершения №125 проверить его журнал перед следующим запуском.

База [60c968ef](https://github.com/Cadiocto/Haiku-GPU/commit/60c968ef899aad62dc3be98414242822eb728d7b), дерево `e910b7384c614f1beb254f28e1024ad89eeff07e`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-P · повторное использование теневых буферов

Первая попытка использовать один буфер для обоих направлений нарушила проверку прошлого кадра, тест SessionScene завершился с кодом 134. Исправление меняет назначение буферов только после retainedReceipt и rearm. Ошибки частичной передачи не меняют роли до подтверждения.

База [14db87ce](https://github.com/Cadiocto/Haiku-GPU/commit/14db87ce9d6b3adb020a99a7d347e0d4b9f764dd), дерево `5b144aef8582a9ee75f961605417f10d7e15f501`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-O · раздельная выдача мест для VCS0, RCS0 и BCS0

Обработчик VCS0 работает только с уже удерживаемыми регистрами и подтверждёнными правами. NativeEnginePark::finish пока отпускает питание VD0 между этапами. Нужен отдельный согласованный период владения на время выполнения. Чужое отображение регистров не используется.

База [e2aa0b8a](https://github.com/Cadiocto/Haiku-GPU/commit/e2aa0b8a0e614a526c2683ff5ac3b5a01fcc0e28), дерево `89d30f61808fd95faea02f913f25aac5bd422fc9`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-N · прямая передача между MediaPlayer и декодером

Привязаны исходники VideoProducer, ProxyVideoSupplier, MediaTrackVideoSupplier, AVFormatReader и AVCodecDecoder. Стадия stage-direct-video.py проверяет восемь исходных файлов. Нужен нативный поставщик плоскостей iHD и синхронизации отображения.

База [8627b99f](https://github.com/Cadiocto/Haiku-GPU/commit/8627b99fe286a8e220e9393dbaea8c55c5574f47), дерево `3f3f86561f4233f5d80d98d0f74faab4307b77d1`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-M · единый домен кадров, RCS и VCS

Сквозной прогон с DrawingEngine прошёл 4 сеанса и 64 штатных операции. Следующие 24 частичные копии на шести разных переходах не дали ложного подтверждения и сохранили обе видимые поверхности. На реальном устройстве остаются привязка поставщиков и проверка отображения.

База [1b7d73e0](https://github.com/Cadiocto/Haiku-GPU/commit/1b7d73e0d4a667c8c920d2da1d46420fd1e17ec6), дерево `2ae03ca149b9fad959094d328857ca72e6b80e22`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-L · очередь VCS0 и привязка RCS0

VCS использует шесть собственных слотов с отдельной страницей состояния, RCS требует 18. В отсутствие внешнего владельца ни один движок не активируется. Далее единое резервирование в NativeFrameArena.

База [6ad5fe9c](https://github.com/Cadiocto/Haiku-GPU/commit/6ad5fe9cd93f66f1be2d55831daa1079b5a7990d), дерево `9c26efcb2a72d1dc330d298143ece7b10d216237`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-K · владение RCS и файловый интерфейс

Для RCS зарезервированы 34 страницы в тестовой конфигурации, включая отдельный HWSP. Привязка, отзыв, отказ при изменении адреса, удержание при тайм-ауте проверены на модели. Следом объединение с реальным владельцем кадра.

База [ed2bc352](https://github.com/Cadiocto/Haiku-GPU/commit/ed2bc352162e6c318d6e79a618753f84d5390324), дерево `3a2c1632cf503be7f8729fd2895f32679e1e6ac7`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-J · отдельный профиль рабочего стола

№125 run 52365861034 на 9e6e5df4 проверяет компоненты, без загрузки. Проверка нового профиля в GitHub потребует полного запуска после квалификации компонентов. Ступени проверки ELF, HPKG, RC2 и QEMU остаются обязательными.

База [9e6e5df4](https://github.com/Cadiocto/Haiku-GPU/commit/9e6e5df4f66f866303acfa7dc5d66834d05ca209), дерево `a4129ba78421e466ab60fe5729a04275e353e11d`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-I · повторное использование SDK после сбоя №124

№124 job 161956475944 завершён с кодом 1 до Meson. Архив 18078038518, SHA-256 c7e280741b6f2b635267410a5d59227242ae39916fe822e69b5d4cd2f9e05e3b. Нет параллельной производственной сборки. Далее повтор components only.

База [31c48594](https://github.com/Cadiocto/Haiku-GPU/commit/31c48594eaaf6ecf7afbb28d126494430938ee0e), дерево `3bf4f79e3a0d78da25668e26e5e6f56f70afa8a1`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-H · отдельный комплект native-mesa для Live

Проверка загрузчика сверяет файлы библиотек с ожидаемыми объектами и отклоняет несовместимые реализации. Опция --verify-loader не доказывает аппаратный рендеринг. Старый профиль с отказом 77 сохранён.

База [12430a3c](https://github.com/Cadiocto/Haiku-GPU/commit/12430a3c5fa80f5db57fa4f8f133df497b566609), дерево `2d7aa9164e3be22532b78e3624c81f15590337f1`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-G · импорт текстур и EGLImage

Два полных обновления рабочего стола, четыре частичных и 16 только видео. Проверены 566784000 выходных пикселей на llvmpipe. Осталось соединить настоящий VCS с драйвером EGL и MediaPlayer.

База [7076c016](https://github.com/Cadiocto/Haiku-GPU/commit/7076c016f30192e42e061597ade721e4ad66643d), дерево `ab167b4df2dd542e0ff1cd855cc1893a136cd03e`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-F · провайдер VCS IDR и композиция

Результаты в experiments/run002/evidence/TL18-VCS. Подключить сервис к квалифицированному владельцу VCS0 и подтвердить выдачу IDR 144×48 через n150-vcs-idr. Не объявлять общий H.264 по одному IDR. Нет аппаратного DPB, HEVC, VP9 и AV1. Продолжается подготовка профиля рабочего стола.

База [2c4635a7](https://github.com/Cadiocto/Haiku-GPU/commit/2c4635a7114e6606d5c6dd971c28f15fa8a75b80), дерево `ee9adf0589688c396f02f019f27252c56ae47da7`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-E · DrawingEngine и полноразмерный BCS

См. experiments/run002/evidence/TL18-FRAMES. Восстановлены клиент и слой ядра, интерфейс службы рабочего стола v5. Сохранены исходники обычного диагностического режима v3. Далее отдельный профиль рабочего стола и сборка для Haiku.

База [d534d129](https://github.com/Cadiocto/Haiku-GPU/commit/d534d129ae0d1ee2e68741ea5bc19fd2025632fc), дерево `fa2880888efa17e35ab16e697cad9070d495821d`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-D · единый домен кадров

Восстановлены изменения слоя памяти из TL18-RESUME. Не применять wip.patch.xz целиком. Следом соединить CopyJob, сервис и клиент через RenderFrameAbi. Сборка компонентов №124 на f650f7cc в работе, стенд окон №12 завершён успешно.

База [f650f7cc](https://github.com/Cadiocto/Haiku-GPU/commit/f650f7cc4dd1c38edaed92674e6ca3682cb5d789), дерево `a93687bccc871e58ef9186a55d2eb84f5b692aaa`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-C · повтор нативной сборки Iris

Следующий запуск проверяет только компоненты с исправленной поставкой заголовков. Отдельно в WORK идёт подключение 27 восстановленных путей к единому владельцу VT-d. Патч восстановления сохранён в TL18-RESUME.

База [9a41e76e](https://github.com/Cadiocto/Haiku-GPU/commit/9a41e76e7dbd6624c640e09e53be95d06d7b042a), дерево `88b8541f9c8b2d6e8ee9117f9849a053fbd82e36`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18 RESUME · передача новому исполнителю

Текущая исходная база cc770a0bb2d9780a59a5709b2c605f938c22e3bf. По состоянию «ХАЙКУ КОД 8» восстановлено 27 незаконченных файлов из трёх рабочих деревьев. Они сохранены в wip.patch.xz отдельно от действующего кода. Перед продолжением сопоставь более новые изменения и в чистой копии выполни `python3 -B experiments/run002/evidence/TL18-RESUME/recover.py .`. Начни с tests/run002-tl18/check.sh, проверь link-only.patch.xz, реализуй NativeFrameArena::extend, затем N150_FRAME_CONTROL. Одновременно продолжай RCS, Iris, VCS и композицию.

[Восстановление и проверки](experiments/run002/evidence/TL18-RESUME/README-RU.md) · [16 разделов задания](experiments/run002/evidence/TL18-RESUME/01-AGENT-RU.md) · [Результаты](experiments/run002/evidence/TL18-RESUME/tests/results.tsv)

## 2026-12-28 · RUN002 / CP37-D · TL18-VIDEO · Рабочий процесс VA для Media Kit

Собрать и проверить закрытый процесс с FFmpeg 6 в Haiku. Передача с чтением в оперативную память учитывается отдельно. Дальше нужен защищённый VCS.

[Материалы](experiments/run002/evidence/TL18-VIDEO/) · [Родитель 4c157540](https://github.com/Cadiocto/Haiku-GPU/commit/4c15754061b159b234b4b9c7a7409a3f9cb963fe)

## 2026-12-28 · RUN002 / CP37-D · TL18-IRIS · Проверка происхождения кадров EGL

Сверять соответствие 32 кадров с последовательностью RCS на том же fd. Ждём вывод нативной сборки №123. Дальше требуется проверенный путь от GEM и EXECBUFFER2 к RCS.

[Материалы](experiments/run002/evidence/TL18-IRIS/) · [Родитель 5e12aaf4](https://github.com/Cadiocto/Haiku-GPU/commit/5e12aaf42a9ead2b4a04e7cb4e67a8e56b29cd7c)

## 2026-12-28 · RUN002 / CP37-D · TL18-B · Отдельная сессия владельца рабочего стола

Service v4, gate v4 и display v8 только для N150_DESKTOP_SESSION. Дальше объединить полноразмерные карты и проверить настоящий DrawingEngine через тот же ioctl.

[Материалы](experiments/run002/evidence/TL18-B/) · [Родитель 3fca18f4](https://github.com/Cadiocto/Haiku-GPU/commit/3fca18f4de6bea806373979363118707c1864586)

## 2026-12-28 · RUN002 / CP37-D · TL18-A · Проверка №122 и сборка полного EGL

Дерево 6f8274c2 проверено. Следом проверить первый сбой или ELF в native-mesa. Параллельно реализуется отдельный сеанс для app_server.

[Материалы](experiments/run002/evidence/TL18-A/) · [Родитель 6f8274c2](https://github.com/Cadiocto/Haiku-GPU/commit/6f8274c215c520de75c53580149a4b7f78fba631)

## 2026-12-28 · RUN002 / CP37-D · TL18 · независимая приёмка №122

Принята только программная точка 14ef3a79dd6e85372479096b8ebbdb10b5b0a3db. На №122 рабочий стол остаётся BLOCKED. Физический запуск не согласован. Продолжить с актуального HEAD ветки fix/intel-extreme-n150. Воспроизведение из корня командой `python3 -B experiments/run002/evidence/TL18-122/probe122.py .` проверяет прежний отказ. Реализовать отдельный режим владения для работы оболочки и положительный тест с фактическим клиентом, завершёнными запросами и сверкой изображения. Сохранить отрицательный контроль загрузочного режима. Не останавливать работы по Iris, VCS и композиции.

[Решение и проверки](experiments/run002/evidence/TL18-122/README-RU.md) · [Продолжение интеграции](experiments/run002/evidence/TL18-122/NEXT-RU.md)

## 2026-12-28 · RUN002 / CP37-D · TL17-122 · Live №122 · две загрузки QEMU, передача на приёмку

BUILD 20f01948e5866078277713607356630b4857850d · Live №122, 323813376 байт, SHA-256 90b73189fc389b894d0386d9aafc2c665c5316e5d57a14434b637864342273c7. Запуски №122 и Xvfb №10 завершены успешно. Ожидается независимая техническая приёмка, физического GO нет. Повторить из распакованного комплекта python3 -B tools/verify.py ../RenkuOS-N150-BCS0-Live-122.iso. Следующий участок разработки — owner/NativeDisplayOwner.cpp и kernel/NativeRenderService.cpp, безопасное владение после выдачи отображения. Для полученных файлов одной согласованной загрузки использовать bash tools/owner-bundle.sh CAPTURE.

[Материалы](experiments/run002/evidence/TL17-122/) · [Родитель 7a987ad6](https://github.com/Cadiocto/Haiku-GPU/commit/7a987ad6485a62bb34d0f0f8308a0a3ba12ee0bb)

## 2026-12-28 · RUN002 / CP37-D · TL17-LONG · Длительная проверка 1080p на CPU

Сборка 52339150084, компоненты успешны. Контролировать gh run view 52339150084. Далее проверка архивов Live и обоих запусков QEMU.

[Материалы](experiments/run002/evidence/TL17-LONG/) · [Родитель 20f01948](https://github.com/Cadiocto/Haiku-GPU/commit/20f01948e5866078277713607356630b4857850d)

## 2026-12-28 · RUN002 / CP37-D · TL17-QCHECK · Второй сеанс QEMU для нативных проверок

Проверить gh run list --branch fix/intel-extreme-n150. После компонентов, стандартной гостевой проверки и второго прогона перечитать USER-QEMU-PROBES.txt и оба отчёта. Загрузку физического Live не начинать.

[Материалы](experiments/run002/evidence/TL17-QCHECK/) · [Родитель 7711558f](https://github.com/Cadiocto/Haiku-GPU/commit/7711558ff293fdf84b2cc722cd64e026e3a0a447)

## 2026-12-28 · RUN002 / CP37-D · TL17-DOPT · Поворот прокрутки без лишней копии выровненных строк

Повторить bash tests/run002-tiled/check.sh и проверку нативного app_server в Live. Отдельно измерить записи в реальный framebuffer после разрешения.

[Материалы](experiments/run002/evidence/TL17-DOPT/) · [Родитель 314aea39](https://github.com/Cadiocto/Haiku-GPU/commit/314aea39231e1c430dbb0bfb5957dde9a4a615da)

## 2026-12-28 · RUN002 / CP37-D · TL17-BH · Программы проверки поверхностей, IPC и выбора Iris

Далее запускать в дополнительной копии QEMU и сравнивать с неизменённой гостевой системой. Локально bash experiments/run002/integration/check-host.sh.

[Материалы](experiments/run002/evidence/TL17-BH/) · [Родитель 17df0a4a](https://github.com/Cadiocto/Haiku-GPU/commit/17df0a4abd3c574df81cad7046cf0e6b5d6dac2f)

## 2026-12-28 · RUN002 / CP37-D · TL17-BG · Live №121 и контроль защиты стека

Live №121 завершён с ошибкой. Для повтора выполнить python3 -B tests/run002-tl17/live-inputs.py os и проверить следующие стадии CI.

[Материалы](experiments/run002/evidence/TL17-BG/) · [Родитель 15b3c6cb](https://github.com/Cadiocto/Haiku-GPU/commit/15b3c6cb5675e1cbfb16283b308b95409be93101)

## 2026-12-28 · RUN002 / CP37-D · TL17-BF · Сверка компонентов №18 и запрос семи профилей VA

Live №121 продолжает проверку a983ff87. В следующем запуске обязательны VA-ISO.log и VA-QUERY-ELF.log. Для промежуточного контроля python3 -B experiments/run002/boot/media/query_elf.py "$C" "$SHA".

[Материалы](experiments/run002/evidence/TL17-BF/) · [Родитель 4d12edb1](https://github.com/Cadiocto/Haiku-GPU/commit/4d12edb1b19567348ed09be0fb860642c45e259b)

## 2026-12-28 · RUN002 / CP37-D · TL17-BD · Повтор прокрутки и сбои на границах повреждений

№18 на a983ff87 успешен и проверен. №121 запущен. Для следующего профиля запускается и оконный тест при изменениях app_server. Следующая проверка tests/run002-va-query/check.sh.

[Материалы](experiments/run002/evidence/TL17-BD/) · [Родитель 9b791c08](https://github.com/Cadiocto/Haiku-GPU/commit/9b791c083af7a8227a6be0993142261857d57540)

## 2026-12-28 · RUN002 / CP37-D · TL17-BB · Повторная сверка оригинальных архивов Live и Xvfb

Ожидаются нативные артефакты и результат Live. Для проверки python3 -B experiments/run002/evidence/TL17-BB/review-live.py с параметрами из README-RU. Для №121 и последующих необходимо дерево точного коммита.

[Материалы](experiments/run002/evidence/TL17-BB/) · [Родитель 5c5d1066](https://github.com/Cadiocto/Haiku-GPU/commit/5c5d1066005e8d869373984337599154fc7a32fa)

## 2026-12-28 · RUN002 / CP37-D · TL17-BA · Приватные библиотеки VA из того же запуска

№18 выполняется, №121 ждёт компонентную сборку исходной ревизии a983ff87. Для BA повторить push-квалификацию после завершения текущей очереди. Проверить out/VA-STAGED.json и VA-ISO.log и запустить проверку полученного ISO.

[Материалы](experiments/run002/evidence/TL17-BA/) · [Родитель bbb929ed](https://github.com/Cadiocto/Haiku-GPU/commit/bbb929ed4eca084db115d255c12e1f70c65bef96)

## 2026-12-28 · RUN002 / CP37-D · TL17-BE · Сопоставление целей Jam и компонентов

№18 продолжает сборку. Для нового архива применять python3 -B experiments/run002/integration/review-components.py "$DIR" "$SHA" "$TREE". Дальше изолированные библиотеки VA.

[Материалы](experiments/run002/evidence/TL17-BE/) · [Родитель 327b12ce](https://github.com/Cadiocto/Haiku-GPU/commit/327b12ced6fe939216cd74b34e9493b86e398595)

## 2026-12-28 · RUN002 / CP37-D · TL17-BC · Восстановление после отсутствия поставщика

№18 выполняется, №121 в очереди на a983ff87, №9 завершён успешно. Следующий шаг проверяет интеграцию areas и ports через bash tests/run002-area-ipc/check.sh "$OS".

[Материалы](experiments/run002/evidence/TL17-BC/) · [Родитель a983ff87](https://github.com/Cadiocto/Haiku-GPU/commit/a983ff879a1ba32b473c983e5f48787da7524d53)

## 2026-12-28 · RUN002 / CP37-D · TL17-AZ · Сборка №120 и объединённый профиль из десяти целей

№120 завершён с ошибкой. Следующая публикация объединяет AP–AZ. Сверить push-запуски по SHA, затем BCS0-ESP-VERIFY.log и четыре файла package-static/ISC. Для повтора python3 -B tests/run002_live_closure.py.

[Материалы](experiments/run002/evidence/TL17-AZ/) · [Родитель e5c08e7f](https://github.com/Cadiocto/Haiku-GPU/commit/e5c08e7ff8a35c5d04c92c0ab42c3002b3c46d87)

## 2026-12-28 · RUN002 / CP37-D · TL17-AY · Области Haiku и порты для обмена кадрами

На №120 пройдены нативные этапы 4 и 5. Ожидается результат упаковки и QEMU. Для объединённого запуска проверить tests/run002-tl17/live-inputs.py и отчёты стека.

[Материалы](experiments/run002/evidence/TL17-AY/) · [Родитель 478d68e5](https://github.com/Cadiocto/Haiku-GPU/commit/478d68e5461c7374603b5b5e94d6bfd86412816c)

## 2026-12-28 · RUN002 / CP37-D · TL17-AX · Анализ времени показа, задержек и перекрытий

Для локального повтора использовать tests/run002-tl17/metrics-test.py. Live №120 проверяет упаковку AO. Следующая проверка нативного транспорта YUV.

[Материалы](experiments/run002/evidence/TL17-AX/) · [Родитель f6aa315b](https://github.com/Cadiocto/Haiku-GPU/commit/f6aa315bc24fdad4afd9e382afeb1e5df78d58bc)

## 2026-12-28 · RUN002 / CP37-D · TL17-AW · Закрепление двух кадров и исправление сборки BufferLab

Live №120 на AO. Повтор локальной квалификации через bash experiments/run002/run-host-tests.sh и bash experiments/run002/run-bcs0-host-tests.sh. Следующая проверка tests/run002-tl17/metrics-test.py.

[Материалы](experiments/run002/evidence/TL17-AW/) · [Родитель 6b74819b](https://github.com/Cadiocto/Haiku-GPU/commit/6b74819bb8d201cd23582e37355d4d40587114af)

## 2026-12-28 · RUN002 / CP37-D · TL17-AV · Изолированный EGL-клиент для нативной сборки

Live №120 на AO. Для компонента нативный шаг bash experiments/run002/rcs/build-iris-client.sh "$PWD/os-full" "$PWD/out/native-iris" после build-native.sh. Дальше проверка памяти двух кадров.

[Материалы](experiments/run002/evidence/TL17-AV/) · [Родитель b8ca0d5d](https://github.com/Cadiocto/Haiku-GPU/commit/b8ca0d5d7d82d0a7cd11a81b6ec0d4c0cd6c6543)

## 2026-12-28 · RUN002 / CP37-D · TL17-IPC · Декодирование и композиция в разных процессах

№120 на AO. Следующая проверка закрепления полноразмерных буферов и жизни владельца через FrameDmaPlan.h. Транспорт Haiku в разработке.

[Материалы](experiments/run002/evidence/TL17-IPC/) · [Родитель 6b34c142](https://github.com/Cadiocto/Haiku-GPU/commit/6b34c142b788804dd6337f1f9a68d3f39adecd48)

## 2026-12-28 · RUN002 / CP37-D · TL17-AU · Сверка отчёта, ранней загрузки, маршрута и syslog

Live №120 на AO. Проверять командой python3 -B tests/run002-tl17/session.py "$CAPTURE" --profile joined --expected-build "$BUILD" только для соответствующего профиля. Дальше проверка обмена YUV.

[Материалы](experiments/run002/evidence/TL17-AU/) · [Родитель ee1b1577](https://github.com/Cadiocto/Haiku-GPU/commit/ee1b15776ee9e2328f057f64650dd8a6d55deb76)

## 2026-12-28 · RUN002 / CP37-D · TL17-AT · Реальная идентификация экрана EGL и контрольная сцена GL

№120 на AO. Для проверки сеанса требуется tests/run002-tl17/session-test.py. Для Mesa остаётся системный транспорт GEM, EXECBUFFER2 и синхронизации.

[Материалы](experiments/run002/evidence/TL17-AT/) · [Родитель 87ff4f8d](https://github.com/Cadiocto/Haiku-GPU/commit/87ff4f8d147fc498c5800f40bac446ccca892a00)

## 2026-12-28 · RUN002 / CP37-D · TL17-AVCROP · Обрезка кадра NV12 и P010

№120 на AO ещё в работе. Следующий тест bash tests/run002-iris/check.sh, источники и команды в TL17-AS. Аппаратный импорт требует владельца общих поверхностей.

[Материалы](experiments/run002/evidence/TL17-AVCROP/) · [Родитель 50af6348](https://github.com/Cadiocto/Haiku-GPU/commit/50af6348cf99278cccedf423fddf3d83538b3892)

## 2026-12-28 · RUN002 / CP37-D · TL17-AS · Жизненный цикл страницы статуса RCS0

В работе Live №120 с AO. Следующий шаг проверяет область изображения в AvPlaneUpload.h через тесты media. Для RCS0 требуется подтверждённое нативное окно на 18 PTE.

[Материалы](experiments/run002/evidence/TL17-AS/) · [Родитель 2b093bee](https://github.com/Cadiocto/Haiku-GPU/commit/2b093beee32c651c405577e66eb2e6265502e82d)

## 2026-12-28 · RUN002 / CP37-D · TL17-AR · Диспетчер VLD и проверка MFX AVC

№120 проверяет упаковку AO. Следующая проверка RCS0 через bash tests/run002-rcs-window/check.sh. Для VCS требуется реальный владелец, см. render/RenderMediaSession.h.

[Материалы](experiments/run002/evidence/TL17-AR/) · [Родитель 082a56b3](https://github.com/Cadiocto/Haiku-GPU/commit/082a56b375daf4ce0cf30270c97f02b9b8ad575b)

## 2026-12-28 · RUN002 / CP37-D · TL17-AQ · Прокрутка app_server и ограничение синхронного пути

Проверить нативные вызовы prepareScroll, advanceScroll и tryBlt через boot/verify-live-desktop.py. Общая публикация цепочки после объединения с AR и AS. №120 относится к AO.

[Материалы](experiments/run002/evidence/TL17-AQ/) · [Родитель 8ed6d896](https://github.com/Cadiocto/Haiku-GPU/commit/8ed6d89684a1caed5f6d3dc90c6c503ad2eff168)

## 2026-12-28 · RUN002 / CP37-D · TL17-AP · Общий загрузочный владелец и сокращение проверок дескриптора

№120 на родителе, run 52329209164. Следом сверить на объединённой ревизии bash tests/run002-m2-live/check.sh --joined и профиль push в n150-live.yml. Нужны независимые права на рабочий вывод после завершения загрузочной серии.

[Материалы](experiments/run002/evidence/TL17-AP/) · [Родитель e6db5466](https://github.com/Cadiocto/Haiku-GPU/commit/e6db546671934ae180305effc87a01b15d74fff9)

## 2026-12-28 · RUN002 / CP37-D · TL17-AO · Сверка двух уведомлений ISC в Live

После push проверить новый запуск по SHA, командой gh run list -R Cadiocto/Haiku-GPU --branch fix/intel-extreme-n150. В BCS0-ESP-VERIFY.log сверить ISC_MEMBER и RUNTIME_CLOSURE. Параллельно готовить профиль единого владельца в NativeRenderService.cpp.

[Материалы](experiments/run002/evidence/TL17-AO/) · [Родитель abb2f3c9](https://github.com/Cadiocto/Haiku-GPU/commit/abb2f3c9f962850b7223fbffdf7f85ff12dff4ed)

## 2026-12-28 · RUN002 / CP37-D · TL17 NEXT · Передача исполнителю

Возобновить с вершины fix/intel-extreme-n150. Первый шаг из корня проекта в чистой копии — `git apply --check experiments/run002/evidence/TL17-NEXT/isc/TL17-LIVE119-ISC.patch›. Проверить и интегрировать исправление упаковки, повторить `python3 -B tests/run002_live_closure.py -b› и довести новый Live до конца. Параллельно обеспечить реальный старт и удержание n150_render, полноразмерные поверхности в app_server, RCS0/Iris и VCS/Media Kit.

[№119](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52314545429) завершился на ISC, готовый образ не выдан. [№17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52317349844) завершился успешно. Артефакты сверены. Оба задания закончены. Не повторять те же ревизии без изменений. В проверенном срезе нет нового физического запуска. При дальнейшем продвижении вести все четыре журнала, сохраняя актуальные команды, SHA и run ID.

[Протокол и продолжение](experiments/run002/evidence/TL17-NEXT/README-RU.md) · [16 разделов](experiments/run002/evidence/TL17-NEXT/01-AGENT-RU.md) · [Версии](experiments/run002/evidence/TL17-NEXT/02-STATE-RU.md) · База [0b9d4b10](https://github.com/Cadiocto/Haiku-GPU/commit/0b9d4b107419c7660adef28c8452b86b92690216), дерево `99f9bff7984a5f2e9d742aac0011fe2850674c0b›.

## 2026-12-28 · RUN002 CP37-D TL17 · После показа в Xvfb сверены 44 кадра рабочего стола и видео

Следующая проверка по задаче владельца — реальный сеанс n150_render до первого запроса app_server, полноразмерные поверхности, нативный Iris и VCS. Сохранить изменения AL, AM и обработку обрезки caf00efd.

[Задание и приёмка](experiments/run002/evidence/TL17-OWNER-GOAL.md) · База 2d957aadefbbe428186b747d90102951a28324cc · дерево 5a1ecd199f5cba54da53877f8762da3f4a2c88e1. [Проверка №8](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52318908160) · llvmpipe на CPU. Результат не меняет статус аппаратных испытаний.

## 2026-12-28 · RUN002 CP37-D TL17-AN · Проверка 4410 кадров и исправления цвета и возврата после повреждения

После начала №17 включить эти изменения в следующий Live и проверить нативную сборку декодера.

[Протокол](experiments/run002/evidence/TL17-AN/README.md) · База caf00efdbcb72b470fe958119b5106c94dce1bec · дерево 4fec67d8ba585c02560f903adca14570f27e9776. Live №119 (52314545429), компоненты №17 (52317349844) в общей очереди. Нужна проверка архивов после завершения. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Ускорение оболочки, OpenGL и видео на одном N150

Продолжить с нативного подключения app_server к владельцу полноразмерных буферов и передачи поверхностей до показа. Сохранены AL, AM и совместимость с тремя плоскостями. В AGENT описаны все этапы. Прочитать уточнение владельца ниже.

[Задание и приёмка](experiments/run002/evidence/TL17-OWNER-GOAL.md) · База 8939d2359bf9da8d15274e389a33dda4599c4643 · дерево 66abb4810d24881afd61fc1584af62711bbcd05f. Нативные компоненты №17 и Live №119 отслеживать по исходным SHA. Профиль №119 без службы n150_render. Физических запусков не было.

## 2026-12-28 · RUN002 CP37-D TL17-AM · Передача кадров через EGLImage и EGLSync

Нужны целевой транспорт Mesa и предоставление плоскостей по межпроцессному каналу. Xvfb №7 52318378709 проверяет совместимость AL.

[Протокол](experiments/run002/evidence/TL17-AM/README.md) · База ef1bcca021547a2d05ebedf0f151466ac8c4c112 · дерево 8454e6476d9ec4d08047f97f9333b0d9bad4ee5d. Live №119 (52314545429), компоненты №17 (52317349844) в общей очереди. Нужна проверка архивов после завершения. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AL · Кадры FFmpeg в GL-композиции без промежуточного RGB

Передача в GL проверена в одном процессе. Для нативного предъявления нужны владелец, межпроцессная выдача кадров и Iris.

[Протокол](experiments/run002/evidence/TL17-AL/README.md) · База ef86779c5d4745d4b69f1915fcad26a8b819fe33 · дерево ea3f4279c53c3ab7b9bf3088f414bf2e41b7a264. Live №119 (52314545429), компоненты №17 (52317349844) в общей очереди. Нужна проверка архивов после завершения. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AK · Нативная проверка четырнадцати объектов и обоих исправлений FFmpeg

Отправляется повтор компонентов на родителе с обоими исправлениями. Проверить идентификатор по SHA этого коммита, архив, media и доказательства.

[Протокол](experiments/run002/evidence/TL17-AK/README.md) · База 7c88146ce062d8e5e9d4d7e82ad8517b989d6cd2 · дерево 2d208dccc8ae1ec521e7921ea94397961cc74166. Live №119 (52314545429, 89b043b3) выполняется с прежним декодером. Нового физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-AJ · Проверка выделения памяти FFmpeg после ошибки в №16

К повтору нативного задания готовы обе коррекции AF и AJ. Запустить изменением integration.

[Протокол](experiments/run002/evidence/TL17-AJ/README.md) · База 6752c3e02eec8dfb9403a4ea71bd1c7abaf634df · дерево 01cbc60c72d481db6ea0ec6267539ac79307f197. Live №119 (52314545429, 89b043b3) выполняется с прежним декодером. Нового физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-AI · Зависимые списки полного кадра и сборка кольца BCS0

Получены хвосты кольца. Следующий шаг — нативный архив и проверка символов, затем подключение отдельного владельца двух поверхностей.

[Протокол](experiments/run002/evidence/TL17-AI/README.md) · База a16a8c223c8e48673fa2fef5c98f1055bb1d036c · дерево 72dc4ec54b59dcdd7cc72ccb000ff37bf2c7129c. Сохранены параллельные 4cfdbe38 и a16a8c22 с GL. Xvfb №6 (52316006179) проверен, 22 кадра llvmpipe. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Проверка общего окна и видео прошла на программной Mesa

[Результат и следующий шаг](experiments/run002/evidence/TL17-DESKVIDEO/README.md) · [Xvfb №6](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52316006179). Исходный код 4cfdbe38eee1a121780d625567d12f27bdae639b. В каждом из двух режимов сверены 22 кадра, включая четыре H.264 1080p, и 50 688 000 пикселей.

Приоритет владельца — реальная отрисовка рабочего стола и видео на GPU. Подключить нативный путь RCS/Iris к app_server и передать NV12/P010 из Media Kit до CPU-преобразования в RGB. Аппаратный показ и аппаратный декодер подтверждать независимо. Реальный показ на N150 и VCS остаются открытыми. Физических действий нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Приоритет владельца — вывод рабочего стола и видео через GPU

[Модуль и контракт](experiments/run002/research/tl17-window/present/README-RU.md). Основание 9d8768807bca830a761f5afeb60c87113e9f8fe8, дерево 29621ab7a88de47cde518c317f38a1875258ae8b. В отдельном модуле GL реализованы совместная отрисовка, масштабирование, учёт перекрытий и поворот 90°/270° без промежуточного чтения RGB.

Следующему исполнителю совместить нативный display owner и службу до READY, передавать NV12/P010 до преобразования в B_RGB32 и присоединить этот модуль к целевому Iris. Подтвердить реальную работу RCS и показ, затем VCS. Сохранить RC2, поворот и VT-d. Сборки Live и компоненты этим изменением не затронуты. Физических действий нет.

## 2026-12-28 · RUN002 CP37-D TL17-AH · Приём и проверка одного H.264 High IDR до отправки VCS

Валидация IDR работает из закрытых копий. VCS не запускался. Нужны построение команд, размещение и доказательство вывода.

[Протокол](experiments/run002/evidence/TL17-AH/README.md) · База 6223f9398ed4b236f4d429ae7fa08573852456e0 · дерево f72a48fadabc5b3b186478b819b1732d705e6d85. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AG · Отдельное окно GGTT и возврат RCS0

Далее собрать NativeRcsWindow и NativeRcsDma в отдельном нативном архиве. Остаются реальный поставщик допуска, STOP и привязка движка к его HWSP.

[Протокол](experiments/run002/evidence/TL17-AG/README.md) · База b6c74b544b771cf1fe4dca4fc86a0afb53b18d2b · дерево 6e9c65cd453ec42f8bb11738178dfbed6214c0b1. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AF · Исправлено объявление ioctl в нативной DSO libva

Не считать №15 успешной. В очередном запуске компонентов повторить --vld и --decoder, скачать и перепроверить ELF.

[Протокол](experiments/run002/evidence/TL17-AF/README.md) · База 89b043b30e98fb332adb7e43d5294c5741978022 · дерево b252f89252a9dacacdde7a66888991f300d94251. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AE · Объединены изменённый app_server, MediaPlayer и плагин FFmpeg

После этой публикации проверить очередь Live. №15 (52308566481) завершился на сборке отдельной DSO, ioctl не объявлен в renku_iHD.cpp. №16 (52311610647) уже запущен с предыдущим заголовком. Исправить подключение заголовка в DSO. В Live используется штатный плагин с CPU, DSO из отдельной сборки в него не входит.

[Протокол](experiments/run002/evidence/TL17-AE/README.md) · База 6165f6b858866e864c58cbe01e71755eecfdb79e · дерево 8c7babc78e0f2b5125897662d16989a8fb6d5987. Физический запуск нового образа не выполнялся.

## 2026-12-28 · RUN002 CP37-D TL17-AD · Двойная проверка адресов двух полноразмерных буферов

Обнаружено ограничение существующего владельца. Он выдаёт 2 МиБ, тест крупного режима требует 20 МиБ. Для загрузочного профиля сохранён ограниченный допуск.

[Протокол](experiments/run002/evidence/TL17-AD/README.md) · База 986c330cf50336c8edaba21122b724e365df7a70 · дерево 4b2d158949dec9dac42f0593375fc7322af4dc7f. Live №118 и Xvfb №5 (52311610618) проверены. Компоненты №15 (52308566481) в работе, №16 (52311610647) в очереди. Нового физического результата нет.

## 2026-12-28 · RUN002 CP37-D TL17-AC · Отдельная страница завершения RCS в общей транзакции VT-d

Далее требуется независимое владение 18 адресами GGTT и собственный возврат RCS. Существующее разрешение BCS0 на семь адресов не расширялось. Full Host повторяется на фиксированной копии после изменения работающего сценария.

[Протокол](experiments/run002/evidence/TL17-AC/README.md) · База 3c7c6d4e03ff33efca8f81a74b35c519d0ffc5e2 · дерево 344ea295f8a1bc722fa3b017ab100a6f001c0d1b. Live №118 и Xvfb №5 (52311610618) проверены. Компоненты №15 (52308566481) в работе, №16 (52311610647) в очереди. Нового физического результата нет.

## 2026-12-28 · RUN002 CP37-D TL17-AB · Проверка сдвига полного кадра после возврата BCS0

После начала №16 отправить объединённый Live. Прежние образы проверять классификатором своего BUILD. Новому требуется frame_ram, без допуска к дополнительным операциям GPU.

[Протокол](experiments/run002/evidence/TL17-AB/README.md) · База 1b847f306548f40042ab456fdb96393f6b8b134f · дерево cf68ab5e4baf88259bf919f3e8a2a17dd128d362. Live №118 и Xvfb №5 (52311610618) проверены. Компоненты №15 (52308566481) в работе, №16 (52311610647) в очереди. Нового физического результата нет.

## 2026-12-28 · RUN002 CP37-D TL17-AA · Запрошена нативная проверка декодера и общего источника видео

Проверить два запуска по этому SHA. В очереди n150-build перед компонентами находится №15 (52308566481). Дождаться начала следующей нативной сборки до отправки Live.

[Протокол](experiments/run002/evidence/TL17-AA/README.md) · База df9f0d13a693330169090f7e6e5e31e2fc41e19e · дерево ecae614d3920d8b3bb9298c07975dd6098b0ae7e. Новые ID фиксируются по получении ответа Actions.

## 2026-12-28 · RUN002 CP37-D TL17-Z · Встроено преобразование YUV в AVCodecDecoder Media Kit

Запустить сборку изменённого плагина и проверку его нативного ELF. Повторить оконную проверку с общим циклом клипов.

[Протокол](experiments/run002/evidence/TL17-Z/README.md) · База 07d1a22ff53cdb60c6b61dc2b546c840dd112921 · дерево d0e6a741db0249ee745f2480c41ea5037c1c3ce0. Live №118 принят по программным проверкам. №15 (52308566481) на более раннем SHA в работе. На N150 запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-Y · Проверен Live №118 с новым app_server

Live №118 (52307367994) завершён. Компоненты №15 (52308566481) в работе. Подготовить сборку обновлённого AVCodecDecoder и затем Live с изменениями BCS0.

[Протокол](experiments/run002/evidence/TL17-Y/README.md) · База 948f265fecd96cbdd9e3321671bc52ef4fd15988 · дерево 505598b0aa7c8457ba2bfd459188fdf307f836ac. Перед физическим запуском необходимы отдельная приёмка и решение владельца.

## 2026-12-28 · RUN002 CP37-D TL17-X · Закрытые полноразмерные поверхности и пакеты Copy/Fill

Следующий шаг — включить проверку полноразмерной RAM-сцены после безопасного возврата короткого профиля. Большие аппаратные BO требуют движения за пределами двух буферов по 8 КиБ.

[Протокол](experiments/run002/evidence/TL17-X/README.md) · База e8441a72b5497897592351396b5fcb7559d7d82c · дерево cf9a14eab26ff128b05703485d55c849efc60180. Live №118 (52307367994) SUCCESS. Проверка образа продолжается. Компоненты №15 (52308566481) в работе. На N150 запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-W · Сверка исполняемого образа RCS с Mesa Gen12

Следующая нативная проверка компонентов должна использовать новый RcsStage. №15 стартует на 57642e62, эта правка в неё не входит.

[Протокол](experiments/run002/evidence/TL17-W/README.md) · База 107d34a6df1656aa96342f26561cc311e2fef696 · дерево b11b851bafb064a5facc534daff23ac863af1e2f. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-V · Сокращены повторные проверки BCS0

После №118 и запуска №15 включить изменения в следующий объединённый Live. Продолжается Full Host. Xvfb №4 (52309689856) завершён и сверен по артефакту 18055084878.

[Протокол](experiments/run002/evidence/TL17-V/README.md) · База 0d70888bda3ff2a5f1ce3c9ea35a07578d561e42 · дерево 8c8e05eb8529006e766ce714d6be39f6789c1951. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-U · Ускоренное преобразование кадров 1080p и поворот SSE2

Проверить нативную сборку с новым заголовком и последующее использование преобразователя до RGB в декодере. Xvfb №4 запущен (52309689856).

[Протокол](experiments/run002/evidence/TL17-U/README.md) · База 09c881bdc9a59796dbd638e6d2d5d39bf2d3e4da · дерево 347348c8793caf7bad38b392c3f5d97ae40b474d. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-T · Исправление подготовки клипов Xvfb

Проверить повторный N150 software window reference, затем source.txt, SHA256SUMS, window.log, composite.log и gl.csv.

[Протокол](experiments/run002/evidence/TL17-T/README.md) · База 62c3f385513fe8fb66f7b63e9d3aef57e6c1f3d7 · дерево 8ca083ca0e65f553cb01cf7f130c0757ea808f47. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-S · Пакеты через три границы аппаратного тега

После последнего close новый клиент блокируется одноразовым провайдером. Следующее действие — исправить отдельный генератор клипов в research/tl17-window/clips.sh. Xvfb №3 (52309034421) проверил 96 кадров, затем остановился на ./transport, rc=127.

[Протокол](experiments/run002/evidence/TL17-S/README.md) · База 7d3cd9ca78cb53be0130b5baa44293975fa09162 · дерево 89366ea1dfc481252c0899bc7a46641a64b76dfc. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-R · Оконная проверка поворота и передачи кадра

Проверить последний N150 software window reference, SHA, source.txt, window.log и composite.log. Команда на рабочем X11-стенде — bash experiments/run002/research/tl17-window/check.sh.

[Протокол](experiments/run002/evidence/TL17-R/README.md) · База c55a03ac87ae0e1f355e98ad643df7d7bc92b6fa · дерево a4648cd3a253066b16d0df0efee2131b9179080d. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-Q · Обмен текстурами EGL с поворотом через GLsync

Следующая проверка — bash experiments/run002/rcs/test-gl-exchange.sh --window в Xvfb. Для Iris по-прежнему требуется нативная связь задания и поверхности с RCS.

[Протокол](experiments/run002/evidence/TL17-Q/README.md) · База 57642e621c851b82c85d98133781375123920282 · дерево 4391c60b20767dd38697e239eabe4bbfc29e323b. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-P · Совместная нативная проверка компонентов

Live №118 в работе. После публикации проверить очередь n150-build для компонентов, дождаться итогов, сверить DSO, app_server, статический архив, журнал и манифесты. Команда для хоста — python3 -B experiments/run002/evidence/TL17-P/check.py.

[Протокол](experiments/run002/evidence/TL17-P/README.md) · База b121e0131b4cb60a8b7fbcb09c6898adb560b493 · дерево 94283b57688a97d205ceaee6740d10792a32abad. [Live №118](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994) на 35b4b2c7. Физического допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-O · Транспорт VLD и исправления FFmpeg и libva

Live №118 в работе. Следом опубликовать нативную сборку компонентов и проверить verify-media.py с параметрами --player --vld. Команда и ссылки в протоколе.

[Протокол](experiments/run002/evidence/TL17-O/README.md) · База b05004836ca00101b0f0e229446865bf76d9cfac · дерево 34c6bde91c5c26cc283e4bf0087b7fc48145a913. В работе [Live №118](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994) на 35b4b2c7. Физического допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-N · RCS0, публикация ELSQ и подтверждение из HWSP

Идёт Live №118 [52307367994](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994) на 35b4b2c7. Для новых RCS и VA собрать компоненты одним следующим запуском. Повторить bash experiments/run002/integration/check-host.sh.

[Протокол](experiments/run002/evidence/TL17-N/README.md) · База 35b4b2c7c7faf9ce64c60a6f4f47ccf2d3b82f4c · дерево 1a54a48035645fd9b334fc2daf3d0c5c764cb9a4. Собирается Live №118, RCS в его автозапуск не включён. Аппаратного допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-M · Подготовка кадров и интеграция app_server в Live

После push проверить новый Live по SHA. Команда для повторения — bash tests/run002-m2-desktop/check.sh PIN. Следом отдельные компоненты RCS и VA в общей очереди.

[Протокол](experiments/run002/evidence/TL17-M/README.md) · База f8ca8afea2a6387e60c5334825b166b1ec11a403 · дерево 8de2dbd5834dfddceeb3eb41d530199fc8d3ce0c. Результата нового Live пока нет. Автозапуск только M2. Физического допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-L · Побайтовая проверка Live №117

Действующих новых сборок на 93b1382 нет. Далее интегрировать очередь app_server и проверить изолированные компоненты. Повторить bash tests/run002-m2/check.sh --all.

[Протокол](experiments/run002/evidence/TL17-L/README.md) · База 93b13829809a27d677a638ad5dade1b60e2a7f6b · дерево e2706b485ec35892062b75727e454b312e8ba2b8. Профиль TL17_M2_BATCH4. Допуска на загрузку нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Продолжение после K · №117, компоненты №14 и окно №2 успешно

[Точка восстановления](experiments/run002/evidence/TL17-RESUME/README.md) · [16 разделов исполнителю](experiments/run002/evidence/TL17-RESUME/01-AGENT-RU.md) · [Live №117](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52293817883) · [Компоненты №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52296141984) · [Xvfb №2](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52301284564)

Сначала сверить три ZIP командой check-ci.py из TL17-RESUME. Сохранить №117 под его BUILD. Сверить байты ISO и продолжить большие поверхности в app_server, начиная с прокрутки уникального кадра. Параллельно развивать RCS/Iris и VCS/MediaPlayer. Повтор тех же сборок без изменения входов не требуется.

Проверка эксплуатации №117 на Chuwi не проводилась. Физического допуска нет. RC2, поворот и VT-d сохранены.

## 2026-12-28 · RUN002 CP37-D TL17 · Проверка тимлида после TL17-K

Основание 9ad814f7c9fc0d15b9ff6d6fe1f6ad67715f8fa9, дерево 393d1f419c0a4f7007a45c52829d657657c06662. Live №117 собран на a8926e805e5b8804ea036a076e5a69f46060e57b. В диагностике 18052620340 обе серии прошли prior fixture 9 с TABLE_ROUTE_LOST. Нативный app_server TL17-G отсутствует в №117. Разрешение на физическую загрузку не выдано.

[Независимая сверка кадров](experiments/run002/research/tl17-window/README.md). На Linux python3 -B experiments/run002/research/tl17-window/audit-frames.py experiments/run002/evidence/TL17-K/egl-samples.csv --controls дал rc=0. Проверены 224 строки, 10 искажений отклонены. Все 7 клипов сгенерированы локально. Проверки окна и composite локально остановлены из-за недостающих заголовков EGL/GL и Xvfb. Запрашивается отдельный программный Xvfb в Actions для проверки полного кадра. Затем сверить gl.csv и результаты нативной очереди. Без изменений кода драйвера, Live и RC2.

## 2026-12-28 · RUN002 CP37-D TL17-K · Программный OpenGL в совместной сцене

Подтверждена проверка Xvfb №1 на d92b7f1e, run 52297666435, артефакт 18052035401, SHA-256 e252c37f48d45fa078020496c3f1d6253fc6428dbf70f2165f5b9bb719b56063. Вне экрана и в окне 64 обмена, после swap считаны и сопоставлены 393 216 RGB пикселей окна. Mesa 25.2.8 llvmpipe. Дополнительно локальная общая сцена прошла 112 декодированных кадров, 112 реальных отрисовок треугольника OpenGL и 224 поворота 1200×1920. Команды BCS0 воспроизводит модель.

Далее — проверить полный кадр в окне на Xvfb. Нативные сборки продолжаются последовательно. Рабочая установка без изменений.

[Протокол и проверки](experiments/run002/evidence/TL17-K/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-J · Отдельная проверка EGL и Xvfb

Сценарий 1625022d и инструкция опубликованы отдельно от нативных сборок. Запрошен контрольный прогон без передачи GPU. Виртуальный экран работает только с Mesa llvmpipe.

Далее — сохранить архив проверок с привязкой к SHA и фактическому renderer. Дождаться нативных сборок.

[Протокол и проверки](experiments/run002/evidence/TL17-J/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-I · Программный OpenGL и независимая проверка окна

Контрольный pbuffer Mesa прошёл 64 обмена, четыре набора вершин и проверки полей при шаге 4800. Собран отдельный исполняемый файл для окна X11. Локальный Xorg не создал сокет дисплея, поэтому оконный сценарий вынесен на программный Xvfb в GitHub Actions. Путь Live и нативные сборки остаются без изменений.

Далее — запустить проверку окна через отдельное изменение только в research. Дождаться Live №117 и компонентов №14. Оконный llvmpipe не заменяет Iris.

[Протокол и проверки](experiments/run002/evidence/TL17-I/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-H · Нативные компоненты №13 и повтор 13 440 кадров

Actions 52292187152 №13, попытка 1, успешно. BUILD 7108811e8318ff96f207479bec6f9b91a524ff30, артефакт 18051195893, 4 475 400 байт. SHA-256 a6b74b6f25a68bee9262db3f9442b1a4010b234dc047052e3e38dfe1c19a554e. Повторно проверены все 111 файлов staging, входы проигрывателя, ELF и статические вызовы. Live №117 уже выполняется. Следующая проверка компонентов нужна для нового пути app_server из 7556436e.

Далее — дождаться готового Live и следующей нативной сборки в общей очереди. Сопоставить новый desktop-routes.txt с извлечённым app_server. Показ на Chuwi остаётся за пределами программной проверки.

[Протокол и проверки](experiments/run002/evidence/TL17-H/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-G · Ограничение синхронной работы в app_server

На входе DesktopQueue::tryBlt три узкие полосы теперь требуют 3 отправки вместо 84. Полная заливка требует одного подтверждения, затем 1139 фрагментов копирует CPU. Прокрутка с уникальными пикселями 1919×1199 в обе стороны проходит на CPU без 1140 синхронных обращений на каждый сдвиг. Большие аппаратные поверхности остаются открытым пунктом.

Далее — сверить нативный путь полосы в отдельном app_server и воспроизвести проверку готового ISO. Проверки на устройстве только после приёмки конкретного образа и решения владельца.

[Протокол и проверки](experiments/run002/evidence/TL17-G/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-F · Исправление после №116 и дополнительный контроль изображения

Сборка №116, запуск 52291963177, BUILD 912090ef35c002e6ee767f38c28278697d6fb4b6, остановлена на Stage 1 при сравнении размера внутреннего PinnedCopyMemory. Образ отсутствует. Обе величины теперь зафиксированы отдельно. Равенство всех публичных байтов, предел 4096 и отрицательный контроль старой рамки сохранены. Измеритель не вызывает часы между проверкой и записью, а также до posting read. Устранена устаревшая маска пикселей при прерывании серии.

Далее — дождаться компонентов №13, затем нового Live в той же очереди. Никаких физических действий.

[Протокол и проверки](experiments/run002/evidence/TL17-F/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-E · Семь клипов в общей сцене с поворотом

Модель обработала 112 кадров из семи потоков и 112 синтетических наложений RCS. Служба приняла 1792 BLT за 112 LOAD. Сравнение каждого пикселя 1920×1200 после поворота 90° и 270° в 1200×1920 при pitch 4800 прошло 224 раза. Изменение поколения или отсутствие готовности остановило 448 предъявлений. Целевой экран и акустика не участвовали.

Далее — дождаться обеих сборок. До приёмки конкретного SHA-256 и решения владельца на Chuwi ничего не запускать.

[Протокол и проверки](experiments/run002/evidence/TL17-E/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-D · Проверка изолированных нативных компонентов

Live №116 BUILD 912090ef35c002e6ee767f38c28278697d6fb4b6 запущен в Actions 52291963177, попытка 1. Вторая сборка сериализуется с ним через n150-build. Проверяются символы RcsEngineOwner, TiledRenderer::batch и реальный клиент --batch. Драйвер, app_server, MediaPlayer и worker строятся в отдельном checkout. Состав Live этим коммитом не меняется.

Далее — извлечь исходные артефакты обеих сборок и сверить SHA, загрузочный путь и набор символов. Целевой GPU, экран и A/V пока не измерены.

[Протокол и проверки](experiments/run002/evidence/TL17-D/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-C · Live 3+1 и интеграция 2D с проверками RCS

Кандидат сохраняет контроль №115 и выполняет ещё один пакет из четырёх BLT. Один захват, четыре LOAD, три Copy, четыре Fill, полное сравнение двух буферов и единый возврат. Новый ioctl 0x4e31350b, v2, 464 байта. Классификатор требует --tl17 и точный --expected-build. Установка, физический тест, видимый GPU, RCS и VCS в Live не разрешены этой записью.

Далее — проверить нативный Live и отдельно компоненты в очереди n150-build, сопоставить ELF, образ и ветку. При ошибке пересобрать после устранения причины.

[Протокол и проверки](experiments/run002/evidence/TL17-C/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-B · Пакеты BLT, смена поколений и подключение Media Kit

Драйвер принимает список 2–16 непересекающихся операций в закрытых буферах. В модели службы один захват, 6138 подтверждений и 24552 слова ELSQ, тег снова 1 на 2047 и 4093, восстановлены 7/7 PTE и DMA, изображение совпало. Проверены отказы по обе стороны границ. MediaPlayer подключён к worker через синхронный вызов, MEDIA_QUERY возвращает ноль кодеков при BCS-only.

Далее — проверить пакет через app_server, первую причину отказа отдельно от закрытия и единственный Live с отдельной квитанцией пакетного задания.

[Протокол и проверки](experiments/run002/evidence/TL17-B/README.md)

## 2026-12-28 · RUN002 CP37-D TL17-A · Стоимость проверки дисплея и PCI

Контроль №115 сохранён. На четырёх успешных конфигурациях по три задания один raw под защитой владельца проверяет поверхность, свежую пару снимков PCI и оба режима допуска. За descriptor → load число pciLease.check снизилось с 4010 до 1642, за submit → poll с 4719 до 1937. Отдельные проверки PTE, питания, допуска перед записью и предел 90 000 мкс сохранены. Время на N150 ещё не измерено.

Далее — совместить пакетный BLT, длинную серию и возврат. RC2, поворот и VT-d остаются обязательными.

[Протокол и проверки](experiments/run002/evidence/TL17-A/README.md)

## 2026-12-28 · RUN002 CP37-D TL17 · четыре стенда и единое задание исполнителю

[Проверки тимлида](experiments/run002/evidence/TL17-START/README.md) · [16 разделов](experiments/run002/evidence/TL17-START/01-AGENT-RU.md) · [Результат №115](experiments/run002/evidence/TL16-OWNER115.md). База 09d0af8ef4e8bedf26f6568d8dc284f172f2b4cc. На N150 подтверждены три операции BCS0 вне экрана. Допуск №115 использован.

При восстановлении сначала запустить из чистого корня bash experiments/run002/evidence/TL17-START/check.sh. Затем профилировать реальную стоимость отправки и исправить отказ №2047 через весь сервис. Вместе с пакетными 2D развивать вывод, RCS, Iris и видео. Следующая передача — единый проверенный кандидат Live и раздельная приёмка результатов.

Рабочий драйвер и RC2 не менялись. Новая сборка и физический запуск в TL17-START не проводились. Решение о запуске следующего ISO принимает владелец после независимой приёмки.

## 2026-12-28 · RUN002 CP37-D TL16 · №115 HARDWARE_PASSED · три последовательных задания BCS0

[Протокол испытания владельца](experiments/run002/evidence/TL16-OWNER115.md). BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Fill A → Copy A в B → Fill A вторым цветом, 3/3, PTE 7/7, DMA восстановлен, изображение совпало. Разовый допуск использован.

Далее — профилировать участок descriptor → load и проверить пакетную обработку 2D с корректным переходом между поколениями. Перезагрузка №115 не требуется.

## 2026-12-28 · RUN002 CP37-D TL16 · №115 принят для одной диагностики, физический M2 ожидается

[Решение тимлида](experiments/run002/evidence/TL16-TL115/README.md) · [владельцу](experiments/run002/evidence/TL16-TL115/owner/START-RU.txt). GO на одну загрузку Live USB с включённым VT-d на Chuwi MiniBook X N150 без установки. BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. SHA-256 ISO 075fd3925cd67ca3216fa1adfc0cfdaf507c2585e2a612d2c7e2bc5c4916bc7f.

Следующий шаг — получить оригиналы EARLY, RUN002, ROUTE и полный syslog одной сессии, сверить анализатором TL16-J и вручную проверить три времени submit → proof, теги 1, 2, 3 и возврат. Решение о запуске принимает владелец. При неполном результате не повторять загрузку.

## 2026-12-28 · RUN002 CP37-D TL16-J · Live №115 и компоненты №12 готовы к независимой проверке. M2 на N150 ожидает решения

M1 №114 подтверждён на N150. Для M2 отдельный Live №115 на 9ad0f05dcd3e12467e18aa602063db869a74b940 прошёл статическую проверку и USB-копию в QEMU со сторонней VGA, без DMA и команд. ISO SHA-256 075fd3925cd67ca3216fa1adfc0cfdaf507c2585e2a612d2c7e2bc5c4916bc7f. Изолированные компоненты №12 на 85d560de8085e3ed60722968228dd74438a4fa63 прошли компиляцию, проверку 109/109 входов, восьми целей, мультимедиа и 45 связей по ELF. Установка и загрузка на Chuwi остаются на HOLD. Аппаратные повторные задания, рабочий стол, Iris и VCS пока не подтверждены.

Далее — тимлиду независимо сверить образ, квитанции и протокол TL16-I. В случае приёмки владельцу отдельно решить вопрос единственного физического опыта. Дальнейшая работа требует нового поколения после 2046 тегов и сокращения числа LOAD на кадр.

[Протокол и проверки](experiments/run002/evidence/TL16-J/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-I · Live №115 прошёл программную квалификацию, физический статус HOLD

BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940, run 52273844591 attempt 1 job 161657124070, SUCCESS. Оригинальный ISO 323813376 байт, SHA-256 075fd3925cd67ca3216fa1adfc0cfdaf507c2585e2a612d2c7e2bc5c4916bc7f. Подтверждена регистрация отчёта M2 и наличие одного владельца упражнения в ELF. USB-копия в OVMF/TCG со стандартной VGA дала NOT_RUN, GPU NONE, DMA NOT_STARTED. Физически проверен только M1 №114.

Далее — завершить отдельную проверку компонентов №12 и передать единый комплект независимому тимлиду. Запуска на ноутбуке нет.

[Протокол и проверки](experiments/run002/evidence/TL16-I/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-H · Профиль каждой подачи M2 и воспроизводимый опыт

В четырёх вариантах старта для каждого Fill и Copy число вызовов Platform46d4.raw внутри submit снижено с 1615 до 1391. Сохранены 18 пар enter/leave. Исследованы 480 строк с разбивкой по 20 участкам. Время физического задания по этим счётчикам не выводится. Порог 90000 мкс сохранён. Live №115 прошёл Stage 1–3. Изолированная сборка №12 ожидает своей очереди.

Далее — получить результаты нативной сборки и USB-копии, сверить материалы до предложения конкретного испытания.

[Протокол и проверки](experiments/run002/evidence/TL16-H/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-G · Изолированная сборка всех изменений TL16

Добавлены обязательные проверки NativeRenderService v2, клиента, вызовов app_server, счётчиков композитора и функций VA. Пакеты FFmpeg n6.1.5 проходят отдельный путь с Linux-моделью VA перед нативной линковкой. У этой сборки отдельное дерево RenkuOS, загрузка и установка исключены. На GitHub активен только Live №115 на 9ad0f05d, этот коммит ставит в очередь только компоненты.

Далее — сверить фактические сборки, загрузочную копию в QEMU, образы, ELF и квитанции.

[Протокол и проверки](experiments/run002/evidence/TL16-G/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-F · Проверка пула VA и семь потоков FFmpeg

Исправлены приём повторных и недействительных идентификаторов и потеря принадлежности кадра после ожидания. Для FFmpeg 7.1.6 исправлена пустая таблица целей. Семь потоков дали 112 отправок VLD в модель, 105 отдач в память, 7 преднамеренно поздних кадров, возврат 124/124 поверхностей. Отдельно проверены программные кадры 1920×1200 с поворотом. Физических замеров VCS, вывода, синхронизации звука и видео нет.

Далее — в изолированной сборке проверить потоки и реальные методы декодера на основной ревизии FFmpeg n6.1.5 и проверить ELF MediaPlayer.

[Протокол и проверки](experiments/run002/evidence/TL16-F/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-E · Передача сеанса READY и независимая проверка трёх квитанций

В изолированном n150-render-client добавлен явный режим --desktop-window. У проверенного сеанса другой клиент получает собственную ссылку. После закрытия первого клиента второй успешно выполнил Fill, после закрытия последнего произошёл один возврат. Обычный запуск, отсутствие второго клиента и прерывание также проверены. Усилена внешняя проверка отчёта. Модельный результат с третьим тегом 4 раньше ошибочно принимался. Теперь требуются точно 1, 2, 3 и совпадение prepare с журналом ядра. В Live №115 включён фиксированный загрузочный клиент TL16-B, без режима рабочего стола.

Далее — проверить полный и изолированный наборы в чистых деревьях на точных ревизиях. Для анализа будущей физической сессии использовать актуальный classify-candidate.py.

[Протокол и проверки](experiments/run002/evidence/TL16-E/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-D · Проверка чтения RCS и разделяемые контексты OpenGL

Закрыта частичная запись результата при позднем отказе владения RCS. Снимок хранится в объекте до окончательной проверки страниц, кольца, квитанции и пикселей. В 68 отрицательных случаях выход не изменён. OpenGL 4.5 на Mesa 25.0.7 llvmpipe проверил 64 обмена между контекстами и строки 4800 байт. Устройство RCS и Iris не активировались.

Далее — проверить нативные объекты в составе независимой сборки компонентов и продолжить видео.

[Протокол и проверки](experiments/run002/evidence/TL16-D/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-C · Повторное использование плиток и замеры композитора

Настоящая служба и модель устройства за один сеанс провели 1783/1783 LOAD, Copy 1229 и Fill 554. После 240 команд и 16 BLT из методов графического стека возвращены DMA и 7/7 PTE, изображение совпало. На том же входе число ioctl сократилось с 13869 до 13423. Весь экран с повторяющимся фоном по-прежнему требует 1140 LOAD. Вывод на физическую панель и аппаратное ускорение рабочего стола не проверены.

Далее — нативная изолированная сборка с проверкой трассировки в app_server, без изменений RC2.

[Протокол и проверки](experiments/run002/evidence/TL16-C/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-B · Отдельная загрузочная серия M2

В staged Live выбран только Fill A → Copy A в B → Fill A вторым цветом. Отдельная запись версий, SID, три тега, пиксели и времена. Один возврат GGTT и VT-d. Модель загрузки и отчёта прошла 4 штатных и 3 случая порчи пикселей. Отклонено 269 изменений отчётов. Проверка №114 остаётся отдельной. Физический запуск M2 не согласован.

Далее — дождаться единственного запуска n150-offline-pipeline на этой ревизии и сверить артефакты.

[Протокол и проверки](experiments/run002/evidence/TL16-B/README.md)

## 2026-12-28 · RUN002 CP37-D TL16-A · Три последовательных BLT через NativeRenderService

Модель с настоящей службой, драйвером и клиентом прошла 4/4. На входе первая заливка прошла, затем Copy вернул B_NOT_ALLOWED (-6), chooseWindow=2 stale_grant. Теперь один захват, три разных задания, 12 слов, три LOAD, Fill ×2 и Copy ×1, полный контроль A и B, возврат 7/7, DMA RESTORED. Аппаратное подтверждение относится только к №114.

Далее — отдельный маршрут Live, проверка границ и отказов, профилирование и штатные проверки.

[Протокол и проверки](experiments/run002/evidence/TL16-A/README.md)

## 2026-12-28 · RUN002 CP37-D TL16 · M1 принят, M2 в разработке

[Протокол и тесты](experiments/run002/evidence/TL16-M2-START/README.md) · [16 разделов задания](experiments/run002/evidence/TL16-M2-START/01-AGENT-RU.md) · [физический №114](experiments/run002/evidence/TL15-OWNER114.md). В модели попытка подготовить второе задание на том же владельце M1 дала stale_grant. Публикация осталась одна, возврат PTE 7/7. Это отдельный отрицательный опыт. Разовый допуск №114 использован.

Начать с настоящего NativeRenderService в Linux-модели. В одном сеансе выполнить Fill A → Copy A в B → Fill A другим цветом, сравнить обе поверхности и подтвердить завершение каждого задания. Сохранить одноразовый M1. Запуск на устройстве для M2 ещё не согласован.

## 2026-12-28 · RUN002 CP37-D TL15 · Live №114 · M1 HARDWARE_PASSED

[Физический результат владельца](experiments/run002/evidence/TL15-OWNER114.md) принят. BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695. BCS0, один LOAD, Copy и Fill проверены, обе маски 3, PTE 7/7, DMA восстановлен, изображение совпало, закрытие без ошибок. Разовый допуск использован.

Следующий шаг M2 — измерить этапы отправки и подготовить повторяемые задания 2D в отдельной очереди. Сохранить одноразовый M1 как контрольную точку. Повтор №114 не нужен.

## 2026-12-28 · TL15 · GO на одну диагностическую загрузку №114 владельцем

[Независимая приёмка](experiments/run002/evidence/TL15-TL114/README.md) завершена. Chuwi MiniBook X N150, VT-d включён, Live USB без установки, автотест BCS0. Только ISO SHA-256 `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695. До приёмки HEAD c32f88d34dd3dbbae020a69a7ea87b28193a82be. №113 HOLD.

Следующий шаг — принять четыре файла одной сессии, сверить SID и BUILD по TL15-L. Повторная сборка не требуется.

## 2026-12-28 13:37 +0500 · RUN002 CP37-D TL15-L · локальная квалификация завершена, ожидается приёмка №114

[Live №114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) передан. SHA-256 ISO `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Автотест при загрузке, физического допуска нет. Отдельная [сборка компонентов №11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291) прошла проверку. [Протокол](experiments/run002/evidence/TL15-L/README.md).

Первая команда `python3 -B experiments/run002/evidence/TL15-L/verify-host.py`. Дополнительные прогоны №114 и №11 сейчас не требуются. Решение по образу за независимым тимлидом и владельцем. Если получены физические отчёты, разобрать одну сессию анализатором BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695 по команде из протокола. Точный SHA этой записи через `git log -1 --format=%H -- experiments/run002/evidence/TL15-L`.

## 2026-12-28 13:31 +0500 · RUN002 CP37-D TL15-K · сборка компонентов №11 успешно проверена

[№11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291) · попытка 1 · job 161596259926 · 8651ed25e5712256636a782c7545c795909b6afa. Скачан и проверен ZIP 18033458308, SHA-256 `4c1e08288cc0266e4a47ca76da648ac8580e437ee4f91d877a7051a6aedeb5ad`. [Протокол](experiments/run002/evidence/TL15-K/README.md).

Проверена связь исходников MediaPlayer с артефактом и изменением арифметики в ELF. Для повтора `bash experiments/run002/evidence/TL15-K/verify.sh "$ARCHIVE11" "$ARCHIVE10"`. Осталось сохранить локальные полные прогоны и CP35. Приёмка Live №114 отдельно.

## 2026-12-28 13:26 +0500 · RUN002 CP37-D TL15-J · длительный прогон NV12 и P010

На 8651ed25e5712256636a782c7545c795909b6afa проверена очередь видео, за 1 млн модельных тактов учтены все 330 722 билета. Прошли восемь проверок кадра 1920×1200 с программным декодированием. [Протокол](experiments/run002/evidence/TL15-J/README.md).

Завершён локальный BCS0 Host. Идут Full Host и нативная проверка [№11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291), попытка 1, job 161596259926. Проверить `gh run view 52255424291 --repo Cadiocto/Haiku-GPU`, затем артефакт и CP35. Сохранить полные логи.

## 2026-12-28 13:20 +0500 · RUN002 CP37-D TL15-I · начата нативная сборка отдельных компонентов

[Сборка №11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291) · SHA 8651ed25e5712256636a782c7545c795909b6afa · попытка 1 · [job 161596259926](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291/job/161596259926). При записи идёт компиляция. [Протокол](experiments/run002/evidence/TL15-I/README.md).

Для восстановления `gh run view 52255424291 --repo Cadiocto/Haiku-GPU`. При успехе проверить единственный артефакт с исходниками TL15-H. При отказе сначала проверить шаг и вывод компиляции.

## 2026-12-28 13:18 +0500 · RUN002 CP37-D TL15-H · реальные методы плеера в проверке компонентов

На базе ef44d60301ce975d67aadca178913526555bec8a добавлены проверки изолированных компонентов. Live №114 без изменений, физическая приёмка открыта. Тест при загрузке автоматический. [Протокол](experiments/run002/evidence/TL15-H/README.md).

Следом `git log -1 --format=%H -- experiments/run002/evidence/TL15-H` и проверка Actions push на этом SHA. Сверить артефакт с исходниками, ELF и манифестами. Повтор Live не нужен.

## 2026-12-28 13:15 +0500 · RUN002 CP37-D TL15-G · Live №114 передан, исправлена очередь MediaPlayer

[№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) из 1c27f76876d6bebe95b9ebdfbf89f17232224695 передан с ZIP проверки. SHA-256 ISO `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Автотест при загрузке. Независимая приёмка и решение владельца открыты. №113 HOLD. [Протокол](experiments/run002/evidence/TL15-G/README.md).

Завершены повтор M1, перенос исправления и проверка очереди. Сначала `bash experiments/run002/media/test-player.sh "$RENKU_SRC" --methods-only` на шести закреплённых исходниках. Следом добавить контроль в сборку отдельных компонентов, повторить статический разбор фактических выходов и сохранить полные Host/CP35. Точный коммит записи доступен через `git log -1 --format=%H -- experiments/run002/evidence/TL15-G`.

## 2026-12-28 12:58 +05 · RUN002 CP37-D TL15 · передача Live №114 исполнителю

[№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) · BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695 · основание TL15-F f903b441334af76eeced3098966a17a3d46c262a · [протокол передачи](experiments/run002/evidence/TL15-HANDOFF/README.md). SHA-256 ISO `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Независимая приёмка открыта. Автотест при загрузке. Физического допуска нет. №113 HOLD.

Сначала выдать владельцу RenkuOS-N150-BCS0-Live-114.iso и архив приёмки. Повторная сборка не нужна. Файл Haiku-GPU.bundle в комплекте отражает TL15-F. Проверь свежий HEAD перед продолжением. Следующая программная задача — проверить перенос эксперимента очереди MediaPlayer в нативные компоненты отдельно от M1.

## 2026-12-28 12:37 +05 · RUN002 CP37-D TL15 · F · Live №114 передаётся на независимую приёмку

[№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533), попытка 1, исходники 1c27f76876d6bebe95b9ebdfbf89f17232224695. Дважды проверен распакованный ISO 323 813 376 байт, SHA-256 `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Одинаковые извлечённые файлы и отчёты. Материалы в experiments/run002/evidence/TL15-114. Физических испытаний нет. №113 остаётся на HOLD.

Для повтора используйте offline/README.md в TL15-114 и точные архивы. После приёмки тимлидом решение о запуске принимает владелец. На старте упражнение автоматическое. До отдельного допуска не загружать. Последняя физическая точка №107, capture.csb при 0x7007 до LOAD.

## 2026-12-28 02:12 +05 · RUN002 CP37-D TL15 · E · завершены обе серии Host и сборка №114

Linux x86-64, GCC 14.2.0. Снимок 1c27f76876d6bebe95b9ebdfbf89f17232224695, дерево bdda828993f3d2db3789f4728d136109eed78899 чистое до и после проверки. [№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) завершён успешно, попытка 1. Источник, задания, команды и протоколы в evidence/TL15-E.

Сверить скачанные артефакты №114 с API, разобрать файлы из образа и повторить с чистого клона. Нативная сборка не является допуском к загрузке. №113 HOLD.

## 2026-12-28 02:04 +05 · RUN002 CP37-D TL15 · D · контроль потери READY, внешнего GDRST и ошибок при закрытии

На модели дополнительно проверены 19 запусков на эксперименте v2 от 87e605b и на 1c27f76876d6bebe95b9ebdfbf89f17232224695. Среди 18 отказов было 17 ложных успехов в v2. В TL15 все 18 отказов дают QUARANTINED, обычный случай сохраняет 2 раунда, 4 слова, 1 LOAD, verified=3 и возврат 7/7. Эти проверки пересекаются со штатной серией 134.

Ждать результаты №114 и обоих Host на SHA из раздела D. Перепроверить версии и машинный код из скачанного образа. Старая диагностика №113 отклонена новым читателем на проверке ABI, ISO не запускался.

## 2026-12-28 02:00 +05 · RUN002 CP37-D TL15 · C · границы очереди MediaPlayer и контрольная точка сборки

На исходниках 1c27f76876d6bebe95b9ebdfbf89f17232224695 проходят 34/34 и 20/20 strict, 27/27 GT, CP35 и ASan+UBSan для общей модели с отдельной серией 134 RESET_CTL. Сборка [№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) запущена единожды. Готов отдельный эксперимент M7/M8 в experiments/run002/evidence/TL15-COMPONENTS. В Live он не входит. №113 HOLD.

Дождаться обоих Host на Linux и рабочего конвейера №114. Сверить артефакты и фактическую компоновку ELF. Эксперимент M7/M8 требует отдельного прогона MediaPlayer в дереве RenkuOS.

## 2026-12-28 01:52 +05 · RUN002 CP37-D TL15 · B · два раунда сброса, публикация и закрытие под контролем RESET_CTL

Интеграция для 46D4. Сохраняются первая ошибка CTL или GDRST и отдельная ошибка GT, в том числе при парке для кеша и перед снятием GT. Согласованы TL15, частные ABI v9/v8, проверки ELF, режимы чтения архивов TL13 и TL14. Исправлена потеря версии вместе со всей записью submission. См. experiments/run002/research/TL15-RESET.md. №113 остаётся на HOLD. Испытаний на ноутбуке нет.

Проверить последовательный автоматический конвейер этого push, повторить полную локальную квалификацию по Git SHA. После успеха извлечь из Live оба модуля и клиент. Сверить оборот памяти, фактические команды и диагностику, пересобрать при отклонениях. Аппаратного допуска нет.

## 2026-12-28 01:40 +05 · RUN002 CP37-D TL15 · A · независимое воспроизведение HOLD на коде №113

Проверены 32/32 файла передачи TL15. Удалённая ветка и дерево e017e17a56094e123e4a74f8dfe9b254958c2793 совпали с приёмкой тимлида. Активных сборок нет. №113 остаётся на HOLD. На исходниках 87e605b обе исходные программы в режиме strict зафиксировали 40 ложных успехов на модели. На отдельных копиях первая проба дала 51/54, вторая 54/54. Все шесть протоколов и сводок побайтно совпали с передачей.

Продолжить внедрение контроля на всех этапах вплоть до снятия GT. Первое плохое наблюдение фиксировать раздельно от ошибки GT. Не собирать из проб. Новая сборка только с согласованными производителями и потребителями и тестами.

## 2026-12-28 01:27 +05 · RUN002 CP37-D · независимая приёмка TL14 · HOLD для Live №113

**№113 не загружать.** [Проверка тимлида, команды и результаты](experiments/run002/evidence/TL14-TL113/README.md). На исходниках 87e605b28c70a213e09511fd8c963a53cd8a0220 подтверждён ISO 84c04493202a714cc9add8dfff1a363f8d0b64f630c6a8447a772b863a5e692f. Проверенный HEAD 8b1cf1017a31a8e3ea4c12e04d78bb45555a1040. Последнее физическое наблюдение — №107, остановка capture.csb до LOAD.

Linux x86-64, GCC 14.2.0. Манифест 272/272, verify.sh с восстановленным архивом Actions, CP35, 194 строки ASan/UBSan и перепроверка GT — rc=0. В отдельных check-reset.py strict и check-late.py strict на коде №113 оба rc=1. Из 41 отрицательного сценария RESET_CTL получено 40 ложных успехов на модели. Все 13 положительных контролей прошли. На изолированной второй пробе обе команды дали rc=0, 54/54. Код рабочего драйвера не изменён.

Следующий этап TL15 — закрепить проверку RESET_CTL в рабочем пути до отправки и до закрытия, сохранять первое отклонение отдельно от GT, согласовать отчёты и независимо проверить новый ISO. Аппаратное исполнение Copy и Fill и полный возврат на Chuwi остаются открытыми.

## 2026-12-28 00:56 +05 · RUN002 CP37-D TL14 · F16 · Live №113 готов к независимой проверке, физического допуска нет

[№113, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884) прошёл весь программный конвейер. [Исходники](https://github.com/Cadiocto/Haiku-GPU/commit/87e605b28c70a213e09511fd8c963a53cd8a0220) 87e605b28c70a213e09511fd8c963a53cd8a0220, дерево dd466d4993305d5c5f09ab280edc3ac771fa6011. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884/artifacts/17997440410) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884/artifacts/17996388271) скачаны, сверены с GitHub и повторно разобраны. ISO 323 813 376 байт, SHA-256 `84c04493202a714cc9add8dfff1a363f8d0b64f630c6a8447a772b863a5e692f`. Образ автоматически запускает упражнение BCS0. №111 исключён. Нового физического результата нет.

Точка передачи. Проверить experiments/run002/evidence/TL14-113 и комплект TL по точному SHA-256. Решение об одном физическом испытании принимает владелец после независимого допуска тимлида. Не повторять №111. Последнее физическое наблюдение — №107, семь позиций GGTT, capture.csb и 0x7007 до Execlists и LOAD. Дождаться EARLY, RUN002, ROUTE и syslog именно этой сборки и одного SID. Проверить первую остановку, reset, курсор, GT, публикацию, оба результата, картинку, возврат памяти, DMA и VT-d. Без подтверждения не повторять отправку.

## 2026-12-28 00:47 +05 · RUN002 CP37-D TL14 · F15 · проверка нативного пути парного результата

К анализаторам в experiments/run002/evidence/TL14-F13 добавлен pixels.py. Два участка по 1 984 байта с зазором 96 байт проверяются раздельно. В ELF №112 прослежены ветви ошибки данных, служебной страницы, подтверждения CSB, HWSP и двух слов результата. Проверены отказы при вызовах парковки и возврата GGTT. Для непустых указателей проверяются места вызовов и отрицательные ответы. Динамическая цель косвенного перехода не устанавливается статически. Отдельно исправлена устаревшая ссылка на v7 в комментарии BcsDeviceState.h. Заголовок ABI для №113 уже содержит v8. Сравнение препроцессированных файлов с 87e605b показало побайтовое равенство.

[№113](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884) прошёл обе серии Host, CP35 и staging, идёт нативная сборка. Проверить checksum и полный offline/replay.sh на 87e605b28c70a213e09511fd8c963a53cd8a0220, сопоставить извлечённые файлы с №111 и №112.

## 2026-12-28 00:39 +05 · RUN002 CP37-D TL14 · F14 · квалификация на дереве №113 и проверка анализаторов

На изолированной копии [исходников №113](https://github.com/Cadiocto/Haiku-GPU/commit/87e605b28c70a213e09511fd8c963a53cd8a0220) повторены шесть серий Linux. Первичные данные, таблица 194 строк с повторами между сериями и сценарии воспроизведения находятся в experiments/run002/evidence/TL14-F13. В 23 инъекциях GT сохраняется первый отказ. При ошибке после возврата 3 или 7 PTE счётчик модели отличает записи от подтверждённого возврата всего набора. Общий успех отвергнут также при позднем сбое с verified=3. Ни целевые модули, ни образ не запускались.

[№113](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884) выполняется, исходники 87e605b28c70a213e09511fd8c963a53cd8a0220. Дождаться окончания, сверить архивы, выполнить offline/replay.sh дважды, включая проверку соответствия командной строки SHA и реальных ELF из пакета. Физического допуска нет.

## 2026-12-28 00:32 +05 · RUN002 CP37-D TL14 · F13 · исправлена проверка ELF после №112

[№112](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986) от 41655ae20762d4f0bcc094f86acceb682d19b365 прошёл Host, CP35, подготовку и нативную компиляцию. Stage 5 rc=2, ISO не выпущен. В загруженном [артефакте](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986/artifacts/17996100944) SHA-256 d3bff747a0b16640295933c0be058f4318889745eafc61d27c09386be463e081 правильные v8 платформы и v7 профиля. Проверка стека и её модель всё ещё требовали v7/v6. В F13 изменены только тесты и журналы. Проверяем каждый маркер до NUL, включая повторные, в провайдере и обоих потребителях. Host сравнивает независимые ожидания с двумя заголовками поставки.

После завершения №112 повторить единственный pipeline на SHA этой записи. Проверить обе стороны и отчётчик, RC2, извлечённые файлы в ISO, полную телеметрию GT и возврат. Никакого физического запуска.

## 2026-12-28 00:21 +05 · RUN002 CP37-D TL14 · F12 · закрыт повтор двух прерванных регрессий F8

На неизменяемом 13a6516df22dddd41b67fc731779b8ef2272717e оба полных прогона и CP35 завершены с кодом 0. Повторно сверены 30 хешей и чистота рабочей копии. Оба прогона дали побайтово одинаковые TL12_CAPTURE (32), TL12_RETURN (624), TL11_SUBMIT (812). При отдельном разборе этих 1 468 сессий на исправленном 41655ae разобраны 1 448 отрицательных исходов и отвергнуты все 20 попыток подтвердить успех по одному журналу ядра. Это данные Linux, а не физические измерения.

[№112](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986) от 41655ae20762d4f0bcc094f86acceb682d19b365 прошёл обе серии Host, CP35 и подготовку исходников. Запущена нативная сборка. Проверить результат на том же SHA. Не запускать вторую сборку одновременно.

## 2026-12-28 00:08 +05 · RUN002 CP37-D TL14 · F11 · подготовка проверки нативных инструкций GT для №112

Исходный коммит 41655ae20762d4f0bcc094f86acceb682d19b365, дерево 0b6147b6257ab66cc3cc44992f083b8d7475a71e, [GitHub Actions №112](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986), попытка 1. В [протоколе F10](https://github.com/Cadiocto/Haiku-GPU/tree/fix/intel-extreme-n150/experiments/run002/evidence/TL14-F10) сохранены независимые 27 и расширенные 23 сценария GT, проверка повреждённых сообщений, строгая привязка версий, проверка пар возврата и первый вариант проверки дизассемблера. Изменений сборочного дерева относительно №112 нет, сохраняются только доказательства и журналы.

Ожидаются итоги pipeline по единственному указанному SHA. Получить два оригинальных ZIP, сверить metadata и SHA, извлечь ISO, проверить фактические бинарники и дождаться независимой приёмки. Не подменять коммит сборки более поздним HEAD документации.

## 2026-12-28 00:01 +05 · RUN002 CP37-D TL14 · F10 · проверка пары и границы возврата после перехода в Execlists

Две новые инъекции GT воспроизвели разные потери диагностики до первой PTE. При снятии STOP реальный отчёт модели leg_exec и activate.stop отвергался клиентом (ioctl submission EIO). Сразу после снятия STOP ещё использовалась фаза Capture, хотя уже действовал новый образ. Теперь оба случая дают 09, admission, gt_fault и удержание с нулём SQ, PTE и LOAD. Условия для activate.stop включают подтверждённый режим и отсутствие изменений GGTT. После последнего подтверждения GGTT фаза меняется на 17 до вызова returnHeld. В C++, shell и Python усилена связь масок каждой операции с результатами, состоянием DMA и подтверждением возврата. Сохранены допустимые CleanupPending, ошибка итоговой проверки экрана и поздний отказ владельца. Подробности в experiments/run002/research/TL14-GT.md.

Следующий шаг — последовательная проверка этим push через n150-offline-pipeline.yml. Проверить обе серии Host, TL11/12/14, CP35, затем нативную сборку и извлечённые файлы. Сверить хеши Actions, ELF, автосбор, ссылки, RC2 и зависимости отдельно. Проверка не подразумевает физического старта. Последний физический результат — №107. №111 исключён.

## 2026-12-27 23:49 +05 · RUN002 CP37-D TL14 · F9 · сохранение всех 30 файлов F8 Recovery и контроля общего GT

Снимок на 5cd9f73a9e82338bdfeec57f44d892e739aa0559 до обновления четырёх журналов даёт дерево 13a6516df22dddd41b67fc731779b8ef2272717e. Сверены 31 запись манифеста и все 30 файлов, патч повторно не применялся. Дополнение GT читает 0xCEC4 с UC-страницы без записи. Сохраняет первую ошибку, недоступное чтение или последний чистый отсчёт. Охвачены park, оба цикла сброса, CSB 0 → 1/2, запись SQ, LOAD, результат и возврат вплоть до снятия GT forcewake. Частные версии platform v8 и profile v7. Общий fault не даёт атрибуции движку. Защита памяти, VT-d, SMAP, GGTT v4, GOP и RC2 сохранены.

Хостовые прогоны, CP35 и подробное сравнение начаты в отдельном дереве, не изменять его во время проверки. До production исправить оставшиеся замечания ревью по перехвату GT сразу после переключения и маскам отдельных операций в kernel-only диагностике. №111 завершился успехом на d479074, оба артефакта скачаны, сверены. №111 запрещён для аппаратного испытания. Для нового ISO использовать новый SHA.

## 2026-12-27 23:21 +05 · RUN002 CP37-D TL14 · F8 · повтор четырёх ложных подтверждений GT на №111

Для d479074ee9439469f09ce30fb48ed97929cf979d (№111) подтверждены все четыре ложных HARDWARE_PASSED в модели. Во всех четырёх случаях код записывал verified=3 и возвращал семь PTE. На демонстрационном diff в отдельной копии reset_gt прерван между сбросами, switch_gt до SQ, gt_fault и gt_unreadable после единственного LOAD без возврата. Остальные 23 результата неизменны. Материалы и команды в experiments/run002/evidence/TL14-GT. Текущую сборку не прерывали.

[№111](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52149221253) прошёл обе хостовые серии, CP35 и staging. Образ этой ревизии для физической приёмки исключён. Следующий шаг — контроль GT от первой фиксации до возврата кеша и диагностический снимок, повтор квалификации с новым SHA.

## 2026-12-27 23:06 +05 · RUN002 CP37-D TL14 · F7 · проверка вывода RCS через очередь рабочего стола

В изолированной программе n150-surface-check тестовые пиксели четырёх вариантов RCS проходят через проверку последовательности, nonce, видимости и выхода из контекста. Добавлено сравнение источника и всей поверхности 1200×1920 с отдельным эталоном при 90° и 270°, проверка билета и запрет вложенного завершения NV12/P010. Проверка ELF ищет вызовы обеих функций. Для будущей изолированной сборки включена обязательная проверка SURFACE_HOST в Linux. Путь Live не изменялся.

Контролировать единственную активную производственную сборку №111 на d479074ee9439469f09ce30fb48ed97929cf979d. Этот коммит касается только отдельной проверки компонентов и журналов. Публикация с пропуском CI сохраняет приоритет №111. Не смешивать архив нативных компонентов №10 с новым исходным деревом.

## 2026-12-27 23:01 +05 · RUN002 CP37-D TL14 · F6 · раздельная проверка отзыва до и после первой записи

[№109](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52148537188) на 817fe73 прошёл контроль MMIO и серию TL14. Затем test-return-wire.cpp:89 ожидал Owner исключительно до изменения состояния. Трасса с отзывом перед вторым GDRST имеет право на LegacyIssued с карантином. Это уже предусмотрено в производителе, ABI и обоих получателях. Тест исправлен и теперь отдельно отвергает потерю карантина при LegacyIssued для шести причин, включая Owner и Clock. Изменены только тест и журналы.

Проверить [№110](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52148963039) и результат последовательного запуска после этого коммита. Актуальны версии F3–F6, не восстанавливать WIP поверх них. При успешной нативной сборке извлечь статические доказательства из Live.

## 2026-12-27 22:59 +05 · RUN002 CP37-D TL14 · F5 · обязательная версия при отправке и непрерывность REQUEST

Повторная независимая проверка на fd93f7f обнаружила две ложные положительные классификации. Новая проверка отклоняет CTL1=2 → CTL2=3 после фазы 5. На самой фазе 5 это допустимая улика отказа. Для Execlists с попыткой LOAD одновременная потеря обеих клиентских меток и n150_origin теперь означает неполный отчёт. Для заведомо исторических сеансов оставлен явный параметр --historical-tl13. Shell и Python согласованы. Тесты расширены для холодного и уже активного режима.

Дождаться завершения очереди и квалифицировать только исправленный образ с этим или последующим проверенным кодом. Сохранить артефакты и причину каждого отказа. При ограниченном комплекте данных на N150 проверять исходный SID и --expected-build.

## 2026-12-27 22:56 +05 · RUN002 CP37-D TL14 · F4 · подтверждение EQ-invalid в тесте MMIO

[Запуск №108](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52148170199) для fd93f7fd3f90aa1b0f8d7312143b135dcb13e2a0 завершился до нативной сборки на tests/run002_native_mmio.cpp:725, rc=134. Воспроизведено локально в BCS0 Host. Отдельная модель MMIO ошибочно ожидала успешной регистрации завершения при EL_STATUS=0. Теперь проверяется отказ при 8 и 0, отказ при EIR с EQ-invalid и успех только после снятия EIR при EQ-invalid. Производственный код неизменён.

Повторить обе серии Host, CP35 и нативную сборку по push F4. Для проверки комплекта использовать SHA конкретного успешного запуска и связанный с ним архив диагностики. ISO №108 отсутствует.

## 2026-12-27 22:53 +05 · RUN002 CP37-D TL14 · F3 · локальный BCS0 reset, своя CSB и привязка телеметрии

Девять файлов F из recovery восстановлены один раз и доработаны. До своих PTE только на холодном BCS0 допускается два подтверждённых GDRST=4 в одной процедуре READY. Проверяются питание, отзыв прав, соседние движки, повторное появление запроса, часы, прежние или целиком сброшенные объекты. Снимок прошивки хранится отдельно. Свой курсор 0, два события 1/2, независимые Copy и Fill в одном LOAD и контроль при STOP. Проверка маски событий предшествует PTE. При выпуске в ядро и CLI встраивается Git SHA. Потеря телеметрии не разрешает переход к исторической версии. Обоснование и ссылки в experiments/run002/research/TL14-CSB.md. В отдельном патче MediaPlayer устранена выдача кадра при откате времени между двумя измерениями.

Проверить 75 случаев в tests/run002-vtd-native/check.sh --with-joined, обе серии Host, CP35 и нативный образ из единственного run. Для восстановления взять этот коммит целиком. Не накладывать TL14-F-WIP.patch повторно.

## 2026-12-27 22:45 +05 · RUN002 CP37-D TL14 · F2 · синхронизация видео и проверка прокрутки

Закрыты два воспроизведённых дефекта. Повторный вход в completeFenced больше не публикует кадр до завершения внешнего наблюдения. При обратном ходе часов во время преобразования в пределах окна показа кадр остаётся в очереди. Добавлено сравнение полных буферов 1920×1200 после FillRect, CopyRect, clipping и прокрутки с областью курсора при 90° и 270°.

Следующий блок включает восстановление F и новые проверки CSB, перехода и отчётов. Пока они не в основном коде, использовать точку F1 для восстановления. Эта запись касается только M2–M8.

## 2026-12-27 22:14 +05 · RUN002 CP37-D TL14 · F1 · возврат к прерванной разработке

Восстановлены 372 коммита до 41d36716 и девять файлов F. Сохранённый патч в evidence/TL14-RESUME остаётся эталоном. На соседнем 46D1 [Execution004 и 005](https://github.com/chevydan6/renkuos-native-alder-lake-n/blob/9fc9d65eaf65a80269180189d299a726644b8571/NATIVE_GPU_HANDOFF.md#L577-L588) дали записи HWSP в слотах 1 и 2. Требуется согласовать их с начальной позицией 0. Физических результатов TL14 на 46D4 нет.

Для восстановления использовать F из evidence/TL14-RESUME, сверив девять хешей. В работе единая инициализация MMIO, HWSP, курсора чтения с нуля, проверка reset и версии отчёта. Очередь Actions была свободна.

## 2026-12-27 21:54 +05 · RUN002 CP37-D TL14 · передача F-WIP после остановки чата

[Восстановление и результаты TL](experiments/run002/evidence/TL14-RESUME/README.md). База E `2a0cb0f941d619bf3a2eed05dbf60aec702e6ffe`. [Компоненты №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52137622452) успешно собраны на D. Новый Live TL14 не выпущен. При модельной потере обоих расширений у 0x0707 нужен отдельный признак ожидаемой версии. Физический результат №107 остаётся FAILED до смены режима.

Сначала сверить HEAD и восстановить 9 файлов из work.tar.xz по инструкции. Нужны проверка условий второго цикла reset и состояния после него, устранение неоднозначности отчёта, полная квалификация и новый Live.

## 2026-12-27 21:36 +05 · RUN002 CP37-D TL14 · E · исправлен захват CSB №107, проверены рабочий курсор и возврат

Исходные 0x7007 сохранены, добавлены остановленная инициализация собственного CSB и повторное подтверждение HWSP перед публикацией. Исправлена обработка частично видимого события, разделены отказ инициализации, потеря прав, времени и привязки. Строгий возврат временных ресурсов с резидентным владельцем. Диагностика v14 в ROUTE и syslog. Внутреннее ревью обнаружило недопустимое сочетание binding и activate.engine при пяти поздних отказах, а также несовпадение metadata в модели. Исправлены оба дефекта. Подтверждены 253 записи metadata в окне 30. Позиции и подтверждения после захвата моделируются.

Локально g++ -O1 -fsanitize=undefined, TL13_OWNER105=1 TL14_OWNER107=1 с производственными исходниками по tests/run002-vtd-native/check.sh, затем python3 -B tests/run002-probe-stack/test-route-tl14.py с журналом. rc=0, 49 случаев, 12 положительных, 5 отмен, 28 удержаний, 10 после первой записи CSB, отвергнуто 28 повреждённых отчётов. Отдельно tests/run002_csb.cpp и python3 -B tests/run002_bcs0_contract.py rc=0. Продолжается квалификация. Следующий шаг — сверка требований сброса до смены режима, проверка ограниченного сброса BCS0 и всех тайм-аутов. Изолированная сборка компонентов №10 идёт на 85d9fb0. Образ пока не выпущен.

Проверенная основа `85d9fb05033a3eac6c7affdb2fb9611f76644d0f`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-E split' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

## 2026-12-27 21:27 +05 · RUN002 CP37-D TL14 · D · сборка изолированных нативных компонентов

Для сборки с MediaPlayer проверять также импорт av_buffer_create из целевого n150-va-worker.so. Проверены python3 -B experiments/run002/integration/verify-media.py --help и список импортов worker.o (rc=0), в предыдущих нативных библиотеках экспорт присутствует. Изменения B и C переданы в последовательный workflow компонентов. Контроль M1 и квалификация Live идут отдельно.

Проверенная основа `04ff906da08d053173a00555a19bf6de4fdfaa60`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-D require' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

## 2026-12-27 21:27 +05 · RUN002 CP37-D TL14 · C · RCS и прямая передача VA в очередь

Исправлен повторный вход при RELEASE в RCS ReferenceUpload. Для полного кадра NV12/P010 с подходящими шагами FFmpeg получает свободный буфер проигрывателя напрямую. Устранена одна промежуточная копия CPU. Сохранены запасной путь, синхронизация, откат PTS и запрет повтора при потере подтверждения.

Повторены bash tests/run002-buffer-lab/check.sh, 7 вложенных вызовов, 504 отзыва, 92 удержания, rc=0. Тесты VA и NativeVaWorker с заголовками FFmpeg 6.1.5 скомпилированы, совпали 24 импорта. bash experiments/run002/media/test-va-vld.sh с libva 2.22, 153 проверки, rc=0. Linux FFmpeg 7.1.6 с адаптированным фиксированным пулом и синтетическим VA, ASan/UBSan без LSan, 112 прямых передач, 105 выведенных кадров и 7 преднамеренных опозданий, rc=0. Отдельная проверка llvmpipe 64/64 у разработчика блока. Физических результатов Iris и iHD нет. Далее сверка импортов и изолированная сборка компонентов.

Проверенная основа `38c2c1c2267f3d6aa818b8e85d23b15e8300ccbe`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-C avoid' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

## 2026-12-27 21:26 +05 · RUN002 CP37-D TL14 · B · M2 и M3, прокрутка и публикация повёрнутого кадра

Для непрозрачной прокрутки одного bitmap изменён порядок обхода плиток по обеим осям. При потере подтверждения приватной операции CPU продолжает с текущей плитки без повтора. Для несовместимых шагов и смещённых наложений остаётся снимок источника. Короткие записи в WC теперь также заканчиваются барьером до подтверждения выдачи кадра. Один барьер на пакет непересекающихся областей.

Локально повторены bash tests/run002-tiled/check.sh и python3 -B tests/run002_app_server_adapter.py, rc=0. GCC UBSan, 81 сдвиг, 441 потеря подтверждения, 1962 модельных отправки, проверка padding, поворотов 90/270 и порядка записей. В одном тесте 40 кадров в RAM p50/p95 214/3483 мкс. Под нагрузкой двух потоков задержки выше бюджета, это не замер панели. Дополнительно ASan без LSan, старый код обнаружен обоими тестами. Рабочий RC2 не менялся. Далее отдельная сборка компонентов и проверка M1.

Проверенная основа `d7e8d448f2597316f14f082c19a0123d80f891e2`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-B scroll' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

## 2026-12-27 21:21 +05 · RUN002 CP37-D TL14 · A · отказ №107 воспроизведён

На f777182339ceba76d58944814a0417a4d15b6550 из чистого каталога запущен python3 -B с абсолютным путём к experiments/run002/evidence/TL13-TL107/replay-owner107.py из актуальной ветки. rc=0, g++ UBSan. Значения 7007 и 0007 отклонены и на захвате, и в отдельной проверке bind. Для 0707 дошли до отзыва разрешения. Повтор матрицы по README.md в том же каталоге, rc=0, 96 положительных и 24 удержания без LOAD. SHA-256 additional.log 0ac363dd065e88b17492783f1c7778e18688c5c6e94cfc4fe360a6796d38991f.

Физически на №107 произошёл только отказ захвата, повтор не нужен. Следующий шаг — отделить исходное наблюдение от установки и проверки собственного CSB на остановленном движке. Сохранить строгий отказ для чужой активной очереди.

Проверенная основа `96ec1ba15c7eedfead710d63216231f111cdce74`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL14-A reproduce' --format=%H`. Linux x86_64. Физических запусков TL14 нет.

## 2026-12-27 21:04 +05 · RUN002 CP37-D · испытание №107 завершено · M1 FAILED до перехода из Legacy

На Chuwi N150 драйвер впервые после №105 подтвердил ggtt=leased в окне 30 и освободил резерв. Проверка capture.csb отклонила 0x7007 до переключения режима. Записей PTE, временного DMA и LOAD не было. Cleanup OK, изображение совпало. Допуск №107 использован.

[Обезличенный результат и приоритет TL14](experiments/run002/evidence/TL13-OWNER107.md). Проверен HEAD `4debdce6668f6e964710ddcbf9b37c26da1bc4a8`. Linux, два разбора rc=0, отдельное воспроизведение захвата и привязки на моделях rc=0. Изменены четыре журнала, добавлены свидетельство и сценарий. Следующий шаг — проверить формат и жизненный цикл CSB на 46D4.

## 2026-12-27 20:47 +05 · RUN002 CP37-D · TL13 · Live №107 · GO на одну диагностическую загрузку владельцем

Chuwi N150, только автоматическое упражнение BCS0, Live USB без установки и повторов. SHA-256 ISO `ffea62f1776dcf78ce17def33ab5ae309adf9eddd197de98e21bf1e99c89f1a1`. Исходники `f777182339ceba76d58944814a0417a4d15b6550`. №106 HOLD. После перехода BCS0 остаётся в Execlists до выключения. Физическая приёмка №107 ожидает EARLY, RUN002, ROUTE и syslog владельца.

[Решение TL и воспроизведение](experiments/run002/evidence/TL13-TL107/README.md). Проверен HEAD `e6b6fa47e45157c6ed718e3d0fa4add8ec1e8764`. Linux, повтор архива rc=0, четыре серии TL13 совпали с образцами. Дополнительная модель CSB прошла 96 положительных и 24 отрицательных случая. Обновлены четыре журнала, добавлены заключение и два сценария воспроизведения. Драйвер и ISO не менялись.

## 2026-12-27 20:32 +05 · RUN002 CP37-D TL13 · Live №107 проверен дважды · кандидат M1 передан на независимую приёмку

**Кандидат к рассмотрению, физического допуска нет.** [Сборка №107](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52126885866) завершена rc=0 на `f777182339ceba76d58944814a0417a4d15b6550`. [Архив с Live ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52126885866/artifacts/17983449405) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52126885866/artifacts/17984810365). Файл RenkuOS-N150-BCS0-Live.iso, 323813376 байт, SHA-256 `ffea62f1776dcf78ce17def33ab5ae309adf9eddd197de98e21bf1e99c89f1a1`. Ранее собранный №106 остаётся на HOLD.

BCS0 Host, Full Host, CP35, staging, нативная сборка, RC2, ESP и HPKG прошли. На Linux x86-64 два запуска bash experiments/run002/evidence/TL13-REPLAY/offline/replay.sh с раздельными чистыми каталогами и исходными ZIP вернули 0. Повторно проверены 105 контрольных сумм. ISO и извлечённое дерево совпали байт в байт. Единственная разница отчётов — время выполнения 7 тестов. Проверены ELF, 772 позиции GGTT v4, маршрут Legacy → Execlists, повторная проверка прав и привязки перед записью. Отклонены 34 изменения пути, 9 подмен таблицы и 86 изменений проверок отправки. Проверены SHA диагностических и нативных файлов и все 16 разделов отчёта. Отдельная сборка компонентов [№9](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52121059206) не включена в минимальный Live.

Новые файлы, команды, результаты и ограничения находятся в experiments/run002/evidence/TL13-REPLAY/SECTIONS-RU.md и 107/{static,metadata,SHA256SUMS.txt}. Проверить из 107 командой sha256sum -c SHA256SUMS.txt. Этот коммит меняет только материалы приёмки и четыре журнала.

Подтверждённое физическое состояние прежнее — №105 BLOCKED до DMA, отправки и проверки. В №107 устранён безусловный отказ по Legacy для поддержанного начального состояния. Физические курсоры CSB, подтверждение режима, исполнение, результат Copy и Fill и время работы N150 не измерены. QEMU и физический запуск не проводились. Следующая точка — независимая техническая приёмка именно указанного образа. Загрузка запускает BCS0 автоматически. Решение о запуске и сама загрузка остаются за владельцем после допуска.

Проверенная основа `df0b296377328211d290655fd94b6bbc21b6a80e`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-M record' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 20:13 +05 · RUN002 CP37-D TL13 · Контрольные сеансы K и повторяемый разбор нативных ELF

Исходники [Live №107](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52126885866) зафиксированы в f777182339ceba76d58944814a0417a4d15b6550, дерево cb3be6fe9e07ca8bad08e32eaeb8c8aac2c7a07f. В момент записи runner ещё выполняет квалификацию. №106 на HOLD. Открыта проверка чистого артефакта от №107. Эта запись и программы статического анализа не меняют исходники сборки.

Локально rc=0 для CP35 с проверкой 221 входа и 5 файлов ревью, TL10 с новыми трассами 133/133, теста арифметики scan4 по 1743 наборам в sh и bash, 400 случаев возврата (80 штатных, 320 удержаний, отклонений 0) и всех 248 проверок ссылок на закреплённых исходниках. Повторно разобраны 91 случай и пять захватов отдельно. Проверены 14 независимых искажений поверх COLD/WAIT/CLOCK. Акты, сводка, SHA-256 исходных журналов и 96 строк синтетических данных с повторами между сериями находятся в experiments/run002/evidence/TL13-REPLAY/review. Это внутренняя самопроверка.

В TL13-REPLAY/offline записан повторяемый анализ образа и внешних компонентов. Проверка маршрута отклоняет №105, а проверка последнего разрешения перед записью отклоняет №106 (нет повторного live). На извлечённом из №106 дисплейном модуле сверена таблица из семи команд, девять перестановок отклонены. Для результата требуется проверка нативной компоновки нового образа и повторная распаковка без использования первого каталога.

Проверенная основа `f777182339ceba76d58944814a0417a4d15b6550`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-L archive' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 20:01 +05 · RUN002 CP37-D TL13 · BCS0 · №106 HOLD · повторный контроль GGTT и VT-d в момент отправки

[№106](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52122999002) rc=0 на 108dbbb6, SHA-256 ISO `273aa3ce1edf2a1692bb6b5a0b148abff5e27da195e136596ab2a68853d19181`. Скачаны оба ZIP. На чистом runner обе Host, CP35 и нативная сборка прошли. Разобраны также образ, EFI, HPKG, зависимости и ветвь принятия BCS0. **Не для физической загрузки.** Самопроверка выявила воспроизводимую ошибку перед публикацией. При изменении соседней PTE 511 в последней выборке времени модель допускала запись слова 0 и LOAD на границе 4. Добавление только neighbours не закрывало потерю TES либо forcewake. На ELF №106 отдельный анализ подтвердил отсутствие повторного live перед публикацией.

После часов теперь повторяются live, эксклюзивность BCS0 и проверка соседних PTE. Проверены отдельная задержка и отсутствие подтверждения EQ. Исправлен приём пропуска cold после capture.csb, ложной причины owner, невозможной фазы после принятия и несовместимых снимков. Затронуты ABI-валидатор, shell, Python и тесты. Размер записи 160 байт сохранён. Локально GCC/UBSan, перекомпиляция flow, TL13_OWNER105 с WAIT/CLOCK/COLD и без них, test-wait-tl13, test-cold-tl13, test-route-tl13, wire и test-route-tl10 --tl12-return, rc=0. Все 45 поздних отказов без LOAD, 98 искажений отклонены, 5 холодных, 44 основных, 8 положительных, 23 отрицательных мутации, 72 пары кодов, прежние 133 сеанса и 33 искажения. В модели подтверждены раздельные Copy и Fill. Физических данных после №105 нет.

Старый местный Full Host на менявшемся дереве rc=1 (отсутствие cold у ранее собранного TL10), общий проход BCS0 Host прерван сменой среды после 624 и 812. На №106 из чистого дерева оба завершены успешно. Локально продолжаются отдельный актуальный TL10, повтор CP35, матрица и ссылки. Далее последовательный запуск обоих полных наборов из чистого коммита до нативной сборки и проверка скачанного образа. Независимого допуска нет.

Проверенная основа `108dbbb64bdc6a82075947cb71b9d3254d2bc4cc`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-K revalidate' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 19:29 +05 · RUN002 CP37-D TL13 · BCS0 · закрытие окна перед LOAD и проверяемый исходный CSB

Components [№9](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52121059206) rc=0 на 9c111ce9. Проверен скачанный [ZIP 17981790585](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52121059206/artifacts/17981790585), 4404395 байт, SHA-256 `669b86176ad4132d28857384b54a26c7e03c1ed50a1e982afbb3d3c56e08aa82`. Full Host, 400 возвратов (80 контроль, 320 удержаний), 248 проверок ссылок, манифесты 8+5+3, 37 ELF прошли. Это отдельная нативная сборка компонентов.

В модели изменение HWSP+0xc8 на последней выборке времени оставляло возможность записи дескриптора. До исправления step 0 wrote=1. Теперь перед каждой из 5 записей после проверки времени повторно проверяются полномочия, SQ, регистры, подтверждение привязки страниц и слово ожидания. Проверка слова также в образе CopyJob. Вывод n150_cold показывает сохранённые индексы CSB, EQ и HWSTAM, включая отказ до изменения режима. Противоречивые и неполные новые сеансы отклоняются. Неизвестные свойства машины №105 не объявляются проверенными.

Локально rc=0 для flow с TL13_OWNER105 и TL13_{WAIT,COLD,CLOCK}, tests/run002-probe-stack/test-{wait,cold,route}-tl13.py (30 отказов до LOAD без освобождения, 5 холодных сеансов и 35 искажений, 44 сеанса с 8 возвратами плюс TL12, 23 искажения), check-route.py, прежних 133 сеансов, CP35 и 248 проверок. Длинные локальные прогоны идут. Следующая проверка — последовательный Live с обязательными BCS0 Host + Full Host с чистого дерева до нативной сборки, затем внешний разбор фактического образа. Аппаратное ускорение не доказано. Физический допуск остаётся за независимой приёмкой и владельцем.

Проверенная основа `9c111ce9d01673c9e28aae90a2f31b160dfc3f8d`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-J close final' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 19:13 +05 · RUN002 CP37-D TL13 · Чистая проверка компонентов и модульных ссылок на runner

Повторный TL13_OWNER105 после исправления порядка проверок rc=0, 44/44 сеанса, 23/23 искажённых протокола отклонены и контроль №105 принят как прежний BLOCKED. Отдельный TL13_CLOCK rc=0. Повторный запуск MediaPlayer и проверки файлов staging прошёл локально. Перепроверены доступные сценарии на исходниках из 0554fdb и 68035d7. Две большие локальные квалификации идут, под нагрузкой один модельный сеанс занял несколько секунд.

Для полной повторяемости сохранены дополнительные стенды TL12 с актуальными точками вставки в flow.cpp и check.sh. bash experiments/run002/integration/qualify-host.sh <OS> <out> выполняет 400 вариантов возврата, 248 проверок с исходным загрузчиком модулей закреплённой ОС и Full Host. Журналы и SHA сохраняются в артефакте компонентов. Перед запуском проверены синтаксис Python и Bash, предыдущая сборка №8 завершена, активных запусков нет. Дальше проверить результаты этого push и нативные выходные файлы, устранить отказы до Live. Образ №105 остаётся свидетельством исходного препятствия.

Проверенная основа `0554fdb5967ff9973b82255f8e8cc25ce70313e7`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-I replay pinned' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 19:12 +05 · RUN002 CP37-D TL13 · M6–M8 · общие буферы, часы и завершение потоков

Ревью выявило взаимную блокировку при запросе буфера из общей группы, утечку ссылки на микшер при неудачном подключении и повторное использование узлов после смены звукового формата. Исправлены владение группами, обнаружение пустых портов, освобождение микшера, смена частоты, числа каналов, формата видео и overlay, отсутствие источника времени и завершение обоих путей VideoProducer. Два float-cast-overflow воспроизведены с UBSan при пересчёте INT64_MAX в кадры, метка завершённого потока теперь исключена из преобразований времени. Проверка охватывает 24/30/59.94/60 fps и оба порядка завершения.

ASAN_OPTIONS=detect_leaks=0 bash experiments/run002/media/test-player.sh <RenkuOS на 1bc93cc8> с ASan и UBSan, rc=0. LeakSanitizer отключён, ссылки проверялись счётчиками модели. H.264, HEVC, VP9, AV1, по 2 потока на кодек и 6 кадров на поток, 48 кадров после декодирования на CPU, 384 преобразования CPU с поворотами, BT.601/709, NV12/P010, PCM и PTS, без пропусков на модельных часах. Проверены 6 исходных и 7 подготовленных файлов проигрывателя, git apply --whitespace=error-all и diff --check в целевом дереве. Вложенный patch сохраняет обязательные префиксы контекста. Аппаратное декодирование не проверено. Следующий шаг — последовательная сборка исправленных компонентов и расширенная квалификация до формирования Live.

Проверенная основа `68035d72d73d4f72a0386c2c08696454b6386476`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-H close playback' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 19:11 +05 · RUN002 CP37-D TL13 · BCS0 · резидентное владение PCI, HWSTAM, CSB и отрисовка

Владелец экрана v7 удерживает резерв PCI при переходе из Legacy, включая закрытие и повторное открытие, и отклоняет повторный захват. Добавлены контроль HWSTAM, фиксация позиции CSB при retirement, защита от изменения до отключения и MI_NOOP перед LRI с сохранением конечного TAIL. Отзыв на выборке времени проверяется до записи. Согласованы C++, shell и Python, добавлен --mode-detail. См. [описание TL13](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/research/TL13-LEGACY.md). Отдельно исправлены смещение рендера в BitmapDrawingEngine и освобождение клиентских поверхностей при неуспешном чтении. CPU fallback не повторяет неподтверждённую отправку.

Linux GCC/UBSan. Первая BCS0 Host остановилась rc=1 на пропущенном варианте KEEP_PCI в mock. Модель повторного открытия считала отозванный клон активным, симулятор Fill использовал прежнюю позицию цвета, оба дефекта воспроизведены и исправлены. Прямые проверки ring и job и bash tests/run002-policy-pair/check.sh rc=0 (19/19). Панель, запуск flow с TL13_OWNER105=1 и test-route-tl13.py rc=0, 44 модели, 23 отрицательных варианта, 8 штатных возвратов, 10 отмен и 10 потерь подтверждения. Дополнительный контроль TL13_CLOCK=1 после независимого ревью rc=0, HWSTAM и GFX_MODE не изменились. Повторный расширенный прогон после этого изменения идёт. test-return-wire.cpp и run002_bcs0_contract.py rc=0. В стенде tests/run002-tiled/check.sh проверены 2046 модельных LOAD, отказы и fallback. В 40 кадрах с Fill, Copy и поворотом 270° в ОЗУ p50/p95 253/8359 мкс, 1 кадр дольше 16667 мкс. Это модель под нагрузкой, без измерения панели Chuwi.

Проверены 106 файлов staging на закреплённой ОС. Дальше проверка исправлений звука и видео, чистая квалификация и нативная пересборка. Аппаратные свойства начального CSB и результата LOAD неизвестны.

Проверенная основа `8546c3c4cc5d078181ef5b976f91ec542d98a6ff`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-G retain PCI' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 19:09 +05 · RUN002 CP37-D TL13 · M4 · защита закреплённой памяти на всём пути GGTT

Сборка компонентов [№8](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52118708789) ef75671 прошла, артефакт 17979678202, 4305284 байта, SHA-256 `283d30dc301cc09b107998a9fb4f020d4327517bc24d94a5c884b0e80b80620d`. Скачан, сверены три манифеста и пять файлов MediaPlayer, 37 связей ELF. При автономной проверке совместимости с библиотеками №105 разрешены обязательные импорты 58 объектов. Это отдельная нативная сборка, её исполняемые файлы в Live не установлены.

Ревью показало освобождение backing через вложенный clear() во время первой записи PTE до выдачи поколения. Воспроизведено с остановкой на assert. Введены независимые атомарные блокировки на уровне клиента и GGTT, частный откат в том же владении. g++/UBSan, tests/run002_pinned_rcs.cpp и bash tests/run002-buffer-lab/check.sh прошли. Проверены 374 попытки вложенного освобождения, 442 вложенных вызова GGTT, 504 повторных входа от захвата BO до освобождения, 17 пар ошибок записи и восстановления, 92 случая удержания. Выполнение RCS на N150 не проверено. Следом идут результаты проверки владения BCS0, обновление DrawingEngine и MediaPlayer, затем повторная сборка компонентов. CP35 и пути прошли по закреплённому комплекту.

Проверенная основа `ef75671e7400aa0a1a857d4bcc5c90f4e1fcea4f`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-F protect pinned RCS' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 18:54 +05 · RUN002 CP37-D TL13 · Нативная сборка компонентов M2–M8

Добавлены точки входа NativeVaWorker для освобождения ресурсов, продвижения, паузы, seek, вывода и закрытия. Сборка Jam включает MediaPlayer, исходники и лицензии. Проверяются экспортированные символы, импорты VA/FFmpeg и исполняемый файл. bash -n, разбор verify-media.py, сверка имён 23 импортов объекта хоста с таблицами TL12 и отрицательный контроль прежнего worker прошли. Нативный результат ещё неизвестен.

Запрос единственного прогона N150 isolated native components на SHA этой записи. Проверить полный журнал, компоненты и адреса вызова из app_server. Сборка Live отдельно после локальной квалификации. Разрешение на физическую загрузку отсутствует.

Проверенная основа `df6b0786dd251147cc988c9444e80a00c9dbf6d7`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-E integrate' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 18:53 +05 · RUN002 CP37-D TL13 · Видеоповерхности и синхронизация MediaPlayer

Исправлена проверка атрибутов iHD Gen12, когда нет обоих минимумов размера. Проверяются точная поверхность и контекст VLD, освобождение в обратном порядке и повторная очистка после ошибки. Исправлены старт аудио и видео, управление BBuffer, очередью PTS, перемоткой, паузой, ожиданием производителя и отклонением кадров в патче MediaPlayer. Тесты на закреплённых исходниках ОС через media/test-player.sh, ASan/UBSan с отключённым LeakSanitizer из-за ptrace, и media/test-va-vld.sh, rc=0. Точные исходники сверены, git apply --whitespace=error-all и git diff --check на применённом дереве прошли. Пробелы строк контекста вложенного patch обязательны.

Пройдено 153 сценария диспетчера libva с тестовой таблицей функций. Программные H.264, HEVC, VP9 и AV1, по 8 и 10 бит, 8 потоков, 48 кадров, 384 преобразования. Для моделируемых часов с PCM p50/p95 отклонения 333/1000 мкс, выпадений 0. iHD и VDBox физически не работали. Далее связать exports NativeVaWorker и MediaPlayer в компонентной сборке. BCS0 и Full Host выполняются отдельно.

Проверенная основа `05c24b6d1cd98fe21d29a47cafe65a3588c90003`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-D validate' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 18:51 +05 · RUN002 CP37-D TL13 · Модель №105 проходит через одну отправку из Legacy

Базовый отказ воспроизведён в 00197c92e903036f7f259eb67e7c0cbaa2c9bc43. Внедрён подтверждаемый переход BCS0 в Execlists с проверкой права работы после STOP, сохранением состояния и запретом повторной выдачи. Платформа v7, профиль v6, критерии ABI, CLI, shell и Python обновлены. Описание и расшифровка mode в experiments/run002/research/TL13-LEGACY.md. Исключено ошибочное признание всех тестов окна 30 положительными. Исправлено различение чужого кольца, ошибки режима, очереди и HWS.

GCC C++17 -O1 UBSan, TL13_OWNER105=1 flow и python3 -B tests/run002-probe-stack/test-route-tl13.py, rc=0. 41 модельная сессия, 8 положительных CTL×STOP×EQ при LOAD=1, по 10 отмен и потерянных подтверждений, 13 иных отказов. Отклонены 13 противоречий. Старый модельный журнал №105 остался BLOCKED. Проверки private ABI и платформы прошли. Продолжается квалификация Host и CP35. Далее сверить HWSTAM, курсор MMIO при retirement и долгосрочное закрытие BCS0. GitHub Actions ещё не запускались. Аппаратные Copy и Fill не проверены.

Проверенная основа `3df156e0fde4161e201e890d164c8cc4310b2bd7`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-C adopt' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 18:48 +05 · RUN002 CP37-D TL13 · Обновление рабочего стола и владение GGTT RCS

M2–M3. DrawingEngine и AccelerantHWInterface вызывают DesktopQueue для CopyRect/FillRect с clipping, проверкой поколения, alpha, перекрытия и READY. При потере подтверждения копирование завершается из снимка без повторной отправки. Сохраняется повреждённая область и курсор после ошибки обновления. Проверены tests/run002-tiled/check.sh (UBSan, SIMD/scalar, 2046 модельных LOAD), tests/run002_app_server_adapter.py, наложение патча на 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, rc=0. Время CPU-копии 48 сдвигов при 90° p50/p95 10187/20271 мкс, 9 выше 16667 мкс. При 270° 11572/31025 мкс, 16 выше порога. Измерена память загруженного хоста без vblank.

M4–M5. Второй клиент мог удалить 17 PTE первого после отклонённого stageContext. Введены поколения прав и взаимное исключение, повторная сверка при retirement и readBound для билета BO. GCC/UBSan tests/run002_pinned_rcs.cpp прошёл 17+17 отказов и 442 вложенных вызова. EGL 1.5 llvmpipe 64/64, четыре набора RCS. Сборка тела test-egl-reference.sh по пяти сверенным Git blob Khronos, rc=0. Шейдеры RCS и Iris на N150 не запускались. Исправления находятся в отдельной компонентной сборке. Маршрут Live и RC2 этот блок не меняет.

Далее завершить контроль Legacy для M1, интегрировать изменения видео и проверить компоненты отдельной последовательной сборкой.

Проверенная основа `00197c92e903036f7f259eb67e7c0cbaa2c9bc43`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-B connect' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 18:38 +05 · RUN002 CP37-D TL13 · Воспроизведён отказ №105

Сверены HEAD GitHub, дерево и два коммита после TL12. История сохранена. На GCC C++17 -O1 UBSan выполнен build_flow production из tests/run002-vtd-native/check.sh и TL13_OWNER105=1 flow, rc=0. Совпали 4/4 строки из experiments/run002/evidence/TL12-OWNER105.md. В модели GGTT v4 выдал окно 30, 11776/136, saved=7, затем legacy_unsupported при idle=1. Нет claim, PTE, DMA, LOAD. Раскладка слов, CSB и SQ синтетические. Разбор внешних источников в experiments/run002/research/TL13-LEGACY.md.

Далее реализовать подтверждаемую инициализацию Execlists при захваченном STOP и отдельный контроль завершения для CTL=0/1. №105 использован. Сборок не запускали.

Проверенная основа `005e82426864bd64243557f0d1f12cc075d9b703`. Точный SHA этой записи даёт `git log -1 --fixed-strings --grep='TL13-A reproduce' --format=%H`. Linux x86_64. Физических запусков TL13 нет.

## 2026-12-27 17:58 +05 · RUN002 CP37-D · испытание №105 проведено · M1 BLOCKED на входе BCS0

Chuwi N150, Live №105. Ядро предложило 7 позиций GGTT из 136 подходящих. Дальше сработал отказ admission/legacy_unsupported до закрепления, PTE, DMA и LOAD. Copy и Fill не выполнялись. Очистка OK, изображение совпало. Однократный допуск №105 использован. Приоритет TL13 — запуск из фактического режима BCS0 с корректным возвратом состояния.

[Физические данные, команды и задание TL13](experiments/run002/evidence/TL12-OWNER105.md). Проверен HEAD `b55d1d0cd0cd41f470607c7efec82375d11ea93b`. Linux, оба разбора rc=0, одна согласованная сессия. Обновлены четыре журнала и добавлена обезличенная запись испытания. Код и сборки не менялись.

## 2026-12-27 17:27 +05 · RUN002 CP37-D · TL12 · GO на одну Live-загрузку №105 по решению владельца

Chuwi MiniBook X N150, только M1 BCS0 Copy + Fill. SHA-256 ISO `43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab`. Исходники `1fc967a3e32f2faba25226fc45d267890d91b14f`. №104 HOLD. Без установки и повторов. Аппаратный результат №105 ожидается. Последний физический опыт №101 остановился до LOAD.

[Решение TL, команды и критерии](experiments/run002/evidence/TL12-REVIEW105.md). Проверен HEAD `c9b9da253441beeb4a328392c99f3b5d1670b6cd`. Linux, rc=0, повторены проверка образа, CP35, модели возврата 400 и 624, захвата 32 и ссылок 248. Изменены четыре журнала и добавлено решение TL. Следующий шаг — сверить EARLY, RUN002, ROUTE и syslog одного запуска владельца.

## 2026-12-27 17:15 +05 · RUN002 CP37-D · TL12 · Live №105 · готов к проверке Technical Team Lead, физического допуска нет

Выпуск 52102619739/1, исходный commit 1fc967a3e32f2faba25226fc45d267890d91b14f, ISO 323813376 байт, SHA-256 43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab. Скачать https://github.com/Cadiocto/Haiku-GPU/actions/runs/52102619739/artifacts/17974441961. В 5be70eebf8b8c1738a40a430ecbaf440eca6705b опубликованы 16 результатов, сценарии и свидетельства. Проверка bash restore.sh в новом каталоге, git fsck --full, 956 путей индекса и точная проверка исходников образа rc=0, дерево decfc2ceab7d77ed7ebb79623a0ec7eee5ced578. Эта запись меняет только четыре журнала, весь код и сценарии совпадают. Сборки компонентов №6 и №7, Live №105 успешны. Активных запусков нет. Нативно слинкованы отдельно app_server и библиотеки VAAPI с FFmpeg, LLVMPipe использован в эталонном тесте EGL. M1 на 46D4 остаётся кандидатом, аппаратные M2–M7 не подтверждены. Независимая проверка по experiments/run002/evidence/TL12-REPLAY/SECTIONS-RU.md и архиву приёмки. Новое аппаратное наблюдение возможно только после решения TL по хешу и действия владельца.

Ветка fix/intel-extreme-n150. Проверенный родитель 5be70eebf8b8c1738a40a430ecbaf440eca6705b. №104 HOLD. Физических действий нет.

## 2026-12-27 17:15 +05 · RUN002 CP37-D · TL12 · Live №105 · подтверждено содержимое образа, передача на независимую проверку

Артефакт 17974441961 от 52102619739/1, исходники 1fc967a3e32f2faba25226fc45d267890d91b14f, ISO 323813376 байт, SHA-256 43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab. Компоненты №6 и №7 отделены от Live. Все три Actions завершены успешно. В каталоге experiments/run002/evidence/TL12-REPLAY теперь есть SECTIONS-RU.md, offline и отчёты 105. Из корня Git bash experiments/run002/integration/review-artifacts.sh КАТАЛОГ_КОМПЛЕКТА rc=0. Повторно проверены все пять архивов, RC2, стек, 9 ELF, ядро, EFI, HPKG, 2103 замены инструкций, 194 позиции публикации и 40 изменённых копий ELF, 454 позиции SealReturn, 151 позиция finish и 58 связей возврата. QEMU и физическая загрузка не выполнялись. Прогресс M2–M7 ограничен CPU, моделью и нативной линковкой. Активных Actions нет. Остаётся сверка чистого восстановления комплекта, далее независимое решение TL по точному SHA, для аппаратных выводов требуется сессия владельца. Без допуска образ не загружать.

Ветка fix/intel-extreme-n150. Проверенный родитель f715215dc2e2e5fc0ecb71655be05f76ecc0bae1. №104 HOLD. Физических действий нет.

## 2026-12-27 17:08 +05 · RUN002 CP37-D · TL12 · Нативная сборка №7 и ABI запуска №105 подтверждены статически

GitHub Actions 52105653423/1 SUCCESS, дерево 9c3024bed4ec0b6dc1d114e0a3f10a6ef6f3d5b7, commit 9f9f70d29a0f0574b4690e1c3d573a9acf834785. Архив 17974647208, 3582411 байт, SHA-256 89a108402ae0a354e2717176dae6d37cd8e39cc6302a8e3065a900137835128a. Локально bash verify-components-7.sh REPO ZIP, rc=0 для 8 целей и пяти медиа ELF. Проверены VA-входы FFmpeg четырёх кодеков, libva, av1_parse и n150-va-worker. В closure.py разобраны фактические SONAME и релокации, 27 корней, 54 объекта, 26 пакетов, обязательных неразрешённых символов 0. Отдельная область разрешения медиабиблиотек, их нет в Live. Нет аппаратного iHD/VCS и запуска целевых программ. На n150_offscreen_review №105 python3 -B arguments.py и bash layout.sh rc=0. 116 позиций, 6 рёбер, 116+28 отрицательных контролей. №104 отвергнут. Очередь свободна. Далее завершить проверку ветвей MMIO, извлечения HPKG и восстановление комплекта.

Ветка fix/intel-extreme-n150. Проверенный родитель 9c866f43ad06135cbfebe004a9c1b7a6fa360a2e. №104 HOLD. Физических действий нет.

## 2026-12-27 17:07 +05 · RUN002 CP37-D · TL12 · Live №105 извлечён и сверен, изолированная сборка №7 завершилась

Восстановлен доступ к локальной среде. На HEAD 9f9f70d29a0f0574b4690e1c3d573a9acf834785 оба новых коммита получены без потерь, SHA деревьев совпали. Временная ветка audit не потребовалась и снята, права workflow возвращены к исходным. Нативный run 52105653423, №7, SUCCESS. Получены оригиналы 17974441961 и 17974107916 от Live 52102619739. Распакованный ISO 323813376 байт, SHA-256 43ed7f0fc32d93da217b06505fa9171b879ed8688b6881017c9b03ab3b6674ab. Локально check-run, verify-live, verify-live-extra, check-loader, verify-native, closure с №6, abi07, linkage, literals, seal.py rc=0. В обеих сериях из 624 случаев 8 полных успехов на модели и 20 чистых отмен. Удержано 596, из них 128 с подтверждённым возвратом DMA и 16 с обеими масками 3. Проверено пять искажений на журнал. Далее завершить сверку смещений работы с MMIO, вызовов нового ELF и оценить артефакт №7. Нет QEMU, физики или установки.

Ветка fix/intel-extreme-n150. Проверенный родитель 9f9f70d29a0f0574b4690e1c3d573a9acf834785. №104 HOLD. Физических действий нет.

## 2026-12-27 17:03 +05 · RUN002 CP37-D · TL12 · Собран Live №105, передача кросс-сборки видео на runner

GitHub Actions 52102619739/1, 1fc967a3e32f2faba25226fc45d267890d91b14f, SUCCESS. Оригинальный ZIP 17974441961, 323826183 байта, SHA-256 архива 7b9c2d3de39a60d3abb5cbe22a73ddffdda7ee2f8fb49ed14b06debd1f29672a. Отдельная диагностика 17974107916, 1348449 байт, SHA-256 dcdee1ebb9190d5e56cced776d75787e01eeed4b63c4e815afc40467bad47412. Хеш самого ISO будет независимо проверен после извлечения. Добавлен анализ условных переходов при SealReturn. Очередь сборок пуста. Эта публикация запускает только нативные компоненты с отдельным шагом bash integration/build-media.sh после восьми проверенных выходов. Далее сверить ELF, подготовить единый архив через audit на GitHub. Аппаратной приёмки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 923b5d2baff5bdc1d0c21e330785247315f28193. №104 HOLD. Физических действий нет.

## 2026-12-27 17:01 +05 · RUN002 CP37-D · TL12 · Подготовка воспроизводимой сверки оригинальных артефактов

Из git archive 1fc967a3e32f2faba25226fc45d267890d91b14f повторены return-matrix.py и check-profile-refs.py, rc=0. Внешние 400/400 (80 контролей, 320 удержаний) и 248/248. Из 624 локальных сессий у 16 возврат DMA и обе маски 3/3 сосуществовали с поздней ошибкой очистки. Удержание не позволяет принять эти случаи за полный успех. На GitHub №105, 52102619739, до этапа 4 включительно запущена единственная сборка, этапы 0–3 прошли. После отключения локального исполнителя (HTTP 502) проверка новых ZIP переносится на runner. Добавлена отдельная взаимоисключающая ветвь audit с чтением артефактов, вначале №6 и контрольного №104. Сохранены обновления автономных проверок TL12. Далее получить финальный статус №105 и включить точные ID и SHA в проверку. Никакой загрузки ISO.

Ветка fix/intel-extreme-n150. Проверенный родитель cfa46b1dacc2e9fa43d86b58c54918dc98b32a44. №104 HOLD. Физических действий нет.

## 2026-12-27 16:44 +05 · RUN002 CP37-D · TL12 · Подготовка нативной линковки медиабиблиотек

Активен только Live №105, 52102619739, SHA 1fc967a3e32f2faba25226fc45d267890d91b14f. Для отдельной квалификации добавлены integration/build-media.sh, NativeVaWorker.cpp и verify-media.py. Они готовят и сверяют пять выходов на основе свежего пакета разработки из того же дерева ОС. Путь к SDK можно указать напрямую. На Linux проверены bash -n, повтор stage.sh для libva и FFmpeg, сравнение исходников VA и компиляция интерфейса C++ в объект GCC 14.2, rc=0. Лог native-media-stage.log. Далее получить и проверить №105. После завершения основного run запустить отдельный n150-components с включённым шагом медиа. Этот код не входит в ISO и не запускает iHD.

Ветка fix/intel-extreme-n150. Проверенный родитель b9747c8236784c03193dc00c829c4e4471254717. №104 HOLD. Физических действий нет.

## 2026-12-27 16:36 +05 · RUN002 CP37-D · TL12 · Идёт основной Live №105

GitHub Actions 52102619739/1, https://github.com/Cadiocto/Haiku-GPU/actions/runs/52102619739, SHA 1fc967a3e32f2faba25226fc45d267890d91b14f, дерево 704686aafebb71b0c0cb851e974ca28cc0f89cb0. Статус in_progress. Повторный запуск не нужен. Локально BCS0, Full Host, CP35 и staging rc=0. Далее сверить результат всех шагов, SHA исходного артефакта и извлечённого ISO, ABI и реальные связи. В случае падения проверить первую причину в журнале задания 161106868070. Это offline-bcs0, загрузка не выполняется.

Ветка fix/intel-extreme-n150. Проверенный родитель 1fc967a3e32f2faba25226fc45d267890d91b14f. №104 HOLD. Физических действий нет.

## 2026-12-27 16:36 +05 · RUN002 CP37-D · TL12 · Полная проверка хоста пройдена, запуск нативного Live

Проверенный HEAD 224aaafd3292afd232ad428ff846f11216d487ec. Последовательно прошли bash experiments/run002/run-bcs0-host-tests.sh, bash experiments/run002/run-host-tests.sh и replay-cp35.sh с комплектом из review, rc=0 для каждого. Локальные прогоны во время интеграции, включая пересмотренную модель возврата, 812, 133, 32, 624, два новых отказа и актуальный BufferLab. Внешние 400 и 248 с приёмки применимы, реализация возврата с 08bf17e не менялась. В чистом RenkuOS 1bc93cc8 bash experiments/run002/boot/stage-bcs0.sh и git diff --check rc=0. В итоговом SHA требуется повтор полной серии на runner.
В статический анализ нативного стека добавлены несовместимые пары, дубликаты с устаревшей версией и достижимые вызовы saveOriginal и sealReturn из park. python3 -B tests/run002_native_stack_test.py, 13 тестов, rc=0. По ELF №104 и host fixture принята только новая пара. Отдельно проверены 913 инструкций и 138 точек SealReturn на модели. Свидетельства в experiments/run002/evidence/TL12-REPLAY. Изолированная сборка №6 завершилась. Очередь свободна, эта публикация запускает n150-offline-pipeline. Далее записать номер, проверить нативные артефакты и образ. Аппаратное выполнение не подтверждено.

Ветка fix/intel-extreme-n150. Проверенный родитель 224aaafd3292afd232ad428ff846f11216d487ec. №104 HOLD. Физических действий нет.

## 2026-12-27 16:33 +05 · RUN002 CP37-D · TL12 · Пакеты Media Kit, VLD и время вывода

Исправлена утечка метаданных предыдущего AVPacket в следующий фрагмент Media Kit. Восстановлены сборка av1_parse.o и линковка ff_av1_framerate в сокращённом FFmpeg n6.1.5. Добавлен VaDecoder для проверки формата, контекста, владения поверхностью и метки времени после перестановки. Новые проверки не подключены к BCS0 Live. Закреплённые версии и результаты записаны в experiments/run002/evidence/TL12-REPLAY. Изолированные компоненты №6 собраны до этого изменения. Выполняется Full Host, активных Actions нет.
Linux, bash experiments/run002/media/test-va-playback.sh FF VA OS rc=0, 9 профилей и разрядностей, 7 потоков H.264, HEVC, VP9, AV1, 112 кадров VLD. bash experiments/run002/media/test-va-streams.sh OS VA WORK rc=0 с 18 дополнительными отказами. Синтетический драйвер штампует контрольные изображения, 105 выведены в RAM, 7 задержаны намеренно, 124/124 поверхности освобождены. Патчи проверены на исходниках через git apply --whitespace=error-all. Отдельно проверены CPU и раскладки NV12/P010. Нативный iHD и VCS не подключены. Далее завершить Full Host и квалификацию нового Live, нативные медиабиблиотеки проверять отдельно.

Ветка fix/intel-extreme-n150. Проверенный родитель e091d79978a16b4d4f59b321ecff3b1f7050b2bb. №104 HOLD. Физических действий нет.

## 2026-12-27 16:33 +05 · RUN002 CP37-D · TL12 · Изолированная сборка №6 проверена

GitHub Actions 52101728330/1 SUCCESS, c761d3b81b1aa8a0c5b7a3aad7caaa540f41bd49, архив 17973053279, SHA-256 b800705c99405c961481081de02a59a565ec1c4a3472562a5805f3b4f205a49d. Скачан и перепроверен через bash experiments/run002/evidence/TL12-REPLAY/verify-components-6.sh REPO ZIP, rc=0. Восемь нативных выходов совпадают. В app_server видны вызовы DesktopQueue::presentCompleted, canReadCompleted и исходная процедура CPU, в n150_buffer_lab определена n150_lab_copy_vertex. Вывод objdump в desktop-6.txt без концевых пробелов. Нет выполнения целевого кода. Идёт Full Host, очередь Actions свободна. Далее интеграция видео и подготовка основного Live.

Ветка fix/intel-extreme-n150. Проверенный родитель c761d3b81b1aa8a0c5b7a3aad7caaa540f41bd49. №104 HOLD. Физических действий нет.

## 2026-12-27 16:28 +05 · RUN002 CP37-D · TL12 · Проверка изолированных нативных компонентов

В проверку библиотеки добавлены обязательные символы stageBound, armBound, retireBound и matchesRcsVertices. Хостовая проверка bash experiments/run002/integration/check-host.sh на объединённых исходниках rc=0. Проверены подготовка 106 файлов и 11 объектов ядра с заглушками. Запрашивается только n150-components, очередь свободна. Идёт локальный Full Host. Далее скачать артефакт с подтверждённым номером и SHA, повторить verify.py и сверить исполняемые файлы. Нативные компоненты изолированы от Live, аппаратного запуска нет.

Ветка fix/intel-extreme-n150. Проверенный родитель e39c09937bbe7919141524b164dcf57a04917d9f. №104 HOLD. Физических действий нет.

## 2026-12-27 16:28 +05 · RUN002 CP37-D · TL12 · Курсор, подтверждения Fill/Copy и пройденный BCS0 Host

BCS0 Host начат на 8ac9f0f, bash experiments/run002/run-bcs0-host-tests.sh на Linux GCC 14.2 UBSan rc=0. В том числе 812, 133, 32, 624 и обе дополнительные ветви отказа. Идёт Full Host. Публикация 72e1567 содержит M4–5. До исправления после отказа передачи _DrawCursor мог прочитать задний буфер и вернуть B_OK. В app_server теперь проверяется результат, включая полностью перекрытую область. В очереди появились отдельные подтверждения и проверка поколения по каждой операции. До четырёх раздельных областей передаются без полного обхода маски.
Локально python3 -B tests/run002_app_server_adapter.py, bash tests/run002-tiled/check.sh, bash experiments/run002/integration/check-host.sh, подготовка 106 файлов и отдельная проверка движения окна rc=0. Логи в experiments/run002/evidence/TL12-REPLAY. 48/48 кадров для каждого поворота. Прямоугольники окна на RAM при 90° дали p50/p95 329/603 мкс, при 270° 296/484 мкс. На 90° p95 в этом прогоне вырос. Синхронный путь CPU, BCS в модели. Далее отдельный Actions компонентов и сверка символов, активных запусков нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 72e156744eac84823c5fe5d5652ddd8cab8139b2. №104 HOLD. Физических действий нет.

## 2026-12-27 16:23 +05 · RUN002 CP37-D · TL12 · Передача фиксированного набора вершин из BufferLab в закрытую PPGTT

В опубликованном 8ac9f0f исправлены четыре отказа провайдера. Пока идёт полный повтор BCS0, на Linux GCC 14.2 отдельно проверены bash tests/run002-buffer-lab/check.sh и bash experiments/run002/rcs/test-egl-reference.sh EGL OpenGL, оба rc=0. В модели предусмотрены снимок 48 байт из одного опубликованного BO, проверка команды и поколения, раздельные права для 33 страниц и билет на arm и retire. Четыре варианта, 40 отрицательных проверок билетов и 12 сценариев удержания. Скомпилированы подготовленные единицы с заглушками API ОС, rc=0. Логи buffer.log, staged.log и egl.log в experiments/run002/evidence/TL12-REPLAY.
GL 4.5 Mesa 25.0.7, llvmpipe LLVM 19.1.7, 64 чтения и 192 контроля устаревших данных. Реального RCS, Iris и привязки устройств ядра нет. Далее проверка символов и сборка компонентов вместе с исправлением app_server. Активных Actions нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 8ac9f0febb8d019cb0c9f3ede1ab90e0968f7120. №104 HOLD. Физических действий нет.

## 2026-12-27 16:19 +05 · RUN002 CP37-D · TL12 · Исправлена модель начального состояния BCS0

Контрольная точка c97a442 и дерево 7ee668b совпали с GitHub, 37/37, fsck и 11/11 rc=0. В прежней копии 08bf17e нет незаписанных правок. Сохранившийся Full Host rc=1, прежний BCS0 прерван в cc1plus. Новый bash experiments/run002/run-bcs0-host-tests.sh на Linux GCC 14.2 UBSan rc=1. Четыре изолированных теста обходили joined() и оставляли EL_STATUS и GFX_MODE нулевыми. При Activate отклонялась попытка, которая должна была дойти до проверки возврата. В тесте инициализирую ожидаемый idle execlists. Два дополнительных отказа проверяют отсутствие передачи DMA, записи, публикации epoch и утечки при legacy и пустом EL_STATUS. Подтверждены поля исходного состояния при возврате. Код допуска драйвера неизменен.
См. experiments/run002/evidence/TL12-REPLAY/provider.log. Изолированная регрессия -O1 UBSan rc=0, в том числе 1, 4, 6, 23, 63, 64. Штатные команды для повтора по порядку — bash experiments/run002/run-bcs0-host-tests.sh и bash experiments/run002/run-host-tests.sh, затем CP35. Идёт повтор BCS0, Actions не запущен. Блокер выпуска — полная квалификация и нативная проверка платформы v6 и профиля v5.

Ветка fix/intel-extreme-n150. Проверенный родитель c97a442ed9083db0a1011a793054d6491f09f384. №104 HOLD. Физических действий нет.

## 2026-12-27 15:55 +05 · RUN002 CP37-D · Передача TL12 · Продолжить с квалификации

Код и проверенный родитель 08bf17e13867a545a3b452b539a4227ce65bdee9. [Итоги и команды](experiments/run002/evidence/TL12-RESUME.md). Платформа v6 и профиль v5 уже в ветке. Повтор TL на Linux прошёл для 400 сценариев, захвата 32, возврата 624, ссылок 248, контракта и CP35. Нативные компоненты №5 отдельно перепроверены. Далее полные BCS0 Host и Full Host, завершение изменений и новый Live с проверкой артефактов. В этой точке нет нового ISO. №104 HOLD. Физических действий не было.

## 2026-12-27 15:29 +05 · RUN002 CP37-D · TL12 · Платформа v6, профиль v5, привязка и возврат

Код и модель описаны в experiments/run002/research/TL12-RETURN.md. Серийная передача исходного снимка, отказ смешанным версиям, проверки при bind, store, возврате VT-d, снятии STOP и перед освобождением. Исправлен обнаруженный при TL09_COLD отказ отката после безопасного отзыва права на новую работу. Исправлен пропуск bind.sq в четырёх случаях. Не менялись RC2, GGTT v4 и защиты. Локально Linux GCC 14.2 UBSan, NativeEnginePark, TL09_COLD, TL10_RETURN, TL11_SUBMIT, TL12_CAPTURE, TL12_RETURN и test-route-tl12.py rc=0 в ходе интеграции. 624 сессии возврата (28 контролей, 592 удержания, 4 неподтверждённых LOAD) и 32 проверки захвата и привязки (8 чистых отказов, 24 удержания). Первичная причина сохраняется отдельно. Далее полная проверка кандидата, независимые 400, ссылки, CP35 и сборка Live.

Ветка fix/intel-extreme-n150. Проверенный родитель 420ecdc46cf46a09cee6bbe6df1d2be651717cbc. PHYSICAL HOLD.

## 2026-12-27 15:28 +05 · RUN002 CP37-D · TL12 · Восемь нативных целей №5 и связь буферов с EGL

Компоненты Actions 52094404096/1 SUCCESS, 0a32c73b0fc5848e1ca7516faa0fd77cd307d999. Скачан оригинал 17970615158, SHA-256 b7154e8c8dd8fd32312cd3dd71174b25ceaa1620425617a57dbd459c7d7e30e7. Повтор verify.py и сравнение восьми ELF/архивов rc=0. В app_server подтверждены вызов передачи завершённого региона и переход на штатную процедуру CPU. Без запуска. Отдельно после №5 интегрировал CPU-публикацию BufferLab, проверку закрытой PPGTT и GL fence. bash ../log12/iris/recheck.sh на Linux rc=0, 64 чтения, 192 проверки устаревшего содержимого, Mesa llvmpipe 25.0.7. ASan+UBSan без проверки утечек под ptrace. Нативный RCS и Iris не активированы. Далее вернуть согласованный снимок BCS0 через все фазы M1.

Ветка fix/intel-extreme-n150. Проверенный родитель 73894e203ddd4264213a75d944318900e3ee9bdc. PHYSICAL HOLD.

## 2026-12-27 15:23 +05 · RUN002 CP37-D · TL12 · Нативные компоненты №5 в очереди Actions

GitHub Actions 52094404096, attempt 1, SHA 0a32c73b0fc5848e1ca7516faa0fd77cd307d999, статус in_progress. https://github.com/Cadiocto/Haiku-GPU/actions/runs/52094404096 . Изолированная сборка без образа и запуска программ. Далее проверить реальные 8 целей и статус, параллельно тестируется возврат M1.

Ветка fix/intel-extreme-n150. Проверенный родитель 0a32c73b0fc5848e1ca7516faa0fd77cd307d999. PHYSICAL HOLD.

## 2026-12-27 15:23 +05 · RUN002 CP37-D · TL12 · Нативная проверка вызова app_server

В проверку изолированных компонентов добавлены objdump вызова DesktopQueue::presentCompleted и проверка наличия CPU fallback в AccelerantHWInterface::_CopyBackToFront. bash -n и Python AST rc=0. В #4 контрольный символ потребителя есть, нового пути ещё нет. Запускается только n150-components после проверки очереди. Далее сохранить идентификатор, сверить артефакты и исправить дефекты.

Ветка fix/intel-extreme-n150. Проверенный родитель ef8ac94a0f41730d43eb03fb898539e617498168. PHYSICAL HOLD.

## 2026-12-27 15:22 +05 · RUN002 CP37-D · TL12 · Рабочий стол и видео · повтор на хосте

bash ../log12/desk/replay.sh ../os и bash experiments/run002/media/test-va-playback.sh ../ffmpeg ../os/src/libs/n150_va rc=0 (Linux x86_64). В изолированной сборке app_server реальный метод передачи повёрнутого кадра получает завершённые участки и поколение поверхности. Неизвестный результат не читается. Полное сравнение 32 кадра в каждом направлении и 32 прокрутки. На RAM хоста p95 90° 4474→3399 мкс, 270° 4966→3741, прокрутка 4956→724. Подготовка на 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, 103 хеша. VA-пул FFmpeg, libva, 9 профилей/разрядностей, VLD и обработка ошибок с синтетическим драйвером, NV12/P010, без выполнения VCS. Нет связи с непроверенным M1. Далее нативные компоненты и продолжение проверок возврата.

Ветка fix/intel-extreme-n150. Проверенный родитель 6044c728f494fc7958e0ccc8fc6d12e061efbe98. PHYSICAL HOLD.

## 2026-12-27 15:17 +05 · RUN002 CP37-D · TL12 · Повтор №104 и интеграция обоих экспериментов TL

Linux x86_64, вход 22b0bf531a026393d40fde288ad0b5d4a4d86d24f1f3a7a997e693dacdd0a2bb, sha256sum -c 95/95. Дерево a03eb4b04793dcc2e520827c2ff588ea4b9c5d26. bash replay.sh restore, iso (исходный Live ZIP №104), matrix и отдельные return-matrix.py --baseline/--fixed rc=0. В неизменённом ядре 31749a4b5234735be26c9b12354eae5a533e6e64 модель даёт 80 контролей, 104 ложных PASS, 104 возврата после отмены и 112 удержаний. Утрата эталона после detach не мешала 7/7 и освобождению. После TL12-preview и TL12-contract на копии HEAD 80 штатных, 320 удержаний, contract-negative 6/6. Логи в experiments/run002/evidence/TL12-HOST. Это промежуточный код, новый Live не запущен. Далее связать Activate и bind, перепроверить точки записи и поздний отказ.

Ветка fix/intel-extreme-n150. Проверенный родитель ce2b6d1c9fbe84e46d9bf75944707def4f32b359. PHYSICAL HOLD.

## 2026-12-27 15:04 +05 · RUN002 CP37-D · TL12 · Повтор после правки теста · №104 HOLD

Родитель fc444e65105c6944fcdc7837a942405cd97214ab. [Дополнение к приёмке](experiments/run002/evidence/TL12-REVIEW104.md). Прототип в отдельной копии на Linux. Full Host и CP35 rc=0. BCS0 Host остановился на устаревшем текстовом условии, rc=1. Обновлена проверка, отклонены 6/6 отрицательных контролей. Полный повтор BCS0 Host rc=0, 945 исходных трасс совпали. В новой матрице исправлены 104 ложных успеха и 104 ошибочных освобождения, пройдены 80 чистых контролей и 320 удержаний. В ветке только документация. Далее исполнитель интегрирует и квалифицирует TL12, включая нативный Live. №104 не загружать.

## 2026-12-27 14:57 +05 · RUN002 CP37-D · Следующий этап TL12 · Live №104 HOLD

**№104 на Chuwi не загружать.** [Заключение и проверка исправления](experiments/run002/evidence/TL12-REVIEW104.md). Входной HEAD 9d124b02c08dcd792b02155b5f60df6fbd929f8e, сборка 31749a4b5234735be26c9b12354eae5a533e6e64, SHA-256 ISO `827501d4463eb259809575f3afdfdd9feea407b01ac95fa4770ad6b352c2bc13`. На Linux повтор пакета, BCS0 Host, Full Host, CP35 и 945 штатных сценариев прошли. В матрице TL из 400 модельных сценариев при позднем изменении HWS, CSB или SQ получены 104 ложных HARDWARE_PASSED и 104 случая освобождения после отмены при несогласованных регистрах. В экспериментальном патче TL12 прошли 80 контрольных путей и 320 защитных удержаний. Это программные испытания. Последний физический журнал относится к №101.

Далее Coding Agent проверяет и интегрирует исправление, добавляет постоянные регрессии, проверяет новый Live и передаёт его TL. В этом коммите только журналы и заключение. В №104 и в рабочем коде ветки пробного патча нет. Аппаратные 2D, композиция, Iris и iHD не подтверждены.

## 2026-12-27 14:15 +05 · RUN002 CP37-D · TL11 · Образ №104 · автономная проверка и результаты 16 разделов

Сборка 31749a4b5234735be26c9b12354eae5a533e6e64, Actions 52084185169, ISO 323813376 байт, SHA-256 827501d4463eb259809575f3afdfdd9feea407b01ac95fa4770ad6b352c2bc13. https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169/artifacts/17966760646 и https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169/artifacts/17966561199 . На Linux x86_64 bash recheck.sh с обоими исходными ZIP и components №4 выполнен дважды после разбора инлайнинга, rc=0. 105 хешей, EFI/ESP, BFS, HPKG, уникальные ядро и 9 ELF, неизменные RC2, регистрационные пути и сбор диагностики статически проверены. Устранены неверные ожидания старой проверки относительно двух взаимоисключающих точек get_module, inlined GuC, часов и обеих MMIO-записей. Отклонены 1479 подмен GGTT, 16 изменений пути панели, 116 замен операндов, 19 подмен в копиях ELF отправки. Детали и пределы проверки в experiments/run002/evidence/TL11-104-REVIEW. M2–M8 изолированы, Iris и iHD не активны. Нет результата QEMU или Chuwi. Следующий шаг — независимая техническая приёмка по конкретному хешу. Требуется отдельное решение владельца для любой физической попытки. При допуске остаётся установить исходный режим, возможность GGTT v4, одну пару Copy и Fill и полный возврат памяти, DMA и экрана.

Ветка fix/intel-extreme-n150. Проверенный родитель 404ceefa9e38a14d38de6fb69a4c372dfbbee3dd. PHYSICAL HOLD.

## 2026-12-27 14:09 +05 · RUN002 CP37-D · TL11 · Скачаны артефакты Live №104, подтверждены SHA-256

GitHub Actions 52084185169, attempt 1, success, https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169 . Код 31749a4b5234735be26c9b12354eae5a533e6e64, tree b4fb434828dcd5ad86fb6636424e6f797d72d672. Локально unzip -tq и sha256sum обоих файлов rc=0. Live ZIP 17966760646, 323826183 байта, SHA-256 52e8d40539cd278964752cbf88aeb16b8d3bf07ec9009e02ce872f38de0d2cb9. Evidence 17966561199, 1338309 байт, SHA-256 0f14bff441e439789e20f91857fc6705a88a024b30b2856f37dc2c7aee34251e. Извлечённый ISO 323813376 байт, SHA-256 827501d4463eb259809575f3afdfdd9feea407b01ac95fa4770ad6b352c2bc13 совпал с SHA256SUMS. Сборка, RC2 и упаковка runner прошли. Первый локальный проверяющий скрипт ожидал отдельный вызов firmwareIdle, нативный компилятор встроил его и sampleClock, разнёс STORE для LOAD и SQ. Следующий шаг — проверить обе ветви, импорты, извлечение из образа и отрицательные контроли. Загрузки не было.

Ветка fix/intel-extreme-n150. Проверенный родитель f66716be309046ccea5172b448a21018e46257c3. PHYSICAL HOLD.

## 2026-12-27 14:05 +05 · RUN002 CP37-D · TL11 · Подготовка RenkuOS, 945 сессий и тесты библиотек

Linux. На 31749a4b проверены обе серии 812 + 133 командой sessions.py с --full, rc=0. В режиме только syslog разобраны 917 отказов, 28 положительных контролей без панели отвергнуты. Получена полная история 1bc93cc8, git describe дал hrev60072-3340-g1bc93. В отдельном дереве ОС stage-bcs0.sh и проверка файлов rc=0. Сохранены исходный отказ и повтор, результаты VA, FFmpeg и GmmLib в experiments/run002/evidence/TL11-HOST. На вспомогательном ELF локально обнаружены 12 из 12 изменений проверок отправки и отмены. Следующий шаг — применить проверку к скачанному модулю из №104, проверить изоляцию и нативный стек. Нативный результат в эту запись не включён.

Ветка fix/intel-extreme-n150. Проверенный родитель 55cb71499e6bb7cec3b21b3d7af6378f255d99be. PHYSICAL HOLD.

## 2026-12-27 14:00 +05 · RUN002 CP37-D · TL11 · Повтор на отдельном дереве сборки №104

31749a4b5234735be26c9b12354eae5a533e6e64. Linux, штатные run-bcs0-host-tests.sh и run-host-tests.sh, CP35 по входным данным TL, 248 проверок ссылок, оба теста мутаций кода rc=0. Время пяти вызовов модели, 32 пары, медиана 2,39 мс, p95 4,54 мс. Это тестовое время в RAM. Проверены GmmLib 6ea2f1d6, libva 217da1c2, публикация Media Kit из 1bc93cc8 и адаптеры с заголовками upstream FFmpeg 6.1.5 a44ab442. Все rc=0, VA backend не выбран. Сценарий подготовки ОС из shallow clone остановился на git describe, повторяется с историей. Следующий шаг — сверить нативные задания и разобрать образ, когда он будет доступен.

Ветка fix/intel-extreme-n150. Проверенный родитель 1014d5c9732908d05d923289bd3e0d51522750c3. PHYSICAL HOLD.

## 2026-12-27 13:53 +05 · RUN002 CP37-D · TL11 · GitHub Actions · CP37-D BCS0 Offline Pipeline №104

Сборка 52084185169 attempt 1 на 31749a4b5234735be26c9b12354eae5a533e6e64. https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169 Статус при записи in_progress. Следующий шаг — проверить все задания, SHA дерева, скачать оригинальные артефакты и сопоставить их с журналами. Ограничение на одну сборку сохраняется. Аппаратных действий нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 31749a4b5234735be26c9b12354eae5a533e6e64. PHYSICAL HOLD.

## 2026-12-27 13:53 +05 · RUN002 CP37-D · TL11 · BCS0 · регрессии на пяти границах и подготовка Live

Нативные компоненты №4 на 38c7333f22e58243b2053b9a319a8a24ba3c51b7, Run 52083522927 success, скачан 17964794169 SHA-256 3cdcdb1465902d88ef54120238f6800fad47b8f52b5faab0b5220c27cff4820c, локально подтверждены ELF, символы и хеши 8 файлов. Они изолированы от Live. Linux, tests/run002-vtd-native/check-{submission,return}-regression.sh на b556ee7, rc=0, 9/9 и 1/1 намеренных дефектов вызвали ожидаемые отказы. Повторные BCS и Full выявили неверное имя фазы при смене PTE между возвратом HWSP и курсора. Поставщик теперь фиксирует pte_restore и detach/pte. Пересобран блок regression из check.sh, 8/8 TL04 и 26/26 TL05, 26 проверок final capture, rc=0. Точные полные повторы продолжаются. В очереди нет активных сборок. Далее получить ID и SHA Live, проверить обе полные host серии, нативную сборку и ISO.

Ветка fix/intel-extreme-n150. Проверенный родитель b556ee7d218d4da62b00e5acea846a1c53abef00. PHYSICAL HOLD.

## 2026-12-27 13:50 +05 · RUN002 CP37-D · TL11 · Разделены потеря подтверждения LOAD и потеря допуска после записи

Первый Full выявил четыре отказа. В 28, 29 и 32 тестовый поставщик старого отчёта выдавал ссылку на чужой незавершённый модуль. В 51 подтверждённая запись с последующим отзывом ошибочно кодировалась как posting. Исправлены старый mock, фиксация этапа load и три валидатора. Linux, bash tests/run002-vtd-native/check.sh rc=0, случай 51 с attempt=1 posted=1 submitted=0, DMA на удержании. Новый режим разбора syslog без панели получил 804+113 отказов, отклонил 8+20 успешных записей, оригинальные 133 TL10 через --legacy-return прошли. Далее проверить обе полные серии и мутации функциональных условий.

Ветка fix/intel-extreme-n150. Проверенный родитель d952d325610041986373185b3582db77796b4ebe. PHYSICAL HOLD.

## 2026-12-27 13:47 +05 · RUN002 CP37-D · TL11 · BCS0 · пять записей, остановка, возврат, диагностика

Реализована защита каждого store с финальной проверкой времени, удержание восьми записей SQ, восстановление под STOP, ранний отказ legacy, отдельный снимок по SID, CLI, syslog и анализаторы. Установлены причины 7–12. На Linux с UBSan в bash tests/run002-vtd-native/check.sh --with-joined прошли серии 812 и 133, в том числе 20 отмен по времени с возвратом 7/7, 4 неопределённых LOAD под удержанием, 8 контрольных пар и 4 отказа legacy. 43 мутации отчётов отклонены. Ранее TL10 LegacyCleared иногда проходил, но предсказать CTL после LOAD нельзя. Старые результаты сохранены в исходном контроле. Исправлен mockIoctl для необязательного расширения. Остальные части обеих host-серий ещё выполняются. Следующий шаг — проверить мутации кода, завершение хостовых тестов и сборку компонентов №4.

Ветка fix/intel-extreme-n150. Проверенный родитель 4e16ebce935a92333b9e12a82271187c6aa88c00. PHYSICAL HOLD.

## 2026-12-27 13:47 +05 · RUN002 CP37-D · TL11 · GitHub Actions · N150 isolated native components №4

Сборка 52083522927 attempt 1 на 38c7333f22e58243b2053b9a319a8a24ba3c51b7. https://github.com/Cadiocto/Haiku-GPU/actions/runs/52083522927 Статус при записи in_progress. Следующий шаг — проверить все задания, SHA дерева, скачать оригинальные артефакты и сопоставить их с журналами. Ограничение на одну сборку сохраняется. Аппаратных действий нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 38c7333f22e58243b2053b9a319a8a24ba3c51b7. PHYSICAL HOLD.

## 2026-12-27 13:46 +05 · RUN002 CP37-D · TL11 · Изолированные компоненты RenkuOS

Сверка прямого поворота видео и поворота при выдаче, возврат DesktopQueue и порча адреса PPGTT в кольце добавлены к NativeSurfaceCheck. Проверяются символы архива. bash experiments/run002/integration/check-host.sh, Linux, rc=0, 11 объектов и две CPU конфигурации. Удалённая очередь свободна. Следующий шаг — n150-components.yml, без упаковки и загрузки.

Ветка fix/intel-extreme-n150. Проверенный родитель 4a82e58776750171e7f79eb40e6c381b404830c6. PHYSICAL HOLD.

## 2026-12-27 13:46 +05 · RUN002 CP37-D · TL11 · BCS0 · закрытие попытки до LOAD

Добавлено отдельное состояние Withdrawn с подтверждением от единственного поставщика MMIO и потреблением точного билета. Отказ без такого подтверждения удерживает память. После успешного write32(LOAD) потеря владения исключает сам вызов отмены. CopyJob сохраняет наблюдение CSB/данных для объяснения ожидания. Linux, g++ -std=c++17 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=all tests/run002_dispatch.cpp experiments/run002/BcsDispatch.cpp, запуск rc=0. Включены все пять границ, отказ после принятого LOAD, устаревшие билеты и запрет повторной отмены. Проверка CP35 и 248 проверок закреплённого module.cpp rc=0. Первый BCS host остановился на устаревшем mockIoctl пятым чтением, исправляется вместе с новым CLI. Далее сборка компонентов и проверка строгого поставщика на модели.

Ветка fix/intel-extreme-n150. Проверенный родитель defd335f56f807f0e523a2b6de9eea7b6a6e40ac. PHYSICAL HOLD.

## 2026-12-27 13:45 +05 · RUN002 CP37-D · TL11 · M4–M5 · кольцо RCS и EGL

При arm независимо синхронизируются VM и глобальные страницы. При завершении проверяется всё неизменяемое кольцо, включая адрес пакета и заполнение. Изменяемый контекст исключён. Исправлена пропущенная ссылка sizeof(packet) при компиляции. Linux, tests/run002_pinned_rcs.cpp GCC 17-режим UBSan и bash experiments/run002/rcs/test-egl-reference.sh с закреплёнными Khronos EGL/OpenGL registry, rc=0. EGL 1.5, OpenGL 4.5 Mesa 25.0.7 llvmpipe, 64 выдачи с шагом 4800, 192 отрицательных контроля. Iris не загружен, RCS и аппаратное 3D не публиковались. Далее собрать изолированные компоненты RenkuOS.

Ветка fix/intel-extreme-n150. Проверенный родитель f31cf79f33d95edf5ff11289aa5564f926160c65. PHYSICAL HOLD.

## 2026-12-27 13:43 +05 · RUN002 CP37-D · TL11 · M6–M7 · поворот NV12 и P010 при выдаче

Прямое преобразование CPU в B_RGB32 с поворотом 0/90/180/270 и проверками границ и владения. Linux, FFmpeg 7.1.6, bash experiments/run002/media/test-surface-queue.sh и --panel, затем bash experiments/run002/integration/check-host.sh, rc=0. 48 декодированных кадров с PTS, 384 конверсии и дополнительно 64 полноразмерных, H.264, HEVC, VP9, AV1, BT.601/709, pitch 4800. Проверены 11 объектов host, обе реализации вывода. LeakSanitizer под ptrace отказал, ASan/UBSan с detect_leaks=0 прошли, утечки этой проверкой не исключены. iHD и VDBox пока не активны. Далее добавить в кросс-сборку проверку нового интерфейса и согласования PPGTT.

Ветка fix/intel-extreme-n150. Проверенный родитель 19643e47bd1ccf55a037a761e65a7889a94c4ec5. PHYSICAL HOLD.

## 2026-12-27 13:40 +05 · RUN002 CP37-D · TL11 · M2–M3 · синхронизация выдачи кадра

DesktopQueue удерживает одну поверхность до подтверждения выдачи или отмены. Поддержаны повреждённые области, поколение отображения, повтор отложенной выдачи, перекрывающиеся операции, поворот и CPU fallback после неверного результата. Linux, bash tests/run002-tiled/check.sh и python3 -B tests/run002_app_server_adapter.py повторно rc=0. В модели render-v1 через CopyJob проверены 17 плиток с переходом 7 плиток на CPU. Двухпоточная выдача 192/192 кадров, отдельно TSAN и 128 гонок отмены. Замер CPU без инструментирования, p95 4974/5083 мкс для 90/270°, не частота панели. Компонент изолирован от загрузочного M1. Далее нативная сборка компонентов и контроль единственной публикации Live.

Ветка fix/intel-extreme-n150. Проверенный родитель 061b2e37aaceb69bceba1b6aa2cb5bfde007f0d3. PHYSICAL HOLD.

## 2026-12-27 13:39 +05 · RUN002 CP37-D · TL11 · Проверка аппаратного контракта

Сверены Intel Gen12 PRM том 8 стр. 3, 10–11, i915 6.18, Xe, FreeBSD, Haiku, RenkuOS, R5, air/OS и порт N100. Источники и пределы применимости собраны в experiments/run002/research/TL11-PUBLICATION.md. SQ сохраняет восемь записей, команда LOAD публикует очередь. Перезапись после попытки LOAD отмену не доказывает. Для legacy с CTL=1 отсутствует доказанный переход назад. До активации DMA требуется отдельный отказ при любом исходном legacy. Проверка ссылок внутри проекта и git diff --check, Linux, rc=0. Далее проверить на стенде пять точек MMIO, штатную остановку и возврат при отмене. Реальные GFX_MODE и EL_STATUS Chuwi неизвестны.

Ветка fix/intel-extreme-n150. Проверенный родитель bfb710f388341788916e5d4b97e5defa3c5b0e4c. PHYSICAL HOLD.

## 2026-12-27 13:30 +05 · RUN002 CP37-D · TL11 · Воспроизведены дефекты №103

Входной ZIP SHA-256 152632b87f847f37267a3e633c2f07c9664f292e26631109dd104f5a23fb1bd2, sha256sum -c 38/38. GitHub c1cd64c, дерево 91e9e45558ab2c5bbe177cfb7c3b4c1e7d510ddd, fast-forward с TL10 и fsck rc=0. Linux x86_64, replay-103.sh receipts и all на исходниках bc9a915c99074d20b76657351d104057b7988ddb rc=0. В 40/44 опытах записан LOAD, после первой правки 0/44, но все 44 удержали DMA и панель. В legacy при остаточном CTL=1 два отказа после LOAD. Временный запрет legacy возвращает экран ценой двух ранее успешных сценариев. В шести случаях 7–12 идентичны наблюдаемые данные. Протокол в evidence/TL11/repro-103.log. №103 HOLD, последнее железо №101 BLOCKED. Далее разделить стадии и проверить отмену только с доказанной неизменностью владения и очереди до LOAD.

Ветка fix/intel-extreme-n150. Проверенный родитель c1cd64cfd7416f111a4417362939df46198e7fda. PHYSICAL HOLD.

## 2026-12-27 12:56 +05 · RUN002 CP37-D · приёмка TL10 · №103 HOLD · следующий этап TL11

[Решение и воспроизведение](experiments/run002/evidence/TL11-REVIEW103.md). Live №103 из bc9a915c99074d20b76657351d104057b7988ddb не загружать. Код TL10 на 74878cf70f03e46a33464ae01b541a264c14ca7e сохранён. BCS0 Host, Full Host, CP35 и повторная проверка ISO на Linux прошли, rc=0. Исправление возврата собственного CTL=1 в execlists подтверждено на модели.

Новые тесты на №103 дали 40 записей LOAD при 44 изменениях состояния перед отправкой. Пробная правка дала 0/44, штатные контроли 4/4. После четырёх слов дескриптора при потере подтверждения остаётся карантин. В legacy при CTL=1 исходная версия останавливается после LOAD с временным DMA и удержанием экрана. Режим Chuwi неизвестен. Продолжить с TL11, команда комплекта — `bash replay-103.sh all`. Согласовать безопасную отправку, раннюю проверку legacy, возврат ресурсов и диагностику. M1 на железе и аппаратные M2–M8 ещё не подтверждены.

## 2026-12-27 00:44 +05 · RUN002 CP37-D · TL10 · Итоговый повтор №103 из экспорта Git

Независимый локальный повтор по README из TL10-103-REVIEW, Linux x86_64, git archive bc9a915c99074d20b76657351d104057b7988ddb, bash recheck.sh. Основной запуск с 8 компонентами rc=0. При отдельном повторе процесс получил SIGKILL (137), причина сигнала не установлена. После удаления временных дубликатов образа повтор с теми же данными из чистого экспорта rc=0. Суммы и результат в evidence/TL10/clean-replay.txt. Из девяти ELF №103 изменились n150_offscreen_review, n150_platform_46d4_contract и n150_run002, шесть совпадают с №102, включая оба RC2. Ветка после публикации перепроверена через fetch и GitHub, дерево 04ed54a25279f3bb5911b5794d0ce588306fd766. Загрузка и установка не выполнялись.

Передача №103 на независимую техническую приёмку. [Run 51996289212](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212) SUCCESS, [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212/artifacts/17930229327), ISO 323813376 байт, SHA-256 bd38c0cbf4ce95e1186bc2a52d49f816473f8187819608d704d4fe3f0fc4a972. Результат M1 на Chuwi неизвестен. Исходный legacy при остаточном CTL=1, чужое кольцо или утрата владения остаются основаниями отказа. M2–M8 изолированы. Следующий шаг — решение TL по точному SHA-256. Нужны данные о семи позициях GGTT, завершении пары, восстановлении DMA и панели из одной сессии владельца.

Ветка fix/intel-extreme-n150. Проверенный родитель 8da2340c360e2e8b50274eeabfcd16ce1d641992. PHYSICAL HOLD.

## 2026-12-27 00:41 +05 · RUN002 CP37-D · TL10 · Live №103 · проверка образа пройдена, передача на независимую приёмку

Сборка bc9a915c99074d20b76657351d104057b7988ddb, [Run 51996289212](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212), attempt 1 SUCCESS. ISO SHA-256 bd38c0cbf4ce95e1186bc2a52d49f816473f8187819608d704d4fe3f0fc4a972, 323813376 байт. Linux x86_64, Python 3.12, binutils. bash inspect/recheck.sh с Live ZIP и диагностикой rc=0. Повторно сверены 105 сумм, EFI/ESP, GOP, ядро, BFS, 26 активных HPKG, девять ELF с RC2 и UserBootscript. Отдельно проверены 34 места вызова возврата, две встроенные проверки STOP и покоя, 108 позиций ABI и 1479 подмен инструкций. Переход на фактические регистры и хеш capture №103 отражён в experiments/run002/evidence/TL10-103-REVIEW/README.md. Модель 133/133. Компоненты №3 проверены отдельно, M2–M8 не активированы в Live. Последний физический результат №101 BLOCKED, №102 HOLD. QEMU и запуск на Chuwi не выполнялись. Первый следующий шаг — независимая техническая приёмка №103 для этой суммы. Нужны данные о выдаче семи позиций GGTT, фактическом состоянии BCS0, возврате VT-d, сохранности панели и очистке. Без допуска TL и решения владельца не загружать.

Ветка fix/intel-extreme-n150. Проверенный родитель b5b281075b1deb4f7e6a909488f9dc033eaba6d9. PHYSICAL HOLD.

## 2026-12-27 00:37 +05 · RUN002 CP37-D · TL10 · Live №103 собран и скачан

Actions [51996289212](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212) attempt 1 SUCCESS, job 160765794146, 16/16, n150-live.yml@bc9a915c99074d20b76657351d104057b7988ddb. Git tree 5e08093c05861bc33f51b4e3667e014e02d022e3. Получены [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212/artifacts/17930229327) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212/artifacts/17931605885). Linux x86_64, сверка размеров и SHA-256 по GitHub, unzip -tq обоих rc=0. Извлечённый ISO 323813376 байт, SHA-256 bd38c0cbf4ce95e1186bc2a52d49f816473f8187819608d704d4fe3f0fc4a972 совпадает с файлом runner. Суммы в evidence/TL10/live-103.sha256. Проверка патча, Git ancestry и исходников сборки rc=0. Далее сверить исполняемый код, состав образа и путь возврата. QEMU и физическая загрузка не выполнялись.

Ветка fix/intel-extreme-n150. Проверенный родитель 430b6cdf77d58ca5d9fa877276a7a45b7b8f19a1. PHYSICAL HOLD.

## 2026-12-27 00:34 +05 · RUN002 CP37-D · TL10 · Регрессия реального capture №101 и повтор Full Host

Linux x86_64. SHA-256 исходных журналов №101 4/4. python3 -B tests/run002-probe-stack/test-owner101.py . <private-dir> rc=0, /bin/sh и Bash, EARLY/RUN002 побайтово, ROUTE восстановлен, syslog совпадает, BLOCKED сохранён. Личные данные не публикуются. run-host-tests.sh на 9a53be8 rc=0, cmp всех 133 синтетических сессий с исходниками №103 rc=0. Хеши в evidence/TL10/qualification-extra.txt. В дорожной карте разделены M1–M8, модель и целевое устройство. Run 51996289212, bc9a915c99074d20b76657351d104057b7988ddb, прошёл host, CP35 и staging, началась нативная сборка. Проверить завершение и артефакты. №102 HOLD. Физических результатов TL10 нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 9a53be813afac45e8f623d5c82adab09639af4d2. PHYSICAL HOLD.

## 2026-12-27 00:28 +05 · RUN002 CP37-D · TL10 · Передача трёх плоскостей AVFrame в очередь плеера

Добавлена упаковка YUV420P и YUV420P10LE в NV12 и P010 для уже декодированных кадров SDR. Проверяются плоскости, цветовой формат, верхние биты 10-разрядных данных и перекрытие последней плоскости с назначением до записи. Для ограниченного диапазона матрицу по-прежнему выбирает вызывающая сторона. Код плеера изолирован от однократного Live и не меняет ни один из 99 файлов компонентов.

Linux, test-surface-queue.sh с n6.1.5 rc=0. 48 кадров из восьми программных потоков, четыре сочетания формата буфера и цветовой матрицы на каждый кадр, 192 проверки вывода. В отрицательном тесте 5×3 исправлен индекс последнего U в эталоне с 17 на 20. ASan с отключённым LSan и UBSan rc=0. Новый Full запущен дополнительно для этой ветви кода. №103 на SHA bc9a915c99074d20b76657351d104057b7988ddb (51996289212) прошёл обе проверки host, CP35 и staging, сейчас этап нативной сборки. Далее проверить статическую связь кода возврата в реальном образе.

Ветка fix/intel-extreme-n150. Проверенный родитель 671a6a0348d0d95c2ef7089485c5661857c6b268. PHYSICAL HOLD.

## 2026-12-27 00:23 +05 · RUN002 CP37-D · TL10 · Независимый эталон OpenGL для сцены RCS

Вне сборки Live №103 добавлен тест rcs/test-egl-reference.sh. На Linux с закреплёнными Khronos EGL-Registry и OpenGL-Registry, GCC 14.2, UBSan, EGL 1.5 и OpenGL 4.5 Mesa llvmpipe rc=0. Вершины получены из stageMappedRcs, выполнены 64 чтения BGRA через два PBO и GLsync. Проверены все пиксели и 192 случая старого изображения. Во всех кадрах нативный RCS остался Pending. Результат в evidence/TL10/egl-host.log. Iris на целевой ОС не запущен. Образ и набор исходников работающего раннера зафиксированы на bc9a915c99074d20b76657351d104057b7988ddb. Запуск 51996289212, попытка 1, этап 1 в работе. Следом проверка результатов CP35, нативной сборки и образа.

Ветка fix/intel-extreme-n150. Проверенный родитель c910c5ae07f03fdb2425936e0d5539aabd3edfbc. PHYSICAL HOLD.

## 2026-12-27 00:21 +05 · RUN002 CP37-D · TL10 · Сборка Live №103 зарегистрирована

GitHub Actions Run ID 51996289212, попытка 1, SHA bc9a915c99074d20b76657351d104057b7988ddb, статус in_progress. https://github.com/Cadiocto/Haiku-GPU/actions/runs/51996289212
Push в n150-offline-pipeline.yml вызывает n150-live.yml на том же SHA. Другая production-сборка отсутствует. Следом проверка фактических этапов и двух архивов, при отказе разбор первичного лога. Аппаратной приёмки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель bc9a915c99074d20b76657351d104057b7988ddb. PHYSICAL HOLD.

## 2026-12-27 00:21 +05 · RUN002 CP37-D · TL10 · Кандидат Live после локальной квалификации

Linux x86_64, GCC 14.2, UBSan. Полные run-bcs0-host-tests.sh и run-host-tests.sh rc=0. Побайтово совпали 133 возврата на двух стендовых прогонах, 233/233 перехода VT-d, проверки V1–V4 и scan4 пройдены. CP35 paths и replay rc=0, проверка 248 случаев ссылок по закреплённому module.cpp rc=0. Включена проверка шести точек возврата в ELF, 11 модульных тестов и отрицательный контроль по старому бинарнику №102 прошли. Суммы первичных результатов в evidence/TL10/host.sha256. Компоненты №3 проверены отдельно. Публикация запускает единственную проверку Live. Далее немедленно записать ID, SHA и попытку, проверить нативные выходы и скачать образ при успехе.

Ветка fix/intel-extreme-n150. Проверенный родитель 86ff8f58bfb52bb5fe7fa31c36b46a82404ad050. PHYSICAL HOLD.

## 2026-12-27 00:18 +05 · RUN002 CP37-D · TL10 · FFmpeg, libva, GmmLib и точные исходники ОС

В отдельные каталоги получены закреплённые версии RenkuOS, FFmpeg n6.1.5, Intel libva 2.22.0 и GmmLib 22.5.5. После выбора доверенного CA рабочего Git все четыре SHA проверены. Повтор stage.py на исходниках ОС 1bc93cc8 и побайтовое сравнение STAGED.sha256 с №3 дали 99/99. Патчи Media Kit и renku-vaapi применимы. Linux, GCC 14.2, rc=0 для test-frame-publication, libva/test-host, test-video-pump и test-vaapi. Для двух последних использованы собранные заголовки n6.1.5.

Добавлен тест с настоящей libavutil.a этой версии. test-surface-queue.sh с путём FFmpeg rc=0. 48 программно декодированных кадров, 96 публикаций в двух матрицах с очисткой и освобождением AVFrame до преобразования. Для gmmlib/test-host.sh восстановлены цели компиляции GmmLib, limits.h и SSE4.1 после отказов ручной сборки C и C++. Повтор на чистом экспорте rc=0, 8 вариантов линейной поверхности до 3840×2160. См. evidence/TL10/upstream-host.txt. Нативный декодер ещё не подключён. Следом запуск Live после окончания обеих квалификаций.

Ветка fix/intel-extreme-n150. Проверенный родитель b12d3b0ac06d6cc5dbfaa08133d8784963cb3996. PHYSICAL HOLD.

## 2026-12-27 00:14 +05 · RUN002 CP37-D · TL10 · Компоненты №3 проверены, отрицательный контроль возврата

GitHub Actions 51994897048, попытка 1, SHA 5c51e541273fb6b65b4c826ead5cb9f74a7ff64e. Native-components SUCCESS. Скачан артефакт 17930826084 (1693366 байт), SHA-256 167c77fad42b9b8f25ce0cf293c7e7cc5b82f6f3d5e32e1916515639c9808c7b. Проверены восемь файлов и семь переходов app_server по дизассемблеру, определениям и релокациям. См. evidence/TL10/components-3.txt. Код компонентов в M1 не установлен.

Новая регрессия tests/run002-vtd-native/check-return-regression.sh . вернула 0. Повтор старого критерия CTL на текущем коде блокирует возврат при 7/0, тест ловит намеренную ошибку. В BCS0 host rc=1 на сравнении текстового sizeof CopyJob, 17392 → 17400 после добавления указателя park. Вынесен только размер внутреннего объекта в stderr. check-probe.sh и проверка открытия двух CLI прошли на Linux, оба варианта модуля, размеры, CAP/ECAP и побайтовое сравнение отчётов сохранены. Параллельный повтор Full прерван завершением общей оболочки, первый Full rc=0. Запущены оба полных прогона отдельными процессами. Далее проверить их окончание и новую проверку ELF перед Live.

Ветка fix/intel-extreme-n150. Проверенный родитель d99cb65e0c5c8c099c9ccfdb5b1d1361d4af3065. PHYSICAL HOLD.

## 2026-12-27 00:09 +05 · RUN002 CP37-D · TL10 · Компоненты №3 в очереди GitHub Actions

Run ID 51994897048, попытка 1, SHA 5c51e541273fb6b65b4c826ead5cb9f74a7ff64e, дерево 0cb0c66cf4b36b4631dc562ffeb0a0f5c9f709e9, статус queued. https://github.com/Cadiocto/Haiku-GPU/actions/runs/51994897048
Нативный результат ещё неизвестен. Обновлены ограничения и протоколы M4–M7 в rcs/LIFECYCLE.md и media/SURFACE-QUEUE.md. Далее проверить архив и связность вызовов. До завершения Live не запускается.

Ветка fix/intel-extreme-n150. Проверенный родитель 5c51e541273fb6b65b4c826ead5cb9f74a7ff64e. PHYSICAL HOLD.

## 2026-12-27 00:09 +05 · RUN002 CP37-D · TL10 · Нативная сборка изолированных компонентов

Интеграция проверяет override CopyRect, путь CPU при отказе и наличие новых символов в архивах. Linux, ручная проверка stage.py по точным файлам drawing с отдельным Jamfile-заглушкой дала 99 позиций, sha256sum rc=0. Повтор integration/check-host.sh, media/test-surface-queue.sh rc=0. В дополнительной группе ASan и UBSan пройдены, LeakSanitizer недоступен из-за ptrace. Выбран только триггер n150-components.yml. В момент проверки других запущенных сборок нет. Следующий шаг — сверить номер и SHA, затем загрузить файлы и проверить символы app_server.

Ветка fix/intel-extreme-n150. Проверенный родитель eff9b1e032ac6fdaf7fce3e280f7cbddf0135560. PHYSICAL HOLD.

## 2026-12-27 00:08 +05 · RUN002 CP37-D · TL10 · Поверхности NV12 и P010 до смены кадра

Очередь проверяет владение слотами и перекрытие буферов. Добавлен путь CPU AVFrame → свободная поверхность → B_RGB32 с ограниченным диапазоном BT.601/709 → подтверждённая смена кадра. Проверяются обновление часов после преобразования, поздние кадры, seek и снятие последней поверхности. Новый код плеера проверен с моделью AVFrame. Он ещё не подключён к установленному Media Kit.

Linux, g++ UBSan, run002_linear_surface и run002_media rc=0. media/test-surface-queue.sh rc=0, FFmpeg с -hwaccel none, 48 кадров из восьми программных потоков H.264, HEVC, VP9 и AV1. VDBOX, iHD, Iris и аппаратный вывод не проверены. Изолированная integration/check-host.sh rc=0, 11 объектов и два CPU-варианта. Подтверждён повторный check-capture-refs.py rc=0, все 26 проверок освобождения. Далее сборка восьми компонентов в GitHub Actions отдельно от Live. Обе локальные квалификации запущены снова на зафиксированном исходном коде.

Ветка fix/intel-extreme-n150. Проверенный родитель 994ec4cb4836bda863042a358138843b092b1da4. PHYSICAL HOLD.

## 2026-12-27 00:07 +05 · RUN002 CP37-D · TL10 · Повторное чтение частной PPGTT и передача CPU-буфера

PinnedRcsMemory перед принятием результата синхронизирует всю VM и повторно сверяет дерево, scratch и неизменяемые команды. В BufferLab введены CPU_PUBLISH и CPU_RELEASE с серийным номером и отзывом отображения, запретом записи и FREE. Старые ABI сохранены. Клиент проверяет передачу через dup, закрытие первого fd, устаревшее подтверждение. Это пока CPU, без GEM, GPU fence и Iris.

Linux, g++ и UBSan. Этапы RCS в run-host-tests.sh пройдены, tests/run002-buffer-lab/check.sh и integration/check-host.sh rc=0. В BCS0 пройдены --with-joined, TL04 и TL05. Следующая проверка check-capture-refs.py упала при компиляции из-за двух значений имени Fault в инжектируемой фикстуре. Указано полное имя ringTest::Fault, идёт повтор. Отдельная модель 248 проверок ссылок не включает эту вставку. Далее завершить очередь показа и нативно собрать изолированные компоненты.

Ветка fix/intel-extreme-n150. Проверенный родитель 36fc9b35eb37d6e403fce1317d709d6225a95a6d. PHYSICAL HOLD.

## 2026-12-27 00:06 +05 · RUN002 CP37-D · TL10 · Поверхности и прокрутка вне экрана

Для изолированной сборки M2–M3 BitmapDrawingEngine получает CopyRect с пересечением двух областей, проверкой pitch и длины. Результат собирается отдельно и переносится при полном успехе. Отказ возвращает исходную поверхность в штатный CPU-путь. Сервис держит собственный буфер до завершения и отвязки, исключая запись в освобождённый буфер закрытого клиента. Fill требует свежей записи. Изменения не включают цикл отправок в M1.

На Linux git apply --check --whitespace=error-all по пяти файлам drawing закреплённой ОС, python3 -B tests/run002_app_server_adapter.py и bash tests/run002-tiled/check.sh rc=0. В модели 2046 LOAD, 8 вариантов перекрытия и обрезки, 5 откатов, 128 повторных фиксаций. CPU 90°/270° в двух режимах, все 128 кадров совпали с полным пересчётом. Время в evidence/TL10/desktop-host.txt, без измерения обновления матрицы. Следом проверка изолированных нативных компонентов, M1 ещё на квалификации.

Ветка fix/intel-extreme-n150. Проверенный родитель 9a8d409541420da44e86f35b56df096f049858a1. PHYSICAL HOLD.

## 2026-12-27 00:06 +05 · RUN002 CP37-D · TL10 · Возврат VT-d после единственного LOAD

Исправлен неверный повтор входной проверки CTL после завершения собственного контекста. Добавлены проверка принадлежности и поколения, явное назначение park, STOP до отвязки HWSP и GGTT, повторные проверки CSB, данных и покоя. Ошибки возврата фиксируются в dma_restore. На обнаруженной смене START при отвязке исправлена потеря первой причины. Неопределённый исход удерживает страницы. Для перехода к исходному legacy с оставшимся CTL=1 безопасный протокол не подтверждён, действует отказ. Подробности и источники в research/TL10-GEN12.md и kernel/VTD-TAKEOVER.md.

Linux host, UBSan. tests/run002-vtd-native/check.sh --return-only и разбор --return, rc=0. 10 штатных, 27 отказов, 96 размещений (12 штатных и 84 отката), 133 SID через V1–V4, файлы и syslog. Сводка в evidence/TL10/return.txt. Контроль модулей 248, CP35 paths и replay rc=0. Предварительный --with-joined вернул 2 в конце при изменении запущенного скрипта. bash -n rc=0, чистый повтор в составе BCS0 и Full запущен. Push вызывает n150-live.yml на том же SHA через локальный workflow_call, блокировка общая с компонентами. Следом проверка интеграции app_server и очередей. Нативной и физической проверки TL10 пока нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 3ddfbd9b089c8453979a0e10d24e46c883759c2d. PHYSICAL HOLD.

## 2026-12-26 23:58 +05 · RUN002 CP37-D · TL10 · Проверка scan4 в обоих анализаторах

Обе проверки учитывают категории, число серий, ширину незавершённого окна, позицию guard, сброс счётчиков окна при проверке времени и необходимый контекст для no_aux. Правила выдачи памяти сохранены. На Linux тесты python3 -B tests/run002-probe-stack/test-route-tl10.py с bcs-final.va и bcs-final.va.cold и test-scan4-arithmetic.py дали rc=0. В experiments/run002/evidence/TL10/reports-own*.log 20 положительных, 25 отрицательных сессий и 1743 допустимых агрегата через Python, sh и Bash. Исходные контрпримеры больше не проходят, 76/76 согласованных модельных сессий сохранены (repro/diagnostics.py TL10).
Следующий шаг — связать подтверждённую остановку BCS0 с возвратом DMA и повторить оба набора тестов с изменённой нативной цепочкой. №102 HOLD.

Ветка fix/intel-extreme-n150. Проверенный родитель bae83795024d7594d27afc6cc01e93cdfc122be6. PHYSICAL HOLD.

## 2026-12-26 23:52 +05 · RUN002 CP37-D · TL10 · Повтор отказа возврата на №102

Проверены 47/47 записей SHA256SUMS входа TL10 и дерево c7f8784aecd545c9a76af80a2d493f60d18c68a9. На Linux с G++ и UBSan выполнен bash tl10/replay-102.sh "$PWD/repo" all, rc=0. Вход 19c5c7390d9febb78b738943d5a328faaf4fa52a. Выжимка экспериментов в experiments/run002/evidence/TL10/baseline.txt. В каждом проходе Inherited и Mixed с CTL=1 дошли до GGTT 7/7 и ENGINE_PARK_REJECTED с удержанием временного корня. Четыре контроля вернули исходный DMA. Изменение метки стадии не вернуло домен. На старом алгоритме раскладки 12/12 и частичные откаты 84/84, два противоречия диагностики приняты при 76 согласованных сессиях.
Следующий шаг — подтвердить полную остановку собственной работы до отвязки HWSP и GGTT, сохранить STOP при смене корня и проверить первую ошибку без потери карантина. №102 остаётся HOLD, физической попытки не было.

Ветка fix/intel-extreme-n150. Проверенный родитель a7aab3920b3a3d3b1f49924f334da872c9b329b9. PHYSICAL HOLD.

## 2026-12-26 23:43 +05 · RUN002 CP37-D · приёмка TL09 · №102 HOLD · следующий этап TL10

[Решение TL и воспроизведение](experiments/run002/evidence/TL10-REVIEW102.md). Live №102 из 19c5c7390d9febb78b738943d5a328faaf4fa52a проверен, загружать нельзя. Итоговый код TL09 на a5e80f4a5ea618269be3b94c8c07c302f31680b4 сохранён. BCS0 Host, Full Host, CP35 и повтор проверки ISO прошли на Linux, rc=0. Дополнительные размещения GGTT прошли 96/96.

В 2 из 2 опытов модели с сохранённым RING_VALID после одной отправки восстановлены 7/7 записей GGTT, но временный домен DMA остался активен, ENGINE_PARK_REJECTED и QUARANTINED. Все 4 контроля прошли. На Chuwi это состояние не измерялось. Дальше исправить возврат собственного контекста BCS0, стадию отказа и две проверки отчётов. Команда из комплекта TL10 — `bash replay-102.sh /путь/к/Haiku-GPU all`. M1 открыт. M2–M8 пока без аппаратного подтверждения.

## 2026-12-26 23:09 +05 · RUN002 CP37-D · TL09 · Live №102 · пакет для независимого ревью, физический HOLD

Готовый кандидат M1 — [Actions №102](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088), attempt 1, SHA 19c5c7390d9febb78b738943d5a328faaf4fa52a, дерево 00ab00a0cc0c660ff4a398810a067601c4a441e3. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088/artifacts/17927021386) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088/artifacts/17926703723). Извлечённый ISO 323813376 байт, SHA-256 fccd25acabaae6d0f5c99f615c7bf956859a4eceb1210c4ffb1063851af1b082. Это единственный рассматриваемый кандидат. Лимит загрузки №101 исчерпан.

Статические проверки образа прошли повторно, rc=0. Извлечены BOOTX64, BFS, активные HPKG, девять целей и ядро. Проверены 26 пакетов, 409 пользовательских и 176 системных ELF, 1410 связей, RC2, регистрация автосбора в файлах и отсутствие второго владельца Intel. Для двух ветвей ioInvalidate проверены машинные вызовы и контроль соседей. 1413/1413 искажений отклонены, отдельно 93/93 подмен операндов. Команды, первичные квитанции и ограничения в experiments/run002/evidence/TL09-102-REVIEW. Повторные BCS0 Host, Full Host и integration/check-host.sh после последних правок rc=0.

Независимый набор M2–M8 [Actions 51986655624](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51986655624), attempt 1, SHA 8e4fa085eb6973f95e1eaaeee1c9ad825960022a, 8/8 нативных файлов подтверждены. Он не меняет испытание №102. Настоящие многократные операции, интеграция композиции, RCS, Iris и аппаратного видеодекодирования открыты. Вся разработка сохранена в той же ветке, производственных сборок в работе нет.

Первая открытая проверка — фактический результат перехода владения и размещения на Chuwi. Автоматическая попытка запускается уже при загрузке. До отдельного допуска TL конкретной суммы и решения владельца не загружать. После разрешённого испытания проверить один комплект командой python3 -B experiments/run002/kernel/classify-candidate.py RENKU-N150-RUN002.txt --early RENKU-N150-EARLY.txt --route RENKU-N150-ROUTE.txt --syslog syslog. Сопоставить scan4, выдачу, факт одной отправки, данные обеих операций, исходные 7/7, DMA, кадр и ссылки. При неопределённости не повторять загрузку. Единственный установленный физический результат пока относится к №101.

Ветка fix/intel-extreme-n150. Проверенный родитель e727018593568ed4e3d836f1a7c2c73890c52529. PHYSICAL HOLD.

## 2026-12-26 23:07 +05 · RUN002 CP37-D · TL09 · M2–M8 · нативная сборка №2 прошла

[Actions 51986655624](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51986655624), attempt 1, SHA 8e4fa085eb6973f95e1eaaeee1c9ad825960022a, дерево 2219fe0b418d8ec5dbdaf1419f364e0fdfde626c. Исправление скрытых перегрузок подтверждено. [ZIP 17926483064](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51986655624/artifacts/17926483064) 1685424 байта, SHA-256 ebf8ac5d4294ea2b99fab8d5c5ed9f7cfcc29c4e22c94847157d1449a6eda6af, по метаданным доступен до 26 марта 2027, 18:01:55 UTC.

Проверено повторным извлечением 8/8 нативных файлов. Через PLT реального app_server подтверждены clipping, вход в адаптер, вызов TiledRenderer::fill и резервный DrawingEngine::FillRect. Для шести отдельных ELF и провайдеров ISO статические импорты разрешаются. Две библиотеки проверены по объектам и символам. Подробности в experiments/run002/evidence/TL09-COMPONENTS. Модули не установлены, служба и приложения на устройстве не запускались. Следующий шаг — завершить отрицательные проверки связности №102 и сверку содержимого повторно извлечённого ISO.

Ветка fix/intel-extreme-n150. Проверенный родитель 0863d0cdab72ef50f5f4de272ac2b0a00e1c811f. PHYSICAL HOLD.

## 2026-12-26 23:02 +05 · RUN002 CP37-D · TL09 · M2–M8 · нативные компоненты · Actions №2

Запущен [GitHub Actions №2](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51986655624). Run ID 51986655624, attempt 1, SHA 8e4fa085eb6973f95e1eaaeee1c9ad825960022a, дерево 2219fe0b418d8ec5dbdaf1419f364e0fdfde626c. Сверены событие push и ветка. На момент записи статус in_progress. Общая блокировка n150-build. Для продолжения проверить gh run view 51986655624 --repo Cadiocto/Haiku-GPU, при ошибке разобрать журнал первого отказа. До проверки конечных артефактов и независимой приёмки загрузки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 8e4fa085eb6973f95e1eaaeee1c9ad825960022a. PHYSICAL HOLD.

## 2026-12-26 23:01 +05 · RUN002 CP37-D · TL09 · M8 · нативная проверка

Исправление d1c34de855da77ef6a79d40d879957e0c6b18cad проверяется непосредственно в заголовке после применения патча. Проверены 98 файлов тестовой раскладки с новыми заголовками, контрольными суммами и bash -n. Сборка Jam сохраняет ошибки независимых целей в одном журнале при обязательном ненулевом результате любого отказа. Следующий шаг — сверить повторный run и разобрать вывод компилятора, проверить реальные объекты и ELF. Образ №102 зафиксирован отдельно.

Ветка fix/intel-extreme-n150. Проверенный родитель d1c34de855da77ef6a79d40d879957e0c6b18cad. PHYSICAL HOLD.

## 2026-12-26 23:01 +05 · RUN002 CP37-D · TL09 · M2 · устранено скрытие перегрузок в app_server

[Отдельная нативная сборка №1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51985785440), attempt 1, SHA 4acafa8170f450a76064ad502edbee00ea2dd9f1, остановилась на BitmapDrawingEngine.o. Журнал подтвердил -Werror=overloaded-virtual. Перегрузка с rgb_color скрывала BRect и вариант с BGradient. Добавлены using DrawingEngine::FillRect и override. Флаги строгих предупреждений сохранены. Патч применим на пяти исходниках RenkuOS 1bc93cc8. GCC 14.2 на извлечённых объявлениях ранее отклонял контракт, теперь компилирует все три вызова. python3 -B tests/run002_app_server_adapter.py rc=0.
Далее проверить видимость перегрузок при staging и запустить отдельный повтор полного нативного набора. CP37-D №102 не включает этот адаптер и не меняется.

Ветка fix/intel-extreme-n150. Проверенный родитель a3cc6da211965fa83bc534d95256ab392822c5f8. PHYSICAL HOLD.

## 2026-12-26 22:59 +05 · RUN002 CP37-D · TL09 · Live №102 · сборка и извлечённый образ

[Actions 51984804088](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088), attempt 1, все 16 шагов успешны. Исходники 19c5c7390d9febb78b738943d5a328faaf4fa52a, дерево 00ab00a0cc0c660ff4a398810a067601c4a441e3. Оба исходных архива получены и сверены с GitHub. Срок Actions до 26 марта 2027, 17:46:29 UTC по метаданным на момент проверки.

- [Live ZIP 17927021386](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088/artifacts/17927021386), 323826183 байта, SHA-256 f9954bc097434f5423a06e6be661a26834d49564e252ed6c00261b8164e8f599.
- [Диагностика 17926703723](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088/artifacts/17926703723), 1312899 байт, SHA-256 de745f9cc670419fdc7dec2dd8f12273334d12766c15700b13a160cad89bf8c9.
- ISO, 323813376 байт, SHA-256 fccd25acabaae6d0f5c99f615c7bf956859a4eceb1210c4ffb1063851af1b082.

105 сумм, EFI GOP, RC2, экспорты, связность, 93 проверенных операнда с 93 отрицательными контролями, стек open → probe 4648, до discover с локальными вызовами 3104. Сохранены квитанции в experiments/run002/evidence/TL09-102-REVIEW. Из BFS извлечены ядро, активные модули и скрипт. В коде ioInvalidate обнаружены две отдельные ветви вызова shadowIntact, анализатор требовал одну. Следующий шаг — проверить обе на ELF №102 с отрицательными контролями, закончить повторную сверку HPKG. Отдельная сборка 51985785440 из 4acafa8170f450a76064ad502edbee00ea2dd9f1 началась после №102. Физических результатов №102 пока нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 2a35a6f9ce1e196b5581be000ca2654bf7049b37. PHYSICAL HOLD.

## 2026-12-26 22:54 +05 · RUN002 CP37-D · TL09 · M2–M8 · нативные компоненты · Actions №1

Запущен [GitHub Actions №1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51985785440). Run ID 51985785440, attempt 1, SHA 4acafa8170f450a76064ad502edbee00ea2dd9f1, дерево accd37042318519d04ae06a052b18379d2c46de3. Сверены событие push и ветка. На момент записи статус pending. Общая блокировка n150-build. Для продолжения проверить gh run view 51985785440 --repo Cadiocto/Haiku-GPU, при ошибке разобрать журнал первого отказа. До проверки конечных артефактов и независимой приёмки загрузки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 4acafa8170f450a76064ad502edbee00ea2dd9f1. PHYSICAL HOLD.

## 2026-12-26 22:54 +05 · RUN002 CP37-D · TL09 · M8 · нативные артефакты и проверяемые контрольные суммы

Для каждого из восьми выходных файлов независимого набора сохраняются проверенные байты в каталоге objects и сумма для повторного контроля по OUTPUTS.sha256. Проверены синтаксис Jam-обвязки, фильтры и общий замок. Полный bash experiments/run002/run-host-tests.sh на 5847fa614842784e9f92405794b6663e0abb1520 завершился с rc=0, в том числе таймеры службы 2D и два режима обработки повреждений. Состав CP37-D не изменён.
Отдельное задание ставится в общую очередь n150-build за №102 (51984804088, этап 4). Зафиксировать его ID, проверить первый нативный результат и фактические выходные файлы. Установка и загрузка компонентов не запрашиваются.

Ветка fix/intel-extreme-n150. Проверенный родитель 5847fa614842784e9f92405794b6663e0abb1520. PHYSICAL HOLD.

## 2026-12-26 22:51 +05 · RUN002 CP37-D · TL09 · M2 · часы и отмена клиентской операции

Служба NativeRenderService раньше преобразовывала знаковую отметку в uint64_t и не передавала границу времени при повторном Busy. Теперь подписанная отметка проверяется до преобразования, передаётся нижняя граница submit и время каждого входа в poll. Откат и срок учитываются даже при Busy, есть жёсткий предел 1000 опросов. До отправки отменяется клиентская операция, после отправки при ошибке отделяется клиентский буфер и удерживаются ресурсы. Проверяется время реального подтверждения. Новая логика включена только в полную службу.

bash tests/run002-tiled/check.sh и bash experiments/run002/integration/check-host.sh — rc=0, 2046 модельных LOAD, отрицательное время, ноль, зависшие часы, позднее завершение, потеря отмены, противоречивый статус, остановка ОС. Продолжается полный регресс. На Actions 51984804088 SHA 19c5c7390d9febb78b738943d5a328faaf4fa52a этапы 0–3 пройдены, этап 4 выполняется. Следующий шаг — проверить вывод нативной сборки и отдельно сохранить артефакты компонентов. CI для этой записи пропущен.

Ветка fix/intel-extreme-n150. Проверенный родитель ae08e187b794599c3ffb7f01831cb8d9ed730a90. PHYSICAL HOLD.

## 2026-12-26 22:48 +05 · RUN002 CP37-D · TL09 · M8 · отдельная очередь сборки

Конфигурация N150 isolated native components рассчитана на изменения integration/ и её собственного YAML в рабочей ветке. Эти пути исключены из автоматического CP37-D при изменениях только компонентов. Сохранены одна блокировка n150-build, pinned RenkuOS, contents read, отдельный рабочий каталог. В нативном задании нет загрузки ОС или построения Live. Проверка YAML двух фильтров, ref, разрешений и блокировки rc=0. Цели 196aa5e7760cd7189da5978502989937e6c5bd8b прошли отдельный host.
Сейчас №102 51984804088 на SHA 19c5c7390d9febb78b738943d5a328faaf4fa52a. Дождаться результатов CP37-D, проверить образ и отдельно собрать и сохранить восемь выходных файлов интеграции.

Ветка fix/intel-extreme-n150. Проверенный родитель 196aa5e7760cd7189da5978502989937e6c5bd8b. PHYSICAL HOLD.

## 2026-12-26 22:47 +05 · RUN002 CP37-D · TL09 · M2–M8 · нативные цели в отдельном дереве

Добавлены восемь независимых целей Jam в experiments/run002/integration, отдельное дерево исходников, проверка объектов и ABI. Включены библиотека ядра, два драйвера с отдельными клиентами, libasdrawing, app_server и программа проверки поверхностей. Подключение поставщика GPU и загрузка модулей не выполнялись. bash experiments/run002/integration/check-host.sh — rc=0, 11 объектных файлов со стендовыми интерфейсами ОС, программа с SIMD и без SIMD, синтетические образы RCS и очередь NV12/P010. Нативная сборка ещё не засчитана. Сверены ревизии air/OS и R5, расхождения ABI и совместимость устройств описаны в research/TL09-MESA-MEDIA.md. Рабочий BCS0 Live не изменён.

Actions №102 (51984804088, attempt 1, 19c5c7390d9febb78b738943d5a328faaf4fa52a) проходит CP37-D. Сначала проверить этот run. Для отдельных целей дополнить триггер и сохранить единый замок. Полноценная аппаратная проверка отложена до независимого решения TL.

Ветка fix/intel-extreme-n150. Проверенный родитель d2f2046228bf3a2dfbdfa451a1130d9435f28663. PHYSICAL HOLD.

## 2026-12-26 22:46 +05 · RUN002 CP37-D · TL09 · CP37-D BCS0 Live · Actions №102

Запущен [GitHub Actions №102](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51984804088). Run ID 51984804088, attempt 1, SHA 19c5c7390d9febb78b738943d5a328faaf4fa52a, дерево 00ab00a0cc0c660ff4a398810a067601c4a441e3. Сверены событие push и ветка. На момент записи статус in_progress. Общая блокировка n150-build. Для продолжения проверить gh run view 51984804088 --repo Cadiocto/Haiku-GPU, при ошибке разобрать журнал первого отказа. До проверки конечных артефактов и независимой приёмки загрузки нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 19c5c7390d9febb78b738943d5a328faaf4fa52a. PHYSICAL HOLD.

## 2026-12-26 22:46 +05 · RUN002 CP37-D · TL09 · M1 · кандидат Live, проверка модулей v4

Нативная проверка требует boot item v4 в ядре, display_owner, platform_46d4_contract и offscreen и формат scan4, старые версии отвергаются. Состав CP37-D остаётся BCS0-only. Краткие результаты и суммы полных материалов — experiments/run002/evidence/TL09-HOST. Linux GCC 14.2 UBSan, bash experiments/run002/run-bcs0-host-tests.sh и run-host-tests.sh завершились с rc=0 на итоговых исходниках после уточнения API installBcs. Обе серии прошли 46 VA, 8 recovery, 21 grant и реальные маршруты сборки модельных логов для двух ненулевых выдач. CP35 rc=0. Модель ссылок по закреплённым исходникам RenkuOS прошла 248 проверок.

Этот push запускает единственный CP37-D Offline Pipeline. Сразу проверить Actions по SHA кандидата, записать run ID и attempt. После сборки требуются сверка ZIP, EFI, BFS, активных HPKG, RC2, GGTT ABI и кода исполнения. Реального LOAD на Chuwi пока нет.

Ветка fix/intel-extreme-n150. Проверенный родитель 1cea05e472bcb0930574ad8a7886c0f91b13b807. PHYSICAL HOLD.

## 2026-12-26 22:41 +05 · RUN002 CP37-D · TL09 · M1 · владение VA при холодной остановке, GGTT v4

Реализован переход от поиска только нулей к закреплению пространства ядром при первой фактически подтверждённой остановке всех двигателей с проверенным владельцем дисплея. Подробности, источники и допущения в experiments/run002/research/TL09-GGTT.md. Сверка страницы, 7 исходных 64-битных слов, отдельная маска записей, UC readback и защита возврата, проверка конфликтов с экраном и соседями, ограниченные счётчики scan4 и обе стороны разбора. Изменены только внутренние GGTT ABI, прежний scanout v3 сохранён. Лимиты 400000 и 90000 мкс сохранены.

Linux GCC/UBSan. Контроль старого дерева a9766200 — обе модели №101 воспроизводят 60928/0, без LOAD. В новом joined пути с холодным переходом получен один модельный LOAD с проверенными Copy и Fill и возвратом 7/7. На одинаковых исходных словах без передачи или с чужим поколением запись и LOAD отсутствуют. Пройдены 7 поздних конфликтов, guard, 7 прерываний установки и 16 подмен записи scan4. CP35 rc=0 на закреплённом эталоне. Исправлен тестовый провайдер MMIO, проверявший устаревшие поля. После закрытия прямого API передачи оригиналов до NativeGpuMmio идёт повтор обоих полных наборов. Следующий шаг — сверить финальные BCS0 Host, Full Host, ссылки, завершить проверки v4 нативных выходов и опубликовать кандидат. CI ещё без запуска. Фактическое содержимое PTE и результат на Chuwi остаются неизвестными.

Ветка fix/intel-extreme-n150. Проверенный родитель 043c9c1e055ba81a7712e27b02cb87ec79225f79. PHYSICAL HOLD.

## 2026-12-26 22:37 +05 · RUN002 CP37-D · TL09 · M2 и M3 · операции с прямоугольниками и поворот

Для полной конфигурации app_server добавлены TiledRenderer, ScreenDamage, путь Fill с проверкой чтением и атомарной передачей результата. Исправлены const-доступ и проверка входных размеров. Copy с перекрытием сохраняет исходник. CPU fallback учитывается отдельно. Описание и границы проверки в app_server/TILED-RENDERER.md. Минимальный BCS0 Live изолирован.

Linux g++ UBSan, bash tests/run002-tiled/check.sh и python3 -B tests/run002_app_server_adapter.py, rc=0. Два клиента, 2046 модельных LOAD до исчерпания тегов, скалярная и SSE2 обработка поворота 90/270, 1920×1200, шаг панели 4800. Проверены синтаксис staging и структура патча. Настоящие многократные отправки, композиция рабочего стола и время кадра остаются открыты. В параллельной работе M1 пройдены отдельные CP35 и VA. Следующий шаг — сверить аудит выдачи v4 и повторить bash experiments/run002/run-bcs0-host-tests.sh на завершённом файле check.sh. Production пока без запуска.

Ветка fix/intel-extreme-n150. Проверенный родитель 75456915855e28a2af4e9a6faf21971f13705bdd. PHYSICAL HOLD.

## 2026-12-26 22:31 +05 · RUN002 CP37-D · TL09 · M4–M7, изолированные буферы и очередь кадров

RCS повторно проверяет 33 страницы перед выдачей подготовленного образа. BufferLab проверяет команду-владельца и снимает CPU-отображение отдельно от объекта. Для NV12 и P010 добавлены очередь с удержанием кадров, копирование AVFrame и сравнение всех видимых отсчётов. Сведения об ограничениях сохранены в rcs/LIFECYCLE.md и media/SURFACE-QUEUE.md.

Linux x86_64, GCC UBSan. run002_pinned_rcs, run002_rcs_context, run002_rcs, bash tests/run002-buffer-lab/check.sh и bash experiments/run002/media/test-surface-queue.sh rc=0. FFmpeg программно декодировал 48 кадров из восьми потоков 96×64 с точным сравнением. Влияние на физический GPU, нативную Mesa и проигрыватель не измерялось. Изоляция BCS0 сохранена. Дальше — проверка общей ветки bash experiments/run002/run-host-tests.sh и Live M1.

Ветка fix/intel-extreme-n150. Проверенный родитель cfa675dbee87b2a6fb9f8be012befccf19c590e4. PHYSICAL HOLD.

## 2026-12-26 22:26 +05 · RUN002 CP37-D · TL09 · Проверка данных по обе стороны LOAD

CopyJob сверяет обе полные области по 8192 байта, scratch, свежесть HWSP, CSB и меток до публикации и повторно при завершении. Для клиентского BLT исходно совпадающий результат исключён инверсией только частной целевой области. Клиенту возвращаются байты проверенного буфера GPU, закрытие убирает заимствованный указатель. Внутренний предел отправки согласован с бюджетом 90000 мкс.

Linux x86_64 GCC/UBSan, тесты run002_job, dispatch, pinned, csb и bash tests/run002-policy-pair/check.sh rc=0. Воспроизведён пропуск повреждения хвоста на старом коде. Доказывает контроль данных модели. Следующий шаг — изменение ядра и повтор bash tests/run002-vtd-native/check.sh --va-only. Новый Live ещё не запускался.

Ветка fix/intel-extreme-n150. Проверенный родитель 52478138fd8c39f076bfd3d4805d42420aa612f4. PHYSICAL HOLD.

## 2026-12-26 22:24 +05 · RUN002 CP37-D · TL09 · Знаковое время и срок владения AML

NativeVtdOwner использует общие часы перехода. Проверка знака, нуля и строгого роста предшествует публикации поколения. После отказа ссылка AML освобождается. При неопределённом put повторное освобождение и новые захваты запрещены. Тестовые определения system_time согласованы с bigtime_t.

Linux x86_64, GCC + UBSan. bash tests/run002-vtd-native/check.sh --aml-only и --va-only, bash tests/run002-policy-pair/check.sh, rc=0. Включены частичный захват, откат, застывание и следующий допустимый вызов. Старый код нарушал проверку отрицательного времени. Этот дефект не объясняет №101. Дальше — проверка публикации Copy/Fill и перехода GGTT. Новая production-сборка не запущена.

Ветка fix/intel-extreme-n150. Проверенный родитель 6715367198f7e6e2675cf27dc6114955b2bff761. PHYSICAL HOLD.

## 2026-12-26 22:21 +05 · RUN002 CP37-D · TL09 · Граница защитной позиции

На Linux x86_64 проверены все 30 записей манифеста задания, 627 файлов Git, дерево и родитель. Контроль a9766200, bash tests/run002-vtd-native/check.sh --va-only и replay101.py --source с трассой, rc=0. Full и NonPresent дали одинаковые 26 полей отказа в трёх позициях. Это ограничивает выводы о содержимом PTE. Прошлый push №101 завершён, на двух последующих SHA нет push runs.

Исправлены classify-candidate.py и live-capture-bcs0.sh. При максимуме подходящих позиций и занятом guard последняя серия нулей обязана закончиться до guard. python3 -B tests/run002-probe-stack/test-route-tl07.py <baseline.va>, rc=0. На обоих анализаторах 3583/510 отклонено, 3582/510 и 3583/511 приняты. Прямой git push требует авторизации, публикация через подключённый GitHub. Дальше — связать резервирование GGTT с остановкой движков и проверить N150_TL06_LOG=/tmp/tl09.va bash tests/run002-vtd-native/check.sh --va-only. Нового Live пока нет.

Ветка fix/intel-extreme-n150. Проверенный родитель d7bb1ff8de32fc70abd4e42d3ef63afa1385cc3c. PHYSICAL HOLD.

## 2026-12-26 · RUN002 CP37-D · TL09 · Chuwi №101 BLOCKED до отправки BCS0

Владелец уже испытал №101. [Факты одной загрузки и следующий шаг](experiments/run002/evidence/TL09-OWNER101.md). Ядро сообщило no_context при inventory=60928 и eligible=0. До GPU команд не дошло. Физический повтор №101 не требуется. На a9766200 разработка исправления TL09 ещё не зафиксирована.

Продолжить с текущего HEAD. Начать с проверки адресации GGTT по scanout и парного теста выдачи при одинаковых ненулевых PTE с разными правами. Реализовать действительный путь от ядра до BCS0 и восстановления, затем квалифицировать новый Live. Модель Full и NonPresent на №101 уже сопоставлена с журналом. Оригиналы доступны в закрытом комплекте TL09.

## 2026-12-26 19:57 +05 · RUN002 CP37-D · TL08 · Live №101, передача на независимую проверку

Сборка 3192bac85c7ad7d50d2d746018a8ce70ced4dcfd, Actions 51962375985, 16/16. ISO 323 813 376 байт, SHA-256 91bc346a4119a75105092686c5cd7bb9b41913a1c5e02a8695c799f1ccd47572. Проведены модель, нативная сборка и статическая проверка. №97 и №98 запрещены. №101 HOLD до независимого решения TL и владельца. Реальное исполнение BCS0 на N150 остаётся открытым.

## 2026-12-26 19:48 +05 · RUN002 CP37-D · TL08 · №101 на нативном этапе

GitHub 3192bac85c7ad7d50d2d746018a8ce70ced4dcfd, дерево d72df1d5cbff8238112157b141786a35efd1a7bf, 596/596. Actions 51962375985 прошёл Stage 0–3. Продолжается Stage 4. Образы и аппаратные запуски HOLD.

## 2026-12-26 19:38 +05 · RUN002 CP37-D · TL08 · Actions №100, вывод оценки стека

В tests/run002-panel/run.sh фильтр шести строк теперь дочитывает всю таблицу. Все проверки защиты и pipefail сохранены. Изменён только вывод теста. Следующий запуск после завершённого №100. Допуск HOLD.

## 2026-12-26 19:36 +05 · RUN002 CP37-D · TL08 · Actions №99, корректировка хостового теста

Сборка f59a6e69d10773e72c0420e944745f2f5bd94158 остановилась на Stage 1. В отрицательных примерах 17 и 23 добавлен явный тип пустых структур. Код Live и проверки результата сохранены. Следом повтор обеих серий и одна сборка. Запуск на Chuwi HOLD.

## 2026-12-26 19:33 +05 · RUN002 CP37-D · TL08 · Офлайн-квалификация завершена, сборка Live

GitHub 49e0f57bce535dd6a97e544e5e6457b7cfc19bcf поверх 4d9350b781efa316940f5a275fb7eee8888222d6 и df00440d3525e909260b3320ba65e92b313f8a76. Сверены 595/595 файлов. Обе серии host прошли. Следом один CP37-D BCS0 Offline Pipeline и проверка обоих артефактов. Все образы HOLD до отдельного решения.

## 2026-12-26 19:30 +05 · RUN002 CP37-D · TL08 · Владение, ожидания и подтверждение результата

Объединил наблюдения времени GT, Media, Engine Park и VT-d. Добавил сверку окна выдачи, границы Busy и обязательное подтверждение семи позиций ядром. №97 и №98 HOLD. Следом завершаю обе хостовые серии и проверку анализаторов.

## 2026-12-26 19:17 +05 · RUN002 CP37-D · TL08 · Восстановление и воспроизведение

№97 и №98 остаются на HOLD. SHA-256 ISO №98 b83cdde6d482243ab3bfe26c02e7a400fd36100aba2cdd953f3fc995e6f5fb6b. Ветка fix/intel-extreme-n150, GitHub df00440d3525e909260b3320ba65e92b313f8a76. Начата интеграция ggtt-gate/v3. Следом проверка владения, времени, квитанции ядра и хостовая квалификация.

## 2026-12-26 17:59 +05 · TL07 · Live №98 собран, передан на независимую приёмку

[GitHub Actions №98](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51949677542) · [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51949677542/artifacts/17913610213) · [Доказательства](experiments/run002/evidence/TL07-98-REVIEW/README.md). Исходники 53140a5fb808de7fefd1b05a94935b351f4ae0fa. ISO 323 813 376 байт, SHA-256 b83cdde6d482243ab3bfe26c02e7a400fd36100aba2cdd953f3fc995e6f5fb6b. Сборка и статическая проверка прошли. До независимого решения TL и владельца HARDWARE HOLD. №97 не загружать.

## 2026-12-26 17:49 +05 · TL07 · Исходники опубликованы, сборка №98

Рабочая ветка обновлена до 53140a5fb808de7fefd1b05a94935b351f4ae0fa обычным продвижением поверх cce01f8083634df8914269b01ea018ee36269603. GitHub Actions 51949677542, попытка 1. Аппаратный допуск закрыт.

## 2026-12-26 17:44 +05 · TL07 · Офлайн-квалификация завершена, ожидается нативный Live

После исправлений обе полные проверки прошли. Точные сравнения времени, привязка SID и проверка одного результата пары вошли в штатный набор. Прежний №97 остаётся на HOLD. Ни одного аппаратного наблюдения TL07 пока нет.

## 2026-12-26 17:41 +05 · TL07 · Регрессия размера CopyJob устранена

Время последнего наблюдения становится временем доказательства только после retire. Восстановлен прежний размер CopyJob 17 392 байта. Проверены обе версии probe и их отчёты. Запущена повторная квалификация перед публикацией. Оборудование не использовалось.

## 2026-12-26 17:36 +05 · TL07 · Контроль таймера, SID и возврата GGTT

В код интегрированы непрерывный отсчёт 90 мс, проверка SID до профиля, запрет повторной попытки и подтверждение одной отправки с проверенным возвратом семи позиций. На модели пройдены все 119 расположений. Следующий этап — полная офлайн-квалификация. Физический запуск HOLD.

## 2026-12-26 17:31 +05 · TL07 · Решение TL по №97 и проверка начального исправления

№97 остаётся на HOLD. Стенд TL принял выделение GGTT, фактическое исполнение на Chuwi неизвестно. Воспроизведены нарушения монотонности при старте и первом опросе. Идёт доработка времени, SID и проверки отчётов. Аппаратных запусков нет.

## 2026-12-26 16:51 +05 · TL06 · Live №97 проверен по двум артефактам

Сборка №97 от 26.12.2026, исходники GitHub `aa4108ab9a170df04b6eb9378e0d0283e008e738`. ISO 323813376 байт, SHA-256 `55cfa9764b2bafb823a2c36bbca8d3ac60fd43e6e97b7d63d6d739beb59f6117`. Статика пройдена. Запуск на Chuwi и приёмка HOLD до решения TL и владельца. На устройстве не проверены выдача VA, BCS0, сохранение кадра и возврат. Повтор №93–96 исключён.

## 2026-12-26 16:30 +05 · TL06 · BCS0 на точном выделении ядра

Кандидат к последовательной сборке. Офлайн-проверки пройдены. На Chuwi доступность адресов и работа BCS0 остаются неизвестными. Повтор №93–96 исключён. HOLD до решения TL и владельца.

## 2026-12-26 16:30 +05 · TL06 · Единая сессия EARLY, RUN002 и ROUTE

Устранено объединение разных попыток в отчёте. Ограничения на аппаратные действия остаются. В модели подтверждены новые журналы, испытание Live ожидает решения TL и владельца.

## 2026-12-26 16:29 +05 · TL06 · Передача EFI и реестр GGTT ядра

EBS и владение адресами разделены. Ядро выдаёт точную маску на один запрос. Оценка по хосту, реальное пространство Chuwi неизвестно. Нужна проверка интеграции и нового образа. HOLD.

## 2026-12-26 16:26 +05 · TL06 · Стек, проверка загрузчика и состава образа

Модель стека прошла 10 групп тестов. На №96 подтверждены 4648 байт до decodeLayout и 2536 до discover. Аппаратный допуск HOLD.

## 2026-12-26 16:25 +05 · TL06 · Состав Live и зависимости

Изменения минимального Live проверены на закреплённых входах 1bc93cc8 и отрицательных моделях. Образ ещё не собран. Физический статус HOLD.

## 2026-12-26 16:12 +05 · TL06 · Передача A2 и воспроизведение

№96 заблокирован до DMA. Начато разделение владения экраном, допуска к странице таблицы и выдачи адресов в ядре. Аппаратный статус HOLD.

## 2026-12-26 · TL06 · оба эпизода №96 завершены до отправки

[Результат владельца](experiments/run002/evidence/TL06-OWNER96.md) — два эпизода одного накопленного журнала, оба BLOCKED, plan_ggtt, 8/8 без плана в каждом, GPU NONE, DMA NOT_STARTED, очистка OK. База 675953dfe453373b2110ca389376147b10003baa. Новый приоритет — выделение GGTT с подтверждённым владельцем. №93–96 не повторять. Остальные аппаратные этапы ожидают допуска.

Сверены 11 файлов на диске. Исправить завершение опроса ROUTE по старой загрузке и недостающие зависимости Live. USB/FAT требуют отдельного разбора. Нет доказательства их причинной связи с отказом GGTT.

## 2026-12-26 · TL05 · Восстановление теста probe из ZIP

Исходники №96 и результаты CI не менялись. При воспроизведении из ZIP на Linux все деревья Git совпали. В прогонах BCS0 с пустой историей команда git archive не нашла 43a09ab (rc=1). Добавлен шаг импорта закреплённого probe-base.pack с контролем дерева. Объект есть в исходном комплекте TL05. Предыдущий коммит передачи `43594c2bf71ed6e5a54fb11db271b249472d39b9`. Проверка ISO остаётся статической, физический статус HOLD.

## 2026-12-26 · TL05 · Передача №96 на независимую проверку

[Комплект TL05-96-REVIEW](experiments/run002/evidence/TL05-96-REVIEW/README-RU.md) сопровождает [Live №96](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903838073). Исходники сборки `e428e7bd85db639e1ae90601aee507802553a08b`, журналы после проверки `72e49eddbad484477c6b735e946174b0bc09dc40`. ISO 323813376 байт, SHA-256 `97efe2319a6b684cd7614e022d782a9fd9e81410048fb8c7c7537030f4e4fa7a`. Загрузка HOLD до решения TL и владельца.

Ветка дополнена только журналами и доказательствами, сборка не менялась. После проверки 609/609 файлов исходного локального архива прервалась связь с хостом до передачи. Для скачивания через ZIP GitHub восстановлены проверенные патчи, результаты и опись файлов. Воспроизведение трёх разностей по данным GitHub совпало с целевыми файлами на всех 7 + 50 + 5 путях. Полный вывод CI доступен в [диагностике](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563/artifacts/17903813028). Упомянутые в предыдущей записи каталоги replay/ и logs/ относятся к исходному локальному архиву. Порядок проверки варианта GitHub приведён в комплекте.

## 2026-12-26 14:21 UTC+5 · TL05 · Live №96 собран, проверен без загрузки

[GitHub Actions №96](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51925663563), запуск 51925663563, попытка 1, прошли 16/16 шагов. Сборка `e428e7bd85db639e1ae90601aee507802553a08b` на дереве `c8ca61e291b6e76e63fc15d0dd22bda0f7df44ea`. ISO 323813376 байт, SHA-256 `97efe2319a6b684cd7614e022d782a9fd9e81410048fb8c7c7537030f4e4fa7a`. Собран и проверен статически. Ожидается независимое ревью TL. Физический запуск, установка и повтор №93–95 не выполнялись. Аппаратный статус HOLD до решения TL и владельца.

## 2026-12-26 14:04 UTC+5 · TL05 · Кандидат к сборке после проверки на Linux

GitHub b0ac84c2c264927405e57c3b72e6a59cd17d443c соответствует эталону TL05. Изменения драйвера прошли локальный прогон. Нативный ISO и поведение N150 ещё не проверены. Установка и загрузка HOLD.

## 2026-12-26 13:57 UTC+5 · TL05 · Владение GGTT и границы перехода VT-d

Реализован одноразовый выбор до восьми 2-МиБ окон под общей арендой PCI, экрана и VM. Сохраняются рабочие RC2, GOP, поворот, SMAP и VT-d. Текущий статус — проверка на хосте, допуск на загрузку отсутствует.

## 2026-12-26 · RUN002 / CP37-D · TL05 · №95 BLOCKED до submit

Одна Live-проба завершена. GOP 0/0, SMAP включён, picture=equal, cleanup OK. В единственном окне GGTT 0 нулевых слов из 512, metadata=281, plan_ggtt/no_context. DMA NOT_STARTED, GPU NONE, submitted=0, verified=0. Повтор №93–95 не требуется. Далее выбор одного доказанно доступного окна на уровне владельца. Тестовая модель пока не подключена к драйверу. См. experiments/run002/evidence/TL05-OWNER95.md.

---

## 2026-12-26 · RUN002 / CP37-D · TL04 · Live №95 · сборка и статическая проверка завершены · ожидание TL

[CP37-D BCS0 Offline Pipeline №95](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51916233674), run 51916233674, попытка 1, 16/16. Исходники 662dacad8348ce8064dae0e5d09394bf2507798e, дерево 2b91d91332f53144f14bc23208dee8d115349919. Один Live 323813376 байт, SHA-256 `3230d967a02dab2aebfe63fd0489b3618b4c9ec0b2174c256e25ef3b0b534f46`. Журнальный коммит только фиксирует результат. Образ не загружался. №93 и №94 не использовать. Нужна независимая приёмка TL до решения о физическом запуске №95. Причина №93 UNKNOWN, аппаратная пара Copy и Fill не проверена.

## 2026-12-26 · RUN002 / CP37-D · TL04 · Ссылки отчётов и квалификация кандидата

Кандидат TL04 подготовлен для одного штатного запуска CP37-D. Исправлен ложный успех при потере ссылки на отчёт, сохранены 39 штатных трасс и отдельная проверка 8 новых. Локальные BCS0 Host, Full Host, CP35, GOP и VT-d пройдены. Физическая причина №93 UNKNOWN. №93 и №94 не загружать. Новый Live требует отдельной приёмки TL.

## 2026-12-26 · RUN002 / CP37-D · TL04 · Неполная установка и возврат GGTT

Семь фактических слов сверяются с состоянием подтверждённых записей на каждом этапе, включая частичный возврат, инвалидацию и конечную выборку. Потеря подтверждения записи блокирует дальнейшее использование. Linux host 252/252 по двум непоследовательным планам. Нативный кандидат пока не выпущен. №93 UNKNOWN, №93 и №94 HOLD.

## 2026-12-26 · RUN002 / CP37-D · TL04 · Срок отправки и сквозные отказы

Локальный Linux host. Повторены 27/27 сумм задания, контроль №94 и три патча TL04. На модели закрыты выход за 90 000 мкс внутри последней защиты LOAD и опоздание сверки экрана. Включены восемь независимых сквозных отказов. №93 UNKNOWN, №93 и №94 HOLD, аппаратных выводов нет. Далее проверка частичного возврата GGTT и ссылок отчётов.

## 2026-12-26 · RUN002 / CP37-D · TL03 Live №94 HOLD · TL04 локальный патч

№94 прошёл проверку артефактов. Аппаратный допуск не выдан из-за воспроизводимой потери контроля над адресами GGTT в модели после prepare. №93 и №94 не загружать. Физическая причина блокировки №93 по-прежнему UNKNOWN. Аппаратная отправка BCS0 на Chuwi не подтверждена.

Исправление TL04 проверяет семь фактических PTE под действующей защитой владельца. Контроль после prepare на старом коде дал 4 слова дескрипторов и 1 LOAD, на патче 0 и 0. Пройдены 168 сценариев нижней модели, отдельно 5 сквозных сценариев карантина. Нового нативного образа с этим патчем нет. Следующий шаг — интеграция Coding Agent, проверка времени и возврата ссылок, затем один кандидат CP37-D и отдельная приёмка TL.

Восстановление по публичной базе 2244d600d69e97bd53c2309920ec3325c7e68759 с проверкой нового HEAD. Патчи TL04 из одного архива применяются один раз. После интеграции сверь текущий RUN-LOG.md.

---

## 2026-12-26 · RUN002 / CP37-D · TL03 · Live №94 · сборка и статическая проверка завершены

[CP37-D №94](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51908062022), попытка 1, успешно 16/16 шагов. Сборочный коммит a5c501525cbfb943715f1b827cc4ddc75462c107. ISO 323813376 байт, SHA-256 4aff349d043b3aaa222a45dd0b2bda451d687b07f44b0d9f3eae8784521edbe1. Ожидается независимое решение Technical Team Lead по этому образу. №93 повторно не загружать. Физическая причина его блокировки UNKNOWN. На Chuwi выполнение Copy + Fill ещё не подтверждено.

---

## 2026-12-26 · RUN002 / CP37-D · TL03 · Подготовка BCS0, итог ядра и поздний сбор

Кандидат TL03 собран в исходниках на базе GitHub 7d0ce217fb1d7a3871bbbcc9d4c9584715448bc8 (индекс после b2fc1bbf3fe5466337cda2479f191b3a4a6f5bfe с решением TL и owner evidence). Воспроизведены и исправлены ошибки доступа GGTT и потери диагностики. Подтверждён один LOAD на успешной модели. Для Chuwi причина №93 остаётся UNKNOWN, физическое выполнение пары не доказано. Далее единый CP37-D через push, без загрузки устройства.

---

## 2026-12-26 · RUN002 / CP37-D · TL03 · Проверка индекса GGTT и воспроизведение №93

Воспроизведены и ранний INVALID, и неоднозначный BLOCKED до отправки. Применён точный TL03-index.patch, исключена промежуточная адресация вне узкого отображения PTE. Физическая причина №93 остаётся UNKNOWN. Следующий шаг — сохранить отказ подготовки до очистки и дождаться терминальной записи без повторной команды.

---

## 2026-12-26 · TL02 · №93 загружен, Copy + Fill заблокирован до отправки · TL03

[Итог аппаратной попытки и поздний отчёт](experiments/run002/evidence/CP37D-RUN93-OWNER.md). SMAP включён, GOP 0/0, picture=equal. Поздний результат BLOCKED за 8,009491 с, startup=0, cleanup=OK. Отправка отсутствует, DMA не переключалась. V4 reason=none. Общий код MEMORY_POLICY_REJECTED скрывает точное место отказа. Следующий шаг — подготовка задания, GGTT и исправление автосбора. Допуск №93 использован.

## 2026-12-26 · TL02 · Принят образ №93 для одной диагностической загрузки владельцем

[Actions №93, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426) · исходники `ea61158ef29da6b7bb40bfa09c5d893daecb6c65`. Допуск TL действует только для RenkuOS-N150-BCS0-Live.iso, 323813376 байт, SHA-256 `d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851`.

Сверено 518/518 файлов дерева `517d1e312fbc9d33916d3644bdc00833ee2fff82`. В следующем коммите `959e5c04ea3e5e847d45f1e138446ed77ea8e3f1` изменены только пять документов. Пересборка для текущего допуска не требуется.

На момент решения загрузок ISO, QEMU/OVMF и физических испытаний №93 нет. Проверка BCS0 может начаться до рабочего стола. Только отдельный Live USB на Chuwi MiniBook X N150 без установки, без изменения BIOS, SMAP и VT-d. Один запуск, остановка при первом сбое или неясном результате. Следующая точка — исходные RUN002, ROUTE при наличии и syslog либо фото первой ошибки от владельца. Отсутствие повторной паники №92, регистрация GOP, поворот, Copy, Fill и восстановление VT-d требуют проверки на ноутбуке. Подробности и критерии в RUN-LOG.md.

## 2026-12-26 · RUN002 / CP37-D · TL02 · BCS0 Live №93 собран, ожидается независимая проверка образа

[CP37-D BCS0 Offline Pipeline №93](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426), попытка 1, успешно. Источник сборки ea61158ef29da6b7bb40bfa09c5d893daecb6c65, дерево 517d1e312fbc9d33916d3644bdc00833ee2fff82. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17876818352) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17877296132) сверены с GitHub. RenkuOS-N150-BCS0-Live.iso, 323813376 байт. SHA-256 `d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851`.

105 контрольных сумм, ядро с GOP, 9/9 ELF, RC2, HPKG и ESP проверены на хосте. Документация после сборки отделена от исходного SHA. ISO_BOOT, QEMU_OVMF, PHYSICAL_GPU — NOT_RUN. Последний физический результат — SMAP PANIC №92. Не повторять №92. Следующий шаг — решение независимого TL по конкретному SHA-256 №93 и отдельный допуск владельца. Подробности в experiments/run002/evidence/TL02-BUILD.md.

---

## 2026-12-26 · RUN002 / CP37-D · TL02 · сверка поставленного ядра GOP

TL01 принят независимым TL на Linux. Владелец разрешил CI для незагруженного BCS0 Live. Принятое дерево 95b4452925c2ff3f639dd252ced07c2a29356f28 опубликовано в fix/intel-extreme-n150 как 869d535184e81ecf6489ce0f4d62f26ec1a3b074. В этом изменении добавлены контроль ядра в haiku.hpkg внутри ISO и диагностика post_vm и post_modules. Проверки хоста пройдены. Нативный результат ожидается. Последний физический результат #92 SMAP PANIC. Загрузка на Chuwi без отдельной приёмки конкретного SHA-256 закрыта.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 · возврат ссылок и итоговые регрессии

**На независимое ревью TL. Только Linux host.** Локальный родитель 621fc888bd02924404dd9c4773bea7a5af406c39. Контрольные точки ed4e6b4 и 9d918c8 входят в историю fix/intel-extreme-n150. Для восстановления взять REVISION и TREE из поставки и выполнить bash replay/check.sh в отдельной распаковке. В GitHub изменений от исполнителя нет.

Утрата подтверждения put_module при получении профиля или возврате аренды не допускает успешного итога. Девять новых отказов проверены. Оба хостовых набора, CP35 и маршрут вернули 0. [Детали и предел](experiments/run002/evidence/TL01-GOP.md). Неподтверждённое владение остаётся BLOCKED, неопределённое состояние после действий требует карантина. Нового физического результата нет. Публикация, CI и следующие этапы закрыты.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 TEAM + A1 · интеграция на Linux

Ветка fix/intel-extreme-n150. Удалённая точка 9d918c8958950957d04bda238fe0ca122ef23ce5, локальный родитель ed4e6b463593582c5c49a1f202eed85c6c331406 сохранён. Локальная интеграция консоли, владельцев, отчётов и стендов. Точный коммит определяется по первому добавлению [записи TL01](experiments/run002/evidence/TL01-GOP.md). Старые указания ниже относятся к своим датам.

BCS0 на хосте прошёл. В одном задании отдельные результаты Copy и Fill. Без доказательства поколения и диапазонов до снимка упражнение блокируется. При неизвестной публикации владелец и память остаются в карантине. Следующий контроль касается ошибок возврата ссылок. Ожидается независимое ревью. Публикация и все запуски на целевой платформе закрыты.

---

## 2026-12-26 · RUN002 / CP37-D · локальный кандидат после #92

**Ожидает независимого ревью. Аппаратный допуск закрыт.** Ветка `fix/intel-extreme-n150`, удалённая база `9d918c8958950957d04bda238fe0ca122ef23ce5`. Последний собранный код #92 — `d21536d3e067db588e43c2033e6e4b57cb590930`. После успешной CI на Chuwi зафиксирована SMAP PANIC. В этой точке изменён только локальный кандидат и его проверки. Старые разрешения на загрузку истекли.

Первичная область WC теперь запрашивает 0x10, приложение получает отдельный RW-клон. Первый отказ запрещает новую работу. Проверки через границы park и откат, BCS0 host, full host и CP35 завершились на Linux. **Остаётся блокировка** — штатный GOP допускает запись и клонирование, нет гарантированного исключения консоли. Защита отклоняет упражнение до записи таблиц и смены корня VT-d. #84 требует отдельной проверки MOCS3.

Восстановление из частного ZIP ревью через `bash replay/check.sh`. SHA локальной точки в `REVISION` пакета и в `git rev-parse HEAD` восстановленного дерева. [Проверки, ограничения и восстановление](experiments/run002/evidence/CP37D-SMAP-HOST-2026-12-26.md). Продолжать с проверки патча и протокола исключения записи. Публикация, сборки и аппаратура остаются закрыты.

---

## MASTER HANDOFF OVERLAY — 2026-12-25

Current published branch snapshot before this documentation-only sync: b99a5b83b421b409ca2e8c5343cda839b8243ca6. Last source/build SHA: d21536d3e067db588e43c2033e6e4b57cb590930. Pinned RenkuOS source: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.

Owner physical Run #92 KDL is a later physical event than its offline CI run: SMAP violation in NativeDisplayOwner::picture() during initial display snapshot/quiesce; ELF frame matching is 8/8 with #92 diagnostics. This is strong binary attribution, not proof of the USB-written ISO hash. BCS submission is not established; final DMA, cleanup, restoration and quarantine after panic are UNKNOWN.

The complete receiving-lead handoff, answers, artifact provenance, known gaps, source recovery script and first host-only task are in experiments/run002/evidence/MASTER-HANDOFF-2026-12-25.md. Historical entries below are preserved.

---

## MASTER HANDOFF UPDATE — OWNER PHYSICAL RUN #92 · 2026-12-25

**Remote baseline:** authorized branch `fix/intel-extreme-n150`; incoming HEAD `28aa06d79580cfe1ea8f92fe6714fe2bf06cb8a3`. Latest code commit and Run #92 build source: `d21536d3e067db588e43c2033e6e4b57cb590930`. Two intervening commits are documentation-only. Pinned RenkuOS source: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.

**Build result — PASS, offline only:** Actions Run #92 / `51767905819`, job `160038111120`, source `d21536d...`, attempt 1; Stages 0–6 PASS, 9/9 ELF64 targets, RC2 baseline 3/3 and accelerants 2/2 identical, HPKG/EFI/ESP and unbooted ISO generation PASS. ISO expected payload `RenkuOS-N150-BCS0-Live-92.iso`, 323,813,376 bytes, SHA-256 `f88b6f422a0cca7d704de8b348f6e80aeef15b8dd0df529ecb613dbd61518c24`; artifact 17841927126, ZIP SHA-256 `366c2b911d20f7c073fe471f971e25d044791ac34eba8a8569659717ede914fd`.

**Physical result — PANIC:** a later owner-supplied KDL photograph documents a physical Run #92 attempt. ELF stack verification matches 8/8 frames to the #92 diagnostic modules. This is strong binary attribution but not proof of the USB-written image hash. The ISO ZIP was not re-downloaded during this handoff pass; the inner digest is the previously journaled build verification, not a fresh USB hash.

**BCS0 hardware acceptance — NOT QUALIFIED:** the automatic exercise path entered and panicked with an SMAP violation in `NativeDisplayOwner::picture()` during initial scanout snapshot / cache-policy engine-quiesce preparation. The photograph does not establish a BCS0 submit, retirement, data verification, final DMA state, cleanup, restore or quarantine outcome. These fields are UNKNOWN / NOT ESTABLISHED, not zero and not inherited from Run #66.

**Likely source cause (not hardware-PTE proven):** `N150Panel.inc` creates the kernel-address-space physical scanout mapping with `B_READ_AREA | B_WRITE_AREA`. Pinned x86-64 VM semantics preserve these user bits while adding kernel permissions; PTE construction sets `X86_64_PTE_USER` when `B_USER_PROTECTION` is present. The kernel's raw read from `area_info.address` in `picture()` can therefore fault under SMAP with AC clear. The actual live PTE was not captured. Full evidence and confidence boundaries are in `experiments/run002/evidence/CP37D-RUN92-HARDWARE-SMAP-PANIC.md`.

**Project scope:** BCS0 code and offline qualification are substantial but physical copy/fill is not accepted. Full 2D, GPU composition/present, accelerated rotation, RCS/3D, Mesa Iris/OpenGL, VCS/VDBox decode (H.264/HEVC/VP9/AV1), Media Kit/playback, recovery/soak and complete release remain NOT DELIVERED or NOT HARDWARE QUALIFIED.

**Receiving lead's first task (not executed here):** build a host-side production-path regression for separate supervisor-only kernel and app_server user views of the same panel backing, preserving WC, bounds, both picture(false)/picture(true), lifetime/lease and quarantine. Do not change driver code until the regression distinguishes the mechanism. No SMAP disable, skipped snapshot/compare or weakened VT-d/DMA/retirement/rollback.

**Stop boundary for this handoff:** no driver edits, builds, Actions, QEMU, physical boot or GPU command. Prior image authorization does not transfer to another physical attempt. Preserve the existing 90° policy, RC2, installed RenkuOS, firmware and all safety gates.

---

## CURRENT PROJECT STATE — RUN #92 COMPLETE · 2026-12-25

Run #92 — FINAL SUCCESS, all offline stages 0–6 PASS.

- Actions Run: 51767905819; job: 160038111120; URL: https://github.com/Cadiocto/Haiku-GPU/actions/runs/51767905819
- Build source SHA: d21536d3e067db588e43c2033e6e4b57cb590930; parent: 462b89dfaa2a551fc192591166d13354b45e08d7.
- Pinned RenkuOS source SHA: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.
- Stage0 repository integrity PASS; pinned source verification PASS.
- Stage1 CP37-D BCS0 host suite PASS (exit 0, CXX_UBSAN PASS, Python regressions PASS); full-project host suite PASS.
- Stage2 CP35 immutable baseline replay PASS.
- Stage3 BCS0 source/image staging PASS, including staging NativeMmioPage.h.
- Stage4 native Jam targets and minimum-anyboot PASS.
- Stage5 native inventory/RC2 PASS: 9/9 native ELF64 x86-64 targets; RC2 baseline 3/3 matched; RC2 accelerants 2/2 identical; native BCS0 stack audit PASS.
- Stack evidence: n150_offscreen_review functions=425, max fixed frame=2,824 bytes, estimated direct in-module probe chain=3,080 bytes, kernel usable stack=16,384 bytes, reserve=4,096 bytes. Imported functions, syscall callers and interrupt stack are excluded from this measurement.
- Stage6 static HPKG PASS; STOCK_KERNEL_DRIVER_IN_HPKG=ABSENT; APP_SERVER=PRESERVED; EFI/ESP PASS; compiled loader matches BOOTX64.EFI; Live ISO generation PASS.
- EFI loader SHA-256: 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19.

ISO: RenkuOS-N150-BCS0-Live-92.iso; size=323,813,376 bytes; SHA-256=f88b6f422a0cca7d704de8b348f6e80aeef15b8dd0df529ecb613dbd61518c24.
ISO artifact ID=17841927126; artifact ZIP SHA-256=366c2b911d20f7c073fe471f971e25d044791ac34eba8a8569659717ede914fd.
Diagnostics artifact ID=17841803949; diagnostics ZIP SHA-256=4b794a77b7cc148548588215d651feff200022175ece4b9dc2d9a399dbac616c.
Both ZIP digests were independently recomputed from downloaded archives and matched GitHub artifact digests. The ISO was extracted from the downloaded ZIP; its actual SHA-256 and 323,813,376-byte length matched the embedded SHA file and the artifact manifest.

Mandatory limit: ISO_BOOT=NOT_RUN; QEMU_OVMF=NOT_RUN; PHYSICAL_GPU=NOT_RUN; HARDWARE_ACCEPTANCE=NOT_CLAIMED. ISO is generated for separate Project Owner hardware review. This run proves offline BCS0 build/package/image qualification only.


The older Run #92 IN_PROGRESS block below is a timestamped interim observation and is superseded by this final successful completion record. Historical Run #85–#91 entries remain preserved.

---

## CURRENT EXECUTION CHECKPOINT — RUN #92 IN PROGRESS · 2026-12-25

Repository: Cadiocto/Haiku-GPU  
Branch: fix/intel-extreme-n150  
Current source SHA: d21536d3e067db588e43c2033e6e4b57cb590930  
Source fix commit: 462b89dfaa2a551fc192591166d13354b45e08d7  
Staging correction commit: d21536d3e067db588e43c2033e6e4b57cb590930  
Pinned RenkuOS source: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d

Run #90 (Actions 51676769046, source 7705ae5edef52e1c8caeb76910c62c01b8a7d5bd) is FINAL SUCCESS, all offline Stages 0–6 PASS. Its ISO SHA-256 is b7f2241fd3515123e332d9f27d09befbe16dc9331c56b67f69bfb35c782e30cf; ISO artifact 17805521661. Diagnostics artifact 17804499110, ZIP SHA-256 652765f12eeef604c106272627ba33081650aab9f1e8fc140e26c78ae3f61132. Run90 was offline BCS0-only qualification; ISO boot, QEMU/OVMF and physical GPU remain NOT_RUN.

Run #91 (Actions 51767196474, source 462b89dfaa2a551fc192591166d13354b45e08d7) passed Stage0–3 and Stage1 host qualification, then Stage4 failed because NativeMmioPage.h was absent from the disposable RenkuOS source staging list. The header was copied into the source module in the follow-up staging fix. Run91 diagnostics artifact 17840788974, ZIP SHA-256 d6c0d21ed349c51634e8f93ef7deed4b4649b70ecabed6087c58e2cfebb2ea12. Cascading linker missing-object errors are not separate root causes.

Run #92 / Actions 51767905819, source SHA d21536d3e067db588e43c2033e6e4b57cb590930, is IN_PROGRESS. Stage0 repository integrity PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0 source/image staging PASS; Stage4 native Jam/minimum-anyboot IN_PROGRESS; Stages5–6 pending. No Run92 native inventory, ISO or hardware outcome is claimed until the workflow finishes.

MMIO register-location correction: Intel i915 v6.16 defines FORCEWAKE_ACK_RENDER_GEN9=0xD84, VDBOX ACK at 0xD50+n*4 and VEBOX ACK at 0xD70+n*4. These are BAR page 0 (BAR+0x0000), not BAR+0xD000. BAR+0xD000 would be the wrong MMIO address. Production hardening now enforces 4-KiB bounds and BAR-page-to-DWORD index checks rather than relocating these accesses incorrectly.

Physical qualification remains Owner-controlled. Latest Owner physical blocker still reports MEMORY_POLICY_REJECTED/acquire_policy/-2147483633, cleanup 0, DMA NOT_STARTED, GPU_SUBMISSION NONE, verification NONE. No physical CHUWI test was performed by this executor. RC2 and pinned RenkuOS source remain immutable. Full 2D/display composition, RCS/3D, Mesa/Iris/OpenGL, VCS/VDBox decode, Media Kit, recovery/soak and full release remain unfinished.

---

## CURRENT PROJECT STATE — RUN #84 COMPLETE · 2026-12-25

Run #84 is a successful offline BCS0-only qualification. This closes the offline pipeline only; it does not claim that the ISO booted or that physical GPU acceleration was exercised.

- Repository: Cadiocto/Haiku-GPU
- Branch: fix/intel-extreme-n150
- Source SHA used by Run #84: 6791affc2d567e61c7f335d0e54d21e1857015cc
- Source parent: db3332eca6ebc00c7b1652f939bddc944a0387ee
- Previous documentation checkpoint / branch HEAD before this update: 3db14f653089e3f9c9793528746ad909d0c65a1e
- Pinned RenkuOS/Haiku source: 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d
- Actions Run #84: 51631553376; job 159591846793; workflow conclusion SUCCESS; job completed 2026-12-24 17:22:31 UTC.
- Workflow: https://github.com/Cadiocto/Haiku-GPU/actions/runs/51631553376

### Run #84 final stage matrix

| Stage | Result | Verified scope |
|---|---|---|
| Stage 0 | PASS | Repository integrity |
| Pinned RenkuOS checkout / hash | PASS | Exact pinned commit, clean worktree |
| Stage 1 | PASS | CP37-D BCS0 host suite and full-project host suite |
| Stage 2 | PASS | CP35 immutable baseline replay |
| Stage 3 | PASS | Disposable BCS0 source/image staging |
| Stage 4 | PASS | Native BCS0 Jam targets and minimum-anyboot |
| Stage 5 | PASS | Native output inventory and immutable RC2 qualification |
| Stage 6 | PASS | Static HPKG, EFI/ESP verification and Live ISO generation |
| Artifact uploads | PASS | ISO artifact and offline diagnostics artifact |

Stage timing from the Actions job:
- Stage 1: 17:10:17–17:11:10 UTC.
- Stage 2: 17:11:10–17:11:52 UTC.
- Stage 3: 17:11:52–17:11:53 UTC.
- Stage 4: 17:11:53–17:22:22 UTC.
- Stage 5: 17:22:22–17:22:23 UTC.
- Stage 6: 17:22:23–17:22:25 UTC.
- ISO artifact upload: 17:22:25–17:22:28 UTC.
- Diagnostics upload: 17:22:28–17:22:29 UTC.

### Native output and RC2 evidence

- Native ELF64 x86-64 targets: 9/9 PASS.
- RC2 immutable baseline: 3/3 matched.
- RC2 accelerant binaries: 2/2 identical.
- Native BCS0 stack audit: PASS.
- Probe fixed frame: 2,824 bytes; estimated direct in-module chain: 3,080 bytes; kernel usable stack: 16,384 bytes with 4,096-byte reserve. Audit scope excludes imported functions, syscall callers and interrupt stack.
- Static HPKG: PASS; stock kernel driver absent from the package; app_server preserved.
- EFI/ESP: PASS; EFI BOOTX64.EFI matches the compiled loader. Loader SHA-256: 8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19.
- RC2 reference: Run 50750119798, artifact renku-n150-24; reference SHA256SUMS PASS and accelerant manifest 2/2 identical. RC2 itself was not modified.

### Generated ISO and artifacts

ISO filename: RenkuOS-N150-BCS0-Live-84.iso
ISO size: 323,813,376 bytes
ISO SHA-256: 0348d07b4a58b710b27cb47bcb276c730576546f945bb8c33c86e3a5f402abaf

ISO artifact:
- Artifact ID: 17786348843
- Name: RenkuOS-N150-BCS0-Live-84
- ZIP SHA-256: 032cb5faa81b10e6e2038ef7f6abdd3f3a8e17db9227e4d575aec5b35974dd54
- Downloaded archive SHA-256 independently matched; SHA-256 of the ISO streamed from that archive independently matched the ISO digest above.

Diagnostics artifact:
- Artifact ID: 17787631200
- Name: CP37D-BCS0-offline-evidence-84
- ZIP SHA-256: a21be95b29b89d94c8d66f0220473502adb1b0e80f3895ffe7157827f08043e5
- Downloaded archive SHA-256 independently matched.

### Mandatory qualification limits

- ISO generated: YES.
- ISO boot: NOT_RUN.
- QEMU/OVMF: NOT_RUN.
- Physical CHUWI MiniBook X N150 GPU test: NOT_RUN.
- Hardware acceptance: NOT_CLAIMED.
- Hardware 2D acceleration: NOT_QUALIFIED.
- Hardware RCS/3D acceleration: NOT_QUALIFIED.
- Mesa/Iris/OpenGL hardware rendering: NOT_QUALIFIED.
- Hardware video decode / media decode: NOT_QUALIFIED.
- Full desktop composition and media stack: NOT_QUALIFIED.

Run #84 is strictly an offline BCS0-only build/package/ISO qualification. Nine valid native ELF outputs and two unchanged RC2 accelerants do not demonstrate that BCS0 has been exercised on the physical GPU, and do not demonstrate full 2D/3D or media functionality.

### Open physical blocker and Owner handoff

The last physical Owner evidence remains Run #66:
- first_failure=MEMORY_POLICY_REJECTED
- failure_stage=acquire_policy
- native_status=-2147483633
- cleanup_status=0
- dma_transition=NOT_STARTED
- gpu_submission=NONE
- verification=NONE
- outcome=BLOCKED

This blocker remains OPEN until a new Owner hardware report from ISO #84 is received and the exact V4 cache-policy refusal branch is identified. No cache-policy threshold, MOCS/PAT/L3CC acceptance rule or isolation rule may be weakened to make the report pass.

Next action belongs to the Project Owner: independently verify the ISO hash, boot ISO #84 on the CHUWI and return a read-only hardware report. The expected report includes the complete n150-report output and candidate-report V1/V2/V3/V4 output, particularly the V4 cache_policy_v4 record:
- reason, stage and item;
- valid_flags and native_status;
- map_mocs_pat_status and map_l3cc_status;
- owner_state and sample_stability;
- selected_pat and VM MOCS/PAT and L3CC states;
- both MOCS3 samples, all PAT sample words and both L3CC pair samples;
- cleanup_status and cleanup_first_error;
- candidate_execution and exact first failure/stage.

Also retain device identity (8086:46D4 / subsystem 1E50:8039), DMAR/DRHD/RMRR/address-width evidence, EFI inventory, boot result, kernel logs and whether the desktop was reached. The diagnostics are read-only; do not infer submission or DMA from a successful probe. No physical test was run by this executor.

After the Owner report, classify the actual V4 refusal before proposing a narrowly scoped M0 fix. Any future DMA transition or GPU submission requires separate explicit Owner approval. Then continue M0/M1 physical BCS0 qualification, full 2D and display composition, RCS/3D, Mesa/Iris/OpenGL, VCS/VDBox hardware decode, Media Kit integration, recovery/soak and full release work. The current pipeline and ISO remain BCS0-only.

Documentation-only checkpoint: the next commit must modify only the nine requested Markdown files. Do not modify source files, workflow files, RC2, generated ISO or artifact contents.

## CURRENT EXECUTION STATE — 2026-12-24 17:13 UTC · Run #84

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Candidate source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; parent db3332eca6ebc00c7b1652f939bddc944a0387ee. Branch HEAD currently includes documentation-only continuation commit 800bd8b552073345eeafb4aa900921d09d878e70; Run84 checks exact source SHA 6791aff.
- Run #84 / Actions 51631553376, job 159591846793: Stage0 repository integrity PASS; pinned RenkuOS checkout PASS; pinned SHA verification PASS; Stage1 CP37-D BCS0 host suite PASS; full-project host suite PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0 disposable source/image staging PASS; Stage4 native Jam targets/minimum-anyboot IN_PROGRESS at 17:13 UTC; Stage5–6 pending.
- Stage1 finished 17:11:10 UTC; Stage2 finished 17:11:52; Stage3 finished 17:11:53; Stage4 started 17:11:53. The latest Actions job response still reports Stage4 active with no conclusion; the log endpoint does not expose a partial native log while the job remains active.
- Run #83 / Actions 51630512626, source 4426dbf1bbf714d4759313f10dc643ef0dc46edf: Stage0–3 PASS, including BCS0 host and full-project host suites, CP35 replay and source staging. Stage4 failed on duplicate V4 release callback declarations in Run002ReportDriver.cpp; Stage5–6 skipped.
- Run83 artifact #17786807458, 75,839 bytes; SHA-256 57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936. Downloaded ZIP SHA-256 independently matched; status files confirm BCS0 host PASS, full-project host PASS, CP35 replay PASS, source staging PASS, native build FAIL.
- Run84 source fix removes stale raw acquire/release V4 helpers from experiments/run002/kernel/Run002ReportDriver.cpp and leaves only cookie-backed typed status_t callbacks with held-state/refcount management. tests/run002_platform_provider_v4.py asserts no stale raw/void overload and exactly one typed callback pair. Run84 Stage1 PASS confirms the new static regression and the full host suites.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local suite result is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native output inventory, HPKG, EFI/ESP or ISO has been qualified. Current pipeline remains BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Stage4; then Stage5 native output inventory and immutable RC2 comparison; then Stage6 HPKG/EFI/ESP/BCS0 Live ISO. Continue M0–M8 and obtain Owner-controlled physical evidence separately.

## CURRENT EXECUTION STATE — 2026-12-24 17:09 UTC · Run #84

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current source SHA: 6791affc2d567e61c7f335d0e54d21e1857015cc; parent: db3332eca6ebc00c7b1652f939bddc944a0387ee. Branch HEAD at this checkpoint is the same source commit; Run #84 uses it exactly.
- Run #84 / Actions 51631553376, job 159591846793: Stage0 repository integrity PASS; pinned RenkuOS source checkout IN_PROGRESS at 17:09 UTC; pinned hash verification and Stage1–6 pending. No result or artifact is claimed yet.
- Run #83 / Actions 51630512626, source 4426dbf1bbf714d4759313f10dc643ef0dc46edf, job 159588363476: Stage0 PASS; pinned checkout/verification PASS; Stage1 CP37-D BCS0 host PASS; full-project host suite PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 disposable BCS0 source/image staging PASS; Stage4 native Jam/minimum-anyboot FAIL; Stage5–6 skipped.
- Run83 artifact #17786807458, 75,839 bytes, SHA-256 57986982b2ca36fb0a70c2e418cb6a5a43ad7d6ea5fa864fdfd506796a3b2936. Downloaded artifact was independently hashed and matched. Its status files confirm BCS0 host PASS, full-project host PASS, CP35 replay PASS, staging PASS, native build FAIL.
- First Stage4 compiler error: experiments/run002/kernel/Run002ReportDriver.cpp:180, duplicate releasePlatformReportV4(void*) declaration. A stale earlier helper at line 159 returned void, while the actual cookie-managed callback returns status_t/int32_t as required by PlatformReportAccess.h. This caused invalid callback conversion and -Werror unused-function errors for the typed acquire/release pair. Subsequent linker missing-object errors are cascading effects.
- Run84 source commit removes the obsolete raw get_module/put_module acquire/release overloads and keeps only the cookie-backed typed callback pair with held-state and paired module reference handling. tests/run002_platform_provider_v4.py now guards against reintroducing unpaired overloads and verifies held/clear semantics.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local suite result is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native output inventory, HPKG, EFI/ESP or ISO has been qualified. Current pipeline remains BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run84 Stage1 and retry Stage4 at exact SHA. Only after Stage4 passes may Stage5 RC2/output inventory and Stage6 HPKG/EFI/ESP/ISO run. Continue M0–M8; no physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 17:05 UTC · Run #83

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Run #83 source SHA: 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2. The branch has later documentation-only commits; Run83 remains pinned to this source SHA.
- Run #83 / Actions 51630512626, job 159588363476: Stage0 repository integrity PASS; pinned RenkuOS checkout and verification PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0-only disposable source and image staging PASS; Stage4 exact native BCS0 Jam targets and minimum-anyboot IN_PROGRESS at 17:05 UTC; Stage5–6 pending.
- Stage1 passed all host/synthetic V1/V2/V3/V4 report, V4 provider/NativeCachePolicy, handoff, translated-DMA flow, VT-d predecessor, probe-stack, diagnostic-open, route-host and strict parser checks.
- No Stage4 result, native target inventory, HPKG, EFI/ESP or ISO is yet claimed. This is the first run since #67 to reach the native Jam stage. Run83 artifact listing was empty at the previous check.
- Run #82 / Actions 51630000517 failed Stage1 because classify-report.py used fixed negative offsets from the pre-V3 grammar; artifact 17785128303 SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite pass is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- Runs #71–#83 have not produced a new qualified native image/HPKG/EFI/ESP/ISO. Existing pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Stage4; then Stage5 native inventory/RC2 and Stage6 HPKG/EFI/ESP/ISO. Continue M0–M8, and keep physical GPU/DMA testing Owner-controlled.

## CURRENT EXECUTION STATE — 2026-12-24 17:04 UTC · Run #83

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Run #83 source SHA: 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2. The branch also has a later documentation-only commit 24a728ababd78552ad14269e8d696c17ad475dd2; Run83 remains pinned to the source SHA above.
- Run #83 / Actions 51630512626, job 159588363476: Stage0 repository integrity PASS; pinned RenkuOS checkout and verification PASS; Stage1 CP37-D BCS0 host qualification PASS; Stage2 CP35 immutable baseline replay IN_PROGRESS at 17:04 UTC; Stages3–6 pending.
- Stage1 passed after fixing three stale V1–V4 report assumptions in sequence: test-diagnostic-open modeled V1–V4; route-host modeled V3/V4; classify-report locates V1/V2/V3/V4/candidate by unique prefix and verifies order plus snapshot consistency. V1/V2/V3 ABI sizes/offsets remain frozen; V4 remains separate.
- Run #82 / Actions 51630000517 failed Stage1 because classify-report.py used fixed negative line offsets from the pre-V3 grammar; artifact 17785128303, 8,781 bytes, SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd, download hash matched.
- No artifact from Run83 was listed at this checkpoint; Stage2 is still running. No native Jam/HPKG/EFI/ESP/ISO qualification has occurred after Stage1 yet.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite pass is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- Runs #71–#83 have not produced a new qualified native image/HPKG/EFI/ESP/ISO. Existing pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Stage2; proceed only through the serialized stages at the exact source SHA. Then continue M0–M8 and obtain Owner-controlled physical validation. No physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 17:03 UTC · Run #83

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current code SHA under qualification: 4426dbf1bbf714d4759313f10dc643ef0dc46edf; parent de6f3af72d9275583b73d934b3b04eac3d18fed2. Run #83 checks this exact SHA.
- Run #83 / Actions 51630512626, job 159588363476: Stage0 repository integrity PASS; pinned RenkuOS checkout IN_PROGRESS at 17:03 UTC; source verification and Stage1–6 pending.
- Run #82 / Actions 51630000517, job 159586697725: Stage0 and pinned source verification PASS; diagnostic-open V1–V4 and route-host V3/V4 fixture progressed past their former failures; Stage1 nevertheless FAIL; Stages2–6 skipped. The new first failure was tests/run002-probe-stack/check-route.py:120 calling classify-report.py, which raised ValueError('invalid or inconsistent idle v1/v2').
- Root cause: classify-report.py used fixed negative line offsets for V1/V2/V4 and a prefix slice ending at the old line count. V3 had been inserted into the candidate report without updating those positional assumptions; the parser selected the wrong lines. Run #83 changes the parser to locate unique V1/V2/V3/V4/candidate records by prefix, verify order, then enforce V1=V2 and V2=V3 snapshot equality.
- Run #82 artifact 17785128303, 8,781 bytes; ZIP SHA-256 df39df4763f6e01bd4d672a5978873b087ff56f3adf0e81498fdd3289ff6b3bd (downloaded ZIP hash matched).
- Run #81 had already corrected diagnostic-open to pass V1–V4. Run #82 added the route-host V3/V4 callback; no production ioctl was removed or bypassed.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite pass is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native image/HPKG/EFI/ESP/ISO is qualified by Runs #71–#83. The pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run #83 Stage1 while keeping report consistency and V1–V4 validation strict; continue serialized qualification and M0–M8 implementation. No physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 17:00 UTC · Run #82

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current code SHA under qualification: bcdc2788dd2dedc166b119529b090feced6af028; parent 56eba70dd1bc331cf7fb61a2c4dc23d959d78f25. Run #82 checks this exact SHA.
- Run #82 / Actions 51630000517, job 159586697725: Stage0 repository integrity PASS; pinned RenkuOS checkout IN_PROGRESS at 17:00 UTC; source verification and Stage1–6 pending.
- Run #81 / Actions 51629652282, job 159585535770: Stage0, pinned source verification and the corrected diagnostic-open V1–V4 test PASS; Stage1 nevertheless FAIL; Stages2–6 skipped. The next stale mock was tests/run002-probe-stack/route-host.cpp:266, whose __wrap_ioctl accepted only READ_PLATFORM_V2 after returning V1, while the production candidate CLI correctly queried V3 and V4 as well.
- Run #81 artifact 17786271968, 8,779 bytes; ZIP SHA-256 3d7d2002b5a7673e09b6786b9050b39054790effa01cc2b5fb91b8e29f74e16a (downloaded ZIP hash matched).
- Run #82 modifies only tests/run002-probe-stack/route-host.cpp: it returns versioned V3/V4 views derived from the exact V2 snapshot, sets cleanupReported from the V2 sentinel, and validates V3/V4 structures. No kernel behavior or ABI layout changed.
- Run #80's V4 translated-DMA integration fixture and predecessor decoder tests passed; the first failure moved to read-only CLI test wrappers only.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite pass is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native image/HPKG/EFI/ESP/ISO is qualified by Runs #71–#82. The pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run #82 Stage1 while keeping V1–V4 report semantics strict; then continue serialized qualification and M0–M8 implementation. No physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 16:58 UTC · Run #81

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current code SHA under qualification: e4a048c36af68079c6dfacb5a9f17836389e0f9c; parent b23a04ceaba95d059c6af0f3686e888f628f7716. Run #81 uses this exact SHA.
- Run #81 / Actions 51629652282, job 159585535770: Stage 0 repository integrity PASS; pinned RenkuOS checkout IN_PROGRESS at 16:58 UTC; Stage 1 and later stages pending.
- Run #80 / Actions 51628571049, job 159581914470: Stage 0 and pinned-source verification PASS; Stage 1 FAIL (exit 134); Stages 2–6 skipped. The V4 translated-DMA integration fixture added in #80 passed. The first failure was tests/run002-probe-stack/check-diagnostic-opens.sh: test-diagnostic-open.cpp treated the production candidate CLI's V3 ioctl as unexpected because the wrapper only modeled boot result/V1/V2, although the CLI already requests V1–V4.
- Run #80 artifact 17786151097, 7658 bytes; ZIP SHA-256 ac163eac456513cf876598df22ca50ab2979be17edc14853b4a546d3a307e18e (downloaded ZIP hash matched).
- Run #81 extends the read-only CLI test wrapper with V3/V4 structures, exact size checks, one request per version and V3/V4 validators. Source file: tests/run002-probe-stack/test-diagnostic-open.cpp. No production ABI or kernel behavior changed by this correction.
- Run #79 separately corrected V2 sentinel versus V3 cleanupReported semantics; Run #80 then fixed the required cachePolicy callback omission in translated-DMA integration tests.
- Local checkout unavailable because github.com DNS resolution failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. No local git status or local host-suite result is claimed.
- Latest Owner physical evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0; DMA NOT_STARTED; GPU submission NONE. No physical test was run.
- No new native image/HPKG/EFI/ESP/ISO is qualified by Runs #71–#81 so far. The pipeline is still BCS0-only. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run #81 Stage 1 without weakening report/version checks; continue the serialized pipeline and full M0–M8 implementation. No physical GPU/DMA test without specific Owner approval.

## CURRENT EXECUTION STATE — 2026-12-24 16:52 UTC · Run #80

- Repository: Cadiocto/Haiku-GPU; authorized branch: fix/intel-extreme-n150.
- Current source commit under qualification: 877a4ce6a7663ad34c9649639bdbbbfd5e6c871c; parent: aa84a44585f8052c3c2e58e7e916c44a3a498dc4. This is the source SHA checked out by Run #80.
- Run #80 / Actions 51628571049, job 159581914470: IN_PROGRESS at Stage 1 — CP37-D BCS0 host qualification. Stage 0 repository integrity PASS; pinned RenkuOS checkout and verification PASS. Stage 2–6 are pending, not passed.
- Run #79 / Actions 51627994106, source aa84a44585f8052c3c2e58e7e916c44a3a498dc4: Stage 1 FAIL after the report-process/V4 fixtures passed; the integrated translated-DMA flow fixture rejected all normal profiles because its test handoff omitted the newly mandatory V4 cachePolicy callback. This was corrected in source commit #80 by supplying an epoch-checked callback that validates CachePolicyDiagnostic.
- Run #79 diagnostic artifact: ID 17785301925, ZIP SHA-256 ba3f3e0e611bfd98520f5005cf98b51eeec68883b65232d577817a0e5a16f9bd (downloaded ZIP independently re-hashed and matched).
- First Run #78 blocker is corrected: V2 uses its legacy INT32_MIN sentinel; V3 uses the explicit cleanupReported bit and treats a reported INT32_MIN as FAILED. V1/V2/V3 ABI declarations were not changed. The process regressions reached and passed in Run #79 before the later integration-flow failure.
- Local execution limitation: this environment has no successful repository checkout because DNS resolution for github.com failed. Linux x86_64, Git, GCC/G++, Clang, Python 3 and CMake are present; Jam, haikuporter, xorriso and mksquashfs are absent. Therefore no local repository git status or local host-suite result is claimed. Runner Stage 0 verifies a clean worktree for each exact candidate SHA.
- Latest physical Owner evidence remains Run #66: MEMORY_POLICY_REJECTED at acquire_policy, native -2147483633, cleanup 0, DMA NOT_STARTED, GPU submission NONE. No physical test was run by this executor.
- No new native image/HPKG/EFI/ESP/ISO is qualified by Runs #71–#80 so far; Run #79 Stage 2–6 were skipped and Run #80 has not reached them. Full 2D, desktop composition, RCS/3D, Mesa/Iris/OpenGL and hardware video decode remain NOT_DELIVERED / NOT_HARDWARE_QUALIFIED.
- Next gate: finish Run #80 Stage 1 without weakening expectations; then address every remaining failure and allow the serialized stages to run. Continue M0–M8; no physical exercise without Owner authorization.

## CP37-D Run #67 — Run66 MEMORY_POLICY_REJECTED diagnosis opened · 2026-12-24

**Branch:** fix/intel-extreme-n150  
**Source HEAD:** `ef6120939f7bdeef95462a829ea63837489f3d3c`  
**Parent:** `4c064aea9c1c634046da784999d6f9655dc2b61b`  
**Run66:** SUCCESS offline BCS0 stages 0–6; physical run BLOCKED before DMA/GPU submission.  
**Run67 status:** source trace and primary-source research in progress.  

### Run66 evidence reconciled

- Actions 51437411454, source 4c064aea9c1c634046da784999d6f9655dc2b61b, conclusion SUCCESS, stages 0–6.
- ISO artifact 17705554328; ZIP SHA-256 aa1451f1759acdc634f059c582189f67021c63e47442c89d3f7d0af732df49d0; inner ISO 323813376 bytes, SHA-256 38a8bd0389d5ac4619e3f7b713fdca40e1a58f2a6d2123e1fd790afabe70491b.
- Evidence artifact 17708035376, ZIP SHA-256 1b99c3c6b56639e95206a8b69e13f3052f1d6fb315087ea95abf2b9e6514c28a.
- Owner photographs: phase armed; prior_aw=2; selected_aw=2; format_known=1; first_failure MEMORY_POLICY_REJECTED; failure_stage acquire_policy; native_status -2147483633 (B_NOT_ALLOWED); cleanup_status 0; candidate_execution BLOCKED; DMA NOT_STARTED; GPU submission NONE; verification NONE.
- This confirms predecessor decode and register arm advanced beyond the previous Run63 large-page failure. It does not confirm DMA transition or a submitted GPU command.

### Exact source trace and unresolved branch

- CandidateBootExercise.cpp::launch() invokes CandidateEngineOwner::start().
- CandidateEngineOwner.cpp::start() invokes NativeCopySession::start().
- NativeCopySession.cpp lines64–74: NativeForcewake acquire succeeds; the powered/exclusive BCS0 owner is rechecked; then NativeCachePolicy::open() is called. A non-B_OK result is mapped to N150_FAIL_STAGE_ACQUIRE_POLICY / N150_FAIL_MEMORY_POLICY_REJECTED. NativeGpuMmio::open() is after this point and was not reached.
- CandidateBootExercise maps JobStatus::Blocked/StageFailed to the same summary and B_NOT_ALLOWED, so the public Run66 report cannot identify the inner cache-policy predicate.
- NativeCachePolicy.cpp open() has independent rejection points for epoch/owner/BAR validity; VM descriptor states at BAR+0x4000 and BAR+0xb000; map_physical_memory return; null view; and live() sample/owner validation. live() samples MOCS3, PAT0..3, and LNCFCMOCS1 twice, selects a common UC PAT index, validates the fixed tuple and rechecks owner. No current V4 subreason exists.
- The exact failing inner branch remains UNKNOWN. No guard was modified.

### VM source semantics verified against pinned RenkuOS

- RenkuOS Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, src/system/kernel/vm/vm_page.cpp, vm_lookup_page() line3149: returns NULL outside the physical page-descriptor array range, otherwise returns the corresponding vm_page slot.
- headers/private/kernel/vm/vm_types.h lines181–193 define page states, including PAGE_STATE_UNUSED.
- src/system/kernel/vm/vm.cpp lines2277–2369: vm_map_physical_memory creates a device cache, maps the area, requests arch_vm_set_memory_type with the selected memory type (B_UNCACHED_MEMORY in this driver), then maps pages. It can fail before the mapping is established.
- A NULL vm_lookup_page result is not proof of RAM ownership conflict or proof of safety outside the managed descriptor range. The existing State()!=UNUSED guard is preserved pending exact evidence.

### Primary-source pins and initial findings

- Linux v6.6 ffc253263a1375a65fa6c9f62a893e9767fbebfa; v6.16 038d61fd642278bab63ee8ef722c50d10ab01e8f; current 86d355d34e65da9a2d131bbebaa247b6b049823a.
- FreeBSD drm-kmod a6dd136bda189c218af82fb446a7f3f7b1ae32ab; its README says the DRM drivers are Linux source ported using LinuxKPI.
- WhateverXe 6a928354b034fa6f43eafba795d0293a6d8ea37c; WhateverXe-Graphics 85767abfcebaa200b4fee22a1a198d08c9bdb1b0.
- Intel media-driver 23f86d14d063add894e1dba98519823424071533; libva ef55beca983c7a6b0fa43ca6ae45a5a8e27a5a42; gmmlib 9bb7b2c24ce5b1fce3c92c6f8de7e8cf8d8ae9a1.
- Linux Gen12 MOCS entry3 = Base-Uncached: control 0x5 and L3CC 0x10. GEN12 global MOCS offsets, PAT index offsets and L3CC register packing are documented in research docket. Linux TGL PPAT default slots0..7 are 3,1,2,0,3,3,3,3. These are initialization references, not Run66 raw live values; no programming or policy broadening is authorized.
- Exact Mesa GitLab revision and exact ADL-N forcewake request/ack pair verification remain open.

### Files published in this checkpoint

- experiments/run002/research/OPEN-SOURCE-COMPARISON.md
- experiments/run002/research/ADLN-MOCS-PAT-PPAT-AUDIT.md
- experiments/run002/research/ADLN-FORCEWAKE-ENGINE-TOPOLOGY-AUDIT.md
- experiments/run002/research/RCS-MESA-IRIS-OPENGL-AUDIT.md
- experiments/run002/research/MEDIA-VDBox-VAAPI-AUDIT.md
- experiments/run002/research/HAIKU-APPSERVER-MEDIAKIT-INTEGRATION-AUDIT.md
- experiments/run002/research/LICENSING-PROVENANCE.md
- experiments/run002/research/FULL-DRIVER-GAP-MATRIX.md
- experiments/run002/evidence/CP37D-RUN67-LIVE-JOURNAL.md

### Not performed yet

No Run67 source modification, test, native build, ISO generation or hardware run. No physical CHUWI operation is authorized by this order beyond the already-completed Run66.

### Next action

Add a versioned cache-policy V4 diagnostic subreason channel while preserving public v1/v2/v3 layouts and all acceptance checks. Distinguish VM descriptor conflict, owner loss, mapping failure (with returned native status), null mapping, MOCS/PAT/L3 mismatch, no common PAT, read instability and owner loss after sampling. Build an actual open/live host mock and forcewake host mocks, run focused/local/full host tests, then one serialized GitHub pipeline.

## CP37-D Run #66 — inactive R/W entry fix under qualification · 2026-12-24

**Current branch HEAD:** `4c064aea9c1c634046da784999d6f9655dc2b61b` (Run #66 source).  
**Run #66 Actions:** `51437411454`, current status IN_PROGRESS. At this checkpoint Stage 0–3 PASS, Stage 4 exact native BCS0 Jam targets/minimum-anyboot IN_PROGRESS. Stage 5/6 not yet reported.

### Last completed build: Run #65

- Actions Run #65 ID `51435908916`, source `7a8d220af2465f0615242aa9191f25a2d23ff336`, conclusion SUCCESS; all Stages 0–6 PASS.
- BCS0 host suite PASS, CXX UBSan PASS, Python regressions PASS; full repository host suite PASS. The synthetic predecessor decoder matrix passed on this version, including 3-/4-level trees, bit 7 at PTE, 2-MiB/1-GiB leaves, capabilities, permissions as then tested, invalid formats, page ownership and recheck.
- CP35 baseline replay PASS; BCS0 source staging PASS; native BCS0 Jam and minimum-anyboot PASS; nine ELF64 x86-64 targets; RC2 baseline 3/3; accelerants 2/2 identical; native stack audit PASS; HPKG static checks and EFI/ESP verification PASS.
- Run #65 ISO artifact ID `17706173314`; ZIP size 323,825,984 bytes; GitHub ZIP digest `sha256:494d06efda467cceca5c7e4296f726e87099b8733def2ee4dfc77c16937307ae`. Inside: ISO size 323,813,376 bytes; SHA-256 `3ae77425e9c59e46c17235fb5fdf7979e75b9331f06e07ba779777916dcbf4fd` (matched extracted manifest and independent sha256sum). Evidence artifact ID `17706292936`; ZIP digest `sha256:27183008719ecdabc8acc19bd805330084a5bb286ce665fa842cd6232c056aaf`.
- Both artifact ZIP archives passed `unzip -t`. The ISO was not booted. No QEMU/OVMF or physical GPU test. Hardware acceptance remains NOT_CLAIMED.
- Note: the evidence ZIP's internal `SHA256SUMS` references the complete runner `out/` tree; the ISO artifact does not contain all 103 referenced files, so full-tree manifest verification was not attempted locally. The ISO digest and both artifact ZIP digests were independently verified.

### Current correction under Run #66

Intel VT-d Rev.4.1 §3.5: an SS entry with R=W=0 is not used to reference another paging entry or map a page. Run #64 source commit `4c064aea...` now skips it before any level/address/reserved-field processing; the new test proves an inactive child table is never read or retained. Run #65 predates this correction and does not qualify it. Run #66 Stage 1 has passed on the corrected source; Stage 4 remains in progress.

**Full product status: NOT DELIVERED.** The pipeline still builds a BCS0-only image. RCS/3D, Mesa/Iris, hardware media decode, full 2D and compositor/present are not physically qualified.

---

## CP37-D Run #65 — intermediate runner state + R/W=00 source correction queued · 2026-12-24

**Latest source HEAD at checkpoint:** `7a8d220af2465f0615242aa9191f25a2d23ff336`. The following R/W=00 parser correction is prepared in the next commit and is NOT part of the current Run #65 source.

- Run #65 Actions ID `51435908916`, source `7a8d220af2465f0615242aa9191f25a2d23ff336`: Stage 1 host qualification PASS, Stage 2 CP35 immutable baseline PASS, Stage 3 BCS0 source/image staging PASS. Stage 4 exact native BCS0 Jam targets and minimum-anyboot was still in progress at this checkpoint. Stage 5/6 and ISO result are not yet claimed.
- Stage 1 now includes both the existing BCS0 host contract suite and the full repository host suite as separate checks; the complete Stage 1 job passed.
- A follow-up spec review caught an additional decoder issue: VT-d Rev.4.1 §3.5 says R=W=0 second-level entries are not used to reference tables or map memory. The first parser revision would follow such a pointer. The next commit skips inactive entries before address/format handling and tests that the child PFN is neither read nor retained.
- Run #66 is expected to validate that follow-up through the serialized Actions group. Do not mix it with the Run #65 source currently building.
- Product status remains NOT DELIVERED. Current Jam build is BCS0-only; RCS/3D/media/compositor native acceptance remains unqualified.

---

## CP37-D Run #64 — first Actions qualification attempt failed in host harness · 2026-12-24

**Current source:** `8f68b3e7af25f64cf2a5773beed76bf7771bea3b` (decoder implementation commit).  
**Actions:** Run #64 / ID `51435281402` / [workflow](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51435281402) — **FAIL**.  
**Failure boundary:** Stage 1 BCS0 host qualification; checkout and Stage 0 repository integrity passed; pinned RenkuOS checkout and verification passed.

- BCS0 host test sequence executed many existing tests successfully, including VT-d synthetic register transitions `233/233` and the existing four-level VT-d image/AW tests.
- Failure occurred compiling `tests/run002-vtd-native/check.sh` harness translation unit: `experiments/run002/kernel/NativeTranslatedDma.cpp:360: error: 'dprintf' was not declared in this scope`.
- This is a host-mock portability defect in the newly added kernel diagnostic. It does not indicate parser regression failure or a hardware failure.
- The parser's new `tests/run002_vtd_predecessor.cpp` stage had not yet been reached; the full project host suite had not started.
- Stage 2–6 were skipped. No native Jam build, no HPKG/EFI/ISO and no physical hardware exercise occurred.
- Diagnostic artifact: `CP37D-BCS0-offline-evidence-64`, artifact ID `17705487111`, size 4,144 bytes, uploaded ZIP SHA-256 `a93edf55465a5b69488bafe65cfe1055783e7b7f07cd8ed73ee4014ef8815c07`.
- Corrective change: guard the kernel-only `dprintf` with `#if defined(__HAIKU__)`; keep the bounded level/index diagnostic in the actual Haiku kernel build while allowing the POSIX host mock to compile.
- Next: publish the guard as a normal follow-up commit, run the serialized pipeline again, then inspect the parser suite and full host suite before any claim of qualification.
- Run #63 remains the last successful offline ISO run. It remains BCS0-only and did not pass physical predecessor decode.
- Product status remains **NOT DELIVERED**; no 2D/3D/Mesa/media/desktop hardware acceptance.
## CP37-D Run #64 — state reconciliation and decoder audit opened · 2026-12-24

**Current status: SOURCE AUDIT IN_PROGRESS. No parser patch, test run, native build or ISO is claimed yet.**

- Branch: `fix/intel-extreme-n150`; verified remote HEAD: `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`.
- Pinned RenkuOS source remains `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Run #63 / Actions `51409085629`: completed SUCCESS on the exact HEAD above. This is the historical BCS0-only offline pipeline, not full-driver qualification.
- Run #63 ISO: `RenkuOS-N150-BCS0-Live-63`, 323,813,376 bytes, SHA-256 `ca1066f3b2878a41cd92dc7d15898cd04ea49eea512a64dcd0419f7ed329f8ee`; ZIP digest is a different value and must not be conflated.
- Owner's physical Run #63 photo transcription: `LARGE_PAGE_UNSUPPORTED` at `prior_tree_decode`; cleanup OK; DMA transition NOT_STARTED; GPU submission NONE; verification NONE; outcome BLOCKED. This is a pre-submit predecessor decode refusal, not failed GPU work.
- Immediate source lead: `VtdPredecessor.cpp::Walk::node()` treats bit 7 as PS at every level. Level-1 PTE must not be treated as a superpage; level-3/2 PS has capability- and format-dependent meaning.
- CAP/ECAP are read by `VtdRegisterLease::arm()` from the MMIO page passed for the validated dedicated endpoint IGD DRHD. `NativeTranslatedDma::record()` publishes that same lease's CAP/ECAP; `Platform46d4.cpp::record()` stores them in the report. Decoder currently receives SAGAW only, not SLLPS or ECAP.SC.
- Official VT-d Rev. 4.1 Table 43 calls second-stage PTE bit 7 IGNORED, not PAT. The parser must accept it as a non-PS bit; do not mislabel it as PAT. SLLPS[0]=2-MiB, SLLPS[1]=1-GiB, valid encodings 0/1/3; 1-GiB implies 2-MiB. ECAP.SC gates leaf SNP bit 11. Tables 39–43 define level-specific formats.
- GitHub branch history and Actions were re-fetched: latest commit is `fc17c6284c824c891b2d7fa9949a0a9007d9cd00`; Run #63 is the latest run, preceded by Run #62 cancelled and Run #61 failed. No newer source commit was observed.
- Local `git ls-remote` was attempted and failed with DNS resolution error for github.com (exit 128). GitHub repository content and refs remain readable through the connected GitHub integration; no local checkout or clean local working-tree claim is made.
- Read-only review so far: `AGENTS.md`, state documents, Run32 live journal/ownership audit, `VtdPredecessor.cpp/.h`, `VtdWalk.h`, `VtdRegisterLease.cpp/.h`, `NativeTranslatedDma.cpp/.h`, `Platform46d4.cpp`, parser/AW/native-flow tests, `VtdSecondLevel.h`, existing host-test scripts and BCS0 workflow.
- No code files changed. No tests were run. No physical hardware operation was performed or authorized.
- Next: implement level-aware pointer/leaf validation and explicit CAP.SLLPS + ECAP.SC flow; add deterministic synthetic tests; include the full existing host suite as well as BCS0 qualification; then run the serialized Actions pipeline and verify artifacts.

# RUN002 · CP37-D BCS0-only Live preparation · 23.12.2026

## CURRENT STATE — CP37-D Run #32 · 23.12.2026

**OWNER HARDWARE EVIDENCE INGESTED. PREDECESSOR-ROOT OWNERSHIP AUDIT IN_PROGRESS. NO RUN #32 ISO / NO PHYSICAL TEST.**

- Production branch/verified HEAD: `fix/intel-extreme-n150` / `61f60b244949daee047def0ade331d5734a5190e` (exact match to Run #32 order).
- Source implementation checkpoint: `246d6e1f61703b5b5becda35f3c9fd2f8653a707`; subsequent HEAD `61f60b244949daee047def0ade331d5734a5190e` is documentation-only.
- Pinned RenkuOS: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Run #31 physical report: first failure `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY`, stage `prior_efi_inventory`, native `B_NOT_ALLOWED`; cleanup 0; DMA transition NOT_STARTED; GPU submission NONE; verification NONE.
- Route succeeded through owner module, PCI reserve, device open, display attach and exercise entry; `exercise_return=-2147483633`.
- Run #32 Stage A IN_PROGRESS. Initial audit sees descriptor classification and `PAGE_STATE_UNUSED` preflight but has not yet proved EFI descriptor type, allocator lifecycle or atomic reservation semantics.
- Do not expand EFI allowlists, infer ownership from inventory or page state, or run physical CHUWI. No new source commit, host test, production workflow or ISO yet.
- Journal: [LIVE-JOURNAL](experiments/run002/evidence/CP37D-RUN32-LIVE-JOURNAL.md); audit: [ROOT-OWNERSHIP-AUDIT](experiments/run002/evidence/CP37D-RUN32-ROOT-OWNERSHIP-AUDIT.md).

---


## CURRENT STATE — CP37-D Run #31 · 23.12.2026

**OFFLINE PIPELINE PASS. ISO OFFLINE-QUALIFIED / NOT BOOTED. PHYSICAL BCS0 NOT RUN.**

- Production source checkpoint: `246d6e1f61703b5b5becda35f3c9fd2f8653a707`, parent `fc3b40f0f700c048a6ca8c551881e159ddba5472`. Subsequent branch commits are documentation-only; no source files changed after this checkpoint.
- Pinned RenkuOS: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Run #31 Actions `51342645595`: Stages 0–6 PASS; ISO `RenkuOS-N150-BCS0-Live.iso`, size `323813376`, SHA-256 `df96a74b34e2a9f1133708a011e953af3a55782ca9ccdcca22f4f9dfa6c6fb94`.
- Full-checkout host qualification exit 0; 27 fixtures; 14 contradictory/incomplete reports rejected; hardware NOT_TESTED.
- HPKG/RC2/EFI/ESP and 101-entry manifest PASS. ESP log retains two `fssh_open` `Bad file descriptor` attempts followed by a successful fallback creation/copy/byte comparison.
- Physical test already authorized once by Project Owner handoff order §10. Follow `experiments/run002/evidence/CP37D-RUN31-HARDWARE-CHECKLIST-RU.md`; use exact image hash. No repeat after failure/hang without fresh explicit authorization.
- Do not repeat R17 or Run #19; do not treat `blocker_code=6` as root cause; no GPU acceleration/video decode claims without device evidence.

Next: receive and analyze the output of the one authorized CHUWI attempt. Stop after any Double Fault, hang or incomplete failure; do not retry.

---
## CP37-D Run #19 · 23.12.2026 · RUN002 OPEN

**Физическая загрузка закончилась Double Fault. Приёмка провалена. BCS0 UNKNOWN. Установка HOLD.**

[Хронология и результаты](RUN-LOG.md) · [Свидетельство владельца](experiments/run002/evidence/CP37D-RUN19-OWNER.md)

В диагностическом probe удалён локальный CopyJob размером 17 392 байта. Проверка нового нативного ELF и двух read-only открытий обязательна до передачи Live владельцу. Повтор Run #19 и R17 запрещён. Физическая приёмка не заявляется.

## Предыдущие записи до получения данных Run #19


[Хронология и результаты](RUN-LOG.md) · [Состояние проекта](PROJECT-STATE.md) · [Qualification](experiments/run002/QUALIFICATION.md) · [Физический отчёт R17](experiments/run002/evidence/R17-CHUWI-OWNER-REPORT.md)

## ТЕКУЩЕЕ СОСТОЯНИЕ — CP37-D / RUN #17 STAGE 1 FAIL: HOST CONTRACT EXPECTED TWO SEPARATE TEST COMMANDS INSTEAD OF THE ACTUAL COMPOUND FAIL-CLOSED CHECK


## CP37-D Run #14–16 — актуальная точка 23.12.2026

**Удалённая ветка:** `fix/intel-extreme-n150`  
**Текущий проверенный HEAD до этой корректировки:** `64389e2e71dc50ad5f5fff9bb36a172c9e6c16a7` (parent `232b45fbc1bb8e4ec7388278218f6a91c8303c74`).  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.

- Run #14 / `51121212475`, SHA `8e9ee02f29bbd4d09cc9a88756c9b74b23afa12e`: Stage 1 FAIL из-за неверного escaping Python-строк для `${...}`. Исправление опубликовано в `f0b63632e6f4cbebd2a80155e6aeb9bdf62e982c`.
- Run #15 / `51123639729`, SHA `232b45fbc1bb8e4ec7388278218f6a91c8303c74`: Stages 0–5 PASS; Stage 6 FAIL при извлечении HPKG через host-domain.
- Run #16 / `51132248671`, job `157905779048`, SHA `64389e2e71dc50ad5f5fff9bb36a172c9e6c16a7`: Stages 0–5 PASS; Stage 6 FAIL в `HostNode::Init()` при `fs_fopen_attr_dir(fd)`. Bash pre-create файла, `cd :$out` и относительное имя `haiku.hpkg` отработали; отказ произошёл внутри generic host attribute backend.
- Диагностический artifact: `CP37D-BCS0-offline-evidence-16`, ID `17577949410`, 994445 bytes, SHA-256 `64fe5b0c5fdbb6955f2d5ab0e195fadeb89266f931f5d6d203cd71e41ef3c2a6`.
- Run #16 compile dry-run baked `HAIKU_BUILD_ATTRIBUTES_DIR="/src/generated.x86_64/attributes"` into host `libroot_build.so`. Docker exposed the checkout at `/src`, but Stage 6 launched `bfs_shell` on the outer runner without that container mount. The selected Linux backend is `fs_attr_generic.cpp` (xattr support disabled: `setfattr` unavailable). The backend expects the configured attribute base directory to exist and is strict about errors. Run #16's `B_ENTRY_NOT_FOUND` is consistent with the missing parent path, not proof that a regular file may omit its attribute directory.
- Решение о blanket exception для `B_ENTRY_NOT_FOUND` в `HostNode::Init()` ОТКЛОНЕНО. Ошибки доступа/атрибутов не подавлять; pinned source и GPU driver не менять.
- Исправление CP37-D: Stage 4 builds from the checkout's real runner-visible absolute path, while exposing the same checkout at both `/src` and that same absolute path inside Docker. Thus the compiled `HAIKU_BUILD_ATTRIBUTES_DIR` points to the exact directory the outer runner sees. Stage 4 and Stage 6 both verify the embedded macro path and directory accessibility. Это исправление build/runtime namespace, не изменение файловой системы RenkuOS.
- Временный ISO Run #16: `RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `0d8f632dabe3c07dd887fa8d54be045bd3a150d4218ef2a360d1be60bdeb5e18`. HPKG/ESP проверки не завершились; ISO artifact upload был skipped. ISO не загружался, не boot'ился. R17 остаётся FAILED — DO NOT REPEAT.
- Hardware acceptance: NOT AUTHORIZED / NOT RUN. No QEMU/OVMF, ISO boot, CandidateBootExercise, GPU submission or physical laptop test was performed.


## CP37-D Run #17 — correction of Host contract assertion · 23.12.2026

Run #17 / GitHub Actions ID `51152240478`, source `9e2f83352ec05a734a7772bc55a3343014e56de4`, job `157975530373`.

- Stage 0: PASS. Pinned RenkuOS checkout and verification: PASS.
- Stage 1: FAIL at `tests/run002_bcs0_contract.py:252`. The new contract looked for separate literal `test -d` and `test -w` commands, while Stage 6 implements the same fail-closed check as the compound Bash condition `[[ ! -d "$host_attribute_dir" || ! -w "$host_attribute_dir" ]]`. This was a test expectation defect, not an implementation/runtime failure.
- The C++/UBSan and preceding mock/regression checks completed before the final Python contract assertion. Overall Host Qualification remains FAIL until the corrected contract passes.
- Stages 2–6 and ISO artifact upload: SKIPPED. No native build was started by Run #17. No ISO was generated, booted or uploaded.
- Diagnostic artifact: `CP37D-BCS0-offline-evidence-17`, ID `17587341128`, size 6267 bytes, SHA-256 `dfc9d7e544721dec4a61e39cd5752e2e6ec360fd0250d7b4899c495c30ff5653`.
- Correction: assert the actual compound fail-closed condition; do not weaken the workflow preflight. The Stage 4 dual-mount/absolute-path code was not yet executed by Actions and remains awaiting the next full sequential run.

- Repository: `Cadiocto/Haiku-GPU`; only authorized branch: `fix/intel-extreme-n150`. Source checkpoint: [`55d88ab75c4ad4a69153d2ba7fb308581c022166`](https://github.com/Cadiocto/Haiku-GPU/commit/55d88ab75c4ad4a69153d2ba7fb308581c022166), parent `eb93d9a887da1dc015416661ec90be956dca2c5c`. The remote ref was first observed at `eb93d9a887da1dc015416661ec90be956dca2c5c`, then independently re-read at `55d88ab75c4ad4a69153d2ba7fb308581c022166`; this session did not create the source-integration commit.
- Patch ancestry is continuous: Patch 01 `18b66c6c6497db2687976939520df3db5e6a8f83` → Patch 02 `eb93d9a887da1dc015416661ec90be956dca2c5c` → Patch 03 `55d88ab75c4ad4a69153d2ba7fb308581c022166`. Patch 01/02 were preserved and not replayed.
- ABI: v1 remains 64 bytes; v2 remains 112 bytes; v3 adds a separate 128-byte diagnostic snapshot, ioctl `RENKU_N150_READ_PLATFORM_V3`, an explicit `cleanupReported` presence bit and a zero-validated reserved word. Existing v1/v2 layouts and ioctl IDs are unchanged.
- First failure: latch is immutable, accepts any nonzero signed `nativeStatus` including `INT32_MIN`, and does not fabricate a replacement status. Cleanup is tracked separately; first cleanup failure is retained. The legacy v2 diagnostic refuses an ambiguous actual cleanup `INT32_MIN`; v3 preserves the raw signed value and its presence bit.
- Quarantine: a retained platform/DMA owner is not unloaded merely because local `close()` returns `B_OK`. The effective teardown becomes `B_BUSY`; owner/provider references remain held, uninitialization is refused, and the one-shot candidate is not retried.
- Source review only: v3/provider/CLI/report cross-checks, native status and cleanup bookkeeping, retained lifecycle and destructor ownership, and related fixtures/staging declarations were read. No compile, script, mock, test, staging, or runtime verification was performed.
- RenkuOS source pin remains `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Keep the BCS0-only boundary; no renderer/RCS/BufferLab expansion, RC2 change, firmware change, or installed-system modification.
- CP37-D Run #9 (`51065313718`, candidate `a1c5716b803c60d4aa40680105672a83dd61e243`) passed Stage 0 repository integrity, Stage 1 Host Qualification, Stage 2 CP35 replay, Stage 3 BCS0 source/image staging, Stage 4 native Jam plus `@minimum-anyboot`, and Stage 5 native output/RC2. Stage 6 failed before static HPKG/ESP validation because it searched for native-tree `BOOTX64.EFI`; the actual native artifact is `objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi`. Run #9 diagnostics artifact: `CP37D-BCS0-offline-evidence-9`, ID `17550716432`, 986117 bytes, ZIP SHA-256 `a2168a2a675e3831c78ef9e78c4c4f940dac40d1b83c498853836105063728ca`. The ISO was copied and its type/size/hash recorded in disposable output, but it was not qualified or uploaded as the release artifact. HPKG and ESP verifiers did not execute. Follow-up fixes Stage 6 to use the independent native loader, adds host contract assertions, and assigns unique outer/inner build log names. Run #9 remains FAIL; new run evidence is required.
- Physical: R17 hardware acceptance is **FAILED** and must not be repeated. No new BCS0 physical attempt has been authorized or performed. Candidate boot is the one-shot hardware test and requires separate Project Owner authorization.


## AUTHORIZED NEXT GATE — CP37-D OFFLINE PIPELINE (WORKFLOW CORRECTED)

Project Owner authorization now covers sequential Host Qualification → CP35 replay → disposable BCS0 source/image staging → native RenkuOS Jam build → native output/RC2 qualification → HPKG/EFI/ESP checks → Live ISO generation and hashing. No additional approval is required between these offline stages.

The dedicated pipeline is one GitHub Actions job under concurrency group `n150-build`; a failed stage blocks all later stages. The legacy CP37-C push workflow was changed to manual-only. The full `n150-live.yml` workflow remains manual-only and is not invoked. No QEMU/OVMF, guest boot or ISO execution is included.

Run #1 is not a qualification run: checkout stopped before Stage 0, and all qualification steps were skipped. The unintended backslash before Actions/Bash expressions was removed in the workflow correction. The next push will create a fresh serial attempt. The staging helper now needs its launch-hook correction retested; the output ISO must remain unbooted. Offline success is not hardware acceptance. A separate Project Owner approval naming the exact ISO filename and SHA-256 is mandatory before any physical attempt. R17 remains **FAILED — DO NOT REPEAT**.
## АРХИВНАЯ СВОДКА R16 (сохранена без изменения исторического содержания)



[Хронология и результаты](RUN-LOG.md) · [Проект](PROJECT-STATE.md)

## DONE
Воспроизведено ревью 8e0c0fd. Внедрены AW=1/2, ядро с границей Live USB, действующий поставщик v2, удержание движков, сравнение изображения и автоматический отчёт.

## IN PROGRESS
Идёт квалификация кандидатного Live. Отдельно проверяются отсутствие модуля, отказ при неполном наборе функций, стадии старта BCS0, графика и медиапоток.

## DEFECTS
Расхождение форматов старых и новых таблиц исправлено. Остались неизвестны CAP/ECAP Chuwi, состояние таблиц прошивки, PAT/MOCS и состояние движков после холодной загрузки. Ускорение рабочего стола и видео не подтверждено.

## HYPOTHESES
Платформа соблюдает DMAR и сохраняет границу ответственности ОС после загрузки. Аппаратной блокировки SMM у драйвера нет. Для допуска обязательны проверки на каждом старте, описанные в VTD-TAKEOVER.md.

## TEST RESULTS
До исправления 30/59, после 59/59. Проверки поставщика 7/7 на имитации системных служб. EDU 4/4. Нативный Live USB в OVMF загрузил v2, modules=7f. Чужой GPU, NOT_RUN. На N150 запусков не было.

## BUILD STATUS
Локальная x86_64 сборка ядра, EFI и @minimum-anyboot прошла. Контрольная сборка для QEMU, физической приёмки нет. GitHub Actions не запускались.

## NEXT STEPS
Проверка отрицательного образа, текущего обработчика BCS и конечного пакета. Сохранять отдельные результаты графики и видео. Не открывать пользовательские очереди или ввод команд в этом Live.

## RECOVERY
Сверить HEAD ветки с журналом. Прочитать актуальные документы и исходники поставщика. Сохранить последующие изменения. История ниже отражает соответствующие промежуточные сборки. Обычная загрузка без USB возвращает установленную систему.

## Исторические записи до R16

# RENKU-N150-RUN002 · checkpoint 02 · до подключения BCS

## DONE
- Входной манифест 8/8, внутренний манифест RC2 10/10. Три исходных ELF x86-64.
- Основа GitHub: `8c30184bb645a80af2f4cb7716c84edf882ae37f`. RC2 не изменён.
- Установленная RC2: 8086:46D4, 1200×1920 физически, 1920×1200 после ручного 90°, stride 4800, SurfaceMatch=1 и специальные бинарники с исходными SHA-256. Это вывод через GOP, не ускорение. Сырой отчёт владельца в Git не помещён.
- Добавлены фиксированный Gen12 BLT-пакет для приватных буферов, проверка результата BCS-копии, read-only инвентаризация рендер-узлов и нативный BGLView probe. В коде проверки нет отправки GPU-команд или CPU-подмены результата.
- Сверены независимый [N100 BCS отчёт](https://github.com/chevydan6/renkuos-native-alder-lake-n/blob/9fc9d65eaf65a80269180189d299a726644b8571/experimental/native-gpu/evidence/native-copy-005/README.md) и [N100 RCS отчёт](https://github.com/chevydan6/renkuos-native-alder-lake-n/blob/9fc9d65eaf65a80269180189d299a726644b8571/experimental/native-gpu/evidence/native-rcs-005/README.md). Их платформа 46D1 и профиль дисплейного владельца отличаются; Формат пакета адаптирован из LinearCopy.h; добавлены исходные уведомления MIT и ссылки на ревизию. Контекст, reset, MMIO и ядро N100 не перенесены.

## IN PROGRESS
Изолированный BCS copy: предполагаемый путь — фиксированное задание в приватных буферах и собственных таблицах, без передачи пользовательских адресов/пакетов. Упаковка BLT готова и проверена локально; реальный backend не подключён. BCS не запускался.

## DEFECTS
- BLOCKED: на установленном N150 неизвестны состояние DMA-трансляции, допустимые диапазоны GGTT для служебных объектов, владение BCS и безопасная координация с прошивочным выводом. RC2 намеренно не инициализирует GART/кольца. N100 BCS жёстко ограничен 46D1 и его проверками; замена идентификатора не подходит.
- NOT TESTED: фактический режим композиции, физическая граница кадра, узлы /dev/gpu и GL текущей сессии из исходного отчёта не известны. При чтении исторического syslog состав сессий не выводится.
- NOT TESTED: 2D, композиция, OpenGL/3D, VA-API H.264/HEVC/VP9/AV1, MediaPlayer/Falkon, плавность 1080p60 и восстановление нового кандидата.

## HYPOTHESES
- В RC2 retrace hook возвращает -1; RenkuOS может вывести кадр через таймер при активном композиторе. Активность не следует из настроек по умолчанию. В коде источника `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d` метка retrace не отличает первый тайм-аут от успешного ожидания; журнал не заменяет измерения.
- Поворот RC2 остаётся CPU-путём app_server, с тайлами в обычной памяти и последовательным копированием строк в передний буфер. BCS memcpy не заменяет поворот. Малые BCS-копии на N100 были медленнее CPU с учётом подготовки и ожидания.

## TEST RESULTS
- PASS Linux: контроль результата copy с эталонной фикстурой и отрицательными случаями (старая последовательность, нет завершения, неверный nonce, нет видимости, неверные данные, изменённые границы/источник, пересечение/размер).
- PASS Linux: `tests/layout.cpp`, `tests/hooks.py`, проверка синтаксиса и smoke read-only CLI. Ни один результат не подтверждает GPU.
- PASS Linux: кодирование фиксированного BCS BLT, верхние биты адресов, ограничения, защитные границы.
- PASS cross-link: нативный ELF x86_64 для GL probe, SDK из закреплённого OCI-образа. NOT TESTED: запуск в RenkuOS, QEMU, физический N150.

## BUILD STATUS
Текущий checkpoint: Linux x86_64 host tests и локальная кросс-сборка диагностической программы, не драйвера. GHCR cross-compiler digest из n150.yml; слой sha256:2449a349da30b4ba37e06ab9bb666eea195ccbc6deb0fde4c1582ae6649f8e39 проверен. Новых GitHub Run ID / Job ID нет (skip ci). Сохранённые RC2: [50500405889](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50500405889), архив 17314902419, SHA-256 e0d90a8efe94fbb769a9ee8c7dbd7a082deaa0e7898f89cd84cc72b86ac0bc05. Последний проверенный [Live 50503716690](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50503716690), job 155832462842, артефакт 17315839270. Этот checkpoint не предназначен для установки.

## NEXT STEPS
1. Дополнить доказательства N150 read-only: точный PCI revision и BAR, карта защищённых областей, владелец устройства и диапазоны страниц, состояние трансляции из доверенного ядра. Не переключать IOMMU и не полагаться на отсутствие строки в логе.
2. Отдельно доказать сохранность RC2, безопасный отвод BCS, ресурсный бюджет, проверку границ и удержание DMA при неизвестном завершении. Для первого теста нужны служебные страницы и две изолированные области минимум 4160 байт каждая, иначе 4096 байт полезной нагрузки не оставят места для контрольных байтов. Числа адресов должны происходить из закреплённого backend, не от клиента.
3. Подключить verifier только после независимой проверки наблюдаемого sequence, visibility и retirement; только потом пробовать нативный узел. Первую запись проводить на отдельно загружаемом кандидате, не на рабочей установке. Данные и сравнение для видео и рабочего стола не смешивать.

## RECOVERY
Изменения не касаются путей загрузки драйвера, ускорителя или прошивки. Рабочий RC2 остаётся нетронутым. Для этого checkpoint ничего устанавливать и откатывать не нужно. GL probe запускается как обычное приложение без прав root и не меняет конфигурацию. Два старых бинарника и контрольные суммы только для сверки; старый USB-установщик не подходит для установленной ОС.

## Checkpoint 03 · приватная память и запрос BCS
- **DONE:** физические страницы подготавливаются отдельным RenkuOS kernel-компонентом через закреплённый area и явный контракт DMA-владельца. Запись настоящего 4-уровневого PPGTT размещает два защищённых буфера и частную scratch-иерархию. Источник read-only на уровне записи PTE; фактическое исполнение защиты не проверено. Проверяются пересечения DMA и запретные диапазоны владельца. Без DMA-владельца подготовка отклоняется.
- **DONE:** формирование BCS ring с копией, двумя контрольными записями и упорядоченным breadcrumb. Одно место в очереди; повторное использование допускается только после проверок idle, switch-away и видимости. По тайм-ауту ресурсы не освобождаются. Не подключено к MMIO или ioctl.
- **IN PROGRESS:** совместимость контекстного образа и MMIO профиля 46D4; только после этого добавлять нативную публикацию.
- **DEFECTS / BLOCKED:** владелец, который читает действительный режим IOMMU и защищённые диапазоны, ещё не реализован; контекст N100 не перенесён. Код не публикует PPGTT и команды GPU.
- **HYPOTHESES:** использован формат Gen12, не утверждается готовность для N150. Справка: N100 `9fc9d65eaf65a80269180189d299a726644b8571`, i915 `028ef9c96e96197026887c0f092424679298aae8` и v6.6 `ffc253263a1375a65fa6c9f62a893e9767fbebfa`. MOCS3, PAT, forcewake и профиль BCS0 требуют проверки применимости.
- **TEST RESULTS / BUILD STATUS:** Linux UBSan PASS (PPGTT, ring, повтор/тайм-аут, mock kernel allocation and unwind); RenkuOS x86_64 cross-compile PASS для PinnedCopyMemory.o (ELF relocatable, импорты create_area, delete_area, get_memory_map). Это отдельный объект, не драйвер для установки. CI, QEMU, физический N150 не запускались.
- **NEXT STEPS:** продолжить независимый путь поворота app_server и его квалификацию.
- **RECOVERY:** RC2, схемы загрузки и системные файлы не менялись. Восстановление не требуется.

## Checkpoint 04 · поворот, подготовка заливки и ACPI snapshot
- **DONE:** кандидат для закреплённого app_server `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d` ускоряет программную подготовку тайлов 90°/270° через SSE2 transpose, с переносимым хвостом. Не меняет геометрию, поворот, формат, буфер вывода или частоту. Отдельный патч в `experiments/run002/app_server`; не применяется к рабочей ОС.
- **DONE:** BCS uses replicated-pixel source staging for a future fill (one 4 KiB copy to the poisoned destination, not a separate hardware fill opcode). Baseline copy with different input bytes retained. No GPU submission.
- **DONE:** kernel-only experiment adds a bounded ACPI DMAR snapshot, distinct module ABI. Copies a unique firmware descriptor under ACPICA table mutex, limits by trusted descriptor extent, balances get/put, checks header length/checksum and supports strict DRHD/RMRR decoding. Native physical IOMMU state and topology are **not** established by reading DMAR.
- **IN PROGRESS:** full app_server cross-build from pinned source with the staged patch in local cloud Linux; baseline dependency downloads first failed under the OCI trust store and are being retried with the host CA bundle and TLS verification enabled. No paid CI.
- **DEFECTS / BLOCKED:** GPU publication still requires a genuine DMA owner, live VT-d/DRHD coverage, known scanout/GGTT isolation, and N150 BCS0 context/forcewake/MOCS validation before register writes. Iris and hardware media need a validated render/memory/context/sync ABI; CPU-only app_server patch does not change this.
- **HYPOTHESES:** Linux normal RAM benchmark does not represent flush/write-combined framebuffer or perceptual smoothness; no panel FPS inferred.
- **TEST RESULTS / BUILD STATUS:** 8192 tile cases each for SSE2 and scalar; app_server patch applies byte-for-byte to pinned source. Local RAM-only median 1.826→0.935 ms/frame for 1920×1200 at 90° (9 batches ×16); QEMU and physical N150 not tested. Host tests for DMAR parsing/provider, BCS staging and failure cleanup passed; kernel pinned-memory object cross-compiles. Native-provider driver build pending.
- **NEXT STEPS:** record final app_server and ACPI build and ABI status; treat accelerator packages separately from tentative CPU patch.
- **RECOVERY:** roll back only via the untouched RC2. Neither candidate is installed; no running system modified.

## Checkpoint 05 · нативные сборки и границы перехода на GPU
- **DONE:** сохранён код GGTT-плана (только явно свободные PTE, никогда не поверх scanout или запретных областей) и BCS-диспетчера с фиксированным порядком ELSQ, проверкой владельца перед записями и карантином при неопределённом LOAD. Нативный relocatable kernel object объединяет этот код и pinned allocator. Диспетчер не привязан к активному RC2.
- **DONE:** скомпилированы нативные x86_64 app_server (поворот отдельно, затем поворот+коррекция fallback при retrace timeout), отдельный ACPI-кандидат и FFmpeg Media Kit plugin с передачей готового hardware AVFrame в CPU-память. Изменения не включают VA-API, не выбирают декодер и не меняют Falkon. Сравнение baseline/candidate: зависимости/экспорты app_server не менялись, у ACPI один новый экспорт, у FFmpeg экспорты и зависимости прежние, четыре новых импорта LIBAVUTIL_58.
- **DONE:** три локально пересобранных RC2 ELF оказались побайтно идентичны исходной поставке, включая n150.accelerant 6f279a1a… и драйвер 4fbeb22e…. Проверено в закреплённом RenkuOS checkout и OCI SDK, не на ноутбуке.
- **IN PROGRESS:** RCS offline shader compiler run с реальным Mesa PCI-профилем 46D4. Запуск RCS на N150 закрыт отдельными проверками топологии и совместимого контекста. Наличие одинаковой статической Mesa записи adl_gt1 у 46D1 и 46D4 этих проверок не заменяет.
- **DEFECTS / BLOCKED:** до аппаратной публикации всё ещё нет доверенного RenkuOS VT-d MMIO наблюдения и реального владения GGTT/BCS, доказанной изоляции scanout, квалифицированного контекстного образа и восстановления N150. Обход IOMMU или прямое копирование N100 запретить. Для Iris нужны runtime DRM/native memory+submit+sync, для iHD — совместимый UMD/KMD и поддерживаемая VA-интеграция; сборка Media Kit download не создаёт этих возможностей.
- **HYPOTHESES:** ускорение CPU-поворота в RAM не измеряет время на панели. Retrace timeout не считается доставленным vblank.
- **TEST RESULTS / BUILD STATUS:** локальные Jam x86_64 PASS для app_server, acpi, ffmpeg и трёх RC2 целей, ELF сравнения PASS; Linux regression script PASS. GitHub CI не запускался. QEMU и физический запуск кандидатов NOT TESTED.
- **NEXT STEPS:** сохранить результат Mesa, ранжировать точные аппаратные условия первого BCS/RCS, продолжить с сохранённого source+ELF контракта, не устанавливая экспериментальные модули.
- **RECOVERY:** рабочий RC2 не заменён. Экспериментальные бинарники только для независимого ревью.

## Checkpoint 06 · нативные кандидаты и законченный офлайн RCS workload
- **DONE:** при двух запусках Mesa 26.3.0 с PCI-профилем N150 46D4 получены идентичные VS/FS. Вершинный шейдер: 128 байт, фрагментный: 208 байт. Два независимо собранных изображения команд совпали; XML-декодер распознал 69 команд / 323 слова, включённые VS+PS и приватный target. Содержимое совпало с эталоном N100 для этой сцены, но это не доказывает аппаратную топологию N150.
- **DONE:** код укладки RCS-пакета, шейдеров, render target и приватной PPGTT для восьми страниц включён в relocatable ELF. Записываемыми в GPU-таблице отмечены только выход и scratch для post-sync. Стабильность тестовой ячейки подтверждена Linux проверками границ и фикстурами, не GPU.
- **BUILD STATUS · локально:** `app_server-run002-test-only` f92653ed… (поворот), `app_server-run002-pacing-test-only` 127b0d98… (поворот+таймер), `acpi-run002-test-only` 676f0e26…, `ffmpeg-run002-test-only` 741bbfe6…, `run002-offscreen-kernel.o` ac3e3911…. Полные SHA-256 в комплекте. Шейдерный заголовок 3ecf84c03d987878d169a00ba05d00419cc220c7c16d524ec88c422fcf2a203e. Новых GitHub Run ID, Job ID нет.
- **TEST RESULTS:** host regressions PASS; повторные корневые Linux компиляции и независимая XML-проверка PASS. RenkuOS x86_64 cross-link PASS для четырёх вариантов ELF и одного relocatable object. Проверено соответствие исходного RC2 трём сборочным хешам. QEMU и физический запуск нового кода NOT TESTED.
- **IN PROGRESS / DEFECTS:** нет фактического RenkuOS DMA/GT-broker. Первая отправка всё ещё **BLOCKED**: требуется определить, какие DRHD обслуживают N150 в данной загрузке, продемонстрировать неизменность трансляции и защиту scanout, квалифицировать power/forcewake, CSB/context и подтверждение retirement на 46D4. Заглушкой или переносом таблиц N100 это не заменять.
- **HYPOTHESES:** единый Gen12 compiler profile объясняет равенство данного пакета на хосте. Не доказывает отдельные группы EU, RCS hardware, hardware GL или матрицу кодеков.
- **NEXT STEPS:** первый нативный kernel broker в контролируемой тестовой загрузке с провайдером DMAR и отдельным read-only этапом. Затем end-to-end фиксированного BCS, затем ограниченный RCS; только потом интеграция desktop, Iris и iHD/Falkon на реальных очередях. Пока нет безопасного кандидата для отправки GPU-команд.
- **RECOVERY:** никакие исполняемые кандидаты в комплекте не устанавливать на рабочую RenkuOS. Использовать неизменённый RC2. Не менять настройки IOMMU и не пробовать подстановку PCI ID.

## Checkpoint 07 · TL01–TL04
- **DONE:** база ревью `775b75602576ca862cd61e8de3b1093c954434c3`, архив ревью 15/15 SHA-256. До исправлений 5 отказов по трём замечаниям; после исправлений 0, пройдено 11/11. RCS проверяет 1000 однозначных центров и допускает только два цвета на 24 точках диагонали. BCS выдаёт только теги 1–2046, допускает новую серию только с доказанным drain и не повторяет sequence. FFmpeg проверяет плоскости, strides и AVBufferRef перед заменой.
- **IN PROGRESS:** TL04 добавляет владельца фиксированного задания BCS с приватными страницами, планом GGTT, удержанием после закрытия, проверкой результата и повторяемым освобождением. Отдельный kernel addon имеет read-only ABI и не принимает команды. Дополнительно считывает boot framebuffer и проверяет его границы по политике RC2; это не подтверждает состояние плоскости/GGTT.
- **DEFECTS:** отсутствует доверенный живой VT-d/GSTS/DMA/STOLEN/GGTT/BCS backend, доказанный порядок резервирования и образ контекста 46D4. Физические 2D, композиция, Iris/OpenGL и 4 декодера не подтверждены. Falkon не менялся.
- **HYPOTHESES:** DMAR и PCI snapshot могут сузить блокер, но не подтверждают владение или состояние трансляции. Наклон осей RCS в приватном target не связан с ручным поворотом RC2.
- **TEST RESULTS:** host UBSan, все четыре RCS варианта, две полные BCS серии в модели, частичный teardown, пять точек MMIO-публикации в модели, потеря владельца, закрытие и гонка клиента. XML-проверка подтвердила 1 sample, CENTER, disabled offset и bounds 0–31 с сохранённым комплектом Mesa. Существующий CPU-путь поворота: 192 сравнений и 16 сценариев pacing Linux; не измерение FPS.
- **BUILD STATUS:** локальный Jam x86_64 PASS: `n150_offscreen_review` SHA-256 `46047fcfb314793b0d1f900cc85019208d981c2b81c97325167a7228721e2e21`; `ffmpeg` (FFmpeg 6.1.5-2) `8b3c23983803e151bd2874159a94d83598b75c001b4d19eac35f083e0a45b0d8`; `acpi` `676f0e26bf3f536057cb2da2e1dab71004a4fc5e91042b3e3b2dd2817b4f52f5`. Поворот+таймер: `app_server` `127b0d984ce7ea8b14c24d09d30110bf8a0cd7d7f918a93097ee2b8120449f83`. Три RC2 ELF повторно совпали с хешами релиза, см. `experiments/run002/evidence/RC2-comparison.txt`. CI не запускался, Run/Job ID отсутствуют. Нативный runtime в RenkuOS, QEMU и физический N150 не тестировались.
- **NEXT STEPS:** доказать живой VT-d и единственного владельца DMA/GGTT/BCS0 на 46D4; подтвердить scanout и контекст в отдельном загрузочном окружении перед записью. После первого BCS перейти к RCS, render/present ABI и реальному медиа-бэкенду.
- **RECOVERY:** рабочий RC2, `src/`, `headers/` и схемы установки не затронуты. Для текущего пакета ничего не устанавливать.

## Checkpoint 08 · исправление времени и новый no-submit preflight
- **DONE:** исправление из ревью 1b46e69 принято. Сброс JobProof на каждом опросе; часы проходят единым монотонным интервалом от submit через публикацию до poll. В штатном наборе воспроизведены и закрыты все три дефекта: откат времени до отправки, откат после LOAD и заимствование старого списка DMA-исключений.
- **IN PROGRESS:** добавлены реальный read-only kernel consumer, фиксированный ABI v2, утилита отчёта, опрос DMAR/DRHD и проверка снимка активной плоскости RC2. Отдельный образ строится на pinned source, не меняет установленный RC2. Патч app_server измеряет CPU-время композиции/копирования, ожидание, delivered retrace и превышения бюджета; не называет их пропусками физического экрана.
- **DEFECTS:** даже полный моментальный GSTS и совпадение плоскости с GOP не дают владельца PCI/DMA/GGTT/BCS0. Документировать состояние IOMMU как снимок, не как доказательство безопасной отправки. GPU copy/fill, RCS, Iris/GL и видеодекодер на физической машине остаются BLOCKED.
- **HYPOTHESES:** отдельный образ позволяет получить неизвестные живые признаки без команд, переинициализации дисплея или выключения IOMMU. В трассе сопоставляются firmware scope и live GSTS, но не заявляется привязка процесса/устройства к домену.
- **TEST RESULTS:** Linux UBSan PASS; 11/11 прежних тестов; 4092 имитации CopyJob, 8192 изменения тестовой сцены RCS, три дополнительных отказа исправлены. Проверены ограничения MMIO и стабильность сэмплов на фикстуре. Это не физические измерения.
- **BUILD STATUS:** связанные с dispatchBcs компоненты пересобираются вместе; внешний ABI v2 read-only, ядро не предоставляет ioctl отправки. GitHub Actions не запускать.
- **NEXT STEPS:** доказать запуск изолированного образа и отказ без N150, собрать снимок на физическом 46D4. Только после этого реализовывать подтверждённый захват DMA/GGTT/BCS0; сохранность RC2, проверка полного результата, границ и неизменности вывода обязательны.
- **RECOVERY:** удалить тестовый USB из загрузки и выбрать штатную установленную RenkuOS. Не копировать кандидат в установленный RC2.

## Checkpoint 09 · локальная сборка preflight
- **DONE:** новый корпус тестов ревью из архива прошёл дословное воспроизведение до/после. Нативно пересобраны связанные объекты dispatchBcs с clockFloor, модуль v2, устройство-читатель, отчёт и app_server с метриками. Проверены ELF x86_64, динамические импорты и экспорт старта драйвера.
- **DONE:** нативный каталог декодеров собран с FFmpeg 6.1.5-2. В этой точной сборке libavutil функция av_hwdevice_iterate_types возвращает NONE: штатный пакет не предоставляет ни одного типа аппаратного устройства. Для H.264, HEVC, VP9 и AV1 нужны отдельно собранный backend и проверенный нативный адаптер. Проверка не открывает декодер.
- **RECOVERY:** три отдельные локальные пересборки RC2 совпали с хешами релиза; код и установленный RC2 неизменны. Публичный GitHub содержит только исходники и отчёты без приватной диагностики владельца.

## Checkpoint 10 · изолированное испытание загрузки
- **DONE:** RenkuOS x86_64 anyboot, том `N150Probe`, отдельный диагностический образ с неизменными RC2 и no-submit модулем. SHA-256 ISO `8b7b719445dba86eb233b696fdf511c564eb7ecc686939c9c82bc5d3c090045b`. Включение драйвера и утилиты в haiku.hpkg устранило скрытие файлов при монтировании packagefs; добавлены необходимые библиотеки минимального профиля.
- **TEST RESULTS:** QEMU 10.0.13, OVMF, q35/TCG, стандартный VGA, сеть отключена, только отдельная тестовая копия образа. RenkuOS загрузилась; UserBootscript создал отчёт ABI v2; неподдерживаемый PCI отклонён, MMIO/submit не использованы. `capture=complete`. Сверены три RC2 ELF непосредственно в составе пакета образа. Это не испытание физического N150.
- **NEXT STEPS:** владелец загружает отдельную флешку с образом и возвращает один `RENKU-N150-RUN002.txt` с рабочего стола. Подтверждение снимка не даёт разрешения писать PTE или выполнять BCS; нужен проверенный владелец DMA/GGTT/BCS0. Физические 2D/3D/композиция/видео остаются открыты.
- **RECOVERY:** ничего не устанавливать. Загрузиться как обычно без тестовой флешки.

## Checkpoint 11 · DMAR и разделение адресного пространства DMA
- **DONE (N150, фото отчёта v2):** точное устройство подтверждено; прежний вывод RC2 (boot_layout, boot_area, active_scanout) подтверждён. DMAR отклонён, blocker 3, аппаратные команды не выполнялись. Фото не содержит фактическую ревизию таблицы этой загрузки. Установленный режим ручного поворота 90° не менялся.
- **DONE (исторический образец + Linux):** проверены 20 SHA-256 входного архива. На отдельно сохранённой таблице с того же ноутбука старый парсер отверг исправную ревизию 2; контроль с исправленной только ревизией и контрольной суммой принял структуру. Исходный профиль ACPI прошёл тест провайдера и 17 моделей до/после. Применён предоставленный патч; ABI v3 (504 байта) даёт stage/status и оставляет не полученные значения unknown. Штатный разбор вне probe по-прежнему принимает только ревизию 1. Историческая таблица и отчёт владельца не входят в Git/образ.
- **IN PROGRESS (DMA/GGTT):** нативный распределитель проверяет область, ширину, исключения и уникальность **всех** закреплённых физических страниц до обращения к DMA mapper. Независимо проверяет адреса устройства до записи образа PPGTT. Не считает физический адрес IOVA. При частичном отказе сначала отзывает mappings, затем снимает pin; повторяемый teardown сохранён. Источник живых исключений и владелец domain/GGTT/BCS0 ещё отсутствуют.
- **DONE (отдельный Media Kit candidate):** после copyback не выдаёт кадр при неуспешном receive, отсутствии scaler или неполном выходе; ошибку не кеширует как готовый кадр. Подстановка CPU-плоскостей при задержке deinterlace не является аппаратным декодированием. Отдельный native ffmpeg plugin, не входит в v3; синхронизация interlaced PTS и runtime воспроизведения требуют проверки.
- **DEFECTS / BLOCKED:** текущая ревизия DMAR и оба состояния VT-d с физического v3 пока неизвестны. Даже blocker 6 означает отсутствие квалифицированного владельца DMA, а не допуск на GPU. BCS/RCS, аппаратная композиция, Iris/OpenGL и VA-API с Falkon на N150 пока не подтверждены.
- **HYPOTHESES:** историческая ревизия 2 объясняет возможный отказ парсера v2, но другой отказ snapshot в RenkuOS не исключён. Ожидаемые при том же профиле: parsed, revision=2, DRHD=2, RMRR=1, address_bits=39. Использовать обе строки DRHD и GSTS вместе со статусом плоскости. Не делать вывод о владении из снимка.
- **TEST RESULTS / BUILD STATUS:** штатный Linux UBSan PASS, включая отказ при позднем пересечении host reserved (ноль вызовов mapper) и позднем пересечении IOVA (ноль записей PTE). Mock точных нативных методов Media Kit PASS; локальный native ffmpeg 6.1.5-2 plugin с патчем слинкован. QEMU v2 диск проверенно не засчитывается verifier v3. Сборка минимального v3 в отдельном чистом исходном дереве; результаты QEMU v3 и упаковки фиксируются отдельно. Actions не запускались.
- **NEXT STEPS:** подтвердить отчёт v3 на Chuwi; если parsed, разобрать обе строки DRHD и исключения, после чего квалифицировать удерживаемый нативный домен, reservation/retirement и контекст. Не ослаблять проверку при иных данных v3. Сравнить Media Kit candidate с теми же software samples; backend не включать без нативного API.
- **RECOVERY:** ничего не устанавливать. Для восстановления обычной работы извлечь тестовую флешку и загрузить установленный RC2. BIOS, IOMMU и PCI ID не менять.

## Checkpoint 12 · N150Probe v3 и независимый app_server
- **DONE / BUILD STATUS:** отдельный ISO из чистого RenkuOS/Source 1bc93cc; 323813376 байт, SHA-256 `4d1720aa152cbfd49ef7c9cf5b4632612791dc7af4fbcca5e97d501bcea6af84`. Извлекли haiku.hpkg из самого anyboot: три RC2 совпали побайтно, внутри читатель и связка v3, совместимый ACPICA v1. См. `experiments/run002/evidence/PROBE-V3-BUILD.txt`. Actions не запускались.
- **DONE (независимо):** программный таймер app_server сохраняет 60-Гц фазу при обычной задержке планировщика и переустанавливает дедлайн после сильного запаздывания, не засчитывая его как vblank. Linux: 3600 циклов с шумом планировщика, тайм-аут, уход с retrace, опоздание и переполнение. Нативный app_server x86_64 скомпилирован отдельно, в ISO v3 не входит. Это не аппаратная композиция и не замер производительности.
- **IN PROGRESS / NEXT STEPS:** одно новое физическое испытание v3 с отдельного USB. Вернуть `RENKU-N150-RUN002.txt` с рабочего стола; повтор v2 не нужен. При parsed проверить все DRHD/GSTS, область вывода и исключения, затем квалифицировать постоянный kernel owner. Если translation включена, нужна привязка устройства к проверяемому IOMMU domain и проверяемые IOVA mappings. Если выключена, всё ещё нужны native pin/ownership, защищённый GGTT, контекст и доказанная retirement. Не менять настройки.
- **DEFECTS / HYPOTHESES:** 2D copy/fill, RCS/OpenGL, аппаратная композиция и четыре video codecs **BLOCKED** для аппаратной публикации. Реальный N150Probe v3 **NOT TESTED**. Необходимы физическое подтверждение и проверка владельцев; успешное чтение DMAR не снимает блокировку. Для VAAPI дополнительно отсутствует нативный device/driver API, штатный FFmpeg 6.1.5-2 без device backend; это не ограничение самого GPU.
- **RECOVERY:** только отдельный носитель; не устанавливать с этого образа. Вернуться к рабочему RC2, извлекая USB. Повторить диагностику v3, если отчёт не завершён, не ослабляя защиту.
- **TEST RESULTS (QEMU): PASS.** QEMU 10.0.13, OVMF, q35/TCG, штатный VGA, сеть отключена, только копия ISO. Загружен `/dev/misc/n150_run002`, гостевой UserBootscript автоматически сохранил файл на Desktop. Отчёт v3 извлечён из BFS по имени и совпал побайтно с результатом scan-verifier: чужой GPU отклонён, DMAR not_run, capture=complete, submission_enabled=0, blocker=2. Реальный гостевой диск v2 тем же v3-verifier не принят. ВМ с неподдерживаемым GPU не проверяла живой путь VT-d или аппаратный рендер.

## Checkpoint 13 · физический v3, удержание памяти и единый Lab Live
- **DONE (физический Chuwi, фото):** v3 опознал 46D4/1E50:8039 stepping 0, разобрал живой DMAR rev2 (2 DRHD, 1 RMRR, 39 бит). Оба блока на снимке имели TES=0; RTPS установлен. Boot area и active_scanout подтверждены, stride 4800. Blocker 6, права и сохранность backing не подтверждены. Источник — расшифровка фото владельца, не исходный TXT. Повторять v2/v3 для этих полей не нужно. Приватный отчёт, файл DMAR и физические адреса в Git или ISO не включены.
- **DONE (независимо):** ревизия 2 ограничена профилем платы и разделена с read-only отчётом. Нативный identity DMA lease удерживает один эпохальный снимок, требует доказанных segment/PM/scanout и родительского владельца, защищает MMIO, stolen, RMRR, страницы вывода и блокирует повторную работу после смены TES. CopyJob проверяет живость этой аренды во время отправки/retirement. Транзакция семи PTE GGTT предусматривает точное восстановление, верификацию и запрет освобождения при неопределённом состоянии.
- **DONE (независимо):** нативный B_FULL_LOCK staging для private RCS PPGTT и рисования, добавлена двухступенчатая post-sync запись в приватную страницу. При проверке обязательны доказанное завершение, CPU-видимость, свежая метка и полный результат по пикселям. Публикация RCS не включена и не подтверждена.
- **DONE (независимо):** добавлены Media Kit opt-in VA-API device negotiation и программный smoke для H.264/HEVC/VP9/AV1. Штатный runtime не имеет VAAPI device backend; это не доказывает аппаратную неспособность Intel. Falkon использует собственный стек, не получил аппаратный backend. В Live включён экспериментальный app_server (CPU-поворот и pacing) и MediaPlayer, Mesa software, FFmpeg copyback с проверками.
- **IN PROGRESS:** Lab Live считывает новые read-only данные активной GGTT, а не просит повторить v3. Проба ABI v4 проверяет BAR/GGC, снимает PTE существующей плоскости дважды, отмечает точную причину отказа и не выводит физические адреса. Установка в рабочую ОС запрещена; тестовая отправка не открыта. Сборка для QEMU локально, без CI.
- **DEFECTS / BLOCKED:** штатный RC2 старый display-only драйвер: не участвует в PCI reservation и не даёт долгой блокировки для ACPI/SMM, suspend и GGTT. Удерживаемый нативный поставщик этого права не подключён, не квалифицированы context 46D4, forcewake, cache flush и CSB retirement. Даже две стабильные выборки не устраняют гонку. Первый физический 4096-byte copy/fill, RCS/Iris, GPU desktop и аппаратные декодеры **NOT TESTED**; публикация **BLOCKED**.
- **HYPOTHESES:** identity DMA возможен на проверенном N150 при строго удержанном режиме TES=0, но не следует из фотографии. GGTT физические backing и reservations нужно доказать повторно под единым kernel owner. Не брать физические адреса из исторической таблицы и не считать виртуальный PCI domain RenkuOS доказательством ACPI segment.
- **TEST RESULTS / BUILD STATUS:** входные контрольные суммы 6/6; воспроизведены фото и 11 синтетических сценариев. Linux UBSan: защита MMIO/RMRR/scanout, конфликт владельцев, смена VT-d, семь неясных GGTT записей/откатов, закрытие клиента, 4092 BCS jobs в модели, n150 RCS 4 варианта и 16 частичных отказов pin/DMA. Media Kit и VAAPI negotiation мок-проверки PASS. QEMU, нативная сборка и реальные физические испытания фиксируются отдельно.
- **NEXT STEPS:** завершить проверку одного Lab Live; не отправлять промежуточный образ на Chuwi ради старых полей. Подключать настоящий совместный владелец RC2/рендера с блокировкой смены scanout и DMA-маршрута; затем квалифицировать BCS copy и отдельный RCS, render/present API, Iris и видео. Не заменять эти этапы программным рендером.
- **RECOVERY:** установленный RC2 и его три оригинальных бинарника не меняются. Для выхода из эксперимента извлечь USB и загрузиться в установленную RenkuOS. Не менять BIOS/IOMMU/PCI ID.

## Checkpoint 14 · объединённый Lab Live собран и проверен
- **BUILD STATUS · PASS:** одна итоговая для этого этапа сборка `RENKU-N150-RUN002-LAB-LIVE.iso`, 323813376 байт, SHA-256 `a299deeaec73551aff7d23f519129979b319f1a398898acd8068a25e7321e5dc`. Собрана локально в закреплённом дереве; артефакты и контрольные суммы в `experiments/run002/evidence/LAB-LIVE-BUILD.txt`. Системные пакеты проверены из BFS самого образа. Все три RC2 совпали побайтно. GitHub Actions не запускались.
- **TEST RESULTS · QEMU PASS:** QEMU 10.0.13 / q35+TCG / OVMF, стандартный VGA, сеть выключена, только отдельная копия ISO. Автоматический отчёт v4 извлечён из Desktop после прогона и побайтно совпал с выводом verifier. Без 46D4 отчёт отвергает GPU, не считывает GGTT и сохраняет `submission_enabled=0`. Старый v3 диск не засчитывается verifier v4.
- **TEST RESULTS · программно:** BGLView нарисовал и проверил пиксели через **llvmpipe**, не Iris. Media Kit штатно декодировал и проверил 3 синтетических кадра для каждого H.264, HEVC, VP9 и AV1. FFmpeg сообщил `vaapi_device_type_compiled=0`; это не аппаратный прогон и не тест 1080p60. Во второй одноразовой копии включена программная композиция через настройки; app_server поднял композицию и программный таймер. Не замеряли фактическую частоту панели или пропуски на N150.
- **IN PROGRESS / DEFECTS:** физический v3 PASS для сохранения вывода и снимка DMAR; физический Lab v4 **NOT TESTED**. Аппаратные 2D copy/fill, 3D/OpenGL, композиция и четыре декодера остаются **BLOCKED** для включения. PTE-учёт и RCS receipt в пакете не получают аппаратных полномочий.
- **NEXT STEPS:** прежде чем давать владельцу новый тест, подключить одного реального владельца render/display/VT-d на этом устройстве, квалифицировать удержание GGTT, рендер-контексты и завершение. Lab собран в одном файле, но новый тест Chuwi сейчас не запрашиваем. Повторять v3 не надо.
- **RECOVERY:** рабочий RC2 без изменений; установка или изменение BIOS из Lab запрещены.

## Checkpoint 15 · нативный display owner, BCS backend и Lab v5
- **DONE · исходники:** отдельный альтернативный вариант intel_extreme собирается из фиксированного пути RC2, регистрирует точный 46D4 у общего модуля владения и берёт совместимую PCI reservation. Освобождение последнего display handle отзывает токен до снятия mapping; при неопределённом рендере ресурсы/запрет повторного захвата удерживаются. Вариант не подменяет штатный RC2 и не пакуется для автозагрузки. Legacy PCI reservation не замораживает ACPI/SMM или IOMMU.
- **DONE · исходники:** в нативном ядре связаны независимый IdentityDmaOwner, транзакция GGTT, фиксированный BCS0 контекст и точные ELSQ stores. Контроллер требует настоящего внешнего владельца и engine start/detach; при восстановлении сначала отсоединяется HWSP, затем отзывается GGTT. Добавлены UC window/TLB posting read, ограниченный forcewake GT/render без reset, и область CPU WB flush. CopyJob проверяет активацию и переход в idle по свежему CSB, а не только биты из отчёта. Неверный CSB/epoch и неясная доставка переводят запрос в карантин.
- **DONE · нативная интеграция Lab:** /dev/misc/n150_buffer_lab использует B_FULL_LOCK, отдельные поколения handle для каждого открытия, ограниченные CPU read/write/free. Это реальная память ядра и ABI для staging, не DRM и не исполняющий render node. Автоотчёт v5 проверяет нативный pin и отдельно указывает состояние программного display gate.
- **DEFECTS / BLOCKED:** текущий установленный RC2 отображает GOP и не регистрирует владельца, новое устройство Lab не даёт прав на отправку. Нет подтверждённых удерживаемых VT-d/PM у живого 46D4, квалифицированного reset/start-detach BCS0, физического первичного контекста и CSB. Не создавать фиктивное полномочие из v3 или подстановки 46D1.
- **TEST RESULTS / BUILD STATUS:** Linux UBSan плюс нативные компиляции на закреплённом RenkuOS; QEMU и SHA точной финальной сборки фиксируются отдельно. Аппаратные тесты не запускались.
- **NEXT STEPS:** завершить закрепление switch/PM и DMA под одним владельцем, безопасное cold engine start/detach и live qualification актуальной плоскости/GGTT. После первой фактической BCS операции отдельно вводить RCS/DRM-compatible render path и native video KMD. Нативный Lab не предлагать как аппаратную квалификацию.
- **RECOVERY:** установленный RC2 и его три оригинальных бинарника не изменяются; кандидат никогда не загружать рядом с RC2. Не требовать повторов проб v2/v3.

## Checkpoint 16 · нативная загрузка v5, границы аппаратной приёмки
- **BUILD STATUS · PASS:** локальный Native Lab `RENKU-N150-RUN002-LIVE-V5.iso` (323813376 байт), SHA-256 `b91f7639d2397879bce345de25c8c2f0f542266d88ffe74ba50402cceccb7461`. Хеши всех трёх RC2 совпали побайтно при извлечении из ISO. Альтернативный display owner kernel add-on собран отдельно и в Live не установлен. См. `experiments/run002/evidence/LIVE-V5-BUILD.txt`.
- **TEST RESULTS · QEMU:** OVMF q35+TCG без диска владельца или сети. Давший результат гостевой файл извлечён из BFS по имени, а не угадывался чтением сырых секторов: отчёт игнорирует несовместимый GPU, `native_pin_selftest=1`, `buffer_lab=PASS`; реально закреплены CPU-страницы, проверены границы и чужие handle. Нативный owner module загружен, display publisher отсутствует, submission=0. OpenGL llvmpipe и 3 software-кадра каждого H.264/HEVC/VP9/AV1 прошли с новым FFmpeg pump. Это не аппаратный прогон.
- **DONE · следом, не в проверенном ISO:** отдельные нативно слинкованные объекты multi-PD/PT PPGTT с защищёнными read-only holes и HWSP/CSB bind с точным восстановлением. Linux UBSan проверяет отсутствие записи при исчерпании пула/alias, границы VA, BCS курсоры, неизвестное состояние и захват forcewake по имитации. Без подтверждённого provider эти объекты не участвуют в запуске железа.
- **IN PROGRESS / DEFECTS:** настоящая физическая готовность BCS0, RCS/Iris, GPU desktop и H.264/HEVC/VP9/AV1 остаётся **NOT TESTED**. Forcewake + GGTT backend не получает права писать от read-only v3. Проблема не в отсутствии PCI ID: требуется подтверждённый единый владелец, устойчивые live VT-d/PM, реальный защищённый scanout и квалификация safe startup/detach на N150. Разбивка по направлениям: `experiments/run002/QUALIFICATION.md`.
- **NEXT STEPS:** утвердить совместимый с RC2 device/PM provider, который действительно держит аппаратный маршрут и может доказать cold-state, attach/detach и возврат после зависания. Первый старт только для 4KiB copy и fill вне scanout с проверяемым CSB/ownership, затем отдельная квалификация RCS, Iris/нативного render API и video backend. Не повторять v2/v3 и не выдавать v5 как аппаратно готовый ISO.
- **RECOVERY:** установленный RC2 без изменений, тестовый носитель не запрашивался; никакого Codex/Work/субагентов, GitHub Actions или платных CI-запусков.

## Checkpoint 17 · раздельный кандидат, PCI/D0 и нативное управление временем жизни
- **DONE:** кандидат берёт настоящее PCI reservation до чтения дисплея; при закрытии отзывает клиентские клоны, а при карантине удерживает отображение, reservation и модуль. Переключатель minimum Live заменяет ровно один Intel kernel driver, сохраняет оба RC2 accelerant и отклоняет повторное применение. Новый ISO не собран.
- **DONE:** кандидатный PCI bus manager сериализует записи конфигурации 00:02.0 и удерживает наблюдаемый D0, BAR, GGC и PCI command; смена значения блокирует дальнейшее использование эпохи. Display owner берёт эту аренду только для рендера; решение PCI/PM не является доказательством ACPI segment или VT-d/SMM.
- **DONE:** нативный BCS session координирует удержание DMA, forcewake, окно GGTT и очередь. ELSQ отказывает, пока приватный HWSP не установлен и прочитан обратно. CSB/HWSP восстанавливаются до отзыва PTE; CPU cache очищается на приватных WB страницах, не на scanout. Нужен реальный общий провайдер для удержания VT-d, эксклюзивного idle execlists и доказанного GPU writeback/retirement.
- **DONE (независимо):** RCS удерживает закреплённые batch/target/receipt после возможной отправки; перед отпусканием нужны switch-away, GPU writeback, nonce и пиксели. VAAPI пересогласование Media Kit выбирает подходящий CPU формат при отсутствии VAAPI, не чужой аппаратный backend. Нативно скомпилировано; драйвер Iris и аппаратный video backend не появились.
- **TEST RESULTS / BUILD STATUS:** Linux UBSan с имитированными MMIO. FFmpeg 6.1.5-2 adapter и проверка состава манифеста PASS. RenkuOS PCI, candidate, owner, offscreen kernel и ffmpeg нативно слинкованы; хеши в `experiments/run002/evidence/CANDIDATE-NATIVE-BUILD.txt`. Свежего QEMU/Chuwi прогона нет, прежний Live v5 не изменён. CI и внешние агенты не запускались.
- **IN PROGRESS / DEFECTS:** SW PCI gate не удерживает ACPI/SMM, не сертифицирует DMAR, физическое backing или idle/reset/power GT. Copy/fill, RCS/Iris, композиция и decode на железе **BLOCKED / NOT TESTED**.
- **HYPOTHESES / NEXT STEPS:** доказать адресный сегмент живым MCFG/ECAM, защитить физический stolen/scanout и проверить native VT-d и ACPI переходы в общей аренде; только затем включать BCS0, потом RCS и native video. Избегать неподтверждённых записей/реинициализации, не повторять v3.
- **RECOVERY:** установленный RC2 и релизные бинарники неизменны. Кандидат отдельно; не устанавливать и не включать одновременно с RC2.

## Checkpoint 18 · фактические границы PCI segment/scanout, identity adapter и RCS context
- **DONE:** кандидатный PCI guard сопоставляет чтения реального пина 00:02.0 через bus manager с read-only ECAM из уникального MCFG segment 0. ACPICA выдаёт bounded snapshot с парными Get/Put; новый путь не доверяет номеру виртуальной шины. PCI и ECAM должны совпасть в D0, BAR, классе, subsystem, GGC и BDSM. Аренда выдаёт проверенный диапазон stolen.
- **DONE:** держатель панели подтверждает точный RC2 stride, физическую BAR2-область и один primary plane; двойное чтение всех 2250 GGTT PTE допускает только уникальные backing-страницы внутри проверенного stolen carveout. Проверка перед/после и при запросе владельца; сдвиг панели или подмена PTE отзывает эпоху. Это не удержание SMM. Родная связка IdentityDmaOwner берёт свой epoch у дисплея, использует эти исключения и реальные read-only DRHD mappings, требует независимой аренды режима VT-d. Ни v3, ни отсутствие отдельного VT-d драйвера не удовлетворяют этот контракт.
- **DONE:** в самостоятельном направлении 3D добавлен 64-KiB Gen12 RCS0 LRC/пакет с фиксированным приватным batch, отдельными WA и контекстом, проверкой всех alias с PPGTT. Не заимствует квалификацию 46D1. RPCS/WA/AUX и реальная готовность контекста должны прийти от владельца 46D4. Запуск RCS не включён.
- **TEST RESULTS / BUILD STATUS:** нативные acpi/pci/candidate/owner/BCS/RCS ELF слинкованы. Linux UBSan проверяет смешанный ECAM/PCI, дрейф эпохи, выход/alias backing, сдвиг плоскости, позиции регистров RCS, недопустимый 46D1 и пересечение BO. Хеши: `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R2.txt`. Новый образ, QEMU, Chuwi, CI и внешние агенты не запускались.
- **DEFECTS / IN PROGRESS:** нет утверждённого источника удержания VT-d/ACPI/SMM, безопасного RCS/BCS cold-state и аппаратного retirement. Не включать отправку через read-only состояние. Аппаратные BCS, RCS/Iris, композиция и декодирование не подтверждены.
- **HYPOTHESES / NEXT STEPS:** подтвердить в выбранном Live независимое исключение VT-d и non-flat CCS/PAT, выбрать минимальный защищённый GGTT диапазон и квалифицировать удержание cold BCS0 под реальным Forcewake. Отдельно нужен рендер-ABI для Iris и VA/Intel Media, не связывать их статус с CPU decode.
- **RECOVERY:** RC2 и сохранённый Live v5 неизменны. Новый образ не собирать, пока он не сможет продвинуть аппаратную квалификацию. Не заменять RC2 и не повторять пробу v3.

## Checkpoint 19 · end-to-end kernel glue, доказуемый fill и render VM
- **DONE:** кандидатный owner связывает родные PCI/display/DMAR/DMA с BCS session; scanout берётся из удержанного отображения, а не от клиента, и перепроверяется после switch-away. MMIO в разрешённом диапазоне GGTT сам дважды проверяет PTE; допускаются только нулевые слова, включая транзакционную перепроверку до записи. Сохраняет чужую запись с present=0 и ненулевыми битами.
- **DONE:** отдельный Gen12.0 BCS `XY_COLOR_BLT` для 32-bit offscreen fill (в отличие от >=12.50 FAST_COLOR). Двойной допуск от engine profile и владельца. Source намеренно содержит инверсию цвета, поэтому программная подмена копированием не пройдёт. CPU cache операции теперь охватывают обе страницы каждого guarded source/destination.
- **DONE (независимо):** настоящий нативный B_FULL_LOCK render VM для частных BO и многотабличного PPGTT, bounds/alias/exclusion, CPU sync и удержание после публикации до retirement. Это не пользовательский Iris/DRM API. В экспериментальном app_server оптимизирован CPU поворот: потоковые записи только целых cache lines, частичные края через memcpy, sfence до следующего тайла. Это не GPU-composition и не доказательство FPS.
- **TEST RESULTS / BUILD STATUS:** локальные native offscreen и app_server ELF слинкованы. Linux UBSan: BAR/GGTT, RCS/BCS, нативная VM на эмулированном VM API, пиксельные guards, 16384 окна на SSE2 и scalar, видео adapter/pump. См. `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R3.txt`. Физических результатов и нового QEMU/ISO нет.
- **DEFECTS / IN PROGRESS:** нет положительного физически квалифицированного native provider, удерживающего режим VT-d/ACPI для N150, а также доказанного BCS cold execlists/retirement. Аппаратные 2D/3D, композиция и decode остаются заблокированы для публикации. Не подменять authority статусами PCI, QEMU, llvmpipe или CPU FFmpeg.
- **HYPOTHESES / NEXT STEPS:** чтобы открыть первый BCS copy/fill, связать защищённый remapper и сделать trusted cold/retire provider под единым владельцем; подтвердить состояние firmware и context на Chuwi в отдельном Live только когда эти механизмы смогут сработать. Для RCS/Iris и аппаратного видео нужны отдельные runtime engines, ABI и libva/iHD. Ни повтор v3, ни новый диагностический ISO не устраняют этот блокер.
- **RECOVERY:** штатный RC2 и Live v5 не изменены; не устанавливать кандидат, не загружать два Intel драйвера. Код и тесты сохранены на рабочей ветке, платный CI, Codex и Work не использованы.

## Checkpoint 20 · удержание VT-d со стороны ОС и запуск кандидатной проверки
- **DONE:** на стороне RenkuOS нативный ACPICA fence блокирует запись AML SystemMemory и GAS в оба DRHD, релевантные BAR/ECAM, AML PCI/config-port и управляемый переход сна на время аренды. Учитывает уже начатые операции и немедленно отзывает права при S5/reset, не лишая аварийного выключения. NativeVtdOwner соединяет его с внешним подтверждаемым владельцем firmware/прочих writers; удержание ACPI не принимается за исключение SMM или за IOMMU domain. Аренда без положительного внешнего владельца не допускает DMA.
- **DONE:** BCS проверяет аппаратные EIR/ESR, режим, idle/очередь отдельно от CSB и кадрового результата. Добавлен обратимый cold execlists mode (только маски режима и STOP_RING, если профиль квалифицирован; без GT-reset). Ранний detach не аннулирует доказательство позднего завершения. Версия исходников не подтверждает конкретные PAT/MOCS/индиректные WA N150.
- **DONE:** кандидатный Intel Extreme после публикации панели реально вызывает ограниченную `start → prepare → submit → poll → close` последовательность: фиксированный offscreen copy и независимый direct color fill, только если загружен отдельно квалифицированный kernel profile. Отсутствие профиля не портит видеовывод и не ведёт к MMIO/DMA writes. При неизвестном завершении временные ресурсы и module ref остаются на месте до перезагрузки. Read-only результат подготовлен для общего Desktop-отчёта; опции userspace не включают отправку.
- **DEFECTS / IN PROGRESS:** подтверждённого профиля железа в сборке нет: необходим firmware/writer hold, фактическое состояние BCS0 и надёжное teardown на 46D4. Физический запуск, Iris/3D, GPU композиция, libva/iHD и hardware decode не подтверждены.
- **TEST RESULTS / BUILD STATUS:** ACPI/PCI, candidate Intel Extreme, нативная связка BCS, драйвер и CLI отчёта слинкованы. Linux UBSan проверяет AML admission/in-flight/terminal и MMIO cold/retire. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R4.txt`. Не проводились новые QEMU, Chuwi, CI или сборка ISO.
- **HYPOTHESES / NEXT STEPS:** доказать применимость firmware и hardware engine на узнаваемой 46D4 без превращения чтения GSTS в допуск; сохранить тот же общий ABI видео/рендера для дальнейшей интеграции Mesa/iHD. Ни повтор v3, ни новый read-only ISO не проверят факт исполнения.
- **RECOVERY:** штатный RC2 и сохранённый v5 без изменений; кандидат отдельный и не ставится в установленную RenkuOS.

## Checkpoint 21 · нативные VA/FFmpeg и проверяемые GPU cache attributes
- **DONE · BCS:** под удержанным GT/render forcewake введена read-only проверка живого PAT0/PAT3, Global MOCS3 и L3 MOCS3, со сверкой до/после и липким отзывом после дрейфа. Приватный PPGTT использует проверенный UC PAT3; GGTT по-прежнему проверяет WB PAT0. Ни одного глобального PAT/MOCS store. Native guard не принимает таблицу другого драйвера без проверки и не подменяет профиль.
- **DONE · render:** CPU staging ABI получил process-owned read-only mapping закреплённого BO без утечки хвоста, со снятием mapped aliases перед освобождением. Старый ABI и capability сохраняются. Нативно слинкован, GPU DMA и submit пользователю недоступны; не Linux GEM.
- **DONE · media:** реальный libva 2.22.0 с SONAME/версией символов собран для RenkuOS. Native VA frontend проверяет дескриптор, 46D4 и флаги VM/context/retirement/media до создания дисплея; отвергает буферную лабораторию и не выбирает stock iHD. FFmpeg 6.1.5 native VA transport скомпилирован для H.264/HEVC/VP9/AV1, минимальные `libavutil.so.58` и `libavcodec.so.60` слинкованы отдельно. Media Kit штатные библиотеки не заменены. Falkon backend не изменён.
- **TEST RESULTS / BUILD STATUS:** native links и ELF NEEDED/SONAME PASS, host VA core negative/FD lifecycle PASS, Linux UBSan и emulated MMIO PASS. `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R5.txt`. Сборка не подтверждает VA device creation, Mesa/Iris, исполнение команд или декодирование. QEMU/Chuwi с новыми объектами не запускались.
- **IN PROGRESS / DEFECTS:** кандидатный BCS ждёт квалифицированный 46D4 firmware/engine профиль; программные ACPI/PAT проверки не доказывают, что прошивка удержана. Для аппаратного видео всё ещё нужны native runtime KMD, механизмы media engine и совместимый iHD/GmmLib. Не упаковывать stock Linux iHD или маленький FFmpeg как готовое обновление.
- **HYPOTHESES / NEXT STEPS:** доказать допустимый cold BCS0 с сохранением scanout, изолированный копирующий/заливающий запуск и retirement; затем validation RCS и рабочая таблица требований native KMD для Mesa/iHD. Один аппаратно полезный Live вместо повтора v3.
- **RECOVERY:** RC2 и сохранённый v5 остаются неизменными. Новый ISO не создан, CI/Work/платные сборки не использовались.

## Checkpoint 22 · модуль профиля 46D4 и аппаратная приёмка без ложного PASS
- **DONE:** реализован и слинкован `generic/n150_candidate_46d4_profile/v1`. Методы VT-d платформы связывают реальный epoch с DD/BAR/ECAM, DRHD из живого DMAR и выделенным GGTT диапазоном, проверяют удержание и защищённое освобождение. Самостоятельного положительного firmware контракта в сборке нет: профиль не выдаёт полномочия по снимку GSTS.
- **DONE:** устранён круг вокруг внешних callbacks «retired/visible». Нативные forcewake/PAT/BCS, EIR/ESR, стабильный idle и пустая очередь, свежие CSB, ordered breadcrumb, WB sync, данные, recheck scanout и корректная очистка вместе подтверждают итог. MMIO в переходе лишь задерживает вывод, видимая ошибка запрещает retirement.
- **DONE:** отдельный ABI отчёта v2: NOT_RUN, BLOCKED, RUNNING, HARDWARE_PASSED, FAILED, QUARANTINED; старый «complete» не засчитывается. Отсутствие профиля или частичный запуск не даёт PASS. PASS только после обоих реальных publish/verify и teardown.
- **TEST RESULTS / BUILD STATUS:** локальные native ELF и Linux UBSan PASS; хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R6.txt`. QEMU и физический N150 не запускались, штатный RC2 неизменён.
- **DEFECTS / IN PROGRESS:** модуль профиля не заменяет нижний platform contract, который должен реально исключать firmware/SMM и конкурирующих GPU/VT-d writers либо предоставлять квалифицированные нативные IOVA mappings. Аппаратные 2D/3D/композиция/декодирование **BLOCKED / NOT TESTED**.
- **HYPOTHESES / NEXT STEPS:** документированный аудит `experiments/run002/kernel/ADMISSION-46D4.md`. Проверка без доверенного нижнего владельца ничего не докажет о GPU; не делать повтор v2–v5. Независимые нативные media зависимости продолжаются отдельно.
- **RECOVERY:** не ослаблять AML/PCI/VT-d/engine barriers. При неизвестном завершении сохранять все mappings до перезагрузки. RC2 остаётся путём отката.

## Checkpoint 23 · 2D прямоугольники, удержание RCS и native GmmLib
- **DONE · 2D:** фиксированные offscreen copy/fill используют общий ограниченный упаковщик линейных 32-bit прямоугольников, разные pitches и строгие границы BO. Запрещены перекрывающиеся объекты, scanout и raw user batches. Это не новый compositor backend.
- **DONE · 3D:** приватные RCS PPGTT, ring и LRC теперь выделяются одним B_FULL_LOCK набором из 33 физических страниц под одной DMA-арендой. Без успешного context/GGTT bind arm запрещён; частичная запись сохраняет ledger, GGTT отзывается раньше DMA. Общая транзакция BCS/RCS проверяет все 17 RCS PTE, никогда не занимает ненулевой PTE даже с clear present. Исполнение шейдеров на GPU не утверждается.
- **DONE · media:** GmmLib 22.5.5 портирован и нативно слинкован с SONAME 12 и неисполняемым стеком. У upstream iHD 24.4.4 уже есть 46D4; точные зависимости Linux DRM→native KMD описаны в `experiments/run002/media/gmmlib/README.md`. Сохранены libva/FFmpeg; iHD ещё не портирован, H.264/HEVC/VP9/AV1 на GPU не запускались.
- **DONE · отчёт:** валидатор уточняет per-job result/verified и отказывает синтетическому foreign GPU в HARDWARE_PASSED; архивный отчёт не выдаёт полномочия. Старый «complete» не засчитывается.
- **TEST RESULTS / BUILD STATUS:** native offscreen и CLI отчёта, GmmLib и отдельный layout-smoke ELF слинкованы. Linux ADL-N NV12/P010 CPU layout PASS; UBSan, PTE rollback, 2D geometry и RCS pin fixtures PASS. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R7.txt`. QEMU/Chuwi с этими компонентами не запускались.
- **DEFECTS / IN PROGRESS:** нет нижнего платформенного контракта, который действительно держит VT-d/firmware/GT на 46D4; кандидат сообщает BLOCKED, не отправляет команды. Iris, GPU-композиция и iHD требуют нативного render/exec/fence и безопасного bring-up видеодвижков.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** проверить настоящий контракт с Chuwi или реализовать отдельный квалифицированный IOMMU domain; затем собрать один содержательный Live с аппаратными тестами. Рабочий RC2 и сохранённый v5 не изменены. Диагностический ISO, Codex, Work и платный CI не запускались.

## Checkpoint 24 · один холодный BCS0 запрос и точная граница VT-d
- **DONE:** два отдельных линейных участка copy/color в частном PPGTT с промежуточным canary, общим ordered completion и отдельной проверкой результатов. Одна загрузка ELSQ вместо повторной cold-привязки; нет reset и нового доступа к scanout. Неопределённый результат не освобождает память.
- **DONE:** воспроизведено расхождение elapsed_us=0 (31/32), исправлен Python classifier (32/32); нулевое время не допускает HARDWARE_PASSED. Проверен приложенный архив 16/16, OpenIndiana a40a4ea: 2 304 000 пикселей × 2 (CPU), 1542 синтетических ответа VA, статический iHD inventory 29+21. Эти тесты не выполняют DSI и GPU.
- **DONE:** конструктор отделённых VT-d SLPT формата legacy с отдельными ограничениями IOVA и host PA, правами RO/RW, без alias и self-map. Не устанавливает root/context и не объявляет владение. Разбор UEFI, IOMMU, PCI/ACPICA и GT: `experiments/run002/kernel/VTD-TAKEOVER.md`.
- **TEST RESULTS / BUILD STATUS:** локальные UBSan (включая разные отказы copy/fill, тайм-аут, повтор и закрытие) и нативная Jam линковка. SHA в `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R8.txt`. Физический запуск, новая QEMU загрузка и ISO не выполнялись.
- **DEFECTS / IN PROGRESS:** нет владельца установки/возврата отдельного IGD VT-d домена с сохранением RMRR и scanout. Ни DMA, ни физические 2D/RCS/Iris, композиция и decode ещё не разблокированы. Не использовать образ v5 как аппаратную квалификацию.
- **HYPOTHESES / NEXT STEPS:** проквалифицировать dedicated DRHD, scoped root/context и инвалидацию, собрать один кандидат с реально доступными операциями. Media/Falkon и GPU-композицию не засчитывать по зависимости или CPU-тестам.
- **RECOVERY:** RC2 `src`/`headers` и прежний образ не изменены; не загружать оба Intel драйвера, не трогать второй DRHD, BIOS и физическую установку.

## Checkpoint 25 · нативное закрепление таблиц VT-d и видеобуферы
- **DONE · DMA:** реальные B_FULL_LOCK таблицы legacy VT-d, отдельные PA для root/context и SLPT, ровно один requester 00:02.0, исключение alias с payload, обратимое удаление неподключённой области. Тест через эмулированный VM API: пять сбоев get_memory_map, ошибка освобождения, проверка всех остальных root/context entries. Native Jam PASS. В live remapper не устанавливались.
- **DONE · MediaPlayer:** повторная проверка срока кадра после ожидания/копирования, отдельный отказ слишком раннего/позднего кадра, проверка размера foreign buffer и освобождение предыдущего отображённого буфера согласно его фактическому владельцу. Stop/disconnect не должен передавать старый кадр; при отключении сначала убираются очередь и отображённый буфер, затем возврат группе. Это путь CPU/отображения, не VCS. Патч только для отдельной сборки Live. Граница late проверена на Linux, фактическое воспроизведение новым бинарником не запускалось.
- **DONE · GmmLib:** проверяются реальные offset и pitch обеих плоскостей NV12/P010 по четырём размерам. Linux PASS, RenkuOS layout-smoke ELF слинкован. Это описание линейной поверхности, а не аппаратные surfaces/tiling/CCS. iHD, Mesa Iris и Falkon не подключены.
- **TEST RESULTS / BUILD STATUS:** native offscreen/MediaPlayer/GmmLib PASS (линковка), полный Linux UBSan PASS; `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R9.txt`. QEMU и физический N150 не запускались с этим кодом. CI Run ID / Job ID: нет.
- **DEFECTS / IN PROGRESS:** нет квалифицированного boot-owner, которому разрешено активировать отдельный IGD DRHD, сохранить RMRR/scanout и проверить инвалидирование/откат. Приёмка 2D/3D/GPU-композиции/четырёх HW-кодеков не проведена.
- **HYPOTHESES / NEXT STEPS:** аппаратно полезный ISO требует надёжной границы activation/quiesce, теста отката и первой проверяемой BCS отправки. Само наличие pinned таблиц и компиляция не открывают путь. Не просить повтор старых проб.
- **RECOVERY:** RC2 `src`/`headers`, три бинарника и сохранённый v5 сверены. Другой репозиторий не изменён; платный CI, Codex и Work не использованы.

## Checkpoint 26 · contiguous RMRR, нативный DMA lease и реальное DMA в модели
- **DONE:** патч Team Lead интегрирован. Архив SHA 13/13 и исходные pins 40/40; старый лимит 4097/17408 дескрипторов воспроизведён. Непрерывное описание: 17408/17408 PTE, соседние пустые, 39 страниц с root/context; 512 эквивалентностей, 408618 листьев, 41 коллизия отклонена. Архивный дамп в Git/Live не включён.
- **DONE:** Candidate, NativeCopySession и NativeCopyController выбирают разрешённый ядром путь хранения DMA-эпохи. Строгий identity (TES 00/10/01/11 = Ready/Stale/Stale/Stale) сохранён, переведённая ветка принимает только собственный корень и проверенный IOVA. Seal до GGTT, точная защита PTE и удержание DMA до её возврата. RMRR/scanout строятся из удержанной свежей геометрии, слияние только совпадающих identity отображений.
- **DONE:** отдельный VT-d lifecycle (SRTP, регистровые context/IOTLB invalidate и drain, TES, отказ новых команд при потере владения, штатное восстановление исходного cold root). При сомнении остаются pinned payload/root. Второй DRHD вне записи. Тот же регистровый код прошёл QEMU EDU: DMA PA≠IOVA, restore; RO запись отклонена и дала карантин. Это QTest без драйвера N150 и без загрузки ОС.
- **TEST RESULTS / BUILD STATUS:** native локальная Jam, полный Linux UBSan, архивные ASan+UBSan (без LeakSanitizer), отдельно QEMU 10.0.13. См. `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R10.txt`.
- **DEFECTS / IN PROGRESS:** нет Chuwi provider `generic/n150_platform_46d4_contract/v2`. Не доказано владение старым DMA root, writers вне ОС, стабильность реального scanout/RMRR и безопасная парковка requester при переключении. BCS, RCS, Iris, app_server GPU composition и 4 аппаратных кодека не квалифицированы.
- **HYPOTHESES / NEXT STEPS:** доказать или реализовать перенос владения при загрузке, включая проверку памятных диапазонов прошивки, и тогда проверять реальное парное BCS0 в едином Live. Новый повтор диагностик отсутствующую гарантию не создаст.
- **RECOVERY:** RC2 исходники/бинарники и старый V5 неизменены. Нет новых ISO, установок, CI, Work или Codex.

## Checkpoint 27 · жёсткие права BCS и фактическая топология media/3D
- **DONE · DMA/2D:** выбранный host PA ограничен шириной актуального DMAR. Проверена принадлежность прежнего RTADDR boot-резерву; его страница не может стать BO, новой таблицей или частью допущенного отображения. Две страницы source BCS0 в translated режиме read-only; проверяются права при seal до GGTT и два независимых результата пары. Прямой режим не заявляет защиты VT-d.
- **DONE · 3D/media:** точное чтение GEOMETRY_DSS и VDBOX/VEBOX fuse words, BAR0 только read-only под удерживаемым GT wake. Отказ на чужой PCI ID, нестабильных/недоступных регистрах. Сохраняются физические индексы VCS0 и VCS2, не выдаётся codec support из fuse bits. Это нативная подготовка RCS/Iris/iHD, а не работа декодера.
- **TEST RESULTS / BUILD STATUS:** локальные Jam x86_64 и Linux UBSan PASS; без новой сборки ISO и без физического запуска. Фактическое QEMU EDU DMA и изоляция относятся к уже сохранённому checkpoint 26, а не к GPU. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R11.txt`.
- **DEFECTS / IN PROGRESS:** по-прежнему нужен квалифицированный провайдер загрузки Chuwi, который докажет исключение незаявленных DMA/GT writers, корректную сохранность старых таблиц, зарезервированной памяти, scanout и парковку при смене домена. Без этого 2D остаётся BLOCKED; 3D, Mesa, GPU-композиция, iHD и четыре аппаратных декодера также не готовы.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** встроить доказуемый boot handoff для точного 46D4 и квалифицировать пару BCS0 без смены установленной RC2. Не повторять старую диагностику и не отдавать образ, останавливающийся до GPU submit. Три оригинальных ELF и прежний v5 сохранены.

## Checkpoint 28 · EFI → ядро и проверка прежнего VT-d дерева
- **DONE · EFI:** ревью 19 файлов, target/source pins, ASan/UBSan replay. Патч на RenkuOS/Source 1bc93cc; локально собраны EFI x86_64, ядро и временный QA anyboot. BOOTX64.EFI в ESP побайтно совпал. Гость OVMF с новым EFI: valid, 10 записей / 3088 байт; со старым EFI: missing; со специально устаревшим ключом (наблюдаемый EFI_INVALID_PARAMETER + успешный повтор) и несовместимой версией карты: missing. Все три завершили сбор отчёта, чужой GPU отклонён, submission_enabled=0. Никаких физических адресов в новой строке отчёта.
- **DONE · DMA:** интегрирован BootReservationCheck в реальный translated acquire. Старые root/context/table pages проверяются до установки/возврата: полный ограниченный обход неактивного legacy дерева без чтения содержимого листовых страниц, признаки прежнего RTADDR, исключение из выдаваемых областей и exact read-back. Различаются наличие резерва и удержание со стороны firmware. Не снимать блокировку при несовпадении.
- **DONE · media:** FFmpeg copyback проверяет перекрытие Y/UV, переполнение указателя и выравнивание 10-bit плоскостей; допускает общую память у неперекрывающихся плоскостей. Нативный Media Kit plugin собран. Это защитная часть VA/iHD, не аппаратный decode.
- **TEST RESULTS / BUILD STATUS:** локальные Jam x86_64 и Linux UBSan PASS; OVMF QA не подтверждает N150. Хеши и точные измерения в experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R12.txt. Три бинарника RC2 сохранены, установленная система не тронута.
- **DEFECTS / IN PROGRESS:** подтверждённый нижний Chuwi generic/n150_platform_46d4_contract/v2 не зарегистрирован. Нужен проверенный независимый способ исключить SMM/других писателей и остановить неэкранные обращения на время смены домена, не прерывая текущий вывод. Резерв EFI и моментальный TES этого не доказывают. Физические 2D/RCS, Iris, GPU-композиция, iHD/H.264/HEVC/VP9/AV1 и Falkon не готовы.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** проверить документированную схему передачи полномочий для конкретной ревизии Chuwi, затем настоящий результат пары BCS0 и откат. Не предлагать временные OVMF образы владельцу. Рабочий поворот RC2, RC2 binaries, V5 и оригинальный репозиторий RenkuOS неизменны. GitHub Actions/Work/Codex не использованы.

## Checkpoint 29 · все страницы резерва и нативный отзыв пользовательского BO
- **DONE · DMA:** каждый PA внутри RMRR и scanout проверяется по спискам VM, а не только начало/конец. 17 408 страниц проверены на Linux, включён отдельный отказ при доступной VM странице внутри диапазона. Это локальная реализация, не обнаружение или доказательство резервов Chuwi.
- **DONE · render:** в нативном тесте CPU BO обнаружен отказ FREE после успешного read-only clone. Удаление выполнялось относительно kernel team вместо владельца отображения. Алиасы сначала отзываются, затем VM удаляет вид в адресном пространстве клиента, после этого освобождается исходная память. Повторный FREE отклоняется; добавлена проверка, что прежняя area больше недоступна.
- **TEST RESULTS / BUILD STATUS:** локальные Jam x86_64 + полный Linux UBSan PASS. Повторная одиночная OVMF загрузка: EFI valid, чужой GPU rejected, submission 0, CPU buffer-lab PASS после исправления, llvmpipe и четыре CPU Media Kit теста прошли. Это не GPU, Iris, VCS или аппаратные кодеки; сборки не использовали CI.
- **DEFECTS / IN PROGRESS:** подтверждение Chuwi firmware/GT custody, парковки движков и аппаратный результат с сохранением экрана всё ещё BLOCKED. RUN002 открыт. Временный QA образ не выдаётся как аппаратный Live.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** владелец v2 должен независимо подтверждать способность заморозить всех писателей выделенного DRHD и менять TES при сохранении проводимых образом обращений. Не подменять доказательство новым снимком. Оригинальный RC2/V5 остаются средством отката, исходники выпуска и установленная система не изменены.

## Checkpoint 30 · отказ на дрейфе VT-d и порядок BCS0
- **DONE · исправление Team Lead:** воспроизведено 49/121 и 7/11 на 140ed63; после патча 121/121 и 11/11. RTADDR/GSTS и параметры сверяются перед каждой записью; старые таблицы повторно проверяются после синхронизации, активации и возврата. Незавершённый или неоднозначный переход сохраняет области.
- **DONE · BCS0:** open/discover читают, но не снимают STOP_RING. Подготовка режима возможна только после seal; возврат HWSP/GGTT/режима идёт до переключения VT-d назад. Частично настроенный BCS0 отзывается и без записи GGTT. Не считать это остановкой физического GT или защитой от firmware.
- **TEST RESULTS / BUILD STATUS:** интеграция модели расширена до 17/17: парное копирование/заливка, пропущенная заливка, отсутствие CSB, потеря DMA, отмена до LOAD и отказ отката GGTT. Используется реальный код драйвера с моделью устройства/VM. Полный UBSan, локальная Jam x86_64 и оба QEMU EDU сценария PASS. См. experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R14.txt.
- **DEFECTS / IN PROGRESS:** нет квалифицированного Chuwi provider v2 для исключения независимых firmware/DMA/GT писателей и остановки физических запросов без потери scanout. Не выдавать EFI/RMRR/PMR snapshot, тесты QEMU или kernel scheduling fence за владение. Iris, GPU-композиция, iHD, аппаратные кодеки и Play/Falkon не квалифицированы.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** проверить конечную упаковку экспериментального кандидата отдельно от релизных бинарников, оставляя аппаратный запуск закрытым. Три оригинальные RC2 бинарника, настройки поворота и установленная система сохранены. Платный CI/Work/Codex не использованы.

## Checkpoint 31 · настоящий Live-состав проверен, найден дефект загрузки модулей
- **DONE · нативная загрузка:** первая упаковка отдельного Intel-кандидата реально вернула invalid_or_unavailable; ядро не находило подмодуль отчёта. Исправлены lookup-имена exercise/profile под фактический ELF generic/n150_offscreen_review. V2 остаётся отдельным обязательным провайдером. Кандидат больше не переводит пустой или частичный handoff в прямой DMA. Базовые тесты режима identity оставлены и проходят отдельно.
- **DONE · упаковка:** отбор экспериментального драйвера проверяет наличие автоматического отчёта. В последнем QA ISO BOOTX64.EFI совпал с нативной сборкой. Извлечённый haiku.hpkg содержит ровно один экспериментальный Intel kernel driver, оба RC2 accelerant и отчёт; старый Intel kernel driver отсутствует в пакете, но сохранён отдельно с исходным SHA-256. Сверены ELF.
- **TEST RESULTS / BUILD STATUS:** QEMU/OVMF загрузил именно этот QA ISO: EFI valid, чужой GPU rejected, candidate_execution=NOT_RUN, submission_enabled=0, capture=complete. CPU buffer-lab, llvmpipe и четыре коротких software Media Kit теста прошли. Итоговый Linux UBSan: 121/121 переходов, 18/18 интеграционных сценариев. Локальная Jam, без CI. SHA и результаты в experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R15.txt.
- **DEFECTS / IN PROGRESS:** подтверждённый generic/n150_platform_46d4_contract/v2 не готов; не зарегистрирован как выдающий полномочия. Нужен гарантированный механизм Chuwi для удаления независимых писателей к выделенному DRHD и удержания всех неэкранных запросов через переключение и откат при работающем scanout. На физическом N150 2D/3D/Iris/GPU-композиция и iHD не запущены; MediaPlayer/Falkon на hardware decode не проверены.
- **HYPOTHESES / NEXT STEPS / RECOVERY:** сопоставить доказательства для точной версии прошивки, затем одна парная внеэкранная проверка BCS0, CSB, результат, GGTT/TES, вывод и корректный откат. QA ISO не раздавать как образ для аппаратной проверки. Установленный RC2/90° и старый V5 не изменены; не повторять старые замеры вместо подтверждения владения.

## Checkpoint 32 · исправление AW из независимого ревью 8e0c0fd
- **DONE**. 12/12 SHA256SUMS, 106/106 исходных Git blob. Отдельная проверка прежнего AW, выбор нового по живому CAP, только PML4[0], IOVA ниже 2^39. Сравнение заголовка VtdWalk.h после stage-source PASS.
- **TEST RESULTS**. Исходный тест 18/18. Расширенный 30/59 до исправления и 59/59 после. compare.sh сверил полный вывод и обратное применение. check.sh прошёл 19 программ, переходы 233/233. QEMU 10.0.13 EDU для AW=1 и AW=2 выполнил DMA PA≠IOVA и восстановление, в отдельных запусках запретил запись по RO и оставил ошибочный домен в карантине. Полный run-host-tests.sh PASS.
- **BUILD STATUS / IN PROGRESS**. Локальный Jam x86_64 в отдельном дереве 1bc93cc8, без CI. Первая попытка остановилась на отсутствии тегов shallow checkout и m4. Восстанавливаем сборку с записанной ревизией hrev60072+3340 и локальными инструментами.
- **DEFECTS / HYPOTHESES**. Прошлая версия требует отсутствующий модуль v2. CAP чужих N150 ничего не доказывает о Chuwi. Реальная аппаратная пара не запускалась.
- **NEXT STEPS / RECOVERY**. Реализовать узкий владелец выделенного DRHD и GT с отказом до переключения при неполном handoff. Поставлять отдельно от работающего RC2, сохранить поворот 90°.

## Checkpoint 33 · R16, последующее состояние репозитория
- **DONE / BUILD STATUS:** 1475a1edd685f8fcfc79f024f0d0f3e52c5be1c1 добавил Live-only поставщик v2 и отдельное парное упражнение; нативные ядро, EFI и USB. Подробности и результаты в RUN-LOG.md, записи R16-01…07.
- **TEST RESULTS / DEFECTS:** QEMU USB загрузил провайдер и отклонил сторонний GPU. Физических отправок нет; не путать с QTest EDU или программной отрисовкой.
- **HYPOTHESES / IN PROGRESS / NEXT STEPS / RECOVERY:** проверить безопасность и исполнимость на точной машине, оставив загрузку RC2 без USB. Режимы RCS, GPU-композиции и видеодекодирования не принимать без подтверждения движков.

## Checkpoint 34 · R17, запуск с наблюдаемой политикой кэша
- **DONE:** сверены 12/12 файлов архива; воспроизведены 106/106 git blobs, исходные 18/18, сравнение 30/59 → 59/59. Изменения a964e80 сохранены, повторного наложения нет. Выбор UC для PPGTT перенесён с шаблона i915 на живой кэш-профиль. Выбранный слот не переопределяется после подготовки. Проверка внешнего отчёта отвергает ложный HARDWARE_PASSED без фактических полей платформы, экрана и выбранного AW.
- **TEST RESULTS / BUILD STATUS:** локальная нативная Jam x86_64 на 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, Linux UBSan, QTest EDU AW 1 и 2. Для обоих AW реальный DMA в эмуляторе прошёл с PA≠IOVA и восстановлением, попытка записи в RO привела к отказу и сохранению корня. Это не выполнение BCS0.
- **DEFECTS / IN PROGRESS:** штатный RC2 физически подтверждён ранее; R17 на 46D4 ещё не запускался. Нужен замер живого допуска, парных BCS-команд, их CSB, данных и полного отката. На физическом устройстве RCS/Iris, GPU-композиция и iHD не подтверждены.
- **HYPOTHESES / NEXT STEPS:** переносить графические BO на постоянный процесс владения IGD, не делать захват VT-d частью отправки каждой команды. Первый физический эксперимент проверяет только BCS0. Условия холодного приёма остаются отказоустойчивыми; не обходить проверку firmware/GT при отказе.
- **RECOVERY:** установленный RC2, исходники релизного драйвера, три исходных бинарника и поворот 90° не изменены. Никаких CI, Codex или Work.
- **BUILD STATUS · финальная квалификация USB:** R17 с кодом 50b6871 загружен через QEMU xHCI/OVMF; EFI совпал с нативным загрузчиком, извлечённые экспериментальные драйвер и v2 совпали с нативными ELF. Старый Intel-драйвер в Live отсутствует; оба accelerant побайтово совпадают с RC2. Отчёт: modules=7f live_usb=1, NOT_RUN и не было отправок. [SHA и результаты](experiments/run002/evidence/R17-BUILD.txt). [Порядок первого физического запуска и отката](experiments/run002/boot/R17-LIVE-RU.md).

## CP36 WIP · 21.12.2026

**Published branch:** `fix/intel-extreme-n150`  
**Remote HEAD at checkpoint:** `4b4d132c6c508afc16782d64dc761aaacf1f8230`  
**Parent:** `ce472c1421f84c51572f0f53ff7bbd4de0068bb4`  
**CP35 base:** `6ad37a384037100e5f5d0fbecedf7a82af5bf10c`

Ветка содержит WIP CP36 TL-022/TL-020: typed predecessor refusal matrix; immutable first failure; separate native/cleanup/DMA/GPU diagnostic channels; v2 ABI with v1 prefix; strict ledger parser and regression fixtures. Path resolution for CP35 replay has a verified `--check-paths` pass (221 manifest entries + five review assets).

**Not yet qualified:** complete host tests on this exact branch SHA, native x86_64 module build, artifact inspection. CP35 baseline replay remains NOT_RUN until the complete baseline Git objects and review kit are available in a runner. Live ISO/QEMU push trigger is manual-only. No installation or hardware test.

## CP36 native build baseline — run 50688939214

- GitHub Actions run: [50688939214](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50688939214), run number 6.
- Source branch/SHA: `fix/intel-extreme-n150` / `2c79b51df4d45823ca7bc64ecb36f31e3c01c888`.
- Job: `driver`, job ID `156411401461`, runner image `ubuntu-24.04`, result SUCCESS.
- Native cross-compiler image was pinned to `ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767`.
- RenkuOS source was pinned to `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Actual Jam targets built: `intel_extreme`, `intel_extreme.accelerant`, `intel_extreme_n150.accelerant`. Each produced an ELF64 x86-64 artifact.
- Artifact: `renku-n150-6`, ID `17390544874`, 205,894 bytes, ZIP SHA-256 `727d81e38afd01e9ab97300846c8cbef7313b740f32ee1e0130a9450170621d3`. All 12 entries in the embedded SHA256SUMS matched on independent download.
- The disposable `/tmp/RenkuTest` mock install/duplicate-protection/rollback checks passed. This did not modify the runner's RenkuOS or the owner's installed system.
- **Scope limitation:** this is a native build PASS for the existing RC2/accelerant targets, not a native build of the new CP36 RUN002 modules. Run #6 did not invoke the CP36 host-test suite, did not stage `n150_offscreen_review`, and did not compile `n150_run002`, `n150_platform_46d4_contract`, `n150_display_owner`, or `n150-candidate-report`.

The next workflow checkpoint expands the same serial native job to run the CP36 host suite, stage the separate RUN002 sources, and compile those five additional native targets. CP35 full baseline replay remains NOT_RUN because the review input ZIP is not yet committed in the branch; the earlier path-only check does not substitute for the baseline replay. Live ISO/QEMU remains manual-only; no Live run, new ISO, physical test or installation occurred.

## CP36 host test run 7 — failure and correction

- Run: [50689981394](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50689981394), branch SHA `3c45a8a618e560c7ec8d323a6b15c97944f54cfd`.
- CP36 host step failed with exit code 1 in `tests/run002_candidate_ledger.py:23`: `contradictory failed ledger was accepted`.
- Before that assertion, 61 PASS markers were emitted by the preceding offline C/C++ regressions and mock integrations. This is partial progress, **not** a host-suite PASS.
- CP35 baseline step and native build step were skipped because the host step failed. No native RUN002 build occurred on run 7.
- Root cause: both copy/fill status/result pairs were successful, but an outcome labelled `FAILED` was allowed with `elapsed_us=0`.
- Correction: the candidate text validator now rejects a successful pair with zero elapsed time, independently of the final outcome label. A new negative fixture covers that contradiction.
- Next: rerun the serial host+native workflow on the corrected commit. Do not count run 7 as accepted qualification.

## CP36 host test run 8 — ABI layout failure and correction

- Run: [50690217203](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50690217203), source SHA `0b1c903d9bca6a73f12e0b50530ed2c91c374788`.
- Result: CP36 host step failed with exit code 1. The preceding offline C/C++ regressions completed and the candidate ledger validator passed: 13/13 known negatives, 20 further contradictions rejected, 20/20 synthetic positive consistency controls, QEMU `NOT_RUN`.
- Failure: `tests/run002_platform_evidence.cpp` caught incorrect ABI assumptions. The v1 `phase` field is at offset 24 (not 16). The v2 payload fields total 108 bytes, but 8-byte structure alignment made `sizeof(n150_platform_status_v2)` equal 112. The old assertion had incorrectly required 108.
- Correction: preserve v1 at exactly 64 bytes; set v1 `phase` offset 24; explicitly add `reserved2` at v2 offset 108 so the 112-byte layout has no implicit tail padding. V2 validates both reserved words as zero. Compile-time assertions and host tests now check the full layout.
- Native RUN002 targets were not built on run 8 because the host step failed. No Live/QEMU/physical execution occurred.
- Next: run the serial host + native workflow against the corrected ABI commit; if host passes, inspect stage-source and native Jam results.

## CP36 host test run 9 — compile integration defects and correction

- Run: [50690434633](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50690434633), source SHA `778bc52a7c15d792c66bb4fcfa9508bd19df576f`.
- Result: CP36 host qualification failed with exit code 1. The v1/v2 ABI static assertions passed on this run. The ledger validator also passed all 13 CP35 negative examples, 20 further contradictory examples and 20/20 synthetic positive consistency controls; historical QEMU remains `NOT_RUN`.
- Compile failures in the new `coverageMatrix()` integration fixture: missing include for `decodeN150DmarV2`; local `bytes[136]` shadowed the 64 MiB fixture range constant; status enum conditional required explicit `int32_t` conversion. The native source also referenced `B_ERROR`, which is not declared in the pinned RenkuOS headers.
- Corrections: include `N150DmarProfile.h`; rename the local ACPI buffer to `dmarBytes`; cast both status alternatives to `int32_t`; use the already-supported `B_BAD_DATA` as the generic read/diagnostic error status.
- Baseline replay and native RUN002 build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: rerun on the corrected source commit. Any additional compiler or test failures must be recorded and fixed without weakening admission or DMA safety.

## CP36 host test run 10 — DMAR fixture capacity correction

- Run: [50690669874](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50690669874), source SHA `563e393765666315c4289bfc0c29f5fa8d5bb59d`.
- Result: CP36 host qualification failed with exit code 134 in the new `coverageMatrix()` integration fixture. Earlier steps had passed: v1/v2 layout compile assertions, ledger checks, VT-d synthetic transitions (233/233), and the existing four-level VT-d checks.
- Exact failure: the fixture requested a 136-byte DMAR snapshot while the mock ACPI provider intentionally requires the caller's capacity to be at least `RENKU_N150_DMAR_CAPACITY` (4096). This was a fixture-contract violation, not a DMAR decoder failure.
- Correction: allocate the 4096-byte bounded snapshot buffer, then independently assert that the provider reports the actual 136-byte descriptor length before decoding. No parser bound or production capacity was relaxed.
- Baseline replay and native build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: rerun on the corrected fixture commit and continue through all subsequent host checks.

## CP36 host test run 11 — provider diagnostics validation

- Run: [50690849613](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50690849613), source SHA `644c89dd56df683db3a27b76c2727b70c2f02904`.
- Result: CP36 host qualification failed with exit code 1. The previous abort from the mock DMAR snapshot capacity was fixed; the fixture now requests 4096 bytes and checks the actual 136-byte descriptor length.
- Host checks before the final integration fixture: candidate ledger checks passed; VT-d synthetic transitions passed 233/233; the four-level VT-d/parser tests passed. New provider cases 1–16 and 19–21 passed. Provider cases 17 (route lost) and 18 (root page reported VM-owned) failed the v2 snapshot validation assertion.
- The previous assertion did not print the snapshot fields, so the exact inconsistent field is not yet established. A diagnostic-only fixture change now prints v2 enum/status fields for those cases (no physical addresses, IOVAs or page-table data) so the next run can identify the mismatch.
- CP35 baseline and native RUN002 build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: use the printed v2 fields to correct the provider/validator contract and rerun the serial host suite.

## CP36 host test run 12 — v2 snapshot valid; provider fixture mismatch

- Run: [50691112986](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50691112986), source SHA `e2b46425a5160353fd28f04a7b3abc2f49b528b3`.
- Result: CP36 host qualification failed with exit code 1. The v2 snapshot-validation assertion itself no longer aborted; the diagnostic branch returned valid v2 records for provider cases 17/18, but a later expected-result predicate failed.
- Cases 17 and 18 are route lost after predecessor mapping and VM ownership of the prior root. Both cases must remain fail-closed; route loss may legitimately retain the owner lease and return `CleanupPending` instead of a clean `Stale`.
- A follow-up fixture update distinguishes route-loss retained cleanup from normal successful cleanup, prints the actual/expected failure code and stage plus each independent predicate, and flushes before the child process exits. No physical addresses, IOVAs or page-table data are printed.
- CP35 baseline and native RUN002 build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: use the per-predicate output to set the exact expected outcome for each case, then rerun the serial qualification.

## CP36 host test run 13 — early policy-stage VM refusal identified

- Run: [50691371258](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50691371258), source SHA `e9c3a2ec04944cbb04d65af83ec3cc6d980228c3`.
- Result: CP36 host qualification failed. Prior predecessor refusal fixtures 0–8 and 11 passed. The VM-owned fixture (index 10) reported first failure `TABLE_VM_OWNED` but at `acquire_policy`, not `prior_reservation`. That is consistent with the production order: `buildPolicy()` rejects the EFI/VM-owned range before the code reaches `N150_PRIOR` or selects an AW. The test incorrectly expected a later-stage root reservation check.
- Route-lost fixture (index 9) returned false before its per-fixture line was flushed; the debug print was still lost through child `_exit`. The current correction flushes the invalid-v2 and per-fixture diagnostic lines and prints actual phase, formatKnown and selectedAw fields.
- Correction: model the VM-owned case as an early fail-closed `acquire_policy` refusal, with no selected AW and the prior-tree phase not reached. Route-lost's actual cleanup state is still being established; no clean teardown is assumed from the earlier output.
- CP35 baseline/native build did not execute because host qualification failed. No Live/QEMU/physical execution occurred.

## CP36 host test run 14 — pre-publication VT-d quarantine clarified

- Run: [50691593137](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50691593137), source SHA `ffee0ed09edc31c337df825bd6f37c0d2853f4f8`.
- Result: CP36 host qualification failed only in the provider fixtures 17/18; ABI and ledger regressions were already passing.
- Route-lost (fixture 17) v2 diagnostics were valid in layout but rejected by the old cross-field rule: `failure=TABLE_ROUTE_LOST`, `stage=prior_table_read`, `native_status=-6`, `cleanup_status=-1`, `dma_transition=QUARANTINED`, `gpu_submission=NONE`, `verification=NOT_RUN`, `outcome=NOT_RUN`. This is a fail-closed VT-d/predecessor quarantine before any GPU submission. The candidate must remain NOT_RUN; the separate DMA state accurately says quarantined.
- VM-owned prior range (fixture 18) is correctly rejected earlier by `acquire_policy` during policy page scanning, before `N150_PRIOR` and before AW selection. It must not be reported as a later root-reservation failure.
- Correction: v2 now permits DMA quarantine with GPU submission NONE and candidate NOT_RUN. If a GPU command was published/uncertain, candidate outcome must still be QUARANTINED. Added ABI test for early VT-d quarantine and route-loss fixture expectation.
- CP35 pack: a single-layer `tar.xz` archive was built from the immutable extracted CP35 review inputs; SHA-256 `04f66b3d87c3cb00227cf3d409194ead62785e4405c945abed6888c86c30cf61`; manifest 221 entries, review assets 5. CI is updated to verify checksum, extract, and run full replay against the pinned CP35 git object tree.
- Next: execute the next serial runner to qualify the v2 transition, all provider cases, CP35 replay, and native RUN002 build. No Live/QEMU/physical execution.

## CP36 host test run 15 — quarantine test expectation correction

- Run: [50692637388](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50692637388), source SHA `980d09240844b99b7b91a9b3ce9febaee9688900`.
- Result: CP36 host qualification failed at `tests/run002_platform_evidence.cpp:95`. The previous C/C++ regressions and strict candidate-ledger validator had passed: 13/13 known negatives, 20 further contradictions rejected, 20/20 synthetic positive consistency controls, QEMU `NOT_RUN`.
- The failing assertion still expected `DMA_QUARANTINED + GPU_NONE + outcome=BLOCKED` to be invalid. That is not valid as a universal rule: a candidate may be blocked before GPU publication while the separate VT-d owner remains quarantined.
- Correction: accept the pre-publication case when `gpuSubmission=NONE` and verification is not complete; reject the same blocked outcome once GPU publication exists. The early VT-d `NOT_RUN` quarantine case is also retained.
- CP35 baseline replay and native build were skipped because the host step failed first. No Live/QEMU/physical execution occurred.
- Next: rerun on this ABI test correction. If host qualification passes, the same serial runner will verify the CP35 archive checksum, replay the 221-blob baseline and continue to native RUN002 build.

## CP36 host test run 16 — route-loss retention confirmed

- Run: [50692918943](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50692918943), source SHA `cb53cd69c299018c485bde84e60e8c49f757a41f`.
- Result: CP36 host qualification failed only in the route-lost provider fixture (index 9). The ABI v2 cross-field test now accepted pre-publication DMA quarantine correctly. Candidate-ledger tests and earlier VT-d transitions passed; predecessor refusal fixtures 0–8 and 10–11 passed; provider cases 1–16 and 18–21 passed.
- Actual route-lost state:
  - first failure `TABLE_ROUTE_LOST` at `prior_table_read`;
  - result `CLEANUP_PENDING`, native first status `-6`, cleanup status `-1`;
  - lease/display/power remain held;
  - old predecessor page mapping is released (`old_views=0`);
  - three VT-d MMIO register views remain retained (`register_views=3`) under quarantine;
  - no GPU command, no data pages and no second-level tables are published.
- The production state is fail-closed; the test incorrectly required `register_views=0`. Correct expectation is three retained register views until safe recovery is proven. This is not a successful cleanup.
- CP35 replay and native build did not execute because host qualification failed first. No Live/QEMU/physical execution occurred.
- Next: update the one fixture predicate and rerun. If host qualification passes, execute CP35 baseline replay from the committed, checksum-verified review kit, then native RUN002 build.


## CP36 host test run 18 — second predecessor fixture was malformed

- Run: [50735117146](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50735117146), source SHA `bcbdf77a067b88e518e75250ac0898edf9b77d1e`.
- Result: host qualification failed with exit code 134 at `tests/run002_vtd_predecessor.cpp:56`, the shared typed-refusal assertion. The zero-root input correction was reached; the separate `hostBits=38` check remains intact.
- Diagnosis: the following test labelled “unaligned child page” supplied `(base+1)|1`. Bit 0 is the permitted present flag; after masking flags the address resolves to `base`, already retained as the root. The fixture therefore does not represent an unaligned child; parser logic classifies it as a cycle/alias.
- Test-only correction: exercise `InvalidPage` by passing raw root `base+1`. The parser rejects the unaligned raw page before any page-reader call. No parser validation is weakened or changed.
- All preceding host suites and provider fixtures completed before the predecessor executable aborted. CP35 replay and native RUN002 build were skipped by the workflow's fail-fast sequencing. No sanitizer error was reported before this assertion; this is not a full sanitizer qualification pass.
- The fix to the first invalid-root input is commit `bcbdf77a067b88e518e75250ac0898edf9b77d1e`, parent `ac3748c6f7f0a1329215fb4f2ff15a27d0c6b01f`. This follow-up commit separately repairs the invalid-page fixture and records run 18. No Live/QEMU/physical test was run.


## CP36 host qualification and CP35 replay path — run 19

- Run: [50735392014](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50735392014), source SHA `4c85fe5741e79e71fb34a8ba1a23d2b24b29dd97`.
- **Host qualification: PASS.** The complete `bash experiments/run002/run-host-tests.sh` step exited 0. This includes the negative/positive candidate-ledger checks, provider fixtures, typed VT-d predecessor refusal matrix, ABI v1/v2 checks, native reservation tests and the script's UBSan-enabled C++ test builds. The previously failing zero-root and invalid-page fixtures passed.
- CP35 archive sidecar verification: PASS; `sha256sum -c` reported `cp35-replay-inputs.tar.xz: OK` (archive SHA-256 `04f66b3d87c3cb00227cf3d409194ead62785e4405c945abed6888c86c30cf61`).
- **CP35 replay: NOT EXECUTED.** The replay script exited 2 before validating the 221-entry manifest because the workflow set `CP35_REFERENCE_KIT` to the extraction parent, while the archive's expected `reference-kit/` directory is nested below it. The failure text was `CP35 replay assets NOT_FOUND`; it is not a baseline failure or a PASS.
- Native RUN002 build was skipped because the CP35 step failed. No native build evidence was generated by run 19.
- Workflow correction: detect whether the extracted evidence directory is directly under the temporary directory or under `reference-kit/`, verify the required manifest and patch paths, capture the replay command's pipeline exit code explicitly, and save both the replay log and PASS/FAIL status in the run artifact. The host status printf is also corrected to emit an actual newline.
- This workflow/log correction is committed separately from test code. No Live/QEMU/physical run occurred; R17 hardware acceptance remains FAILED.


## CP36 host qualification / CP35 replay run 20 — replay harness variable escaping defect

- Run: [50735664324](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50735664324), source SHA `dedbc4b06d3370f80cf0420732402f6d88f7990c`.
- CP36 complete host qualification: PASS; the workflow's host step concluded SUCCESS. All prior checks, including candidate ledger, provider fixtures, VT-d predecessor negative matrix and ABI checks, ran successfully.
- CP35 archive checksum: PASS; the sidecar check reported `cp35-replay-inputs.tar.xz: OK`, SHA-256 `04f66b3d87c3cb00227cf3d409194ead62785e4405c945abed6888c86c30cf61`.
- CP35 replay itself: FAIL before baseline execution, exit code 2. Run #20 proved the extracted manifest and first patch were present, but `replay-cp35.sh` still printed `CP35 replay assets NOT_FOUND`.
- Exact root cause from source inspection: three shell expansions were escaped as literals (`\${CP35_REFERENCE_KIT:-}`, `\${CXX:-g++}`, and `\${src:-.}`). In particular, the first one caused the script to ignore the correctly exported environment variable and test a literal string as the kit root.
- Correction: remove only the unintended backslashes before the three dollar expansions. No manifest entry, baseline blob, expected output, source parser, or test was modified.
- Native RUN002 build was skipped because replay failed before baseline verification. No CP35 PASS and no native build PASS are claimed. No Live/QEMU/physical test occurred; R17 hardware acceptance remains FAILED.


### CP36 native Jam grist resolution — published WIP checkpoint

The pinned RenkuOS source commit is `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. Its `build/jam/KernelRules` defines `KernelAddon` using the target argument unchanged; the pinned in-tree `src/add-ons/kernel/drivers/pty/Jamfile` declares the standard driver as `KernelAddon <driver>pty`. CP36 declares the report driver in the same form: `KernelAddon <driver>n150_run002`. The previous CI request used the ungristed spelling `n150_run002`, which did not identify that declared target.

The native workflow now first performs a Jam dry-run against the quoted gristed target `"<driver>n150_run002"`, records the planned action/output in `n150_run002-jam-target-dryrun.log`, and requires the plan to reference `Run002ReportDriver.cpp` and `n150_run002`. The actual eight-target Jam invocation requests the same gristed target. This changes neither the driver declaration nor the expected artifact list.

A strict output verifier now requires exactly one output per expected basename, ELF64 and x86-64 headers, required global symbols, versioned module-ID strings, and explicit shared-library dependencies for the accelerants/report utility. It records each discovered build-tree path plus file, ELF-header, symbol and dynamic-dependency reports in the uploaded artifact. This checkpoint is an implementation change only; native CI must still prove Jam resolution, output production and all checks. CP36 remains WIP until that evidence is published.


### CP36 Run #22 — Jam grist graph confirmed; dry-run capture corrected

Run #22 (`50748236108`, source `d22e2f77bf598dccd0cf449eb410c21149da9937`) reconfirmed CP36 host qualification PASS and CP35 baseline replay PASS. The Jam dry-run did **not** report an unknown target. It resolved `<driver>n150_run002`, compiled the planned `Run002ReportDriver.cpp` source and resolved the link destination to `objects/haiku/x86_64/release/add-ons/kernel/generic/n150_offscreen_review/n150_run002`. This directly confirms the grist-qualified driver target and its output path.

The run then stopped because the dry-run attempted to write its log to `../out` from inside the cross-compiler container. The host runner's `out/` directory is outside the container bind mount, so that path did not exist in the container. Jam's dry-run printed the planned command graph, but the shell stopped before the actual Jam build; therefore this run is **not** a native build PASS and produced no accepted native target files. Its partial artifact `renku-n150-22` (ID `17414928073`, 47,346 bytes; uploaded ZIP SHA-256 `33a24e1008bc2e98e116770a615346d55795adefd01a59e72155ad5a15237f1e`) is diagnostic only.

The workflow now captures the dry-run log in the mounted `generated/` directory, verifies the exact planned `n150_run002` output path, enables pipeline failure propagation inside the container, then copies the log to the artifact output after the container exits. The actual eight-target Jam invocation remains unchanged apart from requesting the gristed driver target.

## CP36 native build qualification ACCEPTED · 21.12.2026

Run #23 (GitHub Actions run ID 50748847915) on built source SHA 576ef2a35ce68816ff070a0e1133ae05247698a8 completed SUCCESS. CP36 host qualification and CP35 baseline replay both passed; the native x86_64 stage built all eight requested targets. The Jam grist issue is resolved by requesting <driver>n150_run002; the actual driver ELF exists at generated/objects/haiku/x86_64/release/add-ons/kernel/generic/n150_offscreen_review/n150_run002.

Independent artifact audit passed: renku-n150-23 (ID 17416300727, 483655 bytes), ZIP SHA-256 30b71c8744990e0765c5e7ed9dcca7d9ba344efd61ee5ace25e4d1e45c0816c0. All 69 internal SHA256SUMS entries verified. Eight outputs are ELF64 x86-64; the actual RUN002 driver exports all six required driver symbols and the misc/n150_run002 device name. Versioned module IDs and all required runtime dependencies were verified. Full per-file hashes, paths, ABI results and run metadata: [CP36-NATIVE-RUN23.md](experiments/run002/evidence/CP36-NATIVE-RUN23.md).

**Scope boundary:** this accepts the CP36 source/host/replay/native-build/artifact qualification only. RUN002 hardware qualification remains OPEN. The physical R17 hardware acceptance FAILED remains unchanged. No Live ISO, QEMU, physical laptop, installation, firmware or GPU test was run. RC2, installed RenkuOS and main remain untouched.


## CP36 Run #24 — актуальная build qualification · 21.12.2026

GitHub Actions Run #24 / ID 50750119798 завершился SUCCESS на built source SHA `cfa9d6262ca5071b6479d209fc1af61c6925da2e`. CP36 host exit 0, CP35 replay exit 0/PASS, native build PASS, 8/8 ELF64 x86-64. Artifact `renku-n150-24`, ID 17415249807, 483803 bytes, ZIP SHA256 `5eebbb8b80e9e412b4afe69cc3fba49cc92d4d9110c3f96ef483dee87f2be526`; внутренние SHA256SUMS 69/69 PASS. Run #23 на SHA `576ef2a35ce68816ff070a0e1133ae05247698a8` был первой полной успешной сборкой; Run #24 повторил полную квалификацию на финальном SHA. Подробное доказательство: [CP36-NATIVE-RUN24.md](experiments/run002/evidence/CP36-NATIVE-RUN24.md).


## CP37-D / 22.12.2026 · Patch 01 source integration checkpoint

Patch 01 is the current integrated source block on top of `a6153d7e043641256c994bb825f0cc86fbd898d2`. Patch 02 (probe/regression tests) and Patch 03 (diagnostic ABI v3/CLI) remain pending until their own ordered commits. The staging correction preserves the accepted `environ` import and pinned revision fallback and writes the image-stage marker once only after the staging mutations have passed input checks. Static syntax checks were performed on the prepared overlay only; source staging was not run. No host tests/build/replay/Actions/QEMU/hardware actions were performed. Do not treat archive specialist PASS logs as current branch qualification.


## CP37-D / 22.12.2026 · Patch 02 integrated / qualification NOT RUN

Patch 01 staging/workflow/package sources and Patch 02 probe/report regression sources are now integrated. Patch 03 diagnostic ABI v3/CLI remains pending. Patch 02 tightens the guest negative-control transcript to the exact no-authority NOT_RUN state and adds missing-v1-version plus malformed transcript regressions. All new C++/Python tests remain NOT RUN; do not infer integrated PASS from independent specialist archive evidence.


## CP37-D Run #9 disposition and Stage 6 follow-up · 22.12.2026

The Team Lead accepted Run #9 Stage 0–5 as PASS. Stage 6 remains FAIL because the native build emits `haiku_loader.efi`, not a standalone `BOOTX64.EFI`; the latter exists only after ESP image construction. No package/ESP validator ran in Run #9. The next run must execute both and prove the extracted ESP loader equals the independently compiled native loader. R17 remains FAILED — DO NOT REPEAT. ISO remains unbooted; hardware review remains a separate authorization gate.


## Follow-up publication correction · 22.12.2026

The regression/documentation checkpoint `5bb637742ac6c0b3ff5322e7b5c75de306ad0130` did not contain the intended workflow blob update; remote inspection immediately detected that `n150-offline-pipeline.yml` still had the old `BOOTX64.EFI` search. That push started Run #10 (`51070783764`) against the old workflow snapshot. Run #10 is not a retest of the loader correction. A workflow-only follow-up commit now applies the loader discovery and unique diagnostic log names. The shared `n150-build` concurrency group preserves one active pipeline at a time; the next corrected run must be observed separately.


## CP37-D Run #11 result · 22.12.2026

Run #11 (`51071123841`, source `a4e0817ef0550bef93d3e82919a564c5af647969`) passed Host, CP35, source staging, native Jam/minimum-anyboot and output/RC2. Stage 6 generated/copied the ISO (`RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `e7bd6a61771d4fae30e3aa60cd1f2bf176ff3ffc610d45a3715520d6ac5dd95e`) and recorded native loader `os/generated.x86_64/objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi` (SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`). It then failed because `bfs_shell` could not resolve the generated build-time library `libroot_build.so` at `generated.x86_64/objects/linux/lib`. The HPKG and ESP validators did not execute; release artifact upload skipped. Follow-up exports the generated Linux build-library directory in `LD_LIBRARY_PATH` and corrects the ESP output redirection line. R17 remains FAILED — DO NOT REPEAT. ISO unbooted.

## CP37-D Run #12 result · 22.12.2026

Run #12 (`51074100415`, candidate `427f7e97a912fe13e8f7a3c809ac9ee4a40f6abb`) passed Host, CP35, source staging, native Jam/minimum-anyboot and native output/RC2. Stage 6 started `bfs_shell`, mounted the image and found the package, then failed while creating the host output `haiku.hpkg` through the fs_shell host-domain O_CREAT path. No HPKG verifier or ESP byte comparison ran; release artifact upload skipped. Follow-up pre-creates the empty host target with Bash so pinned fs_shell `cp` opens/truncates an existing file, copies the package bytes from the ISO, and then the script requires nonempty output. Run #12 remains Stage 6 FAIL; ISO generated but unqualified/unbooted.
## CP37-D Run #13 disposition · 22.12.2026

Run #13 (`51079692450`, SHA `580818e2f1840f0eb0ee98e2116bc58c5cea599b`) passed Stages 0–5 and failed at Stage 6 during `bfs_shell cp` to the host-side `haiku.hpkg`: `Failed to create ... No such file or directory`. The Bash pre-create workaround was present and its static host contract passed, but the fs_shell HostFSDomain still failed to open/create the target. Static HPKG and ESP validators did not run. ISO generated (`323813376` bytes, SHA-256 `4197069481b17df7e263d835c3934a960c0478914c37d1ad3313607e3b8e069e`), not uploaded or booted. Native loader hash `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`. Diagnostics artifact ID `17556992427`, size 988277, SHA-256 `a2d324976c538e48322e0c89e2deb3986598ca0b7b8bef93a088b82997bac70c`.

A source-only recovery candidate switches the fs_shell host working directory with `cd :$out` and uses a relative host target `:haiku.hpkg` in the same process. This avoids repeating the failed absolute target form. Runtime status remains unverified; no Actions run is launched from the `[skip ci]` commit.

## Latest correction · 23.12.2026

Branch head `999820764e9937489df4c21468e2a09a00286447` includes the stack patch and host tests. The next commit restores the exact known-good Stage 4 attribute quoting and includes `openProbe` in the native stack budget. The intermediate Run #21 did not qualify the patch; no valid patched native ELF or Live ISO exists yet. R17 and Run #19 are not to be repeated. Hardware acceptance remains NOT CLAIMED.

Run #24 stopped in host source-contract validation because its two command-line match regexes were over-escaped. Replacing them with exact stripped-line prefix counts; all downstream host differential/runtime checks and native stages remain unverified.

Run #25 host source contract passed. Differential probe regression passed: old stack frame 18,368 bytes; fixed frame 2,752 bytes for both BCS0 and full module variants; report v5 bytes identical across all mock scenarios; old build rejected by 4 KiB guard. Runtime CLI harness compile hit missing <cstdio> only. Re-run after test-only include correction. Native ELF/Live remain unqualified.

## Run #29 · native build PASS, native stack audit parser corrected

The pinned native Jam build and minimum-anyboot passed. The first native stack audit false-failed because it treated sign-extended negative RSP immediates as unsigned allocations. The five actual native ELF files from artifact `17598578905` were independently re-audited with signed stack-pointer tracking: probe frame 2,824 B, direct probe chain 3,080 B, openProbe frame 56 B and open-to-probe chain estimate 3,144 B; the maximum function frame in the other modules was 1,288 B, 1,288 B and 1,816 B. All are below 4 KiB. This is scoped ELF evidence and excludes imports, syscall callers and interrupt stack. Run #29 stopped before Stage 6, so there is no new Live ISO. The corrected scanner is committed separately for a clean sequential rerun.

## CP37-D Run #30 · 23.12.2026 · offline BCS0 package qualified

**OFFLINE_BCS0_PIPELINE=PASS. Hardware acceptance remains NOT CLAIMED.**

- Branch/source SHA: `7ea6c699516664233b97e42d0661efaeecce3861`.
- Pinned RenkuOS source: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- GitHub Actions: [Run #30 / 51181277334](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51181277334), all stages 0–6 PASS.
- New Live Artifact ID `17597724393`, name `RenkuOS-N150-BCS0-Live-30`; diagnostic artifact ID `17597459741`.
- ISO: `RenkuOS-N150-BCS0-Live.iso`, 323,813,376 bytes; SHA-256 `02a9e4255c8ad55e6dfc9dcbf7db58705503bde2b25709d0e3f122e97b2d3e9b`. Artifact ZIP SHA-256 `19c06fcf8bfd5eb3e66a0e55de5616167f1ed2e623aa6b2a18c5ff8c2dd628aa`.
- The downloaded ZIP was extracted independently; the ISO's calculated SHA-256 exactly matched the packaged checksum.
- Host differential regression: original `probe()` frame 18,368 B; fixed host frame 2,752 B for both full and BCS0 translation units. Old source rejected by the 4 KiB guard. Complete v5 report remained byte-identical across the 12 mock display/platform cases. Both production report CLIs completed wrapped read-only open/read/ioctl/close tests. Exactly one existing `DisplayPublisher::start_once()` path remains.
- Native ELF audit: `n150_offscreen_review` max/probe frame 2,824 B; probe direct in-module chain 3,080 B; `n150_run002` max frame 312 B and `openProbe()` frame 56 B; open-to-probe estimate 3,144 B including one indirect-call return address. Other module maxima: `n150_display_owner` 1,288 B; `n150_platform_46d4_contract` 1,288 B; `intel_extreme_n150_candidate` 1,816 B. All under the per-frame 4 KiB limit. Estimate excludes external syscall callers, kernel imports and interrupt stack; it is a scoped ELF measurement, not a proof of total kernel stack use.
- Nine ELF64 x86_64 targets verified; RC2 baseline 3/3 matched; both accelerants identical; EFI `BOOTX64.EFI` matched the compiled loader. Native loader SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`.
- ISO generation succeeded. ISO boot, QEMU/OVMF and physical GPU tests were NOT RUN. The ISO is prepared for separate owner-controlled hardware review; no physical attempt is authorised by this build result. Do not repeat R17 or Run #19.


## Run #68 — NativeCachePolicy V4 instrumentation authored · 2026-12-24

**Base HEAD:** `87f37e381d7c35be48797d8ce6791208ac68648d` (Run #67 / Actions 51447471465, SUCCESS).  
**Pinned RenkuOS:** `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.  
**Status at this checkpoint:** implementation blobs authored and structurally reviewed; not yet committed, compiled, host-tested, natively built, or hardware-tested.

### Run66 first blocker remains unresolved

Run66 physical record remains `MEMORY_POLICY_REJECTED`, `acquire_policy`, `B_NOT_ALLOWED`, cleanup 0. Prior/selected AW=2, format known. DMA transition NOT_STARTED, GPU submission NONE, verification NONE. No live MOCS/PAT/L3CC raw values were reported. The actual inner NativeCachePolicy refusal remains UNKNOWN until a V4-equipped image is tested by the Project Owner. No acceptance guard or register programming sequence has been changed.

### V4 wire and evidence model

- V1 64 bytes, V2 112 bytes, V3 128 bytes are frozen and unchanged.
- V4 is a separate read-only ioctl and module, 248 bytes (V3 snapshot + version/size + 104-byte CachePolicyDiagnostic + two reserved words). The two reserved words explicitly satisfy the embedded V3 8-byte alignment; both must be zero.
- Per branch reasons cover BAR validation, the two distinct VM-managed BAR pages, owner checks before/after each map, mapping failures/null views, epoch/view failures, separate MOCS3/PAT0/L3CC3 mismatches, inter-sample instability by register, no common PAT, selected PAT becoming unusable, and cleanup error.
- BAR+0x4000 is one mapped page containing both global MOCS and PAT; diagnostics correctly name it MOCS/PAT and do not invent separate mapping failures. BAR+0xb000 is a distinct L3CC page.
- V4 stores signed mapping/native/cleanup results, VM page states, owner state, two bounded register samples, selected PAT, flags and cleanup-first-error. It does not expose BAR physical addresses, PFNs, or arbitrary memory dumps.
- Instrumentation keeps existing acceptance logic read-only: UC mapping remains UC; MOCS3=5, PAT0=3, L3CC3=0x10 and a common PAT are still required; forcewake or cache registers are not written.
- First cache-policy cause is immutable. Cleanup status and first cleanup error are separate fields; owner loss after a previously successful policy sample still prevents unmap and retains resources.

### Production path changed

- NativeCachePolicy open/live/close now accepts private injection callbacks for deterministic VM lookup, mapping, unmapping and register reads. Target defaults call the same production VM/MMIO APIs; host test compiles the actual NativeCachePolicy.cpp rather than a rewritten model.
- Cache evidence is forwarded through NativeCopySession → DmaSession → NativeTranslatedDma → the existing retained platform owner epoch and lock. No independent user-facing diagnostic module is consulted mid-operation.
- Candidate report driver supports V4 ioctl, candidate reporter emits one machine-readable V4 line, and report/guest validators preserve older V1/V2/V3 reports.
- BCS0 and full source staging add CachePolicyEvidence.h; BCS0 and full host scripts add a strict UBSan test of NativeCachePolicy.cpp.
- Deterministic cases cover success; invalid epoch/owner/BAR; both descriptor conflicts; owner loss at each map boundary; first/second map failure and null view; MOCS/PAT0/L3 mismatch; L3 and PAT/MOCS sample instability; stable no-common-PAT; selected PAT instability; post-sample owner loss/quarantine; cleanup failure and safe retry.

### Source research additions

- WhateverGreen `17a78749cde13c9fbb4151a6b217266f8c14a478` (2026-12-06); Lilu `05001c3997eb2d7f342ebf006068702732710e37` (2026-12-05). Pinned README describes WhateverGreen as a Lilu plugin that applies macOS GPU-selection/display/backlight/firmware and compatibility patches; Lilu is a macOS kext/process/framework patching platform with a plugin API. Neither is a portable Intel GPU execution driver or proof of 2D/3D/media acceleration.
- Mesa mirror snapshot `repo.or.cz/mesa.git@874418e5f76675444b6d3c9ef3fce68019c8a9fb`, commit record timestamp 2026-12-23. This is recorded as a mirror snapshot, not an asserted direct official GitLab API response.
- Intel media-driver remains pinned at `23f86d14d063add894e1dba98519823424071533`; libva `ef55beca983c7a6b0fa43ca6ae45a5a8e27a5a42`; gmmlib `9bb7b2c24ce5b1fce3c92c6f8de7e8cf8d8ae9a1`.
- Pinned media-driver explicitly registers PCI 0x46D4 as ADL-N. ADL-N uses TGL-LP-derived interface factories and its own SKU/WA init. Its sysinfo initialization expects KMD to supply EU counts and enabled VDBox/VEBox counts; current RenkuOS has no media engine query contract. No codec is hardware-qualified.

### Local environment and tests

- R3 package extraction and all SHA256 manifest entries passed.
- Full local Git checkout attempt failed because the execution environment could not resolve/reach GitHub. R3 is a selected-source evidence package, not a complete checkout; therefore no local C++ suite is claimed.
- Strict host scripts use g++ C++17, -Wall/-Wextra/-Werror and UBSan. New test is registered in the BCS0 and full host scripts but has not yet been executed.
- No GitHub Actions Run68, target build, ISO generation or hardware test has run at this checkpoint.

### Next action

Publish this source/test/staging/diagnostic change as one meaningful commit, then allow one serialized Actions workflow to run. Inspect exact job logs and fix compile/test failures before considering a new ISO candidate. Even if offline qualification passes, the V4 root cause is not known until the Project Owner runs the V4-enabled diagnostic image and returns its report. No hardware run is authorized by this agent.


## Event 0008 — Run68 Actions first attempt failed on header include · 2026-12-24

- Run68 commit: 2dea7078cb1f79f7b8a418363d43f1de9f38404f. Actions run #68 ID 51571306092, source SHA matched.
- Job offline-bcs0 ID 159390429806 failed at Stage 1 / CP37-D BCS0 host qualification. Stage 0 repo integrity and pinned RenkuOS checkout/verification passed.
- Exactly 19 BCS0 host fixtures passed before compilation stopped: layout, run002_copy, run002_packet, run002_ring, run002_dmar, run002_dmar_provider, run002_vtd_slt, run002_engine_topology, run002_linear_surface, run002_present_window, run002_probe, run002_probe_dmar, run002_dma_admit, run002_csb, run002_display_fence, run002_ggtt, run002_scanout_ggtt, run002_rotation, run002_timer.
- First failure: experiments/run002/DmaSession.h:5 includes CachePolicyEvidence.h, but the header lives under experiments/run002/kernel/. Existing IdentityDmaOwner test translation units include DmaSession.h from experiments/run002 and therefore cannot resolve the new relative path. The same include failed in both the tests and driver build translation units.
- Small correction authored: DmaSession.h now includes kernel/CachePolicyEvidence.h. No cache gate, register policy, or runtime acceptance condition changed.
- The new NativeCachePolicy open/live host test had not been reached yet. No Stage 2–6, native build, ISO or physical test ran.
- Artifact CP37D-BCS0-offline-evidence-68: ID 17762191114, 2446 bytes, SHA-256 3ced9de74ba0d88b7e5f816ec35f3edfce24581debd9ca3ad74e204eb726eff7.
- Next: publish the include-path fix and rerun only failed job 159390429806 in Run68. Do not start a parallel workflow or claim Stage 1 pass yet.


## Event 0009 — Run69 strict-compiler fixture correction · 2026-12-24

- Follow-up commit c1adb019f4ba6ea8825414f6212165d576a5a3a8 fixed Event0008 include path. New workflow Run #69 / ID 51571897777 executed this SHA.
- Stage0 integrity and pinned RenkuOS checkout passed. Stage1 ran the same 19 baseline BCS0 fixtures successfully, then strict g++ compilation stopped at tests/run002_native_cache_policy.cpp:130 with -Werror=unused-but-set-variable in the OWNER_CALLBACK_MISSING fixture. The unused local NativeCachePolicy object was created but the fixture intentionally uses a separate noOwner object.
- Test-only correction authored: remove the unused local variable. Owner-missing assertion remains unchanged; no production driver logic or warning flags changed.
- Run69 job offline-bcs0 ID 159392370940 failed at Stage1, before the new NativeCachePolicy executable could run. No Stage2–6, native build or ISO ran.
- Evidence artifact ID 17762457821, 2894 bytes, SHA-256 ba9c0b4cad88d2552b918ec201eaef33a95ab4b9ebbb493a6513f67a8f3e05b5.
- Correction will be committed and receive a new serial pipeline run; we will not rerun an old job against a stale source SHA.


## Run #71 source checkpoint — 2026-12-24

- Authorized branch: `fix/intel-extreme-n150`.
- Source commit: `cfe26aa5dce9af8c4e41cbbba75ca306a45db5f3`.
- Parent: `0db55d8ea9047e80fc50b586f987ceb55bed3b49`.
- Workflow: Run #71 / ID `51612128670`, triggered by this exact source commit. At this journal timestamp its status was `queued`; no conclusion was available.
- Run #70 / ID `51572380256` remains failed at Stage 1. Its exact first compiler error was `Platform46d4.cpp:472: n150_platform_status_v3 has no member named reserved2`. Stages 2–6 did not run; Run #70 produced no native build or ISO.
- The source checkpoint changes 28 files. It removes the invalid V3 `reserved2` write while preserving the 64/112/128-byte V1/V2/V3 ABI; adds and registers the read-only V4 provider; connects the cache-policy callback with explicit owner-epoch forwarding; pairs V4 provider acquisition and release; requires V3 and V4 from the new candidate CLI; tightens the guest report verifier; and stages the new headers/tests.
- Added/expanded fixtures execute the production `NativeCachePolicy.cpp`, the `DmaSession` callback factory, V4 owner-state accumulation, provider acquire/callback/release, V4 snapshot validation, CLI exit behavior and source-staging contracts. Strict flags and UBSan settings were retained.
- Local tests have **not** been run in this execution environment. No local repository checkout was present; a direct clone attempt failed because the container could not resolve `github.com`. This is not recorded as a test pass. Run #71 is the active runner qualification.
- No native Jam build, minimum-anyboot, HPKG, EFI/ESP, ISO, physical test or hardware acceleration result is claimed at this checkpoint.
- RC2 was not modified. The Project Owner retains all physical CHUWI testing authority.
- Current blocker: Run #71 results are pending. The Run #66 inner cache-policy refusal remains unproven until an Owner-controlled V4 report is obtained from a qualified image.


## Run #71 failure and Run #72 correction — 2026-12-24

- Run #71 / Actions ID `51612128670`, source SHA `cfe26aa5dce9af8c4e41cbbba75ca306a45db5f3`: Stage 0 repository integrity passed; pinned RenkuOS checkout and verification passed. Stage 1 failed in `tests/run002_native_cache_policy.cpp:124`; Stages 2–6 were skipped.
- Exact assertion: `!(m.last.validFlags&CACHE_VALID_SAMPLE0)`. The fixture had already called production `NativeCachePolicy::privatePat()`, which executes `live()` and correctly publishes SAMPLE0/SAMPLE1. The test incorrectly expected those flags to remain unset after the live sample. This was a fixture-order defect, not evidence that the production implementation cleared or fabricated samples.
- The runner log shows the preceding BCS0 host fixtures passed, and the native cache-policy production test compiled and executed before aborting with exit code 134. The later new V4 handoff/provider fixtures were not reached in Run #71.
- Run71 evidence artifact: ID `17779295636`; uploaded ZIP SHA-256 `5e695f67666d87b040d3627e8a60a5488e1fb7c6fdc8211803acd6b5f4d74126`.
- Correction: move the OPEN_COMPLETE/no-sample assertions to immediately after `open()`; then call `privatePat()` and explicitly require SAMPLE0, SAMPLE1, SAMPLE_STABILITY and SELECTED_PAT. Production predicates and warning flags were not weakened.
- Corrective source commit: `e882a8f368b268d517081e0d70c9afd3754fd8e9`, parent `e4524222f74aa64e3af58b0ecc8ed7da4e49e411`.
- Run #72 / Actions ID `51612717014` was created from that exact source SHA and is `in_progress` at this checkpoint.
- No Stage 2–6, native Jam build, minimum-anyboot, HPKG, EFI/ESP, ISO or physical test is claimed from Run #71.
- V4 integration host fixtures remain unconfirmed until Run #72 reaches them. Run #66 hardware root cause remains unresolved; physical testing remains Owner-controlled.



## Run #72 failure and Run #73 evidence-order correction — 2026-12-24

- Run #72 / Actions ID `51612717014`, source SHA `e882a8f368b268d517081e0d70c9afd3754fd8e9`: Stage 0 and pinned RenkuOS verification passed; Stage 1 failed in `tests/run002_native_cache_policy.cpp:120`; Stages 2–6 were skipped.
- Exact failing condition was the test expecting SAMPLE0 to remain unset immediately after successful `NativeCachePolicy::open()`. Source inspection established that `open()` itself calls `live(epoch)` before setting `CACHE_VALID_OPEN_COMPLETE`. Therefore the two bounded samples, sample-stability flag and selected PAT must already be present when OPEN_COMPLETE is published.
- Run72 artifact ID `17777904883`; uploaded ZIP SHA-256 `0a7a00bb207187f091fae750edd3fdd6542530b9a271484f32ceff067dc1c277`.
- Correction: `validCachePolicyDiagnostic()` now requires EPOCH, OWNER_CHECK, BAR, both VM slots, both mappings and views, SAMPLE0, SAMPLE1, SAMPLE_STABILITY and SELECTED_PAT before accepting OPEN_COMPLETE. The production-path test now expects those evidence flags immediately after open and before the subsequent explicit `privatePat()` read.
- Source commit: `22fbe49a12a0a54eef2c5bd846f17345c75be6c3`, parent `ab796808d0bff1a57ea649b5267980ce7f8825a9`.
- Run #73 / Actions ID `51613399063` was created from this exact source SHA and is `in_progress` at this journal timestamp.
- The V4 handoff/provider fixtures still have not been reached by a successful Stage 1. No native build, ISO or physical test is claimed.



## Current execution overlay — Runs #85–#87 · 2026-12-25

- Current exact branch HEAD: aa18dda0dae8e80d64f9237e5a61e106eafa20ee, parent d54bb2bd286db9fa3be76112d38f8d82aa2698fd.
- Run #87 / Actions 51675314702 uses that exact SHA. Stage0 PASS; pinned source checkout IN_PROGRESS at last check; Stage1–6 pending.
- Run #85 / Actions 51674361676: FAIL Stage1 compile at tests/run002_native_mmio.cpp:181, unused l3Regs; Stage2–6 skipped. Artifact 17803977431; ZIP SHA-256 cbd63365df22d45dcd0f2464f14561ba134d87bf90f803cbd30a23d8ef1bb5d2.
- Run #86 / Actions 51674721371: FAIL Stage1 inside the Linux-only VT-d integration flow mock. Cache-policy production tests, native MMIO, handoff and V4 provider tests passed. flow.cpp incorrectly prohibited display snapshot allocation while active VT-d root was installed; this is being repaired without allowing active DMA payload or SLPT allocation. Artifact 17804502348; ZIP SHA-256 5c684c7581f8ceb88ca6dca1304a5fff44cdaf82725da5e36b99b42b08bb4871.
- Run #87 changes only tests/run002-vtd-native/flow.cpp to distinguish the temporary display snapshot area from DMA/SLPT allocations and verify that the snapshot is released. No result yet.
- Run #84 Owner blocker remains open. No DMA transition, GPU submission, retirement, data verification or physical acceptance is claimed.


## Run #90 live state — 2026-12-25

- Exact source SHA: `7705ae5edef52e1c8caeb76910c62c01b8a7d5bd`; branch `fix/intel-extreme-n150`.
- Actions Run #90: `51676769046`; job `159742119425`.
- Stage0 repository integrity PASS.
- Pinned RenkuOS checkout and SHA verification PASS.
- Stage1 CP37-D BCS0 host qualification PASS.
- Stage2 CP35 immutable baseline replay PASS.
- Stage3 BCS0 source/image staging PASS.
- Stage4 native Jam targets/minimum-anyboot IN_PROGRESS at last check.
- Stage5 native inventory/RC2 PENDING; Stage6 HPKG/EFI/ESP/ISO PENDING.
- Run87 failure was LostPark provider case 4 after the display-snapshot fixture correction. Run88 failed test compilation due use of a Fixture member before type declaration. Run89 failed the static contract's literal substring expectation. Exact causes and artifacts are in RUN-LOG.md.
- Run84 Owner physical blocker remains OPEN; no DMA or GPU submission was performed.
