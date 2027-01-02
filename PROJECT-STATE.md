## 2027-01-02 · RUN002 / CP37-D · TL18 · исправления после физической №165

Исправлены подтверждённые дефекты диагностики START, сохранения evidence, обычного подсчёта VFR кадров и GL stale output. Нативная сборка/новый Live ещё не подтверждены. Физический START/BIND и GPU desktop/3D/media остаются открыты; RC2 и поворот сохранены. [Отчёт](experiments/run002/evidence/TL18-PHYSICAL165/DOT-FIRST-REFUSAL-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · физическая проверка №165

Физическая приёмка №165 — первая аппаратная активация не прошла; вывод RAM/CPU и возврат после отказа наблюдались. Ни оконное 2D, ни Iris, ни аппаратное декодирование не подтверждены этим тестом; предыдущие off-screen №114/115 остаются. RC2/поворот сохранены. [Отчёт](experiments/run002/evidence/TL18-PHYSICAL165/DOT-OWNER165-RU.md).

## 2027-01-02 · RUN002 / CP37-D · TL18 · объединённый Live №165

№165 впервые полный RAM Live профиль прошёл обе QEMU проверки и независимую статическую проверку точного образа. Кандидат для независимой приёмки, не физически квалифицированная версия. RC2/поворот сохранены; реальные desktop activation/return, многокадровый Iris, hardware video и совместная работа остаются открыты.

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление статической проверки №164

№164 скомпилировала исправленный RAM app_server; статический verifier не учитывал оптимизацию GCC, исправлено и проверено на точном ELF. ISO ещё не собран, физическая квалификация не начата. RC2/поворот и все аппаратные проверки без изменений.

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление RAM Live №163

№163 успешно прошла packaging, pinned cmp и первую QEMU negative boot; второй guest остановился до окна. Исправлена и протестирована совместимость RAM app_server с обычным framebuffer. Образ №163 не принят. Нативное аппаратное ускорение и физическая квалификация всё ещё открыты; RC2 сохранён.

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление RAM Live №162

№162 впервые создала полный RAM Live до проверки private VA; ошибку статического классификатора исправили на точном нативном ELF и добавили stock cmp. Образ №162 не принят и не опубликован. Физические аппаратные направления остаются открыты, RC2 сохранён.

## 2027-01-02 · RUN002 / CP37-D · TL18 · исправление RAM Live №161

Нативный RAM комплект №161 прошёл компиляцию и независимые проверки; Live №161 не дошёл до упаковки из-за несовместимого тестового профиля, локально исправлено. Реальные desktop/return, Iris, обычное видео, AV1, совместная работа и звук не подтверждены. RC2 сохранён.

## 2027-01-02 · RUN002 / CP37-D · TL18 · подключение единого RAM Live профиля

Согласованные RAM-стадии и пакет/boot/ELF проверки подключены в отдельный opt-in Live профиль. Local source stage verified 36/5; полный service и точный ISO должны пройти CI. Не заявляется аппаратный успех: остаются desktop/return, Iris, обычное видео, AV1, совместная работа и звук. RC2 без изменений.

## 2027-01-02 · RUN002 / CP37-D · TL18 · выбор RAM комплекта при упаковке

Следующий блок RAM Live: packager/verify поддерживает согласованную пару и новый профиль, новый app_server контроль подтверждён статическими ссылками на настоящем №160. Полный Live не выпущен, аппаратные цели открыты. RC2/поворот не менялись.

## 2027-01-02 · RUN002 / CP37-D · TL18 · №160 нативный комплект управления RAM

№160 принят по составу и проверен независимо Дотом. Нативно скомпонован полный комплект RAM управления, ещё не упакован в функциональный Live, не установлен/не запускался. Нужны панель/аппаратное выполнение Iris, 2D окна, VCS и AVP, обычные видео, совместное исполнение, звук. RC2/поворот сохранены; 7f55000 отдельная более новая host-квалифицированная правка.

## 2027-01-02 · RUN002 / CP37-D · TL18 · RAM · восстановление ярлыка

Устранён конкретный отказ подготовки ярлыка в новом RAM-профиле: неполная пара и повтор, коллизии, готовность независимо от пассивного отчёта. На host PASS, цель рабочего стола и видео ещё открыта; новая правка не относится к уже запущенной №160 и не подтверждена на физическом GPU. RC2 без изменения.

## 2027-01-02 · RUN002 / CP37-D · TL18 · LEAD159 · восстановление host-стенда

Независимая приёмка №156 подтверждена; №158 остаётся последним успешным комплектом №16. Исправлен host-only отказ №159, подтверждены 79 RAM-suite сценариев, возврат и stage. Нет новой физической проверки или готового ISO. Открыты фактический рабочий стол/возврат, BCS0 окна, Iris №6–7 и №36–39, обычное видео, AV1, одновременная GPU-композиция/декодирование и звук. RC2 и поворот сохранены.

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · от копии AVC до подготовки bitmap и Sync

Минутный разбор частного AVC сопоставляет кадры с окнами по содержимому. Доступны p50/p95/p99 и максимумы для трёх отрезков на одних часах. На модели 3780 кадров, одна VAImage, 11 757 312 000 байт видимых плоскостей. Реальных измерений GPU, панели и динамиков пока нет. Изменения касаются хостовых проверок.

[Вход 065775474e](https://github.com/Cadiocto/Haiku-GPU/commit/065775474e2778169dccad3096afe4f23f1f825c)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · окно N150 GPU Test и дочерние процессы

Проверены Bash и дочерние команды протокола сохранённого окна. BMessenger, BScreen и отложенные перерисовки пока на модели. Запуска на 46D4 и оценки плавности нет. RC2 не менялся.

[Вход ea244b7cfe](https://github.com/Cadiocto/Haiku-GPU/commit/ea244b7cfe2c86b6d8c1e9201cef132747b14e1c)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Нативная №158 принята по составу, одно окно через цикл активации и возврата

Модель одного окна проверяет пять состояний чтения RGB, 30 720 пикселей. BScreen не подтверждает источник отрисовки или момент развёртки. Испытания конкретного окна на устройстве, исполнение последующих кадров Iris и видео остаются открыты. Обычный Live, RC2 и правила возврата сохранены.

[Вход 6a789fcbb1](https://github.com/Cadiocto/Haiku-GPU/commit/6a789fcbb118a909d8697a3faf699c44e87a09c5)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Размер частного пула по двум полноэкранным сериям Iris №47

Отсутствие места для одного полноэкранного снимка устранено на модели. Расход при наличии владельца выше на 10 МиБ. Правила WRITE, состояния, проверка команд, сериализация, VT-d и отказ при недоступности памяти сохранены. Физический максимум и выполнение запросов №6–7 ещё не подтверждены.

[Вход 83540fa8ab](https://github.com/Cadiocto/Haiku-GPU/commit/83540fa8ab5f6d22b96f47cf6f820ecf15351397)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Контроль комплекта и независимая проверка возврата по ZIP

Новый проверяющий связывает внешний идентификатор сборки и фактический состав BUILD.txt, сверяет CRC и порядок всех членов ZIP, хронологию FINISH, CPU после возврата и сравнение RGB. Итог CONSISTENT относится к записям. Происхождение архива и физический вывод этим не устанавливаются.

[Вход d43d99a236](https://github.com/Cadiocto/Haiku-GPU/commit/d43d99a2367161329074a6466eec387eb7b066eb)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Наблюдение за расходом памяти Iris при повторном открытии EGL

Запускается независимо от основного нативного конвейера только CPU-проверка серии Iris. Измеряется размер объектов запросов, полное резидентное множество ещё неизвестно. Ветка исполняемых команд и драйвер не изменены.

[Вход b2de418157](https://github.com/Cadiocto/Haiku-GPU/commit/b2de41815747a845178fa85945b22a0ecb40c0e2)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · TL18 · Запуск по ярлыку и подтверждение новых кадров после возврата

Драйвер сообщает четыре подтверждённых CPU-публикации boot, active, full, dirty. Для Release требуется согласованный владелец, хронология и следующее поколение после возврата. Штатный клиент записи ZIP будет собран в отдельном дереве без установки. До нативной проверки и измерения на 46D4 аппаратный выпуск открыт.

[Вход 059d01fb12](https://github.com/Cadiocto/Haiku-GPU/commit/059d01fb12f1c6110928bb9892050368288cdd7d)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Явная активация в app_server

Новый профиль сохраняет строгую команду FINISH через действующий дескриптор, дополняя её локальной остановкой через владельца. Служба рендера не вызывается при регистрации обычных приложений. Физическая приёмка и единый Live открыты.

[Вход e6800eac1e](https://github.com/Cadiocto/Haiku-GPU/commit/e6800eac1e5b40ae8261afa701e4344b8c200d52)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Клиент RAM через fCardFD и нативная проверка пары

Старт в дополнительном клиенте app_server выполняется только по явному вызову VerifyBoundComposition. Для активации из N150 GPU Test ещё нужен проверенный запрос. На текущем этапе нет допуска к выпуску функционального образа. RC2 и правила выпуска сохранены.

[Вход aaa536ca17](https://github.com/Cadiocto/Haiku-GPU/commit/aaa536ca178ffc8a0d726ab079b70a2772ecd0af)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Драйвер панели RAM с отложенным Start

У нового варианта нет физического пути N150_CLONE_PANEL. Получить клон можно только для первой области RAM с проверкой app_server. Следующий шаг — нативная сборка пары с новым клиентом. Ветка RC2 не менялась.

[Вход e8da98ac36](https://github.com/Cadiocto/Haiku-GPU/commit/e8da98ac367947cc42b6ad5b48dedd991f5bbfc2)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · N150Player · фаза звука и границы повторов

Модель подтвердила воспроизводимость стоп-кадра, повторов и пауз при разных размерах аудиобуфера. Параметр SUPPORT_SPEED_CHANGES=0 в интерфейсе прежний. Изменения требуют нативной пересборки. Допуск аппаратного VCS не менялся.

[Вход 1282b26f63](https://github.com/Cadiocto/Haiku-GPU/commit/1282b26f6396c777d0727ddf1a234c51583535dc)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Связка NativeDisplayOwner v9, RAM и службы рендера

Изменён только дополнительный desktop ABI владельца v8 → v9. Основной v7 и RC2 сохранены. На стенде сервис вызывает владельца, MMIO и память смоделированы. Подтверждение владения аппаратной панелью и запуск Live остаются открыты.

[Вход f7fc4a4926](https://github.com/Cadiocto/Haiku-GPU/commit/f7fc4a49266c179fe9abbf3754172703209d76fe)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Публикация после поворота и программного курсора

Новые методы действуют в дополнительной сборке bound. Базовые RC2, образ и запуск службы не менялись. Вызов проверен с моделью памяти и настоящим кодом консоли. Защита при ошибке публикации сохраняется до остановки.

[Вход b00f6dda63](https://github.com/Cadiocto/Haiku-GPU/commit/b00f6dda63cb1cd238e4d210b20646a16d005c60)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Вывод RAM при удерживаемой панели

[Окна №42](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53121481946) и [Iris №46](https://github.com/Cadiocto/Haiku-GPU/actions/runs/53121481922) прошли на a96757b6. Артефакты сверены, 7 и 174 файлов. Новый вывод через консоль не разрешает физический клон. Аппаратные запросы Iris №6–7, VCS и приёмка общего Live остаются открыты.

[Вход a96757b6c1](https://github.com/Cadiocto/Haiku-GPU/commit/a96757b6c1d4e83af40598548633345cdfc4dfc8)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Iris · результат второго кадра и поздняя привязка окон

Проверены политика существующего окна при поздней привязке и вычисление пикселей 16 пар Iris на модели. Запрос №6 пока не исполняется. Реальные RCS0, привязка клик → BCS0 → CPU, смешанная графика, VA-API четырёх кодеков, звук и панель ещё не квалифицированы. RC2 не заменён, Live HOLD.

[Вход 9a073dedc8](https://github.com/Cadiocto/Haiku-GPU/commit/9a073dedc82d337db8df0cce7ddbf20607e06e1d)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · N150Player · фаза PCM при 44,1 и 48 кГц

На модели при обычной скорости устранены ошибки пересчёта PCM в обоих направлениях. Это не измерение физического звука и дрейфа A/V. Вывод при одновременной нагрузке окон и VCS0 остаётся открытым.

[Вход 88040c19cd](https://github.com/Cadiocto/Haiku-GPU/commit/88040c19cdd53749377a78d51c1e094822571cc2)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Закреплённый снимок RAM и возврат консоли

Таблица CPU в консоли проверена в модели. Идёт подготовка поздней активации. Требуются привязка процесса до выдачи RAM, отдельная активация без физического клона и проверка окна через BCS0. Существующий RC2 не заменён. Live HOLD.

[Вход 48b605fef7](https://github.com/Cadiocto/Haiku-GPU/commit/48b605fef7cd5df352d112915c248fc69633375a)

## 2027-01-01 · RUN002 / CP37-D · TL18 · №16 · Новый кадр CPU после FINISH

Устранено ограничение вывода CPU после возврата в консольном коде кандидата. Успех проверен в синтетической VM в обеих ветках. Изменения не дают доступа после Shared или отзыва. Нет запуска на панели, ускорения обычного окна или статуса готовности ISO. RC2 и правила DMA/VT-d сохранены.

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

Подтверждена программная корректность устранения чёрного кадра в приватном MediaPlayer №152, улучшение времени обработки узких полос в RAM и приёмка нативных компонентов. Нужна проверка комплекта native-direct в следующем Live. RC2 и поворот сохранены. Физически подтверждены отдельные операции BCS0 №114/115. Рабочий стол с GPU, приложения Iris, композиция, четыре кодека и плавность на панели ждут испытания. Единый Live пока не выпущен.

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

Принимаю компоненты №150 и подтверждённые программные исправления. Live в этом запуске пропущен. Предыдущий №148 по-прежнему HOLD. RC2 с поворотом сохранён. Единственное прежнее физическое подтверждение ускорения относится к отдельным внеэкранным операциям BCS0 №114/115. Полноценный рабочий стол на GPU, аппаратный OpenGL, композиция, H.264/HEVC/VP9/AV1 и плавность на панели ждут проверки. В варианте тимлида отдельно воспроизведено завершение первого кадра через код сеанса на RAM. Следом запуск по кнопке с возвратом и многокадровый Iris. Dot остаётся основным интегратором.

[Приёмка](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/README-RU.md) · [Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/01-DOT-RU.md) · [Тесты](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD150/TESTS-RU.md) · [№150](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52928409353)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · №150 native PASS · Live HOLD

Исправления OpenGL/MediaPlayer/CPU-поворота/диалога собраны нативно, окно CPU №36 и полные локальные регрессии PASS. Реальная аппаратная приёмка по-прежнему только offscreen BCS0 №114/115; остальные направления не подтверждены физически. RC2 сохранён, Live HOLD.

[Вход 92cf352](https://github.com/Cadiocto/Haiku-GPU/commit/92cf3520f473ec8bddb990ef7fb2230877f84f25) · [№150](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52928409353) · [отчёт и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-NATIVE150-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · защита индекса отчёта и пассивный отказ suite

В реальном result_index жадный regex мог превратить строку FAIL со словом PASS в причине в VCS0 PASS с ложной меткой. Исправлен разбор первого разделителя, точного build, известных/уникальных меток и LF. 6 пассивных/частичных/stale/replay fixture на реальном shell подтверждают отказ до нагрузки и Release NOT TESTED; положительный явный запуск/нулевой возврат ещё не реализованы. Не менять статус аппаратной приёмки. Полная system-suite 152 сценария PASS (host model, CRC и repeat=73), включая новый parser. №150 уже выполняется, новый CI/Live не запускать.

[Вход 92cf352](https://github.com/Cadiocto/Haiku-GPU/commit/92cf3520f473ec8bddb990ef7fb2230877f84f25) · [проверки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-SUITE-LEDGER-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · защита кадров OpenGL/MediaPlayer и оптимизация CPU-вывода

Исправлены реальные пользовательские дефекты OpenGL fence и Direct video lease. Локальные регрессии прошли; нативная проверка впереди. Ускорен безопасный CPU-режим повёрнутого полного кадра, проверка точных пикселей и границ PASS. Не аппаратная композиция. RC2 сохранён, физический статус неизменен.

Диалог отчёта теперь отдельно отклоняет неполную структуру ZIP/несогласованную сводку и не считает FAIL успехом; модель 3 states, 8 broken, 3 malformed PASS. Пассивный аудит подтвердил отсутствующий доверенный endpoint; аппаратный статус не повышен.

[Вход 0f43afb](https://github.com/Cadiocto/Haiku-GPU/commit/0f43afb1f3d8d63f9c09d2c7bb1fec8d262de03d) · [проверки](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-FULL-PANEL-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · независимый CPU-анализ storage-renew №42

Новый CPU-анализ подтвердил отделение входных данных в storage-renew независимо от cold. Нативное исполнение, оконный вывод, VCS и GPU не проверены. Архитектурные решения тимлида опубликованы, реализация ещё впереди. RC2 не менялся; Live HOLD.

[Вход 72003e9](https://github.com/Cadiocto/Haiku-GPU/commit/72003e93feef7169cf0b5983fecc18ff5800cc8c) · [№42](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388) · [воспроизведение](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/DOT-STORAGE42-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · приёмка №149 · Iris №42 · решения для Dot · Live HOLD

Технический итог №149 и отдельной CPU-проверки №42. Dot получил решения по жизненному циклу экрана и многокадровому Iris. Разработка продолжается. Полноценная активация одним действием ещё требует кода. Исправление идентичности видеокадра подтверждено на модели. На физическом N150 по-прежнему подтверждены только внеэкранные операции BCS0 №114/115. Остаются обычные окна, композиция, GL, аппаратные H.264/HEVC/VP9/AV1 и плавность со звуком. Сохранить RC2. Следующий общий Live после устранения воспроизводимых программных блокеров.

[Решение и поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/README-RU.md) · [Запуск](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/01-ACTIVATION-RU.md) · [Iris](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/02-IRIS-RU.md) · [Команды](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/TESTS-RU.md) · [№42](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388)

## 2026-12-31 · RUN002 / CP37-D · TL18 · тимлид · после №149 · уточнение стенда Iris

Диагностика двух оставшихся ограничений. Исследовательский стенд Iris дополнен сочетанием нативной политики памяти и обычного noccs,nofc. Отправки на физический GPU не выполнялись. Установленный RC2 не менялся. [Методика](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD149/STORAGE-RU.md).

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · №149 native PASS · Live HOLD

Нативные компоненты с исправленной video identity собраны; оконный и Iris CPU-стенды прошли. Это не аппаратная приёмка. Полноценные окна/3D/композиция/декодирование на N150 ещё не подтверждены. №148 не запускать, №149 только компоненты. RUN002 открыт.

[Точный вход 06472b2](https://github.com/Cadiocto/Haiku-GPU/commit/06472b28d42ea3d386df87c30f049f3d2879cc58) · [№149](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614763) · [отчёт и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/DOT-NATIVE149-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · защита identity видео и локализация Iris / passive boot

Интеграция: исправлен конкретный дефект видео metadata и устранена передача непроверенных planes при map; native validation следующая. Новые офлайн доказательства точнее локализовали пассивный старт и многокадровый Iris, не устранили аппаратные блокеры. Никакого нового hardware PASS, RC2/защита сохранены. №148 HOLD, новая сборка только компонентов.

[Вход 992b4c4](https://github.com/Cadiocto/Haiku-GPU/commit/992b4c4b80afa3247efa24c591987c6300fd21a6) · [отчёт](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/DOT-VIDEO-FILE-PASSIVE-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · Dot · повтор приёмки №148 и непротиворечивый возврат

Независимая приёмка №148: образ проверен, физический HOLD из-за раннего BCS0 и ограничения Iris. Отказ воспроизведён. Реализовано исправление независимой проверки release: противоречивые поздние снимки более не засчитывают restored; это не физический STOP или аппаратное ускорение.

[Вход 6fd37ef](https://github.com/Cadiocto/Haiku-GPU/commit/6fd37efd4a01162fc2e6d3bd1f27d03988de9837) · [разбор](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/DOT-RETURN-REPLAY-RU.md)

## 2026-12-31 · RUN002 / CP37-D · TL18 · независимая приёмка №148 · ISO PASS · физический HOLD

Состав и байты Live №148 подтверждены независимо. До нажатия N150 GPU Test возможен BCS0 при открытии дисплея. Отказ перехода Iris 5 → 6 воспроизводится в модели условий допуска. Решение тимлида — оставить RC2, №148 не записывать. Следующий общий Live должен устранять воспроизводимые программные блокеры и собирать свидетельства 2D, OpenGL, композиции и четырёх кодеков в обычных приложениях. Фактические GPU, плавность и синхронизация звука на N150 ещё не проверены. Dot продолжает всю разработку.

[Отчёт тимлида](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/README-RU.md) · [Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-LEAD148/01-DOT-RU.md) · [№148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · единый Live №148

Единый Live №148 собран, native и две QEMU загрузки успешны. CPU/target link подтверждены, реальные RCS0/VCS0/композиция/обычные окна на N150 ещё нет. Ранее BCS0 Copy/Fill вне экрана подтверждён №114/115; не путать с новой приёмкой. Образ передаётся тимлиду на независимое ревью; HOLD.

[№148](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678) · [ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52821723678/artifacts/18274595994) · [отчёт с SHA и статусами](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-16/DOT-LIVE148-20261230.md)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · восстановление native №147

Native Mesa/libdrm, retained desktop и линковка Direct действительно прошли №147, но клиент Iris не собран из-за неполного списка исходников. Исправление проверено полным CPU Iris replay. Свежий объединённый Live ещё не собран. Физическая работа RCS/VCS/scanout не подтверждена; RC2 сохранён, HOLD.

System suite: 146 PASS, HOST_FIXTURE=1 GPU=NOT_RUN.

[Вход 31a2682](https://github.com/Cadiocto/Haiku-GPU/commit/31a26824adf786c8057ba094a71e7b5d9a916179) · [№147](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280901) · [разбор и SHA](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/evidence/TL18-16/DOT-NATIVE147-20261230.md)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · FFmpeg 6/7 и Direct matrix, Iris №40 PASS

Пользовательская Direct цепочка проверена на синтетических VA-поверхностях всех 7 профилей (112 кадров) с правильной геометрией и PCM CPU 24/25/30/60. Это не аппаратное декодирование. Новые эталоны №40 Iris и №33 window CPU PASS; №147 нативно строится. Установленный RC2 не изменён, аппаратный результат по-прежнему не принят.

[Вход 3d94e76](https://github.com/Cadiocto/Haiku-GPU/commit/3d94e762c9f6d70abea5b6e47d9ddc7cee201d18) · [№147](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280901) · [№40](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280969) · [№33](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280843)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · разреженные полосы FrameClient и AVC pre-publication

Уменьшена фактическая разреженная передача FrameClient в существующем BCS0 пути по проверенным неизменным строкам; в модельных редких правках объём передачи гораздо меньше. Добавлена проверка полного AVC preparation перед mock публикацией. Нативно/физически новый блок не испытан. №147 проверяет предыдущий интеграционный SHA. RUN002 OPEN; не заявлять полноценную GPU-композицию или аппаратное B/HEVC/VP9/AV1.

[Вход f7772b6](https://github.com/Cadiocto/Haiku-GPU/commit/f7772b6f0cf81af7026a63ea7ed73cff5fdbcdc3) · [№147](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280901) · [Iris №40](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52812280969)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Dot · изолированные текстуры Iris и короткие полосы 90°/270°

Путь --texture-iris получает обновление владения входных текстур и отдельное выделение памяти, прежние проверки завершения не изменены. CPU RGBA и модель поворота совпали с предыдущими эталонами, память и поворот RC2 сохранены. Встроенный app_server оптимизирует узкие области, физическая скорость не измерена. №146 старый образ; новые исходники требуют native и hardware qualification. AVC B reference lifetimes подготовлены в модели; Direct Media Kit корректно согласует coded и visible geometry. Это ещё не физическое декодирование B, HEVC/VP9 или AV1. Direct worker host IPC 16+16 кадров PASS; это синтетические плоскости, не новое физическое VCS подтверждение.

[Вход f88bcffc](https://github.com/Cadiocto/Haiku-GPU/commit/f88bcffcc8d774dbba134ec9044cee13b8747a06) · [Iris №39](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52800832729)

## 2026-12-30 · RUN002 / CP37-D · TL18 · передача основной разработки Dot

До следующего решения владельца Dot — основной разработчик и единственный интегратор. №16 на паузе. Цель — ускорение обычных приложений, окон и рабочего стола одновременно с аппаратным видео 1080p24/30/60 и звуком. №146 — более ранний Live. Новые изменения требуют нативного прогона и независимой проверки. Физический запуск HOLD.

[Поручение Dot](https://github.com/Cadiocto/Haiku-GPU/blob/fix/intel-extreme-n150/experiments/run002/research/tl18-coordination/DOT-PRIMARY-RU.md) · [исходники 9598c26e](https://github.com/Cadiocto/Haiku-GPU/commit/9598c26e178bd2746a0f17dde6e5b5037f7c20a8) · [Iris №39](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52800832729)

## 2026-12-30 · RUN002 / CP37-D · TL18 · финальная host-регрессия AV24 и сборка №146

№146: нативный аудит, сборка Live и две загрузки QEMU PASS, N150 GPU/VCS NOT_RUN. Новые проверки CPU 24 fps и временных интервалов не входят в этот ISO. Следующий образ должен включать согласованную новую ревизию. Установленный RC2 не изменён. RUN002 OPEN; полного ускорения не подтверждено.

[Код AV24 f86cb4e](https://github.com/Cadiocto/Haiku-GPU/commit/f86cb4ef272bbf1b1311bcde08ea0b67d114b19e) · [CI №146](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52795519796)

## 2026-12-30 · RUN002 / CP37-D · TL18 · 1080p24 · независимый программный эталон

Добавлен воспроизводимый 1080p24 программный эталон с синхронным звуковым потоком и минутным анализом меток. 24 не подменяется 25. Это программный CPU baseline, не новое аппаратное декодирование. Физический вывод, динамик, RC2-vs-Live и одновременная аппаратная нагрузка остаются неподтверждёнными. Установленный RC2 не менялся.

[Вход 0755a547](https://github.com/Cadiocto/Haiku-GPU/commit/0755a547508e644ce31c9daf9a79999dac75ecec)

## 2026-12-30 · RUN002 / CP37-D · TL18 · независимая сверка №16 · интервалы CPU и BView

Устранено ложное принятие двух перекрывающихся по времени сравнительных запусков окна в отчётчике Live. Это корректность измерений, не улучшение GPU или физическая приёмка. Установленный RC2 не менялся. Независимая квалификация физического вывода остаётся обязательной.

[Вход 936d55f616](https://github.com/Cadiocto/Haiku-GPU/commit/936d55f616dd4e31bc4ce14e6c512770d6315a71)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Слоты AVC и поворот узких областей

Сокращены промежуточные записи при прокрутке с поворотом 90° и 270°. На стенде в оперативной памяти медиана для коротких полос снизилась примерно с 53–79 до 30–42 мкс. В одном проходе p95 для 270° и высоты 128–255 вырос с 428,90 до 438,64 мкс. Результаты не доказывают частоту показа. Сохранены RC2, альтернативный скалярный путь и проверки завершения.

[Вход ac2bb3dfb4](https://github.com/Cadiocto/Haiku-GPU/commit/ac2bb3dfb44ef3b95b0f3f35d6a48866b949bfba)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · N150Player · сохранение PCM после перемотки

Сохранены системные MediaPlayer и аудиостек. Исправлен частный плеер Live. В модели подтверждено сохранение доступных PCM, слышимость и синхронность на штатном микшере проверяются отдельно.

[Вход ee8e4c7c75](https://github.com/Cadiocto/Haiku-GPU/commit/ee8e4c7c75060266ab47ed30621471baa0cec4d9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Iris №38 · разделение памяти при resize

Восстановление начальных команд перед каждой отрисовкой проверено на 4×35 запросах в эксперименте. Оно само по себе не разделяет ресурсы. Общий OpenGL и показ на N150 остаются без подтверждения.

[Вход a47f302139](https://github.com/Cadiocto/Haiku-GPU/commit/a47f30213904e2c510bdc2cec421bd882a120840)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Media Kit v3 · отказ после выдачи кадров

Исправлена обработка поздних ошибок частного Media Kit, формат v3 и системный проигрыватель сохранены. Пять профилей протестированы на стенде с подменой VLD. Проверка реальной выдачи кадров, звука, стабильности окон и восстановления на N150 остаётся открытой.

[Вход e36a0f1b76](https://github.com/Cadiocto/Haiku-GPU/commit/e36a0f1b76b57d7f54583f7fbe11d8349c8251e9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · AVC High с B · списки опор L0/L1 и предыдущий состав DPB

Добавлена подготовка ссылок для прогрессивных кадров H.264 с двумя направлениями предсказания. Аппаратный путь остаётся только для ограниченного I/P. На физическом N150 этот блок ещё не исполнялся.

[Вход 0603380ab2](https://github.com/Cadiocto/Haiku-GPU/commit/0603380ab2aaaa619f1024aa6d38e7ec05ad4ff8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Отдельное наблюдение за восстановлением контекста в журнале Mesa

Проверка состава обычных запросов сохраняется. Маркеры нового состояния проверяются отдельно, на каждую из 33 графических отправок требуется ровно одна запись. Вывод GPU не проверен.

[Вход 728a73934e](https://github.com/Cadiocto/Haiku-GPU/commit/728a73934e32357209ef0fdd56de2880e3875dd4)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Синхронизация чтения, воспроизведение Media Kit и отчёт о ритме кадров

Режим glWaitSync при возврате не устраняет тайм-аут до чтения PBO и не доказывает готовность CPU. Поддержку текстуры с доказательством завершения сохранили. Анализатор различает измерения окна, счётчики видео и физическую развёртку. Долгий тест VLD проверяет возврат и повторное использование через реальный сокет с моделью исполнения.

[Вход 7134beb3b0](https://github.com/Cadiocto/Haiku-GPU/commit/7134beb3b0419973d5e967bc7042be5bce964bbe)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Эталоны к сборке №146 и повторное состояние Mesa

Отдельный Linux-стенд исследует восстановление состояний после завершения RCS. Состав Live этим экспериментом не меняется. Работа на физическом GPU не подтверждена.

[Вход 6b45676547](https://github.com/Cadiocto/Haiku-GPU/commit/6b456765472e8b8b11a5ad6be8807323c7e46971)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Приёмка №145, экономия очистки BCS и цепочки двух контекстов Iris

№144 воспроизведён и исправлен. №145 прошёл нативную сборку и обе проверки QEMU. Уменьшена повторная очистка памяти в WindowBuffer. Файловый слой проверяет 35 последовательных запросов на модели с сохранением двух вычислительных зависимостей. Реальное исполнение общей сцены после первого кадра ещё требует проверки и реализации состояния.

[Вход 960ffcd21d](https://github.com/Cadiocto/Haiku-GPU/commit/960ffcd21dbf2d6d5baaf7fa8f39cadb32c6714a)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Iris №34 и проверка очереди при трёх изменениях размера

Собрана последовательность запросов при resize до 40×32 для двух режимов первой пары и повторного запуска. Холодная аппаратная проверка общей сцены пока ограничена первым кадром. Изменения этого блока относятся к исследованию Mesa.

[Вход e10f64c050](https://github.com/Cadiocto/Haiku-GPU/commit/e10f64c050e74f3b227651990d02127bc31364f8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Продолжение AVC при пропуске HCP до захвата и независимая сверка ISO

Неполная поддержка HCP больше не исключает минутную проверку AVC при подтверждённом пропуске до захвата VD0. Политику допуска не расширяли. Появилась отдельная сверка конечных файлов ISO с native, VA и системным пакетом. Испытания оборудования и аудио ещё нужны.

[Вход 9af5539404](https://github.com/Cadiocto/Haiku-GPU/commit/9af5539404a101c909266af6d47027a7ac5b56a8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · AVC60 до FINISH, DPB и сопоставление AVP

У ярлыка есть отдельный сценарий проверки AVC60 до освобождения владельца. Он не подтверждает параллельную аппаратную композицию. Программы для B-кадров и AV1 требуют дальнейшей аппаратной реализации. Оставлены проверки полномочий, очередей, STOP, VT-d и RC2.

[Вход 2029fcc5b5](https://github.com/Cadiocto/Haiku-GPU/commit/2029fcc5b58676651146f3444e679c02112bd2e7)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Ожидание Iris и независимая очередь GL

Локальный прогон исходных проверок завершён, 9 групп с rc=0. В дополнительном варианте очереди GL сохранены проверки пикселей на обоих программных рендерах. Ожидание CPU на тестовом драйвере не подтвердило повтор. Ждём дополнительный эталон.

[Вход aef9ace457](https://github.com/Cadiocto/Haiku-GPU/commit/aef9ace457346e58e6a08b2759517f7313b02dd2)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Первый обмен двух контекстов Iris и минутный тест AVC

Пройден этап первого общего изображения Iris на модели. Для обычных приложений и повторов требуются дальнейшие изменения. Расширены VLD и отчёт плеера, включая реальные имена загруженных компонентов. Квалификация AV1 не открыта. Установленный RC2 не меняется.

[Вход 71795f3663](https://github.com/Cadiocto/Haiku-GPU/commit/71795f3663c2c5eb062d6ddf7163684c0fab596e)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Повторный кадр Iris до изменения размера

Получить фактическое изменение команд, зависимостей и расположения буферов при повторе и первом resize. Изменения этого коммита затрагивают только Linux-стенд.

[Вход 3292f36e96](https://github.com/Cadiocto/Haiku-GPU/commit/3292f36e96c1677749a1c635eb51a987f254f558)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Продолжение VD0 и обновление строк BCS0

Убран лимит 2046 заданий VD0 в непрерывном защищённом сеансе с доказанным возвратом. В короткой автономной очереди сохранён прежний предел. BCS0 получил сокращение трафика одной строки. Требуется нативная проверка в следующем ISO, затем независимая приёмка. RC2 не менялся.

[Вход 1f4418c958](https://github.com/Cadiocto/Haiku-GPU/commit/1f4418c958c20c06a1b70911fc4fdd68ac2040db)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Media Kit и контроль возврата

Убрана одна промежуточная копия FFmpeg в частном маршруте VA. Сохраняются чтение VAImage, сокет и преобразование CPU. Длительное воспроизведение и 3D общего назначения не подтверждены. Физический HOLD.

[Вход 8ecfb613c9](https://github.com/Cadiocto/Haiku-GPU/commit/8ecfb613c98c0d21ebfbbf041a1d61e613bed7cc)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №16 · Генерация AV1, D24 и доставка PBO в окно

Перенесены две правки тимлида. Добавлен отдельный фиксированный профиль глубины и путь blend/depth → логическое окно. Аудит нового нативного образа ещё предстоит. Физический запуск HOLD. Установленная RC2 и поворот не менялись.

[Вход 8ecfb613c9](https://github.com/Cadiocto/Haiku-GPU/commit/8ecfb613c98c0d21ebfbbf041a1d61e613bed7cc)

## 2026-12-30 · RUN002 / CP37-D · TL18 · тимлид → исполнитель №16 · №144 FAIL · физический HOLD

Новый исполнитель №16 продолжает №15. №142 HOLD, №143 и №144 без ISO. После №142 есть 29 коммитов в исходном срезе №15. Восстановлены точная причина остановки Stage 5 и ошибочный PASS транспорта окна. Два исправления проверены на хосте как предложения, пока не интегрированы в production. Нужен свежий единый Live для независимой проверки. Сохранить RC2 и поворот. Цель остаётся полной — аппаратные окна, рабочий стол, OpenGL и четыре видеокодека с плавным воспроизведением и звуком.

[код №15, 3bd0a78d](https://github.com/Cadiocto/Haiku-GPU/commit/3bd0a78d87878d27c47dda4917ed189c31469cff) · [№144, Stage 5](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52737576424/job/163240306864) · [задание и предложенные правки](https://github.com/Cadiocto/Haiku-GPU/tree/fix/intel-extreme-n150/experiments/run002/research/tl18-coordination/lead-144-forward16)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Передача отрисованных кадров в BView, PCM и сохранение журнала

Добавлен получатель --present-gl четырёх реальных буферов GL. Отдельное окно рисует BBitmap, вывод сверяется через BScreen после Sync по 102400 RGB. Копирование и форматирование выполняет CPU. В приватном MediaPlayer сверяются оба конца PCM и дважды читается номер логического кадра вне минутного интервала. В TL18 порог ротации syslog увеличен с 512 КиБ до 8 МиБ в существующем файле настроек Live. Незавершённая запись при ротации прерывает приёмку.

[Входной SHA 7d8ca9f9](https://github.com/Cadiocto/Haiku-GPU/commit/7d8ca9f9648f253f4b0c359679624d6a55400df0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Лимит открытий Iris и проверка седьмого клиента

На 9ae7f51a воспроизведён отказ на седьмом законном открытии. Встроенный поставщик разрешений имел всего 6 одноразовых записей для 3 прежних пар открытий. Новые режимы требуют отдельных записей измерений и времени. Теперь их 12 для 6 пар. Одновременное владение по-прежнему одно, предел внешнего поставщика остался равным двум.

[Входной SHA 9ae7f51a](https://github.com/Cadiocto/Haiku-GPU/commit/9ae7f51a3e7403419a01e7b8e02346ba7de10bc0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Трасса глубины и автоматическая сверка неизменяемых входов

В CPU-проверке добавлена привязка адреса буфера глубины к объекту на длину pitch × height. В каждом новом прогоне драйверная таблица сравнения треугольника и слоёв должна точно воспроизводиться из текущих кадров Mesa.

[Входной SHA 334cea38](https://github.com/Cadiocto/Haiku-GPU/commit/334cea3845e2f072ae91528e23035e331cead948)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Пересечение поверхностей и проверка глубины OpenGL

В изолированном приложении Mesa добавлена сцена 3D с GL_DEPTH_TEST, буфером DEPTH_COMPONENT24, двумя перекрывающимися плоскостями на вид и изменяемой глубиной. Каждая пара плоскостей пересекается на целочисленной границе между центрами отсчётов. Сохранены исходные циклы обмена, изменения размеров и текстур.

[Входной SHA 5f6e1449](https://github.com/Cadiocto/Haiku-GPU/commit/5f6e1449f2de9f28ac4fafa3cc024f693b09d5a0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Две текстуры Mesa Iris и независимая проверка ритма кадров

По [трассе Iris №30](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52739278228) добавлен узкий путь RCS0 для двух слоёв 128×128. Масштаб, поворот на 90° и 270° и смешивание с четырьмя уровнями alpha выполняет GL-шейдер. Проверяются команды Mesa, метки, размеры, адреса и байты входов. После остановки проверяются все RGBA на каждом открытии. Это отдельная поверхность без показа, экран RC2 и правила app_server не менялись.

[Входной SHA 75d92521](https://github.com/Cadiocto/Haiku-GPU/commit/75d925215f6acd5e7b6404b536fbe1338dc0aebc)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Окна, режим RC2 и покрытие звуковой дорожки

app_server теперь снимает параметры режима и счётчики доставки под блокировками, отдельно от интервалов Sync. При B_INTERRUPTED расчёт срока не сбрасывается, повтор ограничен. Режим 1200×1920 и поворот 90° проверяются отдельно от номинальной частоты GTF. Для минутного воспроизведения добавлены проверка покрытия PCM всей минуты, максимальная пауза и пропуски сроков относительно PTS.

[Входной SHA df631275](https://github.com/Cadiocto/Haiku-GPU/commit/df631275139225bbbd35d86f5431068a772245a9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Локальный прогон 1080p30 и 1080p60 с отдельными аудиочасами

После подтверждённого FINISH в рамках того же N150 GPU Test приватный MediaPlayer проверяет паузу, seek и повторное открытие, затем два 65-секундных клипа. Окно измерения длится минуту после прогрева. Сохраняются длительности, пропуски и серии задержек, квантили, разница с аудиочасами, CPU процесса и системы и наблюдаемый объём передачи. Длинные сеансы однозначно помечены CPU и не смешиваются с Mixed.

[Входной SHA 96937fee](https://github.com/Cadiocto/Haiku-GPU/commit/96937fee4f6a00a99b4aef1f9b540a390f241c6e)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · H.264 High с B-кадрами и обратным порядком выдачи

Добавлена очередь представления N150AvcPresentation и проверка двух настоящих MP4 с декодированием libavcodec на хосте. Сверяются задержка, PTS и DTS, содержимое Y и UV, IDR после перемотки, дренирование и возврат ссылок при прерывании. Обе последовательности выходят за пределы поддержки текущего аппаратного High I/P.

[Входной SHA f53f5975](https://github.com/Cadiocto/Haiku-GPU/commit/f53f5975779fcb5064b19c3079dbaf76fb93ad8b)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Сверка слоёв в независимых открытиях Mesa

В CPU-задании захватывается тот же код загрузки RGBA8UI, GLSL, поворота и чтения PBO, что и у нового клиента. У каждого из двух углов есть контроль воспроизводимости в отдельном процессе. Проверка не создаёт завершения и не загружает команды на устройство.

[Входной SHA 7264831f](https://github.com/Cadiocto/Haiku-GPU/commit/7264831f489a3fc303edec55b2f37166eaf50f9d)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Две текстуры, альфа и поворот в одном GL-контексте

В частном клиенте Mesa появился раздельный вариант --blend-software и --blend-iris. Он использует тот же GLSL двухслойного наложения, с увеличением в 2 и 4 раза, поворотами 90 и 270 градусов и четырьмя уровнями альфа-канала. Оба независимых открытия проверяют все RGBA и неверную ориентацию. Сохранены 32 кадра общего контекста и четыре полноразмерных теста.

[Входной SHA 75b2533f](https://github.com/Cadiocto/Haiku-GPU/commit/75b2533f7668e3595f4b6daff495081761b064c9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Штатный raw_decoder, проверка страниц и закрытие VA

Для PCM S16LE FFmpeg сообщает B_MEDIA_RAW_AUDIO. На этапе Media Kit требуется отдельный raw_decoder, которого нет в исходном minimum. В пакет после №144 добавлены штатный плагин и проверка его ELF и владельца. В VCS проверяются все активные страницы через ограниченные участки одного непрерывного физического отображения. При потере подтверждения для VP9/AV1 освобождаются только локальные VA-объекты, ответственность за возврат остаётся у файла. Не повторять UNBIND или декодирование.

[Входной SHA c431fd28](https://github.com/Cadiocto/Haiku-GPU/commit/c431fd287ae5cc454e5ef305973897df7cbb3483)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №144 запущен, проверка общего объекта OpenGL

Образ собирается с 766f9a2f02274f9c84d33406e80f799aaa2bd6ad. CP37-D #144, run 52737576424, попытка 1. Окно #30 на том же SHA завершилось успешно на программном стенде. Параллельное исследование касается только CPU-трассы Mesa. Состав кандидата неизменен.

[Входной SHA 766f9a2f](https://github.com/Cadiocto/Haiku-GPU/commit/766f9a2f02274f9c84d33406e80f799aaa2bd6ad)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Общий кандидат после №143, два открытия Iris и аудиочасы

N150 GPU Test включает отдельную задачу OpenGL triangle, две независимые пары render → compute. GLSL и readback в один PBO проходят в одном render. Результат сравнивается по 1024 RGBA с разными зелёными каналами, в ядре и клиенте отдельно. Допустим только точный профиль трассы #27. Данные сравнения не подменяют входные команды. После подтверждённого FINISH добавлен CPU-сеанс с аудиочасами. В ZIP добавлены triangle.log и av.log.

[Входной SHA 6f39f295](https://github.com/Cadiocto/Haiku-GPU/commit/6f39f29594a27ea2825c75aea582c2073de0f4df)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Проверка AVP, два профиля VP9 в MediaPlayer, контроль звука

В частном MediaPlayer добавлены VP9 8/10 строго по содержимому двух эталонных роликов и измеренному профилю. Отдельный сеанс 1080p со звуком измеряет выдачу кадров, интервал и отклонения от часов аудио. Он помечен CPU. Анализатор сверяет 24 метрики с исходными строками. AVP теперь разделяет статус, готовность блоков и чтение именно текущей поверхности.

[Входной SHA 42fb40e8](https://github.com/Cadiocto/Haiku-GPU/commit/42fb40e84ccf176e501bb1856e3fe58bc77bcb15)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Подготовка AV1, ожидание возврата Iris и звуковой тестовый файл

Реализован Wa_1508208842 из Intel для полного кадра AV1. Отдельные поверхности NV12, MV и CDF. Учет номера и проверка кадра остаются независимыми от подготовительной команды. В единый Live добавлен 24-секундный H.264 1080p25 с 48 кГц PCM stereo и штатные HDA/hmulti в минимальный образ. Ожидание Iris сверяет последнюю ожидаемую квитанцию закрытия до шести секунд, повторной отправки нет.

[Входной SHA 24c67151](https://github.com/Cadiocto/Haiku-GPU/commit/24c6715198ede6647cc04b91428b61188e082602)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №143 остановлена до ISO из-за отсутствия исполняемого ffmpeg на runner

№143 на f2613d1, Actions 52730006586, attempt 1. Компоненты собраны. Этап Stage 1 job 163209676314 завершился с кодом 1 после проверки BCS. В tests/run002-vcs-owner/hevc-sequence.py:43 у runner не найден ffmpeg. Условная установка через Ubuntu apt и протоколирование версии добавлены перед независимой декодировкой. Образ №143 не создан.

[Входной SHA 8cddff12](https://github.com/Cadiocto/Haiku-GPU/commit/8cddff12d71618488f1444f0076beea5149d3b4c)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Повторный эталон Iris без компрессии

Частный треугольник теперь снимается на программном стенде с теми же флагами noccs,nofc, что использует его поставляемый клиент. Два запуска с начальным цветом 1 и два с цветом 17 в отдельных процессах. Полное сравнение объектов выполняется до рассмотрения любого допуска.

[Входной SHA 90f95181](https://github.com/Cadiocto/Haiku-GPU/commit/90f95181646cec746f5c06799e12606efa2876ef)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · AV1 — раздельные STATUS и UNIT_DONE. Iris без CCS в одиночной сцене

Вместо двух чтений предполагаемого статуса +0x2b08 в модели Gen12 используются независимые AVP_STATUS_ADDR и AVP_UNIT_DONE_ADDR. Учитываются граничная ошибка потока, переполнение MV, инверсные признаки занятости и зарезервированные поля. В новом клиенте только --triangle-iris задаёт noccs,nofc для воспроизводимой отрисовки без внешнего состояния компрессии.

[Входной SHA e14345c2](https://github.com/Cadiocto/Haiku-GPU/commit/e14345c2312478407074f5ff9b545602257d5825)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Независимая запись одноконтекстного маршрута

Обновлён стенд Mesa для проверки того же исходного текста от создания контекста до фактического glFlush треугольника. Сохраняются XML-разбор, транзитивные привязки и неизменяемые входные данные. Штатные проверки вычисления, двух контекстов и текстур остаются.

[Входной SHA 225ede5a](https://github.com/Cadiocto/Haiku-GPU/commit/225ede5a4bebc7a5d98e15347f491422cf942f16)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Рисование и чтение в одном контексте OpenGL

В частный клиент добавлен маршрут --triangle-iris с отдельным FBO и PBO. Вершины, цвет, fragment shader, glReadPixels и fence выдаются до первого явного flush в новом контексте. В каждом из двух открытий проверяется текущая картинка и отклоняется предыдущий цвет. Прежние серии draw и texture с совместным использованием ресурсов остаются без изменений.

[Входной SHA 6d364885](https://github.com/Cadiocto/Haiku-GPU/commit/6d364885ede21bb755990812b73bcd7e64739ab7)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · VP9 после STOP 41, два контекста Iris и трасса аудио

На ветке добавлено продолжение VD0 после закрытия двух HEVC-файлов. Отдельные пробы VP9 0 и 2 и сверка полного Y/UV до 44 и 47. Только после подтверждения BCS и предыдущего STOP расширяется набор профилей до 1656. Видеоклиенты до 55 и 63 ведут раздельный счёт восьми декодирований и девяти представленных кадров. Вводится трасса GUI плеера с учётом pause/seek/reopen. Патч ядра перехода Iris 2→1 применён в этом срезе после проверки в отдельной копии на предыдущем шаге.

[Входной SHA 28b5adb3](https://github.com/Cadiocto/Haiku-GPU/commit/28b5adb329f7b2f5abacdf118125c5d55e436828)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · VD0 до HEVC Main/Main10, закрытие при занятом клиенте, темп окон и звука

После исходного среза №143 добавлены два раздельных измерения HCP в рабочем сеансе. Переход возможен только после двух фактических возвратов AVC 3→11→19. Для HEVC предусмотрены 19→22→25 с IDR/P/P и полный контроль Y и UV, затем два независимых открытия с NV12 и P010 до 33 и 41. Первые семь проверок сохранены. Изменения в частной GUI MediaPlayer выравнивают планирование звука и видео. Временная база окон теперь не накапливает задержку каждого такта.

[Входной SHA 1121e187](https://github.com/Cadiocto/Haiku-GPU/commit/1121e187ffbbfface1622e287e7566911d93baa0)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Сверка 38 объектов в двух прогонах Mesa

Два прогона точного клиента сборки f2613d1b дали одинаковые последовательности. Независимое восстановление констант из данных CPU повторяет 38 контрольных сумм только для чтения. Аппаратный допуск не расширялся.

[Входной SHA dad67516](https://github.com/Cadiocto/Haiku-GPU/commit/dad67516a54b2b150e88f75a43e07d0d647e3188)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Реконструкция исходных данных draw и texture

[Live №143](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52730006586) из f2613d1b выполняется. Для проверки команд RCS стенд отдельно извлекает константы из незаписываемых объектов синтетической заявки до её отправки. Данные не попадают в ядро или ISO. Программы для N150 не запускаются на runner.

[Входной SHA f2613d1b](https://github.com/Cadiocto/Haiku-GPU/commit/f2613d1b5fd3efa4ef1eb7086975ce0ce7c11c97)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Ранний возврат GPU, маршрутизация Iris и единый сеанс

Исправлены оба воспроизведённых дефекта №142 на уровне кода и моделей. Перед gKernelShutdown общий барьер останавливает выдачу работы и требует возврат памяти. Обычная серия заканчивает сеанс через привязанный дескриптор app_server и включает две квитанции до создания ZIP. После подтверждения оболочка продолжает на CPU. Отложенное снятие Iris завершается при последнем опросе DPC. Сохранены RC2, поворот, ограничения DMA и карантин при сомнительном результате.

[Входной SHA 7c9ac5f0](https://github.com/Cadiocto/Haiku-GPU/commit/7c9ac5f0cf23172ef246f601d77695eccfedec52)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Косвенные ресурсы draw и texture

Дополнена эталонная CPU-трассировка для приватного клиента 1309c7c1. По XML Gen12 и снимкам буферов отделяются прямые записи post-sync и ссылки на вершины, таблицы поверхностей и шейдеры. За пределами временного каталога сохраняются только текстовые отчёты.

[Входной SHA 1309c7c1](https://github.com/Cadiocto/Haiku-GPU/commit/1309c7c1c207396cc597c773573830081d425dbe)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Реальные слоты Iris и отказ без искусственного сигнала

Для первого открытия Iris различаются инициализация render на слоте 0, compute на 1 и последующие запросы по выбранному движку. Согласованы обработчики файла, профиля, backing и очереди. Неподдерживаемые пакеты не получают разрешение LOAD. Сохранены 39-битный VM и точечные права на workaround_bo.

[Входной SHA 3d35fa81](https://github.com/Cadiocto/Haiku-GPU/commit/3d35fa8126439c68d08b847d7087c065ea94e873)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Исправление подготовки трассировки Mesa

Отдельный прогон Iris №21 остановился при проверке сгенерированного C-кода до компиляции Mesa. Исправлен пробельный дефект преобразования. Состояние физической приёмки без изменений.

[Входной SHA 99086afc](https://github.com/Cadiocto/Haiku-GPU/commit/99086afcf8b9da7e918ba21707bd99604209fce8)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Повтор №142 и разделение контекстов эталона

Загрузка №142 на ноутбуке остаётся HOLD. Воспроизведены поздний отказ восстановления и потеря семи проверок видео после отказа Iris. Трассировка теперь отличает контексты чтения и записи, включает текстуры. Это проба без GPU.

[Входной SHA 3a03e3e3](https://github.com/Cadiocto/Haiku-GPU/commit/3a03e3e34b88ec2ac73f4510af643d2d98dc0e72)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Независимая приёмка №142 · физическая загрузка HOLD

Поставка №142 проверена. Запуск на Chuwi отложен. При открытии дисплея возможна работа BCS0 ещё до N150 GPU Test. Восстановление при штатном завершении не доказано. Сценарий при форме отказа из проверки Iris пропускает пользовательские видеопотоки. Подтверждение №115 ограничено тремя внеэкранными операциями. Физические 2D окон, 3D, композиция, аппаратное видео и плавность на №142 остаются без результата.

[Исходники №142](https://github.com/Cadiocto/Haiku-GPU/commit/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5) · [Отчёт агента b14c5d43](https://github.com/Cadiocto/Haiku-GPU/commit/b14c5d43d2b68672a3a8e553162a0011b968df5b) · [Заключение](experiments/run002/evidence/TL18-LEAD142/README-RU.md) · [Поручение](experiments/run002/evidence/TL18-LEAD142/01-AGENT-RU.md) · [Повтор](experiments/run002/evidence/TL18-LEAD142/TESTS.md)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №142 собран и проверен программно. Аппаратная приёмка открыта

[Единый Live №142](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52694197211/artifacts/18221800886) прошёл нативную сборку и две проверки загрузки. Нужен один запуск N150 GPU Test и один N150-Results.zip. Образ содержит ядро, RC2, app_server, Mesa Iris и частную видеосборку. Поставка пока не подтверждает ускорение рабочего стола, трёхмерной графики и семи видеопотоков на физической плате. Проверенные ранее BCS0 Fill/Copy/Fill относятся к №115. [Подробная матрица №142](experiments/run002/evidence/TL18-CODE15/REVIEW-142-RU.md).

[Входной SHA 299f56b4](https://github.com/Cadiocto/Haiku-GPU/commit/299f56b47f4bbfd1f05661b79519e3eb1ed6eac5)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · №141 прошёл. Подготовлен общий нативный кандидат

[№141, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52684232503) на 2aefc98c устранил сбой №140 и прошёл до конца. Это проверка восстановления, к ней не относятся изменения следующих четырёх коммитов. Новый кандидат объединяет рабочий стол, отложенную регистрацию после ручных измерений, частные приложения, общий сценарий и сверку возврата. В проверку состава добавлены пять событий ядра и проверка наличия ручных маршрутов и отчёта в самом ISO. Физические результаты №115 сохраняются отдельно.

[Входной SHA b6b87bd2](https://github.com/Cadiocto/Haiku-GPU/commit/b6b87bd2008b44e3d43e07c2c7391e749690cb9c)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Штатные классы MediaPlayer и независимые проверки после отказа GL

Оконный сценарий в частной сборке MediaPlayer теперь использует MediaTrackVideoSupplier, ProxyVideoSupplier и VideoView. Наблюдение заголовка кадра ограничено синхронным чтением в потоке теста. Системное приложение и обычный режим не заменяются. После отказа при разборе неподдерживаемой команды Iris проверяется весь путь до возврата файла, чтобы сохранить возможность выполнить оставшиеся независимые испытания. Режим BLOCKED не превращается в успех.

[Входной SHA 15e7b38d](https://github.com/Cadiocto/Haiku-GPU/commit/15e7b38db35230739a80c0e4b009276433d9724a)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Частичные окна, возврат проигрывателя и таблица результатов

Видимые участки окон на границе экрана допускаются к проверяемой отрисовке. На модели при прокрутке 959×639 устранены все 472 повторные полные очистки. Отказ дочернего декодера и программный резерв в строгом режиме AVC различаются. Для единого запуска добавлены RESULTS.tsv и сверка оконной нагрузки по двум снимкам системного журнала. Аппаратные FPS, поворот на панели и аппаратные кодеки на этом дереве не измерены.

[Входной SHA 85461d58](https://github.com/Cadiocto/Haiku-GPU/commit/85461d58b75fe174e2a7c86a7cf08085f39f55ac)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Связь результатов Iris и AVC с ядром. Оконная нагрузка

В общем сценарии добавлен завершающий тест частной сборки MediaPlayer с двумя видимыми окнами. Восемь кадров H.264 сопровождаются 16 операциями с окном. Фиксируются сроки PTS, чтение экрана, объёмы копий и возвраты. На реальном N150 этот маршрут ещё не запускался. Для обычной отрисовки Iris разобран второй инициализатор. Подтверждённой передачи пакета рисования 2464 байта пока нет.

[Входной SHA 09bb4930](https://github.com/Cadiocto/Haiku-GPU/commit/09bb4930cb823e58021b5437025882d973ecb58c)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Ручная проверка перед выдачей клиенту

В Live добавлен источник измерений для stageIris и stageMedia. Служба резервирует закрытые пулы до фиксации VT-d. Владелец экрана по ручной команде последовательно передаёт движки, проверяет возврат и завершает следующий кадр BCS тем же файлом. Успешные измерения могут открыть отдельный профиль. Добавлены обработка фрагментированных перемещений окон и продолжение проверенного потока AVC в отдельном клиенте. Аппаратное исполнение на этом SHA пока не измерено.

[Входной SHA 2aefc98c](https://github.com/Cadiocto/Haiku-GPU/commit/2aefc98c292c5aabaf1c5e72c801e675a4d3a281)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №15 · Восстановлены изменения №13 и исправлена проверка состава VA

В единую ветку вошли обе правки из RESCUE-15. Подготовлена повторная нативная проверка рабочего стола и семи видеопотоков. Образ пока не передавать на Chuwi. Результат №115 подтверждает три операции BCS0 вне экрана. На текущей ревизии для выдачи файлов Iris и VCS требуются результаты выполнения на плате.

[Входной SHA 780ba28f](https://github.com/Cadiocto/Haiku-GPU/commit/780ba28f219f0910ce992c2f64a119aa5d535298)

## 2026-12-30 · TL18 · Передача №13 → №15 · №140 завершилась ошибкой

Цель — единый Live ISO с рабочим ускорением окон, Mesa Iris, GPU-композицией и декодированием H.264, HEVC, VP9 и AV1. №139 и №140 завершились ошибкой. Решение о запуске на Chuwi отложено. На №115 ранее подтверждены только три операции BCS0 вне экрана. Контрольный SHA включает четыре коммита после запуска №140, в том числе WindowBuffer, гостевые эталоны CPU и повторное открытие Iris. VIDEO интегрирован в 77452d34. Следующая работа — восстановление правок, новая нативная проверка и доведение реальных маршрутов до подтверждаемого результата.

[База кода 7d5ccaff](https://github.com/Cadiocto/Haiku-GPU/commit/7d5ccaff0427d58d45d4c06457bc4f50963bf8e8) · [Порядок восстановления](experiments/run002/research/tl18-coordination/RESUME-15-RU.md) · [Комплект](experiments/run002/research/tl18-coordination/RESCUE-15.zip)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Два последовательных открытия контрольного клиента Iris

Для двух циклов EGL снято программное ограничение одной выдачи. Переход на второй файл допускается после закрытия первого, окончания DPC, очистки и подтверждения владения. Учётные данные первого открытия не переиспользуются. Это изменение не подменяет физическую квалификацию и не разрешает произвольные шейдеры.

[База 0ced9fcd](https://github.com/Cadiocto/Haiku-GPU/commit/0ced9fcd6218d71db6fe6888f7bb702bb5fc6300)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Нативная проверка семи профилей и разрядности VA

При повторной загрузке одноразовой копии в QEMU проверяем эталонные кадры семи коротких роликов из пакета Live. На N150 перед открытием декодера для теста сверяются точный профиль и формат поверхности. Для несовпадающей разрядности остаётся программный путь до передачи пакетов.

[База 77c73d92](https://github.com/Cadiocto/Haiku-GPU/commit/77c73d926a33a6999b2c43ac93015d18387b1ca2)

## 2026-12-30 · RUN002 / CP37-D · TL18 · После №140 · ускорение содержимого окна

Для составного рабочего стола подключены операции DrawingEngine в WindowBuffer к существующей проверяемой очереди BCS0. Содержимое, перенос окна и композиция непрозрачных слоёв в отчёте учитываются отдельно. Завершение на ноутбуке пока не подтверждено.

[База b786d3e9](https://github.com/Cadiocto/Haiku-GPU/commit/b786d3e9d03b1e70b426f8a3e10cfc459f4de00a)

## 2026-12-30 · RUN002 / CP37-D · TL18 · После запуска №140 · ручной запрос при занятом движке, AVP

Исправлен отказ ручной проверки, когда движок уже зарезервирован за Iris или частным видео. При доказанном отсутствии передачи владелец рабочего стола сохраняет BCS0. Проверка не открывает новых прав. Для AV1 строго проверяется отключённая аппаратная запись отчёта. Назначение полей статуса 46D4 остаётся неподтверждённым.

[База 65d8b822](https://github.com/Cadiocto/Haiku-GPU/commit/65d8b8223ba01181441ba1fa009fc130144ced66)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №139 · исправление проверки стека и единый запуск №140

[№139](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52586905442) завершена с ошибкой. Компоненты, host, CP35 и компиляция minimum-anyboot прошли. На этапе 5 остановка проверки стека в Gen12TileResources::image. ISO не выпущен. Для №140 изменён обход таблиц, сам анализатор и его пределы сохранены. GUI дважды проверяет логический экран до создания результатов. В портретном режиме можно выполнить поворот штатной панелью и повторить запуск без перезагрузки.

[База c8c86be5](https://github.com/Cadiocto/Haiku-GPU/commit/c8c86be5a0807c9bf36110288557dcd70373dc9f)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №140 · отказ RCS до LOAD и надёжность архива

Если RCS0 всё ещё в Legacy либо EL=0, собираем состояние платы и частоту счётчика под существующим владением. Возврат BCS проверяется до публикации результатов. Данные не дают права на выдачу Iris. Никаких новых BAR, изменений VT-d и записи конфигурации.

[База 8274ed22](https://github.com/Cadiocto/Haiku-GPU/commit/8274ed22fe2d7e59cb8fd2d6203f84769462837f)

## 2026-12-30 · RUN002 / CP37-D · TL18 · №140 · контроль пути FFmpeg и резерв AV1

К приватной libavcodec добавлен статический dav1d 1.5.1 для CPU. Выбор AV1 через VA по-прежнему явно требует av1 и подтверждённый медиаканал. Если выдачи нет, проверяем программные кадры семи профилей отдельно от исполнения на VCS0.

[База 9d8bd3d5](https://github.com/Cadiocto/Haiku-GPU/commit/9d8bd3d5db1a7239d836e374ca00373b0e4bb859)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Фиксированные пробы · возврат при холодном Legacy

Штатная передача BCS0 позволяет снять исходное состояние RCS0 или VD0 даже при холодном Legacy. При таком режиме либо нулевом первом EL_STATUS у RCS0 задание не передаётся, следующий независимый тест сохраняет шанс выполниться. Владелец проверяет состояние и точный возврат, клиент получает NOT_STARTED без подтверждения отрисовки. Повторный запуск той же пробы запрещён. Режимы не переключаются.

[База 53e50220](https://github.com/Cadiocto/Haiku-GPU/commit/53e5022009b98716f4ef71776acf4fa9c7bf45b9)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Одна загрузка · измерения RCS и VD0

Комплексная проверка сопоставляет физический PCI, поколение владельца, две выборки топологии RCS, три отсчёта CS_TIMESTAMP, конфигурацию генератора и фактическую передачу BCS→VD0→BCS. Для VD0 обязательны парные MOCS3, L3CC, PAT, AUX до и после работы, остановка и точная квитанция. Архив сохраняет результаты при отказе. Сырые данные ещё не получены на N150.

[База 5e467818](https://github.com/Cadiocto/Haiku-GPU/commit/5e467818e4f0b71756257483d1c987809937260e)

## 2026-12-30 · RUN002 / CP37-D · TL18 · Композитор · полноразмерный NV12 и P010

DesktopVideo и клиент EGL теперь компилируют один и тот же фрагментный шейдер. Два контекста записи и два чтения за два открытия. После 32 кадров с текстурами проверяются четыре кадра 1200×1920, шаг 4800, логический фон 1920×1200. Проверены повороты 90° и 270°, масштаб ×6, BT.601/709, прозрачность, перекрытое окно. Программные llvmpipe и softpipe прошли. Проверки scanout, VCS и Mesa на самом N150 остаются отдельными.

[База 13365b08](https://github.com/Cadiocto/Haiku-GPU/commit/13365b08e523d0be26ebc93f3e6fa28725d77183)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №13 · привязка ролей к модулю платформы и проверка архива

В desktop Live внешние iris_authority/v1, media_authority/v1 и qualification/v1 добавлены в modules[] модуля n150_platform_46d4_contract. Потребитель и выдающий модуль разделены. На холодной плате сохраняется прежний путь BCS и отдельных тестов RCS и VCS. Нужны реальные доказательства платы и отдельное назначение процесса, успешный open не предоставляет полномочий.

[База 2477b9f7](https://github.com/Cadiocto/Haiku-GPU/commit/2477b9f7d9dc41a235938a2bf58fec5e74d093a1)

## 2026-12-29 · RUN002 / CP37-D · TL18 · После запуска №139 · сверка результатов

При повторной проверке на модели обнаружены ложные подтверждения слоёв другого клиента и несовпадения видеопрофилей с разрешениями. Проверяются точные generation, client, квитанция, профиль, пара AVC, serial и маска квалификации. Не принимать результат из одной строки PASS.

[База 9672620c](https://github.com/Cadiocto/Haiku-GPU/commit/9672620c32ccd324dc07ef01263791b4109c3993)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №139 · единое приложение на Live

Общий пакет N150 GPU Test для ручного запуска после появления рабочего стола. Копирование ярлыка не запускает испытания. Режим позднего поворота проверяет отдельный буфер до создания окон, не переписывает настройки и допускает только повторно проверенную привязку. Точное отрицательное подтверждение до попытки pause сохраняет BCS-клиент для следующего двигателя.

[База 904eb20e](https://github.com/Cadiocto/Haiku-GPU/commit/904eb20e79f3dc5fb47c89ab754b8b7d7fb5fd01)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №138 · исправлен анализ стека, квитанции №139

Сбой воспроизведён на GCC 14 с защитой стека. Исправлен анализатор. Для Live подготовлен учёт завершённых BCS-заданий, возврата владельца и измерение частоты при ручном тесте RCS. Сохранены VT-d и отказ при потере владения.

[База ec27fa89](https://github.com/Cadiocto/Haiku-GPU/commit/ec27fa89eac05d2884863cbd0570ee991bb3bbbf)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №139 · эталоны OpenGL и VIDEO

Сохранены два набора для общего Live. Шейдерный тест EGL смешивает две текстуры с поворотом и масштабированием. Direct сравнивает каждый байт NV12/P010, PTS и повторы на семи потоках. Видеотест не объявляет аппаратный PASS по одному лишь ответу VA.

[База 0b571c25](https://github.com/Cadiocto/Haiku-GPU/commit/0b571c2515d2067ea18643a5289e6ce9c56c4890)

## 2026-12-29 · RUN002 / CP37-D · TL18 · №139 · AV1 и обрыв кадра

Исполнитель №13 сохранил VIDEO и интегрировал TL18-AV1-13. Последняя ссылка на незавершённый VA-кадр освобождает буферы до снятия ссылки на аппаратное устройство. №138 проверяет более раннюю ревизию.

[База f6e3757c](https://github.com/Cadiocto/Haiku-GPU/commit/f6e3757c86353bf3852fa223110ca7c3f909b3e0)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · настоящий show_existing_frame и один буфер чтения на сессию

Проверен повторный показ старой поверхности без дополнительной отправки с FFmpeg 6.1.5, реальным загрузчиком libva, iHD и моделью NativeTileSession. Для HEVC и плиточных форматов сессия повторно использует точный по размеру буфер чтения до UNBIND. В модельных проверках кадры по-прежнему поставляет CPU. Результаты не переносятся на физический VCS0.

[База 77452d34](https://github.com/Cadiocto/Haiku-GPU/commit/77452d34de265ea718624cb13bd1451df87a53a7)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · принят VIDEO от №14 на системной базе №138

На общей ветке объединены системные изменения 13 и пакет VIDEO с восстановленным кодом 12 и исправлениями 14. Новая версия обрабатывает повторное использование ожидающей поверхности AVC, границу IDR при HEVC и массивы параметров AV1. Сверены libva, iHD и FFmpeg на Linux. Физического запуска не было. [№138](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52576358273) на 5310e035 стартовала до приёма VIDEO, её образ не содержит этот патч.

[База 5310e035](https://github.com/Cadiocto/Haiku-GPU/commit/5310e035e3b4ac44c441c01dba1c59f5f1f5b33c)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · исправление после №137 и поставщики Iris и видео

[№137](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52573662675) остановилась в проверке журналов до нативной компиляции. Устранена причина, запрошен единый следующий Live. На [Iris №19](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52574405754) прошли две цепочки с полными буферами. Драйвер теперь сравнивает всю программу со сверенным эталоном. Реализованы таблицы iris_authority/v1 и media_authority/v1 и их проверки в отдельном объекте. У N150 пока нет аппаратных результатов для активации этих таблиц в системе. AV1 удержан.

[База e7af5e24](https://github.com/Cadiocto/Haiku-GPU/commit/e7af5e24ab15ceaec36ff3b238cf52b2a291f5ed)

## 2026-12-29 · RUN002 / CP37-D · TL18 · 13 · Iris с полными буферами и окно №24

На 2efdd5a3 прошла [программная композиция №24](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52573662605). На llvmpipe проверены 112 кадров, 224 поворота и 448 удержаний. Включена отдельная проверка повтора коротких запросов с полными объектами Mesa. Статус физического устройства не меняется.

[База 2efdd5a3](https://github.com/Cadiocto/Haiku-GPU/commit/2efdd5a35fb6f108151c78dfbb0862dc2c4af59c)

## 2026-12-29 · RUN002 / CP37-D · TL18 · Общий рабочий стол, повторные запросы Iris и файловая сессия VP9

Исполнитель №13 восстановил все три части RESCUE. В app_server изменены пакетные перемещения, в Direct выводятся изменённые строки и время публикации BView. Ядро проверяет последовательность Iris с короткими повторами и связывает VLD с владельцем VP9. [Захват Iris №18](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52572366375) запущен отдельно на 3fad6fa2. Измерений на N150 нет.

[База 3fad6fa2](https://github.com/Cadiocto/Haiku-GPU/commit/3fad6fa2a09c77cd97fb35ea8a7d595a3dd22ab5)

## 2026-12-29 · RUN002 / CP37-D · TL18 · Передача №13 и контрольная программа Iris

Интеграцию принял исполнитель №13. Состав Live №136 проверен по артефакту 18163993503. Оба старта QEMU прошли с чужим VGA. В HPKG присутствуют app_server, n150_render, n150_offscreen_review, N150Player, FFmpeg и renku_iHD. На N150 новый рабочий стол, Iris и видео ещё не проверены.

[База f17b99a6](https://github.com/Cadiocto/Haiku-GPU/commit/f17b99a6f16d4179f730e1f1d6276e7be7051d80)

## 2026-12-29 · RUN002 / CP37-D · TL18 · передача интеграции и проверка замечаний VIDEO

Чат 11 достиг предела. Роль основного интегратора передаётся ХАЙКУ КОД 13 в рамках TEAM-RU.md. За 12 сохранена пользовательская часть VIDEO. Подтверждение готового VIDEO.zip пока не получено. Главные системные задачи — реальные поставщики Iris и видео, завершение на RCS0/VCS0, нативная привязка VP9/AV1 и единый Live с 2D и композицией. Аппаратной приёмки новых функций нет.

[Передача 11 → 13 и восстановленные исходники](experiments/run002/research/tl18-coordination/RESUME-13-RU.md) · [База кода](https://github.com/Cadiocto/Haiku-GPU/commit/e4704d04a197cfb457d442badb32afa6140ef7ab)

## 2026-12-29 · RUN002 / CP37-D · TL18 · Пакетная прокрутка и перемещение, границы VIDEO

DrawingEngine группирует 2–16 видимых фрагментов CopyRegion до 230400 пикселей. Учёт TL18 frame_moves, возврат к CPU без повторной обработки. Direct обновляет видимую область BView, полный вывод при смене геометрии и expose.

Все семь путей VIDEO и tests/run002-tl18-video/ свободны для 12 на 76db8f83327c453116d12519558be420f28243dd. ХАЙКУ КОД 11 сохраняет незавершённый RCS отдельно, отвечает за систему, приёмку патча на актуальной базе, Actions и единый Live. Правила из research/tl18-coordination/TEAM-RU.md приняты. База [76db8f83](https://github.com/Cadiocto/Haiku-GPU/commit/76db8f83327c453116d12519558be420f28243dd).

## 2026-12-29 · RUN002 / CP37-D · TL18 · разделение работы над системой и видео

ХАЙКУ КОД 11 отвечает за аппаратную часть, 2D, композицию, Iris, системный VCS0 и единый Live. ХАЙКУ КОД 12 — VIDEO получает отдельную локальную копию для FFmpeg и VA-API. Реализацию публикует только 11. Назначение подготовлено, получение задания вторым исполнителем пока не подтверждено. Статус аппаратной приёмки без изменений.

[Зоны ответственности и передача VIDEO](experiments/run002/research/tl18-coordination/TEAM-RU.md) · [База решения](https://github.com/Cadiocto/Haiku-GPU/commit/1b0465385c2ca391f8d683e98d45bdd4eb056d9f)

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · единое правило GGTT v4 для десктопа, RCS и VCS

Проверены 18 записей RCS и 6 VCS на моделях с ненулевыми неактивными записями. Восстановлены все 512 слов. На ноутбуке всё ещё нужно подтвердить 16 последовательных мест и 2 дополнительных для RCS, 6 последовательных для VCS.

Устранено требование нулевого исходного слова в окнах RCS0 и VCS0. Точные исходные значения сохраняются только в уже защищённой странице GGTT. Не допускаются активные, LM, stolen/GOP, BCS и запись 511. Условия VT-d и единственного владельца сохранены. База [abfb8ba7](https://github.com/Cadiocto/Haiku-GPU/commit/abfb8ba75535120a251fb0c1b48c553c1df26d94).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · меньше передаваемых данных в окне N150Player

Повтор 45 с 1080p60, 2635/2700, 65 пропусков. Испытания выполнялись на llvmpipe с моделью VA. Нужен вывод на физическую панель.

Для полумасштабного вывода в 960×540 прямой путь из VAImage в две RG-текстуры уменьшает объём GL с 3 133 440 до 2 073 600 байт на кадр. Поддержаны NV12 и P010. Сохранены общий путь и резервная отрисовка. База [65c7077e](https://github.com/Cadiocto/Haiku-GPU/commit/65c7077e4f289892a9f916d5a8be1043700b1533).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · отложенный возврат файлов после последнего вызова devfs

Проверены одиночный и двойной B_BUSY после восьми кадров HEVC. Старый повторный вызов Free из теста убран. В реальной devfs такого вызова нет.

NativeRenderDriver.cpp учитывает закрытые файлы при отложенном возврате ресурсов. Сначала ограниченный повтор очистки, затем возврат при следующем открытии или выгрузке. Неопределённый результат устройства сохраняет ссылки и занимает одно из восьми мест. База [8d4824a6](https://github.com/Cadiocto/Haiku-GPU/commit/8d4824a631c304c94b05c9198f8547c840580a15).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · корректное прерывание открытия Iris и проверка состава №136

№136 прошли 68 контрольных сумм девяти нативных манифестов. Отдельный HPKG идентифицирован и не устанавливается поверх Live. Включение Direct в образ ещё требует проверки.

При отзыве полномочий между проверками открытия очищается неопубликованная привязка. При отказе уже привязанного порта сериал больше не выдаётся. Проверка доступности видеосервиса в файле стала атомарной. Полномочия и передача роли остаются под sLock. База [7f316b7f](https://github.com/Cadiocto/Haiku-GPU/commit/7f316b7ff5973fe5c5a3a7d6946294b5098de6fc).

## 2026-12-29 · RUN002 / CP37-D · TL18 · TL18 · Live-сервис, повторные клиенты Iris и порт видео

№136 на cf885fd6 прошёл native-components и software-window №23. Идёт offline-bcs0. Изменения после cf885fd6 требуют следующей объединённой сборки.

Файловые обработчики Iris и media перенесены из отдельного REL в дерево desktop Live. Сохранены 120 байт ABI v7. Модуль media_port/v1 на 48 байт сверяет родительский сервис и удерживается на время файла. Политики внешних клиентов отдельно, без поставщика доступ к ускорению закрыт. Восемь чистых повторных открытий Iris на модели. База [7174dc6c](https://github.com/Cadiocto/Haiku-GPU/commit/7174dc6cb63701f12e13dff27cb4daf7ca8b1136).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Отдельный отчёт рабочего стола и пустой M2

n150-candidate-report и live-capture-bcs0 сохраняют два чтения статуса M2 NOT_RUN, сверяют SID, BUILD и диагностику шести стадий от owner_module до desktop_bind. Устаревший отчёт M2, посторонняя VGA и RootFS RC2 не меняются.

Профиль cf885fd6 и следующих desktop запускает единственную проверочную заливку 64×32 при desktop_start. Для этого профиля в modules[] зарегистрирован gN150BootReport без start_once. Применять к нему ожидание четырёх операций M2 ошибочно. У №136 ещё старый отчёт. База [f02a788d](https://github.com/Cadiocto/Haiku-GPU/commit/f02a788d7d2434ea0898cdd9dedcac398415704f).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Оконный GLSL для NV12 и P010

В N150VideoSession, Run002YuvDisplay и DesktopVideo добавлен специальный шейдер оконного воспроизведения для совпадающих размеров, двух плоскостей и непрозрачного полного клипа. Сохранены общий путь преобразования и возврат при ошибке линковки.

В [№136](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52558325881) на cf885fd6 этапы 6 и 7 успешны, включая сборку EGL-клиента после исправления №135. Эта оптимизация подготовлена после фиксации №136. Физических результатов нет. База [4bd2fd3f](https://github.com/Cadiocto/Haiku-GPU/commit/4bd2fd3f821c4b242adcb8a2788f21703f68e82a).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Маршрут VP9/AV1 и подтверждённая трасса Iris №17

Gen12TileProgram, NativeTileDesktop и NativeTileQueue исключают повторную очистку закреплённой нулевой опоры. В tests/run002-tile-program реальный загрузчик FFmpeg/libva и renku_iHD подключены к NativeTileFile с повторным использованием VAImage.

[CPU Iris №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52557699131) на f2d838cf SUCCESS. Сверены 33/33 записей, архив 18160297172 SHA256 10353488c7bd664a43b2be68611be0f472fdb61e22aa07f8c775a75d49a5a4c5. [Объединённый №136](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52558325881) на cf885fd629e5c62f1627120dd35f82fc81490bf9 уже запущен, текущие изменения будут только в следующей сборке. База [cf885fd6](https://github.com/Cadiocto/Haiku-GPU/commit/cf885fd629e5c62f1627120dd35f82fc81490bf9).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Объединение после №135 и широкая прокрутка DrawingEngine

Для одной большой прокрутки N150FrameClient может объединить чтение источника с инициализацией снимка и сторожевых байтов. Включение только N150_OVERLAP_SCROLL=1 при пересечении от половины экрана. В Live пока оставлен прежний вариант из-за разброса p99.

Следующий единый запуск с Direct внутри Live, без установки отдельного HPKG. Применены 6cfaad40 и e7092d35, исправление EGL 7ac36867, контроль частных загрузчиков 28096118, повторы Iris b260a266, AVC/HEVC 6bf6ec6e. Аппаратные результаты №114 и №115 и RC2 сохранены. База [6bf6ec6e](https://github.com/Cadiocto/Haiku-GPU/commit/6bf6ec6e8c520067c42f6822b96497dfb6df5f2e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Частный транспорт AVC и HEVC от FFmpeg 6 до владельца VCS

Подключены выбор семейства на файл, повторная проверка полномочий, привязка VCS и приостановка BCS, освобождение при отказе. Исправлена очистка объектов AVC после отказа SUBMIT. В n150_private_controls.o добавлен NativeVcsEngine.

Ветка с интеграцией 6cfaad40 и e7092d35. NativeMediaAuthority, NativeMediaDesktop, NativeMediaPort, NativeRenderService, RenderMediaFile/Session, renku_iHD, staging, tests/run002-tl17, tl18 и media-file. RC2 и правила адресации не менялись. База [f2d838cf](https://github.com/Cadiocto/Haiku-GPU/commit/f2d838cff0f3020328cbfc2c59b741f74f909708).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Mesa XML и проверка 40 объектов повторной отправки

Для двух форм 3DPRIMITIVE проверяются бит 11 и размер из Gen12 XML. Сопоставляются повторный и независимый программный объект, VA, последовательности fence, изменения содержимого и пять снимков.

Исправление CPU №16. В research/tl18-iris изменены layout.py, capture.sh, client-capture.sh, snapshot.c. Добавлены test-primitive.py и repeat-inputs.py. Применяется только к эталонной задаче без устройства. База [9572f402](https://github.com/Cadiocto/Haiku-GPU/commit/9572f4027025952e8cc17cc3967574c20459a4d9).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct 1080p60 и серия коротких команд Iris №16

В tests/run002-tl18-desktop добавлены 60 Гц и размер GOP в direct-player, direct-plugin, soak-window и timeline. В tests/run002-iris и research/tl18-iris/RepeatTrace.h закреплены пять запросов одного контекста Mesa.

[CPU №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52554561756) FAIL на выборе двух форм 3DPRIMITIVE в XML у байта 1324. Архив 18157903750 SHA256 568b46c16eda81ec131dd1bf4b1447306ce4c612744347d8bdb17c2fd272df4d. GPU не исполнялся. База [b260a266](https://github.com/Cadiocto/Haiku-GPU/commit/b260a266ba4e3966c793a356303b9c41f9e45fcf).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris в одном контексте и разбор двух отказов №135

RcsContext, NativeRcsIrisSession, NativeRcsIrisQueue и NativeRcsDesktop разрешают серию полных compute после начального render с проверкой предшествующего fine fence, GEM, VM, таблиц и программы. Повторный короткий запрос Mesa 184 B пока не допускается.

На 0df7807e [№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889) FAIL. Архив 18160295151 SHA256 25f404a4e7459a402e2b8882c8ce483519da3df8e8716d9bb3a55c0d93057fa4. Ошибка loader.py:183 помешала созданию native-iris/IRIS.sha256. Direct после успешной линковки остановлен именно на отсутствии этого файла. Исправление 7ac36867 уже в ветке. Live не запускался. RC2 не менялся. База [28096118](https://github.com/Cadiocto/Haiku-GPU/commit/28096118b38774f564078d718745294fa7704b91).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct · запуск двух проверок нативных загрузчиков из гостя

В режиме desktop с частной Mesa после семи проверок запускаются N150Player --verify-private-loader и n150-va-direct --verify-window-loader на второй одноразовой копии. Проверяются точные Media Kit, FFmpeg, EGL, DRM и VA, инициализация окна, BView и двух BBitmap. Установленного автозапуска нет.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1. Кросс-сборка libdrm, EGL и Iris успешна. Ошибка клиентского шага учитывается отдельно. Новые проверки предназначены для следующего объединённого образа. База [358dd751](https://github.com/Cadiocto/Haiku-GPU/commit/358dd7513632bc6988a82b5f9206f398d3413374).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Рабочий стол · переход к композиции после ручного поворота

В отдельном профиле TL18_LATE_ROTATION=1 при начальном угле 0° до создания окон проверяется внеэкранная операция. До смены ориентации слои рисует CPU. После 90° или 270° требуется подтверждение новой привязки и первого пакета даже при прежнем адресе буфера. При сбое нет повторного исполнения.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889) ещё собирает независимые компоненты. В него не входят поздний поворот и исправление теста клиента. RC2 и сохранённый поворот остаются без изменений. База [7ac36867](https://github.com/Cadiocto/Haiku-GPU/commit/7ac3686757ba49499b6b771d570c6675375074d5).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №135 · проверка третьего вызова iris-client

tests/run002-iris/loader.py требует точную последовательность --verify-loader, --software, --check-texture-images для обеих копий клиента. check-native.py дополнительно требует режим проверки изображений и точки входа создания, привязки и уничтожения.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889/job/162595845464), попытка 1, 0df7807e. Шаг 7 сообщил об ошибке, независимые шаги не прерывались. Конкурирующего запуска нет. База [a99b5f9a](https://github.com/Cadiocto/Haiku-GPU/commit/a99b5f9a4ae41861f76dbd80866cf2f7882eebf1).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · проверка устройства, времени и изоляции получателя

NativeRcsIrisMeasurements сверяет PCI, обе половины BAR0 и BAR2, DMAR, scanout, топологию и два наблюдения RenderPower. Уже выданная политика проверяется для одной команды и номера открытия. Три чтения часов дают два независимых интервала.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, 0df7807e. Шаг 7 остановлен, остальные проверки компонентов продолжаются. Локально воспроизведено устаревшее ожидание двух запусков в loader.py. Исправление проверяется отдельно. База [0d36afbf](https://github.com/Cadiocto/Haiku-GPU/commit/0d36afbf709041c88ddacaf86c1449e23f44d2d1).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VP9 и AV1 · чтение последнего завершённого слота VCS

NativeTileFile связывает SUBMIT, WAIT и READ с NativeTileDesktop и NativeTileQueue после частного BIND. Добавлена синхронизация выходной поверхности и MV до обновления истории, проверка отзыва прав и очистка снимка при отказе. В NV12 и P010 для видимых 1080 строк учтено смещение UV после 1088 строк.

После старта [№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, 0df7807e. Этот код в его ISO отсутствует. Очередь и преобразование работают на RAM с заполнением поверхности Tile Y эталоном CPU. Проверка не подтверждает аппаратное декодирование. База [6ed3c3fe](https://github.com/Cadiocto/Haiku-GPU/commit/6ed3c3fe28939370cb33e330adf26043dc55b2fa).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · первые кадры и повторные запросы из исходника клиента

Стенд tl18-iris использует участки iris-client.cpp для инициализации EGL, работы с текстурой, вершинным буфером и SSBO. Добавлены четыре последовательные выдачи compute в одном контексте с отдельными fence. Пакеты остаются только во временном каталоге.

[№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, остаётся единственной нативной сборкой. Отдельная проверка исходников Mesa на CPU не меняет Live и не предоставляет допуск RCS. База [4dcb5ef1](https://github.com/Cadiocto/Haiku-GPU/commit/4dcb5ef1a7cc2c14db472a8b956c0e91fedf6a1d).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · привязка поставщика очереди к открытию и закрытию файла

Только в отдельном объекте N150_DESKTOP_IRIS_PORT. Перед резервированием арены проверяются независимый источник программы, 65536 байт кода и загрузочная выдача. После клонирования привязка требует подтверждения команды, поколения и конкретного открытия файла. Завершение DPC производится вне блокировки рабочего стола.

После старта [№135](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812889), попытка 1, 0df7807e089ae18cfc72564ce01712900f735674. Данный блок ещё не входит в эту сборку. [Окна №22](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812933) прошли, [архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52551812933/artifacts/18157671740) SHA-256 f4f45980145a4c54e5fc62afa73f99d0ee46f40e765f0cace0eb26f4ae4ba196, проверены 7+14 сумм, 112 кадров и 224 поворота на CPU. База [0df7807e](https://github.com/Cadiocto/Haiku-GPU/commit/0df7807e089ae18cfc72564ce01712900f735674).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Общий профиль Live · композиция с проверкой пикселей перед включением

Перед созданием окон профиль TL18 разрешает композитору использовать текущую пару буферов после подтверждения заливки и копирования, точного сравнения 256 пикселей и восстановления исходных 1024 байт. Потеря ответа или смена буфера возвращает обработку на CPU без повтора. В сборку также входят Direct из 6cfaad40, проверка четырёх форматов EGLImage и оптимизации плеера.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) и [Iris №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936) завершены успешно. Запрошена одна новая нативная сборка. Работа на физическом 46D4 не подтверждена. RC2, безопасный режим, сохранённый выбор пользователя и поворот не изменены. База [bbe7612f](https://github.com/Cadiocto/Haiku-GPU/commit/bbe7612fe90462e1e53e2da671cac49792880a19).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Mesa Haiku · подключён EGLImage и добавлен седьмой тест гостя

stage-iris.py встраивает реализацию texture-image.inc в частный egl_haiku.cpp. Зарегистрированы методы KHR и оба обратных вызова экрана Gallium, только для GL_TEXTURE_2D. В guest_probes после softpipe добавлен обязательный отдельный процесс проверки двух независимых GL-контекстов.

[Iris №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936), попытка 1, 21cd8d16eb040dd0e3a62752669c3d3b07ec7450, [архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936/artifacts/18156352907) SHA-256 326a73503868fb58fb816d1f262626730d8801ad6c0b6f9a7c74503a78f35329. Все 19 записей проверены. Отдельная проверка API на CPU прошла, нативная линковка и запуск новых методов ещё впереди. База [726b67ff](https://github.com/Cadiocto/Haiku-GPU/commit/726b67ff995404ab08d6498d9f8a061dce4a935c).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №134 · обе загрузки QEMU прошли, образ сверен

Нативные компоненты и Live успешны, включая отдельный Direct HPKG. Исправление сбоя №133 при поиске системных данных подтверждено. На QEMU прошли две загрузки и шесть клиентских проверок, включая 35840 пикселей softpipe, 1740800 пикселей BView и проверку библиотек.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470), попытка 1, исходники 1b47c9406b11940ab64c69883e980210b35fa1f4, дерево e0cc2a562703563382eb87f11e3481e0100cb722, RenkuOS 1bc93cc8. [Архив ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/artifacts/18156603846), SHA-256 образа `da7ce5e3e5e289b8cf39761037d845e96b24cd32c0b133be49bdbce1cf318685`, 323813376 байт. Аппаратное испытание не проводилось. RC2 не менялся. База [e24181f4](https://github.com/Cadiocto/Haiku-GPU/commit/e24181f4a156da562f3aae8b3b4142e2381f7429).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Клиент Iris · обмен плоскостями Y и UV через EGLImage

iris-client --check-texture-images открывает независимые контексты записи и чтения, проверяет обновления R8UI, RG8UI, R16UI, RG16UI, смену разрешения и время жизни после удаления источника и EGLImage.

Проверка с CPU-загрузкой и чтением. Устройство, передача через VCS, scanout и аппаратное исполнение RCS не подтверждены. Старый Direct №134 повторно проверен на 68 входах и эталонной базе №132. База [413cdd90](https://github.com/Cadiocto/Haiku-GPU/commit/413cdd90aceff7a74898e18362424eef0430c779).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct · время показа и непрерывный повтор AVC

Переключение контекста перенесено до ожидания, при EINTR срок пересчитывается. Для совпадающих размеров убраны деления в шейдере. check-soak.sh проверяет паузу, seek, два EOF и непрерывный повтор.

Закрытая группа кадров AVC, программный эталон, модель VLD, llvmpipe и PCM в файл. Нативный вывод, звук и декодирование не измерялись. [Iris №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52549683936) проверяет API EGL на CPU отдельно от [№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470). База [21cd8d16](https://github.com/Cadiocto/Haiku-GPU/commit/21cd8d16eb040dd0e3a62752669c3d3b07ec7450).

## 2026-12-29 · RUN002 / CP37-D · TL18 · EGLImage из GL_TEXTURE_2D на одном экране Gallium

Подготовлены методы создания, проверки и удаления EGLImage. Ссылка на pipe_resource удерживается до завершения чтения. Экспорт между устройствами не реализован.

Изолированная проверка API на CPU. Этап 4 Live №134 продолжается. RC2 и поворот без изменений. База [60a9302e](https://github.com/Cadiocto/Haiku-GPU/commit/60a9302e3e24bb6e1bbe8488b5e8051172b82da3).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Видеотекстуры и повторные выдачи EGLImage

На семи профилях пройдены 21 вариант загрузки и 824832000 пикселей с llvmpipe. За 112 кадров создано и освобождено по 86 объектов вместо 224. Повторных выдач 69. При смене контекста старые объекты отклонены.

На общем дереве с 6cfaad40 и e7092d35 объединены правки N150VideoSession, direct-worker и video.cpp. В поддерживающем контексте доступно повторное использование пар EGLImage. Путь VAImage сохраняется, учитываются обе передачи даже при последующей ошибке. У №134 интерфейса создания изображений в Haiku EGL ещё нет. База [d8d6b2fd](https://github.com/Cadiocto/Haiku-GPU/commit/d8d6b2fdbc8c2b16818b6a28c0739a68be7d9125).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Видимые участки BView и смешанная композиция окон

На закреплённой версии RenkuOS COMPOSITED_DESKTOP_DEFAULT=false. Настройка, двойной буфер, безопасный режим и переключение страниц определяют реальный маршрут отрисовки. В Linux проверены два маршрута на моделях окна и экрана.

desktop-visible.patch встраивает передачу до 16 участков непрозрачной заливки одним запросом. Композитор проверяет покрытие повреждения, не публикует неполную сцену и оставляет CPU только неподтверждённую часть. RC2, поворот и штатная настройка рабочего стола сохранены. База [e7092d35](https://github.com/Cadiocto/Haiku-GPU/commit/e7092d35bd8dea0d68939abe007296b501436a03).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Повторная проверка архивов №133 и №134

В [6cfaad40](https://github.com/Cadiocto/Haiku-GPU/commit/6cfaad409ee355af5cba71f6d24d103cf499a6e6) объединены N150Player для следующей desktop Live, HEVC I/P, оптимизация чтения окна, поворота и клиента Iris. При повторном испытании №134 обнаружилось сравнение с более новым клиентом. Исправлен только анализ прежних архивов. Для сборки Live сохранена проверка текущих исходников. Аппаратной приёмки нет.

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct в desktop Live, HEVC I/P, окно и Iris

В следующем desktop Live проверять N150Player вместе с частным Media Kit, рабочим процессом, VA и Mesa одного запуска. Штатный MediaPlayer сохранён. Исправлен выбор HEVC Main/Main10 для явно заданного ограниченного I/P. Внеэкранный клиент OpenGL обходится без дополнительной поверхности на EGL 1.5 или KHR. Сокращено чтение неизменных полос в окне. Поворот небольших областей ускорен на CPU.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) собрана из более раннего кода, её нативные компоненты прошли проверку. В этом коммите подтверждена только работа на хосте. До приёмки нужны фактические завершения BCS0 рабочего стола, Iris/RCS0, декодирование на VCS0 для всех четырёх кодеков, композиция и измерения панели. [Протокол и команды](experiments/run002/evidence/TL18-DIRECT-LIVE/validation.md).

База [1398fa52](https://github.com/Cadiocto/Haiku-GPU/commit/1398fa52c04d04c402012adbf4526debca59d377).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №134 собрал нативные компоненты и пакет Direct

Ошибка создания HPKG из №133 устранена. Сборка содержит Mesa Iris, клиент, вариант рабочего стола с render_service/v7 и peer/v3, отдельный REL для частных интерфейсов, неустановленный пакет Direct с шестью входными файлами. RC2 и поворот сохранены.

[Задание 162559699376](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/job/162559699376) успешно на попытке 1, SHA 1b47c9406b11940ab64c69883e980210b35fa1f4, дерево e0cc2a562703563382eb87f11e3481e0100cb722. [Архив 18155720626](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/artifacts/18155720626), SHA-256 b1d7d2a3b110fc5e70963f7456f07fb26c79f7dc01cb722b87444846e139513f. [Live](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470/job/162576017666) выполняется. База [26a16818](https://github.com/Cadiocto/Haiku-GPU/commit/26a168185980a9c2f0a0e8a47fffbdcfd2de8ed2).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Завершение Iris без пользовательского ожидания

Смоделированы оба порядка завершения. Поток файла может первым получить результат, а фоновая обработка может вернуть управление BCS до ожидания файла. Преждевременное закрытие владельца отклонено.

В частном профиле NativeRcsIrisPort ставит обработчик в отдельную очередь до выдачи работы. При отказе очереди выполнение не начинается. Между опросами блокировка экрана свободна. Завершение для файла выдаётся один раз. В обычной Live-сборке провайдер не зарегистрирован. База [f3e8a16c](https://github.com/Cadiocto/Haiku-GPU/commit/f3e8a16c1a339baccddc24e2b2a732143a14fd0e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct без чтения отброшенных кадров

При 1080p24 обработано 312 кадров, показано 284, пропущено 23, ещё пять были до позиции старта. При 30 кадрах в секунду из 390 показано 350, пропущено 35 и пять предварительных. Ранних показов не было. Исполнение VA моделировалось.

N150DirectDisplay, Worker и Slot пропускают чтение и загрузку в GL для кадров, отброшенных после WAIT. Следующий кадр готовится заранее в пределах одного периода, максимум 50 мс. Срок показа сохраняется. RC2 и поворот не затрагиваются. База [69dd3891](https://github.com/Cadiocto/Haiku-GPU/commit/69dd389131d09085c5d4e380b159237b265b231d).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Цвет SDR и размеры кадра в Media Kit и N150Player

На входе full-range BT.709 прежняя конфигурация swscale сообщала range=0 вместо 1 и коэффициент 104597 вместо 117489. В новом пути SSE2 и скалярный остаток проверяются по независимому цветовому эталону. Для неподдерживаемых форматов сохранено штатное преобразование.

Run002VideoConvert, Run002YuvDisplay, N150VaTransfer и AvPlaneUpload учитывают полный и ограниченный диапазоны BT.601 и BT.709. Добавлены обработка краёв и поддержка 854×480. Поля crop, ещё не применённые в Media Kit, остаются на штатном пути. Поворот и RC2 сохранены. База [90bf0b84](https://github.com/Cadiocto/Haiku-GPU/commit/90bf0b846dc346301517e1063a820503710d65fb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Сериализация Iris и поток кадров

На закреплённом коммите [№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) 1b47c9406b11940ab64c69883e980210b35fa1f4 обе полные локальные проверки успешно завершились. Стенд Iris после этого коммита связывает разрешённого клиента с gN150RenderService.rcs. В Live пока нет регистрации рабочего провайдера.

Частный профиль N150_DESKTOP_IRIS_PORT разделяет резервирование памяти до запуска рабочего стола и разрешение конкретного файла после получения поколения. До привязки нет доступа. Ожидание файла уступает блокировку рабочего стола между проверками. RC2, поворот и состав установленной системы сохранены. База [719dd916](https://github.com/Cadiocto/Haiku-GPU/commit/719dd9161807d19c44d68eefb222891eff327963).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Занятый движок и продолжение 2D после паузы

На модели после пауз RCS и VCS со свежими пикселями принята следующая операция BLT. Неполные ответы и изменение поколения отклонены. Сборка №134 выполняется на 1b47c940 без этих правок. Локальная полная проверка BCS на этом SHA прошла.

Для валидного REGIONS при подтверждённой паузе BCS владелец возвращает DEFERRED до обмена данными. Клиент проверяет весь ответ, оставляет текущую область CPU и на следующем кадре заново читает источник. Номер задания не расходуется. Потеря ответа или расхождение прерывает поток. Формат структуры 592 байта, RC2 и поворот сохранены. База [7a049e4d](https://github.com/Cadiocto/Haiku-GPU/commit/7a049e4d30fe0793cd7a74c9d5c62fc1512ce2e4).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Фрагменты окон и время подготовки слоя

На 2148 парах кадров со смешанной нагрузкой p50 и p95 снизились с 5,45 и 11,02 до 5,12 и 9,65 мс. p99 вырос с 20,09 до 23,10 мс. Время подготовки исследовано отдельно от ожидания ioctl.

N150FrameClient за один проход подготавливает разрозненные непрозрачные COPY при совпадающих координатах чистых буферов. Сверяются все 9216000 байт. Ограничение N150_LAYER_ADMISSION_US оставлено выключенным по умолчанию. RC2 и оба поворота сохранены. База [d492ea60](https://github.com/Cadiocto/Haiku-GPU/commit/d492ea60cf9565a732261b01ac9c1a93b1f3089a).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Direct и непрерывность воспроизведения после задержки

Оба прогона H.264 High 1080p24 с B-кадрами, паузой, обратной перемоткой и двумя задержками дошли до конца без ранних показов. Плавность пока не подтверждена.

В N150DirectSlot и direct-video.patch исправлен переход с кадра 12 к 19 после задержки на 320 мс. Разрешено догонять поток при точном числе пропущенных кадров от 1 до 15. Предварительные кадры не публикуются. Правила перемотки и штатный CPU-путь сохранены. База [0ea0a85e](https://github.com/Cadiocto/Haiku-GPU/commit/0ea0a85ebe6116912ffb0cc06bb03c4273adf328).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Сверка таблиц AV1 и статуса Gen12

Gen12AvpTable проверяет группы вероятностей, границы и порядок 5196 активных слов. Перед переносом очищаются 2356 слов выравнивания. Для кадра без обновления нет выходного отображения CDF.

В Intel media-driver 24.4.4 метод ReadAvpStatus для Gen12_Base оставлен заглушкой. Общий код использует 0x2b08, однако маска и смысл нулевого результата для 46D4 не доказаны. Опрос этого регистра оставлен в модели. В обычной сборке AV1 отклоняется до записи контекста. RC2, поворот и публичные возможности сохранены. База [bd780880](https://github.com/Cadiocto/Haiku-GPU/commit/bd78088013025f89c6f32ea86e2969aaf12f6d63).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Владелец Iris и возврат управления рабочему столу

На входе проверяются разрешение для процесса, номер открытия, поколение экрана и топология. Две выборки состояния питания сверяются с исходной конфигурацией. Отдельная выдача для очистки не запускает двигатель.

NativeRcsIrisPeer связывает две последовательные выдачи NativeRcsIrisSession с CandidateEngineOwner, паузой BCS, выдачей страниц и возвратом RCS. Сборка №134 на 1b47c940 ещё выполняется и не содержит этот код. RC2 и поворот сохранены. База [4f6f2b16](https://github.com/Cadiocto/Haiku-GPU/commit/4f6f2b167208b339f59cca5630fe2d984c98f870).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Очередь VCS для VP9 и AV1

Контекст, пакет, корень и билет относятся к одному кадру. Обновление вероятностей VP9 и CDF AV1 разрешено после окончания кадра, STOP, возврата владения и синхронизации.

Изолированная очередь формирует пакет HCP или AVP и проверяет его до отправки. Статус VCS, видимость памяти и пиксели на 46D4 пока не подтверждены. Публичные маски, RC2 и поворот сохранены. Сборка №134 выполняется на 1b47c940 без этих правок. База [dfb34ff0](https://github.com/Cadiocto/Haiku-GPU/commit/dfb34ff0573b77f9a7308158b53025db3823fb54).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №134 запущен · сверка компонентов HCP

В private_va.py и check-direct-runtime.py проверяется совместимость клиентских и серверных символов HCP. Целостные более ранние наборы остаются совместимыми. Новая проверка идёт после исходников №134.

[№134](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351470) и [окна №21](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52541351447), attempt 1, SHA 1b47c9406b11940ab64c69883e980210b35fa1f4, tree e0cc2a562703563382eb87f11e3481e0100cb722. Новый исходный код после завершения №133. Не дублировать. База [1b47c940](https://github.com/Cadiocto/Haiku-GPU/commit/1b47c9406b11940ab64c69883e980210b35fa1f4).

## 2026-12-29 · RUN002 / CP37-D · TL18 · HEVC Main/Main10 от FFmpeg до закрытой очереди

Добавлен явный частный выбор renku-hcp в FFmpeg, vaGetDisplayRenkuN150HCP в libva и отбор по точной маске 32 в renku_iHD. На границе файлового транспорта проверяются профиль, разрядность, размер, пул и опоры. При утрате ответа SUBMIT повторная отправка запрещена.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) завершён с ошибкой упаковки и не повторялся. [Оконный №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325626) SUCCESS. Новая нативная проверка объединяет исправление упаковщика, peer/v3, изолированный объект владельцев, изменения 2D и частный HEVC. База [041bdaf9](https://github.com/Cadiocto/Haiku-GPU/commit/041bdaf993021a8bce93d95f22459112fea99c19).

## 2026-12-29 · RUN002 / CP37-D · TL18 · №133 · исправлена среда упаковки Direct

Основные компоненты, EGL, Mesa и нативный desktop собраны. В Direct скомпонованы MediaPlayer, libmedia, плагин и оконный клиент. Первый сбой на package create, unable to find system data path. Упаковщик теперь берётся из objects/linux данного Jam, с каталогом lib и тем же /src:ro для данных. Проверяется хеш License.md.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) attempt 1, SHA 1e28e9525d37d0c0ed6231e871a2c7baeccd8743, tree 72f691ab4994ce406371231c9d5536a5d052ef0d. Job 162535554067 FAIL, live 162555757010 skipped. [Архив 18150759261](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493/artifacts/18150759261) SHA-256 761a4f47e6cdeb8731b792379f00272d6ec966a8ba89a57c244b133e30770e48 перепроверен. ISO №133 нет. База [9d247d62](https://github.com/Cadiocto/Haiku-GPU/commit/9d247d625dfcea4d359fc6f6530128a074ee58f5).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · отдельное владение при очистке последнего файла

В модели раньше домен был активен во всё время жизни файла. Реальный NativeTranslatedDma::irisHeld исключает доступ после возобновления BCS. Теперь пул передаётся при начале исключительного интервала и повторно выдаётся для очистки без запуска новой работы.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) продолжает проверку отдельной программы Direct после нативного рабочего стола. Поддержка peer/v3 и эти изменения появятся только в следующей сборке. База [f04dbc31](https://github.com/Cadiocto/Haiku-GPU/commit/f04dbc3168f2eb452b4c1e9a9920ea592aabdb8e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Повторная выдача RCS0 · peer/v3

Раньше повторный запрос состояния питания RCS после первой выдачи был запрещён. Теперь новое открытие опирается на проверенный предыдущий статус и возвращённую очередь. Принимаются только более новые метка дескриптора и номер GGTT внутри той же эпохи. Удерживается отказ при изменении регистров, потере STOP или окна.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) использует peer/v2, его проверять инструментами из исходного коммита. Ветка теперь требует согласованную пару модулей peer/v3. Сервис v7, установка RC2 и геометрия экрана не менялись. База [3a490fa7](https://github.com/Cadiocto/Haiku-GPU/commit/3a490fa7107fdd11aabca2418c8e8b8dfc238994).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Адреса поверхностей VP9 и AV1 · выдача владельца

NativeTileDesktop подключает подготовку VP9/AV1 к NativeVcsBacking, NativeVcsPark и VcsOwner. Добавлены PIPE_BUF_ADDR_STATE HCP/AVP, ссылки, PAT, MOCS3 и проверка существующих отображений VT-d при смене трёх корней PPGTT.

Проверено на хосте. Передача команды LOAD выключена, STOP и MOCS3 проверены моделью. Публичная маска осталась прежней. В [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) этих изменений ещё нет. База [2ca3f9ad](https://github.com/Cadiocto/Haiku-GPU/commit/2ca3f9ad7d928b396de0d3c85108206e8783c491).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Отдельная компиляция владельцев и полный контрольный ввод Iris

В integration/build-desktop.sh подготовлена дополнительная проверка в одноразовой копии SDK. Через KernelMergeObject проверяются приватная таблица media_file/v1, оба потребителя, NativeMediaDesktop и NativeRcsIrisSession. Это отдельный перемещаемый объект без правила установки. Live сохраняет v7.

[Iris №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52537621842) attempt 1 SUCCESS, SHA 0ac3e1c1a7e4b14817f7973984f635b3bdf32ae1 tree 0fb5720232eab53986e203968d2fa2ab6a41eff3. [Архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52537621842/artifacts/18150119793) SHA-256 f89734a32d6a30be6c1b6b5909a2e8c91ac95721ecf1b68cc54a0fa661c592d2, проверено 18/18. Это CPU no-op без RCS0. База [5360c645](https://github.com/Cadiocto/Haiku-GPU/commit/5360c645c9c04838a2ef5c886c251ed14454e389).

## 2026-12-29 · RUN002 / CP37-D · TL18 · app_server · перекрытия и стоимость небольших изменений

N150FrameClient для небольших заливок и одиночных сдвигов повторно очищает только использованные участки чистых буферов. Все 9216000 байт ответа по-прежнему проверяются до записи. Сохранены CPU fallback, обе ориентации, RC2 и ABI.

Сравнение с 1e28e952 на Linux, два порядка AB/BA и два ядра виртуального хоста. [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) собирается на прежнем коде. Перенос результатов на частоту панели пока невозможен. База [544794e7](https://github.com/Cadiocto/Haiku-GPU/commit/544794e76b64f7750a8d5cf91deeed359fc5e4cf).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Личный видеоканал AVC IP и HEVC HCP

NativeRenderDriver и RenderMediaSession обслуживают частный файловый запрос до NativeVcsPark или NativeHevcDesktop при наличии разрешённого владельца. Проверяются точный профиль, формат, идентичность файла, эпоха, отзыв доступа, подтверждение STOP и повторная попытка освобождения.

Штатный render_service/v7 без регистрации, active_codecs=0. Вариант N150_DESKTOP_MEDIA_FILE имеет отдельный внутренний интерфейс media_file/v1. В [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) этих изменений ещё нет. База [0ac3e1c1](https://github.com/Cadiocto/Haiku-GPU/commit/0ac3e1c1a7e4b14817f7973984f635b3bdf32ae1).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Mesa Core · два полных набора входов

Изолированное устройство Mesa передаёт два набора начальных данных процедуре ioctl в памяти. Сравнение включает страницы результатов, повторно используемые BO и полные выделения первичных пакетов. Эталон программы сверяется независимо.

Только research/tl18-iris и журналы. Параллельный [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) продолжает собственную нативную сборку. Новая проверка работает на процессоре без устройства. База [22b5c604](https://github.com/Cadiocto/Haiku-GPU/commit/22b5c604b0367aab491c22b51d5547ae5cd4d01f).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · полное начальное содержимое GEM

В тесте NativeRcsFile можно проверить полные 4+9 объектов для каждого из двух запусков, включая WA, SSBO, поверхности AUX, страницы fence и хвост обоих пакетов. Повторно используемые BO сверяются до второй отправки.

Оба локальных набора run-host-tests.sh и run-bcs0-host-tests.sh на 1e28e952 завершились с кодом 0. [Нативный №133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) проверяется отдельно. Новые правки пока в тестах. База [c4584793](https://github.com/Cadiocto/Haiku-GPU/commit/c458479382e11753cb0a6da4f0ff16c3745670e8).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris · от EXECBUFFER2 до подтверждения возврата окна

Новый NativeRcsIrisSession связывает NativeRcsFile и NativeRcsDesktop для двух контрольных слотов с отдельным эталоном ядра шейдера, ограниченным временем выдачи, внешним опросом и отдельным подтверждением клиента. При исчерпании тегов отказ происходит до привязки VM. В нативную раскладку включено объявление, публичный обработчик не зарегистрирован.

[Iris №13](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52535439860) attempt 1 SUCCESS, 957bb405e91435a2e2338aa31391387610776f29, tree c8c51061fe0d473d175009acbda42e079f79a035. [Архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52535439860/artifacts/18150138031) SHA-256 0e35281476a9ff1c6b8aeaeba283341cb067a583be3314f5743e767cdf1b11b2, повторно сверены 18/18. Linux, no-op, GPU=NOT_RUN. №133 строится из более раннего 1e28e952. База [1da2d314](https://github.com/Cadiocto/Haiku-GPU/commit/1da2d3145147e0027c2b633a7fb6d2c032a5b1a3).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VP9 и AV1 · очередность тайлов и опорных кадров

В media/Gen12TilePicture.h и Gen12TileProgram.h добавлена подготовка групп HCP и AVP по копии входа VP9 и AV1 8/10 бит. Для повторного использования ссылки нужны точный билет и остановка. После ошибки требуется новый ключевой кадр.

Статус VCS=NOT_RUN, обратное обновление энтропии моделируется. Частный код ещё не подключён к выдаче задач устройству. Нативный [№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) запущен раньше этой группы. База [c60ce9aa](https://github.com/Cadiocto/Haiku-GPU/commit/c60ce9aaa8ba0d486446bd2ea5f0acbc6655e6bd).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Проверка второго старта до запуска проб

Временный сценарий второго запуска QEMU теперь сверяет значения всех полей отчёта, включая число записей и размер EFI. До исправления 14 противоречивых отчётов проходили первую проверку, но отвергались на хосте.

[№133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) и [Iris №13](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52535439860), попытки 1, ещё выполняются. Эти изменения идут после их исходников. Профиль рабочего образа, RC2 и host-валидатор без изменений. База [957bb405](https://github.com/Cadiocto/Haiku-GPU/commit/957bb405e91435a2e2338aa31391387610776f29).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris с двумя независимыми компиляциями Core

Проверка CPU из research/tl18-iris принимает неизменяемые объекты только после сверки с пятью SHA-256 из №12. Первый процесс даёт отдельный эталон программы. Второй подаёт полные данные для пути GGTT и RCS на стенде.

[Live №133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) attempt 1, 1e28e9525d37d0c0ed6231e871a2c7baeccd8743, дерево 72f691ab4994ce406371231c9d5536a5d052ef0d. [Модель окна №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325626) идёт отдельно. База [ac87b070](https://github.com/Cadiocto/Haiku-GPU/commit/ac87b07049939f4211aa1c5f2149645d897aa2bb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Импорт полных снимков Mesa в RAM-стенд

Проверка двух полных первичных пакетов и независимого образа программы добавлена в tests/run002-iris/cpu-resources.inc. Без приватного каталога прежний тест с маркером сохранён. Контекст не передаёт программе управление.

[Live №133](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325493) attempt 1, 1e28e9525d37d0c0ed6231e871a2c7baeccd8743, дерево 72f691ab4994ce406371231c9d5536a5d052ef0d. [Модель окна №20](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52534325626) идёт отдельно. База [1e28e952](https://github.com/Cadiocto/Haiku-GPU/commit/1e28e9525d37d0c0ed6231e871a2c7baeccd8743).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris в окне NativeRcsDesktop и объединённая нативная проверка

NativeRcsDesktop::submitIris и pollIris связывают проверенные начальные render и compute с частной VM, действующим владельцем GGTT и RcsExeclist. При отсутствии эталона программы второй запрос отвергается до LOAD. После STOP проверяются снятие привязки и возврат 18 записей. Нет общего допуска клиентов RCS и VCS.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f80. [ZIP 18149177710](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149177710) SHA-256 b51790068f3355dc1e2ca3430f471eaed6d81bdeb0a60583def0ce7d68a5bb0f. Распакованный ISO 323 813 376 байт, SHA-256 861896170ad614e00903f1c1509cda55dbb58b929801ea22cae757b18e8d7cd5. База [bf3cde0e](https://github.com/Cadiocto/Haiku-GPU/commit/bf3cde0edf97958776560f9b6d230bc07680e261).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Явный режим I/P для частного N150Player

Режим RENKU_N150_PRIVATE_VA=renku-ip в N150Player передаёт ограниченный профиль в частный декодер. Проверки в Direct и Run002StreamWorker отделяют High I/P от общего режима. Код добавлен после №132. Штатный плеер и регистрация не изменены.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f80. [ZIP 18149177710](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149177710) SHA-256 b51790068f3355dc1e2ca3430f471eaed6d81bdeb0a60583def0ce7d68a5bb0f. Распакованный ISO 323 813 376 байт, SHA-256 861896170ad614e00903f1c1509cda55dbb58b929801ea22cae757b18e8d7cd5. База [575e780c](https://github.com/Cadiocto/Haiku-GPU/commit/575e780c2c4750b4acef5bc1ce218ac1df233630).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Две загрузки №132 и проверка пропуска строк после внешних правок

Сбой отчёта №131 исправлен в №132. Два отчёта по 21 строке с правильным build, обе загрузки на чужой VGA дали NOT_RUN. QEMU BView проверил 1 740 800 пикселей с bad_rgb=0. В текущей ветке N150FrameClient использует нулевой эталон боковых полей, добавлен дифференциальный row-replay.cpp.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) SUCCESS, attempt 1, 09d01f803e53f2d320b766a0626863e031137cce. [Журналы 18149109787](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18149109787) SHA-256 21be1bc12d86498ce0c066c835c2b3cc67ade500118d6309125a7560fc248f52. База [66cab730](https://github.com/Cadiocto/Haiku-GPU/commit/66cab730379567412af145e528ef63ab1fc5693a).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Общий бюджет AVC и HCP и повторная выдача VCS

NativeFrameArena резервирует общую ёмкость под AVC 20×1088p и HCP 3×2160p Main10 при наличии политики. Один пользователь пула за раз. Холодная конфигурация сохраняет два слота. После возврата BCS повторная передача управления требует завершения следующего кадра, совпадения STOP, номера пакета и тега CSB.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 прошёл этап 5 на 09d01f80. В том составе peer/v1, этот коммит переводит внутренний контракт на peer/v2. RC2 и поворот не затрагиваются. База [2dde6ee6](https://github.com/Cadiocto/Haiku-GPU/commit/2dde6ee66e5a3e268e2532510477a09e9dbb3f87).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Пара Iris через RcsExeclist и возврат после STOP

NativeRcsIrisQueue соединяет проверенный приватный образ с существующей RcsExeclist. Для каждого LOAD повторно проверяются принадлежность окна, состояние, программа, корень и билет. Общий путь проверяет два события CSB, хвост кольца, IDLE, STOP и unbind, затем независимый возврат GEM. Эпоха экрана отделена от монотонного номера аренды GGTT.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 прошёл CP37-D, этап 4 идёт на 09d01f80. Этот код не входит в №132. База [abb8d395](https://github.com/Cadiocto/Haiku-GPU/commit/abb8d3951dabc501e541ced73f824afe83424b43).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Пропуск неизменённых строк после двух повторов

N150FrameClient укорачивает запрос REGIONS только для строк с полным побайтовым совпадением всех участвующих участков. Размер видимой области и верификация 9 216 000 байт ответа сохраняются. Резервный CPU и поворот по-прежнему доступны.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 собирает 09d01f80. Полный bash experiments/run002/run-bcs0-host-tests.sh на fdb56d63 завершён с CP37D_BCS0_HOST_QUALIFICATION=PASS. Новые строки проверены отдельно. База [435358a1](https://github.com/Cadiocto/Haiku-GPU/commit/435358a1d79c9ab45d0d5df2bb6bffaa08503378).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Частный Media Kit для приложения Direct

Одного отдельного MediaPlayer недостаточно. Системный Media Kit заново выбирает зарегистрированный ffmpeg. В stage-direct-app.py, N150PrivatePlugin.h и build-direct.sh для N150Player используется своя libmedia.so и локальный модуль. Автозагрузка и зарегистрированные обработчики Live сохранены.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f803e53f2d320b766a0626863e031137cce, дерево 88df8197ab4c27c3ee90cf41c83315af4094c835. [Нативный архив 18147309418](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18147309418) SHA-256 5b5e1ea36a17b401b82fb891bef43d2dff3fd8597e6b3c869dfec21a5e143853. База [be13838f](https://github.com/Cadiocto/Haiku-GPU/commit/be13838f8c71cd8067fbcd9bb0c974b6799a6e6e).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Core без pbuffer убирает посторонние отображения AUX

iris-client.cpp использует EGL_NO_SURFACE только для вычислений. Контрольная отрисовка сохраняет pbuffer. Копия compute-layout.txt заменила cold-layout.txt, исходные записи №9 проверяются отдельно. Фильтр AUX сохранён без послаблений.

[CPU Iris №12](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52529470373) attempt 1, 6c6eb51767de62768866c82cafbc3b390d020acf. [Архив 18146954184](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52529470373/artifacts/18146954184) SHA-256 bac3d743c2881e5bfcb4f63fd4b246922862221e7fb6ab32fadcbcf38fbbf2eb. [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) эту правку пока не содержит. База [a108f20a](https://github.com/Cadiocto/Haiku-GPU/commit/a108f20ac532c428bca42a5063e15f07934f3446).

## 2026-12-29 · RUN002 / CP37-D · TL18 · HEVC Main и Main10 в очереди NativeVcsDesktop

NativeHevcDesktop с HevcHcp собирает приватный кадр, связывает индекс VA с корнем PPGTT и передаёт его через NativeVcsPark, NativeVcsDesktop и NativeVcsEngine. Три слота с двумя опорами при синхронном возврате. Состояние очереди и LRCA проверяется после STOP.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, исходники 09d01f80. Этот код в его образ не попадёт. Тестовые регистры и кадры не дают аппаратного допуска. База [15dad38a](https://github.com/Cadiocto/Haiku-GPU/commit/15dad38af3799aaba17c833608709fa56c1a92d0).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Возврат полос по строкам и замер задержки после повторов

N150FrameClient готовит участок совместно с очисткой, NativeRenderService возвращает части построчно. Проверка команды и всех 9 216 000 байт сохранена. За пределами полос используется нулевой эталон. Два угла поворота совпали с _DrawBand.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 прошёл native без этого изменения. Физические RC2 и Chuwi остаются без изменений. База [386b7d9a](https://github.com/Cadiocto/Haiku-GPU/commit/386b7d9afba4cff41bfa52f1c85b51bf904b2430).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Нативные компоненты №132 и явный выбор renku-ip

Компоненты №132 собраны. В n150_offscreen_review есть v1 с отчётом и start_once=NULL. Новый патч ffmpeg-native, verify-media и тест выбора соединения предназначены для следующего запуска. Общий профиль от ограниченного изолирован.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1, 09d01f803e53f2d320b766a0626863e031137cce, дерево 88df8197ab4c27c3ee90cf41c83315af4094c835. [Нативный архив 18147309418](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038/artifacts/18147309418) SHA-256 5b5e1ea36a17b401b82fb891bef43d2dff3fd8597e6b3c869dfec21a5e143853. База [6c6eb517](https://github.com/Cadiocto/Haiku-GPU/commit/6c6eb51767de62768866c82cafbc3b390d020acf).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Iris №11 разделил Core и ES, повтор без поверхности

CPU PASS для обеих API, Iris metadata-only. В Core с буфером pbuffer 16 ненулевых байт AUX и сдвиг SURFACE0 на 64. Нулевую AUX в проверке владельца оставляем обязательной. Хеш 65536 байт кода совпал между API, запуск программы этим не разрешается.

[№11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52527424549) attempt 1, fb7788deff866cec7fdf7043b4b6b32685803876. [Архив 18147567075](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52527424549/artifacts/18147567075) SHA-256 a9e9e0c172449e625677d8dc778d3b7cdba03965770b63701629835019628635. [Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) независимо продолжает 09d01f80. База [fdb56d63](https://github.com/Cadiocto/Haiku-GPU/commit/fdb56d635a23773675676b1f75f2a980292e697b).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Оконный клиент Direct и сборка с закрытым комплектом FFmpeg

NativeDirectWorker.cpp получает кадр через VA transfer и выводит его через GL и два BBitmap. Окно 960×600 сохраняет системный поворот. build-media, build-direct и verify-direct проверяют совместимость заголовков и отдельного процесса. Выбор рабочего MediaPlayer по умолчанию не менялся.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 всё ещё на 09d01f80. Изменения предназначены для следующего объединённого запуска. База [c5b67df9](https://github.com/Cadiocto/Haiku-GPU/commit/c5b67df95488205b1453c1cb5548c9edfdf6351b).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Отдельный дисплей VA для H.264 I/P

RenderMediaAbi.h, libva/va_renku и renku_iHD передают ограниченный профиль без замены номера в тестовом клиенте. Перечисление полных профилей отделено от режима I/P. Native active_codecs=0, VCS на машине не проверен.

[Live №132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) attempt 1 собирает 09d01f80. Этот код в нём отсутствует. RC2 и поворот сохранены. База [57f7a263](https://github.com/Cadiocto/Haiku-GPU/commit/57f7a263e643c1eff3cfeb40366e1d267b3e5538).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Прямой поворот до 16 областей, измерение повторов и изменений

Для 1–16 областей N150FrameClient сначала сравнивает крайние строки, затем все оставшиеся. Проверка копирования по тем же координатам охватывает весь буфер. В N150ScreenDamage прямой путь поворота обрабатывает до 16 раздельных областей.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, выполняется. [Iris №11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52527424549) на fb7788de проверяет исправление №10. RC2 и оба направления поворота сохранены. База [fb7788de](https://github.com/Cadiocto/Haiku-GPU/commit/fb7788deff866cec7fdf7043b4b6b32685803876).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Привязка снимка состояния Mesa к конкретному запросу

В стенде Iris индекс 2 обозначал AUX для render и таблицу привязок для compute. Теперь layout.py открывает файлы только у того запроса, который сохранил snapshot.c.

[Iris №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52525614225) на 52d3b7c9, попытка 1, FAIL. [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80 продолжается отдельно. RC2 без изменений. База [86203e26](https://github.com/Cadiocto/Haiku-GPU/commit/86203e2641d3e5cac97b6be7b75af2e8a4ae7dab).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VP9 и AV1 · фильтры, тайлы и перенос вероятностей

Добавлены Gen12Entropy, Gen12Filters, проверка границ тайлов VP9 в частном iHD и контроль таблиц ANV. Проведены тесты на двух версиях FFmpeg. Включение кодеков в Live требует настоящего исполнения и аппаратной сверки пикселей.

В [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, этих правок нет. Отдельный [Iris №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52525614225) остановился при чтении размера состояния второго задания. RC2 и поворот сохранены. База [53a22f4c](https://github.com/Cadiocto/Haiku-GPU/commit/53a22f4c718994e7df6f77be8c09f4252db7ccba).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Привязка двух слотов Iris к завершению предыдущего задания

В NativeRcsIrisBacking и RcsContext слот render 0 предшествует compute 1. Учитываются поколение, контекст, VM, корень, AUX, служебный BO, отдельные подтверждения и проверка независимого объекта программы. Провайдер без allowClient больше не расширяет DMA-план.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, выполняется без изменений этого блока. Нет аппаратного вердикта. RC2 и поворот сохранены. База [93fb9807](https://github.com/Cadiocto/Haiku-GPU/commit/93fb9807e90b7ef79a71329b8463219381e49222).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Проверка отчёта перед запуском гостевых программ

Усилен запуск программ для второй загрузки на чужом VGA. Сценарий проверяет порядок 21 строки, версию, профиль, результат NOT_RUN и отсутствие отправок перед стартом программ. Не меняет первый отчёт или загрузку на Chuwi.

В [№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, этого изменения нет. Строгая проверка на хосте остаётся обязательной. RC2 и поворот не затронуты. База [ea79b003](https://github.com/Cadiocto/Haiku-GPU/commit/ea79b0039f735b110fb72f0a457c9a8aa926f6eb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · VAImage в видеотекстуры и программное восстановление AV1

В частном N150DirectWorker добавлен путь runTransfer для явного чтения VAImage с проверкой NV12/P010, плоскостей, шага строки и срока жизни кадра до подтверждения. Сохраняются две передачи данных. Реальное приложение Live ещё работает через Media Kit с возвратом в RAM.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, выполняется. [Iris №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52525614225) на 52d3b7c9, попытка 1, отдельный контроль на CPU. RC2 и поворот сохранены. База [52d3b7c9](https://github.com/Cadiocto/Haiku-GPU/commit/52d3b7c94075ae4ffeb403780ba08ab71b190def).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Сравнение управляющего compute в GL Core и ES

Для Iris 25.3.6 добавлен отдельный прогон настольного OpenGL 4.3 Core с pbuffer и GLSL 430. Вычисляется контрольная сумма объекта инструкций, измеряется ненулевая часть AUX. В артефакт не попадают копии памяти. Стенд не обращается к GPU.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) на 09d01f80, попытка 1, собирает компоненты. [Оконный контроль №19](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524933959), попытка 1, PASS. RC2 без изменений. База [5d2ab722](https://github.com/Cadiocto/Haiku-GPU/commit/5d2ab722393c4832a09eb270b30d7cdaccfaa7a6).

## 2026-12-29 · RUN002 / CP37-D · TL18 · HEVC Main и Main10 через контракт владельца VCS

Добавлен отдельный NativeHevcEngine с адресами HCP, привязкой опор и MV, проверкой PPGTT и чтением NV12/P010 с Tile Y. Закрытие требует подтверждений эвакуации и статуса HCP. В действующем NativeVcsDesktop пока только AVC для ручной проверки, active_codecs=0.

[№132](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52524934038) запущена на 09d01f803e53f2d320b766a0626863e031137cce, дерево 88df8197ab4c27c3ee90cf41c83315af4094c835, попытка 1. Этот блок в неё не входит. RC2 и поворот сохранены. База [09d01f80](https://github.com/Cadiocto/Haiku-GPU/commit/09d01f803e53f2d320b766a0626863e031137cce).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Восстановление отчёта desktop после №131 и проверка активных пакетов

Для desktop модуль сообщает состояние через прежний ABI v1 с пустым start_once. Владение устройством остаётся у сервиса v7. Контрольный профиль сохранён. Проверяется реальная таблица modules[] в ELF активного HPKG и согласованность MediaPlayer, FFmpeg, частных VA и Mesa.

Предыдущая [№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) завершилась на попытке 1. В очередь отправляется новый [desktop session]. Драйвер RC2, ускорители и поворот не изменены. Допуска на физический запуск пока нет. База [fa9b97d9](https://github.com/Cadiocto/Haiku-GPU/commit/fa9b97d90ad90861cbdd8322edf95e2229b0ca87).

## 2026-12-29 · RUN002 / CP37-D · TL18 · BCS REGIONS, профиль Iris №9 и цепочка AVC IDR → P → P

Добавлены пропуск проверенных повторов непрозрачных фрагментов, частичная подготовка поверхностей и ручная команда n150_desktop_run --qualify-vcs-ip. В RcsContext использована фактическая раскладка [Iris №9](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52514750841) без допуска шейдера к GPU. Кодеки Live по-прежнему 0.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) на 20744597, попытка 1, FAIL в первой загрузке QEMU. В профиле desktop не зарегистрирован candidate_boot_exercise/v1. Live не опубликован. RC2 и поворот сохранены. База [868447b4](https://github.com/Cadiocto/Haiku-GPU/commit/868447b44497dc20d219075005939e140f55c115).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Проверка плотной выдачи BCS0 и последовательные кадры AVC

Обнаружен пропуск проверки последнего байта CPU-копии после STOP на плотных кадрах. Проверяется весь EXEC и каждая выдаваемая строка REGIONS. Для буферов пикселей реализован выбор CLFLUSHOPT по CPUID с барьерами и прежним путём на других процессорах. В AVC каждая выдача проверяет состояние предыдущего остановленного контекста и новое подтверждение готовности.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876), попытка 1, кросс-сборка Mesa прошла. В этой версии отдельного запуска Live нет. RC2, поворот и прежняя физическая точка №115 сохранены. База [9d10d632](https://github.com/Cadiocto/Haiku-GPU/commit/9d10d6324c601a6a2246a49a0e908f0a9749bb44).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Повтор Mesa с изменённой синхронизацией AUX на CPU

Контрольный [Iris №8](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52514110607) оставляет исходный выбор движка. В новом эксперименте подключён исправленный фрагмент Mesa для сравнения пакетов.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) выполняется, попытка 1. Изменены только материалы стенда. RC2 сохранён. База [c0d5fb17](https://github.com/Cadiocto/Haiku-GPU/commit/c0d5fb176d709e746078a58e0f1843fd1148af2d).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Выбор физического движка для AUX в Iris

Iris 25.3.6 без отдельного движка compute задавала базу таблицы RCS0, но ожидала инвалидацию на CCS0. В приватной сборке Gen120 Haiku для 46D4 без CCS синхронизация, запись и ожидание теперь выбираются вместе по RCS0.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) выполняется без изменений этой серии, попытка 1. RC2 не менялся. База [57560e1d](https://github.com/Cadiocto/Haiku-GPU/commit/57560e1d275ef8b23190211aaf793ea6400520fb).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Обе группы из WORK включены в исходники

Все 15 файлов перенесены по одному разу, включая обработку диапазонов BCS0 и проверку записей Iris. Ускорение всего рабочего стола и видео ещё не подтверждено.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) на 20744597, попытка 1, дошла до кросс-сборки Mesa. Этот коммит пропускает CI во избежание дубля. RC2 и поворот сохранены. База [f155d079](https://github.com/Cadiocto/Haiku-GPU/commit/f155d079dc2f11c1c6a0211c226d117cbef95df8).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Операнды и косвенные ресурсы Iris

Для сравнения с RCS0 расширена запись тестовой пары render и compute из закреплённой Mesa. До допуска Iris остаётся сверка фактических адресов, шейдеров, синхронизации, результатов и изоляции.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) выполняется, попытка 1 на 20744597. Изменён только отдельный эксперимент Mesa без доступа к GPU. RC2 сохранён. База [5d2e74bb](https://github.com/Cadiocto/Haiku-GPU/commit/5d2e74bb7878aded2658454624f9d2ec485bb8f6).

## 2026-12-29 · RUN002 / CP37-D · TL18 · Передача «ХАЙКУ КОД 11» и восстановление 15 файлов

Продолжать с [задания из 16 разделов](experiments/run002/evidence/TL18-CODE11/01-AGENT-RU.md). После остановки предыдущего диалога сохранены два патча. Отдельно проверены прогоны 2D, Iris и видео. Ускоренная оболочка и декодирование на устройстве ещё не приняты. Рабочий RC2 и физические результаты BCS0 №115 сохранены.

[№131](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52511085876) идёт на момент записи, попытка 1, [20744597](https://github.com/Cadiocto/Haiku-GPU/commit/207445979a8cfdb780d714878ea48e0efc840ba4), профиль [desktop session]. Два черновика хранятся как патчи и не входят в исполняемый код №131. Новая запись журналов не запускает дубль. До аппаратной приёмки остаются интеграция, проверка результатов и измерения на N150.

## 2026-12-29 · RUN002 / CP37-D · TL18 · Приёмка №130 и исправление анализа стека

После cd9eefa7 опубликовано 40 коммитов до 8269489b. Исправлены заголовки C++ и компоновка Mesa. Успешна нативная сборка EGL, 1366/1366. Семь следующих коммитов после 368bd93f в неё не входили. [Iris №7](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52498944881) и [окна №18](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105067) прошли на CPU. Аппаратные 2D интерфейса, Iris, композиция и VLD остаются открыты.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для 368bd93f238e68f0356a95deafb8c748361b4ee7 завершилась с ошибкой на этапе 5. [Архив проверки](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059/artifacts/18136559683) и [нативные компоненты](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059/artifacts/18135508024) скачаны, оба SHA-256 сверены. Live пропущен. Физических запусков не было. RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · HEVC Main и Main10 от 128×80 до 4K

HEVC Main и Main10, один срез, IDR и P с двумя короткими опорами. Сверены 2360 команд, 39488 слов и десять размеров памяти по Intel для 864 сочетаний. Ограничения текущей реализации включают B, WPP и взвешивание.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Группы тайлов AV1 и VP9 в частном VA

renku_iHD принимает обе схемы передачи тайлов AV1. Одинаковое содержимое разделяется между разными дескрипторами, лимит 16 МиБ отдельно проверяется для снимка. VP9 проверяет профиль, заголовок и размеры. Команды Gen12 HCP_BSD_OBJECT, AVP_TILE_CODING и AVP_BSD_OBJECT сверены с Intel 24.4.4.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Границы 61 команды Iris

Все шесть scratch и две конечные записи попали точно в команды PIPE_CONTROL. Обнаружен MI_SEMAPHORE_WAIT в режиме Register Poll на байте 488 compute. Контроль только диапазонов BO не может установить допустимость этой команды.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка EGL в каждом процессе и старт регистратора

Устранён ложный успех softpipe при перемещённом iris-client и чужом EGL. Каждый процесс сравнивает загруженные EGL и DRM с файлами частного каталога. Для нативной установки путь к библиотекам задаётся при сборке.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Две отправки на закреплённой версии Iris

Зафиксирована новая длина compute 768 против 744 байт в TL18-CROSS. Оба потока используют один служебный BO с флагом 0xdc вместо входного 0xd8. Остальным BO право записи не расширено. Подтверждены отдельные fine-fence и syncobj.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повторное измерение p95 и времени потока

В отдельной серии p95 отрисовки сократился с 10183 до 9173 мкс при 90° и с 12370 до 6047 мкс при 270°. Эффект из первой серии невоспроизводим на общем хосте. Сохранены обе серии. Отдельно измеренный p99 при 90° ухудшился, 14770 → 16907 мкс.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Время жизни BO тестового устройства Mesa

У тестового устройства Mesa 25.3.6 отсутствовала стартовая ссылка BO и освобождение происходило при ненулевом счётчике. Исправление изолировано от образа. Показания первой частичной трассы для 39 бит дают 448 байт render и 768 compute, старый контроль имел 744 байта во втором запросе.

[№130](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52496105059) для [368bd93f](https://github.com/Cadiocto/Haiku-GPU/commit/368bd93f238e68f0356a95deafb8c748361b4ee7), дерево d2c2d6f8cfb876ed8291d421b859ba1df4e7428b, [desktop session], идёт. Отличать SHA проверяемого образа от последующих коммитов. Повторный запуск не нужен. RC2 и аппаратная точка BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Перенос библиотек C++ в сборку Mesa

В сборке добавлен короткий тест связи до переноса SDK и теми же путями после переноса. Тест использует реальное выделение C++ и запрещает неразрешённые символы. В образ не добавляется копия системной C++ библиотеки. В состав кандидата вошли интерфейс v7, оптимизация фрагментов, AVC IP и взвешивание.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368), попытка 1, [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Шаги 6/7/9/10 прошли. На шаге 8 HAIKU_CXX_HEADERS и HAIKU_SYNC_UAPI прошли, iris_kmd_backend.c собран. При линковке libEGL_n150.so.1.0.0 (1366/1366) ld не нашёл -lstdc++. Live пропущен. [ZIP 18133567584](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368/artifacts/18133567584) скачан, SHA-256 9cadca66a300e2a05c6cf17f7bb0e4bd5f33eb6b5ad1e22ddb432c0e1548c8ca, source.txt, IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256 сверены. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. RC2, поворот и физические результаты №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повторное использование участков и смешанная нагрузка

В смешанном тесте 128 повторов на угол избежали 128 BLT и 30 484 328 байт пересылки. Медиана времени клиента снизилась на 19,6% и 25,8%. p95 общего времени вырос на обеих ориентациях. Нужен замер на панели против RC2. Отказы после потери ответа переводят оставшиеся семь кадров на CPU.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368), попытка 1, [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Шаги 6/7/9/10 прошли. На шаге 8 HAIKU_CXX_HEADERS и HAIKU_SYNC_UAPI прошли, iris_kmd_backend.c собран. При линковке libEGL_n150.so.1.0.0 (1366/1366) ld не нашёл -lstdc++. Live пропущен. [ZIP 18133567584](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368/artifacts/18133567584) скачан, SHA-256 9cadca66a300e2a05c6cf17f7bb0e4bd5f33eb6b5ad1e22ddb432c0e1548c8ca, source.txt, IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256 сверены. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. RC2, поворот и физические результаты №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Отдельная сессия для процесса VA

Ранее частный VA-процесс не мог открыть VLD, а обычная проверка готовности требовала команду app_server. Служба v7 теперь обрабатывает явно разрешённое внешнее видео отдельно. Первый запрос закрепляет роль за открытием. Один процесс с двумя разрешениями открывает два независимых дескриптора. Возврат после отзыва требует нового открытия. Доступ к BCS и дисплею с этих дескрипторов закрыт.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, шаги 6 и 7 успешны, ошибка целевой Mesa, другие проверки выполняются. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Linux Iris №4](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52493950124) на fcfc0604 проверяет связку с Gallium.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Взвешенные опоры H.264 High

Расширили профиль предыдущего коммита AVC на явные веса одной опоры x264, отрицательные смещения, 1, 2, 4, 8 и 32 среза. Внутренний интерфейс согласован на v3, внешний VLD control остался 128 байт. Возможности устройства не менялись.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, шаги 6 и 7 успешны, собирается целевая Mesa. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Linux Iris №4](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52493950124) на fcfc0604 проверяет связку с Gallium.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Linux Mesa 25.3.6 и прямое связывание Gallium

Прямую связь EGL с частной libgallium проверяем на программном эталоне Linux. На Haiku механизм компоновки другой. При отсутствии любой целевой библиотеки эксперимент прерывается.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, шаги 6 и 7 успешны, собирается целевая Mesa. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Последовательные кадры H.264 High с одной опорой

Добавлена цепочка FFmpeg VA → renku_iHD → MediaSession → NativeVcsEngine → Desktop → Queue для прогрессивного H.264 High 8 бит 4:2:0, IDR и P с одной краткосрочной опорой, POC 2. Предыдущие NV12 и векторы движения доступны для чтения после завершения. Независимый владелец должен подтвердить поддержку повторов и выделенный до публикации пул. Маска доступности остаётся нулевой.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Программный эксперимент №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213) на 0410e684 отдельно проверяет формирование команд Iris.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка всех битов конечной записи RCS

На Gen12.0 различаем служебные флаги HDC и L3 в первом слове PIPE_CONTROL и режим записи во втором. Индексная запись и LRI больше не могут быть приняты за прямое подтверждение. Сверено с Intel gen120.xml из Mesa 236dab66.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Программный эксперимент №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213) на 0410e684 отдельно проверяет формирование команд Iris.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Частичная композиция фрагментированных окон

Окна рисуют в свои буферы. В Compositor::_Composite при 17–256 видимых непрозрачных частях выбираем 16 крупнейших на одно задание. Остаток заранее проверяем на полное покрытие без пересечений и отдаём штатному _DrawBand. Ошибка сохраняет изначальные области CPU. Новые показатели frame_split и candidate_front.split_delta.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены. [Программный эксперимент №3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52492720213) на 0410e684 отдельно проверяет формирование команд Iris.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Формат PIPE_CONTROL Gen12.0 и чистый повтор №128

Тестовый драйвер распознаёт биты HDC и L3 в нулевом слове PIPE_CONTROL. Во втором слове для записи по частному адресу допускаются только проверенные операции очистки и ожидания. WRITE остаётся у исходной цели и необходимого служебного объекта.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка входа Linux в контейнере

Для изолированной копии перед проверкой Git сверяем совпадение текущего каталога с GITHUB_WORKSPACE. Остаются проверки HEAD, чистоты и дерева.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повтор проверки Iris в чистом Ubuntu

Программная проверка не передаёт устройства контейнеру. Загружаются два закреплённых дерева. Системные пакеты устанавливаются только в одноразовой среде.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Владение контекстом EGL и изоляция программной проверки

В каждом процессе клиента Live повторно проверяются загруженные EGL и DRM. Обе частные функции должны принадлежать тому же образу, что eglGetProcAddress. Проверяется текущий дисплей и контекст после привязки и освобождения.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Сверка запросов и позиций PIPE_CONTROL

Один и тот же stage-iris.py используется для кода прав и метаданных Iris. В программной проверке на Linux добавлены независимые наблюдения в штатный тестовый драйвер из Mesa. Отдельно проверяется программный ответ llvmpipe. Флаги объекта проверяются после объединения ссылок.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Отдельная проверка формирования запросов Iris

Сравниваем формирование запросов Iris на той же версии Mesa 25.3.6 и libdrm 2.4.134 с контрольными данными Linux Mesa 25.0.7. Отдельная задача на CPU без /dev/dri. Результаты не включаются в Live, не влияют на выбор аппаратного пути.

[№129](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099368) — [cf9be819](https://github.com/Cadiocto/Haiku-GPU/commit/cf9be8194485f1729eadd1e0e8f2604b631726d4), дерево 60a8ce94b2f3ffd6c86155a62397de8c996307d5. Профиль desktop session, нативная проверка в работе. [Окно №17](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52491099353) прошло. Исходная RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Совместный кандидат после №128 и защита опорных кадров

Сохраняем источники P/B, пока есть читающие их задания. Для передачи GL сверяем владельца, пул, буфер, идентификатор и время кадра до и после ожидания. Повторный вход при приёме и возврате кадра запрещён. После неудачного поиска сбрасываем фильтр и предыдущий кадр, декодирование разрешено только после успешного согласования формата.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404), попытка 1, [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Базовые компоненты, рабочий стол и Direct прошли. Первый сбой на шаге 7 в tests/run002-iris/loader.py, не найден include/drm-uapi/drm.h. Шаг 8 и Live пропущены. Скачан и сверен [ZIP 18131184353](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404/artifacts/18131184353), SHA-256 49925384f490b187fcf6fb1d6253330af375cbffd5de6d3d0dfa58b2ef8f2b05. Проверены source.txt, семь ELF и DIRECT.sha256. verify-desktop-run.py --native-dir подтвердил BView и render_service/v6 у трёх модулей. Набор входов и независимый шаг 8 исправлены в 36586586. [Окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) прошло. RC2, поворот и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Нативная пара BView и проверка вывода

Проверяем точные импорты BView и BScreen, совместимость трёх ELF render_service/v6 и версию в HPKG. Базовый модуль остаётся /v5. Считываем Bits один раз на снимок. Исчезновение экрана после начала отрисовки завершает тест. Времена чтения экрана публикуются только вместе с проверенным отчётом.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, шаг 6 прошёл, ошибка на шаге 7, шаг 8 пропущен, ждём журнал и остальные результаты. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Проверка клиента и ELF на этапе сборки

У клиента и библиотек согласован порядок заголовков C++. Проверки Live используются до упаковки. Для частного EGL требуются 16 функций, разрешение импортов DRM и отсутствие публикации частных запросов. Передача клиенту имени Iris сама по себе не доказывает аппаратный вывод.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, шаг 6 прошёл, нативная проверка ещё выполняется. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Завершение RCS и возврат данных

Проверка bindIris теперь сверяет конечный PIPE_CONTROL, адрес, доступ к служебной записи и образ перед публикацией. Для возврата нужны подтверждение освобождения владельцем движка, исходное кольцо и новая запись fine-fence в частной памяти. Полный разбор произвольных команд и аппаратная регистрация владельца Iris остаются открыты.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Корень PPGTT и адрес пакета для каждого контекста Iris

Контексты render и compute теперь можно подготовить в адресном пространстве клиента для последующей независимой проверки. Само построение страниц не санкционирует произвольный пакет. Не подтверждены вся цепочка косвенных команд и возврат RCS0. Полный провайдер не зарегистрирован.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Полный набор заголовков для проверки EGL

Провал клиентской проверки сохраняет отказ всей сборки. Компиляция Mesa использует SDK той же сборки, что позволяет собрать её ошибки в том же прогоне. Повреждённый или подменённый экспорт SDK отклоняется.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Сверка версии сервиса и результатов гостя

В отчёт о запуске гостя входят проверки строк BView и softpipe. Они подтверждают чтение окна и работу программного OpenGL. Вывод на панель остаётся отдельной проверкой.

[№128](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059404) — [a7f3996d](https://github.com/Cadiocto/Haiku-GPU/commit/a7f3996d77d0843cc0007513d3c98d1bec5aec28), дерево 4744de8ecc0b5b3a2570eec45e58d377f2779acc. Профиль desktop session, нативные компоненты выполняются. [Программное окно №16](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52488059769) успешно. Установленная RC2 и физическая точка №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Исправления №127, резервирование VCS и общий кандидат

Собирается единый профиль с BView, проверкой частного EGL и раздельным доступом к сервису. NativeVcsBacking может зарезервировать несколько PPGTT до seal. Для повторной отправки требуются readyForRoot и подтверждение остановки. Текущий физический владелец остаётся одноразовым, без аппаратной маски кодеков. Полноценный исполнитель Iris пока отсутствует.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585/job/162362891360) 4a9e8299, попытка 1, FAILURE. Артефакт 18128869404, SHA-256 c98bfc4f7ddcf1344369f380947b0041a43cc346cad6c20f2fff940d27db4f21 проверена. Шаги 6/7/10 прошли. HAIKU_CXX_HEADERS=PASS, stdlib.h найден. Шаг 8 остановился на iris_fence.c, include/drm-uapi/sync_file.h:18, отсутствует sys/ioccom.h. На шаге 9 NATIVE_DESKTOP_COMPONENTS=PASS, затем rm получил Permission denied при очистке generated.x86_64. Проверены IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256. Live пропущен.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Контрольное окно BView и частный загрузчик EGL

Тест читает окно 17 раз, записывает отдельно длительности 16 команд и 17 чтений. Проверяется отказ ранней инициализации Iris в 6 точках. Подставленное подтверждение RCS в программном режиме отклоняется. Нужен реальный исполнитель для аппаратной проверки.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585/job/162362891360) 4a9e8299, попытка 1, FAILURE. Артефакт 18128869404, SHA-256 c98bfc4f7ddcf1344369f380947b0041a43cc346cad6c20f2fff940d27db4f21 проверена. Шаги 6/7/10 прошли. HAIKU_CXX_HEADERS=PASS, stdlib.h найден. Шаг 8 остановился на iris_fence.c, include/drm-uapi/sync_file.h:18, отсутствует sys/ioccom.h. На шаге 9 NATIVE_DESKTOP_COMPONENTS=PASS, затем rm получил Permission denied при очистке generated.x86_64. Проверены IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256. Live пропущен.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Отдельный клиент EGL в desktop service v6 и разбор №127

Вместо блокировки всех клиентов кроме app_server предусмотрены отдельные открытия для Iris под контролем исполнителя. В отсутствие зарегистрированного исполнителя они запрещены. Права на управление панелью, BCS и VLD остаются у исходных клиентов.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585/job/162362891360) 4a9e8299, попытка 1, FAILURE. Артефакт 18128869404, SHA-256 c98bfc4f7ddcf1344369f380947b0041a43cc346cad6c20f2fff940d27db4f21 проверена. Шаги 6/7/10 прошли. HAIKU_CXX_HEADERS=PASS, stdlib.h найден. Шаг 8 остановился на iris_fence.c, include/drm-uapi/sync_file.h:18, отсутствует sys/ioccom.h. На шаге 9 NATIVE_DESKTOP_COMPONENTS=PASS, затем rm получил Permission denied при очистке generated.x86_64. Проверены IRIS.sha256, desktop-elf.sha256 и DIRECT.sha256. Live пропущен.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Пул поверхностей AVC и выбор декодера Media Kit

Профиль и формат пикселей теперь известны до первого пакета. Для несовместимого формата оба режима выбирают CPU и указывают причину. Уже отправленная задача без подтверждения не повторяется. Нулевую аппаратную маску кодеков сохранили.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 собирает Mesa. Пул проверен с модельным владельцем. Аппаратные P/B, HEVC, VP9, AV1 и показ не подтверждены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Частная память Iris в профиле рабочего стола

До публикации общего плана VT-d проверяется наличие полноценной таблицы исполнителя. При пустом или ограниченном наборе возможностей у BCS и VCS остаётся прежний объём. Незарезервированный пул нельзя взять в работу. Fixed draw остаётся отдельной сценой.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 прошла шаги 6 и 7, выполняет 8. Сборка не содержит эту дельту. Прежняя физическая точка №115. Установка и испытания устройства не выполнялись.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Завершение RCS при закрытии и новое поколение VM

Ошибка ожидания, несовпадение задания, отсутствие подтверждённого вытеснения или нарушение привязки не допускают повторного использования общего пула. Общий аппаратный исполнитель RCS ещё не зарегистрирован. Зарегистрированная сцена fixedSceneOnly не даёт прав Iris.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 выполняется отдельно, компоненты без ISO. RC2 и физический результат BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Контексты Iris, проверка 3D и вычислений

Приложение выполняет повторное открытие, смену размеров и две отдельные задачи SSBO. Контроль fine-fence и прав объектов привязан к запросам. Реального дампа с Haiku пока нет. fixedSceneOnly остаётся отдельным ограниченным профилем.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) для 4a9e8299 ещё выполняется и не включает эту дельту. Нативный Iris, RCS0 и показ на панели не подтверждены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Повтор вывода и измерение обновлений рабочего стола

Можно сопоставлять записи одной сцены BView в двух конфигурациях и разбирать серии для видео относительно PTS. Измеряется копирование в память. До появления достоверных событий panel_retrace физические FPS, пропуски и A/V неизвестны.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 ещё собирает компоненты, шаг 6. Изменения после этого SHA ожидают интегрированной сборки. RC2, поворот и результаты BCS0 №115 сохранены.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Срок показа, повторная привязка и опорные кадры

Исправлены время показа и привязка декодера, добавлена проверка опорных поверхностей до VLD. Включение непрерывного аппаратного декодирования требует работы с пулом поверхностей и движком VCS. Сохранён CPU-путь.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 выполняется отдельно, этих изменений там нет. На N150 проверены только прежние BCS0. RC2 не менялся.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Передача изменённых прямоугольников

Сохранён полный EXEC. app_server использует REGIONS с ограничением передачи по реальным областям чтения и записи. Сравнение ограничено трафиком user/kernel. Внутренние копии, поворот и полная проверка в ядре остаются. Физических замеров частоты вывода пока нет.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) на 4a9e8299 ещё выполняется. Данный коммит войдёт в следующую сборку. Новых ISO, измерений на панели и изменений установленного RC2 нет.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Перенос видимых областей окон в BCS0

Добавлен путь от Compositor и WindowBuffer к N150FrameClient для непрозрачных участков. Для прозрачности, теней и неподдерживаемых случаев сохранена обработка CPU. Изменения этого коммита ещё не вошли в нативную сборку.

[№127](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265585) собирает 4a9e8299, [окна №15](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52483265568) PASS. Этот коммит сохранён без второго запуска CI. RC2 и полученный владельцем результат №115 без изменений.

## 2026-12-29 · RUN002 / CP37-D · TL18 NEXT · Заголовки C++, Iris и поверхности v1

Передвинут поиск libc Haiku после обёрток libstdc++. Изменяется запись только для workaround_bo Iris при сборке под Haiku. В v1 индексы пула отделены от VA ID. Нужны нативная проверка, интеграция провайдеров и физическое испытание.

[№126, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477989931) на 6c55b5bd завершена с ошибкой cstdlib:79, libdrm 2.4.134 найдена, Live пропущен. [Окна №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477990037) PASS на хосте. RC2, поворот и физический BCS0 №115 сохранены. Аппаратные рабочий стол, OpenGL и видео остаются открыты.

## 2026-12-29 · RUN002 / CP37-D · Передача в «ХАЙКУ КОД 10»

Опубликованы исправления поиска libdrm для №125. Проверка окон №14 успешна, нативная проверка компонентов №126 началась. Новое задание основному исполнителю содержит 16 разделов. Аппаратные результаты остаются на уровне отдельных операций BCS0.

[Задание](experiments/run002/evidence/TL18-NEXT/01-AGENT-RU.md) · [изменения 6c55b5bd](https://github.com/Cadiocto/Haiku-GPU/commit/6c55b5bd5d83a7940a500e9a95fc29d18d062e6a) · [компоненты №126](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477989931) · [окна №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52477990037). Уточни текущий результат на GitHub.

## 2026-12-29 · RUN002 / CP37-D · TL18-NEXT · Передача после «ХАЙКУ КОД 9»

Сбой №125 локализован. Исправлено обнаружение метаданных libdrm в Meson и обеих оболочках. Локальная регрессия прошла, нативная квалификация требуется. Передача включает действующее задание TL18-CROSS. Готовность аппаратных 2D рабочего стола, OpenGL, композиции и четырёх кодеков пока открыта.

[Передача и регрессия](experiments/run002/evidence/TL18-NEXT/README-RU.md). База [128aaaf3](https://github.com/Cadiocto/Haiku-GPU/commit/128aaaf342ea85bb50a0f73501ff38ac3c353619), дерево ff1e202b143235edbb22fbb25ac236aeeebf4486.

## 2026-12-29 · RUN002 / CP37-D · TL18-CROSS · Независимая сверка Iris, кадров и видео

Проверены [Renku TL18-AE](https://github.com/Cadiocto/Haiku-GPU/commit/87e75b0da39ac0fc98d1610bb8b3b2c9f26b1fa0) и [OpenIndiana TL13](https://github.com/Cadiocto/WhateverXe-MiniBook-X-N150/commit/23496f665f88cc4532a569b520abb2e005ac488b). Хостовая трасса Iris с 39-битным GTT укладывается целиком. Выявлено расхождение заявленных прав записи workaround BO. Временная поправка проверена на модели. Аппаратные GL, рабочий стол, композиция и воспроизведение четырёх кодеков пока открыты. RC2 и физический результат #115 сохранены.

[Материалы и регрессии](experiments/run002/evidence/TL18-CROSS/README-RU.md). Основное задание TL18 продолжается.

## 2026-12-29 · RUN002 / CP37-D · TL18-AG · Проверяемая сцена через GEM

Добавлен отдельный исполнитель для фиксированной сцены. Он сверяет форму и слова снимка, использует ранее проверенный конструктор RCS и забирает 1024 пикселя по тому же билету. Произвольные команды пользователя на GPU не передаются.

База [f2a22c04](https://github.com/Cadiocto/Haiku-GPU/commit/f2a22c041f37a73f66aa5988418a34ab1f380f6e), дерево `53a4a34944796364f75c8ccae1e210485e46f67c`. Физический запуск не проводился.

## 2026-12-29 · RUN002 / CP37-D · TL18-AF · Совместный план памяти BCS, RCS, Iris и VCS

Профиль N150_DESKTOP_IRIS добавляет к единственному плану VT-d 128 страниц таблиц, 2048 страниц входов и 3072 страниц результатов с четырьмя защитными промежутками. До подключения проверенного поставщика этот профиль остаётся явным выбором сборки и выключен для обычной Live.

База [87e75b0d](https://github.com/Cadiocto/Haiku-GPU/commit/87e75b0da39ac0fc98d1610bb8b3b2c9f26b1fa0), дерево `93a2409b6e03ea2fe6d9d28fec807534ec42b0b7`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AE · Изолированные страницы для объектов Iris

Добавлены выделение и закрепление страниц частной VM, раздельные права для таблиц, входных и выходных BO, отказ при изменении физической страницы и запрет освобождения до подтверждённого возврата. Выделение пока отдельно от общего владельца.

База [46572cbc](https://github.com/Cadiocto/Haiku-GPU/commit/46572cbccf3b716751bbf52888474c1c1d91db9d), дерево `b012320817a9a2829e74be0652702bd6c83b1c36`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AD · Ручной клиент в Live и сопоставление результатов трёх очередей

В профиле рабочего стола добавлен n150_desktop_run. Запуск проверок VCS и RCS остаётся ручным через app_server. Сверяем поколение, клиента, выполненные кадры перед запросом и два снимка BCS, чтобы не принять чужой результат.

База [b761e639](https://github.com/Cadiocto/Haiku-GPU/commit/b761e639b9e6693fd60be40f4e73e346f6504fee), дерево `6a411cc207e7472fe2d8b3bb75cec2a47284b1cf`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AC · Сверка полноразмерного кадра за один проход

Подготовка BCS пропускает ненужное копирование исходного назначения внутри прямоугольников перезаписи. Два полных покрытия 1920×1200 экономят в сумме 18 432 000 копируемых байтов на задание. Передача клиенту и проверка результата всё ещё полноразмерные.

База [093c0bc0](https://github.com/Cadiocto/Haiku-GPU/commit/093c0bc0a92c18066b8c147c213abdbc84b9705a), дерево `69a0d48626ae71eede10d57931c2e20051cc54fc`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AB · Таблицы адресов заданий Iris

Снимок реального формата rcs_file::Job получает собственные PPGTT. Фиксированная сцена остаётся отдельной от исполнения Mesa.

База [b39f54d0](https://github.com/Cadiocto/Haiku-GPU/commit/b39f54d07bc37d26510899c0aa24b12b31b3c206), дерево `901f9d579537f28f1c56b36fd53abd1c15f0370b`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-AA · Сверка IDR и исправление старой поставки

Добавлен анализатор check-vcs-idr.py. Он сверяет новые записи двух снимков журнала с ответом клиента. Исправлен состав заголовков резервного профиля сборки.

База [2b6cfe46](https://github.com/Cadiocto/Haiku-GPU/commit/2b6cfe46cc6906030847eb8b4649b6af16c59af9), дерево `6aeca5b667062f223160da37e3c28be63ba9a09f`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-Z · Переход Iris на следующий буфер

Устранён отказ в создании следующего буфера во время исполнения предыдущего. Для рабочего OpenGL ещё требуются аппаратные VM и клиентский провайдер.

База [0d1c15e1](https://github.com/Cadiocto/Haiku-GPU/commit/0d1c15e15a03eb571e780e251d634286a36e9740), дерево `b12b50fd14c077c595044c76fe5f06d6848f051c`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-Y · Однократная сцена RCS0 через активный дисплей

Подключена фиксированная сцена RCS0 с проверкой 1024 пикселей и возврата. Она отделена от произвольных команд Mesa. Продолжение работы с Iris требует привязки VM и исполнения на одном открытом файле.

База [c4d72e5c](https://github.com/Cadiocto/Haiku-GPU/commit/c4d72e5cb3b573d1bd9ff349ee90a5c44dff737e), дерево `a86dc4db1a2a79157005ddb7a4514f1fce41ea21`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-X · BView и измеритель app_server

Перегрузки FillRect/FillRegion без аргумента цвета поддержаны для B_OP_COPY и сплошной заливки. В отдельную сборку добавлена n150_desktop_run с ручными командами квалификации.

База [711ca6fc](https://github.com/Cadiocto/Haiku-GPU/commit/711ca6fc3c4b466afd494b34f954997d31e18cc3), дерево `9e6f6d7581f6b1261c23ebbae0b03a539663d82e`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-W · Фиксированный H.264 High IDR из сессии рабочего стола

Сервис получает VCS0 для 144×48 под активным владельцем дисплея через отдельный запрос после ACQUIRE. При загрузке запрос не выполняется. Доступны команды только для фиксированной сцены без адресов от клиента. Реальное декодирование не подтверждено.

База [21daa5dc](https://github.com/Cadiocto/Haiku-GPU/commit/21daa5dcaa8a1d99c0940676be8b3dca68351758), дерево `2a6094c5bde38c369bf087e8acd5e59b0e75ed7b`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-V · Синхронизация и срок жизни GEM

Ожидание GEM и чтение отметок времени RCS расширены по вызовам Iris. Средства для произвольных команд GPU не открыты.

База [06311c25](https://github.com/Cadiocto/Haiku-GPU/commit/06311c25660e1fa6a5c93c7d2382f3fb7dcd67cd), дерево `d825b89b90c929395e6d0a88737d011c9d3b7450`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-U · Проверка дескрипторов EGL и Iris

Поиск Intel GPU и проверка завершений используют тот же открытый файл n150_render. Обычный процесс Iris остаётся недоступен до появления безопасного провайдера и роли клиента.

База [7468ee2a](https://github.com/Cadiocto/Haiku-GPU/commit/7468ee2a657a7d1b1d8e4df3cd9ba4e4b24cf190), дерево `3d6aba2139b9fd26ccb0481e819abcb5efcdbe4b`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-T · Завершение VCS0 и возврат шести страниц

Сохранена реализация однократной выдачи VCS0. Реального IDR с GPU ещё нет.

База [265aa48b](https://github.com/Cadiocto/Haiku-GPU/commit/265aa48b48dc208f880e744b1238e3854e1b2970), дерево `27ec50dac18145de80996687ba4ac9acec6bfd5f`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-S · Передача управления после BCS

Появилось отдельное окно работы с RCS0 или VCS0 под той же активной VT-d. Проверены захват и возврат между отрисовками. Нативный запуск №125 (52365861034) пока показывает этап checkout RenkuOS.

База [0012e2aa](https://github.com/Cadiocto/Haiku-GPU/commit/0012e2aaf40d4af4bd47e3891dbec2e4839c3d51), дерево `d2f01e97aee624c7a1547d1b03e9f1c58f1407f6`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-R · Пространство адресов Iris на открытом дескрипторе

Поддержаны запрос VM исходного контекста и softpin для пути Iris с одним RCS. Общего исполнительного провайдера ещё нет. Сборка компонентов №125 (52365861034, 9e6e5df4) в работе.

База [1a8fe7a0](https://github.com/Cadiocto/Haiku-GPU/commit/1a8fe7a00ff13836783a260c080aa5695f52ddcd), дерево `94c942bae14c62f415041680a9082592c3383bbf`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-Q · нативные цели и совместимость Mesa и FFmpeg

Добавлены независимые нативные цели для службы рабочего стола и Direct MediaPlayer с плагином FFmpeg. Сочетание [components only] [desktop check] запускает проверки в одном задании даже при ошибке отдельного шага Mesa после базовой сборки.

База [60c968ef](https://github.com/Cadiocto/Haiku-GPU/commit/60c968ef899aad62dc3be98414242822eb728d7b), дерево `e910b7384c614f1beb254f28e1024ad89eeff07e`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-P · повторное использование теневых буферов

Убраны дополнительная закреплённая область и одна полная копия 9 216 000 байт на задание. Служба использует незанятый теневой буфер, исходные данные прежнего задания сохраняются до повторной проверки.

База [14db87ce](https://github.com/Cadiocto/Haiku-GPU/commit/14db87ce9d6b3adb020a99a7d347e0d4b9f764dd), дерево `5b144aef8582a9ee75f961605417f10d7e15f501`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-O · раздельная выдача мест для VCS0, RCS0 и BCS0

Добавлено выделение шести слотов GGTT для VCS0. Проверены взаимное исключение, отзыв и возврат. Привязка NativeVcsBinding проверяет размер загрузочной записи и удержание одной версии домена.

База [e2aa0b8a](https://github.com/Cadiocto/Haiku-GPU/commit/e2aa0b8a0e614a526c2683ff5ac3b5a01fcc0e28), дерево `89d30f61808fd95faea02f913f25aac5bd422fc9`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-N · прямая передача между MediaPlayer и декодером

Для режима RENKU_N150_PRIVATE_VA=direct добавлены управление поверхностью в дочернем процессе, ожидание фактического выбора кадра MediaPlayer и отдельное завершение показа или сброса. Обычная ветка декодирования сохранена.

База [8627b99f](https://github.com/Cadiocto/Haiku-GPU/commit/8627b99fe286a8e220e9393dbaea8c55c5574f47), дерево `3f3f86561f4233f5d80d98d0f74faab4307b77d1`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-M · единый домен кадров, RCS и VCS

В NativeFrameArena и NativeTranslatedDma объединено резервирование до единичной активации. Ядро проверяет возможность возврата обоих движков до восстановления VT-d. Добавлена маршрутизация запросов libdrm на том же fd, в том числе topology, engine и device queries.

База [1b7d73e0](https://github.com/Cadiocto/Haiku-GPU/commit/1b7d73e0d4a667c8c920d2da1d46420fd1e17ec6), дерево `2ae03ca149b9fad959094d328857ca72e6b80e22`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-L · очередь VCS0 и привязка RCS0

Подключены код контекста VCS0, очередь ELSQ, проверка событий CSB, ошибок MFX, остановки и отзыва, а также слой RCS0 для уже удерживаемой области регистров. Пустая картинка после имитации завершения отклонена по Y и UV.

База [6ad5fe9c](https://github.com/Cadiocto/Haiku-GPU/commit/6ad5fe9cd93f66f1be2d55831daa1079b5a7990d), дерево `9c26efcb2a72d1dc330d298143ece7b10d216237`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-K · владение RCS и файловый интерфейс

Отдельная выдача 18 GGTT слотов рядом с семью BCS. Запросы GEM, VM, context, EXECBUFFER2, syncobj и IrisReceipts обслуживаются на одном открытии только при наличии провайдера исполнения.

База [ed2bc352](https://github.com/Cadiocto/Haiku-GPU/commit/ed2bc352162e6c318d6e79a618753f84d5390324), дерево `3a2c1632cf503be7f8729fd2895f32679e1e6ac7`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-J · отдельный профиль рабочего стола

Опция [desktop session] включает согласованную сборку панели, владельца v8, службы v5, приложения и частного стека EGL. Убрана регистрация автотеста BCS из этого профиля. Обычный контроль сохраняет прежнюю службу v3.

База [9e6e5df4](https://github.com/Cadiocto/Haiku-GPU/commit/9e6e5df4f66f866303acfa7dc5d66834d05ca209), дерево `a4129ba78421e466ab60fe5729a04275e353e11d`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-I · повторное использование SDK после сбоя №124

№124 прошёл сборку компонентов и iris-client. Распаковка SDK в bind mount с правами runner при подготовке Mesa остановилась на SYS:NAME. В CI теперь один извлечённый SDK на задание, контроль содержимого перед Meson.

База [31c48594](https://github.com/Cadiocto/Haiku-GPU/commit/31c48594eaaf6ecf7afbb28d126494430938ee0e), дерево `3bf4f79e3a0d78da25668e26e5e6f56f70afa8a1`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-H · отдельный комплект native-mesa для Live

Добавлена раздельная поставка EGL/Iris и libdrm без замены системного EGL. N150_NATIVE_MESA=1 требует полный манифест и соответствующий клиент из того же запуска.

База [12430a3c](https://github.com/Cadiocto/Haiku-GPU/commit/12430a3c5fa80f5db57fa4f8f133df497b566609), дерево `2d7aa9164e3be22532b78e3624c81f15590337f1`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-G · импорт текстур и EGLImage

Добавлены оба пути импорта видео и повторное использование текстур при изменении части рабочего стола. Подтверждение показа пока моделируется.

База [7076c016](https://github.com/Cadiocto/Haiku-GPU/commit/7076c016f30192e42e061597ade721e4ad66643d), дерево `ab167b4df2dd542e0ff1cd855cc1893a136cd03e`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-F · провайдер VCS IDR и композиция

Добавлены построение и проверка приватного пакета AVC IDR, обработчик провайдера VCS, тестовый декодер и сравнение с FFmpeg, импорт в GL и композиция кадра рабочего стола. Подлинного завершения VCS и воспроизведения через Iris ещё нет.

База [2c4635a7](https://github.com/Cadiocto/Haiku-GPU/commit/2c4635a7114e6606d5c6dd971c28f15fa8a75b80), дерево `ee9adf0589688c396f02f019f27252c56ae47da7`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-E · DrawingEngine и полноразмерный BCS

Linux, модель устройства. Реальные методы DrawingEngine, FrameClient, обработчик ядра и очередь BCS связаны. В четырёх сессиях совпали пиксели 64 кадров. Отдельная серия из 2049 кадров прошла границу повторного использования меток. На N150 это ещё не проверяли.

База [d534d129](https://github.com/Cadiocto/Haiku-GPU/commit/d534d129ae0d1ee2e68741ea5bc19fd2025632fc), дерево `fa2880888efa17e35ab16e697cad9070d495821d`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-D · единый домен кадров

В профиль рабочего стола включено расширение малой области BCS до двух кадров и таблиц в одном домене. Возврат семи PTE и восстановление VT-d проверены моделью. Полноразмерная команда в следующем блоке.

База [f650f7cc](https://github.com/Cadiocto/Haiku-GPU/commit/f650f7cc4dd1c38edaed92674e6ca3682cb5d789), дерево `a93687bccc871e58ef9186a55d2eb84f5b692aaa`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18-C · повтор нативной сборки Iris

Проверены оба входных заголовка кросс-сборки после отказа №123. Проверка ELF сравнивает каждую библиотеку с целевой средой Haiku. Получение кадров аппаратным Iris ещё не подтверждено.

База [9a41e76e](https://github.com/Cadiocto/Haiku-GPU/commit/9a41e76e7dbd6624c640e09e53be95d06d7b042a), дерево `88b8541f9c8b2d6e8ee9117f9849a053fbd82e36`. Физический запуск не проводился.

## 2026-12-28 · RUN002 / CP37-D · TL18 RESUME · передача новому исполнителю

После TL18-B в четырёх сессиях модели после передачи экрана прошли малые FILL, COPY и BATCH. Полноразмерный ACQUIRE отклонён во всех четырёх. На N150 этот режим пока не проверен. Опубликованы отдельный восстанавливаемый черновик, проверка ioctl, два экспериментальных патча для тестов и задание следующему исполнителю. Полное ускорение рабочего стола, OpenGL, декодирование и композиция остаются открыты. RC2 не менялась. №122 не согласован для физического запуска.

[Восстановление и проверки](experiments/run002/evidence/TL18-RESUME/README-RU.md) · [16 разделов задания](experiments/run002/evidence/TL18-RESUME/01-AGENT-RU.md) · [Результаты](experiments/run002/evidence/TL18-RESUME/tests/results.tsv)

## 2026-12-28 · RUN002 / CP37-D · TL18-VIDEO · Рабочий процесс VA для Media Kit

Включение VA в Media Kit изолировано от системных библиотек. Аппаратные декодеры не заявлены. Прежняя программная конфигурация остаётся доступной.

[Материалы](experiments/run002/evidence/TL18-VIDEO/) · [Родитель 4c157540](https://github.com/Cadiocto/Haiku-GPU/commit/4c15754061b159b234b4b9c7a7409a3f9cb963fe)

## 2026-12-28 · RUN002 / CP37-D · TL18-IRIS · Проверка происхождения кадров EGL

Модель EGL проверяет раздельные причины отказа. Аппаратный OpenGL не подтверждён. Рабочий режим 2D готов к интеграции больших поверхностей.

[Материалы](experiments/run002/evidence/TL18-IRIS/) · [Родитель 5e12aaf4](https://github.com/Cadiocto/Haiku-GPU/commit/5e12aaf42a9ead2b4a04e7cb4e67a8e56b29cd7c)

## 2026-12-28 · RUN002 / CP37-D · TL18-B · Отдельная сессия владельца рабочего стола

Зафиксирован первый положительный результат в модели для 2D после выдачи экрана. На этом шаге новый режим не установлен и не включён в Live. Выполняется сборка компонентов №123 с 3fca18f4.

[Материалы](experiments/run002/evidence/TL18-B/) · [Родитель 3fca18f4](https://github.com/Cadiocto/Haiku-GPU/commit/3fca18f4de6bea806373979363118707c1864586)

## 2026-12-28 · RUN002 / CP37-D · TL18-A · Проверка №122 и сборка полного EGL

Полный стек не принят. В №122 отказ 12/12 и codecs=0, аппаратный запуск не согласован. RC2 не меняется.

[Материалы](experiments/run002/evidence/TL18-A/) · [Родитель 6f8274c2](https://github.com/Cadiocto/Haiku-GPU/commit/6f8274c215c520de75c53580149a4b7f78fba631)

## 2026-12-28 · RUN002 / CP37-D · TL18 · независимая приёмка №122

Тимлид принял №122 как программную контрольную точку. Рабочий аппаратный драйвер не принят. Не загружать этот ISO для проверки рабочего стола и не заменять RC2. Новый контроль модели показал отказ всех 12 внешних FILL/COPY/BATCH после четырёх успешных серий загрузчика. Главная задача — действующий путь от app_server к BCS0 после передачи экрана. Параллельно продолжаются RCS0 с Mesa Iris, VCS для четырёх кодеков и GPU-композиция. Конечный критерий — плавная общая сцена на Chuwi N150.

[Решение и проверки](experiments/run002/evidence/TL18-122/README-RU.md) · [Продолжение интеграции](experiments/run002/evidence/TL18-122/NEXT-RU.md)

## 2026-12-28 · RUN002 / CP37-D · TL17-122 · Live №122 · две загрузки QEMU, передача на приёмку

ISO №122 прошёл программные проверки. На устройстве не загружался. В Live единственная служба v3 обслуживает загрузочную серию вне экрана, для рабочего стола остаётся BLOCKED. Прокрутка больших областей и поворот работают через CPU, Media Kit использует системную FFmpeg. В QEMU подтверждены исполнение пользовательских проверок поверхностей и обмена, загрузка библиотек. Отсутствуют действующий сеанс GPU для оболочки, нативный провайдер RCS0/Iris и аппаратные кадры VCS для H.264, HEVC, VP9, AV1. Полная сцена, плавность и установка не квалифицированы.

[Материалы](experiments/run002/evidence/TL17-122/) · [Родитель 7a987ad6](https://github.com/Cadiocto/Haiku-GPU/commit/7a987ad6485a62bb34d0f0f8308a0a3ba12ee0bb)

## 2026-12-28 · RUN002 / CP37-D · TL17-LONG · Длительная проверка 1080p на CPU

CPU, 1080p, 1242 с по часам Linux. Опоздали 2013 кадров, в том числе 1285 в двух проходах без введённых задержек. Наихудший интервал в ОЗУ 852,496 мс. Плавность не подтверждена.

[Материалы](experiments/run002/evidence/TL17-LONG/) · [Родитель 20f01948](https://github.com/Cadiocto/Haiku-GPU/commit/20f01948e5866078277713607356630b4857850d)

## 2026-12-28 · RUN002 / CP37-D · TL17-QCHECK · Второй сеанс QEMU для нативных проверок

Добавлена вторая одноразовая копия для нативной проверки CPU-поворота, межпроцессных кадров, загрузки библиотек и ожидаемого отказа Iris. Штатные загрузка, RC2 и отчёт первой копии без изменений.

[Материалы](experiments/run002/evidence/TL17-QCHECK/) · [Родитель 7711558f](https://github.com/Cadiocto/Haiku-GPU/commit/7711558ff293fdf84b2cc722cd64e026e3a0a447)

## 2026-12-28 · RUN002 / CP37-D · TL17-DOPT · Поворот прокрутки без лишней копии выровненных строк

Первый сдвиг 1919×1199 идёт через CPU без 1124 синхронных отправок. Для основных выровненных строк данные теперь записываются сразу из регистров SSE2, края и курсор проверены. Выигрыш N150 пока не измерен.

[Материалы](experiments/run002/evidence/TL17-DOPT/) · [Родитель 314aea39](https://github.com/Cadiocto/Haiku-GPU/commit/314aea39231e1c430dbb0bfb5957dde9a4a615da)

## 2026-12-28 · RUN002 / CP37-D · TL17-BH · Программы проверки поверхностей, IPC и выбора Iris

В Live переносится клиент Iris, тест areas и ports и проверка поверхностей CPU. По умолчанию не запускаются. Нативного EGL и аппаратной композиции пока нет.

[Материалы](experiments/run002/evidence/TL17-BH/) · [Родитель 17df0a4a](https://github.com/Cadiocto/Haiku-GPU/commit/17df0a4abd3c574df81cad7046cf0e6b5d6dac2f)

## 2026-12-28 · RUN002 / CP37-D · TL17-BG · Live №121 и контроль защиты стека

Уточнён конец ветви машинного кода GCC при аварийном завершении процесса. Рабочий ABI устройства и оба лимита стека сохранены.

[Материалы](experiments/run002/evidence/TL17-BG/) · [Родитель 15b3c6cb](https://github.com/Cadiocto/Haiku-GPU/commit/15b3c6cb5675e1cbfb16283b308b95409be93101)

## 2026-12-28 · RUN002 / CP37-D · TL17-BF · Сверка компонентов №18 и запрос семи профилей VA

В компонентах №18 собраны MediaPlayer, плагин, загрузчик VA, worker и клиент Iris. Режим --query проверяет объявленные форматы отдельно от исполнения. Реального поставщика видеодвижка пока нет.

[Материалы](experiments/run002/evidence/TL17-BF/) · [Родитель 4d12edb1](https://github.com/Cadiocto/Haiku-GPU/commit/4d12edb1b19567348ed09be0fb860642c45e259b)

## 2026-12-28 · RUN002 / CP37-D · TL17-BD · Повтор прокрутки и сбои на границах повреждений

Первый полноэкранный сдвиг остаётся на CPU. Малые операции и повторное использование полос проверены в модели. Реальные задержки аппаратной очереди неизвестны.

[Материалы](experiments/run002/evidence/TL17-BD/) · [Родитель 9b791c08](https://github.com/Cadiocto/Haiku-GPU/commit/9b791c083af7a8227a6be0993142261857d57540)

## 2026-12-28 · RUN002 / CP37-D · TL17-BB · Повторная сверка оригинальных архивов Live и Xvfb

Запуск Xvfb на a983ff87 подтверждает программный обмен и 224 swap. Исходный профиль №118 используется только для контроля. Пользовательская сцена с аппаратным GL и видеодекодированием открыта.

[Материалы](experiments/run002/evidence/TL17-BB/) · [Родитель 5c5d1066](https://github.com/Cadiocto/Haiku-GPU/commit/5c5d1066005e8d869373984337599154fc7a32fa)

## 2026-12-28 · RUN002 / CP37-D · TL17-BA · Приватные библиотеки VA из того же запуска

Библиотеки VA и worker изолированы от системной FFmpeg. В Live добавлена отдельная утилита проверки привязки библиотек, без автозапуска. Для передачи декодированных кадров в MediaPlayer требуется работающий VCS и отдельный рабочий процесс.

[Материалы](experiments/run002/evidence/TL17-BA/) · [Родитель bbb929ed](https://github.com/Cadiocto/Haiku-GPU/commit/bbb929ed4eca084db115d255c12e1f70c65bef96)

## 2026-12-28 · RUN002 / CP37-D · TL17-BE · Сопоставление целей Jam и компонентов

Добавлена проверка нативного транспорта YUV и загрузчика EGL. Для вывода на панель нужны права владения и физические результаты.

[Материалы](experiments/run002/evidence/TL17-BE/) · [Родитель 327b12ce](https://github.com/Cadiocto/Haiku-GPU/commit/327b12ced6fe939216cd74b34e9493b86e398595)

## 2026-12-28 · RUN002 / CP37-D · TL17-BC · Восстановление после отсутствия поставщика

Повторное открытие допускается после закрытия последней ссылки только при отсутствии модуля до выдачи профиля. Использованный сеанс не получает второй допуск. Live сохраняет эксклюзивный ранний M2.

[Материалы](experiments/run002/evidence/TL17-BC/) · [Родитель a983ff87](https://github.com/Cadiocto/Haiku-GPU/commit/a983ff879a1ba32b473c983e5f48787da7524d53)

## 2026-12-28 · RUN002 / CP37-D · TL17-AZ · Сборка №120 и объединённый профиль из десяти целей

В одном профиле staged-служба, клиент, драйвер и app_server с безопасным возвратом к CPU. Жизнь автоматической серии не передаётся рабочему столу. Для проверки физической системы разрешения нет.

[Материалы](experiments/run002/evidence/TL17-AZ/) · [Родитель e5c08e7f](https://github.com/Cadiocto/Haiku-GPU/commit/e5c08e7ff8a35c5d04c92c0ab42c3002b3c46d87)

## 2026-12-28 · RUN002 / CP37-D · TL17-AY · Области Haiku и порты для обмена кадрами

Участники обмениваются NV12 и P010 через areas и ports. Используются доверенные процессы одного пользователя, макеты вызовов ОС. Воспроизведение Media Kit с аппаратным импортом ещё не подключено.

[Материалы](experiments/run002/evidence/TL17-AY/) · [Родитель 478d68e5](https://github.com/Cadiocto/Haiku-GPU/commit/478d68e5461c7374603b5b5e94d6bfd86412816c)

## 2026-12-28 · RUN002 / CP37-D · TL17-AX · Анализ времени показа, задержек и перекрытий

Раздельная статистика сроков, пропусков и штатных повторов. Пока нет единой аппаратной шкалы времени ввода, вывода, работы GPU и звука.

[Материалы](experiments/run002/evidence/TL17-AX/) · [Родитель f6aa315b](https://github.com/Cadiocto/Haiku-GPU/commit/f6aa315bc24fdad4afd9e382afeb1e5df78d58bc)

## 2026-12-28 · RUN002 / CP37-D · TL17-AW · Закрепление двух кадров и исправление сборки BufferLab

В отдельном компоненте собраны общие таблицы и один BLT 1919×1199. Для безопасного показа ещё нужны активация в сеансе сервиса и подтверждённая отставка контекста.

[Материалы](experiments/run002/evidence/TL17-AW/) · [Родитель 6b74819b](https://github.com/Cadiocto/Haiku-GPU/commit/6b74819bb8d201cd23582e37355d4d40587114af)

## 2026-12-28 · RUN002 / CP37-D · TL17-AV · Изолированный EGL-клиент для нативной сборки

Клиент ищет выделенную библиотеку EGL. Проверка принадлежности контекста Iris обязательна. Сборка полноценной Mesa на системе, поддержка i915 и оконный GL открыты.

[Материалы](experiments/run002/evidence/TL17-AV/) · [Родитель b8ca0d5d](https://github.com/Cadiocto/Haiku-GPU/commit/b8ca0d5d7d82d0a7cd11a81b6ec0d4c0cd6c6543)

## 2026-12-28 · RUN002 / CP37-D · TL17-IPC · Декодирование и композиция в разных процессах

Обмен YUV между процессами подтверждён в Linux на memfd. Программное декодирование и GL с двумя ориентациями. Обмен не свидетельствует о работе VCS или Iris.

[Материалы](experiments/run002/evidence/TL17-IPC/) · [Родитель 6b34c142](https://github.com/Cadiocto/Haiku-GPU/commit/6b34c142b788804dd6337f1f9a68d3f39adecd48)

## 2026-12-28 · RUN002 / CP37-D · TL17-AU · Сверка отчёта, ранней загрузки, маршрута и syslog

Раздельная проверка BUILD, SID, источника ошибки, очистки и этапов BCS0. Работа остальных движков не подразумевается.

[Материалы](experiments/run002/evidence/TL17-AU/) · [Родитель ee1b1577](https://github.com/Cadiocto/Haiku-GPU/commit/ee1b15776ee9e2328f057f64650dd8a6d55deb76)

## 2026-12-28 · RUN002 / CP37-D · TL17-AT · Реальная идентификация экрана EGL и контрольная сцена GL

Проверка выбранного адаптера использует текущий экран EGL и дескриптор DRM. Программный рендерер исключён из аппаратных результатов.

[Материалы](experiments/run002/evidence/TL17-AT/) · [Родитель 87ff4f8d](https://github.com/Cadiocto/Haiku-GPU/commit/87ff4f8d147fc498c5800f40bac446ccca892a00)

## 2026-12-28 · RUN002 / CP37-D · TL17-AVCROP · Обрезка кадра NV12 и P010

Передаётся видимая область после обрезки с учётом плоскостей цветности. Стенд композиции пока программный. Показ на панели и аппаратное декодирование не подтверждены.

[Материалы](experiments/run002/evidence/TL17-AVCROP/) · [Родитель 50af6348](https://github.com/Cadiocto/Haiku-GPU/commit/50af6348cf99278cccedf423fddf3d83538b3892)

## 2026-12-28 · RUN002 / CP37-D · TL17-AS · Жизненный цикл страницы статуса RCS0

Подключена страница статуса в NativeRcsLaunch. Реальная выдача окна и доказанное выполнение треугольников на N150 остаются открыты.

[Материалы](experiments/run002/evidence/TL17-AS/) · [Родитель 2b093bee](https://github.com/Cadiocto/Haiku-GPU/commit/2b093beee32c651c405577e66eb2e6265502e82d)

## 2026-12-28 · RUN002 / CP37-D · TL17-AR · Диспетчер VLD и проверка MFX AVC

Шесть операций VLD связаны с файловым дескриптором и поколением поставщика. Есть контрольный AVC High IDR, DPB отсутствует. Без нативного поставщика запрос возвращает 0 кодеков. Видеоускорение не подтверждено.

[Материалы](experiments/run002/evidence/TL17-AR/) · [Родитель 082a56b3](https://github.com/Cadiocto/Haiku-GPU/commit/082a56b375daf4ce0cf30270c97f02b9b8ad575b)

## 2026-12-28 · RUN002 / CP37-D · TL17-AQ · Прокрутка app_server и ограничение синхронного пути

Для полос до 2048 пикселей подключена очередь. Модель 1919×1 дала 1/0/1 отправку. Для 1919×1199 устранена серия из 1124 синхронных обращений в интерфейсе, область пока копируется CPU. Нужен полноразмерный аппаратный путь.

[Материалы](experiments/run002/evidence/TL17-AQ/) · [Родитель 8ed6d896](https://github.com/Cadiocto/Haiku-GPU/commit/8ed6d89684a1caed5f6d3dc90c6c503ad2eff168)

## 2026-12-28 · RUN002 / CP37-D · TL17-AP · Общий загрузочный владелец и сокращение проверок дескриптора

Включена служба для стартовой серии. Публикация полной пользовательской готовности до решения вопроса совместного доступа к экрану привела бы к ложному успеху. Рабочий стол пока на CPU.

[Материалы](experiments/run002/evidence/TL17-AP/) · [Родитель e6db5466](https://github.com/Cadiocto/Haiku-GPU/commit/e6db546671934ae180305effc87a01b15d74fff9)

## 2026-12-28 · RUN002 / CP37-D · TL17-AO · Сверка двух уведомлений ISC в Live

Исправлена проверка наложения ISC в образе с MediaPlayer. Ожидается проверка фактических пакетов. Статус ускорения без изменений, физический результат ограничен BCS0 вне экрана на №115.

[Материалы](experiments/run002/evidence/TL17-AO/) · [Родитель abb2f3c9](https://github.com/Cadiocto/Haiku-GPU/commit/abb2f3c9f962850b7223fbffdf7f85ff12dff4ed)

## 2026-12-28 · RUN002 / CP37-D · TL17 NEXT · Передача исполнителю

Нужен один сеанс с плавным рабочим столом, прокруткой, OpenGL и роликом в MediaPlayer. Последнее физическое подтверждение — Fill → Copy → Fill вне экрана на №115. Ускоренная оболочка, нативный Iris, аппаратные H.264, HEVC, VP9 и AV1 и общая GPU-композиция требуют доказательств на ноутбуке. Установленная RC2 сохранена. Допуска к загрузке нового ISO эта запись не даёт.

В №17 отдельно собраны нативные модули, приложение и библиотеки мультимедиа. Ветвь Live №119 не включает службу n150_render и остановилась на повторе файла лицензии. На первой уникальной прокрутке подтверждены 1124 модельные отправки. Следующая реализация должна соединить службу, крупные поверхности и вывод в одном образе.

[Протокол и продолжение](experiments/run002/evidence/TL17-NEXT/README-RU.md) · [16 разделов](experiments/run002/evidence/TL17-NEXT/01-AGENT-RU.md) · [Версии](experiments/run002/evidence/TL17-NEXT/02-STATE-RU.md) · База [0b9d4b10](https://github.com/Cadiocto/Haiku-GPU/commit/0b9d4b107419c7660adef28c8452b86b92690216), дерево `99f9bff7984a5f2e9d742aac0011fe2850674c0b›.

## 2026-12-28 · RUN002 CP37-D TL17 · После показа в Xvfb сверены 44 кадра рабочего стола и видео

Обычный кадр и кадр с полями декодера прошли программную проверку до и после показа в виртуальном окне. Приёмка аппаратного ускорения оболочки, OpenGL и декодирования на N150 остаётся открытой.

[Задание и приёмка](experiments/run002/evidence/TL17-OWNER-GOAL.md) · База 2d957aadefbbe428186b747d90102951a28324cc · дерево 5a1ecd199f5cba54da53877f8762da3f4a2c88e1. [Проверка №8](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52318908160) · llvmpipe на CPU. Результат не меняет статус аппаратных испытаний.

## 2026-12-28 · RUN002 CP37-D TL17-AN · Проверка 4410 кадров и исправления цвета и возврата после повреждения

1080p30 в памяти, 4125 из 4410 до срока. Статистика не измеряет экран, звук и декодирование GPU.

[Протокол](experiments/run002/evidence/TL17-AN/README.md) · База caf00efdbcb72b470fe958119b5106c94dce1bec · дерево 4fec67d8ba585c02560f903adca14570f27e9776. Live №119 (52314545429), компоненты №17 (52317349844) в общей очереди. Нужна проверка архивов после завершения. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Ускорение оболочки, OpenGL и видео на одном N150

Владелец требует аппаратного 2D, композиции, 3D и декодирования в общей сцене. Успех отдельной заливки и программный вывод ролика этого не доказывают. Проверять плавность и пропуски на экране.

[Задание и приёмка](experiments/run002/evidence/TL17-OWNER-GOAL.md) · База 8939d2359bf9da8d15274e389a33dda4599c4643 · дерево 66abb4810d24881afd61fc1584af62711bbcd05f. Нативные компоненты №17 и Live №119 отслеживать по исходным SHA. Профиль №119 без службы n150_render. Физических запусков не было.

## 2026-12-28 · RUN002 CP37-D TL17-AM · Передача кадров через EGLImage и EGLSync

При частичном показе в модели считано 19,99 МБ из 110,59 МБ. llvmpipe, BufferLab со стендовыми службами. Физических показов нет.

[Протокол](experiments/run002/evidence/TL17-AM/README.md) · База ef1bcca021547a2d05ebedf0f151466ac8c4c112 · дерево 8454e6476d9ec4d08047f97f9333b0d9bad4ee5d. Live №119 (52314545429), компоненты №17 (52317349844) в общей очереди. Нужна проверка архивов после завершения. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AL · Кадры FFmpeg в GL-композиции без промежуточного RGB

Прямой AVFrame до преобразования в RGB подтверждён локально с llvmpipe, загрузка текстур с CPU. Live №119 сохраняет программный медиапуть.

[Протокол](experiments/run002/evidence/TL17-AL/README.md) · База ef86779c5d4745d4b69f1915fcad26a8b819fe33 · дерево ea3f4279c53c3ab7b9bf3088f414bf2e41b7a264. Live №119 (52314545429), компоненты №17 (52317349844) в общей очереди. Нужна проверка архивов после завершения. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AK · Нативная проверка четырнадцати объектов и обоих исправлений FFmpeg

Путь вывода видео в общем окне повторён локально с 22 кадрами llvmpipe. Iris не выбран.

[Протокол](experiments/run002/evidence/TL17-AK/README.md) · База 7c88146ce062d8e5e9d4d7e82ad8517b989d6cd2 · дерево 2d208dccc8ae1ec521e7921ea94397961cc74166. Live №119 (52314545429, 89b043b3) выполняется с прежним декодером. Нового физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-AJ · Проверка выделения памяти FFmpeg после ошибки в №16

При нехватке буфера Media Kit возвращает B_NO_MEMORY, не выдавая частичный кадр. Программный путь.

[Протокол](experiments/run002/evidence/TL17-AJ/README.md) · База 6752c3e02eec8dfb9403a4ea71bd1c7abaf634df · дерево 01cbc60c72d481db6ea0ec6267539ac79307f197. Live №119 (52314545429, 89b043b3) выполняется с прежним декодером. Нового физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-AI · Зависимые списки полного кадра и сборка кольца BCS0

Код формирования пакетов полного кадра прошёл модель. Отправка на BCS0 в активной службе использует только малые буферы.

[Протокол](experiments/run002/evidence/TL17-AI/README.md) · База a16a8c223c8e48673fa2fef5c98f1055bb1d036c · дерево 72dc4ec54b59dcdd7cc72ccb000ff37bf2c7129c. Сохранены параллельные 4cfdbe38 и a16a8c22 с GL. Xvfb №6 (52316006179) проверен, 22 кадра llvmpipe. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Проверка общего окна и видео прошла на программной Mesa

[Результат и следующий шаг](experiments/run002/evidence/TL17-DESKVIDEO/README.md) · [Xvfb №6](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52316006179). Исходный код 4cfdbe38eee1a121780d625567d12f27bdae639b. В каждом из двух режимов сверены 22 кадра, включая четыре H.264 1080p, и 50 688 000 пикселей.

На N150 подтверждены операции BCS0 вне экрана. Композиция окна и показ NV12/P010 проверены через llvmpipe. В установленной системе и запущенных до этого образах пользовательский показ остаётся на CPU. Реальный показ на N150 и VCS остаются открытыми. Физических действий нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Приоритет владельца — вывод рабочего стола и видео через GPU

[Модуль и контракт](experiments/run002/research/tl17-window/present/README-RU.md). Основание 9d8768807bca830a761f5afeb60c87113e9f8fe8, дерево 29621ab7a88de47cde518c317f38a1875258ae8b. В отдельном модуле GL реализованы совместная отрисовка, масштабирование, учёт перекрытий и поворот 90°/270° без промежуточного чтения RGB.

В текущем Live рабочий стол остаётся на CPU. Дальше нужен нативный контекст Iris, приём видимых областей от app_server, передача видеоплоскостей из Media Kit и вывод на панель с измерением задержек. Сборки Live и компоненты этим изменением не затронуты. Физических действий нет.

## 2026-12-28 · RUN002 CP37-D TL17-AH · Приём и проверка одного H.264 High IDR до отправки VCS

Проверка содержимого VLD до передачи на декодирование. Функции устройства в BCS_ONLY не расширялись.

[Протокол](experiments/run002/evidence/TL17-AH/README.md) · База 6223f9398ed4b236f4d429ae7fa08573852456e0 · дерево f72a48fadabc5b3b186478b819b1732d705e6d85. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AG · Отдельное окно GGTT и возврат RCS0

Реализован возврат адресов RCS на лабораторном интерфейсе. Доступ на устройстве не получен, треугольник на нём не запускался.

[Протокол](experiments/run002/evidence/TL17-AG/README.md) · База b6c74b544b771cf1fe4dca4fc86a0afb53b18d2b · дерево 6e9c65cd453ec42f8bb11738178dfbed6214c0b1. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AF · Исправлено объявление ioctl в нативной DSO libva

На Linux обработка VA снова проходит. На N150 отсутствует подтверждение поддержки VCS.

[Протокол](experiments/run002/evidence/TL17-AF/README.md) · База 89b043b30e98fb332adb7e43d5294c5741978022 · дерево b252f89252a9dacacdde7a66888991f300d94251. Компоненты №16 (52311610647) стартовали до исправления DSO. Live №119 (52314545429) в очереди. Повтор нативных компонентов отправить после начала Live. Физических запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-AE · Объединены изменённый app_server, MediaPlayer и плагин FFmpeg

Подготовлен совместный Live с CPU-декодером, медиасерверами, поворотом рабочего стола и короткой проверкой BCS0. Загрузка VCS или RCS не разрешается этим результатом.

[Протокол](experiments/run002/evidence/TL17-AE/README.md) · База 6165f6b858866e864c58cbe01e71755eecfdb79e · дерево 8c7babc78e0f2b5125897662d16989a8fb6d5987. Физический запуск нового образа не выполнялся.

## 2026-12-28 · RUN002 CP37-D TL17-AD · Двойная проверка адресов двух полноразмерных буферов

Вне активного устройства проверена карта двух кадров 1920×1200 с фрагментацией физической памяти и защитными промежутками. Работы GPU с этим размером нет.

[Протокол](experiments/run002/evidence/TL17-AD/README.md) · База 986c330cf50336c8edaba21122b724e365df7a70 · дерево 4b2d158949dec9dac42f0593375fc7322af4dc7f. Live №118 и Xvfb №5 (52311610618) проверены. Компоненты №15 (52308566481) в работе, №16 (52311610647) в очереди. Нового физического результата нет.

## 2026-12-28 · RUN002 CP37-D TL17-AC · Отдельная страница завершения RCS в общей транзакции VT-d

Нативная подготовка памяти RCS до включения движка, без исполнения и отрисовки. Экранный путь остаётся CPU.

[Протокол](experiments/run002/evidence/TL17-AC/README.md) · База 3c7c6d4e03ff33efca8f81a74b35c519d0ffc5e2 · дерево 344ea295f8a1bc722fa3b017ab100a6f001c0d1b. Live №118 и Xvfb №5 (52311610618) проверены. Компоненты №15 (52308566481) в работе, №16 (52311610647) в очереди. Нового физического результата нет.

## 2026-12-28 · RUN002 CP37-D TL17-AB · Проверка сдвига полного кадра после возврата BCS0

Дополнительная сцена 1920×1200 в RAM проверена на хосте. Xvfb №5 подтвердил совмещение программного видео и GL. Вывод на панель остаётся непроверенным.

[Протокол](experiments/run002/evidence/TL17-AB/README.md) · База 1b847f306548f40042ab456fdb96393f6b8b134f · дерево cf68ab5e4baf88259bf919f3e8a2a17dd128d362. Live №118 и Xvfb №5 (52311610618) проверены. Компоненты №15 (52308566481) в работе, №16 (52311610647) в очереди. Нового физического результата нет.

## 2026-12-28 · RUN002 CP37-D TL17-AA · Запрошена нативная проверка декодера и общего источника видео

Проверяется связывание FFmpeg Media Kit с преобразователем. Программные измерения в TL17-U, функциональная проверка в TL17-Z.

[Протокол](experiments/run002/evidence/TL17-AA/README.md) · База df9f0d13a693330169090f7e6e5e31e2fc41e19e · дерево ecae614d3920d8b3bb9298c07975dd6098b0ae7e. Новые ID фиксируются по получении ответа Actions.

## 2026-12-28 · RUN002 CP37-D TL17-Z · Встроено преобразование YUV в AVCodecDecoder Media Kit

AVCodecDecoder перед swscale обрабатывает поддержанные SDR кадры YUV420P, YUV420P10LE, NV12 и P010LE. Неизвестные режимы идут по обычному пути. Выигрыш против штатного swscale пока не измерен.

[Протокол](experiments/run002/evidence/TL17-Z/README.md) · База 07d1a22ff53cdb60c6b61dc2b546c840dd112921 · дерево d0e6a741db0249ee745f2480c41ea5037c1c3ce0. Live №118 принят по программным проверкам. №15 (52308566481) на более раннем SHA в работе. На N150 запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-Y · Проверен Live №118 с новым app_server

Первый новый app_server найден в ISO и проверен по машинным вызовам, резервный путь CPU. Образ №118 не включает новые изменения после TL17-M.

[Протокол](experiments/run002/evidence/TL17-Y/README.md) · База 948f265fecd96cbdd9e3321671bc52ef4fd15988 · дерево 505598b0aa7c8457ba2bfd459188fdf307f836ac. Перед физическим запуском необходимы отдельная приёмка и решение владельца.

## 2026-12-28 · RUN002 CP37-D TL17-X · Закрытые полноразмерные поверхности и пакеты Copy/Fill

Подготовка одного пакета для полного уникального кадра и сдвига в обе стороны. Полные сравнения 1920×1200 и 1200×1920 прошли в RAM. Реальный экран с GPU не проверен.

[Протокол](experiments/run002/evidence/TL17-X/README.md) · База e8441a72b5497897592351396b5fcb7559d7d82c · дерево cf9a14eab26ff128b05703485d55c849efc60180. Live №118 (52307367994) SUCCESS. Проверка образа продолжается. Компоненты №15 (52308566481) в работе. На N150 запусков нет.

## 2026-12-28 · RUN002 CP37-D TL17-W · Сверка исполняемого образа RCS с Mesa Gen12

Проверена подготовка четырёх вариантов треугольника, шейдеров и записи маркеров. Подтверждения запуска RCS0 или аппаратного Iris нет.

[Протокол](experiments/run002/evidence/TL17-W/README.md) · База 107d34a6df1656aa96342f26561cc311e2fef696 · дерево b11b851bafb064a5facc534daff23ac863af1e2f. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-V · Сокращены повторные проверки BCS0

От descriptor до LOAD число проверок PCI сократилось с 1 642 до 1 218. Время на N150 ещё неизвестно. Xvfb с llvmpipe показал корректную совмещённую сцену.

[Протокол](experiments/run002/evidence/TL17-V/README.md) · База 0d70888bda3ff2a5f1ce3c9ea35a07578d561e42 · дерево 8c8e05eb8529006e766ce714d6be39f6789c1951. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-U · Ускоренное преобразование кадров 1080p и поворот SSE2

На стенде медиана преобразования с поворотом CPU 1080p снизилась для NV12 с 13,720 до 3,628 мс и для P010 с 19,232 до 4,641 мс. Это время обработки в RAM, не частота показа MediaPlayer. Видеодвижок не проверен.

[Протокол](experiments/run002/evidence/TL17-U/README.md) · База 09c881bdc9a59796dbd638e6d2d5d39bf2d3e4da · дерево 347348c8793caf7bad38b392c3f5d97ae40b474d. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-T · Исправление подготовки клипов Xvfb

Локально совмещены программное видео, модель 2D и GL. Результат физического декодера и частота панели неизвестны.

[Протокол](experiments/run002/evidence/TL17-T/README.md) · База 62c3f385513fe8fb66f7b63e9d3aef57e6c1f3d7 · дерево 8ca083ca0e65f553cb01cf7f130c0757ea808f47. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-S · Пакеты через три границы аппаратного тега

Пакетная очередь прошла три оборота на модели. Закрытие во время работы дождалось завершения. Второе аппаратное владение и длительная физическая серия остаются открыты.

[Протокол](experiments/run002/evidence/TL17-S/README.md) · База 7d3cd9ca78cb53be0130b5baa44293975fa09162 · дерево 89366ea1dfc481252c0899bc7a46641a64b76dfc. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-R · Оконная проверка поворота и передачи кадра

Новый тест X11 проверяет повёрнутую текстуру через второй контекст. Нативный вывод RenkuOS ещё не подтверждён.

[Протокол](experiments/run002/evidence/TL17-R/README.md) · База c55a03ac87ae0e1f355e98ad643df7d7bc92b6fa · дерево a4648cd3a253066b16d0df0efee2131b9179080d. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-Q · Обмен текстурами EGL с поворотом через GLsync

M5. Цикл из 96 кадров с поворотом сверен по 589 824 пикселям. По 192 кадра с каждой политикой ожидания без чтения результата. Нативный вывод на панель не проверен.

[Протокол](experiments/run002/evidence/TL17-Q/README.md) · База 57642e621c851b82c85d98133781375123920282 · дерево 4391c60b20767dd38697e239eabe4bbfc29e323b. В работе Live №118 (52307367994) и очередь компонентов №15 (52308566481). Физического запуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-P · Совместная нативная проверка компонентов

Проверка RCS и VA нацелена на отдельный архив нативных компонентов. Нативное включение DSO в Live и декодирование на физическом VCS остаются открытыми.

[Протокол](experiments/run002/evidence/TL17-P/README.md) · База b121e0131b4cb60a8b7fbcb09c6898adb560b493 · дерево 94283b57688a97d205ceaee6740d10792a32abad. [Live №118](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994) на 35b4b2c7. Физического допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-O · Транспорт VLD и исправления FFmpeg и libva

На хосте тестовый транспорт ioctl отработал 7 клипов. Реальный владелец VCS пока отсутствует. Ядро BCS_ONLY по-прежнему сообщает нулевую поддержку аппаратного декодирования.

[Протокол](experiments/run002/evidence/TL17-O/README.md) · База b05004836ca00101b0f0e229446865bf76d9cfac · дерево 34c6bde91c5c26cc283e4bf0087b7fc48145a913. В работе [Live №118](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994) на 35b4b2c7. Физического допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-N · RCS0, публикация ELSQ и подтверждение из HWSP

Добавлена отправка фиксированного треугольника через интерфейс нативного владельца RCS0. В модели 4 изображения совпали, OpenGL проверен на llvmpipe. Владелец питания и HWSP для целевого RCS0, Iris и аппаратный вывод пока не подключены.

[Протокол](experiments/run002/evidence/TL17-N/README.md) · База 35b4b2c7c7faf9ce64c60a6f4f47ccf2d3b82f4c · дерево 1a54a48035645fd9b334fc2daf3d0c5c764cb9a4. Собирается Live №118, RCS в его автозапуск не включён. Аппаратного допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-M · Подготовка кадров и интеграция app_server в Live

Готова подготовка большой прокрутки в двух буферах ОЗУ. Начальная загрузка 1124 LOAD медленнее CPU, поэтому длинная операция не запускается синхронно в Painter. В Live планируется программный вывод через новую очередь.

[Протокол](experiments/run002/evidence/TL17-M/README.md) · База f8ca8afea2a6387e60c5334825b166b1ec11a403 · дерево 8de2dbd5834dfddceeb3eb41d530199fc8d3ce0c. Результата нового Live пока нет. Автозапуск только M2. Физического допуска нет.

## 2026-12-28 · RUN002 CP37-D TL17-L · Побайтовая проверка Live №117

Оригинал №117 проверен для передачи тимлиду. В нём прежний app_server. На N150 подтверждены только предшествующие внеэкранные операции №114 и №115. Ускоренная композиция, Iris и видео остаются открытыми.

[Протокол](experiments/run002/evidence/TL17-L/README.md) · База 93b13829809a27d677a638ad5dade1b60e2a7f6b · дерево e2706b485ec35892062b75727e454b312e8ba2b8. Профиль TL17_M2_BATCH4. Допуска на загрузку нет.

## 2026-12-28 · RUN002 CP37-D TL17 · Продолжение после K · №117, компоненты №14 и окно №2 успешно

[Точка восстановления](experiments/run002/evidence/TL17-RESUME/README.md) · [16 разделов исполнителю](experiments/run002/evidence/TL17-RESUME/01-AGENT-RU.md) · [Live №117](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52293817883) · [Компоненты №14](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52296141984) · [Xvfb №2](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52301284564)

В компонентах №14 обнаружены статические вызовы всех четырёх маршрутов DesktopQueue. В Live №117 прежний app_server. На Xvfb №2 через llvmpipe проверены 112 кадров и 224 обмена с поворотом. Физически на N150 подтверждены три операции BCS0 вне экрана на №115. Большие аппаратные поверхности, показ ускоренного рабочего стола, Iris, VCS и плавность на панели остаются открытыми.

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

Открыты производительность, переход границы 2 046, настоящий оконный вывод, RCS, Iris, VCS и MediaPlayer. В исходном дереве отсутствуют обработка MEDIA_QUERY в проверенных точках входа и модуль renku_iHD. На стенде группировка 256 малых операций дала 4 BLT. Выигрыш времени и плавность на N150 не измерены.

Рабочий драйвер и RC2 не менялись. Новая сборка и физический запуск в TL17-START не проводились. Решение о запуске следующего ISO принимает владелец после независимой приёмки.

## 2026-12-28 · RUN002 CP37-D TL16 · №115 HARDWARE_PASSED · три последовательных задания BCS0

[Протокол испытания владельца](experiments/run002/evidence/TL16-OWNER115.md). BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. Fill A → Copy A в B → Fill A вторым цветом, 3/3, PTE 7/7, DMA восстановлен, изображение совпало. Разовый допуск использован.

Впервые на N150 подтверждены повторные задания BCS0 в одном сеансе. Композиция рабочего стола отключена. Полноценные 2D, аппаратные 3D, видео и плавность на экране остаются открытыми.

## 2026-12-28 · RUN002 CP37-D TL16 · №115 принят для одной диагностики, физический M2 ожидается

[Решение тимлида](experiments/run002/evidence/TL16-TL115/README.md) · [владельцу](experiments/run002/evidence/TL16-TL115/owner/START-RU.txt). GO на одну загрузку Live USB с включённым VT-d на Chuwi MiniBook X N150 без установки. BUILD 9ad0f05dcd3e12467e18aa602063db869a74b940. SHA-256 ISO 075fd3925cd67ca3216fa1adfc0cfdaf507c2585e2a612d2c7e2bc5c4916bc7f.

M1 на №114 принят. В №115 выполняются только три операции BCS0 вне экрана. Последовательность на N150, ускорение рабочего стола, Iris и видеодекодирование ждут физических подтверждений. Рабочая RC2 сохранена. Дальше — управление поколениями и сокращение числа LOAD на кадр.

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

Цель этапа — повторяемые Copy, Fill и прокрутка через драйвер и app_server. Одна аппаратная пара вне экрана принята. Длительная 2D-очередь, композиция, RCS/Iris, декодирование и плавность на экране ещё требуют доказательств. Следующий результат — рабочая модель с настоящей службой и нативный кандидат M2.

## 2026-12-28 · RUN002 CP37-D TL15 · Live №114 · M1 HARDWARE_PASSED

[Физический результат владельца](experiments/run002/evidence/TL15-OWNER114.md) принят. BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695. BCS0, один LOAD, Copy и Fill проверены, обе маски 3, PTE 7/7, DMA восстановлен, изображение совпало, закрытие без ошибок. Разовый допуск использован.

На Chuwi MiniBook X N150 впервые подтверждена аппаратная пара Copy + Fill вне экрана. Композиция рабочего стола выключена. M2–M8 ещё требуют проверки на устройстве.

## 2026-12-28 · TL15 · GO на одну диагностическую загрузку №114 владельцем

[Независимая приёмка](experiments/run002/evidence/TL15-TL114/README.md) завершена. Chuwi MiniBook X N150, VT-d включён, Live USB без установки, автотест BCS0. Только ISO SHA-256 `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695. До приёмки HEAD c32f88d34dd3dbbae020a69a7ea87b28193a82be. №113 HOLD.

Ждём реальный результат M1. Компоненты №11 отдельно. Аппаратные 2D, композиция, 3D и декодирование не подтверждены.

## 2026-12-28 13:37 +0500 · RUN002 CP37-D TL15-L · локальная квалификация завершена, ожидается приёмка №114

[Live №114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) передан. SHA-256 ISO `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Автотест при загрузке, физического допуска нет. Отдельная [сборка компонентов №11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291) прошла проверку. [Протокол](experiments/run002/evidence/TL15-L/README.md).

Сборка плеера с исправленной очередью прошла отдельно от №114. Путь запуска BCS0 и RC2 неизменны. Последний физический факт №107, capture.csb при 0x7007 до LOAD. Аппаратное ускорение интерфейса и декодирования, плавность и пригодность для ежедневной установки ещё не подтверждены. №113 HOLD.

## 2026-12-28 13:31 +0500 · RUN002 CP37-D TL15-K · сборка компонентов №11 успешно проверена

[№11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291) · попытка 1 · job 161596259926 · 8651ed25e5712256636a782c7545c795909b6afa. Скачан и проверен ZIP 18033458308, SHA-256 `4c1e08288cc0266e4a47ca76da648ac8580e437ee4f91d877a7051a6aedeb5ad`. [Протокол](experiments/run002/evidence/TL15-K/README.md).

Сборка исправленного MediaPlayer подтверждена отдельно от Live. Из 28 561 контрольного случая в статической модели ошибок приёма 0, прежде 1 620. Реальный Media Kit и аппаратное воспроизведение пока не измерены. №114 автоматически запускает упражнение при загрузке, допуска на ноутбук нет.

## 2026-12-28 13:26 +0500 · RUN002 CP37-D TL15-J · длительный прогон NV12 и P010

На 8651ed25e5712256636a782c7545c795909b6afa проверена очередь видео, за 1 млн модельных тактов учтены все 330 722 билета. Прошли восемь проверок кадра 1920×1200 с программным декодированием. [Протокол](experiments/run002/evidence/TL15-J/README.md).

Проверены удержание видеобуферов при перемотке, пауза, отказы и повторное открытие. Реальный iHD/VCS и плавность на ноутбуке пока не измерены. №114 ожидает отдельной приёмки, при загрузке тест автоматический.

## 2026-12-28 13:20 +0500 · RUN002 CP37-D TL15-I · начата нативная сборка отдельных компонентов

[Сборка №11](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291) · SHA 8651ed25e5712256636a782c7545c795909b6afa · попытка 1 · [job 161596259926](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52255424291/job/161596259926). При записи идёт компиляция. [Протокол](experiments/run002/evidence/TL15-I/README.md).

Выполняется изолированная сборка плеера и графических компонентов. Независимая приёмка №114 отдельно. До допуска не загружать, BCS0 автоматический.

## 2026-12-28 13:18 +0500 · RUN002 CP37-D TL15-H · реальные методы плеера в проверке компонентов

На базе ef44d60301ce975d67aadca178913526555bec8a добавлены проверки изолированных компонентов. Live №114 без изменений, физическая приёмка открыта. Тест при загрузке автоматический. [Протокол](experiments/run002/evidence/TL15-H/README.md).

Исправление времени проверяется по исходникам MediaPlayer и входит в отдельную нативную сборку. Подтверждена программная работа с повреждёнными областями и поворотом. Физический N150 не запускали.

## 2026-12-28 13:15 +0500 · RUN002 CP37-D TL15-G · Live №114 передан, исправлена очередь MediaPlayer

[№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) из 1c27f76876d6bebe95b9ebdfbf89f17232224695 передан с ZIP проверки. SHA-256 ISO `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Автотест при загрузке. Независимая приёмка и решение владельца открыты. №113 HOLD. [Протокол](experiments/run002/evidence/TL15-G/README.md).

Сверены исходный архив Actions, распакованный образ и 191/191 записей приёмки. Последний физический результат — №107, capture.csb при 0x7007 до LOAD. Очередь плеера исправлена отдельно от Live. Измерений ускорения и плавности на Chuwi пока нет.

## 2026-12-28 12:58 +05 · RUN002 CP37-D TL15 · передача Live №114 исполнителю

[№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) · BUILD 1c27f76876d6bebe95b9ebdfbf89f17232224695 · основание TL15-F f903b441334af76eeced3098966a17a3d46c262a · [протокол передачи](experiments/run002/evidence/TL15-HANDOFF/README.md). SHA-256 ISO `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Независимая приёмка открыта. Автотест при загрузке. Физического допуска нет. №113 HOLD.

Восстановлены готовые файлы для владельца и независимой проверки. №114 проверяет M1 Copy + Fill вне экрана. Последний физический результат — №107, capture.csb при 0x7007 до LOAD. Доказательств ускорения 2D, композиции, OpenGL и декодирования на N150 пока нет. Продолжить параллельную разработку M2–M8 отдельно от текущего образа.

## 2026-12-28 12:37 +05 · RUN002 CP37-D TL15 · F · Live №114 передаётся на независимую приёмку

[№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533), попытка 1, исходники 1c27f76876d6bebe95b9ebdfbf89f17232224695. Дважды проверен распакованный ISO 323 813 376 байт, SHA-256 `3345e62157603c23be6b1425f3e28e7f8b7a506bfe4d6c715e8d24c48f05878e`. Одинаковые извлечённые файлы и отчёты. Материалы в experiments/run002/evidence/TL15-114. Физических испытаний нет. №113 остаётся на HOLD.

Модель и статическая проверка №114 пройдены. На 46D4 остаются недоказанными переход режима, отправка, оба результата, завершение и возврат. Отдельная сборка компонентов №10 перепроверена без включения в Live. M2–M8 аппаратно не квалифицированы.

## 2026-12-28 02:12 +05 · RUN002 CP37-D TL15 · E · завершены обе серии Host и сборка №114

Linux x86-64, GCC 14.2.0. Снимок 1c27f76876d6bebe95b9ebdfbf89f17232224695, дерево bdda828993f3d2db3789f4728d136109eed78899 чистое до и после проверки. [№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) завершён успешно, попытка 1. Источник, задания, команды и протоколы в evidence/TL15-E.

M1 54/54 strict и обе полные проверки Host пройдены. Включены проверки возврата, клиенты и момент последней записи. Проверка внешних компонентов №10 независима от Live. Изображение в RAM совпало для двух поворотов, реальная частота кадров неизвестна.

## 2026-12-28 02:04 +05 · RUN002 CP37-D TL15 · D · контроль потери READY, внешнего GDRST и ошибок при закрытии

На модели дополнительно проверены 19 запусков на эксперименте v2 от 87e605b и на 1c27f76876d6bebe95b9ebdfbf89f17232224695. Среди 18 отказов было 17 ложных успехов в v2. В TL15 все 18 отказов дают QUARANTINED, обычный случай сохраняет 2 раунда, 4 слова, 1 LOAD, verified=3 и возврат 7/7. Эти проверки пересекаются со штатной серией 134.

Независимое чтение кода и повторная проверка не выявили блокера в пути CopyJob, снятия отображений и закрытия питания. Это не аппаратная приёмка. Удержание билета GGTT отличается от удержания уже освобождённых страниц.

## 2026-12-28 02:00 +05 · RUN002 CP37-D TL15 · C · границы очереди MediaPlayer и контрольная точка сборки

На исходниках 1c27f76876d6bebe95b9ebdfbf89f17232224695 проходят 34/34 и 20/20 strict, 27/27 GT, CP35 и ASan+UBSan для общей модели с отдельной серией 134 RESET_CTL. Сборка [№114](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52169914533) запущена единожды. Готов отдельный эксперимент M7/M8 в experiments/run002/evidence/TL15-COMPONENTS. В Live он не входит. №113 HOLD.

M1 пока только в модели. M7/M8 получили тест устаревших событий с эталоном в 128 битах на копии исходников. Аппаратное видео и плавность не измерялись. На Chuwi ничего не запускалось.

## 2026-12-28 01:52 +05 · RUN002 CP37-D TL15 · B · два раунда сброса, публикация и закрытие под контролем RESET_CTL

Интеграция для 46D4. Сохраняются первая ошибка CTL или GDRST и отдельная ошибка GT, в том числе при парке для кеша и перед снятием GT. Согласованы TL15, частные ABI v9/v8, проверки ELF, режимы чтения архивов TL13 и TL14. Исправлена потеря версии вместе со всей записью submission. См. experiments/run002/research/TL15-RESET.md. №113 остаётся на HOLD. Испытаний на ноутбуке нет.

Сохранён однократный BCS0. Сигнал внешнего доменного сброса отдельно проверяется даже при чистом CTL. Не добавлены полномочия M2–M8, новая привязка дисплея или смена режима назад в Legacy. Сохранены RC2, GOP, поворот, GGTT v4, SMAP и VT-d. Последнее физическое свидетельство — №107, остановка capture.csb при 0x7007.

## 2026-12-28 01:40 +05 · RUN002 CP37-D TL15 · A · независимое воспроизведение HOLD на коде №113

Проверены 32/32 файла передачи TL15. Удалённая ветка и дерево e017e17a56094e123e4a74f8dfe9b254958c2793 совпали с приёмкой тимлида. Активных сборок нет. №113 остаётся на HOLD. На исходниках 87e605b обе исходные программы в режиме strict зафиксировали 40 ложных успехов на модели. На отдельных копиях первая проба дала 51/54, вторая 54/54. Все шесть протоколов и сводок побайтно совпали с передачей.

Последнее физическое свидетельство от №107, остановка capture.csb при 0x7007, до Execlists и LOAD. M1 и ускорение M2–M8 аппаратно не подтверждены.

## 2026-12-28 01:27 +05 · RUN002 CP37-D · независимая приёмка TL14 · HOLD для Live №113

**№113 не загружать.** [Проверка тимлида, команды и результаты](experiments/run002/evidence/TL14-TL113/README.md). На исходниках 87e605b28c70a213e09511fd8c963a53cd8a0220 подтверждён ISO 84c04493202a714cc9add8dfff1a363f8d0b64f630c6a8447a772b863a5e692f. Проверенный HEAD 8b1cf1017a31a8e3ea4c12e04d78bb45555a1040. Последнее физическое наблюдение — №107, остановка capture.csb до LOAD.

Linux x86-64, GCC 14.2.0. Манифест 272/272, verify.sh с восстановленным архивом Actions, CP35, 194 строки ASan/UBSan и перепроверка GT — rc=0. В отдельных check-reset.py strict и check-late.py strict на коде №113 оба rc=1. Из 41 отрицательного сценария RESET_CTL получено 40 ложных успехов на модели. Все 13 положительных контролей прошли. На изолированной второй пробе обе команды дали rc=0, 54/54. Код рабочего драйвера не изменён.

Следующий этап TL15 — закрепить проверку RESET_CTL в рабочем пути до отправки и до закрытия, сохранять первое отклонение отдельно от GT, согласовать отчёты и независимо проверить новый ISO. Аппаратное исполнение Copy и Fill и полный возврат на Chuwi остаются открытыми.

## 2026-12-28 00:56 +05 · RUN002 CP37-D TL14 · F16 · Live №113 готов к независимой проверке, физического допуска нет

[№113, попытка 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884) прошёл весь программный конвейер. [Исходники](https://github.com/Cadiocto/Haiku-GPU/commit/87e605b28c70a213e09511fd8c963a53cd8a0220) 87e605b28c70a213e09511fd8c963a53cd8a0220, дерево dd466d4993305d5c5f09ab280edc3ac771fa6011. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884/artifacts/17997440410) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52160273884/artifacts/17996388271) скачаны, сверены с GitHub и повторно разобраны. ISO 323 813 376 байт, SHA-256 `84c04493202a714cc9add8dfff1a363f8d0b64f630c6a8447a772b863a5e692f`. Образ автоматически запускает упражнение BCS0. №111 исключён. Нового физического результата нет.

M1 остаётся исследовательским кандидатом. Поведение сброса BCS0 и перехода на 8086:46D4, фактическое исполнение и возврат ещё неизвестны. В M1 не добавлены параллельные отправители. M2–M8 развиваются отдельно. Проверены модели, программные реализации и компоненты №10 на их собственном SHA. Аппаратные 2D, композиция, RCS, Iris, VA-API, видеодекодирование и плавность на этом ноутбуке не установлены.

## 2026-12-28 00:47 +05 · RUN002 CP37-D TL14 · F15 · проверка нативного пути парного результата

К анализаторам в experiments/run002/evidence/TL14-F13 добавлен pixels.py. Два участка по 1 984 байта с зазором 96 байт проверяются раздельно. В ELF №112 прослежены ветви ошибки данных, служебной страницы, подтверждения CSB, HWSP и двух слов результата. Проверены отказы при вызовах парковки и возврата GGTT. Для непустых указателей проверяются места вызовов и отрицательные ответы. Динамическая цель косвенного перехода не устанавливается статически. Отдельно исправлена устаревшая ссылка на v7 в комментарии BcsDeviceState.h. Заголовок ABI для №113 уже содержит v8. Сравнение препроцессированных файлов с 87e605b показало побайтовое равенство.

Код исполнения сборки остаётся прежним. Критерии успеха M1 требуют физически подтверждённых Copy и Fill и полного возврата. Доказательств выполнения на Chuwi пока нет.

## 2026-12-28 00:39 +05 · RUN002 CP37-D TL14 · F14 · квалификация на дереве №113 и проверка анализаторов

На изолированной копии [исходников №113](https://github.com/Cadiocto/Haiku-GPU/commit/87e605b28c70a213e09511fd8c963a53cd8a0220) повторены шесть серий Linux. Первичные данные, таблица 194 строк с повторами между сериями и сценарии воспроизведения находятся в experiments/run002/evidence/TL14-F13. В 23 инъекциях GT сохраняется первый отказ. При ошибке после возврата 3 или 7 PTE счётчик модели отличает записи от подтверждённого возврата всего набора. Общий успех отвергнут также при позднем сбое с verified=3. Ни целевые модули, ни образ не запускались.

Нативные программы анализа различают отдельные ветви в Linux и объединённые операции в Haiku, включая две фазы локального GDRST и проверку первой ошибки GT. Статический анализ описывает сборку, прохождение этих условий на устройстве ещё неизвестно.

## 2026-12-28 00:32 +05 · RUN002 CP37-D TL14 · F13 · исправлена проверка ELF после №112

[№112](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986) от 41655ae20762d4f0bcc094f86acceb682d19b365 прошёл Host, CP35, подготовку и нативную компиляцию. Stage 5 rc=2, ISO не выпущен. В загруженном [артефакте](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986/artifacts/17996100944) SHA-256 d3bff747a0b16640295933c0be058f4318889745eafc61d27c09386be463e081 правильные v8 платформы и v7 профиля. Проверка стека и её модель всё ещё требовали v7/v6. В F13 изменены только тесты и журналы. Проверяем каждый маркер до NUL, включая повторные, в провайдере и обоих потребителях. Host сравнивает независимые ожидания с двумя заголовками поставки.

Исправлена рассинхронизация проверочных инструментов с собранными модулями. Исполнение Copy и Fill на Chuwi ещё не подтверждено. №111 исключён.

## 2026-12-28 00:21 +05 · RUN002 CP37-D TL14 · F12 · закрыт повтор двух прерванных регрессий F8

На неизменяемом 13a6516df22dddd41b67fc731779b8ef2272717e оба полных прогона и CP35 завершены с кодом 0. Повторно сверены 30 хешей и чистота рабочей копии. Оба прогона дали побайтово одинаковые TL12_CAPTURE (32), TL12_RETURN (624), TL11_SUBMIT (812). При отдельном разборе этих 1 468 сессий на исправленном 41655ae разобраны 1 448 отрицательных исходов и отвергнуты все 20 попыток подтвердить успех по одному журналу ядра. Это данные Linux, а не физические измерения.

Остановка смешанной телеметрии не повторилась при неизменных файлах. Оба воспроизведения версий и журналы в Git. Первое выполнение на N150 ещё не подтверждено, прежний №111 по-прежнему исключён.

## 2026-12-28 00:08 +05 · RUN002 CP37-D TL14 · F11 · подготовка проверки нативных инструкций GT для №112

Исходный коммит 41655ae20762d4f0bcc094f86acceb682d19b365, дерево 0b6147b6257ab66cc3cc44992f083b8d7475a71e, [GitHub Actions №112](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52156551986), попытка 1. В [протоколе F10](https://github.com/Cadiocto/Haiku-GPU/tree/fix/intel-extreme-n150/experiments/run002/evidence/TL14-F10) сохранены независимые 27 и расширенные 23 сценария GT, проверка повреждённых сообщений, строгая привязка версий, проверка пар возврата и первый вариант проверки дизассемблера. Изменений сборочного дерева относительно №112 нет, сохраняются только доказательства и журналы.

Обе исходные серии Host на неизменяемом снимке F8 прошли TL12_CAPTURE и выдали 624 сценария TL12_RETURN. Для итоговой квалификации нужны результаты всех этапов CI на F10. Публикация программного результата не даёт разрешения на физический запуск.

## 2026-12-28 00:01 +05 · RUN002 CP37-D TL14 · F10 · проверка пары и границы возврата после перехода в Execlists

Две новые инъекции GT воспроизвели разные потери диагностики до первой PTE. При снятии STOP реальный отчёт модели leg_exec и activate.stop отвергался клиентом (ioctl submission EIO). Сразу после снятия STOP ещё использовалась фаза Capture, хотя уже действовал новый образ. Теперь оба случая дают 09, admission, gt_fault и удержание с нулём SQ, PTE и LOAD. Условия для activate.stop включают подтверждённый режим и отсутствие изменений GGTT. После последнего подтверждения GGTT фаза меняется на 17 до вызова returnHeld. В C++, shell и Python усилена связь масок каждой операции с результатами, состоянием DMA и подтверждением возврата. Сохранены допустимые CleanupPending, ошибка итоговой проверки экрана и поздний отказ владельца. Подробности в experiments/run002/research/TL14-GT.md.

Для рассмотрения у тимлида требуется новый ISO с GT. Модели подтвердили отсутствие повтора LOAD и независимость Copy и Fill. Сигнал GT не указывает, какой движок его вызвал. Прохождение исполняемых команд и сохранность изображения на N150 ещё не наблюдались. Независимые M2–M8 остаются отделены от загрузочного задания.

## 2026-12-27 23:49 +05 · RUN002 CP37-D TL14 · F9 · сохранение всех 30 файлов F8 Recovery и контроля общего GT

Снимок на 5cd9f73a9e82338bdfeec57f44d892e739aa0559 до обновления четырёх журналов даёт дерево 13a6516df22dddd41b67fc731779b8ef2272717e. Сверены 31 запись манифеста и все 30 файлов, патч повторно не применялся. Дополнение GT читает 0xCEC4 с UC-страницы без записи. Сохраняет первую ошибку, недоступное чтение или последний чистый отсчёт. Охвачены park, оба цикла сброса, CSB 0 → 1/2, запись SQ, LOAD, результат и возврат вплоть до снятия GT forcewake. Частные версии platform v8 и profile v7. Общий fault не даёт атрибуции движку. Защита памяти, VT-d, SMAP, GGTT v4, GOP и RC2 сохранены.

Непубликованные 28 изменений и два новых теста включены целиком. Повторный аудит обнаружил ещё два диагностических пограничных случая. Отдельно сохраняется проверка ранее извлечённого №111 для разработки средств анализа ELF. В рабочий кандидат не входят эксперименты с патчем RESET_TO_11.

## 2026-12-27 23:21 +05 · RUN002 CP37-D TL14 · F8 · повтор четырёх ложных подтверждений GT на №111

Для d479074ee9439469f09ce30fb48ed97929cf979d (№111) подтверждены все четыре ложных HARDWARE_PASSED в модели. Во всех четырёх случаях код записывал verified=3 и возвращал семь PTE. На демонстрационном diff в отдельной копии reset_gt прерван между сбросами, switch_gt до SQ, gt_fault и gt_unreadable после единственного LOAD без возврата. Остальные 23 результата неизменны. Материалы и команды в experiments/run002/evidence/TL14-GT. Текущую сборку не прерывали.

Проверено содержимое 00–02 и 16 хешей RENKU-N150-TL14-GT-CHECK-RU.zip. Адрес 0xCEC4 принадлежит общему GT. Устройство 46D4 и причина аппаратной остановки №107 не дают оснований приписывать реальный fault какому-либо двигателю. Продолжать с согласованным началом CSB 0 → 1/2.

## 2026-12-27 23:06 +05 · RUN002 CP37-D TL14 · F7 · проверка вывода RCS через очередь рабочего стола

В изолированной программе n150-surface-check тестовые пиксели четырёх вариантов RCS проходят через проверку последовательности, nonce, видимости и выхода из контекста. Добавлено сравнение источника и всей поверхности 1200×1920 с отдельным эталоном при 90° и 270°, проверка билета и запрет вложенного завершения NV12/P010. Проверка ELF ищет вызовы обеих функций. Для будущей изолированной сборки включена обязательная проверка SURFACE_HOST в Linux. Путь Live не изменялся.

Результат M2–M8 лабораторный. CPU-эталон через программный OpenGL и статические пакеты RCS не подтверждает Iris. Аналогично успешные проверки форматов и программного декодирования не подтверждают VCS или аппаратный iHD.

## 2026-12-27 23:01 +05 · RUN002 CP37-D TL14 · F6 · раздельная проверка отзыва до и после первой записи

[№109](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52148537188) на 817fe73 прошёл контроль MMIO и серию TL14. Затем test-return-wire.cpp:89 ожидал Owner исключительно до изменения состояния. Трасса с отзывом перед вторым GDRST имеет право на LegacyIssued с карантином. Это уже предусмотрено в производителе, ABI и обоих получателях. Тест исправлен и теперь отдельно отвергает потерю карантина при LegacyIssued для шести причин, включая Owner и Clock. Изменены только тест и журналы.

Протокол при неопределённой активации требует сохранения владения, контекста и ресурсов. Для аппаратного заключения нужны физические показания после первой активации. Проект в стадии предварительной квалификации.

## 2026-12-27 22:59 +05 · RUN002 CP37-D TL14 · F5 · обязательная версия при отправке и непрерывность REQUEST

Повторная независимая проверка на fd93f7f обнаружила две ложные положительные классификации. Новая проверка отклоняет CTL1=2 → CTL2=3 после фазы 5. На самой фазе 5 это допустимая улика отказа. Для Execlists с попыткой LOAD одновременная потеря обеих клиентских меток и n150_origin теперь означает неполный отчёт. Для заведомо исторических сеансов оставлен явный параметр --historical-tl13. Shell и Python согласованы. Тесты расширены для холодного и уже активного режима.

Два дополнительных отказа воспроизведены и исправлены. Границы аппаратного результата прежние, №107 остановился на capture.csb. Ни один промежуточный образ к физической проверке не передавался.

## 2026-12-27 22:56 +05 · RUN002 CP37-D TL14 · F4 · подтверждение EQ-invalid в тесте MMIO

[Запуск №108](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52148170199) для fd93f7fd3f90aa1b0f8d7312143b135dcb13e2a0 завершился до нативной сборки на tests/run002_native_mmio.cpp:725, rc=134. Воспроизведено локально в BCS0 Host. Отдельная модель MMIO ошибочно ожидала успешной регистрации завершения при EL_STATUS=0. Теперь проверяется отказ при 8 и 0, отказ при EIR с EQ-invalid и успех только после снятия EIR при EQ-invalid. Производственный код неизменён.

Физический статус №107 не изменился. Исправлена отдельная модель приёмки результата. Внешний эталон OpenGL проверен на программном renderer llvmpipe, аппаратный Iris остаётся открытой задачей.

## 2026-12-27 22:53 +05 · RUN002 CP37-D TL14 · F3 · локальный BCS0 reset, своя CSB и привязка телеметрии

Девять файлов F из recovery восстановлены один раз и доработаны. До своих PTE только на холодном BCS0 допускается два подтверждённых GDRST=4 в одной процедуре READY. Проверяются питание, отзыв прав, соседние движки, повторное появление запроса, часы, прежние или целиком сброшенные объекты. Снимок прошивки хранится отдельно. Свой курсор 0, два события 1/2, независимые Copy и Fill в одном LOAD и контроль при STOP. Проверка маски событий предшествует PTE. При выпуске в ядро и CLI встраивается Git SHA. Потеря телеметрии не разрешает переход к исторической версии. Обоснование и ссылки в experiments/run002/research/TL14-CSB.md. В отдельном патче MediaPlayer устранена выдача кадра при откате времени между двумя измерениями.

Кандидат M1 остаётся исследовательским. Последний физический результат №107 до LOAD, 0x7007 без расшифровки верхнего поля. Требуется независимая приёмка конкретного образа. Работа M2–M8 остаётся отдельно от пути ранней загрузки, без физического подтверждения.

## 2026-12-27 22:45 +05 · RUN002 CP37-D TL14 · F2 · синхронизация видео и проверка прокрутки

Закрыты два воспроизведённых дефекта. Повторный вход в completeFenced больше не публикует кадр до завершения внешнего наблюдения. При обратном ходе часов во время преобразования в пределах окна показа кадр остаётся в очереди. Добавлено сравнение полных буферов 1920×1200 после FillRect, CopyRect, clipping и прокрутки с областью курсора при 90° и 270°.

Статус M2–M8 остаётся лабораторным. Воспроизведены загрузка RCS на хосте, синтетические VA и программное декодирование четырёх форматов. Установка на ноутбук и запуск GPU не выполнялись.

## 2026-12-27 22:14 +05 · RUN002 CP37-D TL14 · F1 · возврат к прерванной разработке

Восстановлены 372 коммита до 41d36716 и девять файлов F. Сохранённый патч в evidence/TL14-RESUME остаётся эталоном. На соседнем 46D1 [Execution004 и 005](https://github.com/chevydan6/renkuos-native-alder-lake-n/blob/9fc9d65eaf65a80269180189d299a726644b8571/NATIVE_GPU_HANDOFF.md#L577-L588) дали записи HWSP в слотах 1 и 2. Требуется согласовать их с начальной позицией 0. Физических результатов TL14 на 46D4 нет.

M1 в разработке, №107 остановился до смены режима. Идёт независимое ревью. Компоненты №10 прошли статическую проверку, запуск на RenkuOS не проверен.

## 2026-12-27 21:54 +05 · RUN002 CP37-D TL14 · передача F-WIP после остановки чата

[Восстановление и результаты TL](experiments/run002/evidence/TL14-RESUME/README.md). База E `2a0cb0f941d619bf3a2eed05dbf60aec702e6ffe`. [Компоненты №10](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52137622452) успешно собраны на D. Новый Live TL14 не выпущен. При модельной потере обоих расширений у 0x0707 нужен отдельный признак ожидаемой версии. Физический результат №107 остаётся FAILED до смены режима.

M1 открыт. На №107 выдан и возвращён резерв GGTT, до LOAD не дошло. Физический допуск №107 использован. Компоненты M2–M8 отделены от Live, аппаратные 2D, композиция, Iris и iHD не подтверждены.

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

## 2026-12-27 14:57 +05 · RUN002 CP37-D · Аппаратного допуска нет · Live №104 HOLD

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

[№101 на Chuwi](experiments/run002/evidence/TL09-OWNER101.md) дошёл до рабочего стола и остановил упражнение до отправки. M1 открыта. Сейчас нужен механизм владения и выделения GGTT для BCS0. Дальнейшие цели по [M2–M8](experiments/run002/evidence/FULL-DRIVER-DELIVERY-ROADMAP.md) включают ускоренный 2D, композицию рабочего стола, RCS и Mesa Iris, VDBox и декодирование H.264, HEVC, VP9, AV1, плавное воспроизведение и комплексную проверку. Текущая сборка подтверждает только нативную сборку ограниченного пути BCS0.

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

Техническая приёмка образа завершена. Аппаратный результат ожидается.

На момент решения загрузок ISO, QEMU/OVMF и физических испытаний №93 нет. Проверка BCS0 может начаться до рабочего стола. Только отдельный Live USB на Chuwi MiniBook X N150 без установки, без изменения BIOS, SMAP и VT-d. Один запуск, остановка при первом сбое или неясном результате. Следующая точка — исходные RUN002, ROUTE при наличии и syslog либо фото первой ошибки от владельца. Отсутствие повторной паники №92, регистрация GOP, поворот, Copy, Fill и восстановление VT-d требуют проверки на ноутбуке. Подробности и критерии в RUN-LOG.md.

## 2026-12-26 · RUN002 / CP37-D · TL02 · BCS0 Live №93 собран, ожидается независимая проверка образа

[CP37-D BCS0 Offline Pipeline №93](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426), попытка 1, успешно. Источник сборки ea61158ef29da6b7bb40bfa09c5d893daecb6c65, дерево 517d1e312fbc9d33916d3644bdc00833ee2fff82. [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17876818352) и [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17877296132) сверены с GitHub. RenkuOS-N150-BCS0-Live.iso, 323813376 байт. SHA-256 `d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851`.

105 контрольных сумм, ядро с GOP, 9/9 ELF, RC2, HPKG и ESP проверены на хосте. Документация после сборки отделена от исходного SHA. ISO_BOOT, QEMU_OVMF, PHYSICAL_GPU — NOT_RUN. Последний физический результат — SMAP PANIC №92. Не повторять №92. Следующий шаг — решение независимого TL по конкретному SHA-256 №93 и отдельный допуск владельца. Подробности в experiments/run002/evidence/TL02-BUILD.md.

---

## 2026-12-26 · RUN002 / CP37-D · TL02 · сверка поставленного ядра GOP

TL01 принят независимым TL на Linux. Владелец разрешил CI для незагруженного BCS0 Live. Принятое дерево 95b4452925c2ff3f639dd252ced07c2a29356f28 опубликовано в fix/intel-extreme-n150 как 869d535184e81ecf6489ce0f4d62f26ec1a3b074. В этом изменении добавлены контроль ядра в haiku.hpkg внутри ISO и диагностика post_vm и post_modules. Проверки хоста пройдены. Нативный результат ожидается. Последний физический результат #92 SMAP PANIC. Загрузка на Chuwi без отдельной приёмки конкретного SHA-256 закрыта.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 · возврат ссылок и итоговые регрессии

Локальные TL01 и A1 передаются на независимую техническую приёмку. Графический вывод RC2 и поворот сохранены в исходниках. Устранены воспроизводимые на Linux ложные допуски GOP, выдача работы после отзыва, противоречия диагностики и ложный успех при ошибке возврата ссылок. Проверено 32 сквозных сценария на моделях, в том числе одна публикация Copy + Fill, ошибки данных по отдельности и завершение после отзыва. BCS0 host, full host, CP35 и route дали rc=0.

**Физический статус без изменений.** Последний запуск #92 закончился SMAP PANIC. Ближайшая непроверенная граница — нативная компоновка и фактическая регистрация сервиса при загрузке точного ядра. Сохранены ограничения по платформе, памяти, прошивке, VT-d и допуску. Новые испытания требуют отдельного решения Project Owner после ревью.

---

## 2026-12-26 · RUN002 / CP37-D · TL01 TEAM + A1 · интеграция на Linux

**Последний физический результат #92 остаётся SMAP PANIC.** Локальный родитель ed4e6b4 и штатные пути RC2 сохранены. Трансформация восьми файлов RenkuOS для кандидата вводит управление GOP до VM, проверку истории выдач и подтверждение экрана под той же арендой после проверки TES=0. Стенд с подготовленной панелью и программным устройством дошёл до раздельной проверки результатов и повёрнутого пользовательского вывода. Данные этого стенда относятся только к Linux.

Остаются проверка поздних ошибок освобождения, итоговый replay, независимое решение TL. Нативная линковка, реальные PTE, SMP/WC, доступность принятых диапазонов, аппаратный возврат VT-d, подтверждение BCS0 и изображения не проверены. M2–M7 отражены в [плане](experiments/run002/evidence/FULL-DRIVER-DELIVERY-ROADMAP.md). Разрешений на дальнейшие этапы нет.

---

## 2026-12-26 · RUN002 / CP37-D · локальный кандидат после #92

**Последний физический результат — #92 SMAP PANIC. BCS0 Copy + Fill на N150 не квалифицированы.** На основе `9d918c8958950957d04bda238fe0ca122ef23ce5` подготовлен локальный патч и стенды. Независимую приёмку проводит Technical Team Lead. Изменений в удалённой ветке от исполнителя нет.

Устранён воспроизводимый дефект флагов исходной области. Проверены отдельный RW-клон, сохранность кадра между окнами park, возвращение владения, V4 и остановка при неопределённости. Рабочий RC2 и поворот 1200×1920 → 1920×1200 сохранены в исходниках. У закреплённой ОС есть пишущая консоль GOP. Без доказанного исключения записи аппаратный путь остаётся закрытым.

Ближайшая цель M1 остаётся прежней. Затем нужны видимая 2D-композиция, 3D с Mesa Iris, декодирование и вывод H.264, HEVC, VP9, AV1. Эта точка не меняет готовность этих направлений. [Проверки, ограничения и восстановление](experiments/run002/evidence/CP37D-SMAP-HOST-2026-12-26.md).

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

# RenkuOS · Chuwi MiniBook X N150 · состояние проекта

## CP37-D Run #32 — старт расследования predecessor-root ownership · 23.12.2026

**Run #31 physical Live result: BLOCKED before DMA transition. Run #32 investigation IN_PROGRESS. No new physical boot authorized.**

- Owner evidence confirms device/PCI reserve/display attach/exercise entry succeeded; `CandidateBootExercise` returned `B_NOT_ALLOWED` (`-2147483633`) at first failure `PRIOR_ROOT_NOT_IN_RESERVED_INVENTORY`, stage `prior_efi_inventory`.
- Run #31 report: EFI inventory valid (11 records / 3,088 bytes) but `authority=none`; `cleanup_status=0`; `dma_transition=NOT_STARTED`; `gpu_submission=NONE`; `verification=NONE`. This is a pre-submit admission block, not a failed GPU job. `blocker_code=6` remains a separate unknown.
- Run #32 started at remote HEAD `61f60b244949daee047def0ade331d5734a5190e`; source implementation checkpoint remains `246d6e1f61703b5b5becda35f3c9fd2f8653a707`; pinned RenkuOS `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Current source audit lead: EFI collector selects only non-runtime Reserved/NVS; coverage checks descriptor classification; page preflight reads `vm_lookup_page()/PAGE_STATE_UNUSED`. Actual RTADDR descriptor type and allocator exclusivity are NOT YET PROVEN.
- No implementation changes, host tests, Run #32 build or ISO yet. Full source/EFI/VM audit and cross-platform research are in progress.
- Live journal: [CP37D-RUN32-LIVE-JOURNAL.md](experiments/run002/evidence/CP37D-RUN32-LIVE-JOURNAL.md) · Root ownership audit: [CP37D-RUN32-ROOT-OWNERSHIP-AUDIT.md](experiments/run002/evidence/CP37D-RUN32-ROOT-OWNERSHIP-AUDIT.md).

---

## АКТУАЛЬНОЕ СОСТОЯНИЕ — CP37-D Run #31 · 23.12.2026

**Source integration PASS · full-checkout host qualification PASS · offline BCS0 pipeline PASS · ISO OFFLINE-QUALIFIED / NOT BOOTED.**

- Последний source/code commit: `246d6e1f61703b5b5becda35f3c9fd2f8653a707` (parent `fc3b40f0f700c048a6ca8c551881e159ddba5472`). После него выполнены только документационные commits; source code checkpoint не менялся.
- Production branch: `fix/intel-extreme-n150`; RenkuOS pin: `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`.
- Run #31 Actions `51342645595`: все offline stages 0–6 PASS. ISO `RenkuOS-N150-BCS0-Live.iso`, 323813376 bytes, SHA-256 `df96a74b34e2a9f1133708a011e953af3a55782ca9ccdcca22f4f9dfa6c6fb94`.
- Full-checkout host suite: exit 0; 27 route fixtures; 14 incomplete/contradictory idle reports rejected; explicit `hardware=NOT_TESTED`.
- HPKG/RC2/native output/EFI/ESP/manifest: PASS. ESP logs retain two initial `fssh_open` errors for `BOOTX64.EFI`; fallback creation/copy and byte comparison with compiled loader passed.
- ISO boot, QEMU/OVMF and physical GPU are NOT RUN. Hardware acceptance is NOT CLAIMED. One physical attempt on CHUWI MiniBook X N150 / 8086:46D4 is already authorized in handoff order §10. Use the exact ISO hash and `experiments/run002/evidence/CP37D-RUN31-HARDWARE-CHECKLIST-RU.md`; no repeat after failure/hang without fresh explicit authorization.
- `blocker_code=6` and the historical Run #30 cause remain UNKNOWN. No BCS0 physical execution/retirement/data verification/restore is claimed. 2D/3D, Mesa/Iris/OpenGL, GPU compositor/rotation and hardware video decode remain NOT QUALIFIED.

[Run #31 offline evidence](experiments/run002/evidence/CP37D-RUN31-OFFLINE.md) · [Одноразовый аппаратный чек-лист](experiments/run002/evidence/CP37D-RUN31-HARDWARE-CHECKLIST-RU.md) · [RUN-LOG](RUN-LOG.md)

---

## CP37-D Run #19 · 23.12.2026 · RUN002 OPEN

**Физическая загрузка закончилась Double Fault. Приёмка провалена. BCS0 UNKNOWN. Установка HOLD.**

[Свидетельство владельца и разбор ELF](experiments/run002/evidence/CP37D-RUN19-OWNER.md) · [Журнал](RUN-LOG.md)

В обоих вариантах диагностического модуля исключён локальный CopyJob. На Linux x86_64 с заглушками расход стека probe по GCC снизился с 18368 до 2720 байт. Штатный набор хост-проверок прошёл. В нативном ядре изменение ещё не проверено. Далее нужны проверка нового ELF и обоих диагностических открытий в гостевой системе, включая итоговый отчёт. Повтор Run #19 и R17 не запрашивать. Нового разрешения на физическую загрузку нет.

## Предыдущие записи до получения данных Run #19


**RUN002 OPEN · CP37-D OFFLINE PIPELINE AUTHORIZED · RUN #17 STAGE 1 FAILED ON NEW CONTRACT ASSERTION · ABSOLUTE ATTRIBUTE-PATH FIX NOT YET EXECUTED · R17 hardware acceptance remains FAILED · 23.12.2026**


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

- Repository/branch: `Cadiocto/Haiku-GPU` / `fix/intel-extreme-n150`. During this audit the independently checked branch moved from `eb93d9a887da1dc015416661ec90be956dca2c5c` to source checkpoint [`55d88ab75c4ad4a69153d2ba7fb308581c022166`](https://github.com/Cadiocto/Haiku-GPU/commit/55d88ab75c4ad4a69153d2ba7fb308581c022166); the latter is a remote commit whose parent is `eb93d9a887da1dc015416661ec90be956dca2c5c`. This session did not create that source commit; it was already present when the ref was re-read.
- CP37-D ancestry: Patch 01 [`18b66c6c6497db2687976939520df3db5e6a8f83`](https://github.com/Cadiocto/Haiku-GPU/commit/18b66c6c6497db2687976939520df3db5e6a8f83) and Patch 02 [`eb93d9a887da1dc015416661ec90be956dca2c5c`](https://github.com/Cadiocto/Haiku-GPU/commit/eb93d9a887da1dc015416661ec90be956dca2c5c) are already in the branch history. Neither was reapplied.
- Patch 03 source integration is present at `55d88ab75c4ad4a69153d2ba7fb308581c022166`: separate read-only platform-report v3 module/ioctl, v3 snapshot validation, CLI reporting for unrepresentable v2 cleanup status, exact signed native status handling, immutable first-failure and retained-owner lifecycle guard. Regression source files and host-runner wiring are present but NOT RUN.
- ABI invariants: v1 remains 64 bytes and unchanged; v2 remains 112 bytes and unchanged; v3 is a separate 128-byte diagnostic extension with `cleanupReported` and reserved-field validation. Existing v1/v2 ioctl identifiers are retained; v3 uses `RENKU_N150_READ_PLATFORM_V3`.
- `INT32_MIN` is accepted as a genuine nonzero first-failure native status. A real cleanup `INT32_MIN` is distinguished from “not reported” only by v3 presence; the v2 diagnostic path fails closed with `B_BAD_DATA` when it cannot represent that distinction.
- Quarantine lifecycle: if platform custody is retained while local owner close returns `B_OK`, the effective teardown remains `B_BUSY`; owner/provider handles stay held and module uninitialization remains blocked. The candidate attempt remains one-shot; no retry or extra submission is introduced.
- Source-level review covered the v3 ABI/validation, provider callback bookkeeping, report module and CLI path, candidate close/unload path, the cleanup/translated-DMA release path, lifecycle/report fixtures, and the changed BCS0 staging/verifier sources. This is a source review only, not executable qualification.
- Pinned RenkuOS source remains `1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d`. BCS0 remains restricted to the exact 8086:46D4 / subsystem 1E50:8039 / revision 0 path; stock RC2, installed RenkuOS, firmware and display rotation are not to be changed.
- Run #9 (`51065313718`, SHA `a1c5716b803c60d4aa40680105672a83dd61e243`) passed Host, CP35, BCS0 staging, native RenkuOS Jam build/minimum-anyboot and native output/RC2 qualification. Stage 6 failed only at EFI loader inventory: native `BOOTX64.EFI` was incorrectly searched for; the native output is `objects/haiku/x86_64/release/system/boot/efi/haiku_loader.efi`. HPKG and ESP validators were not invoked. The Run #9 ISO was copied and size/hash recorded in disposable output, but not released or booted. The follow-up changes native-loader discovery/argument, tests independent `check-esp.sh` byte comparison, preserves fail-fast HPKG/ESP calls and resolves case-insensitive duplicate build logs. Run #9 remains Stage 6 FAIL until a new full sequential run passes.
- Historical Run #35 (50875380114) and Run #34 (50870738703) remain failures of their respective earlier source revisions; they are not results for `55d88ab75c4ad4a69153d2ba7fb308581c022166`.
- **Hardware status:** R17 remains FAILED. No BCS0 hardware attempt was authorized or performed; do not repeat R17. Any future physical attempt requires separate Project Owner approval of the exact ISO filename and SHA-256, with one attempt only.


## РЕШЕНИЕ

**NOT READY.** Source work is published; qualification evidence is absent. Do not install or boot the candidate. Keep `main`, RC2 binaries, firmware and installed RenkuOS untouched.

## Следующий этап — CP37-D offline pipeline authorized

The Project Owner authorized sequential offline qualification through an unbooted BCS0-only Live ISO. The dedicated workflow `.github/workflows/n150-offline-pipeline.yml` runs on pushes only to `fix/intel-extreme-n150` and contains one serial job: host C++/Python/UBSan tests → CP35 replay → disposable pinned-source BCS0 staging → exact native Jam targets and minimum-anyboot → native ELF/RC2 checks → static HPKG and EFI/ESP verification → ISO hash and artifact publication.

The legacy `n150.yml` push trigger is disabled (manual-only) so a CP37-D push cannot launch the former CP37-C build concurrently. `n150-live.yml` remains manual-only and is not dispatched. The offline workflow contains no QEMU/OVMF installation, guest boot, CandidateBootExercise invocation, GPU submission or physical action.

First run status at this document revision: **PENDING**. Each stage must stop the sequence on failure and preserve logs/exit status. An ISO generated by this pipeline remains unbooted and is only eligible for a separate hardware review. R17 remains **FAILED — DO NOT REPEAT**. Physical execution still requires a separate Project Owner authorization naming the exact ISO filename and SHA-256.
## Архив предыдущих состояний

# RenkuOS • Intel Extreme N150 • RC2

## DONE
Ветка fix/intel-extreme-n150. Исходная ревизия RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d.
В импорте 6e946720541c76fcbe74d6b9ceba782ad34d7323 проверены все 41 Git blob по UPSTREAM.txt.
Устройство 8086:46d4 с подсистемой 1e50:8039 получает отдельный режим при открытии драйвера.
До инициализации GART проверяются параметры загрузчика, область консоли, границы BAR2 и активная первичная плоскость Intel.
Модуль отображает только размер кадра, сохраняет аппаратные настройки и предоставляет собственный accelerant с одним B_RGB32 режимом.
Остальные платы используют исходный путь. Никакой записи в регистры дисплея из нового пути нет.

## IN PROGRESS
RUN002 открыт: добавлены нативное владение и связка BCS, но физическая отправка закрыта. В точном Live v5 QEMU подтвердил нативный pin/изоляцию буферов и программные GL/Media Kit; три бинарника RC2 совпадают. См. [RUN-STATE.md](RUN-STATE.md) и [квалификацию](experiments/run002/QUALIFICATION.md). На установленной RenkuOS владелец подтвердил первичный вывод RC2 и ручной поворот 90°. Это не проверка ускорения, повторных холодных стартов, ввода, сна или отката.

Checkpoint 24: BCS0 может проверять две независимые внеэкранные операции одним cold-контекстом и одной отправкой. Linux-проверки и нативная линковка пройдены, запуск 46D4 остаётся BLOCKED. Подготовлен конструктор отсоединённых таблиц VT-d; установки домена нет. См. [границу владения](experiments/run002/kernel/VTD-TAKEOVER.md).

Checkpoint 25: нативное закрепление отделённого legacy VT-d root/context/SLPT и проверка шага плюс смещений NV12/P010. MediaPlayer собран с повторной проверкой срока показа после ожидания и копирования, и освобождением буферов при отключении. Это не включает аппаратное декодирование.

Checkpoint 26: парный BCS0 больше не зависит от прямой адресации DMA. Нативный отдельный VT-d путь собран; тот же код переключил домен, выполнил DMA PA≠IOVA и вернул старый корень в QEMU/EDU. Физический допуск закрыт отсутствующим контрактом передачи владения Chuwi.

Checkpoint 27: источник BCS0 защищён от записи в отдельном домене, прежний корень VT-d исключён из новой памяти. Добавлено нативное чтение fuse-топологии RCS/VCS/VECS под владением GT. Наличие движков не включает Iris или iHD.

Checkpoint 28: EFI и ядро RenkuOS передают резервы успешной карты загрузки, подтверждено в госте OVMF. Нативный translated acquire сверяет живой DMAR, scanout и прежнее дерево VT-d. Передача полномочий и первая команда на физическом Chuwi остаются BLOCKED.

Checkpoint 29: проверяется весь резерв по VM; отзыв CPU BO после read-only клона исправлен и прошёл в QEMU. Нативный EFI и программные тесты не открывают аппаратный допуск.

Checkpoint 30: проверки состояния VT-d между командами и старых таблиц до/после активации; временный режим BCS0 теперь меняется после seal и возвращается до TES. 121 тест переключения, 17 сквозных модельных сценариев и QEMU EDU пройдены. Физический Chuwi остаётся BLOCKED.

Checkpoint 31: собран и проверен фактический состав отдельного кандидата. Исправлен путь загрузки подмодулей, OVMF отчёт NOT_RUN на чужом GPU, нулевая отправка. Chuwi остаётся BLOCKED до независимого firmware/GT handoff.

## DEFECTS
На штатном Live при нуле портов возможна замена поверхности на 1024x768 без перенастройки физического дисплея.
Старый журнал не позволяет установить состояние плоскости в момент сбоя. Автоматический fallback не проверен.

## HYPOTHESES
Панель уже настроена прошивкой. Предполагаются линейный 1200x1920 XRGB8888 и один активный primary plane.
60 Гц используются только как метаданные. Состояние отдельных GGTT PTE, DSI и действительная частота не измерены.

## TEST RESULTS
Linux PASS для tests/layout.cpp и python3 tests/hooks.py с подменой вызовов ОС, включая 1000 повторов установки режима.
Проверены отказ при повторной установке и отказ удаления изменённого модуля на макете тома Linux.
Физический вывод и ручная ротация RC2 — PASS в первоначальном тесте владельца по отчёту от 19.12.2026; ввод, восстановление и повторные циклы — NOT TESTED.

## NEXT STEPS
Сохранить проверенный intel_extreme_n150.accelerant; дальнейшие аппаратные испытания проводить на отдельно загружаемом кандидате, а не изменением рабочей установки.
Проверить журнал N150 при отказе. Динамическая DSI-инициализация, энергосбережение и GPU-ускорение остаются открытыми задачами.

## RECOVERY
Отключить тестовый носитель. Для удаления загрузиться с исходного носителя и запустить rollback из той же версии архива.

## BUILD STATUS
RenkuOS x86_64 driver build PASS. Baseline 50499808549, prototype 50500093195, RC2 50500405889.
Build SHA 7f37a995857d97157937f076dc76c5148ee702ea
[Actions](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50500405889)
[RC2](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50500405889/artifacts/17314902419)
ZIP sha256:e0d90a8efe94fbb769a9ee8c7dbd7a082deaa0e7898f89cd84cc72b86ac0bc05. Проверены SHA-256 архива и 10/10 записей.
В комплекте три ELF64 и тестовые скрипты. Драйвер собран отдельно. Статус Live ISO ниже.

## Live ISO • RC2 • 19.12.2026
Первые две попытки 50501085238 и 50502572668 остановились после сборки на правах доступа при проверке и копировании. Исправлен экспорт одного файла ISO.
[Run 50503716690](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50503716690) SUCCESS, job 155832462842, commit f268c82c25471c4937182ab6b0f7e83127d5db3f.
[RenkuOS-N150-RC2-Live.zip](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50503716690/artifacts/17315839270) • sha256:27fc7370a591e6cc065b316c6aea9e92de59da6b632bccc0988ffca8553faf84
RenkuOS-N150-RC2-x86_64-anyboot.iso • 690814976 bytes • SHA256 fa85b05ba7d77ccfc98af3b15b7234766115f0c69654e346a1d6c597192a850b
Контрольные суммы ZIP и ISO сверены после скачивания. Из BFS и HPKG прочитаны файлы внутри образа, проверена ссылка dev/graphics/intel_extreme.
- intel_extreme SHA256 4fbeb22eb915e263711c11ac7942e1b7b370df7025e0827453f6738fcae4aa61
- intel_extreme_n150.accelerant SHA256 6f279a1acce635da39331988c823aee0a705e9792f02d3ee63207db784820ef4

Совпадение RC2 подтверждено. QEMU pc TCG с CD, баннер ядра через 5 секунд, 60 секунд без наблюдаемых маркеров сбоя. Сам прогон QEMU не проверял UEFI USB или физическую панель. Отдельная более поздняя проверка владельцем подтвердила первичный вывод и ручной поворот RC2.
Для Live достаточно записать ISO как образ на отдельную флешку. Скрипт установки не нужен. При проблемах извлечь USB и загрузиться в прежнюю ОС.

## RUN002 · кандидат с раздельной загрузкой
- **DONE / BUILD STATUS:** добавлены реальная блокировка конфигурации/D0 в кандидатном PCI bus manager, взаимно исключающий выбор Intel-драйвера для Live, нативная связка HWSP/CSB с BCS0/GGTT и WB cache. Исходники RC2 и оригинальные релизные бинарники не изменены. Хеши отдельных нативных сборок: `experiments/run002/evidence/CANDIDATE-NATIVE-BUILD.txt`.
- **TEST RESULTS:** локальный Linux UBSan, media negotiation и переключение манифеста PASS. На физическом N150 ускорение ещё не проверено. Более ранний QEMU v5 относится только к сохранённому v5.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** общий PCI fence не гарантирует неизменность VT-d или ACPI; физическая защита scanout и контекст 46D4 требуют квалификации. RCS/Iris, desktop GPU и аппаратное декодирование не готовы.
- **NEXT STEPS / RECOVERY:** связать реальный MCFG/ECAM, GPU/DMA и ACPI с защищённой плоскостью и завершением BCS0; не ставить кандидат в рабочую RenkuOS. При дальнейших Live испытаниях обычный RC2 остаётся путём отката.

## RUN002 · сегмент PCI, защищённый scanout и контекст RCS
- **DONE / BUILD STATUS / TEST RESULTS:** локально слинкованы кандидатные ACPI MCFG/DMAR, PCI ECAM/D0, native scanout lease, BCS session и отдельный RCS context. Host UBSan и нативная сборка не считаются аппаратным приёмочным тестом; хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R2.txt`.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** расхождение PCI/ECAM, stolen, PTE или VT-d должно блокировать использование DMA. Независимая аппаратная аренда VT-d/ACPI и квалификация движков 46D4 ещё отсутствуют. Нет нового аппаратного запуска, Mesa Iris, GPU-композиции или VAAPI decode.
- **NEXT STEPS / RECOVERY:** завершить native firmware/engine ownership под отдельной загрузкой, затем один содержательный Live для проверки ускорения. Оригинальный RC2 и сохранённый ISO не тронуты.

## RUN002 · kernel owner, GGTT, solid BLT и многотабличная VM
- **DONE / BUILD STATUS / TEST RESULTS:** общая кандидатная связка владельца, проверка GGTT из реального MMIO интерфейса, отдельный 32-bit BCS color packet, native pinned render VM и ускоренный CPU staging поворота. Локальный Jam/UBSan PASS, SHA в `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R3.txt`. Это отдельные нативные компиляции; не новый ISO или физический запуск.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** без подтверждённых в первой квалификации VT-d/GT/engine полномочий работа с железом остаётся закрытой; нет рабочего Iris, GPU композиции или аппаратного video backend.
- **NEXT STEPS / RECOVERY:** продолжить реальный VT-d/ACPI и cold/retire owner до допуска BCS; собрать только содержательный Live с защищённым запуском. Рабочий RC2 и последний верифицированный Live v5 неизменны.

## RUN002 · ACPICA fence и жизненный цикл кандидатной проверки
- **DONE / BUILD STATUS / TEST RESULTS:** локально слинкованы реальный RenkuOS AML/PM fence, слой VT-d, cold BCS и автоматический copy/fill запуск в отдельном Intel Extreme при наличии квалифицированного kernel profile. Linux UBSan прошёл; контрольные суммы `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R4.txt`.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** никакой допустимый профиль firmware и состояния 46D4 не включён, следовательно ускорение ещё не включено. Аппаратные 2D/3D, композиция и video не подтверждены.
- **NEXT STEPS / RECOVERY:** проверить настоящего владельца firmware/GT, затем единый содержательный Live с аппаратной проверкой. Не изменять RC2 и не требовать повтор v3.

## RUN002 · native VA/FFmpeg и живой PAT/MOCS допуск
- **DONE / BUILD STATUS / TEST RESULTS:** локально слинкованы проверяемый BCS cache guard, CPU BO mapping, libva 2.22.0 и экспериментальные libavutil/libavcodec с native VA веткой четырёх кодеков. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R5.txt`. Это отдельные сборки, не физический запуск или новый ISO.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** запуск BCS остаётся закрыт без профиля физического 46D4. Media и Iris ждут реальный render/exec/fence KMD и перенос iHD; наличие ELF/VAAPI не является аппаратным pass.
- **NEXT STEPS / RECOVERY:** встроить проверяемый аппаратный provider в отдельный Live, только после этого давать владельцу носитель. Оригинальный RC2 без изменений.

## RUN002 · квалификация аппаратного профиля и ABI приёмки
- **DONE / BUILD STATUS / TEST RESULTS:** модуль профиля 46D4, независимые аппаратные условия retirement и явный v2 ledger местно слинкованы и проверены Linux UBSan. Хеши `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R6.txt`.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** без нижнего платформенного контракта считаем запуск блокированным, а не успешным; физического PASS нет. Условия и источники `experiments/run002/kernel/ADMISSION-46D4.md`.
- **NEXT STEPS / RECOVERY:** построить реальный firmware/VT-d owner; один полезный кандидат Live после безопасного выпуска. Оригинальный RC2 не меняется.

## RUN002 · GmmLib, композиционные BLT и защищённая RCS память
- **DONE / BUILD STATUS / TEST RESULTS:** локально слинкованы RenkuOS GmmLib 22.5.5, ledger и нативные 2D/RCS компоненты. Linux layout/UBSan PASS, нативные SHA `experiments/run002/evidence/CANDIDATE-NATIVE-OWNER-R7.txt`. Физического pass нет.
- **IN PROGRESS / DEFECTS / HYPOTHESES:** настоящий VT-d/firmware authority остаётся обязательным для BCS; Iris/композиция/iHD и hardware decode не включены. Назначение upstream PCI 46D4 известно, но Linux DRM нельзя выдавать за RenkuOS transport.
- **NEXT STEPS / RECOVERY:** закончить нижний platform provider и один квалифицирующий Live, не присылать повторный снимок v3/v5. Исходные RC2 бинарники вне этого контура.

## RUN002 · глубина обхода VT-d
- **DONE / TEST RESULTS**. Патч Team Lead поверх 8e0c0fd интегрирован. Оба формата проходят Linux и QEMU/EDU при сохранении предела 39 бит. Нативная сборка начата в отдельной копии RenkuOS.
- **IN PROGRESS / NEXT STEPS**. Подключить платформенный модуль, остановку двигателей команд и автоматический отчёт к единственному Live-драйверу. Физических результатов нет. RC2 не меняется.

## R17 · Архитектурный пересмотр холодного Live
- Рабочая ветка продолжена с R16, а не с 8e0c0fd. Патч AW уже в a964e80; исходный архив и сравнение повторно проверены. Модуль платформы v2 не заменён макетом.
- Нативный BCS0 больше не требует размещения UC именно в PAT3. Частный PPGTT берёт стабильный UC из действующих слотов 1–3. GGTT PAT0 и MOCS3, защита памяти, порядок обратного перехода и исходный RC2 сохранены.
- [Разбор i915 и VT-d](experiments/run002/kernel/VTD-TAKEOVER.md#r17--какие-ограничения-не-относятся-к-требованиям-i915): стабильный домен ядра на весь срок владения IGD вместо переключения RTADDR для каждого задания. Холодный Live не получает полномочий на смену чужого активного домена.
- Проверка отчёта требует согласованной пары BCS, восстановления VT-d, подтверждённого экрана и формата таблиц. На физическом N150: BCS0 NOT_RUN; RCS/Iris, GPU-композиция, iHD и приложения на аппаратном пути NOT TESTED. Программные GL и декодирование не засчитываются.
- Финальный образ проверен с USB-загрузкой в QEMU: [контрольные суммы и состав](experiments/run002/evidence/R17-BUILD.txt). [Инструкция R17](experiments/run002/boot/R17-LIVE-RU.md) нужна только для первой физической проверки BCS0, не для установки.

## CP36 implementation WIP · 21.12.2026

Рабочая ветка `fix/intel-extreme-n150`, база CP35 `6ad37a384037100e5f5d0fbecedf7a82af5bf10c`.  
Публикация WIP: `4b4d132c6c508afc16782d64dc761aaacf1f8230` (parent `ce472c1421f84c51572f0f53ff7bbd4de0068bb4`). Добавлены typed VT-d predecessor failure reasons, immutable first-failure latch, отдельные cleanup/DMA/GPU state, v2 reporting ABI (112 bytes; v1 prefix 64 bytes), regression fixtures и ledger validator. Host suite для этого commit ещё не запущена; native build NOT_RUN.

Автоматический push-trigger Live ISO/QEMU выключен отдельным commit `ce472c1421f84c51572f0f53ff7bbd4de0068bb4`; Live workflow оставлен только для явного `workflow_dispatch`.

CP35 replay: исходный лог завершился FileNotFoundError до baseline. Manifest фактически расположен в `reference-kit/evidence/`, review patches и expected outputs — в `reference-kit/review/`. Исправлен путь в replay harness; extracted-kit `--check-paths` подтвердил 221 manifest entries и пять review assets. Полный baseline replay NOT_RUN: текущая среда не имеет локального Git object database/clean 221-file export. Ошибку пути не выдавать за baseline failure.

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


## CP36 execution checkpoint — run 18 failure and predecessor fixture correction

- Branch `fix/intel-extreme-n150`; run [50735117146](https://github.com/Cadiocto/Haiku-GPU/actions/runs/50735117146), source `bcbdf77a067b88e518e75250ac0898edf9b77d1e`, failed in the host qualification step (exit 134).
- The zero-root negative case now passes the parser's `InvalidInput` precondition: the test passes root address 0. The independent 38-bit host-address-width rejection remains unchanged.
- The next negative case exposed a second malformed fixture. `(base+1)|1` is a root-table entry with the present bit set; the parser masks the low attribute bits and resolves it back to the already-read root page. That is a cycle/alias condition, not an invalid page address.
- Correction: the `InvalidPage` fixture now passes a raw, non-page-aligned root address `base+1`, which is rejected by the parser's page validation before the reader is called. Production parser code and fail-closed checks are unchanged.
- Run 18 had passed the earlier host suites and provider fixtures before the predecessor suite reached this assertion. CP35 replay and native RUN002 build were skipped because the complete host script did not exit 0.
- The initial zero-root fix is committed as `bcbdf77a067b88e518e75250ac0898edf9b77d1e` (parent `ac3748c6f7f0a1329215fb4f2ff15a27d0c6b01f)); this correction and the run-18 evidence are being committed separately. No Live/QEMU/physical test was run. Historical R17 remains FAILED.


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


## Актуальная CP36 qualification reference — Run #24 · 21.12.2026

Последняя и авторитетная build/host/replay/artifact qualification: GitHub Actions Run #24 (ID 50750119798), built source SHA `cfa9d6262ca5071b6479d209fc1af61c6925da2e`, artifact `renku-n150-24` (ID 17415249807). Host qualification exit 0, CP35 replay PASS, native build PASS, 8/8 ELF64 x86-64, artifact SHA256 и внутренние 69/69 checksum подтверждены. Run #23 (SHA `576ef2a35ce68816ff070a0e1133ae05247698a8`) остаётся первой успешной полной нативной сборкой и сохранён как историческая запись. Run #24 повторил полную квалификацию на финальном SHA; подробности и восемь хешей — [Run #24 evidence](experiments/run002/evidence/CP36-NATIVE-RUN24.md).

**Текущая граница:** CP36 build/host/replay/artifact qualification ACCEPTED; RUN002 hardware qualification OPEN; R17 hardware acceptance FAILED. Старые утверждения о неинтегрированных TL-020/TL-022 отражают статус соответствующего исторического этапа и не являются текущим состоянием. TL-020 прошёл host qualification; TL-022 прошёл host fixtures и native compilation, но physical runtime diagnostics ещё не проверены. Не повторять R17. Никаких Live/QEMU/physical/install действий в CP36 не выполнялось.


## CP37-D / 22.12.2026 · Patch 01 source integration checkpoint

Patch 01 is the current integrated source block on top of `a6153d7e043641256c994bb825f0cc86fbd898d2`. Patch 02 (probe/regression tests) and Patch 03 (diagnostic ABI v3/CLI) remain pending until their own ordered commits. The staging correction preserves the accepted `environ` import and pinned revision fallback and writes the image-stage marker once only after the staging mutations have passed input checks. Static syntax checks were performed on the prepared overlay only; source staging was not run. No host tests/build/replay/Actions/QEMU/hardware actions were performed. Do not treat archive specialist PASS logs as current branch qualification.


## CP37-D / 22.12.2026 · Patch 02 integrated / qualification NOT RUN

Patch 01 staging/workflow/package sources and Patch 02 probe/report regression sources are now integrated. Patch 03 diagnostic ABI v3/CLI remains pending. Patch 02 tightens the guest negative-control transcript to the exact no-authority NOT_RUN state and adds missing-v1-version plus malformed transcript regressions. All new C++/Python tests remain NOT RUN; do not infer integrated PASS from independent specialist archive evidence.


## CP37-D workflow publication correction · 22.12.2026

An intermediate commit (`5bb637742ac6c0b3ff5322e7b5c75de306ad0130`) published the new host regression and journal updates but accidentally retained the previous offline workflow blob. Remote verification caught this immediately. Run #10 (`51070783764`) was triggered on that intermediate commit and therefore does not contain the loader fix. The separate workflow correction replaces the native `BOOTX64.EFI` search with exact native `haiku_loader.efi` discovery and distinct full/inner diagnostic log names. The next corrected Actions run, not Run #10, is the Stage 6 retest.


## CP37-D Run #11 follow-up · 22.12.2026

Run #11 passed Host/CP35/staging/native build/output+RC2. Stage 6 discovered the native `haiku_loader.efi` (SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`) and generated/copied `RenkuOS-N150-BCS0-Live.iso` (`323813376` bytes; SHA-256 `e7bd6a61771d4fae30e3aa60cd1f2bf176ff3ffc610d45a3715520d6ac5dd95e`). It stopped before HPKG/ESP verification because `bfs_shell` lacked runtime access to `libroot_build.so` under `generated.x86_64/objects/linux/lib`. This is a Stage 6 tool environment issue, not native driver compilation. Workflow now exports the generated build-tools library path, preflights the file, and fixes the ESP command redirection. The ISO is not qualified or released and remains unbooted. R17 remains FAILED.

## CP37-D Run #12 follow-up · 22.12.2026

Run #12 passed Host/CP35/staging/native Jam/output+RC2. Stage 6 launched bfs_shell successfully, mounted BFS, found the package, then hit a host file create failure when writing `haiku.hpkg` via HostFSDomain `fssh_creat(O_CREAT)`. Pinned `command_cp.cpp` provides a normal existing-file route: when source and target are regular files, it opens the target with `O_RDWR|O_TRUNC` and copies bytes. The extraction helper now creates the empty output with host Bash first, then uses the unchanged BFS-shell copy into the existing file and checks that it is nonempty. HPKG and ESP verifiers did not run in Run #12. ISO `RenkuOS-N150-BCS0-Live.iso`: 323813376 bytes, SHA-256 `b031357a614a2235c4d22df39d595dabf492b98b6291796306b89ceccf7f4685`; loader SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`. Not qualified, not released, unbooted. R17 remains FAILED.
## CP37-D Run #13 — Stage 6 host-domain failure · 22.12.2026

Run #13 passed Host, CP35, source staging, native Jam/minimum-anyboot and native output/RC2, then failed at host-side package extraction in Stage 6. The prior `: > "$out/haiku.hpkg"` pre-create workaround is present in the tested commit, but `bfs_shell cp` still returned `Failed to create ... No such file or directory`. This disproves the assumption that Bash precreation alone makes the target usable through the fs_shell HostFSDomain. The exact failing internal subcall is not surfaced by current diagnostics.

Next source-only candidate performs `cd :$out` inside the same `bfs_shell` process and copies to relative target `:haiku.hpkg`; it retains pre-create and nonempty checks. This candidate is not yet runtime-qualified. Run #13 ISO `RenkuOS-N150-BCS0-Live.iso`: 323813376 bytes, SHA-256 `4197069481b17df7e263d835c3934a960c0478914c37d1ad3313607e3b8e069e`. Native loader SHA-256 `ffa2aee0a81c9cf9599b57baf9dcfcbf961f6d0c509ebe07bedeb3ed2ee587bd`. Neither HPKG nor EFI/ESP validation ran; no ISO artifact upload, QEMU/OVMF or physical boot occurred. R17 remains FAILED.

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



## RUN #85–#87 — Gen12 cache-policy repair and VT-d park-test correction · 2026-12-25

Current branch checkpoint: aa18dda0dae8e80d64f9237e5a61e106eafa20ee (parent d54bb2bd286db9fa3be76112d38f8d82aa2698fd). Run #87 Actions 51675314702 is in progress from this exact SHA. Stage0 repository integrity passed; pinned RenkuOS checkout is in progress; Stage1–6 have not yet produced results.

Run #84 Owner hardware evidence remains BLOCKED before DMA/submission:
MEMORY_POLICY_REJECTED / acquire_policy / -2147483633 / cleanup=0 / DMA=NOT_STARTED / GPU_SUBMISSION=NONE / verification=NONE / outcome=BLOCKED.
The two MOCS3 samples are stable at 0x31; PAT0–3 are all 0x03; L3CC pair is 0x00170013. The Owner photo report also records successful BAR mappings, owner-held status and stable samples. These observations do not prove the register instance or its initialization state.

Run #85 implementation commit 24dbddfd67d8839c7ed8b04e561b140c3e7736c0 added a Gen12 table initialization lifecycle for 64 global MOCS entries, 8 GPU PAT entries and 32 L3CC pair registers; owner-gated all-engine quiesce; full snapshot/write/readback/restore; V4 evidence flags; PAT3 UC selection; and corrected VT-d park/unpark lifecycle. It changed 12 source/test files. Run #85 / Actions 51674361676 failed Stage1 at compile time only: tests/run002_native_mmio.cpp:181, unused l3Regs under -Werror. Stages2–6 were skipped. Evidence artifact 17803977431, ZIP SHA-256 cbd63365df22d45dcd0f2464f14561ba134d87bf90f803cbd30a23d8ef1bb5d2.

Run #86 test-only follow-up commit d54bb2bd286db9fa3be76112d38f8d82aa2698fd changed two tests: removed the unused pointer, wired the drift fixture to the required quiesce callbacks and added owner-loss-during-table-write quarantine coverage. Run #86 / Actions 51674721371 passed Stage0 and pinned checkout, compiled and passed the cache-policy production mock, native MMIO fixture, DmaSession handoff, and V4 provider tests, then failed in the separate tests/run002-vtd-native/flow.cpp fixture. The test mock's generic create_area() assertion incorrectly required !f.active for the display snapshot buffer used by the second all-engine park, while the new VT-d lifecycle correctly re-parks after the translated root is active and before restoring the predecessor. DMA data and SLPT allocation must still require inactive state. Stages2–6 were skipped. Evidence artifact 17804502348, ZIP SHA-256 5c684c7581f8ceb88ca6dca1304a5fff44cdaf82725da5e36b99b42b08bb4871.

Run #87 source checkpoint aa18dda0dae8e80d64f9237e5a61e106eafa20ee changes only tests/run002-vtd-native/flow.cpp: it tracks the display snapshot area independently, permits that bounded snapshot allocation while the translated root is active, and continues to reject DMA backing/SLPT allocation while active. The release fixture now requires the snapshot area to have been deleted. This is a mock-lifecycle correction, not a driver safety relaxation. No Stage1 result is available yet.

Upstream Gen12 reference: Linux i915 commit a79543c10b2022bbe6bc557a4c2f945f3b959e9e, files gt/intel_mocs.c, gt/intel_gt_regs.h, gt/intel_gtt.c, gt/intel_gtt.h, intel_uncore.c. Gen12 profile used by i915: MOCS3 0x05, PAT [3,1,2,0,3,3,3,3], LNCFCMOCS1 0x00100030; Gen12 PPGTT PAT bits remain at PTE[3], PTE[4], PTE[7]. For ADL-N Gen12 IP below 12.55, 0xB024 is the plain uncore GEN9_LNCFCMOCS(1) register, not XEHP MCR. i915 forcewake ranges identify 0x4000–0x51ff as GT and 0xB000–0xB3ff as render. These upstream semantics are source-qualified, not yet physical N150 qualification.

No new ISO exists. No physical CHUWI test was performed. No GPU submission, retirement or data verification is claimed. RC2, pinned RenkuOS source and workflow definitions are unchanged. The cache-policy and park lifecycle changes remain subject to the full Stage1–6 pipeline and a separate Owner-controlled physical qualification.


## RUN #87–#90 — test-model corrections and native qualification progress · 2026-12-25

Current branch source checkpoint for Run #90: `7705ae5edef52e1c8caeb76910c62c01b8a7d5bd`; Run #90 / Actions `51676769046` is executing this exact SHA. Stage0, pinned RenkuOS checkout/hash, Stage1 host suite, Stage2 CP35 replay and Stage3 source/image staging have passed. Stage4 native Jam/minimum-anyboot is in progress. Stage5–6 have not run yet.

Run #87 / Actions `51675314702`, source `aa18dda0dae8e80d64f9237e5a61e106eafa20ee`: the display snapshot allocator fixture was corrected; provider cases Cold and ChangedPicture passed, but LostPark (case 4) still failed. Artifact `17803563471`, ZIP SHA-256 `073a1424bad321fef6da9cc353dd309fc0e77878f4704ca2cb04d59a6cdbc0ce`.

Run #88 / Actions `51676064838`, source `cf47eaf309f04ba4e8614f66b8596d96c4b53877`: Stage1 compile stopped because `modelPost()` referenced the `Fixture::loseRcsStop` member before the Fixture type was declared. This was a test-model compile error; no Stage2–6. Artifact `17805047415`, ZIP SHA-256 `6f00285df31bfe9c269ff88f60d3b1ed7798eb80b369e776d0af36068bbe4d2b`.

Run #89 / Actions `51676439658`, source `264ff8eedf031e9c8b5334e7d32badb4fe5db253`: Stage1 failed in `tests/run002_bcs0_contract.py:382`, because the static test expected literal `!fCacheParkAttempted` while the production guard is `|| fCacheParkAttempted) return false;`. This is a stale string assertion; no runtime source behavior was changed in this attempt. Artifact `17803764140`, ZIP SHA-256 `774ea317f664766c15e23ab9c36f32645e25b19852b463088ad9c953bc8fe206`.

Run #90 / Actions `51676769046`, source `7705ae5edef52e1c8caeb76910c62c01b8a7d5bd`: the static contract now checks the actual early-return quarantine guard. Stage0 PASS; pinned source verification PASS; Stage1 CP37-D BCS0 host suite PASS; Stage2 CP35 immutable baseline replay PASS; Stage3 BCS0 staging PASS; Stage4 native Jam/minimum-anyboot is still IN_PROGRESS at this checkpoint. No Stage5/6 result, native artifact inventory, HPKG, EFI/ESP or ISO is claimed yet.

The Run84 physical blocker remains: `MEMORY_POLICY_REJECTED/acquire_policy/-2147483633`, cleanup 0, DMA not started, no submission, no verification. The Run85 cache-table implementation has passed its production-path host fixtures in Run86/87 and is now included in the fully passing Stage1 of Run90; physical N150 register semantics and actual BCS0 command execution remain unqualified. No physical CHUWI test has been performed by this executor.
