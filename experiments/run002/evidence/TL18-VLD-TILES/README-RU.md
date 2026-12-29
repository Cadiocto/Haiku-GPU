# Фрагменты Gen12 для многотайлового видео

Хост Linux x86_64. Сборка со сверенными заголовками FFmpeg 6.1.5, запуск
с FFmpeg 7.1.6. Каждый из двух прогонов использует 24 изображения
640×384 с сеткой 2×2. В первом прогоне у AV1 10 бит две группы на кадр,
во втором по одной группе. Нагрузки не следует суммировать как
различные профили. Для проверки заданы четыре исходника Intel 24.4.4,
перечисленные с хешами в tests/run002-stream/tiles.sh.

```bash
export ASAN_OPTIONS=detect_leaks=0
export N150_INTEL_TILES=/path/to/intel/gen12/vdbox
bash tests/run002-stream/check.sh "$ref/host" --headers-ffmpeg6 "$sdk"
bash tests/run002-stream/check.sh "$ref/host"
bash tests/run002-tl18-desktop/check-direct.sh "$ref/host" "$ref/iris/renku"
N150_GL_ASAN=1 bash tests/run002-tl18-desktop/check-video.sh "$ref/host"
```

Команды, соответствующие 468 словам на серию, совпали с конструкторами Intel.
Тест подменяет транспорт VA. Покрыты упаковка, границы данных, группировка,
отказ и повтор, время жизни буферов. Не проверены аппаратная таблица
вероятностей VP9, CDF AV1, выполнение команд на VCS и декодированные
на устройстве изображения. Заявленные возможности кодеков не изменены.
