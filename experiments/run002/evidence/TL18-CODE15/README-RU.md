# TL18 · интеграция №15

Исходный снимок тимлида `780ba28f`. Восстановление и исправление манифеста находятся на [2aefc98c](https://github.com/Cadiocto/Haiku-GPU/commit/2aefc98c292c5aabaf1c5e72c801e675a4d3a281). Только этот коммит участвует в [№141](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52684232503). Архив [компонентов](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52684232503/artifacts/18213568749) сверялся по SHA-256 в отдельной копии на SHA сборки. Его хеш относится к ZIP с компонентами. Журнал `components141.log` не удостоверяет содержимое ISO.

Реальное отложенное подключение источников измерений начинается с [09bb4930](https://github.com/Cadiocto/Haiku-GPU/commit/09bb4930cb823e58021b5437025882d973ecb58c). Файл `incremental.log` содержит сокращённые результаты последовательных тестов в ходе разработки. Проверки холодной платы, выдачи и возврата файлов, окон и видеопамяти использовали модели. Команды для повторной проверки из корня проекта приведены ниже. Переменная OS указывает на чистую копию RenkuOS/Source 1bc93cc89c2a61d0f6d344dc6cd14a6e6bab1a9d. Для последней команды требуются частные заголовки и библиотеки FFmpeg 6.1.5 и libva 2.22, соответствующие сборке проекта.

```bash
export PYTHONDONTWRITEBYTECODE=1
N150_TEST_ENGINES=1 N150_TEST_LIVE_PORTS=1 bash tests/run002-tl18/check.sh --desktop
N150_TEST_MEDIA=1 N150_TEST_ENGINES=1 N150_TEST_LIVE_PORTS=1 bash tests/run002-tl18/check.sh --desktop
bash tests/run002-iris/check-measurements.sh "$OS/headers/os/drivers/PCI.h"
bash tests/run002-vcs-owner/check.sh
bash tests/run002-verified-compositor/check.sh "$OS" --late
python3 -B tests/run002-tl18-desktop/check-suite-pacing.py
python3 -B tests/run002-tl18-desktop/suite-system.py
python3 -B experiments/run002/research/tl18-coordination/owner-13/test-review-suite.py
N150_CHECK_DESKTOP=1 TL18_PROFILE=1 N150_NATIVE_MESA=1 N150_PINNED_KERNEL="$OS" python3 -B tests/run002-tl17/live-inputs.py "$OS"
bash tests/run002-stream/check-display-order.sh "$FFMPEG6" "$VA"
```

`kernel-headers.log` получен при проверке 43 единиц трансляции из подготовленного каталога модуля с активными определениями Live, включая приватные заголовки ОС и точечные правки VM и EFI. Использован GCC 14 под Linux. Нативную компоновку и запуск проверяет отдельный процесс.

## Границы интерпретации

- Ручная проверка не заменяет раннюю ограниченную пробу при старте. Замеры одной загрузки нельзя переносить в другую. Для рабочего стола сохраняются резервный CPU-путь и поворот.
- Инициализаторы Mesa длиной 448 и 360 байт не рисуют кадр. Для обычного 3D нужны подтверждённые программы, косвенные ресурсы и данные следующего пакета. Для каждого теста сверяются два открытия, результаты и освобождение каждого файла.
- Ручные три картинки AVC и восемь кадров клиента различаются по файлам, номерам, статусам и размеру. Журнал `kernel.log` заканчивается до опыта с окнами. Дополнительный снимок `mixed-kernel.log` охватывает воспроизведение в частном N150Player. Системный MediaPlayer остаётся без изменений. Наличие NV12/P010, частного загрузчика или корректных пикселей от эталонного декодера не подтверждает работу VCS.
- Аппаратный статус HEVC Main/Main10, VP9 0/2 и AV1 Main 8/10 бит требует отдельных измерений. Для AV1 остаётся открытой проверка статуса завершения AVP на ревизии 00. Восемь кадров H.264 не подтверждают длительное воспроизведение 1080p. Прямой показ на панели и аппаратные FPS не измерены.

## Сверка сеанса

В `windows-host.log` записаны выдержки из независимых повторов на Linux. Для приложения проверены ограниченный прямоугольник, видимая часть окна за границами панели и повторная отрисовка без полной очистки. В проверке частного плеера режим AVC требует успешного возврата дочернего процесса после восьми кадров. Переход на CPU в таком режиме не удовлетворяет проверке. Сценарий CPU сохраняется отдельно.

См. `tests/run002-desktop-load/check-window.sh`, `tests/run002-verified-compositor/check.sh <OS> --late`, `tests/run002-tl18-desktop/check-window-pixels.sh`, `check-direct-native.sh`, `suite-system.py`, `suite-archive.py`, `research/tl18-coordination/owner-13/test-mixed.py` и `test-review-suite.py`. Для результатов нужен оригинальный ZIP с рабочего стола и тот же SHA исходников. Таблица RESULTS.tsv сверяется с журналом. Для совместной нагрузки рассматривается вторая копия системного журнала. Серия из 19 завершений AVC относится к одной загрузке только при непрерывной связи ручных 3, следующих 8 и последних 8 запросов.
