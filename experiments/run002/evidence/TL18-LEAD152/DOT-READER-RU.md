# TL18 · исправление жизненного цикла клиентского Exchange

Исходный HEAD: `b07d1d88c96aa9895183a2d549f7b5b53b1b7503`. Патч `reader-lifecycle.patch`, SHA-256 `b89791ece0e594283ec956534411c4e5fad929962ed80e782af979d9eb8fd21c`.

## Дефект и исправление

`Exchange::read()` выбирает GL_TEXTURE0 и связывает точную текстуру тикета. `finish()` ранее очищал **текущий** активный texture unit без проверки, поэтому чужой binding мог быть очищен, а принадлежащая тикету текстура оставалась связана. При замене binding, размера либо формата между read и finish предыдущий код также принимал fence и переводил тикет в Draining. Это нарушает контракт выделенного клиентского обмена, который используется в `iris-client.cpp`, `DesktopVideo`, `WindowWorker`, и `MesaImageQueue`.

Исправление: перед потребительским fence проверяется unit 0, точный GL name и уже существующая проверка ширины/высоты/формата. При корректном источнике очищается только её binding. Прежний active unit восстанавливается, связанный с ним чужой GL object не изменяется. Несовпадение или GL error переводят объект в Lost до создания нового fence. Переходы владения, pinning, ioctl, аппаратные квитанции и native GPU admission не изменены. Новых полей, функций EGL, символов ABI нет. Проверка не доказывает тождественность содержимого при мутации с сохранением того же имени, формата и размера; этот контракт всё равно предполагает выделенную сериализованную работу клиента.

## Испытания

Linux x86_64, настоящий software EGL Mesa llvmpipe/softpipe, `LIBGL_ALWAYS_SOFTWARE=1`, без GPU. На каждом renderer позитивная нормальная серия с 16 последовательными кадрами, двумя пересозданиями размера, действительными fence waits и проверкой red-channel номера кадра. Baseline 10/10 воспроизведённых дефектов: foreign-unit (действительное повреждение GL binding), rebind/unbind/resize/format (необоснованное принятие). После патча 4 позитивных серии x16, 8 отказов (сначала штатно завершённый кадр, отказ на втором). Старая квитанция не принимается. После отказа запрещены reclaim/begin/destroy. Парный тест PASS и ASan+UBSan PASS (detect_leaks=0). Логи baseline.log, paired.log, sanitized.log. Команда:

```bash
KHRONOS_HEADERS=/path/to/Khronos/headers SANITIZE=address,undefined ASAN_OPTIONS=detect_leaks=0 \
 bash tests/run002-iris/check-exchange-reader-lifecycle.sh /path/to/old/experiments/run002/rcs
```

Сценарий подключён к существующему `tests/run002-iris/check.sh`. `git diff --check` PASS.

## Граница результата

Это клиентское исправление, не исправление native Iris №6/7. TL152 reference `check-history.py`/history.log показывает metadata match, четыре модели, 52 отказа изменённой metadata, и отказ №6 до выдачи ресурсов. Эта граница не меняется патчем. `readFrame` вызывает `finish` до явного PBO fence и CPU сравнения. Старый CPU capture №43 использовал прежний `RcsGlExchange.h`; если патч интегрирован, новую CPU трассу надо записать и сравнить. Native/физические испытания, RCS, DMA, GPU-композиция, video scanout и аудио NOT_RUN. Ни CI, ни GitHub write не выполнены в субзадаче.

Дополнительная регрессия: полный `tests/run002-iris/check.sh` rc=0 (standard.log), USEB/UBSan, включая 32 кадра/6 resize draw, 32 texture +4 panel frames (9 740 288 pixel comparisons) для каждого software renderer и прежние 28 target cases. `SANITIZE=undefined bash tests/run002-iris/check-exchange-readback.sh` rc=0 (readback.log): каждый renderer с обеими моделями reclaim совпал побайтно (draw 35 840 px, texture/panel 9 740 288 px), 20 fault injections rejected. `bash tests/run002-mesa-present/check.sh` rc=0 (mesa-present.log): 24 BO frames/24 revoked views/0 leaked areas, GL 6 swaps +6 composed swaps +1 intentional drop, NV12/P010 3/3, 90/270 rotations, 13 885 440 oracle pixels, CPU desktop 12 presents / 27 648 000 oracle panel pixels. Software EGL+simulated OS only.
