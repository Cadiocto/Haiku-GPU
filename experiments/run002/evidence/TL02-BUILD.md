## 2026-12-26 · RUN002 / CP37-D · TL02 · BCS0 Live №93 собран, ожидается независимая проверка образа

[CP37-D BCS0 Offline Pipeline №93, run 51857373426, attempt 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/attempts/1). Событие push в fix/intel-extreme-n150. 25.12.2026 22:27:09–22:38:04 UTC, 26.12.2026 по времени владельца. Единственный запуск TL02, 16/16 шагов success. Повторных сборок не потребовалось.

Локальный aed56a2afd8097ab46a11b14c0cf2ffcdab64663 соответствует GitHub ea61158ef29da6b7bb40bfa09c5d893daecb6c65, parent 869d535184e81ecf6489ce0f4d62f26ec1a3b074. Дерево 517d1e312fbc9d33916d3644bdc00833ee2fff82, все 518 файлов и режимы сверены после публикации. Проверяемый код изменён в experiments/run002/boot/{apply-renku-gop.py,check-candidate-package-bcs0.sh,check-gop-kernel.py}, experiments/run002/kernel/verify-native-outputs-bcs0.sh и tests/run002-gop/{kernel-package.py,run.sh}. Ещё пять путей — RUN-STATE.md, PROJECT-STATE.md, RUN-LOG.md, experiments/run002/QUALIFICATION.md и experiments/run002/evidence/TL02-BUILD.md. Данный коммит меняет только эти пять журналов.

GitHub Actions Linux, RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, ghcr.io/renkuos/cross-compiler@sha256:15816339daf3d6207da8e38fbce1380d382eb3c2726af31a27780e32ec1fb767. Stage 0–6 успешны. BCS0 Host с UBSan, Full Host, CP35 с семью ожидаемыми отказами, staging, Jam девяти целей и @minimum-anyboot, инвентаризация ELF и RC2, извлечение из образа и финализация дали код 0. Хеши восьми преобразованных входов ОС и трёх заголовков совпали с локальными. Передача двух ZIP завершилась успешно.

