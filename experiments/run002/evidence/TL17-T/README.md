# Генерация данных Xvfb

[№3](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52309034421) на 7d3cd9ca78cb53be0130b5baa44293975fa09162, попытка 1. ZIP 18056815389, 2231 байт, SHA-256 864153c979f157092131bc73e782c8088363acbd251baf6e1cdbc037bd3c1d20, CRC проверен. Окно открылось, обмен 96 кадров прошёл. Далее код 127 при вызове ./transport из генератора входных клипов. После TL17-O этот генератор должен исключать оба потребителя VA. Квалификация VA в сборке компонентов по-прежнему требует оба.

Исправление проверено в Linux. В новом каталоге `bash experiments/run002/research/tl17-window/clips.sh КАТАЛОГ`, сверка SHA256SUMS и `python3 -B experiments/run002/research/tl17-window/composite.py КАТАЛОГ gl.csv` дали 0. Для сборки передан CPLUS_INCLUDE_PATH с заголовками Khronos после ошибки отсутствующего GL/glcorearb.h. CPU llvmpipe, X11=0. В CI обязательна повторная проверка в окне. Измерения относятся к стенду.
