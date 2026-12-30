# Исполнитель №16 · возврат к сборке после №144

Исходный HEAD 8ecfb613c98c0d21ebfbbf041a1d61e613bed7cc. Рабочая ветка fix/intel-extreme-n150. Два изменения из передачи тимлида применены к исходникам без изменения алгоритма аудита и допуска AVP.

[Старые ELF](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52737576424/artifacts/18239349698) из native/ проверяются по шести SHA-256 без загрузки в ядро. Код возврата 2 обязателен только для этого исторического набора. Свежий каталог должен пройти обычный аудитор с кодом 0. Новый регрессионный тест сравнивает со старой разметкой все 317 слов через Gen12TileJob::image. Удаление switch из производственного кода обходится без локального массива. В тесте GL отдельно воспроизводится случай, когда записаны все байты и лишь fclose сообщил об ошибке.

Для тестов использовать переменные из tests/run002-tile-program/README-RU.md, Mesa 236dab66, Intel d3c30f6d, заголовки libva 217da1c2, FFmpeg 7.1.6. HOST содержит libva/va и ff-sdk. Из корня проекта на Linux x86_64 с g++ 14.2 и GNU binutils 2.44 выполнить следующие команды.

```bash
bash experiments/run002/evidence/TL18-16/replay-144.sh "$OLD_NATIVE"
python3 -B tests/run002-tile-program/avp-workload.py "$N150_TILE_AVP_REFERENCE"
bash tests/run002-tile-program/avp-proof.sh "$HOST/libva"
bash tests/run002-tile-program/check.sh "$HOST"
for drv in llvmpipe softpipe; do GALLIUM_DRIVER=$drv bash tests/run002-iris/check-export.sh "$MESA/include"; done
bash tests/run002-iris/check-measurements.sh "$OS/headers/os/drivers/PCI.h"
python3 -B tests/run002_native_stack.py "$NEW_NATIVE"
```

Последняя команда требует компонентов свежего нативного запуска. Первые логи replay и gl получены командами из архива передачи. Конечный хеш четырёх изображений проверяется до их передачи окну. Результаты CPU не подтверждают работу GPU или панели.

## D24 и окно

Проверка формата по gen120.xml, таблицы и два последовательных запроса описаны в [LIFECYCLE.md](../../rcs/LIFECYCLE.md). Для локальной проверки использован архив Iris CPU №31, новый запуск генерирует свой эталон. Сценарий N150-Run.sh проверяет две пары изображений только после подтверждения завершения сессий Iris. После проверки 131072 и 262144 байт через независимые дескрипторы следует --present-gl с чтением до EOF. В ZIP остаётся журнал, без сырых RGBA. Потеря подтверждения владельца блокирует следующие связанные операции.

```bash
python3 -B tests/run002-tl18-desktop/suite-system.py
python3 -B experiments/run002/research/tl18-coordination/owner-13/test-review-suite.py
bash tests/run002-desktop-load/check-window.sh "$OS"
TL18_PROFILE=1 N150_NATIVE_MESA=1 python3 -B experiments/run002/boot/media/test_suite_live.py "$OS"
```

### Продолжение очереди VD0 и работа с повреждёнными строками

Для исходников зависимостей из инструкции восстановления повторить из корня проекта

```sh
export ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=32
N150_TEST_LONG_VCS=1 SANITIZE=address,undefined bash tests/run002-vcs-owner/check.sh
python3 -B experiments/run002/media/test-vd0-observation.py
bash tests/run002-desktop-load/check-projection-time.sh "$BASE_8ecfb613"
```

long-vcs2.log содержит серию из 4095 заданий AVC. При переходе через
2046 проверен возврат файла, через 4092 проверена непрерывная подача.
Тесты подменяют каждую из двух меток в кольце и в HWSP, номер серии и
предыдущую квитанцию. Проверка STOP и обеих копий полной метки обязательна.
В 32-битных словах константы 0 и UINT32_MAX запрещены. CSB использует
только значения 1…2046. Внешняя автономная очередь без владельца
продолжения по-прежнему исчерпывает одну серию. observe16.log содержит
проверки соответствия идентификатора и номера задания при разборе отчёта.

projection.log и newscroll.log охватывают поворот 90° и 270°, в том числе
480 кадров каждого направления. В projection-time.log указано время CPU
для четырёх чередующихся серий с исходным и новым клиентами.
Для случая single_row трафик в каждую сторону уменьшился с 377856000 до
314880 байт за 41 кадр. Для move, resize, scroll и split объёмы те же.
Клиент по-прежнему проверяет весь заявленный результат. Измерения времени
не включают физическую отрисовку, захват устройством и вывод на матрицу.
Сборка №145 использует родительский коммит и этих изменений не содержит.