| Файл | Байт | SHA-256 |
|---|---:|---|
| [RenkuOS-N150-BCS0-Live-93.zip](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17876818352) | 323826182 | efdd0eb8e26844045f793fbc9f301706d6984cf7aba2da40fdfbee8151164db6 |
| [CP37D-BCS0-offline-evidence-93.zip](https://github.com/Cadiocto/Haiku-GPU/actions/runs/51857373426/artifacts/17877296132) | 1238274 | ffe49f1c7cdd38392103f5a4d4bb15285f0d9539ec6b7441fa566bc14d39b713 |
| RenkuOS-N150-BCS0-Live.iso | 323813376 | d77dd78a90f2d773b7d5900b7a03ed3b41f43d6f10607487ce3b94897ddad851 |

Оба артефакта действуют до 25.03.2027 22:27:09 UTC по данным API. Сверены run, attempt, время, ID, размеры и digest. Локально на Linux x86_64 с Python 3.12.16 и GNU binutils в пакете TL выполнялись следующие команды. В обозначениях ниже LIVE и PROOF — два исходных ZIP, ISO — извлечённый образ, GPU — исходники сборки, OS — исходники закреплённой ОС.

```bash
python3 -B replay/verify-live.py "$LIVE" "$PROOF" ea61158ef29da6b7bb40bfa09c5d893daecb6c65 51857373426
python3 -B replay/verify-live-extra.py "$LIVE" "$PROOF" "$ISO" ea61158ef29da6b7bb40bfa09c5d893daecb6c65 51857373426 93 --github logs/run-93-1.json logs/artifacts-93.json
python3 -B replay/inspect-image.py "$ISO" "$PROOF"
python3 -B replay/verify-native.py "$PROOF"
python3 -B replay/check-profile-refs.py "$GPU" "$OS/src/system/kernel/module.cpp" "$OS/headers/os/drivers/module.h"
```

Все пять команд дали 0. Проверены 105 сумм общего манифеста и отдельная сумма ISO. Модель ссылок 248/248, из них 104 однократных возврата, 136 карантинов и 8 отказов вне Live. Нормальный отказ вложенного put при корректных ссылках не подтверждён. Отдельно проверены восемь комбинаций вызовов инициализаторов и шесть дополнительных отрицательных вариантов ELF. Эти проверки не суммируются с квалификацией CI.

Jam подтвердил `objects/haiku/x86_64/release/system/kernel/revisioned/kernel_x86_64` в os/generated.x86_64. SHA-256 этого файла на Stage 5 и ядра из HPKG на Stage 6 и при повторном разборе ISO совпал — `2c941bd0353f44ea98c58f8dba1a0f0b0f2283dcc7757c5d7ac8c81abd40c370`. Проверены точка входа ELF64, три маркера GOP в PT_LOAD, определения службы и обеих фаз инициализации. В BFS том N150CandidateLab. Блок live-capture-bcs0.sh в UserBootscript совпал с исходником, запуск по initial_volumes_mounted указан однократно.

При повторном чтении без монтирования найден один системный haiku-r1~beta6_hrev60072_3340_dirty-1-x86_64.hpkg, SHA-256 90c752254a972a5f4169ad9dd7e1bc6aa0a0edc536ac03d8c43278c475bec074. Сверены 3467 путей, app_server, относительная ссылка на единственный intel_extreme_n150_candidate, отсутствие штатного intel_extreme и байты всех девяти целей. RC2 №24 — три эталона совпали, обе библиотеки ускорителя в пакете совпали побайтно. ELF, символы и зависимости проверены повторно. Максимальный фиксированный кадр 2824 байта, оценка openProbe → probe 3144 из 12288 байт. Импортированные функции, внешние вызовы и прерывания в оценку не входят.

В журнале fat_shell два открытия ещё не созданного выходного файла на хосте дали Bad file descriptor, затем штатное создание и cmp прошли. Прямое чтение цепочки FAT в ESP подтвердило EFI/BOOT/BOOTX64.EFI и SHA-256 собранного загрузчика `8a08b7c28f38c8c239329986b92db15642bd00e56080a944d9aabbbc5e3c2a19`. Систему не загружали. ISO_BOOT=NOT_RUN, QEMU_OVMF=NOT_RUN, PHYSICAL_GPU=NOT_RUN, GOP_REAL_REGISTRATION=NOT_TESTED, HARDWARE_ACCEPTANCE=NOT_CLAIMED.

Физически остаются открытыми регистрация службы, отсутствие повторения SMAP PANIC №92, поворот RC2, состояние VT-d, выполнение и восстановление после единой отправки Copy + Fill с раздельной проверкой. До независимого решения по этому образу испытаний нет. 3D и декодирование не проверялись.

---

## 2026-12-26 · RUN002 / CP37-D · TL02 · сверка поставленного ядра GOP

Основание — решение TL01 ACCEPT OFFLINE и разрешение Project Owner на CI. Публикация через GitHub API без force с expected_sha. Удалённая база 9d918c8958950957d04bda238fe0ca122ef23ce5. Восстановлены все три дельты. Сопоставление локального SHA и GitHub при одинаковых деревьях приведено ниже.

| Локальный коммит | GitHub | Дерево |
|---|---|---|
| ed4e6b463593582c5c49a1f202eed85c6c331406 | 28348e8df379c1b0f9273ff67ca5897fcb23ff38 | d1daf54395164333775574fa1a1d069f1008fffc |
| 621fc888bd02924404dd9c4773bea7a5af406c39 | 593429558ebc65f3dce63891cffa260e0b0de526 | 1bc84473b6a869c9a94f7503f714866874ec2cae |
| b0ec607ca7c78c30e7188476f884f35df52f704b | 869d535184e81ecf6489ce0f4d62f26ec1a3b074 | 95b4452925c2ff3f639dd252ced07c2a29356f28 |

Проверены режимы и blob 515/515. Патч 36178614a6478ae091c4d0a67824c49beda1746282147a98b10cc6a6c9663cea применён один раз. git apply --check --index --whitespace=error-all и git diff --cached --check дали 0. Дерево кода до журналов 16d817c0e0b5b92a5d24a18555e1e4560cdeb9d1. Linux x86_64, GCC 14.2, Python 3.12. bash tests/run002-gop/run.sh и python3 -W error::SyntaxWarning -B tests/run002_bcs0_contract.py дали 0. Проверены преобразования 8 файлов ОС и 3 панели, 27 сценариев GOP, положительный ELF и 10 отрицательных случаев. Нативная компоновка, HPKG и сравнение с настоящим ядром ещё требуют результата Actions.

Stage 5 сохраняет SHA-256 независимого revisioned/kernel_x86_64 после minimum-anyboot. Stage 6 извлекает kernel_x86_64 из haiku.hpkg проверяемого ISO, сверяет хеш, формат, точку входа в исполняемый сегмент и три маркера в загружаемых сегментах. В debug.cpp обе ошибки инициализации при активной панели отзывают допуск до сообщения в журнал. Наличие строк не доказывает регистрацию.

На pin 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d, module.cpp blob e8ef93c3d74895468e93687dca87820e1ccf8952, строки 2225–2237 и 2251–2294, B_KEEP_LOADED оставляет резидентную ссылку сверх ссылки вызывающего. После успешного qualified профиль владеет одной ссылкой контракта до uninit. Корректная отдача не обнуляет счётчик. Внешний put_module не возвращает статус uninit. Синтетическая ошибка вложенного put не воспроизводит штатный путь. Контракт и загрузчик модулей не менялись. Сохранены RC2, поворот, SMAP, VT-d, отдельные результаты единой пары и карантин.
