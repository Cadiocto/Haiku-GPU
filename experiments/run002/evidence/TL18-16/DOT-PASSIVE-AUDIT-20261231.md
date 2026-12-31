# TL18 · 31.12.2026 · пассивный старт: воспроизведение и архитектурный блокер

Вход: `6fd37efd4a01162fc2e6d3bd1f27d03988de9837` (приёмка №148; рабочий publisher идентичен `b76af168`). Это **host-only RAM fixture**, не аппаратный запуск и не изменение production. До независимой приёмки №148 физический HOLD.

## Воспроизведение на действующем коде

```sh
bash tests/run002-panel/check-passive-boot.sh known-limit
```

Сценарий компилирует реальные `DisplayPublisher.inc`, `NativeDisplayOwner.cpp`, `NativeScanout.cpp`, `N150GateCore.h` и преобразованные из закреплённого RC2 device hooks, используя существующий тестовый RAM/PCI стенд `tests/run002-panel/panel.cpp`. Единственное дополнительное замещение — модуль рендер-сервиса: фиксируем `get_module`, `start`, `put_module`, `cloned`, `stop`; `start` всегда отвечает `B_NOT_ALLOWED` до всякой работы сервиса. В стенде нет реального устройства, GPU или DMA; `auto_starts` — число вызовов функции, **не фактические GPU submissions**. Измерить последние на физическом 46D4 ещё предстоит.

- Валидная boot-session, первое открытие (до пользовательского действия): **1 lookup, 1 вызов experimental `start`**. Повторный open, close/free и reopen не повторяют вызов.
- Отсутствующий, короткий и нулевой boot-session: 0 lookup/start.
- После каждого случая проверены clone 1200×1920/stride 4800, отдельный RW clone, CPU поворот пробного тайла, revocation/free и reopen. `post_share_take=REFUSED` и `post_reopen_take=REFUSED` во всех четырёх случаях.
- Положительное ожидание `passive` на неизменённом коде зафиксировало отказ `rc=134` на первом валидном старте. `known-limit rc=0` означает воспроизведённый дефект, **не пассивный PASS**.
- Смежный штатный `bash tests/run002-panel/run.sh` rc=0: panel host PASS, direct/indirect primary-protection mutations отказаны до первого чтения (rc=92).

## Почему нельзя просто перенести start на ярлык

- `DisplayPublisher.inc:141–167`: после attach запускает `desktop->start(sPublisher)` до завершения `device_open` и до клонирования. `NativeRenderService.cpp:startDesktop`: при выполнении существующих проверок далее доходит до offscreen Fill и `present`. Стенд остановлен на границе вызова; по исходникам путь небезопасного автозапуска достижим, но фактические GPU команды или повреждения №148 не наблюдались.
- `NativeDisplayOwner.cpp:cloneReady`: пассивный `gate->share(sArea)` помечает `sShared=true`; writable clone необходим обычному RC2 выводу. Для `screenLocked(N150_SCREEN_TAKE)` требуется отсутствие `sShared`, а `N150GateCore.h:acquire` отклоняет сохранённый `Shared`.
- `N150GateCore.h:share` преднамеренно задаёт `Shared|MayClone` навсегда; удаление mapping сбрасывает только `MayClone|Revoking`, **не Shared**. `attach` обнуляет частный `sShared`, но не снимает kernel gate. Проверены реальные gate состояния после clone и удаления: даже на новом panel open до следующего clone `N150_SCREEN_TAKE` возвращает `N150_GATE_ALIAS`. Следовательно, простой restart app_server или перенос `startDesktop` в существующий user ioctl не обеспечивает безопасного запуска.
- `desktop-verified.patch` добавляет на старте проверку Fill/Copy. Даже если сервис холодный и эта проверка не сможет получить активный frame, для production всё ещё потребуется исключить любые экспериментальные проверки при старте и проводить их только внутри проверенного явного сеанса.

## Отдельное fail-closed предложение (не интегрировать в релиз как активацию)

Вне дерева prepared `DisplayPublisher.passive.inc`, отличается исключительно desktop-session ветвью: обычное attach остаётся, но lookup/start экспериментального рендер-сервиса убран; маркер `desktop_passive`. Non-desktop ветвь не меняется. Никаких изменений gate, DMA, MMIO, проверок cookie/generation/owner или RC2. Повтор:

```sh
bash tests/run002-panel/check-passive-boot.sh passive /path/to/DisplayPublisher.passive.inc
```

Все 4 пассивных проверки rc=0: 0 lookup/start, clone/rotation/reopen OK, post-share и post-reopen TAKE refused. Здесь `SERVICE_WORK=0 GPU=NOT_RUN`. Это только отдельное предложение к обсуждению; **после ярлыка не активирует GPU**, не решает задачу RUN002, нельзя собирать и рекламировать его как новый рабочий Live. Не ослаблять проверку `desktop_start`/`desktop_bind` в native CI ради PASS. Имеющийся `N150-Run.sh` также ожидает полную активную последовательность; его нельзя переделывать под простой passive маркер с ложным PASS.

Полноценный исправленный путь требует отдельно квалифицированного протокола жизненного цикла дисплея: остановка новых операций и writers, подтверждённая передача scanout без активных и старых aliases/leases, проверка фактических защищённых состояний и закрытие при недоказанном возврате. Существующий контракт не предоставляет безопасного повторного допуска после writable clone. Не предлагается сбрасывать `Shared` или игнорировать `N150_GATE_ALIAS`: это нарушило бы установленную гарантию. Архитектурный вопрос передан интегратору/тимлиду, после решения необходимы реальные native и hardware qualification.

The separate inert proposal is preserved as `PASSIVE-SAFETY-ONLY.patch` in this evidence directory; do not apply it to a release or treat it as owner activation. No production modification was made. Root independently replayed `known-limit` and `run.sh`, both rc=0.
