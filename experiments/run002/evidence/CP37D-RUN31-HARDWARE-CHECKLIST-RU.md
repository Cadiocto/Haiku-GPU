# CP37-D Run #31 — одноразовый физический чек-лист (RU)

## Разрешение

Project Owner уже разрешил **одну** физическую попытку на CHUWI MiniBook X N150 / Intel N150 / PCI `8086:46D4` — раздел 10 `02-CURRENT-CODING-AGENT-ORDER-RU.md` из handoff 23.12.2026. Повторно спрашивать подтверждение для этой одной попытки не нужно.

Попытка предназначена для сбора read-only route diagnostics и проверки фактического пути существующего `CandidateBootExercise::start_once()`. Она не разрешает обход safety blockers и не означает заранее успешную BCS0 отправку.

## Точный образ

- `RenkuOS-N150-BCS0-Live.iso`
- Размер: `323813376` байта
- SHA-256: `df96a74b34e2a9f1133708a011e953af3a55782ca9ccdcca22f4f9dfa6c6fb94`
- Actions Run #31: https://github.com/Cadiocto/Haiku-GPU/actions/runs/51342645595
- ISO artifact: https://github.com/Cadiocto/Haiku-GPU/actions/runs/51342645595/artifacts/17667127055

**Не записывать USB и не загружаться, если SHA-256 не совпадает посимвольно.**

## До загрузки

1. Скачать ISO artifact `RenkuOS-N150-BCS0-Live-31` и извлечь ISO.
2. Проверить SHA-256. Linux: `sha256sum RenkuOS-N150-BCS0-Live.iso`; Windows PowerShell: `Get-FileHash .\RenkuOS-N150-BCS0-Live.iso -Algorithm SHA256`.
3. Сверить точное значение с хешем выше.
4. Записать ISO на отдельный USB обычным проверенным способом. Внутренний SSD не трогать.
5. Сохранить имя ISO, размер и SHA-256.

## Единственная загрузка

1. Использовать одноразовое UEFI Boot Menu только для выбора USB.
2. Не менять BIOS/UEFI, Secure Boot, VT-d, DMA, RMRR, firmware или постоянный порядок загрузки.
3. Не устанавливать RenkuOS на внутренний SSD, не форматировать и не переразмечать внутренние накопители.
4. Дать Live-системе выполнить обычную загрузку и автоматический capture из Live UserBootscript.
5. Не запускать вручную `n150-report`, `n150-candidate-report`, probe, GPU-команды, retry или дополнительные тесты. Не инициировать CandidateBootExercise вручную.
6. Если система дошла до рабочего стола, дождаться автоматического capture и сохранить результаты, если они созданы.

## Сохранить

- Основной отчёт, если он создан: `/boot/home/Desktop/RENKU-N150-RUN002.txt`.
- Дополнительный route report, если он создан: `/boot/home/Desktop/RENKU-N150-ROUTE.txt`.
- Если файл отсутствует — зафиксировать отсутствие; не запускать capture повторно.
- Передать исходные TXT без редактирования и их SHA-256. Сохранить заметку о состоянии экрана/результате загрузки.

## Стоп-условия

- При Double Fault, kernel panic, зависании, чёрном экране, самопроизвольном reboot или неполном/ошибочном результате остановиться.
- Не повторять загрузку и не пробовать другой ISO в рамках этого разрешения. Повтор требует нового явного разрешения Project Owner.
- Не ослаблять VT-d/DMA, RMRR, PCI ownership, GGTT/PPGTT, retirement, quarantine или recovery semantics.

## Интерпретация

- `route=exercise_enter` означает, что поток дошёл до существующего `start_once()`; это ещё не доказывает отправку или завершение GPU-команды.
- `route=exercise_return status=...` фиксирует код возврата, но не независимую проверку данных.
- Отсутствие `RENKU-N150-ROUTE.txt` или syslog marker само по себе не доказывает отсутствие exercise.
- `blocker_code=6` — наблюдение с неизвестной первопричиной.
- Не объявлять BCS0 PASS без аппаратно подтверждённых copy/fill, retirement, независимой проверки результата и безопасного cleanup/restore.
- Эта попытка не квалифицирует полное 2D, RCS/3D, Mesa/Iris/OpenGL, GPU composition/present/rotation или hardware video decode.

