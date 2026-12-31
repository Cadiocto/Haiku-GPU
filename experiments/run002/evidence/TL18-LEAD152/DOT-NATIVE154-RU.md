# Dot · TL18 · native №154 проверена, аппаратная квалификация открыта

[№154](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52999329527) job 164101278738 **SUCCESS**; Live 164119097216 **SKIPPED**. [Оригинальный артефакт 18346081859](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52999329527/artifacts/18346081859), ZIP 22 369 403 байт, SHA-256 `b24de11b87112412adf89111560fd8d32b61bed4d6b3cccb72719d4692f35fc5`. CRC, **91** output SHA в 12 ведомостях, **328** Direct source SHA прошли; exact `90690976ee1ba2c034563f63457906435366bac7`, дерево `a24284a24bb62b93c7f180de91f79587d733e6a0`. [Полная сверка](dot-native154-verified.txt).

## Что именно подтверждено

- Нативные app_server и Direct user-space пересобраны; исправления курсора, транзакции RAM rotation, ограниченного isolated AV close присутствуют в точном входе сборки. Из 18 pinned RenkuOS desktop источников локально повторены три реальных staging scripts; все [32 итоговых desktop SHA](dot-native154-independent-desktop.sha256) побайтно совпали с нативной ведомостью. Точная cursor SHA `2e2cb0aa38e64bf5e9e27c78e0cd9d526f97eecb87b3b15a93ded8430e53731a`; оба итоговых transaction blobs совпали с patch. [Обязательный native-run host model](dot-native154-verified-late-host.log) 88 037 600 oracle pixels, отказ при потере binding/ошибке allocation, GPU=NOT_RUN. Это host model, не замер панели.
- Direct: шесть реальных staged Controller/NodeManager/VideoProducer исходников совпали с ранее проверенными хешами, N150AVPlayback.h SHA `1a38c989d622078195eebdfcf568788b8975f0805b9c57ae9fd1174369f38ba3` совпал с Git. [Terminal handling](dot-native154-terminal.log) и [close watchdog](dot-native154-watchdog.log) PASS в host fixture (7 заблокированных этапов, один deadline, fail-closed). Реальный native Media Kit STOP/Release, время аудиовоспроизведения и панель не проверены.
- Native kernel и console object ELF64 x86-64, source SHA как в независимо восстановленной №153, генераторы неизменны; [контрольные суммы](dot-native154-console-elf.sha256). Mesa Iris и EGL собраны, native client source совпал с CPU №44, новую трассу не дублировали. [№153](DOT-NATIVE153-RU.md), [CPU №39/44 и followup](DOT-FOLLOWUP-RU.md).

## Критерии готовности

| Путь | Исходники/интеграция | Native build | Физический тест N150 |
|---|---|---|---|
| BCS0 2D | Ограниченный offscreen и desktop routes, host fallback/rotation проверены | PASS | №115 отдельные Copy/Fill PASS; рабочее окно/скролл NOT_RUN |
| Mesa Iris RCS0 | Частичный, reader lifecycle исправлен; запрос №6 до lease отказан | PASS | NOT_RUN |
| GPU-композиция | Частичные маршруты + CPU RAM, cursor/rotation corrections | PASS | NOT_RUN |
| AVC/HEVC/VP9/AV1 | Частичные private routes, software/fixture, terminal/close corrections | PASS | Аппаратное декодирование NOT_RUN |
| MediaPlayer, 1080p24/30/60 | A/V host fixtures, private program compile; реальный STOP/Release открыт | PASS | Экран/звук/плавность NOT_RUN |
| RC2/поворот | Исходное рабочее состояние сохранено; rollback не затронут | Без изменения release | Последний установленный RC2 сохранён |

**Не выпускать диагностический ISO вместо функционального.** Два основные технические препятствия остаются: доверенный RAM publisher (снимок в собственной kernel RAM, отсутствие физического alias, проверяемые start/return/cancel/shutdown и подтверждение реального восстановления) и настоящий второй кадр Iris (№6–7, корректное независимое состояние ресурсов/контекста при восстановлении, реальные пиксели/выполнение с существующими условиями допуска, не подмена историей). Обязательная независимая нативная проверка не доказывает аппаратную работу. Подробный существующий архитектурный аудит [RAM](RAM-AUDIT-RU.md), [STOP/lifetime](SUITE-CLOSE-RU.md), [Iris](DOT-REPLAY-RU.md). RC2, DMA/VT-d, проверки памяти неизменны. RUN002 OPEN, Live HOLD. Следующая содержательная разработка должна устранить именно эти препятствия; не добавлять второй физический mapping, не сбрасывать Shared и не разрешать отправку только по длине/номеру запроса. Не требовать повтора физических №114/115 или уже прошедших CPU трасс. Никаких физических действий в этом цикле.
