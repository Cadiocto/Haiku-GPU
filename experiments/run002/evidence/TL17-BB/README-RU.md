# TL17-BB · Повторная проверка оригинальных архивов

Архив оконной проверки [№9](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52333700195/artifacts/18064658893) весит 86543 байта. SHA-256 401db77289e18e9096847dbaaab29795f887cdd93d58dd11a7d841a87f907738. SHA сборки a983ff879a1ba32b473c983e5f48787da7524d53, дерево 4d92d6b1ebe035f5e6ec76d5259072f1880671f3, попытка 1. В обоих каталогах архива sha256sum -c SHA256SUMS успешен. Проверены 224 строки, 10 повреждённых вариантов отклонены. Значения времени относятся к llvmpipe на Xvfb, частота вывода панели неизвестна.

Для проверки инструмента скачан прежний [оригинал №118](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52307367994/artifacts/18055627691), 323826857 байт, SHA-256 5153922dcbc47a4d08d2146c588c6a0147feb5619a1d6b398edf9a17422a931a. Файл внутри весит 323813376 байт, SHA-256 b5ab1fe4653cc5a080d175dd5fdac7bed9e57953abc53d79ce82b16d3547afd7. Проверка исходным скриптом TL17-Y, затем новая проверка с параметром --control и исходниками 35b4b2c7c7faf9ce64c60a6f4f47ccf2d3b82f4c, rc 0. Этот старый образ не содержит объединённого драйвера.

Для нового профиля параметр --control исключён. Инструмент читает таблицы разделов, BFS, FAT и HPKG, не монтирует разделы и не выполняет целевые программы. Он использует исходное дерево именно сборочного коммита, требует согласованности архивов, запуска и десяти именованных целей, сверяет встроенный BUILD и повторяет проверку отчёта QEMU. Команды из корня проекта в Linux с Python 3 и libzstd приведены ниже.

```bash
D=experiments/run002
E="$D/evidence/TL17-BB"
python3 -B "$D/research/tl17-window/audit-frames.py" "$E/gl.csv" --controls
python3 -B "$E/test-review.py"
python3 -B "$E/review-live.py" "$DISK" "$ZIP" "$DIAG" "$SOURCE" "$BUILD" "$RUN" --tree "$TREE" --attempt "$ATTEMPT"
```
