# Проверка первого объединённого образа

[Live №118](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994) SUCCESS. BUILD 35b4b2c7c7faf9ce64c60a6f4f47ccf2d3b82f4c, дерево 1a54a48035645fd9b334fc2daf3d0c5c764cb9a4. Физического запуска нет. В отличие от №117 собран app_server с новыми вызовами. Штатный CPU остаётся исполнителем рабочего стола. Короткий BCS0 запускается автоматически вне экрана. Следующие изменения TL17-N…X в этом образе отсутствуют.

| Объект | Байт | SHA-256 |
|---|---:|---|
| [ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994/artifacts/18055627691) | 323826857 | 5153922dcbc47a4d08d2146c588c6a0147feb5619a1d6b398edf9a17422a931a |
| [Диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994/artifacts/18056296648) | 1421287 | b8422ac1223084c6cacbcd28feb8a474e242a0eecbd16b6c2b670ceefe4d7b9c |
| ISO | 323813376 | b5ab1fe4653cc5a080d175dd5fdac7bed9e57953abc53d79ce82b16d3547afd7 |

Проверено содержимое файлов, а не только метаданные. `python3 -B check-disks.py FILE.iso live118.zip diag118.zip BUILD_TREE 35b4b2c7c7faf9ce64c60a6f4f47ccf2d3b82f4c 52307367994` вернул 0 на Linux. Совпали 111 сумм, 3 536 записей пакета, ядро, девять ELF, два ускорителя RC2 и отдельно три эталона RC2, запуск сборщика, EFI, собственная сверка вызовов в извлечённом app_server. OVMF USB на другом VGA дал штатный NOT_RUN.

Локально `bash experiments/run002/run-host-tests.sh` на том же исходном дереве завершился с кодом 0. Начальный запуск проверки CP35 без истории Git дал код 3. После получения 221 исходного файла выполнено `CP35_REFERENCE_KIT=KIT bash experiments/run002/review/replay-cp35.sh --dir CP35`, код 0. Actions дополнительно выполнил исходный сценарий с историей Git. Следующая сборка учитывает более поздние изменения.
