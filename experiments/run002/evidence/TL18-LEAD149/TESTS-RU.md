# Независимый повтор проверок №149

Среда Linux x86_64, Bash, GCC C++17, UBSan, Python 3, Git, patch, zip/unzip и утилиты coreutils. В командах ниже задаются абсолютные пути. TL указывает на этот каталог в ревизии тимлида. SRC — отдельная чистая копия [06472b28d42ea3d386df87c30f049f3d2879cc58](https://github.com/Cadiocto/Haiku-GPU/tree/06472b28d42ea3d386df87c30f049f3d2879cc58). I41 — каталог с распакованным артефактом Iris №41, в его корне SHA256SUMS. Выполнять на доверенных исходниках. Утилиты извлекают, компилируют и выполняют отдельные части исходников и моделей на CPU.

[Нативные компоненты №149](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614763/artifacts/18303947570) · [Iris №41](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614766/artifacts/18304086774) · [Окна №35](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52900614759/artifacts/18302799512).

## Сборка, дисплей и команды

```bash
set -euo pipefail
cd "$TL"
bash verify-149.sh "$SRC" "$NATIVE_ZIP" "$IRIS41_ZIP" "$WINDOW_ZIP"
bash "$SRC/tests/run002-panel/check-passive-boot.sh" known-limit
bash check-shadow-gate.sh "$SRC"
python3 -B check-bind.py "$SRC"
bash "$SRC/tests/run002-iris/check-file-traces.sh" "$I41"
python3 -B "$SRC/experiments/run002/evidence/TL18-LEAD148/check-iris-transitions.py" "$SRC/experiments/run002" "$I41"
python3 -B check-iris-primary.py "$SRC" "$I41"
python3 -B check-iris-roles.py "$I41"
python3 -B check-fine.py "$I41" uncompressed cold-renew
python3 -B check-storage.py "$SRC"
python3 -B "$SRC/experiments/run002/research/tl18-coordination/owner-13/test-review-suite.py"
```

Команды дали rc=0. В known-limit, check-bind, check-iris-transitions и check-iris-primary это означает воспроизведение поведения проверенной ревизии, включая ограничения. Для новой реализации нужны положительные проверки изменённых функций отдельно. Команды не устанавливают драйвер.

| Лог | Как читать |
|---|---|
| [artifacts.log](artifacts.log) | ZIP сверены с опубликованными SHA-256, CRC, source/tree/run. Внутренние манифесты и заголовок worker проверены отдельно. Бинарник проверен по формату и манифесту. |
| [known-limit.log](known-limit.log) · [shadow-gate.log](shadow-gate.log) · [bind.log](bind.log) | Реальные дисплейные проверки, host RAM. Для отдельного теста shadow используется временная копия инертного патча Dot. Поворот маленького тайла, захват и возврат без настоящего старта render-сервиса. Для bind — штатный publisher и подставной сервис, два ответа callback и ошибка copyout. |
| [metadata.log](metadata.log) · [profile.log](profile.log) | Первое испытание проверяет соглашение файла и ожиданий с синтетическим завершением. Второе изолирует условие смены контекста при благоприятных предыдущих завершениях. |
| [iris-primary.log](iris-primary.log) · [iris-roles.log](iris-roles.log) | Восстановлены sparse-линии объектов только для чтения, сверены их SHA и хеши команд. Скомпилирован primaryWrites из RcsContext.cpp. Биты в строке — независимые вызовы по позициям. Единица после нуля не означает продолжение задания. WA-идентификатор смоделирован, первый reader при 1 288 байтах получает префикс 420 и эталонные пиксели вместо отсутствующего результата GPU. Реальный VM, STOP и writeback не исполняются. |
| [fine.log](fine.log) | Сопоставление XPIPE с четырьмя независимыми счётчиками. Проверки подмен выполняются анализатором стенда. |
| [storage.log](storage.log) · [методика](STORAGE-RU.md) | Проверка параметров 20 исходных и 4 новых запусков, плюс проверка C-условия в 256 случаях на 06472b28. В исследовательской ветке изменения уже включены, применять патч повторно не нужно. |
| [archive-review.log](archive-review.log) | Независимый разбор модели архива результатов, 14 архивов, 204 отрицательных проверки, 12 границ показателей и отдельно 14 отрицательных вариантов cold RCS. |

## Видео

В корне SRC нужны FFmpeg 7.1.6 из bfc1195a2bc9b3d88cd4d1fddfb23193a6ef08ee, libva 2.22 из 217da1c28336d6a7e9c0c4cb8f1c303968a675f1 и доступная история b76af168. Переменные FF7 и VA22 указывают на каталоги SDK.

```bash
cd "$SRC"
N150_STREAM_ASAN=1 ASAN_OPTIONS=detect_leaks=0:quarantine_size_mb=32 bash tests/run002-stream/check-ownership.sh "$FF7" "$VA22" --baseline-148
bash "$TL/check-video-extra.sh" "$SRC" "$FF7" "$VA22"
```

[Сравнение с №148](video-paired.log) и [13 дополнительных случаев](video-extra.log) дали rc=0. Для парного теста в частичной рабочей копии исторический заголовок получен из GitHub по SHA №148 вместо локального git show. Итоговый лог побайтово совпал по SHA-256 с результатом Dot. Неопределённые данные изображения после map остановлены до отправки. Проверка FF6 ограничена синтаксисом с заголовками. Аппаратных VCS0, декодирования на реальном N150, замера звука и панели здесь нет.

## Новый захват №42

[Запуск](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388) · [ZIP](https://github.com/Cadiocto/Haiku-GPU/actions/runs/52914338388/artifacts/18309386362) · [источник](https://github.com/Cadiocto/Haiku-GPU/commit/e9b5f9697b6f3b99b1b887531844c632d2308d5d). Выполняй из каталога TL после проверки хешей. В I42 должны находиться распакованные файлы. Сравнение использует исходные проверки №149. Изменения тимлида между №149 и №42 касаются только CPU-стенда и документации.

```bash
set -euo pipefail
cd "$TL"
echo "c62384c1d0600860b9cc85793b1731d45ab1531aa0d27e4147abd6338d64a275  $IRIS42_ZIP" | sha256sum -c -
unzip -tqq "$IRIS42_ZIP"
(cd "$I42" && sha256sum --quiet -c SHA256SUMS && cat source.txt)
python3 -B check-storage-traces.py "$SRC" "$I42"
python3 -B check-iris-primary.py "$SRC" "$I42" --storage
python3 -B check-iris-roles.py "$I42" storage-renew
python3 -B check-fine.py "$I42" storage-renew
python3 -B check-storage-ab.py "$SRC" "$I42"
```

Получено rc=0. [Метаданные](storage-metadata.log), [штатный валидатор](storage-primary.log), [роли](storage-roles.log), [независимые счётчики](storage-fine.log), [изолированный A/B](storage-ab.log). В режиме --storage скрипт печатает обнаруженный результат. Для воспроизведения сверить с логом. В проверке A/B старый и новый эталоны проверяются независимо. Временная копия сравнения не устанавливается и не изменяет исходное дерево. Второй эталон подобран по наблюдаемой геометрии, поэтому сравнение локализует различия и не доказывает корректность нового профиля для устройства.
