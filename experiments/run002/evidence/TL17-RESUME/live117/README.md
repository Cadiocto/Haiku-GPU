# TL17 · Проверка диагностики Live №117

[Сборка №117](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52293817883) прошла на [a8926e805e5b8804ea036a076e5a69f46060e57b](https://github.com/Cadiocto/Haiku-GPU/commit/a8926e805e5b8804ea036a076e5a69f46060e57b), ОС RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. Подтверждена программная квалификация. Физический тест и допуск отсутствуют.

| Объект | Байт | SHA-256 | Основание |
|---|---:|---|---|
| [Диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52293817883/artifacts/18052620340) | 1 419 906 | `13e579bf766391013ecff91956d1733759c64f8b7b00053e66d1ecd924c6c378` | Скачан, вычислено локально |
| [Исходный архив ISO](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52293817883/artifacts/18052276043) | 323 826 609 | `66ad91aa57ddd830ffe3e5e74fd33db3fd33df1064b2a82bd5cf860798504920` | Метаданные GitHub Actions |
| RenkuOS-N150-BCS0-Live.iso | 323 813 376 | `4fb52d9813f137f4f782cd0bb9a2e5bd31ad0743f8dd94773a62c008ee251856` | Манифест диагностики, требуется сверка байтов |

В скачанном малом ZIP проверены CRC всех 109 записей, заголовки 9 нативных ELF x86-64, BUILD в двух бинарниках, хеши двух accelerant RC2 и отчёта гостя. По отчётам BCS0 Host, Full Host, CP35, staging, native, HPKG, EFI/ESP и QEMU/OVMF USB прошли. В госте с чужим VGA зафиксирован NOT_RUN, устройство не получило заданий. Профиль TL17_M2_BATCH4 предназначен для трёх одиночных операций и одного пакета из четырёх вне экрана. В пакете APP_SERVER=PRESERVED и RC2_BASELINE=3/3_MATCHED. Эта сборка не проверяет последующие изменения app_server, аппаратные Iris и VCS или плавность экрана.

## Воспроизведение

Из каталога рядом с verify117.py. Нужны Python 3 и доступ GitHub к артефактам. На первом шаге скачан и проверен только малый архив, код возврата 0. Второй шаг предназначен исполнителю для независимой сверки оригинального ZIP и содержимого ISO без запуска образа.

```bash
set -euo pipefail
repo=Cadiocto/Haiku-GPU
gh api repos/$repo/actions/artifacts/18052620340/zip > evidence.zip
python3 -B verify117.py evidence.zip
gh api repos/$repo/actions/artifacts/18052276043/zip > live117.zip
python3 -B verify117.py evidence.zip live117.zip
```

Если образ уже распакован, вторым аргументом можно передать путь к файлу с расширением .iso. В таком режиме проверяются байты ISO, проверка ZIP пропускается. Сверка контрольной суммы сама по себе не подтверждает корректность содержимого системы и не разрешает физическую загрузку.
