# Проверка скачанного Live №104

Ветка fix/intel-extreme-n150. [Исходники 31749a4b](https://github.com/Cadiocto/Haiku-GPU/tree/31749a4b5234735be26c9b12354eae5a533e6e64).
[Run 52084185169, attempt 1](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169).
Контейнер сборки и контроль родителя записаны в прилагаемом комплекте.
Состояние допуска к физическому запуску остаётся HOLD.

| Объект | Размер в байтах | SHA-256 |
| --- | ---: | --- |
| [Live ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169/artifacts/17966760646) | 323826183 | `52e8d40539cd278964752cbf88aeb16b8d3bf07ec9009e02ce872f38de0d2cb9` |
| [Диагностика](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52084185169/artifacts/17966561199) | 1338309 | `0f14bff441e439789e20f91857fc6705a88a024b30b2856f37dc2c7aee34251e` |
| RenkuOS-N150-BCS0-Live.iso | 323813376 | `827501d4463eb259809575f3afdfdd9feea407b01ac95fa4770ad6b352c2bc13` |

Оба ZIP сверены с GitHub и проверены на CRC. Пересчитаны 105 хешей содержимого. Верифицированы EFI/ESP, BOOTX64, BFS, HPKG, уникальность и точное совпадение ядра и девяти ELF, автоматический сбор сведений, оба неизменных accelerant RC2. Статическое разрешение зависимостей охватывает 16 корневых объектов, 43 объекта и 26 пакетов. С внешними компонентами проверены 22 корневых объекта и 49 объектов. Наличие каждого импорта не доказывает успешной загрузки или регистрации.

В исполняемом коде проверены 1479 выбранных инструкций GGTT v4 и 116 мест передачи аргументов с отрицательными тестами. Для пути отправки проверены 77 мест и 19 изменений частных копий ELF. Стек reg имеет 88 байт фиксированного кадра и 464 байта по внутренней цепочке. Для всего модуля n150_offscreen_review максимумы равны 2840 и 4584 байтам. Это статические оценки без вызовов ядра и неразрешённых косвенных вызовов.

Предыдущая проверка №103 ожидала единственную точку get_module в коде панели. В этом бинарнике компилятор разделил ветви SID, встроил обе проверки идентификатора и сохранил общее освобождение. У отказа нет пути к start_once. В NativeGpuMmio::reg встроены sampleClock и отдельные инструкции для LOAD и записи дескрипторов. Проверка GuC встроена в checkSubmission. Изменения проверяющего кода соответствуют разобранным инструкциям. Подробности и границы доказательства приведены в replay/README.md. На этом этапе бинарники не менялись.

## Повтор без загрузки

В автономном комплекте есть source, artifacts и соседний каталог components. Из него достаточно выполнить `bash recheck.sh`. Для повтора из Git без автономного ZIP нужен Linux x86_64, Bash, Git, GNU binutils, Python 3.11+ с zstandard и unzip. Из корня репозитория подготовьте чистую временную папку. Путь EVIDENCE должен указывать на уже скачанный архив диагностики, LIVE на Live ZIP. При наличии отдельного файла COMPONENTS можно включить [нативные компоненты №4](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52083522927/artifacts/17964794169).

```bash
set -euo pipefail
tmp=$(mktemp -d)
cp -R experiments/run002/evidence/TL11-104-REVIEW "$tmp/inspect"
mkdir -p "$tmp/inspect/source" "$tmp/inspect/artifacts"
git archive 31749a4b5234735be26c9b12354eae5a533e6e64 | tar -xf - -C "$tmp/inspect/source"
cp "$LIVE" "$tmp/inspect/artifacts/live.zip"
cp "$EVIDENCE" "$tmp/inspect/artifacts/diagnostics.zip"
if [[ -n ${COMPONENTS:-} ]]; then
    mkdir "$tmp/components"
    cp "$COMPONENTS" "$tmp/components/outputs.zip"
    echo "3cdcdb1465902d88ef54120238f6800fad47b8f52b5faab0b5220c27cff4820c  $tmp/components/outputs.zip" | sha256sum -c -
fi
(cd "$tmp/inspect" && sha256sum -c logs/downloaded.sha256 && bash recheck.sh)
```

Эта процедура читает файлы и исследует машинный код. Она не исполняет компоненты образа.
