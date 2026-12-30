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
