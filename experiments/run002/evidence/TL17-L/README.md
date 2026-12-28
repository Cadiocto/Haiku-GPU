# TL17-L · оригинальный Live №117

[Сборка](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52293817883) · [архив](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52293817883/artifacts/18052276043) · [диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52293817883/artifacts/18052620340)

BUILD a8926e805e5b8804ea036a076e5a69f46060e57b. Ветка продолжена с 93b13829809a27d677a638ad5dade1b60e2a7f6b. GitHub Compare показал 13 коммитов после f3083bac, 158 путей и общего предка f3083bac. Дерево локального индекса и четыре Git blob журналов совпали со снимком. Архив восстановления прошёл bash tools/verify.sh, на экспорте start команда bash experiments/run002/evidence/TL17-START/check.sh воспроизвела все пять логов. На экспорте live117 выполнена bash tests/run002-m2-live/check.sh --tl17. Все коды 0. Прямой HTTPS git из рабочей оболочки не прошёл проверку сертификата. Использованы GitHub и проверенные экспорты.

## Повтор без загрузки

На Linux с Python 3 и libzstd.so.1 из корня проекта. В переменной LIVE117 укажите экспорт live117, рядом положите исходные ZIP. Скрипт читает только файл образа. Показаны контрольные суммы в original.log и disk117.log.

```bash
set -euo pipefail
D=experiments/run002/evidence
E=CP37D-BCS0-offline-evidence-117.zip
unzip -t live117.zip
python3 -B "$D/TL17-RESUME/live117/verify117.py" "$E" live117.zip
unzip -p live117.zip '*.iso' > Live117.iso
python3 -B "$D/TL17-L/inspect-live.py" Live117.iso "$E" "$LIVE117/experiments/run002"
```

Архив содержит пять элементов, CRC верны. BUILD, результат и манифест ISO совпадают с диагностикой. Разобраны MBR, FAT12 с обеими копиями FAT, цепочка загрузчика, имена и родительские inode BFS с прямыми экстентами, HPKG v2 и таблица содержимого. Совпали 3 536 путей, девять ELF побайтово, ядро и два акселеранта RC2. Штатный драйвер RC2 остаётся внешним эталоном. Один рабочий UserBootscript, одна привязка запуска и точная копия сборщика отчёта. Копии inode журнала BFS исключены по собственному адресу. Бинарник app_server не содержит пути устройства n150_render.

Профиль TL17_M2_BATCH4 может автоматически запустить три команды и пакет из четырёх BLT. QEMU с чужим VGA дал NOT_RUN. Нового физического испытания и разрешения на загрузку нет. Нужна отдельная приёмка SHA-256 и решение владельца.
